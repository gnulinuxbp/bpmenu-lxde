/*
 * BPMenu LXDE - start menu plugin for LXPanel
 * gridnav.c: keyboard navigation for tile grids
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

static void kb_set(CM *cm, GtkWidget *btn)
{
    if (cm->kb_btn)
        gtk_style_context_remove_class(gtk_widget_get_style_context(cm->kb_btn), "cm-kb");
    track_widget(&cm->kb_btn, btn);
    if (btn)
        gtk_style_context_add_class(gtk_widget_get_style_context(btn), "cm-kb");
}

void kb_clear(CM *cm)
{
    kb_set(cm, NULL);
}

static gint zone_cols(CM *cm, GtkWidget *flow)
{
    if (flow == cm->recent_flow) return 2;
    if (flow == cm->pinned_flow)
        return MAX(1, gtk_flow_box_get_max_children_per_line(GTK_FLOW_BOX(flow)));
    return style_cols(cm);
}

static gint nav_zones(CM *cm, GtkWidget **z)
{
    if (cm->style == STYLE_FULLSCREEN && cm->grid_flow) {
        z[0] = cm->grid_flow;
        return 1;
    }
    if (cm->style == STYLE_CENTERED && cm->main_stack && cm->pinned_flow && cm->recent_flow &&
        g_strcmp0(gtk_stack_get_visible_child_name(GTK_STACK(cm->main_stack)), "home") == 0) {
        z[0] = cm->pinned_flow;
        z[1] = cm->recent_flow;
        return 2;
    }
    return 0;
}

static GPtrArray *zone_tiles(CM *cm, GtkWidget *flow)
{
    GPtrArray *arr = g_ptr_array_new();
    GList *ch = gtk_container_get_children(GTK_CONTAINER(flow));
    for (GList *c = ch; c; c = c->next) {
        if (!filter_flow(GTK_FLOW_BOX_CHILD(c->data), cm)) continue;
        GtkWidget *w = gtk_bin_get_child(GTK_BIN(c->data));
        if (w && GTK_IS_BUTTON(w) && g_object_get_data(G_OBJECT(w), "appinfo"))
            g_ptr_array_add(arr, w);
    }
    g_list_free(ch);
    return arr;
}

static gint other_zone(GPtrArray **tiles, gint nz, gint from, gint dir)
{
    for (gint z = from + dir; z >= 0 && z < nz; z += dir)
        if (tiles[z]->len) return z;
    return -1;
}

gboolean grid_nav_key(CM *cm, GdkEventKey *ev)
{
    GtkWidget *zones[2] = { NULL, NULL };
    gint nz = nav_zones(cm, zones);
    if (!nz) return FALSE;
    guint k = ev->keyval;
    if (k == GDK_KEY_Return || k == GDK_KEY_KP_Enter) {
        if (!cm->kb_btn) return FALSE;
        gtk_button_clicked(GTK_BUTTON(cm->kb_btn));
        return TRUE;
    }
    gint dx = 0, dy = 0;
    if (k == GDK_KEY_Left || k == GDK_KEY_KP_Left) dx = -1;
    else if (k == GDK_KEY_Right || k == GDK_KEY_KP_Right) dx = 1;
    else if (k == GDK_KEY_Up || k == GDK_KEY_KP_Up) dy = -1;
    else if (k == GDK_KEY_Down || k == GDK_KEY_KP_Down) dy = 1;
    else return FALSE;
    const gchar *text = gtk_entry_get_text(GTK_ENTRY(cm->search_entry));
    if (dx && !cm->kb_btn && text && *text) return FALSE;

    GPtrArray *tiles[2] = { NULL, NULL };
    gint cz = -1, ci = -1;
    for (gint z = 0; z < nz; z++) {
        tiles[z] = zone_tiles(cm, zones[z]);
        for (guint i = 0; cm->kb_btn && i < tiles[z]->len; i++)
            if (g_ptr_array_index(tiles[z], i) == cm->kb_btn) { cz = z; ci = (gint)i; }
    }

    GtkWidget *target = NULL;
    if (cz < 0) {
        for (gint z = 0; z < nz && !target; z++)
            if (tiles[z]->len) target = g_ptr_array_index(tiles[z], 0);
    } else {
        gint cols = zone_cols(cm, zones[cz]);
        gint n = (gint)tiles[cz]->len;
        gint tz = cz, ti = ci;
        if (dx) {
            ti = ci + dx;
            if (ti < 0 || ti >= n) {
                gint oz = other_zone(tiles, nz, cz, dx);
                if (oz >= 0) {
                    tz = oz;
                    ti = dx < 0 ? (gint)tiles[oz]->len - 1 : 0;
                } else {
                    ti = ci;
                }
            }
        } else {
            ti = ci + dy * cols;
            if (ti < 0) {
                gint oz = other_zone(tiles, nz, cz, -1);
                if (oz >= 0) {
                    gint pn = (gint)tiles[oz]->len, pc = zone_cols(cm, zones[oz]);
                    tz = oz;
                    ti = MIN(((pn - 1) / pc) * pc + ci % cols, pn - 1);
                } else {
                    ti = ci;
                }
            } else if (ti >= n) {
                if (ci / cols < (n - 1) / cols) {
                    ti = n - 1;
                } else {
                    gint oz = other_zone(tiles, nz, cz, 1);
                    if (oz >= 0) {
                        tz = oz;
                        ti = MIN(ci % cols, (gint)tiles[oz]->len - 1);
                    } else {
                        ti = ci;
                    }
                }
            }
        }
        target = g_ptr_array_index(tiles[tz], ti);
    }
    for (gint z = 0; z < nz; z++) g_ptr_array_free(tiles[z], TRUE);
    if (target) {
        kb_set(cm, target);
        scroll_to_widget(target);
    }
    return TRUE;
}
