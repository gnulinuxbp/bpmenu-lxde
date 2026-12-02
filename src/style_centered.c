/*
 * BPMenu LXDE - start menu plugin for LXPanel
 * style_centered.c: Centered layout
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

void on_centered_all(GtkButton *btn, gpointer ud)
{
    (void)btn;
    CM *cm = (CM *)ud;
    cm->home_page = "search";
    gtk_stack_set_visible_child_name(GTK_STACK(cm->main_stack), "search");
}

void on_centered_back(GtkButton *btn, gpointer ud)
{
    (void)btn;
    CM *cm = (CM *)ud;
    cm->home_page = "home";
    gtk_entry_set_text(GTK_ENTRY(cm->search_entry), "");
    gtk_stack_set_visible_child_name(GTK_STACK(cm->main_stack), "home");
}

GtkWidget *build_popup_centered(CM *cm)
{
    GtkWidget *frame;
    GtkWidget *win = make_popup_window(&frame);
    gint cols = style_cols(cm);
    gint inner_w = tile_width(cm) * cols;
    gtk_widget_set_size_request(frame, inner_w + scaled(cm, 40), -1);
    gtk_box_pack_start(GTK_BOX(frame), make_search_entry(cm), FALSE, FALSE, 0);
    pack_sep(frame, GTK_ORIENTATION_HORIZONTAL, 0);

    cm->main_stack = make_stack();
    gtk_box_pack_start(GTK_BOX(frame), cm->main_stack, TRUE, TRUE, 0);

    GtkWidget *home = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_container_set_border_width(GTK_CONTAINER(home), 10);
    GtkWidget *hdr = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_box_pack_start(GTK_BOX(hdr), make_section_label(_("Pinned")), FALSE, FALSE, 0);
    GtkWidget *all_btn = flat_btn(gtk_button_new_with_label(_("All apps  ›")));
    g_signal_connect(all_btn, "clicked", G_CALLBACK(on_centered_all), cm);
    gtk_box_pack_end(GTK_BOX(hdr), all_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(home), hdr, FALSE, FALSE, 0);

    cm->pinned_flow = make_flow(cols);
    GtkWidget *pin_sc = make_scroll(cm->pinned_flow, -1, fit_h(cm, 190, 660));
    make_flow_responsive(cm, cm->pinned_flow, pin_sc, tile_width(cm), scaled(cm, 24), GTK_ALIGN_CENTER);
    gtk_box_pack_start(GTK_BOX(home), pin_sc, TRUE, TRUE, 0);

    gtk_box_pack_start(GTK_BOX(home), make_section_label(_("Recommended")), FALSE, FALSE, 0);
    cm->recent_flow = make_flow(2);
    gtk_box_pack_start(GTK_BOX(home), make_scroll(cm->recent_flow, -1, fit_h(cm, 130, 660)),
                       FALSE, FALSE, 0);
    gtk_stack_add_named(GTK_STACK(cm->main_stack), home, "home");

    GtkWidget *results = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_container_set_border_width(GTK_CONTAINER(results), 10);
    GtkWidget *back = flat_btn(gtk_button_new_with_label(_("‹  Back")));
    gtk_widget_set_halign(back, GTK_ALIGN_START);
    g_signal_connect(back, "clicked", G_CALLBACK(on_centered_back), cm);
    gtk_box_pack_start(GTK_BOX(results), back, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(results), make_cat_chips(cm, FALSE, -1, -1), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(results), make_all_scroll(cm, fit_h(cm, 290, 660)), TRUE, TRUE, 0);
    gtk_stack_add_named(GTK_STACK(cm->main_stack), results, "search");
    cm->home_page = "home";

    pack_sep(frame, GTK_ORIENTATION_HORIZONTAL, 0);
    GtkWidget *footer = make_user_bar(cm, TRUE);
    gtk_style_context_add_class(gtk_widget_get_style_context(footer), "cm-footer");
    gtk_box_pack_start(GTK_BOX(frame), footer, FALSE, FALSE, 0);

    finish_popup(cm, win);
    return win;
}
