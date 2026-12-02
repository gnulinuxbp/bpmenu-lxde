/*
 * BPMenu LXDE - start menu plugin for LXPanel
 * popup.c: popup window lifecycle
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

gboolean popup_visible(CM *cm)
{
    if (cm->style == STYLE_CASCADE)
        return cm->cascade_menu && gtk_widget_get_visible(cm->cascade_menu);
    return cm->popup && gtk_widget_get_visible(cm->popup);
}

static void release_popup(CM *cm)
{
    gdk_seat_ungrab(gdk_display_get_default_seat(gtk_widget_get_display(cm->popup)));
    gtk_grab_remove(cm->popup);
    gtk_widget_hide(cm->popup);
}

void hide_popup(CM *cm)
{
    if (!popup_visible(cm)) return;
    if (cm->style == STYLE_CASCADE) {
        gtk_menu_popdown(GTK_MENU(cm->cascade_menu));
        return;
    }
    release_popup(cm);
    gtk_widget_unset_state_flags(cm->panel_btn, GTK_STATE_FLAG_ACTIVE);
}

void toggle_popup(CM *cm)
{
    if (popup_visible(cm))
        hide_popup(cm);
    else
        show_popup(cm);
}

void reset_view(CM *cm)
{
    cancel_source(&cm->leave_timer);
    if (cm->style != STYLE_CLASSIC) {
        reset_alt_view(cm);
        return;
    }
    close_all_views(cm);
    cm->hover_cat = NULL;
    gtk_widget_set_sensitive(cm->toggle_btn, TRUE);
}

#define GRAB_MAX_TRIES 20
#define GRAB_RETRY_MS 25

static gboolean do_pointer_grab(gpointer data)
{
    CM *cm = (CM *)data;
    cm->grab_id = 0;
    if (!gtk_widget_get_visible(cm->popup)) { cm->inhibit_reset = FALSE; return G_SOURCE_REMOVE; }
    GdkWindow *gdk_win = gtk_widget_get_window(cm->popup);
    if (gdk_win) {
        GdkSeat *seat = gdk_display_get_default_seat(gdk_window_get_display(gdk_win));
        GdkGrabStatus st = gdk_seat_grab(seat, gdk_win,
                      GDK_SEAT_CAPABILITY_ALL_POINTING | GDK_SEAT_CAPABILITY_KEYBOARD,
                      TRUE, NULL, NULL, NULL, NULL);
        if (st == GDK_GRAB_SUCCESS) {
            cm->inhibit_reset = FALSE;
            gtk_widget_grab_focus(cm->search_entry);
            return G_SOURCE_REMOVE;
        }
    }
    if (++cm->grab_tries < GRAB_MAX_TRIES)
        cm->grab_id = g_timeout_add(GRAB_RETRY_MS, do_pointer_grab, cm);
    else
        cm->inhibit_reset = FALSE;
    return G_SOURCE_REMOVE;
}

void schedule_pointer_grab(CM *cm)
{
    cancel_source(&cm->grab_id);
    cm->grab_tries = 0;
    cm->grab_id = g_idle_add(do_pointer_grab, cm);
}

void position_popup(CM *cm)
{
    if (cm->style == STYLE_FULLSCREEN) {
        GdkRectangle g;
        gdk_monitor_get_geometry(cm_monitor(cm->panel_btn), &g);
        fullscreen_prepare_bg(cm, g.width, g.height);
        gtk_window_resize(GTK_WINDOW(cm->popup), g.width, g.height);
        gtk_window_move(GTK_WINDOW(cm->popup), g.x, g.y);
        return;
    }
    lxpanel_plugin_adjust_popup_position(cm->popup, cm->panel_btn);
}

void show_popup(CM *cm)
{
    if (popup_visible(cm)) return;
    if (cm->style == STYLE_CASCADE) {
        show_cascade_menu(cm);
        return;
    }
    if (!ensure_popup(cm)) return;
    gtk_widget_set_state_flags(cm->panel_btn, GTK_STATE_FLAG_ACTIVE, FALSE);
    gtk_entry_set_text(GTK_ENTRY(cm->search_entry), "");
    reset_view(cm);
    if (cm->style == STYLE_FULLSCREEN) position_popup(cm);
    gtk_widget_show_all(cm->popup);
    if (cm->style != STYLE_FULLSCREEN) position_popup(cm);
    GdkWindow *btn_win = gtk_widget_get_window(cm->panel_btn);
    guint32 present_time = btn_win ? gdk_x11_get_server_time(btn_win) : GDK_CURRENT_TIME;
    gtk_window_present_with_time(GTK_WINDOW(cm->popup), present_time);
    gtk_widget_grab_focus(cm->search_entry);
    gtk_grab_add(cm->popup);
    schedule_pointer_grab(cm);
    schedule_grip_update(cm);
}

gboolean point_in_widget(GtkWidget *w, gdouble rx, gdouble ry)
{
    if (!w || !gtk_widget_get_realized(w)) return FALSE;
    GtkWidget *top = gtk_widget_get_toplevel(w);
    GdkWindow *tw = gtk_widget_get_window(top);
    gint x, y, ox, oy;
    if (!tw || !gtk_widget_translate_coordinates(w, top, 0, 0, &x, &y)) return FALSE;
    gdk_window_get_origin(tw, &ox, &oy);
    ox += x;
    oy += y;
    return rx >= ox && ry >= oy &&
           rx < ox + gtk_widget_get_allocated_width(w) &&
           ry < oy + gtk_widget_get_allocated_height(w);
}

gboolean pointer_inside(GtkWidget *w)
{
    if (!w || !gtk_widget_get_realized(w)) return FALSE;
    GdkDevice *ptr = gdk_seat_get_pointer(gdk_display_get_default_seat(gtk_widget_get_display(w)));
    gint mx, my;
    gdk_device_get_position(ptr, NULL, &mx, &my);
    return point_in_widget(w, mx, my);
}

gboolean on_popup_button_press(GtkWidget *popup, GdkEventButton *ev, gpointer ud)
{
    if (ev->type != GDK_BUTTON_PRESS) return FALSE;
    CM *cm = (CM *)ud;
    if (!gtk_widget_get_window(popup)) return FALSE;
    gdouble rx = ev->x_root, ry = ev->y_root;
    if (point_in_widget(cm->panel_btn, rx, ry) ||
        !point_in_widget(popup, rx, ry) ||
        (cm->style == STYLE_FULLSCREEN && cm->inner && !point_in_widget(cm->inner, rx, ry))) {
        hide_popup(cm);
        return TRUE;
    }
    return FALSE;
}

gboolean on_popup_key_press(GtkWidget *w, GdkEventKey *ev, gpointer ud)
{
    (void)w;
    CM *cm = (CM *)ud;
    if (ev->keyval == GDK_KEY_Escape  ||
        ev->keyval == GDK_KEY_Super_L ||
        ev->keyval == GDK_KEY_Super_R)
    { hide_popup(cm); return TRUE; }
    return FALSE;
}

void reset_alt_view(CM *cm)
{
    if (cm->all_lb) gtk_list_box_unselect_all(GTK_LIST_BOX(cm->all_lb));
    kb_clear(cm);
    cm->cat_filter = NULL;
    if (cm->cat_all_btn) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(cm->cat_all_btn), TRUE);
    if (cm->cat_combo) gtk_combo_box_set_active(GTK_COMBO_BOX(cm->cat_combo), 0);
    switch (cm->style) {
    case STYLE_CENTERED:
        cm->home_page = "home";
        gtk_stack_set_visible_child_name(GTK_STACK(cm->main_stack), "home");
        break;
    case STYLE_FULLSCREEN: {
        if (cm->grid_mode != GRID_ALL) fullscreen_set_mode(cm, GRID_ALL, TRUE);
        GtkAdjustment *adj = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(cm->grid_scroll));
        gtk_adjustment_set_value(adj, 0);
        break;
    }
    case STYLE_TABBED:
        cm->home_page = "fav";
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(cm->tab_first), TRUE);
        gtk_stack_set_visible_child_name(GTK_STACK(cm->main_stack), "fav");
        gtk_stack_set_visible_child_name(GTK_STACK(cm->left_stack), "cats");
        break;
    case STYLE_SIDEBAR: {
        GList *f = collect_favorites(cm);
        const gchar *k = f ? KEY_FAV : KEY_ALL;
        g_list_free(f);
        cm->home_page = "apps";
        gtk_stack_set_visible_child_name(GTK_STACK(cm->main_stack), "apps");
        select_category(cm, k);
        break;
    }
    default:
        break;
    }
}

void force_close(CM *cm)
{
    if (cm->popup) {
        if (gtk_widget_get_visible(cm->popup)) release_popup(cm);
        gtk_widget_destroy(cm->popup);
        cm->popup = NULL;
    }
    if (cm->cascade_menu) {
        gtk_menu_popdown(GTK_MENU(cm->cascade_menu));
        gtk_widget_destroy(cm->cascade_menu);
        cm->cascade_menu = NULL;
    }
    if (cm->panel_btn)
        gtk_widget_unset_state_flags(cm->panel_btn, GTK_STATE_FLAG_ACTIVE);
}

void clear_widget_ptrs(CM *cm)
{
    cm->search_entry = NULL;
    cm->left_stack = NULL;
    cm->toggle_btn = NULL;
    cm->cats_lb = NULL;
    cm->all_lb = NULL;
    cm->right_stack = NULL;
    cm->all_scroll = NULL;
    cm->cat_apps_lb = NULL;
    cm->catapps_scroll = NULL;
    cm->favorites_lb = NULL;
    cm->fav_scroll = NULL;
    cm->fav_btn = NULL;
    cm->main_stack = NULL;
    cm->home_page = NULL;
    cm->pinned_flow = NULL;
    cm->recent_flow = NULL;
    cm->grid_flow = NULL;
    cm->grid_scroll = NULL;
    cm->recent_lb = NULL;
    cm->tab_first = NULL;
    cm->inner = NULL;
    cm->cat_filter = NULL;
    cm->cat_all_btn = NULL;
    cm->cat_combo = NULL;
    cm->grip = NULL;
    cm->dragging = FALSE;
    cm->mode_btn[0] = cm->mode_btn[1] = cm->mode_btn[2] = NULL;
    cm->grid_mode = GRID_ALL;
    cm->showing_all = FALSE;
    cm->showing_favorites = FALSE;
    cm->sel_cat = NULL;
    cm->hover_cat = NULL;
    cm->inhibit_reset = FALSE;
}

GtkWidget *build_popup(CM *cm)
{
    switch (cm->style) {
    case STYLE_TILES:   return build_popup_tiles(cm);
    case STYLE_CENTERED:   return build_popup_centered(cm);
    case STYLE_FULLSCREEN:   return build_popup_fullscreen(cm);
    case STYLE_TABBED:     return build_popup_tabbed(cm);
    case STYLE_SIDEBAR: return build_popup_sidebar(cm);
    case STYLE_CASCADE:    return NULL;
    default:            return build_popup_classic(cm);
    }
}

gboolean ensure_popup(CM *cm)
{
    if (cm->style == STYLE_CASCADE) return TRUE;
    if (cm->popup) return TRUE;
    update_metrics(cm);
    cm->popup = build_popup(cm);
    if (!cm->popup) return FALSE;
    refresh_favorites(cm);
    refresh_recent(cm);
    return TRUE;
}

static gboolean prebuild_cb(gpointer data)
{
    CM *cm = (CM *)data;
    cm->prebuild_id = 0;
    if (!popup_visible(cm)) ensure_popup(cm);
    return G_SOURCE_REMOVE;
}

void schedule_prebuild(CM *cm)
{
    if (cm->prebuild_id || cm->style == STYLE_CASCADE || cm->popup) return;
    cm->prebuild_id = g_timeout_add_full(G_PRIORITY_DEFAULT_IDLE, 1500, prebuild_cb, cm, NULL);
}

void rebuild_popup(CM *cm)
{
    cancel_source(&cm->leave_timer);
    force_close(cm);
    clear_widget_ptrs(cm);
    schedule_prebuild(cm);
}

gboolean on_panel_btn_press(GtkWidget *widget, GdkEventButton *ev, gpointer ud)
{
    (void)widget;
    if (ev->type != GDK_BUTTON_PRESS || ev->button != 1) return FALSE;
    toggle_popup((CM *)ud);
    return TRUE;
}
