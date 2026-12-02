/*
 * BPMenu LXDE - start menu plugin for LXPanel
 * style_classic.c: Classic layout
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

void schedule_leave_timer(CM *cm)
{
    if (!cm->leave_timer)
        cm->leave_timer = g_timeout_add(200, reset_to_shortcuts_cb, cm);
}

void set_fav_active(CM *cm, gboolean active)
{
    if (!cm->fav_btn) return;
    g_signal_handlers_block_by_func(cm->fav_btn, on_fav_btn_clicked, cm);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(cm->fav_btn), active);
    g_signal_handlers_unblock_by_func(cm->fav_btn, on_fav_btn_clicked, cm);
}

void close_all_views(CM *cm)
{
    cancel_source(&cm->leave_timer);

    cm->showing_all = FALSE;
    gtk_button_set_label(GTK_BUTTON(cm->toggle_btn), _("☰  All apps"));
    gtk_stack_set_visible_child_name(GTK_STACK(cm->left_stack), "cats");

    cm->showing_favorites = FALSE;
    set_fav_active(cm, FALSE);

    cm->sel_cat = NULL;
    gtk_list_box_unselect_all(GTK_LIST_BOX(cm->cats_lb));

    gtk_stack_set_visible_child_name(GTK_STACK(cm->right_stack), "shortcuts");
}

void open_all_apps(CM *cm)
{
    close_all_views(cm);
    cm->showing_all = TRUE;
    gtk_button_set_label(GTK_BUTTON(cm->toggle_btn), _("←  Categories"));
    gtk_stack_set_visible_child_name(GTK_STACK(cm->left_stack), "all");
}

void open_favorites(CM *cm)
{
    close_all_views(cm);
    cm->showing_favorites = TRUE;
    set_fav_active(cm, TRUE);
    refresh_favorites(cm);
    gtk_stack_set_visible_child_name(GTK_STACK(cm->right_stack), "favorites");
}

void open_category(CM *cm, const gchar *key)
{
    close_all_views(cm);
    show_apps(cm, key);
    gtk_stack_set_visible_child_name(GTK_STACK(cm->right_stack), "catapps");
}

void on_cat_activated(GtkListBox *lb, GtkListBoxRow *row, gpointer ud)
{
    (void)lb;
    CM *cm = (CM *)ud;
    const gchar *key = g_object_get_data(G_OBJECT(row), "cat-key");
    if (!key) return;

    cm->hover_cat = key;

    gboolean already_open = !cm->showing_favorites && !cm->showing_all && key == cm->sel_cat;
    cancel_source(&cm->leave_timer);

    if (already_open) {
        close_all_views(cm);
        return;
    }
    open_category(cm, key);
}

void on_toggle_view(GtkButton *btn, gpointer ud)
{
    (void)btn;
    CM *cm = (CM *)ud;
    if (cm->showing_all) close_all_views(cm); else open_all_apps(cm);
}

void on_fav_btn_clicked(GtkButton *btn, gpointer ud)
{
    (void)btn;
    CM *cm = (CM *)ud;
    if (cm->showing_favorites) close_all_views(cm); else open_favorites(cm);
}

gboolean on_area_enter(GtkWidget *w, GdkEventCrossing *ev, gpointer ud)
{
    (void)w;
    if (ev->detail == GDK_NOTIFY_INFERIOR) return FALSE;
    cancel_source(&((CM *)ud)->leave_timer);
    return FALSE;
}

gboolean on_fav_enter(GtkWidget *w, GdkEventCrossing *ev, gpointer ud)
{
    on_area_enter(w, ev, ud);
    CM *cm = (CM *)ud;
    if (ev->detail != GDK_NOTIFY_INFERIOR && cm->hover_open && !cm->showing_favorites)
        open_favorites(cm);
    return FALSE;
}

gboolean on_area_leave(GtkWidget *w, GdkEventCrossing *ev, gpointer ud)
{
    (void)w;
    if (ev->detail == GDK_NOTIFY_INFERIOR) return FALSE;
    CM *cm = (CM *)ud;
    cm->hover_cat = NULL;
    if (cm->showing_all || cm->inhibit_reset || !cm->hover_open) return FALSE;
    schedule_leave_timer(cm);
    return FALSE;
}

gboolean reset_to_shortcuts_cb(gpointer ud)
{
    CM *cm = (CM *)ud;
    cm->leave_timer = 0;

    if (cm->inhibit_reset ||
        pointer_inside(cm->cats_lb) || pointer_inside(cm->catapps_scroll) ||
        pointer_inside(cm->fav_btn) || pointer_inside(cm->fav_scroll)) {
        schedule_leave_timer(cm);
        return G_SOURCE_REMOVE;
    }

    close_all_views(cm);
    return G_SOURCE_REMOVE;
}

gboolean on_cats_motion(GtkWidget *w, GdkEventMotion *ev, gpointer ud)
{
    CM *cm = (CM *)ud;

    on_applist_motion(w, ev, NULL);
    if (!cm->hover_open) return FALSE;

    GtkListBoxRow *row = gtk_list_box_get_row_at_y(GTK_LIST_BOX(w), (gint)ev->y);
    const gchar *key = row ? g_object_get_data(G_OBJECT(row), "cat-key") : NULL;
    if (!key) { cm->hover_cat = NULL; return FALSE; }

    if (key == cm->hover_cat) return FALSE;
    cm->hover_cat = key;

    cancel_source(&cm->leave_timer);
    if (key == cm->sel_cat && !cm->showing_favorites && !cm->showing_all) return FALSE;
    open_category(cm, key);
    return FALSE;
}

static void watch_hover(CM *cm, GtkWidget *w)
{
    gtk_widget_add_events(w, GDK_ENTER_NOTIFY_MASK | GDK_LEAVE_NOTIFY_MASK);
    g_signal_connect(w, "enter-notify-event", G_CALLBACK(on_area_enter), cm);
    g_signal_connect(w, "leave-notify-event", G_CALLBACK(on_area_leave), cm);
}

GtkWidget *build_popup_classic(CM *cm)
{
    GtkWidget *frame;
    GtkWidget *win = make_popup_window(&frame);
    gtk_box_pack_start(GTK_BOX(frame), make_search_entry(cm), FALSE, FALSE, 0);
    pack_sep(frame, GTK_ORIENTATION_HORIZONTAL, 0);

    GtkWidget *middle = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_box_pack_start(GTK_BOX(frame), middle, TRUE, TRUE, 0);

    GtkWidget *left_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_size_request(left_vbox, fit_w(cm, 230), -1);
    gtk_style_context_add_class(gtk_widget_get_style_context(left_vbox), "cm-left");
    gtk_box_pack_start(GTK_BOX(middle), left_vbox, TRUE, TRUE, 0);

    cm->toggle_btn = flat_btn(gtk_button_new_with_label(_("☰  All apps")));
    set_margins(cm->toggle_btn, 4, 0, 4);
    g_signal_connect(cm->toggle_btn, "clicked", G_CALLBACK(on_toggle_view), cm);
    gtk_box_pack_start(GTK_BOX(left_vbox), cm->toggle_btn, FALSE, FALSE, 0);
    pack_sep(left_vbox, GTK_ORIENTATION_HORIZONTAL, 2);

    cm->left_stack = make_stack();
    gtk_box_pack_start(GTK_BOX(left_vbox), cm->left_stack, TRUE, TRUE, 0);

    cm->cats_lb = gtk_list_box_new();
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(cm->cats_lb), GTK_SELECTION_SINGLE);
    gtk_style_context_add_class(gtk_widget_get_style_context(cm->cats_lb), "cm-list");
    g_signal_connect(cm->cats_lb, "row-activated", G_CALLBACK(on_cat_activated), cm);
    gtk_widget_add_events(cm->cats_lb, GDK_POINTER_MOTION_MASK | GDK_LEAVE_NOTIFY_MASK);
    g_signal_connect(cm->cats_lb, "motion-notify-event", G_CALLBACK(on_cats_motion), cm);
    g_signal_connect(cm->cats_lb, "leave-notify-event",  G_CALLBACK(on_area_leave),  cm);
    populate_cats_lb(cm);
    gtk_stack_add_named(GTK_STACK(cm->left_stack),
                        make_scroll(cm->cats_lb, -1, fit_h(cm, 290, 440)), "cats");
    gtk_stack_add_named(GTK_STACK(cm->left_stack),
                        make_all_scroll(cm, fit_h(cm, 290, 440)), "all");
    gtk_stack_set_visible_child_name(GTK_STACK(cm->left_stack), "cats");

    pack_sep(middle, GTK_ORIENTATION_VERTICAL, 0);

    GtkWidget *right_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_size_request(right_vbox, fit_w(cm, 230), -1);
    gtk_box_pack_start(GTK_BOX(middle), right_vbox, TRUE, TRUE, 0);

    cm->fav_btn = flat_btn(gtk_toggle_button_new());
    set_margins(cm->fav_btn, 4, 0, 4);
    GtkWidget *fav_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_pack_start(GTK_BOX(fav_box),
                       make_icon_image(gtk_icon_theme_get_default(), fav_icon_name(), cm->list_icon_px),
                       FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(fav_box), gtk_label_new(_("Favorites")), FALSE, FALSE, 0);
    gtk_container_add(GTK_CONTAINER(cm->fav_btn), fav_box);
    g_signal_connect(cm->fav_btn, "clicked", G_CALLBACK(on_fav_btn_clicked), cm);
    gtk_widget_add_events(cm->fav_btn, GDK_ENTER_NOTIFY_MASK | GDK_LEAVE_NOTIFY_MASK);
    g_signal_connect(cm->fav_btn, "enter-notify-event", G_CALLBACK(on_fav_enter), cm);
    g_signal_connect(cm->fav_btn, "leave-notify-event", G_CALLBACK(on_area_leave), cm);
    gtk_box_pack_start(GTK_BOX(right_vbox), cm->fav_btn, FALSE, FALSE, 0);
    pack_sep(right_vbox, GTK_ORIENTATION_HORIZONTAL, 2);

    cm->right_stack = make_stack();
    gtk_box_pack_start(GTK_BOX(right_vbox), cm->right_stack, TRUE, TRUE, 0);

    gtk_stack_add_named(GTK_STACK(cm->right_stack), build_right_shortcuts(cm), "shortcuts");

    cm->catapps_scroll = make_list_scroll(cm, &cm->cat_apps_lb);
    watch_hover(cm, cm->catapps_scroll);
    gtk_stack_add_named(GTK_STACK(cm->right_stack), cm->catapps_scroll, "catapps");

    cm->fav_scroll = make_list_scroll(cm, &cm->favorites_lb);
    watch_hover(cm, cm->fav_scroll);
    gtk_stack_add_named(GTK_STACK(cm->right_stack), cm->fav_scroll, "favorites");
    gtk_stack_set_visible_child_name(GTK_STACK(cm->right_stack), "shortcuts");

    pack_sep(frame, GTK_ORIENTATION_HORIZONTAL, 0);
    GtkWidget *footer = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_container_set_border_width(GTK_CONTAINER(footer), 6);
    gtk_style_context_add_class(gtk_widget_get_style_context(footer), "cm-footer");
    gtk_box_pack_start(GTK_BOX(footer),
        make_flat_button(cm, "system-run", scaled(cm, CM_ICON_SIZE_FOOTER), _("Run..."),
                         G_CALLBACK(on_run_clicked)), FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(footer),
        make_flat_button(cm, "system-shutdown", scaled(cm, CM_ICON_SIZE_FOOTER), _("Log out"),
                         G_CALLBACK(on_logout_clicked)), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(frame), footer, FALSE, FALSE, 0);

    finish_popup(cm, win);
    return win;
}
