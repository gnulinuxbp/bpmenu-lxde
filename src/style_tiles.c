/*
 * BPMenu LXDE - start menu plugin for LXPanel
 * style_tiles.c: Tiles layout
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

GtkWidget *build_popup_tiles(CM *cm)
{
    GtkWidget *frame;
    GtkWidget *win = make_popup_window(&frame);
    gint cols = style_cols(cm);
    GtkWidget *middle = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_box_pack_start(GTK_BOX(frame), middle, TRUE, TRUE, 0);

    GtkWidget *rail = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    gtk_container_set_border_width(GTK_CONTAINER(rail), 4);
    gtk_style_context_add_class(gtk_widget_get_style_context(rail), "cm-left");
    GtkWidget *rail_list = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    for (guint i = 0; cm->shortcuts && i < cm->shortcuts->len; i++) {
        const Shortcut *s = g_ptr_array_index(cm->shortcuts, i);
        gchar *uri = shortcut_uri(s);
        if (!uri) continue;
        GtkWidget *btn = make_action_btn(cm, s->icon, 22, s->label, G_CALLBACK(on_shortcut_clicked));
        g_object_set_data_full(G_OBJECT(btn), "uri", uri, g_free);
        gtk_box_pack_start(GTK_BOX(rail_list), btn, FALSE, FALSE, 0);
    }
    gtk_box_pack_start(GTK_BOX(rail), make_capped_scroll(rail_list, scaled(cm, 300)), TRUE, TRUE, 0);
    gtk_box_pack_end(GTK_BOX(rail),
        make_action_btn(cm, "system-shutdown", CM_ICON_SIZE_FOOTER, _("Log out"), G_CALLBACK(on_logout_clicked)),
        FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(rail),
        make_action_btn(cm, "system-run", CM_ICON_SIZE_FOOTER, _("Run..."), G_CALLBACK(on_run_clicked)),
        FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(middle), rail, FALSE, FALSE, 0);
    pack_sep(middle, GTK_ORIENTATION_VERTICAL, 0);

    GtkWidget *list_col = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_size_request(list_col, fit_w(cm, 270), -1);
    gtk_box_pack_start(GTK_BOX(list_col), make_search_entry(cm), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(list_col), make_cat_combo(cm), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(list_col), make_all_scroll(cm, fit_h(cm, 366, 500)), TRUE, TRUE, 0);
    gtk_list_box_set_header_func(GTK_LIST_BOX(cm->all_lb), alpha_header, NULL, NULL);
    gtk_box_pack_start(GTK_BOX(middle), list_col, TRUE, TRUE, 0);
    pack_sep(middle, GTK_ORIENTATION_VERTICAL, 0);

    GtkWidget *tiles_col = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_box_pack_start(GTK_BOX(tiles_col), make_section_label(_("Favorites")), FALSE, FALSE, 0);
    cm->pinned_flow = make_flow(cols);
    gint fav_w = cm->menu_w > 0 ? scaled(cm, 90) : tile_width(cm) * cols + scaled(cm, 24);
    GtkWidget *fav_sc = make_scroll(cm->pinned_flow, fav_w, fit_h(cm, 400, 500));
    make_flow_responsive(cm, cm->pinned_flow, fav_sc, tile_width(cm), scaled(cm, 24), GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(tiles_col), fav_sc, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(middle), tiles_col, TRUE, TRUE, 0);

    finish_popup(cm, win);
    return win;
}
