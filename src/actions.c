/*
 * BPMenu LXDE - start menu plugin for LXPanel
 * actions.c: launching apps, favorites, recent items and the context menu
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

typedef struct { CM *cm; GAppInfo *info; } AppCtx;

void on_ctx_properties(GtkMenuItem *item, gpointer ud)
{
    (void)item;
    AppCtx *ctx = (AppCtx *)ud;
    if (!G_IS_DESKTOP_APP_INFO(ctx->info)) return;
    const gchar *path = g_desktop_app_info_get_filename(G_DESKTOP_APP_INFO(ctx->info));
    if (!path) return;
    hide_popup(ctx->cm);
    FmPath *fmp = fm_path_new_for_path(path);
    FmFileInfo *fi = fm_file_info_new_from_native_file(fmp, path, NULL);
    fm_path_unref(fmp);
    if (!fi) return;
    FmFileInfoList *list = fm_file_info_list_new();
    fm_file_info_list_push_tail(list, fi);
    fm_file_info_unref(fi);
    fm_show_file_properties(NULL, list);
    fm_file_info_list_unref(list);
}

void on_ctx_add_desktop(GtkMenuItem *item, gpointer ud)
{
    (void)item;
    AppCtx *ctx = (AppCtx *)ud;
    if (!G_IS_DESKTOP_APP_INFO(ctx->info)) return;
    const gchar *desktop_dir = g_get_user_special_dir(G_USER_DIRECTORY_DESKTOP);
    if (!desktop_dir) return;
    const gchar *path = g_desktop_app_info_get_filename(G_DESKTOP_APP_INFO(ctx->info));
    if (!path) return;
    const gchar *id = g_app_info_get_id(ctx->info);
    if (!id) return;
    g_mkdir_with_parents(desktop_dir, 0755);
    gchar *dst = g_build_filename(desktop_dir, id, NULL);
    if (g_file_test(dst, G_FILE_TEST_IS_SYMLINK)) {
        g_unlink(dst);
    } else if (g_file_test(dst, G_FILE_TEST_EXISTS)) {
        g_free(dst);
        return;
    }
    GFile *fdst = g_file_new_for_path(dst);
    GError *err = NULL;
    g_file_make_symbolic_link(fdst, path, NULL, &err);
    if (err) g_error_free(err);
    g_object_unref(fdst); g_free(dst);
}

void on_ctx_toggle_fav(GtkMenuItem *item, gpointer ud)
{
    (void)item;
    AppCtx *ctx = (AppCtx *)ud;
    const gchar *id = g_app_info_get_id(ctx->info);
    if (is_favorite(ctx->cm, id))
        remove_favorite(ctx->cm, id);
    else
        add_favorite(ctx->cm, id);
    refresh_favorites(ctx->cm);
}

#define CTX_ITEM(menu_, label_, cb_, cm_, info_) do {           \
    GtkWidget *_it = gtk_menu_item_new_with_label(label_);      \
    AppCtx *_ctx = g_new(AppCtx, 1);                            \
    _ctx->cm = (cm_); _ctx->info = (info_);                     \
    g_object_set_data_full(G_OBJECT(_it), "ctx", _ctx, g_free);\
    g_signal_connect(_it, "activate", G_CALLBACK(cb_), _ctx);  \
    gtk_menu_shell_append(GTK_MENU_SHELL(menu_), _it);          \
} while(0)

void on_ctx_menu_hide(GtkWidget *menu, gpointer ud)
{
    (void)menu;
    CM *cm = (CM *)ud;
    if (popup_visible(cm))
        schedule_pointer_grab(cm);
    else
        cm->inhibit_reset = FALSE;
}

void show_app_context_menu(CM *cm, GAppInfo *info, GdkEventButton *ev)
{
    GdkDisplay *dpy = gtk_widget_get_display(cm->popup);
    cm->inhibit_reset = TRUE;
    gdk_seat_ungrab(gdk_display_get_default_seat(dpy));

    GtkWidget *menu = gtk_menu_new();

    gtk_style_context_add_class(gtk_widget_get_style_context(menu), "cm-ctxmenu");
    CTX_ITEM(menu, _("  Properties"), on_ctx_properties,  cm, info);
    CTX_ITEM(menu, _("  Add to desktop"),  on_ctx_add_desktop, cm, info);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), gtk_separator_menu_item_new());
    CTX_ITEM(menu, is_favorite(cm, g_app_info_get_id(info)) ? _("✕  Remove from favorites")
                                                            : _("★  Add to favorites"),
             on_ctx_toggle_fav, cm, info);
    gtk_widget_show_all(menu);
    g_signal_connect(menu, "hide", G_CALLBACK(on_ctx_menu_hide), cm);
    gtk_menu_popup_at_pointer(GTK_MENU(menu), (GdkEvent *)ev);
}

static gboolean show_ctx_for(CM *cm, gpointer widget, GdkEventButton *ev)
{
    if (ev->type != GDK_BUTTON_PRESS || ev->button != 3 || !widget) return FALSE;
    GAppInfo *info = G_APP_INFO(g_object_get_data(G_OBJECT(widget), "appinfo"));
    if (!info) return FALSE;
    show_app_context_menu(cm, info, ev);
    return TRUE;
}

gboolean on_listbox_right_click(GtkWidget *lb, GdkEventButton *ev, gpointer ud)
{
    GtkListBoxRow *row = gtk_list_box_get_row_at_y(GTK_LIST_BOX(lb), (gint)ev->y);
    return show_ctx_for((CM *)ud, row, ev);
}

gboolean on_tile_press(GtkWidget *w, GdkEventButton *ev, gpointer ud)
{
    return show_ctx_for((CM *)ud, w, ev);
}

gboolean refresh_recent_idle(gpointer data)
{
    CM *cm = (CM *)data;
    cm->recent_idle = 0;
    refresh_recent(cm);
    return G_SOURCE_REMOVE;
}

void launch_app(CM *cm, GAppInfo *info)
{
    GError *e = NULL;
    if (!g_app_info_launch(info, NULL, NULL, &e) && e)
        g_error_free(e);
    record_recent(cm, g_app_info_get_id(info));
    if (!cm->recent_idle)
        cm->recent_idle = g_idle_add(refresh_recent_idle, cm);
    hide_popup(cm);
}

static void refresh_key(CM *cm, const gchar *key, GtkWidget *lb, GtkWidget *flow,
                        gint icon_sz, gboolean vertical, gint width, gint mode)
{
    const gchar *empty;
    GList *apps = apps_for_key(cm, key, &empty);
    if (lb)
        fill_app_listbox(cm, GTK_LIST_BOX(lb), apps, empty, 6);
    if (flow)
        fill_grid(cm, flow, apps, icon_sz, vertical, width, empty);
    if (cm->grid_flow && cm->grid_mode == mode)
        fullscreen_set_mode(cm, mode, FALSE);
    if (cm->style == STYLE_SIDEBAR && cm->cat_apps_lb && cm->sel_cat == key)
        show_apps(cm, key);
    g_list_free(apps);
}

void refresh_recent(CM *cm)
{
    refresh_key(cm, KEY_RECENT, cm->recent_lb, cm->recent_flow, scaled(cm, 24), FALSE,
                recent_tile_width(cm), GRID_RECENT);
}

void refresh_favorites(CM *cm)
{
    refresh_key(cm, KEY_FAV, cm->favorites_lb, cm->pinned_flow, tile_icon(cm), TRUE,
                tile_width(cm), GRID_FAV);
}

void on_app_launch(GtkWidget *w, gpointer ud)
{
    GAppInfo *info = G_APP_INFO(g_object_get_data(G_OBJECT(w), "appinfo"));
    if (info) launch_app((CM *)ud, info);
}

void on_app_activated(GtkListBox *lb, GtkListBoxRow *row, gpointer ud)
{
    (void)lb;
    on_app_launch(GTK_WIDGET(row), ud);
}

void on_shortcut_clicked(GtkWidget *w, gpointer ud)
{
    const gchar *uri = g_object_get_data(G_OBJECT(w), "uri");
    if (uri) {
        GError *e = NULL;
        g_app_info_launch_default_for_uri(uri, NULL, &e);
        if (e) g_error_free(e);
    }
    hide_popup((CM *)ud);
}

void on_run_clicked(GtkButton *btn, gpointer ud)
{
    (void)btn;
    CM *cm = (CM *)ud;
    hide_popup(cm);
    GtkWidget *dlg = gtk_dialog_new_with_buttons(
        _("Run"), NULL, GTK_DIALOG_MODAL,
        _("_Cancel"), GTK_RESPONSE_CANCEL,
        _("_Run"),    GTK_RESPONSE_OK, NULL);
    gtk_window_set_default_size(GTK_WINDOW(dlg), 420, -1);
    gtk_dialog_set_default_response(GTK_DIALOG(dlg), GTK_RESPONSE_OK);
    GtkWidget *entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry), _("Enter a command..."));
    gtk_entry_set_activates_default(GTK_ENTRY(entry), TRUE);
    GtkWidget *ca = gtk_dialog_get_content_area(GTK_DIALOG(dlg));
    gtk_container_set_border_width(GTK_CONTAINER(ca), 16);
    gtk_box_pack_start(GTK_BOX(ca), entry, TRUE, TRUE, 0);
    gtk_widget_show_all(dlg);
    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_OK) {
        const gchar *cmd = gtk_entry_get_text(GTK_ENTRY(entry));
        if (cmd && *cmd) g_spawn_command_line_async(cmd, NULL);
    }
    gtk_widget_destroy(dlg);
}

void on_logout_clicked(GtkButton *btn, gpointer ud)
{
    (void)btn;
    CM *cm = (CM *)ud;
    hide_popup(cm);
    g_spawn_command_line_async("lxde-logout", NULL);
}
