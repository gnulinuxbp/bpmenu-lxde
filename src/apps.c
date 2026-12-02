/*
 * BPMenu LXDE - start menu plugin for LXPanel
 * apps.c: application data, icon loading and category tables
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Copyright (C) 2026 Andres Cortez
 * Copyright (C) 2026 GNULinuxBP
 *
 * BPMenu LXDE is a fork of classic-menu, originally written by Andres Cortez
 * (https://gitlab.com/AnddyCort/classic-menu). This file was modified by
 * GNULinuxBP in 2026.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "bpmenu.h"

const StyleInfo STYLES[] = {
    { "classic", N_("Classic") },
    { "tiles", N_("Tiles") },
    { "centered", N_("Centered") },
    { "fullscreen", N_("Fullscreen") },
    { "cascade", N_("Cascade") },
    { "tabbed", N_("Tabbed") },
    { "sidebar", N_("Sidebar") },
};

const Cat CATS[] = {
    { "Network", N_("Internet"), "applications-internet" },
    { "AudioVideo", N_("Sound & Video"), "applications-multimedia" },
    { "Development", N_("Programming"), "applications-development" },
    { "Office", N_("Office"), "applications-office" },
    { "Graphics", N_("Graphics"), "applications-graphics" },
    { "Game", N_("Games"), "applications-games" },
    { "Education", N_("Education"), "applications-education" },
    { "Science", N_("Science"), "applications-science" },
    { "Settings", N_("Preferences"), "preferences-system" },
    { "System", N_("System Tools"), "applications-system" },
    { "Utility", N_("Accessories"), "applications-utilities" },
    { NULL, NULL, NULL }
};

const gchar KEY_FAV[]    = "__favorites";

const gchar KEY_RECENT[] = "__recent";

const gchar KEY_ALL[]    = "__all";

GdkPixbuf *load_scaled_pixbuf(const gchar *filename, gint size)
{
    GError *err = NULL;
    GdkPixbuf *pb = gdk_pixbuf_new_from_file_at_scale(filename, -1, size, TRUE, &err);
    if (pb) return pb;
    g_warning("bpmenu-lxde: gdk_pixbuf_new_from_file_at_scale falló para %s: %s",
              filename, err ? err->message : "razón desconocida");
    g_clear_error(&err);

    GdkPixbuf *raw = gdk_pixbuf_new_from_file(filename, &err);
    if (!raw) {
        g_warning("bpmenu-lxde: gdk_pixbuf_new_from_file también falló para %s: %s"
                  " (¿falta el loader de gdk-pixbuf para este formato? probar "
                  "'sudo gdk-pixbuf-query-loaders --update-cache')",
                  filename, err ? err->message : "razón desconocida");
        g_clear_error(&err);
        return NULL;
    }
    gint w = gdk_pixbuf_get_width(raw), h = gdk_pixbuf_get_height(raw);
    gint nh = size, nw = h > 0 ? (w * size) / h : size;
    pb = gdk_pixbuf_scale_simple(raw, nw > 0 ? nw : size, nh, GDK_INTERP_BILINEAR);
    g_object_unref(raw);
    return pb;
}

GtkWidget *make_icon_image(GtkIconTheme *th, const gchar *name, gint sz)
{
    if (name && name[0] == '/') {
        GdkPixbuf *fp = gdk_pixbuf_new_from_file_at_size(name, sz, sz, NULL);
        if (fp) {
            GtkWidget *im = gtk_image_new_from_pixbuf(fp);
            g_object_unref(fp);
            return im;
        }
    }
    GdkPixbuf *pb = gtk_icon_theme_load_icon(th, name, sz, GTK_ICON_LOOKUP_FORCE_SIZE, NULL);
    GtkWidget *img;
    if (pb) {
        img = gtk_image_new_from_pixbuf(pb);
        g_object_unref(pb);
    } else {
        img = gtk_image_new_from_icon_name(name, GTK_ICON_SIZE_MENU);
        gtk_image_set_pixel_size(GTK_IMAGE(img), sz);
    }
    return img;
}

static GdkPixbuf *load_app_icon(GAppInfo *info, gint sz)
{
    GtkIconTheme *th = gtk_icon_theme_get_default();
    GIcon *icon = g_app_info_get_icon(info);
    GdkPixbuf *pb = NULL;
    if (icon) {
        if (G_IS_THEMED_ICON(icon)) {
            const gchar * const *ns = g_themed_icon_get_names(G_THEMED_ICON(icon));
            for (gint i = 0; ns && ns[i] && !pb; i++)
                pb = gtk_icon_theme_load_icon(th, ns[i], sz, GTK_ICON_LOOKUP_FORCE_SIZE, NULL);
        } else if (G_IS_FILE_ICON(icon)) {
            GFile *f = g_file_icon_get_file(G_FILE_ICON(icon));
            gchar *path = g_file_get_path(f);
            if (path) { pb = gdk_pixbuf_new_from_file_at_size(path, sz, sz, NULL); g_free(path); }
        }
    }
    if (!pb)
        pb = gtk_icon_theme_load_icon(th, "application-x-executable", sz, GTK_ICON_LOOKUP_FORCE_SIZE, NULL);
    return pb;
}

GtkWidget *app_icon_image(GAppInfo *info, gint sz)
{
    GdkPixbuf *pb = load_app_icon(info, sz);
    if (!pb)
        return gtk_image_new_from_icon_name("application-x-executable", GTK_ICON_SIZE_MENU);
    GtkWidget *img = gtk_image_new_from_pixbuf(pb);
    g_object_unref(pb);
    return img;
}

const gchar *fav_icon_name(void)
{
    return pick_icon(gtk_icon_theme_get_default(), "emblem-favorite", "starred", "folder");
}

const gchar *recent_icon_name(void)
{
    return pick_icon(gtk_icon_theme_get_default(), "document-open-recent", "folder-recent", "folder");
}

gboolean app_in_cat(GAppInfo *info, const gchar *key)
{
    if (!G_IS_DESKTOP_APP_INFO(info)) return FALSE;
    const gchar *cats = g_desktop_app_info_get_categories(G_DESKTOP_APP_INFO(info));
    if (!cats) return FALSE;
    gchar **parts = g_strsplit(cats, ";", -1);
    gboolean found = FALSE;
    for (gint i = 0; parts[i] && !found; i++)
        found = (g_strcmp0(parts[i], key) == 0);
    g_strfreev(parts);
    return found;
}

gint cmp_apps(gconstpointer a, gconstpointer b, gpointer ud)
{
    (void)ud;
    return g_utf8_collate(g_app_info_get_display_name((GAppInfo *)a),
                          g_app_info_get_display_name((GAppInfo *)b));
}

void build_app_data(CM *cm)
{
    GList *all = g_app_info_get_all(), *it;
    GList *visible = NULL;
    for (it = all; it; it = it->next)
        if (g_app_info_should_show(G_APP_INFO(it->data)))
            visible = g_list_prepend(visible, g_object_ref(it->data));
    g_list_free_full(all, g_object_unref);
    cm->all_apps = g_list_sort_with_data(visible, cmp_apps, NULL);

    cm->apps_by_cat = g_hash_table_new_full(
        g_str_hash, g_str_equal, NULL, (GDestroyNotify)g_list_free);
    for (gint i = 0; CATS[i].key; i++) {
        GList *list = NULL;
        for (it = cm->all_apps; it; it = it->next)
            if (app_in_cat(G_APP_INFO(it->data), CATS[i].key))
                list = g_list_prepend(list, it->data);
        if (list)
            g_hash_table_insert(cm->apps_by_cat, (gpointer)CATS[i].key, g_list_reverse(list));
    }
}

GAppInfo *find_app_by_id(CM *cm, const gchar *id)
{
    for (GList *it = cm->all_apps; it; it = it->next) {
        const gchar *aid = g_app_info_get_id(G_APP_INFO(it->data));
        if (aid && g_strcmp0(aid, id) == 0) return G_APP_INFO(it->data);
    }
    return NULL;
}

GList *collect_favorites(CM *cm)
{
    GList *out = NULL;
    for (GList *it = cm->all_apps; it; it = it->next)
        if (is_favorite(cm, g_app_info_get_id(G_APP_INFO(it->data))))
            out = g_list_prepend(out, it->data);
    return g_list_reverse(out);
}

GList *collect_recent(CM *cm)
{
    GList *out = NULL;
    gint n = 0;
    for (GList *it = cm->recent; it && n < cm->recent_max; it = it->next) {
        GAppInfo *a = find_app_by_id(cm, it->data);
        if (a) { out = g_list_prepend(out, a); n++; }
    }
    return g_list_reverse(out);
}

GList *apps_for_key(CM *cm, const gchar *key, const gchar **empty)
{
    *empty = _("No applications");
    if (key == KEY_FAV) {
        *empty = _("No favorites yet");
        return collect_favorites(cm);
    }
    if (key == KEY_RECENT) {
        *empty = _("No recent items");
        return collect_recent(cm);
    }
    if (key == KEY_ALL)
        return g_list_copy(cm->all_apps);
    return g_list_copy(g_hash_table_lookup(cm->apps_by_cat, key));
}

gboolean app_matches(const gchar *needle, GAppInfo *info)
{
    gchar *name = g_utf8_strdown(g_app_info_get_display_name(info), -1);
    gchar *ndl  = g_utf8_strdown(needle, -1);
    gboolean m  = strstr(name, ndl) != NULL;
    if (!m) {
        const gchar *desc = g_app_info_get_description(info);
        if (desc) { gchar *d = g_utf8_strdown(desc, -1); m = strstr(d, ndl) != NULL; g_free(d); }
    }
    g_free(name); g_free(ndl);
    return m;
}

gint cmp_cats_alpha(gconstpointer a, gconstpointer b)
{
    const Cat *ca = *(const Cat **)a, *cb = *(const Cat **)b;
    return g_utf8_collate(_(ca->label_en), _(cb->label_en));
}

const gchar *pick_icon(GtkIconTheme *th, const gchar *a, const gchar *b, const gchar *c)
{
    if (gtk_icon_theme_has_icon(th, a)) return a;
    if (gtk_icon_theme_has_icon(th, b)) return b;
    return c;
}

GPtrArray *sorted_categories(CM *cm)
{
    GPtrArray *arr = g_ptr_array_new();
    for (gint i = 0; CATS[i].key; i++)
        if (g_hash_table_contains(cm->apps_by_cat, CATS[i].key))
            g_ptr_array_add(arr, (gpointer)&CATS[i]);
    g_ptr_array_sort(arr, cmp_cats_alpha);
    return arr;
}

gboolean do_refresh_apps(gpointer data)
{
    CM *cm = (CM *)data;
    cm->refresh_timer = 0;

    gboolean was_open = popup_visible(cm);
    if (cm->style != STYLE_CLASSIC && was_open) {
        cm->refresh_timer = g_timeout_add(1500, do_refresh_apps, cm);
        return G_SOURCE_REMOVE;
    }
    const gchar *keep_cat = cm->sel_cat;

    g_list_free_full(cm->all_apps, g_object_unref);
    cm->all_apps = NULL;
    g_hash_table_destroy(cm->apps_by_cat);
    cm->apps_by_cat = NULL;
    build_app_data(cm);

    if (cm->style != STYLE_CLASSIC) {
        rebuild_popup(cm);
        return G_SOURCE_REMOVE;
    }
    if (!cm->popup) return G_SOURCE_REMOVE;
    clear_container(cm->cats_lb);
    populate_cats_lb(cm);
    clear_container(cm->all_lb);
    populate_all_lb(cm);
    refresh_favorites(cm);

    if (!was_open) {
        reset_view(cm);
        return G_SOURCE_REMOVE;
    }

    if (keep_cat) select_category(cm, keep_cat);
    return G_SOURCE_REMOVE;
}

void on_apps_dir_changed(GFileMonitor *mon, GFile *file, GFile *other,
                                GFileMonitorEvent ev, gpointer data)
{
    (void)mon; (void)file; (void)other;
    if (ev != G_FILE_MONITOR_EVENT_CREATED &&
        ev != G_FILE_MONITOR_EVENT_DELETED &&
        ev != G_FILE_MONITOR_EVENT_RENAMED)
        return;
    CM *cm = (CM *)data;
    cancel_source(&cm->refresh_timer);
    cm->refresh_timer = g_timeout_add(1500, do_refresh_apps, cm);
}

void setup_monitors(CM *cm)
{
    const gchar * const *sysdirs = g_get_system_data_dirs();
    GPtrArray *dirs = g_ptr_array_new();
    g_ptr_array_add(dirs, g_build_filename(g_get_user_data_dir(), "applications", NULL));
    for (gint i = 0; sysdirs[i]; i++)
        g_ptr_array_add(dirs, g_build_filename(sysdirs[i], "applications", NULL));

    for (guint i = 0; i < dirs->len; i++) {
        GFile *gf = g_file_new_for_path((gchar *)dirs->pdata[i]);
        GFileMonitor *mon = g_file_monitor_directory(gf, G_FILE_MONITOR_NONE, NULL, NULL);
        g_object_unref(gf);
        if (mon) {
            g_signal_connect(mon, "changed", G_CALLBACK(on_apps_dir_changed), cm);
            cm->monitors = g_list_prepend(cm->monitors, mon);
        }
        g_free(dirs->pdata[i]);
    }
    g_ptr_array_free(dirs, TRUE);
}

