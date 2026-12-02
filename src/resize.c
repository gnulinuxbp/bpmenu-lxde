/*
 * BPMenu LXDE - start menu plugin for LXPanel
 * resize.c: corner grip to resize the menu with the mouse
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

static void relax_cb(GtkWidget *w, gpointer d)
{
    gint rw, rh;
    gtk_widget_get_size_request(w, &rw, &rh);
    if (rw > 90 || rh > 60)
        gtk_widget_set_size_request(w, rw > 90 ? 90 : rw, rh > 60 ? 60 : rh);
    if (GTK_IS_CONTAINER(w)) gtk_container_forall(GTK_CONTAINER(w), relax_cb, d);
}

static void on_grip_realize(GtkWidget *w, gpointer ud)
{
    CM *cm = (CM *)ud;
    GdkWindow *gw = gtk_widget_get_window(w);
    if (!gw) return;
    gboolean diag = cm->grip_top != cm->grip_right;
    GdkCursor *c = gdk_cursor_new_from_name(gtk_widget_get_display(w), diag ? "nesw-resize" : "nwse-resize");
    if (c) {
        gdk_window_set_cursor(gw, c);
        g_object_unref(c);
    }
}

static gboolean on_grip_draw(GtkWidget *da, cairo_t *cr, gpointer ud)
{
    CM *cm = (CM *)ud;
    gdouble w = gtk_widget_get_allocated_width(da);
    gdouble h = gtk_widget_get_allocated_height(da);
    GtkStyleContext *sc = gtk_widget_get_style_context(da);
    GdkRGBA c;
    gtk_style_context_get_color(sc, gtk_style_context_get_state(sc), &c);
    cairo_set_source_rgba(cr, c.red, c.green, c.blue, 0.5);
    cairo_set_line_width(cr, 1.5);
    for (gint i = 1; i <= 3; i++) {
        gdouble o = i * w / 4.0;
        gdouble x1, y1, x2, y2;
        if (cm->grip_top && cm->grip_right) { x1 = w - o; y1 = 0; x2 = w; y2 = o; }
        else if (cm->grip_top)              { x1 = o;     y1 = 0; x2 = 0; y2 = o; }
        else if (cm->grip_right)            { x1 = w - o; y1 = h; x2 = w; y2 = h - o; }
        else                                { x1 = o;     y1 = h; x2 = 0; y2 = h - o; }
        cairo_move_to(cr, x1, y1);
        cairo_line_to(cr, x2, y2);
        cairo_stroke(cr);
    }
    return FALSE;
}

void update_grip_corner(CM *cm)
{
    if (!cm->grip || !cm->popup || !gtk_widget_get_visible(cm->popup) || cm->dragging) return;
    GdkWindow *pw = gtk_widget_get_window(cm->popup);
    GdkWindow *bw = gtk_widget_get_window(cm->panel_btn);
    if (!pw || !bw) return;
    gint px, py, bx, by;
    gdk_window_get_origin(pw, &px, &py);
    gdk_window_get_origin(bw, &bx, &by);
    GtkAllocation ba;
    gtk_widget_get_allocation(cm->panel_btn, &ba);
    gint pwid = gtk_widget_get_allocated_width(cm->popup);
    gint phei = gtk_widget_get_allocated_height(cm->popup);
    cm->grip_top = (py + phei / 2) < (by + ba.height / 2);
    cm->grip_right = (px + pwid / 2) >= (bx + ba.width / 2);
    gtk_widget_set_halign(cm->grip, cm->grip_right ? GTK_ALIGN_END : GTK_ALIGN_START);
    gtk_widget_set_valign(cm->grip, cm->grip_top ? GTK_ALIGN_START : GTK_ALIGN_END);
    on_grip_realize(cm->grip, cm);
    gtk_widget_queue_draw(cm->grip);
}

static gboolean grip_timer_cb(gpointer data)
{
    CM *cm = (CM *)data;
    cm->grip_timer = 0;
    update_grip_corner(cm);
    return G_SOURCE_REMOVE;
}

void schedule_grip_update(CM *cm)
{
    if (!cm->grip) return;
    update_grip_corner(cm);
    if (!cm->grip_timer)
        cm->grip_timer = g_timeout_add(80, grip_timer_cb, cm);
}

static gboolean on_grip_press(GtkWidget *w, GdkEventButton *ev, gpointer ud)
{
    (void)w;
    CM *cm = (CM *)ud;
    if (ev->type != GDK_BUTTON_PRESS || ev->button != 1 || !cm->popup) return FALSE;
    update_grip_corner(cm);
    gtk_container_forall(GTK_CONTAINER(cm->popup), relax_cb, NULL);
    gdk_window_get_origin(gtk_widget_get_window(cm->popup), &cm->drag_x0, &cm->drag_y0);
    cm->drag_w0 = gtk_widget_get_allocated_width(cm->popup);
    cm->drag_h0 = gtk_widget_get_allocated_height(cm->popup);
    cm->drag_px = ev->x_root;
    cm->drag_py = ev->y_root;
    cm->dragging = TRUE;
    cm->drag_moved = FALSE;
    cm->inhibit_reset = TRUE;
    return TRUE;
}

static gboolean on_grip_motion(GtkWidget *w, GdkEventMotion *ev, gpointer ud)
{
    (void)w;
    CM *cm = (CM *)ud;
    if (!cm->dragging) return FALSE;
    gdouble dx = ev->x_root - cm->drag_px;
    gdouble dy = ev->y_root - cm->drag_py;
    gint nw = cm->drag_w0 + (gint)(cm->grip_right ? dx : -dx);
    gint nh = cm->drag_h0 + (gint)(cm->grip_top ? -dy : dy);
    nw = CLAMP(nw, 240, MAX(240, cm->avail_w));
    nh = CLAMP(nh, 200, MAX(200, cm->avail_h));
    gint nx = cm->grip_right ? cm->drag_x0 : cm->drag_x0 + cm->drag_w0 - nw;
    gint ny = cm->grip_top ? cm->drag_y0 + cm->drag_h0 - nh : cm->drag_y0;
    gtk_window_resize(GTK_WINDOW(cm->popup), nw, nh);
    gtk_window_move(GTK_WINDOW(cm->popup), nx, ny);
    cm->drag_moved = TRUE;
    return TRUE;
}

static gboolean on_grip_release(GtkWidget *w, GdkEventButton *ev, gpointer ud)
{
    (void)w;
    CM *cm = (CM *)ud;
    if (ev->button != 1 || !cm->dragging) return FALSE;
    cm->dragging = FALSE;
    cm->inhibit_reset = FALSE;
    if (!cm->drag_moved || !cm->popup) return TRUE;
    gint nw = gtk_widget_get_allocated_width(cm->popup);
    gint nh = gtk_widget_get_allocated_height(cm->popup);
    gchar *kw = size_key(cm->style, "width");
    gchar *kh = size_key(cm->style, "height");
    config_set_int(kw, nw);
    config_set_int(kh, nh);
    g_free(kw);
    g_free(kh);
    cm->menu_w = nw;
    cm->menu_h = nh;
    sync_size_spin(cm, cm->spin_w, nw);
    sync_size_spin(cm, cm->spin_h, nh);
    return TRUE;
}

void attach_resize_grip(CM *cm, GtkWidget *win)
{
    if (!style_sizable(cm->style)) return;
    GtkWidget *frame = gtk_bin_get_child(GTK_BIN(win));
    if (!frame) return;
    GtkWidget *over = gtk_overlay_new();
    g_object_ref(frame);
    gtk_container_remove(GTK_CONTAINER(win), frame);
    gtk_container_add(GTK_CONTAINER(over), frame);
    g_object_unref(frame);
    gtk_container_add(GTK_CONTAINER(win), over);

    GtkWidget *eb = gtk_event_box_new();
    gtk_event_box_set_visible_window(GTK_EVENT_BOX(eb), FALSE);
    gtk_event_box_set_above_child(GTK_EVENT_BOX(eb), TRUE);
    GtkWidget *da = gtk_drawing_area_new();
    gtk_widget_set_size_request(da, scaled(cm, 12), scaled(cm, 12));
    gtk_container_add(GTK_CONTAINER(eb), da);
    gtk_widget_add_events(eb, GDK_BUTTON_PRESS_MASK);
    gtk_widget_set_halign(eb, GTK_ALIGN_END);
    gtk_widget_set_valign(eb, GTK_ALIGN_START);
    gtk_widget_set_tooltip_text(eb, _("Drag to resize"));
    g_signal_connect(da, "draw", G_CALLBACK(on_grip_draw), cm);
    g_signal_connect(eb, "realize", G_CALLBACK(on_grip_realize), cm);
    g_signal_connect(eb, "button-press-event", G_CALLBACK(on_grip_press), cm);
    gtk_widget_add_events(win, GDK_POINTER_MOTION_MASK | GDK_BUTTON_RELEASE_MASK);
    g_signal_connect(win, "motion-notify-event", G_CALLBACK(on_grip_motion), cm);
    g_signal_connect(win, "button-release-event", G_CALLBACK(on_grip_release), cm);
    gtk_overlay_add_overlay(GTK_OVERLAY(over), eb);
    cm->grip = eb;
    cm->grip_top = TRUE;
    cm->grip_right = TRUE;
}
