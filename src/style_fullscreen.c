/*
 * BPMenu LXDE - start menu plugin for LXPanel
 * style_fullscreen.c: Fullscreen layout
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

void on_fullscreen_mode_toggled(GtkToggleButton *btn, gpointer ud)
{
    CM *cm = (CM *)ud;
    if (!gtk_toggle_button_get_active(btn)) return;
    fullscreen_set_mode(cm, GPOINTER_TO_INT(g_object_get_data(G_OBJECT(btn), "mode")), FALSE);
}

void fullscreen_set_mode(CM *cm, gint mode, gboolean sync)
{
    if (!cm->grid_flow) return;
    cm->grid_mode = mode;
    const gchar *keys[] = { KEY_ALL, KEY_FAV, KEY_RECENT };
    const gchar *empty;
    GList *list = apps_for_key(cm, keys[mode], &empty);
    fill_grid(cm, cm->grid_flow, list, tile_icon(cm), TRUE, tile_width(cm), empty);
    g_list_free(list);
    if (sync && cm->mode_btn[mode]) {
        g_signal_handlers_block_by_func(cm->mode_btn[mode], on_fullscreen_mode_toggled, cm);
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(cm->mode_btn[mode]), TRUE);
        g_signal_handlers_unblock_by_func(cm->mode_btn[mode], on_fullscreen_mode_toggled, cm);
    }
}

gchar *pcmanfm_wallpaper(void)
{
    gchar *base = g_build_filename(g_get_user_config_dir(), "pcmanfm", NULL);
    GPtrArray *cands = g_ptr_array_new_with_free_func(g_free);
    const gchar *ses = g_getenv("DESKTOP_SESSION");
    if (ses && *ses) g_ptr_array_add(cands, g_strdup(ses));
    g_ptr_array_add(cands, g_strdup("LXDE-pi"));
    g_ptr_array_add(cands, g_strdup("LXDE"));
    g_ptr_array_add(cands, g_strdup("lubuntu"));
    g_ptr_array_add(cands, g_strdup("default"));
    GDir *d = g_dir_open(base, 0, NULL);
    if (d) {
        const gchar *n;
        while ((n = g_dir_read_name(d)))
            g_ptr_array_add(cands, g_strdup(n));
        g_dir_close(d);
    }
    gchar *result = NULL;
    for (guint i = 0; i < cands->len && !result; i++) {
        for (gint mon = 0; mon < 5 && !result; mon++) {
            gchar *fn = mon < 4 ? g_strdup_printf("desktop-items-%d.conf", mon) : g_strdup("pcmanfm.conf");
            gchar *p = g_build_filename(base, (gchar *)cands->pdata[i], fn, NULL);
            GKeyFile *kf = g_key_file_new();
            if (g_key_file_load_from_file(kf, p, G_KEY_FILE_NONE, NULL)) {
                gchar *wp = g_key_file_get_string(kf, mon < 4 ? "*" : "desktop", "wallpaper", NULL);
                if (wp && *wp && g_file_test(wp, G_FILE_TEST_IS_REGULAR)) result = wp;
                else g_free(wp);
            }
            g_key_file_free(kf);
            g_free(p);
            g_free(fn);
        }
    }
    g_ptr_array_free(cands, TRUE);
    g_free(base);
    return result;
}

void fullscreen_prepare_bg(CM *cm, gint w, gint h)
{
    gchar *path = NULL;
    if (cm->fullscreen_bg_mode == BG_AUTO)
        path = pcmanfm_wallpaper();
    else if (cm->fullscreen_bg_mode == BG_CUSTOM && cm->fullscreen_bg_image)
        path = key_to_filename(cm->fullscreen_bg_image);
    if (!path) {
        g_clear_object(&cm->bg_pixbuf);
        g_free(cm->bg_key);
        cm->bg_key = NULL;
        return;
    }
    GStatBuf st;
    gint64 mt = g_stat(path, &st) == 0 ? (gint64)st.st_mtime : 0;
    gchar *key = g_strdup_printf("%s|%" G_GINT64_FORMAT "|%d|%d|%d", path, mt, w, h, cm->fullscreen_bg_blur);
    if (cm->bg_pixbuf && g_strcmp0(cm->bg_key, key) == 0) {
        g_free(key);
        g_free(path);
        return;
    }
    g_clear_object(&cm->bg_pixbuf);
    g_free(cm->bg_key);
    cm->bg_key = NULL;
    GdkPixbuf *src = gdk_pixbuf_new_from_file(path, NULL);
    if (src) {
        gint sw = gdk_pixbuf_get_width(src), sh = gdk_pixbuf_get_height(src);
        gdouble sc = MAX((gdouble)w / sw, (gdouble)h / sh);
        gint nw = MAX(w, (gint)(sw * sc + 0.5)), nh = MAX(h, (gint)(sh * sc + 0.5));
        GdkPixbuf *big = NULL;
        if (cm->fullscreen_bg_blur) {
            GdkPixbuf *small = gdk_pixbuf_scale_simple(src, MAX(nw / 24, 1), MAX(nh / 24, 1),
                                                        GDK_INTERP_BILINEAR);
            if (small) {
                big = gdk_pixbuf_scale_simple(small, nw, nh, GDK_INTERP_BILINEAR);
                g_object_unref(small);
            }
        } else {
            big = gdk_pixbuf_scale_simple(src, nw, nh, GDK_INTERP_BILINEAR);
        }
        g_object_unref(src);
        if (big) {
            cm->bg_pixbuf = gdk_pixbuf_new_subpixbuf(big, (nw - w) / 2, (nh - h) / 2, w, h);
            g_object_unref(big);
            if (cm->bg_pixbuf) {
                cm->bg_key = key;
                key = NULL;
            }
        }
    }
    g_free(key);
    g_free(path);
}

gboolean on_fullscreen_draw(GtkWidget *w, cairo_t *cr, gpointer ud)
{
    CM *cm = (CM *)ud;
    cairo_set_operator(cr, CAIRO_OPERATOR_SOURCE);
    if (cm->bg_pixbuf) {
        gdk_cairo_set_source_pixbuf(cr, cm->bg_pixbuf, 0, 0);
        cairo_paint(cr);
        cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
        cairo_set_source_rgba(cr, 0, 0, 0, cm->fullscreen_bg_dim / 100.0);
        cairo_paint(cr);
    } else {
        gboolean comp = gdk_screen_is_composited(gtk_widget_get_screen(w));
        cairo_set_source_rgba(cr, 0.07, 0.07, 0.09, comp ? cm->fullscreen_bg_dim / 100.0 : 1.0);
        cairo_paint(cr);
    }
    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
    return FALSE;
}

GtkWidget *build_popup_fullscreen(CM *cm)
{
    GtkWidget *frame;
    GtkWidget *win = make_popup_window(&frame);
    gtk_style_context_remove_class(gtk_widget_get_style_context(frame), "cm-frame");
    gtk_style_context_add_class(gtk_widget_get_style_context(win), "cm-fullscreen");
    g_signal_connect(win, "draw", G_CALLBACK(on_fullscreen_draw), cm);
    gint cols = style_cols(cm);

    GtkWidget *content = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_halign(content, GTK_ALIGN_CENTER);
    gtk_widget_set_margin_top(content, 48);
    gtk_widget_set_margin_bottom(content, 32);
    GtkWidget *over = gtk_overlay_new();
    gtk_box_pack_start(GTK_BOX(frame), over, TRUE, TRUE, 0);
    gtk_container_add(GTK_CONTAINER(over), content);
    cm->inner = content;

    GtkWidget *actions = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_widget_set_halign(actions, GTK_ALIGN_END);
    gtk_widget_set_valign(actions, GTK_ALIGN_START);
    gtk_widget_set_margin_top(actions, 14);
    gtk_widget_set_margin_end(actions, 18);
    gtk_box_pack_start(GTK_BOX(actions),
        make_flat_button(cm, "system-run", cm->list_icon_px, _("Run..."), G_CALLBACK(on_run_clicked)),
        FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(actions),
        make_flat_button(cm, "system-shutdown", cm->list_icon_px, _("Power off / Log out"),
                         G_CALLBACK(on_logout_clicked)),
        FALSE, FALSE, 0);
    gtk_overlay_add_overlay(GTK_OVERLAY(over), actions);

    GtkWidget *entry = make_search_entry(cm);
    gtk_widget_set_size_request(entry, scaled(cm, 420), -1);
    gtk_widget_set_halign(entry, GTK_ALIGN_CENTER);
    gtk_box_pack_start(GTK_BOX(content), entry, FALSE, FALSE, 0);
    GtkWidget *body = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_widget_set_halign(body, GTK_ALIGN_CENTER);
    gtk_box_pack_start(GTK_BOX(content), body, TRUE, TRUE, 0);
    gint body_h = fit_h(cm, 200, 440);
    gtk_box_pack_start(GTK_BOX(body), make_cat_chips(cm, TRUE, scaled(cm, 190), body_h), FALSE, FALSE, 0);

    cm->grid_flow = make_flow(cols);
    gtk_flow_box_set_filter_func(GTK_FLOW_BOX(cm->grid_flow), filter_flow, cm, NULL);
    cm->grid_scroll = make_scroll(cm->grid_flow, tile_width(cm) * cols + scaled(cm, 48), body_h);
    gtk_box_pack_start(GTK_BOX(body), cm->grid_scroll, TRUE, TRUE, 0);

    GtkWidget *modes = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_widget_set_halign(modes, GTK_ALIGN_CENTER);
    const gchar *names[3] = { _("All"), _("Favorites"), _("Recent") };
    GtkWidget *group = NULL;
    for (gint i = 0; i < 3; i++) {
        GtkWidget *rb = make_radio(group);
        gtk_button_set_label(GTK_BUTTON(rb), names[i]);
        if (!group) group = rb;
        g_object_set_data(G_OBJECT(rb), "mode", GINT_TO_POINTER(i));
        cm->mode_btn[i] = rb;
        gtk_box_pack_start(GTK_BOX(modes), rb, FALSE, FALSE, 0);
    }
    gtk_box_pack_start(GTK_BOX(content), modes, FALSE, FALSE, 0);

    cm->grid_mode = GRID_ALL;
    fullscreen_set_mode(cm, GRID_ALL, FALSE);
    for (gint i = 0; i < 3; i++)
        g_signal_connect(cm->mode_btn[i], "toggled", G_CALLBACK(on_fullscreen_mode_toggled), cm);

    finish_popup(cm, win);
    return win;
}
