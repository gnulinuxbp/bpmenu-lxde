/*
 * BPMenu LXDE - start menu plugin for LXPanel
 * style_cascade.c: Cascade menu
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

GtkWidget *make_menu_entry(GtkWidget *img, const gchar *text)
{
    GtkWidget *it = gtk_menu_item_new();
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *lbl = gtk_label_new(text);
    gtk_label_set_xalign(GTK_LABEL(lbl), 0.0);
    gtk_box_pack_start(GTK_BOX(box), img, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), lbl, TRUE, TRUE, 0);
    gtk_container_add(GTK_CONTAINER(it), box);
    return it;
}

GtkWidget *menu_icon(CM *cm, const gchar *name)
{
    return make_icon_image(gtk_icon_theme_get_default(), name, cm->list_icon_px);
}

void on_cascade_hide(GtkWidget *menu, gpointer ud)
{
    (void)menu;
    CM *cm = (CM *)ud;
    gtk_widget_unset_state_flags(cm->panel_btn, GTK_STATE_FLAG_ACTIVE);
}

void fill_menu_apps(CM *cm, GtkWidget *menu, GList *apps, const gchar *empty)
{
    if (!apps) {
        GtkWidget *it = gtk_menu_item_new_with_label(empty);
        gtk_widget_set_sensitive(it, FALSE);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), it);
        return;
    }
    for (GList *l = apps; l; l = l->next) {
        GAppInfo *info = G_APP_INFO(l->data);
        GtkWidget *it = make_menu_entry(app_icon_image(info, cm->list_icon_px),
                                        g_app_info_get_display_name(info));
        g_object_set_data_full(G_OBJECT(it), "appinfo", g_object_ref(info), g_object_unref);
        g_signal_connect(it, "activate", G_CALLBACK(on_app_launch), cm);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), it);
    }
}

void add_submenu(CM *cm, GtkWidget *menu, GtkWidget *img, const gchar *label,
                        GList *apps, const gchar *empty)
{
    GtkWidget *sub = gtk_menu_new();
    fill_menu_apps(cm, sub, apps, empty);
    GtkWidget *it = make_menu_entry(img, label);
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(it), sub);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), it);
}

GtkWidget *build_cascade_menu(CM *cm)
{
    GtkWidget *menu = gtk_menu_new();

    GList *favs = collect_favorites(cm);
    add_submenu(cm, menu, menu_icon(cm, fav_icon_name()),
                _("Favorites"), favs, _("No favorites yet"));
    g_list_free(favs);

    GList *rec = collect_recent(cm);
    add_submenu(cm, menu, menu_icon(cm, recent_icon_name()),
                _("Recent"), rec, _("No recent items"));
    g_list_free(rec);

    GtkWidget *places = gtk_menu_new();
    for (guint i = 0; cm->shortcuts && i < cm->shortcuts->len; i++) {
        const Shortcut *s = g_ptr_array_index(cm->shortcuts, i);
        gchar *uri = shortcut_uri(s);
        if (!uri) continue;
        GtkWidget *it = make_menu_entry(menu_icon(cm, s->icon), s->label);
        g_object_set_data_full(G_OBJECT(it), "uri", uri, g_free);
        g_signal_connect(it, "activate", G_CALLBACK(on_shortcut_clicked), cm);
        gtk_menu_shell_append(GTK_MENU_SHELL(places), it);
    }
    GtkWidget *pit = make_menu_entry(menu_icon(cm, "folder"), _("Places"));
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(pit), places);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), pit);

    gtk_menu_shell_append(GTK_MENU_SHELL(menu), gtk_separator_menu_item_new());

    GPtrArray *cats = sorted_categories(cm);
    for (guint i = 0; i < cats->len; i++) {
        const Cat *cat = g_ptr_array_index(cats, i);
        add_submenu(cm, menu, menu_icon(cm, cat->icon), _(cat->label_en),
                    g_hash_table_lookup(cm->apps_by_cat, cat->key), "");
    }
    g_ptr_array_free(cats, TRUE);

    gtk_menu_shell_append(GTK_MENU_SHELL(menu), gtk_separator_menu_item_new());
    GtkWidget *run = make_menu_entry(menu_icon(cm, "system-run"), _("Run..."));
    g_signal_connect(run, "activate", G_CALLBACK(on_run_clicked), cm);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), run);
    GtkWidget *out = make_menu_entry(menu_icon(cm, "system-shutdown"), _("Log out"));
    g_signal_connect(out, "activate", G_CALLBACK(on_logout_clicked), cm);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), out);

    gtk_widget_show_all(menu);
    return menu;
}

void show_cascade_menu(CM *cm)
{
    update_metrics(cm);
    if (cm->cascade_menu) gtk_widget_destroy(cm->cascade_menu);
    cm->cascade_menu = build_cascade_menu(cm);
    gtk_menu_attach_to_widget(GTK_MENU(cm->cascade_menu), cm->panel_btn, NULL);
    g_signal_connect(cm->cascade_menu, "hide", G_CALLBACK(on_cascade_hide), cm);
    gtk_widget_set_state_flags(cm->panel_btn, GTK_STATE_FLAG_ACTIVE, FALSE);
    GdkEvent *ev = gtk_get_current_event();
    if (!ev) {
        ev = gdk_event_new(GDK_BUTTON_PRESS);
        ev->button.window = g_object_ref(gtk_widget_get_window(cm->panel_btn));
        ev->button.time = GDK_CURRENT_TIME;
        gdk_event_set_device(ev, gdk_seat_get_pointer(gdk_display_get_default_seat(gtk_widget_get_display(cm->panel_btn))));
    }
    gtk_menu_popup_at_widget(GTK_MENU(cm->cascade_menu), cm->panel_btn,
                             GDK_GRAVITY_NORTH_WEST, GDK_GRAVITY_SOUTH_WEST, ev);
    gdk_event_free(ev);
}
