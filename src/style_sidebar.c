/*
 * BPMenu LXDE - start menu plugin for LXPanel
 * style_sidebar.c: Sidebar layout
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

GtkWidget *build_popup_sidebar(CM *cm)
{
    GtkWidget *frame;
    GtkWidget *win = make_popup_window(&frame);
    gtk_box_pack_start(GTK_BOX(frame), make_user_bar(cm, TRUE), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(frame), make_search_entry(cm), FALSE, FALSE, 0);
    pack_sep(frame, GTK_ORIENTATION_HORIZONTAL, 0);

    GtkWidget *middle = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_box_pack_start(GTK_BOX(frame), middle, TRUE, TRUE, 0);

    GtkWidget *left = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_size_request(left, fit_w(cm, 200), -1);
    gtk_style_context_add_class(gtk_widget_get_style_context(left), "cm-left");
    gtk_box_pack_start(GTK_BOX(left), make_cats_scroll(cm, TRUE, fit_h(cm, 340, 470)), TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(middle), left, FALSE, FALSE, 0);
    pack_sep(middle, GTK_ORIENTATION_VERTICAL, 0);

    cm->main_stack = make_stack();
    gtk_widget_set_size_request(cm->main_stack, fit_w(cm, 300), -1);
    GtkWidget *apps_sc = make_list_scroll(cm, &cm->cat_apps_lb);
    gtk_stack_add_named(GTK_STACK(cm->main_stack), apps_sc, "apps");
    gtk_stack_add_named(GTK_STACK(cm->main_stack), make_all_scroll(cm, fit_h(cm, 340, 470)), "search");
    cm->home_page = "apps";
    gtk_box_pack_start(GTK_BOX(middle), cm->main_stack, TRUE, TRUE, 0);

    finish_popup(cm, win);
    return win;
}
