/*
 * BPMenu LXDE - start menu plugin for LXPanel
 * style_tabbed.c: Tabbed layout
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

void on_tabbed_back(GtkButton *btn, gpointer ud)
{
    (void)btn;
    CM *cm = (CM *)ud;
    gtk_stack_set_visible_child_name(GTK_STACK(cm->left_stack), "cats");
}

void on_tabbed_tab_toggled(GtkToggleButton *btn, gpointer ud)
{
    CM *cm = (CM *)ud;
    if (!cm->main_stack || !gtk_toggle_button_get_active(btn)) return;
    const gchar *page = g_object_get_data(G_OBJECT(btn), "page");
    cm->home_page = page;
    if (g_strcmp0(page, "apps") == 0)
        gtk_stack_set_visible_child_name(GTK_STACK(cm->left_stack), "cats");
    gtk_entry_set_text(GTK_ENTRY(cm->search_entry), "");
    gtk_stack_set_visible_child_name(GTK_STACK(cm->main_stack), page);
}

GtkWidget *build_popup_tabbed(CM *cm)
{
    GtkWidget *frame;
    GtkWidget *win = make_popup_window(&frame);
    GtkIconTheme *th = gtk_icon_theme_get_default();
    gtk_widget_set_size_request(frame, fit_w(cm, 400), -1);
    gtk_box_pack_start(GTK_BOX(frame), make_user_bar(cm, FALSE), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(frame), make_search_entry(cm), FALSE, FALSE, 0);
    pack_sep(frame, GTK_ORIENTATION_HORIZONTAL, 0);

    cm->main_stack = make_stack();
    gtk_box_pack_start(GTK_BOX(frame), cm->main_stack, TRUE, TRUE, 0);

    GtkWidget *fav_sc = make_list_scroll(cm, &cm->favorites_lb);
    gtk_widget_set_size_request(fav_sc, -1, fit_h(cm, 340, 620));
    gtk_stack_add_named(GTK_STACK(cm->main_stack), fav_sc, "fav");

    cm->left_stack = make_stack();
    gtk_stack_add_named(GTK_STACK(cm->left_stack), make_cats_scroll(cm, FALSE, fit_h(cm, 340, 620)), "cats");
    GtkWidget *apps_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkWidget *back = flat_btn(gtk_button_new_with_label(_("←  Applications")));
    set_margins(back, 4, 0, 4);
    g_signal_connect(back, "clicked", G_CALLBACK(on_tabbed_back), cm);
    gtk_box_pack_start(GTK_BOX(apps_box), back, FALSE, FALSE, 0);
    GtkWidget *catapps_sc = make_list_scroll(cm, &cm->cat_apps_lb);
    gtk_box_pack_start(GTK_BOX(apps_box), catapps_sc, TRUE, TRUE, 0);
    gtk_stack_add_named(GTK_STACK(cm->left_stack), apps_box, "catapps");
    gtk_stack_add_named(GTK_STACK(cm->main_stack), cm->left_stack, "apps");

    GtkWidget *rec_sc = make_list_scroll(cm, &cm->recent_lb);
    gtk_widget_set_size_request(rec_sc, -1, fit_h(cm, 340, 620));
    gtk_stack_add_named(GTK_STACK(cm->main_stack), rec_sc, "recent");

    GtkWidget *leave = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_box_pack_start(GTK_BOX(leave), build_right_shortcuts(cm), FALSE, FALSE, 0);
    pack_sep(leave, GTK_ORIENTATION_HORIZONTAL, 4);
    gtk_box_pack_start(GTK_BOX(leave),
        make_flat_button(cm, "system-run", cm->list_icon_px, _("Run..."), G_CALLBACK(on_run_clicked)),
        FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(leave),
        make_flat_button(cm, "system-shutdown", cm->list_icon_px, _("Log out"), G_CALLBACK(on_logout_clicked)),
        FALSE, FALSE, 0);
    gtk_stack_add_named(GTK_STACK(cm->main_stack), leave, "leave");

    gtk_stack_add_named(GTK_STACK(cm->main_stack), make_all_scroll(cm, fit_h(cm, 340, 620)), "search");
    cm->home_page = "fav";

    pack_sep(frame, GTK_ORIENTATION_HORIZONTAL, 0);
    GtkWidget *tabs = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_box_set_homogeneous(GTK_BOX(tabs), TRUE);
    gtk_style_context_add_class(gtk_widget_get_style_context(tabs), "cm-footer");
    cm->tab_first = make_tab(cm, NULL, fav_icon_name(), _("Favorites"), "fav");
    gtk_box_pack_start(GTK_BOX(tabs), cm->tab_first, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(tabs),
        make_tab(cm, cm->tab_first, pick_icon(th, "applications-other", "view-grid", "folder"),
                 _("Applications"), "apps"), TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(tabs),
        make_tab(cm, cm->tab_first, recent_icon_name(), _("Recent"), "recent"), TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(tabs),
        make_tab(cm, cm->tab_first, pick_icon(th, "system-shutdown", "system-log-out", "folder"),
                 _("Leave"), "leave"), TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(frame), tabs, FALSE, FALSE, 0);

    finish_popup(cm, win);
    return win;
}
