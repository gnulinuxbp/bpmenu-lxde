/*
 * BPMenu LXDE - start menu plugin for LXPanel
 * widgets.c: shared widget builders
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

void clear_container(GtkWidget *w)
{
    GList *ch = gtk_container_get_children(GTK_CONTAINER(w));
    for (GList *c = ch; c; c = c->next)
        gtk_widget_destroy(GTK_WIDGET(c->data));
    g_list_free(ch);
}

void cancel_source(guint *id)
{
    if (*id) {
        g_source_remove(*id);
        *id = 0;
    }
}

void track_widget(GtkWidget **slot, GtkWidget *w)
{
    if (*slot) g_object_remove_weak_pointer(G_OBJECT(*slot), (gpointer *)slot);
    *slot = w;
    if (w) g_object_add_weak_pointer(G_OBJECT(w), (gpointer *)slot);
}

GtkWidget *flat_btn(GtkWidget *btn)
{
    gtk_button_set_relief(GTK_BUTTON(btn), GTK_RELIEF_NONE);
    gtk_style_context_add_class(gtk_widget_get_style_context(btn), "cm-btn");
    gtk_widget_set_can_focus(btn, FALSE);
    return btn;
}

GtkWidget *make_radio(GtkWidget *group)
{
    GtkWidget *rb = group ? gtk_radio_button_new_from_widget(GTK_RADIO_BUTTON(group))
                          : gtk_radio_button_new(NULL);
    gtk_toggle_button_set_mode(GTK_TOGGLE_BUTTON(rb), FALSE);
    return flat_btn(rb);
}

void set_margins(GtkWidget *w, gint top, gint bottom, gint side)
{
    gtk_widget_set_margin_top(w, top);
    gtk_widget_set_margin_bottom(w, bottom);
    gtk_widget_set_margin_start(w, side);
    gtk_widget_set_margin_end(w, side);
}

GtkWidget *make_stack(void)
{
    GtkWidget *st = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(st), GTK_STACK_TRANSITION_TYPE_NONE);
    return st;
}

GtkWidget *make_scroll(GtkWidget *child, gint w, gint h)
{
    GtkWidget *sc = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sc), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(sc, w, h);
    if (child) gtk_container_add(GTK_CONTAINER(sc), child);
    return sc;
}

GtkWidget *make_capped_scroll(GtkWidget *child, gint max_h)
{
    GtkWidget *sc = make_scroll(child, -1, -1);
    gtk_scrolled_window_set_propagate_natural_height(GTK_SCROLLED_WINDOW(sc), TRUE);
    gtk_scrolled_window_set_max_content_height(GTK_SCROLLED_WINDOW(sc), max_h);
    return sc;
}

void pack_sep(GtkWidget *box, GtkOrientation o, gint pad)
{
    gtk_box_pack_start(GTK_BOX(box), gtk_separator_new(o), FALSE, FALSE, pad);
}

void scroll_to_widget(GtkWidget *w)
{
    GtkWidget *sc = gtk_widget_get_ancestor(w, GTK_TYPE_SCROLLED_WINDOW);
    if (!sc) return;
    GtkWidget *vp = gtk_bin_get_child(GTK_BIN(sc));
    GtkWidget *content = GTK_IS_VIEWPORT(vp) ? gtk_bin_get_child(GTK_BIN(vp)) : vp;
    gint x, y;
    if (!content || !gtk_widget_translate_coordinates(w, content, 0, 0, &x, &y)) return;
    gtk_adjustment_clamp_page(gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(sc)),
                              y, y + gtk_widget_get_allocated_height(w));
}

GtkWidget *make_app_row(GAppInfo *info, gint icon_sz)
{
    GtkWidget *row = gtk_list_box_row_new();

    gtk_widget_set_can_focus(row, FALSE);
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(box), 4);
    GtkWidget *lbl = gtk_label_new(g_app_info_get_display_name(info));
    gtk_label_set_xalign(GTK_LABEL(lbl), 0.0);
    gtk_label_set_ellipsize(GTK_LABEL(lbl), PANGO_ELLIPSIZE_END);
    gtk_box_pack_start(GTK_BOX(box), app_icon_image(info, icon_sz), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), lbl, TRUE,  TRUE,  0);
    gtk_container_add(GTK_CONTAINER(row), box);
    g_object_set_data_full(G_OBJECT(row), "appinfo", g_object_ref(info), g_object_unref);
    const gchar *desc = g_app_info_get_description(info);
    if (desc && *desc)
        gtk_widget_set_tooltip_text(row, desc);
    return row;
}

gint style_cols(CM *cm)
{
    gint cols = cm->grid_columns > 0 ? cm->grid_columns : (cm->style == STYLE_TILES ? 3 : 6);
    gint reserve = cm->style == STYLE_TILES ? scaled(cm, 380)
                 : cm->style == STYLE_FULLSCREEN ? scaled(cm, 280) : scaled(cm, 70);
    gint budget = cm->menu_w > 0 ? cm->menu_w : (gint)(cm->avail_w * 0.95);
    gint fit = (budget - reserve) / tile_width(cm);
    return CLAMP(cols, 1, MAX(1, fit));
}

gint tile_width(CM *cm)
{
    if (cm->style == STYLE_TILES) return scaled(cm, 96);
    if (cm->style == STYLE_FULLSCREEN) return scaled(cm, 120);
    return scaled(cm, 88);
}

gint tile_icon(CM *cm)
{
    if (cm->style == STYLE_TILES) return scaled(cm, 40);
    if (cm->style == STYLE_FULLSCREEN) return scaled(cm, 64);
    return scaled(cm, 32);
}

gint recent_tile_width(CM *cm)
{
    return (tile_width(cm) * style_cols(cm)) / 2 - 6;
}

void fill_app_listbox(CM *cm, GtkListBox *lb, GList *apps, const gchar *empty, gint margin)
{
    clear_container(GTK_WIDGET(lb));
    if (!apps) {
        GtkWidget *row = gtk_list_box_row_new();
        GtkWidget *lbl = gtk_label_new(empty);
        gtk_widget_set_margin_top(lbl, margin);
        gtk_widget_set_sensitive(lbl, FALSE);
        gtk_container_add(GTK_CONTAINER(row), lbl);
        gtk_list_box_row_set_activatable(GTK_LIST_BOX_ROW(row), FALSE);
        gtk_widget_set_can_focus(row, FALSE);
        gtk_list_box_insert(lb, row, -1);
    } else {
        for (GList *it = apps; it; it = it->next)
            gtk_list_box_insert(lb, make_app_row(G_APP_INFO(it->data), cm->list_icon_px), -1);
    }
    gtk_widget_show_all(GTK_WIDGET(lb));
}

GtkWidget *make_tile(CM *cm, GAppInfo *info, gint icon_sz, gboolean vertical, gint width)
{
    GtkWidget *btn = flat_btn(gtk_button_new());
    GtkWidget *box = gtk_box_new(vertical ? GTK_ORIENTATION_VERTICAL : GTK_ORIENTATION_HORIZONTAL,
                                 vertical ? 4 : 8);
    gtk_container_set_border_width(GTK_CONTAINER(box), 4);
    GtkWidget *img = app_icon_image(info, icon_sz);
    GtkWidget *lbl = gtk_label_new(g_app_info_get_display_name(info));
    gtk_label_set_ellipsize(GTK_LABEL(lbl), PANGO_ELLIPSIZE_END);
    gtk_label_set_max_width_chars(GTK_LABEL(lbl), 1);
    if (vertical) {
        gtk_box_pack_start(GTK_BOX(box), img, FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(box), lbl, FALSE, FALSE, 0);
    } else {
        gtk_label_set_xalign(GTK_LABEL(lbl), 0.0);
        gtk_box_pack_start(GTK_BOX(box), img, FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(box), lbl, TRUE, TRUE, 0);
    }
    gtk_container_add(GTK_CONTAINER(btn), box);
    gtk_widget_set_size_request(btn, width, -1);
    g_object_set_data_full(G_OBJECT(btn), "appinfo", g_object_ref(info), g_object_unref);
    const gchar *desc = g_app_info_get_description(info);
    if (desc && *desc)
        gtk_widget_set_tooltip_text(btn, desc);
    g_signal_connect(btn, "clicked", G_CALLBACK(on_app_launch), cm);
    g_signal_connect(btn, "button-press-event", G_CALLBACK(on_tile_press), cm);
    return btn;
}

GtkWidget *make_flow(gint cols)
{
    GtkWidget *flow = gtk_flow_box_new();
    gtk_flow_box_set_selection_mode(GTK_FLOW_BOX(flow), GTK_SELECTION_NONE);
    gtk_flow_box_set_homogeneous(GTK_FLOW_BOX(flow), TRUE);
    gtk_flow_box_set_min_children_per_line(GTK_FLOW_BOX(flow), 1);
    gtk_flow_box_set_max_children_per_line(GTK_FLOW_BOX(flow), cols);
    gtk_widget_set_valign(flow, GTK_ALIGN_START);
    return flow;
}

typedef struct { GtkWidget *flow; gint cols; } ColsJob;

static gboolean set_cols_idle(gpointer data)
{
    ColsJob *j = (ColsJob *)data;
    if (GTK_IS_FLOW_BOX(j->flow))
        gtk_flow_box_set_max_children_per_line(GTK_FLOW_BOX(j->flow), j->cols);
    g_object_unref(j->flow);
    g_free(j);
    return G_SOURCE_REMOVE;
}

static void on_responsive_allocate(GtkWidget *sc, GdkRectangle *a, gpointer ud)
{
    CM *cm = (CM *)ud;
    GtkWidget *flow = g_object_get_data(G_OBJECT(sc), "resp-flow");
    gint tw = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(sc), "resp-tile-w"));
    gint reserve = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(sc), "resp-reserve"));
    if (!flow || tw <= 0) return;
    gint fit = (a->width - reserve) / tw;
    gint cap = cm->grid_columns > 0 ? cm->grid_columns : 12;
    gint cols = CLAMP(fit, 1, cap);
    if (cols == gtk_flow_box_get_max_children_per_line(GTK_FLOW_BOX(flow))) return;
    ColsJob *j = g_new(ColsJob, 1);
    j->flow = g_object_ref(flow);
    j->cols = cols;
    g_idle_add(set_cols_idle, j);
}

void make_flow_responsive(CM *cm, GtkWidget *flow, GtkWidget *scroll, gint tile_w, gint reserve,
                          GtkAlign align)
{
    g_object_set_data(G_OBJECT(scroll), "resp-flow", flow);
    g_object_set_data(G_OBJECT(scroll), "resp-tile-w", GINT_TO_POINTER(tile_w));
    g_object_set_data(G_OBJECT(scroll), "resp-reserve", GINT_TO_POINTER(reserve));
    gtk_widget_set_halign(flow, align);
    g_signal_connect(scroll, "size-allocate", G_CALLBACK(on_responsive_allocate), cm);
}

void fill_grid(CM *cm, GtkWidget *flow, GList *apps, gint icon_sz,
                      gboolean vertical, gint width, const gchar *empty)
{
    clear_container(flow);
    if (!apps) {
        if (empty) {
            GtkWidget *lbl = gtk_label_new(empty);
            gtk_widget_set_sensitive(lbl, FALSE);
            gtk_widget_set_margin_top(lbl, 6);
            gtk_flow_box_insert(GTK_FLOW_BOX(flow), lbl, -1);
        }
    } else {
        for (GList *it = apps; it; it = it->next)
            gtk_flow_box_insert(GTK_FLOW_BOX(flow),
                                make_tile(cm, G_APP_INFO(it->data), icon_sz, vertical, width), -1);
    }
    gtk_widget_show_all(flow);
}

GtkWidget *first_matching_tile(CM *cm)
{
    GtkWidget *found = NULL;
    GList *ch = gtk_container_get_children(GTK_CONTAINER(cm->grid_flow));
    for (GList *c = ch; c && !found; c = c->next) {
        if (!filter_flow(GTK_FLOW_BOX_CHILD(c->data), cm)) continue;
        GtkWidget *w = gtk_bin_get_child(GTK_BIN(c->data));
        if (w && GTK_IS_BUTTON(w)) found = w;
    }
    g_list_free(ch);
    return found;
}

void show_apps(CM *cm, const gchar *key)
{
    cm->sel_cat = key;
    const gchar *empty;
    GList *list = apps_for_key(cm, key, &empty);
    fill_app_listbox(cm, GTK_LIST_BOX(cm->cat_apps_lb), list, empty, 12);
    g_list_free(list);
}

void select_category(CM *cm, const gchar *key)
{
    for (gint i = 0; ; i++) {
        GtkListBoxRow *row = gtk_list_box_get_row_at_index(GTK_LIST_BOX(cm->cats_lb), i);
        if (!row) break;
        if ((const gchar *)g_object_get_data(G_OBJECT(row), "cat-key") == key) {
            gtk_list_box_select_row(GTK_LIST_BOX(cm->cats_lb), row);
            break;
        }
    }
    show_apps(cm, key);
}

GtkWidget *make_flat_button(CM *cm, const gchar *icon, gint icon_px, const gchar *label, GCallback cb)
{
    GtkWidget *btn = flat_btn(gtk_button_new());
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(box), 4);
    gtk_box_pack_start(GTK_BOX(box), make_icon_image(gtk_icon_theme_get_default(), icon, icon_px),
                       FALSE, FALSE, 0);
    GtkWidget *lbl = gtk_label_new(label);
    gtk_label_set_xalign(GTK_LABEL(lbl), 0.0);
    gtk_box_pack_start(GTK_BOX(box), lbl, TRUE, TRUE, 0);
    gtk_container_add(GTK_CONTAINER(btn), box);
    g_signal_connect(btn, "clicked", cb, cm);
    return btn;
}

GtkWidget *make_action_btn(CM *cm, const gchar *icon, gint px, const gchar *tip, GCallback cb)
{
    GtkWidget *btn = flat_btn(gtk_button_new());
    gtk_widget_set_tooltip_text(btn, tip);
    gtk_container_add(GTK_CONTAINER(btn),
                      make_icon_image(gtk_icon_theme_get_default(), icon, scaled(cm, px)));
    g_signal_connect(btn, "clicked", cb, cm);
    return btn;
}

GtkWidget *build_right_shortcuts(CM *cm)
{
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    for (guint i = 0; cm->shortcuts && i < cm->shortcuts->len; i++) {
        const Shortcut *s = g_ptr_array_index(cm->shortcuts, i);
        gchar *uri = shortcut_uri(s);
        if (!uri) continue;
        GtkWidget *btn = make_flat_button(cm, s->icon, cm->list_icon_px, s->label,
                                          G_CALLBACK(on_shortcut_clicked));
        g_object_set_data_full(G_OBJECT(btn), "uri", uri, g_free);
        gtk_box_pack_start(GTK_BOX(vbox), btn, FALSE, FALSE, 0);
    }
    return make_capped_scroll(vbox, scaled(cm, 320));
}

void apply_css(void)
{
    static gboolean done = FALSE;
    if (done) return;
    done = TRUE;
    GtkCssProvider *p = gtk_css_provider_new();
    gtk_css_provider_load_from_data(p,
        ".cm-frame {"
        "  background-color: @theme_bg_color;"
        "  border-radius: 8px;"
        "  border: 1px solid alpha(@theme_fg_color, 0.18);"
        "}"
        ".cm-left { background-color: shade(@theme_bg_color, 0.94); }"
        ".cm-footer {"
        "  background-color: shade(@theme_bg_color, 0.90);"
        "  border-radius: 0 0 8px 8px;"
        "}"
        ".cm-panel-btn { padding: 0; margin: 0; min-width: 0; min-height: 0;"
        "  background: transparent; border: none; box-shadow: none; }"
        ".cm-panel-btn:hover { background: transparent; }"
        ".cm-panel-btn:active { background: transparent; }"
        ".cm-panel-btn:checked { background: transparent; }"
        ".cm-panel-btn image { padding: 0; margin: 0; -gtk-icon-style: regular; }"

        ".cm-btn { background-image: none; box-shadow: none; }"
        ".cm-list row:selected, .cm-btn:hover, .cm-btn:checked, .cm-btn.cm-kb,"
        ".cm-ctxmenu menuitem:hover, .cm-ctxmenu menuitem:selected {"
        "  background-image: none;"
        "  background-color: alpha(@theme_fg_color, 0.08);"
        "  box-shadow: inset 0 0 0 2px alpha(@theme_fg_color, 0.4);"
        "}"
        ".cm-list row:selected { border-radius: 4px; }"
        ".cm-list row:selected, .cm-ctxmenu menuitem:hover, .cm-ctxmenu menuitem:selected {"
        "  color: @theme_fg_color;"
        "}"
        ".cm-list row:selected:focus { outline: none; }"
        ".cm-section { font-weight: bold; }"
        ".cm-fullscreen { background-color: transparent; background-image: none; }"
        ".cm-fullscreen label { color: #ffffff; }"
        ".cm-fullscreen .cm-btn:hover, .cm-fullscreen .cm-btn:checked,"
        ".cm-fullscreen .cm-btn.cm-kb {"
        "  background-image: none;"
        "  background-color: rgba(255, 255, 255, 0.16);"
        "  box-shadow: inset 0 0 0 2px rgba(255, 255, 255, 0.45);"
        "}", -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),
        GTK_STYLE_PROVIDER(p), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(p);
}

void add_cat_row(CM *cm, const gchar *key, const gchar *icon, const gchar *label)
{
    GtkIconTheme *th = gtk_icon_theme_get_default();
    GtkWidget *row = gtk_list_box_row_new();
    gtk_widget_set_can_focus(row, FALSE);
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(box), 4);
    gtk_box_pack_start(GTK_BOX(box), make_icon_image(th, icon, cm->list_icon_px), FALSE, FALSE, 0);
    GtkWidget *lbl = gtk_label_new(label);
    gtk_label_set_xalign(GTK_LABEL(lbl), 0.0);
    gtk_box_pack_start(GTK_BOX(box), lbl, TRUE, TRUE, 0);
    gtk_container_add(GTK_CONTAINER(row), box);
    g_object_set_data(G_OBJECT(row), "cat-key", (gpointer)key);
    gtk_list_box_insert(GTK_LIST_BOX(cm->cats_lb), row, -1);
}

void populate_cats_lb(CM *cm)
{
    GtkIconTheme *th = gtk_icon_theme_get_default();
    if (cm->style == STYLE_SIDEBAR) {
        add_cat_row(cm, KEY_FAV, fav_icon_name(), _("Favorites"));
        add_cat_row(cm, KEY_RECENT, recent_icon_name(), _("Recent"));
        add_cat_row(cm, KEY_ALL, pick_icon(th, "view-list", "view-grid", "folder"),
                    _("All applications"));
    }
    GPtrArray *sorted_cats = sorted_categories(cm);
    for (guint ci = 0; ci < sorted_cats->len; ci++) {
        const Cat *cat = g_ptr_array_index(sorted_cats, ci);
        add_cat_row(cm, cat->key, cat->icon, _(cat->label_en));
    }
    g_ptr_array_free(sorted_cats, TRUE);
    gtk_widget_show_all(cm->cats_lb);
}

void populate_all_lb(CM *cm)
{
    for (GList *it = cm->all_apps; it; it = it->next)
        gtk_list_box_insert(GTK_LIST_BOX(cm->all_lb),
                            make_app_row(G_APP_INFO(it->data), cm->list_icon_px), -1);
    gtk_widget_show_all(cm->all_lb);
}

gboolean on_applist_motion(GtkWidget *w, GdkEventMotion *ev, gpointer ud)
{
    (void)ud;
    GtkListBoxRow *row = gtk_list_box_get_row_at_y(GTK_LIST_BOX(w), (gint)ev->y);
    if (row)
        gtk_list_box_select_row(GTK_LIST_BOX(w), row);
    else
        gtk_list_box_unselect_all(GTK_LIST_BOX(w));
    return FALSE;
}

gboolean on_applist_leave(GtkWidget *w, GdkEventCrossing *ev, gpointer ud)
{
    (void)ud;
    if (ev->detail == GDK_NOTIFY_INFERIOR) return FALSE;
    gtk_list_box_unselect_all(GTK_LIST_BOX(w));
    return FALSE;
}

GtkWidget *make_section_label(const gchar *text)
{
    GtkWidget *lbl = gtk_label_new(text);
    gtk_label_set_xalign(GTK_LABEL(lbl), 0.0);
    gtk_style_context_add_class(gtk_widget_get_style_context(lbl), "cm-section");
    gtk_widget_set_margin_top(lbl, 6);
    gtk_widget_set_margin_bottom(lbl, 4);
    gtk_widget_set_margin_start(lbl, 4);
    return lbl;
}

GtkWidget *make_user_bar(CM *cm, gboolean actions)
{
    GtkIconTheme *th = gtk_icon_theme_get_default();
    GtkWidget *bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(bar), 8);
    const gchar *icon = gtk_icon_theme_has_icon(th, "avatar-default") ? "avatar-default" : "system-users";
    gtk_box_pack_start(GTK_BOX(bar), make_icon_image(th, icon, scaled(cm, 28)), FALSE, FALSE, 0);
    const gchar *name = g_get_real_name();
    if (!name || !*name || g_strcmp0(name, "Unknown") == 0) name = g_get_user_name();
    GtkWidget *lbl = gtk_label_new(name);
    gtk_label_set_ellipsize(GTK_LABEL(lbl), PANGO_ELLIPSIZE_END);
    gtk_style_context_add_class(gtk_widget_get_style_context(lbl), "cm-section");
    gtk_box_pack_start(GTK_BOX(bar), lbl, FALSE, FALSE, 0);
    if (actions) {
        gtk_box_pack_end(GTK_BOX(bar),
            make_action_btn(cm, "system-shutdown", CM_ICON_SIZE_FOOTER, _("Log out"),
                            G_CALLBACK(on_logout_clicked)),
            FALSE, FALSE, 0);
        gtk_box_pack_end(GTK_BOX(bar),
            make_action_btn(cm, "system-run", CM_ICON_SIZE_FOOTER, _("Run..."),
                            G_CALLBACK(on_run_clicked)),
            FALSE, FALSE, 0);
    }
    return bar;
}

GtkWidget *make_search_entry(CM *cm)
{
    cm->search_entry = gtk_search_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(cm->search_entry), _("Search programs..."));
    set_margins(cm->search_entry, 6, 6, 8);
    g_signal_connect(cm->search_entry, "changed",         G_CALLBACK(on_search_changed),  cm);
    g_signal_connect(cm->search_entry, "key-press-event", G_CALLBACK(on_search_key_press), cm);
    return cm->search_entry;
}

GtkWidget *make_list_scroll(CM *cm, GtkWidget **lb_out)
{
    GtkWidget *lb = gtk_list_box_new();
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(lb), GTK_SELECTION_SINGLE);
    gtk_style_context_add_class(gtk_widget_get_style_context(lb), "cm-list");
    g_signal_connect(lb, "row-activated",      G_CALLBACK(on_app_activated),      cm);
    g_signal_connect(lb, "button-press-event", G_CALLBACK(on_listbox_right_click), cm);
    gtk_widget_add_events(lb, GDK_POINTER_MOTION_MASK | GDK_LEAVE_NOTIFY_MASK);
    g_signal_connect(lb, "motion-notify-event", G_CALLBACK(on_applist_motion), NULL);
    g_signal_connect(lb, "leave-notify-event",  G_CALLBACK(on_applist_leave),  NULL);
    *lb_out = lb;
    return make_scroll(lb, -1, -1);
}

GtkWidget *make_all_scroll(CM *cm, gint h)
{
    GtkWidget *sc = make_list_scroll(cm, &cm->all_lb);
    cm->all_scroll = sc;
    gtk_widget_set_size_request(sc, -1, h);
    gtk_list_box_set_filter_func(GTK_LIST_BOX(cm->all_lb), filter_all, cm, NULL);
    populate_all_lb(cm);
    return sc;
}

void on_alt_cat_activated(GtkListBox *lb, GtkListBoxRow *row, gpointer ud)
{
    (void)lb;
    CM *cm = (CM *)ud;
    const gchar *key = g_object_get_data(G_OBJECT(row), "cat-key");
    if (!key) return;
    show_apps(cm, key);
    if (cm->style != STYLE_SIDEBAR)
        gtk_stack_set_visible_child_name(GTK_STACK(cm->left_stack), "catapps");
}

gboolean on_sb_cats_motion(GtkWidget *w, GdkEventMotion *ev, gpointer ud)
{
    CM *cm = (CM *)ud;
    if (!cm->hover_open) return FALSE;
    GtkListBoxRow *row = gtk_list_box_get_row_at_y(GTK_LIST_BOX(w), (gint)ev->y);
    if (!row) return FALSE;
    const gchar *key = g_object_get_data(G_OBJECT(row), "cat-key");
    if (!key || key == cm->sel_cat) return FALSE;
    gtk_list_box_select_row(GTK_LIST_BOX(w), row);
    show_apps(cm, key);
    return FALSE;
}

GtkWidget *make_cats_scroll(CM *cm, gboolean sidebar, gint h)
{
    cm->cats_lb = gtk_list_box_new();
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(cm->cats_lb), GTK_SELECTION_SINGLE);
    gtk_style_context_add_class(gtk_widget_get_style_context(cm->cats_lb), "cm-list");
    g_signal_connect(cm->cats_lb, "row-activated", G_CALLBACK(on_alt_cat_activated), cm);
    gtk_widget_add_events(cm->cats_lb, GDK_POINTER_MOTION_MASK | GDK_LEAVE_NOTIFY_MASK);
    if (sidebar) {
        g_signal_connect(cm->cats_lb, "motion-notify-event", G_CALLBACK(on_sb_cats_motion), cm);
    } else {
        g_signal_connect(cm->cats_lb, "motion-notify-event", G_CALLBACK(on_applist_motion), NULL);
        g_signal_connect(cm->cats_lb, "leave-notify-event",  G_CALLBACK(on_applist_leave),  NULL);
    }
    GtkWidget *sc = make_scroll(cm->cats_lb, -1, h);
    populate_cats_lb(cm);
    return sc;
}

GtkWidget *make_popup_window(GtkWidget **frame_out)
{
    GtkWidget *win = gtk_window_new(GTK_WINDOW_POPUP);
    gtk_window_set_decorated(GTK_WINDOW(win), FALSE);
    gtk_window_set_skip_taskbar_hint(GTK_WINDOW(win), TRUE);
    gtk_window_set_skip_pager_hint(GTK_WINDOW(win), TRUE);
    gtk_window_set_type_hint(GTK_WINDOW(win), GDK_WINDOW_TYPE_HINT_POPUP_MENU);
    GdkVisual *visual = gdk_screen_get_rgba_visual(gtk_widget_get_screen(win));
    if (visual) gtk_widget_set_visual(win, visual);
    GtkWidget *frame = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_style_context_add_class(gtk_widget_get_style_context(frame), "cm-frame");
    gtk_container_add(GTK_CONTAINER(win), frame);
    *frame_out = frame;
    return win;
}

void finish_popup(CM *cm, GtkWidget *win)
{
    apply_menu_size(cm, win);
    attach_resize_grip(cm, win);
    gtk_widget_add_events(win, GDK_BUTTON_PRESS_MASK);
    g_signal_connect(win, "button-press-event", G_CALLBACK(on_popup_button_press), cm);
    g_signal_connect(win, "key-press-event",    G_CALLBACK(on_popup_key_press),    cm);
}

void alpha_header(GtkListBoxRow *row, GtkListBoxRow *before, gpointer ud)
{
    (void)ud;
    GAppInfo *info = G_APP_INFO(g_object_get_data(G_OBJECT(row), "appinfo"));
    if (!info) {
        gtk_list_box_row_set_header(row, NULL);
        return;
    }
    gunichar c = g_unichar_toupper(g_utf8_get_char(g_app_info_get_display_name(info)));
    if (before) {
        GAppInfo *bi = G_APP_INFO(g_object_get_data(G_OBJECT(before), "appinfo"));
        if (bi && g_unichar_toupper(g_utf8_get_char(g_app_info_get_display_name(bi))) == c) {
            gtk_list_box_row_set_header(row, NULL);
            return;
        }
    }
    gchar buf[8];
    gint n = g_unichar_to_utf8(c, buf);
    buf[n] = '\0';
    GtkWidget *lbl = make_section_label(buf);
    gtk_widget_show(lbl);
    gtk_list_box_row_set_header(row, lbl);
}

GtkWidget *make_tab(CM *cm, GtkWidget *group, const gchar *icon, const gchar *label, const gchar *page)
{
    GtkWidget *tab = make_radio(group);
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    gtk_box_pack_start(GTK_BOX(box), make_icon_image(gtk_icon_theme_get_default(), icon, scaled(cm, 22)), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), gtk_label_new(label), FALSE, FALSE, 0);
    gtk_container_add(GTK_CONTAINER(tab), box);
    g_object_set_data(G_OBJECT(tab), "page", (gpointer)page);
    g_signal_connect(tab, "toggled", G_CALLBACK(on_tabbed_tab_toggled), cm);
    return tab;
}

void set_cat_filter(CM *cm, const gchar *key)
{
    cm->cat_filter = key;
    kb_clear(cm);
    if (cm->all_lb) gtk_list_box_invalidate_filter(GTK_LIST_BOX(cm->all_lb));
    if (cm->grid_flow) gtk_flow_box_invalidate_filter(GTK_FLOW_BOX(cm->grid_flow));
}

void on_chip_toggled(GtkToggleButton *btn, gpointer ud)
{
    gboolean active = gtk_toggle_button_get_active(btn);
    GtkWidget *lbl = g_object_get_data(G_OBJECT(btn), "chip-label");
    if (lbl) gtk_widget_set_visible(lbl, active);
    if (!active) return;
    set_cat_filter((CM *)ud, g_object_get_data(G_OBJECT(btn), "cat-key"));
}

static GtkWidget *make_chip(CM *cm, GtkWidget *group, const gchar *icon, const gchar *label,
                            const gchar *key, gboolean compact)
{
    GtkWidget *chip = make_radio(group);
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    if (icon)
        gtk_box_pack_start(GTK_BOX(box), make_icon_image(gtk_icon_theme_get_default(), icon, scaled(cm, 16)),
                           FALSE, FALSE, 0);
    GtkWidget *lbl = gtk_label_new(label);
    gtk_box_pack_start(GTK_BOX(box), lbl, FALSE, FALSE, 0);
    gtk_container_add(GTK_CONTAINER(chip), box);
    if (!compact)
        gtk_widget_set_halign(box, GTK_ALIGN_START);
    if (compact && icon) {
        gtk_widget_set_tooltip_text(chip, label);
        gtk_widget_set_no_show_all(lbl, TRUE);
        gtk_widget_set_visible(lbl, FALSE);
        g_object_set_data(G_OBJECT(chip), "chip-label", lbl);
    }
    g_object_set_data(G_OBJECT(chip), "cat-key", (gpointer)key);
    g_signal_connect(chip, "toggled", G_CALLBACK(on_chip_toggled), cm);
    return chip;
}

GtkWidget *make_cat_chips(CM *cm, gboolean vertical, gint w, gint h)
{
    GtkWidget *box = gtk_box_new(vertical ? GTK_ORIENTATION_VERTICAL : GTK_ORIENTATION_HORIZONTAL,
                                 vertical ? 2 : 4);
    gtk_container_set_border_width(GTK_CONTAINER(box), 4);
    GtkWidget *all = make_chip(cm, NULL, NULL, _("All"), NULL, !vertical);
    cm->cat_all_btn = all;
    gtk_box_pack_start(GTK_BOX(box), all, FALSE, FALSE, 0);
    GPtrArray *cats = sorted_categories(cm);
    for (guint i = 0; i < cats->len; i++) {
        const Cat *cat = g_ptr_array_index(cats, i);
        gtk_box_pack_start(GTK_BOX(box), make_chip(cm, all, cat->icon, _(cat->label_en), cat->key, !vertical),
                           FALSE, FALSE, 0);
    }
    g_ptr_array_free(cats, TRUE);
    if (vertical)
        return make_scroll(box, w, h);
    GtkWidget *sc = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sc), GTK_POLICY_AUTOMATIC, GTK_POLICY_NEVER);
    gtk_scrolled_window_set_propagate_natural_height(GTK_SCROLLED_WINDOW(sc), TRUE);
    gtk_widget_set_size_request(sc, w, h);
    gtk_container_add(GTK_CONTAINER(sc), box);
    return sc;
}

void on_cat_combo_changed(GtkComboBox *combo, gpointer ud)
{
    const gchar *id = gtk_combo_box_get_active_id(combo);
    const gchar *key = NULL;
    if (id && *id)
        for (gint i = 0; CATS[i].key; i++)
            if (g_strcmp0(CATS[i].key, id) == 0) key = CATS[i].key;
    set_cat_filter((CM *)ud, key);
}

GtkWidget *make_cat_combo(CM *cm)
{
    GtkWidget *combo = gtk_combo_box_text_new();
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), "", _("All categories"));
    GPtrArray *cats = sorted_categories(cm);
    for (guint i = 0; i < cats->len; i++) {
        const Cat *cat = g_ptr_array_index(cats, i);
        gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), cat->key, _(cat->label_en));
    }
    g_ptr_array_free(cats, TRUE);
    gtk_combo_box_set_active(GTK_COMBO_BOX(combo), 0);
    set_margins(combo, 0, 6, 8);
    g_signal_connect(combo, "changed", G_CALLBACK(on_cat_combo_changed), cm);
    cm->cat_combo = combo;
    return combo;
}
