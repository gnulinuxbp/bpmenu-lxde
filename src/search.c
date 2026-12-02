/*
 * BPMenu LXDE - start menu plugin for LXPanel
 * search.c: search entry handling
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

static gboolean app_visible(CM *cm, GAppInfo *info)
{
    const gchar *needle = gtk_entry_get_text(GTK_ENTRY(cm->search_entry));
    gboolean has = needle && *needle;
    if (!info) return !has;
    if (cm->cat_filter && !app_in_cat(info, cm->cat_filter)) return FALSE;
    return !has || app_matches(needle, info);
}

gboolean filter_all(GtkListBoxRow *row, gpointer ud)
{
    return app_visible((CM *)ud, g_object_get_data(G_OBJECT(row), "appinfo"));
}

gboolean filter_flow(GtkFlowBoxChild *child, gpointer ud)
{
    GtkWidget *w = gtk_bin_get_child(GTK_BIN(child));
    return app_visible((CM *)ud, w ? g_object_get_data(G_OBJECT(w), "appinfo") : NULL);
}

GtkListBoxRow *find_first_visible_row(GtkListBox *lb, CM *cm)
{
    for (gint i = 0; ; i++) {
        GtkListBoxRow *row = gtk_list_box_get_row_at_index(lb, i);
        if (!row) return NULL;
        if (filter_all(row, cm)) return row;
    }
}

gboolean select_first_result(gpointer data)
{
    CM *cm = (CM *)data;
    const gchar *text = gtk_entry_get_text(GTK_ENTRY(cm->search_entry));
    if (!text || !*text) return G_SOURCE_REMOVE;
    GtkListBox *lb = GTK_LIST_BOX(cm->all_lb);
    GtkListBoxRow *row = find_first_visible_row(lb, cm);
    if (row) gtk_list_box_select_row(lb, row);
    return G_SOURCE_REMOVE;
}

void on_search_changed(GtkEditable *editable, gpointer ud)
{
    (void)editable;
    CM *cm = (CM *)ud;
    const gchar *text = gtk_entry_get_text(GTK_ENTRY(cm->search_entry));
    if (cm->style != STYLE_CLASSIC) {
        search_changed_alt(cm, text);
        return;
    }
    gtk_list_box_invalidate_filter(GTK_LIST_BOX(cm->all_lb));
    if (text && *text) {

        if (!cm->showing_all) open_all_apps(cm);
        gtk_widget_set_sensitive(cm->toggle_btn, FALSE);
        gtk_list_box_unselect_all(GTK_LIST_BOX(cm->all_lb));
        g_idle_add(select_first_result, cm);
    } else {
        gtk_widget_set_sensitive(cm->toggle_btn, TRUE);
        gtk_stack_set_visible_child_name(GTK_STACK(cm->left_stack),
                                         cm->showing_all ? "all" : "cats");
        gtk_list_box_unselect_all(GTK_LIST_BOX(cm->all_lb));
    }
}

void select_relative_row(CM *cm, gint direction)
{
    GtkListBox *lb = GTK_LIST_BOX(cm->all_lb);
    GtkListBoxRow *cur = gtk_list_box_get_selected_row(lb);
    GtkListBoxRow *target = NULL;

    if (cur && filter_all(cur, cm)) {
        gint idx = gtk_list_box_row_get_index(cur);
        for (gint i = idx + direction; !target; i += direction) {
            GtkListBoxRow *row = gtk_list_box_get_row_at_index(lb, i);
            if (!row) break;
            if (filter_all(row, cm)) target = row;
        }
        if (!target) target = cur;
    } else {
        target = find_first_visible_row(lb, cm);
    }
    if (!target) return;

    gtk_list_box_select_row(lb, target);
    scroll_to_widget(GTK_WIDGET(target));
}

static gboolean list_page_active(CM *cm)
{
    if (!cm->all_lb) return FALSE;
    if (cm->style == STYLE_TILES) return TRUE;
    if (!cm->main_stack) return FALSE;
    return g_strcmp0(gtk_stack_get_visible_child_name(GTK_STACK(cm->main_stack)), "search") == 0;
}

gboolean on_search_key_press(GtkWidget *w, GdkEventKey *ev, gpointer ud)
{
    (void)w;
    CM *cm = (CM *)ud;
    if (grid_nav_key(cm, ev)) return TRUE;
    if (ev->keyval != GDK_KEY_Return && ev->keyval != GDK_KEY_KP_Enter &&
        ev->keyval != GDK_KEY_Down && ev->keyval != GDK_KEY_Up)
        return FALSE;
    const gchar *text = gtk_entry_get_text(GTK_ENTRY(cm->search_entry));
    gboolean has = text && *text;
    if (!has && !list_page_active(cm)) return FALSE;
    if (cm->style == STYLE_FULLSCREEN) {
        if (ev->keyval == GDK_KEY_Return || ev->keyval == GDK_KEY_KP_Enter) {
            GtkWidget *b = first_matching_tile(cm);
            if (b) gtk_button_clicked(GTK_BUTTON(b));
        }
        return TRUE;
    }

    if (ev->keyval == GDK_KEY_Down || ev->keyval == GDK_KEY_Up) {
        select_relative_row(cm, ev->keyval == GDK_KEY_Down ? 1 : -1);
        return TRUE;
    }

    GtkListBox *lb = GTK_LIST_BOX(cm->all_lb);
    GtkListBoxRow *row = gtk_list_box_get_selected_row(lb);
    if (!has && !row) return FALSE;
    if (!row || !filter_all(row, cm))
        row = find_first_visible_row(lb, cm);
    if (row) g_signal_emit_by_name(lb, "row-activated", row);
    return TRUE;
}

void search_changed_alt(CM *cm, const gchar *text)
{
    kb_clear(cm);
    gboolean has = text && *text;
    if (cm->style == STYLE_FULLSCREEN) {
        if (has && cm->grid_mode != GRID_ALL)
            fullscreen_set_mode(cm, GRID_ALL, TRUE);
        gtk_flow_box_invalidate_filter(GTK_FLOW_BOX(cm->grid_flow));
        return;
    }
    if (cm->all_lb) {
        gtk_list_box_invalidate_filter(GTK_LIST_BOX(cm->all_lb));
        gtk_list_box_unselect_all(GTK_LIST_BOX(cm->all_lb));
        if (has) g_idle_add(select_first_result, cm);
    }
    if (cm->main_stack && cm->home_page)
        gtk_stack_set_visible_child_name(GTK_STACK(cm->main_stack), has ? "search" : cm->home_page);
}
