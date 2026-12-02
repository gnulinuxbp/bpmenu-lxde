/*
 * BPMenu LXDE - start menu plugin for LXPanel
 * settings.c: configuration dialog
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

void on_icon_chooser_file_set(GtkFileChooserButton *chooser, gpointer ud)
{
    CM *cm = (CM *)ud;
    gchar *fn = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(chooser));
    if (!fn) return;
    gchar *fn_key = filename_to_key(fn);
    config_set_str("icon_path", fn_key);
    g_free(fn_key);
    gint sz = cm->icon_size > 0 ? cm->icon_size : 24;
    GdkPixbuf *pb = load_scaled_pixbuf(fn, sz);
    if (pb) {
        gtk_image_set_from_pixbuf(GTK_IMAGE(cm->panel_img), pb);
        g_object_unref(pb);
        gtk_widget_queue_draw(cm->panel_img);
        gtk_widget_queue_draw(cm->panel_btn);
    } else {
        g_warning("bpmenu-lxde: no se pudo cargar el ícono elegido (%s); se mantiene el anterior", fn);
    }
    g_free(fn);
}

void on_hotkey_check_toggled(GtkToggleButton *btn, gpointer ud)
{
    CM *cm = (CM *)ud;
    cm->hotkey_enabled = gtk_toggle_button_get_active(btn);
    config_set_bool("hotkey_enabled", cm->hotkey_enabled);
    if (cm->hotkey_enabled)
        grab_super(cm);
    else
        ungrab_super(cm);
}

void reload_and_rebuild(CM *cm)
{
    GKeyFile *kf = config_load();
    load_settings(cm, kf);
    g_key_file_free(kf);
    rebuild_popup(cm);
}

void sync_size_spin(CM *cm, GtkWidget *spin, gint val)
{
    if (!spin) return;
    g_signal_handlers_block_by_func(spin, on_int_spin_changed, cm);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin), val);
    g_signal_handlers_unblock_by_func(spin, on_int_spin_changed, cm);
    gtk_widget_set_sensitive(spin, style_sizable(cm->style));
}

void on_style_combo_changed(GtkComboBox *combo, gpointer ud)
{
    CM *cm = (CM *)ud;
    gint idx = gtk_combo_box_get_active(combo);
    if (idx < 0 || idx >= STYLE_COUNT) return;
    config_set_str("style", STYLES[idx].key);
    reload_and_rebuild(cm);
    GtkWidget *gb = g_object_get_data(G_OBJECT(combo), "fullscreen-box");
    if (gb) gtk_widget_set_sensitive(gb, cm->style == STYLE_FULLSCREEN);
    sync_size_spin(cm, cm->spin_w, cm->menu_w);
    sync_size_spin(cm, cm->spin_h, cm->menu_h);
}

void on_fullscreen_bg_combo_changed(GtkComboBox *combo, gpointer ud)
{
    gint idx = gtk_combo_box_get_active(combo);
    config_set_str("fullscreen_bg", idx == 1 ? "custom" : idx == 2 ? "solid" : "auto");
    reload_and_rebuild((CM *)ud);
}

void on_fullscreen_img_set(GtkFileChooserButton *chooser, gpointer ud)
{
    CM *cm = (CM *)ud;
    gchar *fn = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(chooser));
    if (!fn) return;
    gchar *key = filename_to_key(fn);
    config_set_str("fullscreen_bg_image", key);
    config_set_str("fullscreen_bg", "custom");
    g_free(key);
    g_free(fn);
    GtkWidget *combo = g_object_get_data(G_OBJECT(chooser), "combo");
    if (combo) {
        g_signal_handlers_block_by_func(combo, on_fullscreen_bg_combo_changed, cm);
        gtk_combo_box_set_active(GTK_COMBO_BOX(combo), 1);
        g_signal_handlers_unblock_by_func(combo, on_fullscreen_bg_combo_changed, cm);
    }
    reload_and_rebuild(cm);
}

void on_int_spin_changed(GtkSpinButton *spin, gpointer ud)
{
    CM *cm = (CM *)ud;
    const gchar *dim = g_object_get_data(G_OBJECT(spin), "dim");
    gchar *key = dim ? size_key(cm->style, dim)
                     : g_strdup(g_object_get_data(G_OBJECT(spin), "key"));
    config_set_int(key, gtk_spin_button_get_value_as_int(spin));
    g_free(key);
    reload_and_rebuild(cm);
}

void on_bool_check_toggled(GtkToggleButton *btn, gpointer ud)
{
    config_set_bool(g_object_get_data(G_OBJECT(btn), "key"), gtk_toggle_button_get_active(btn));
    reload_and_rebuild((CM *)ud);
}

static GtkWidget *add_label(GtkWidget *box, const gchar *text)
{
    GtkWidget *lbl = gtk_label_new(text);
    gtk_label_set_xalign(GTK_LABEL(lbl), 0.0);
    gtk_box_pack_start(GTK_BOX(box), lbl, FALSE, FALSE, 0);
    return lbl;
}

static GtkWidget *add_spin_row(GtkWidget *box, const gchar *text, gint val, gint lo, gint hi,
                               const gchar *key, CM *cm)
{
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *lbl = gtk_label_new(text);
    gtk_label_set_xalign(GTK_LABEL(lbl), 0.0);
    GtkWidget *spin = gtk_spin_button_new_with_range(lo, hi, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin), val);
    g_object_set_data(G_OBJECT(spin), "key", (gpointer)key);
    g_signal_connect(spin, "value-changed", G_CALLBACK(on_int_spin_changed), cm);
    gtk_box_pack_start(GTK_BOX(row), lbl, TRUE, TRUE, 0);
    gtk_box_pack_end(GTK_BOX(row), spin, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), row, FALSE, FALSE, 0);
    return spin;
}

static GtkWidget *add_check_row(GtkWidget *box, const gchar *text, gboolean val,
                                const gchar *key, GCallback cb, CM *cm)
{
    GtkWidget *chk = gtk_check_button_new_with_label(text);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(chk), val);
    g_object_set_data(G_OBJECT(chk), "key", (gpointer)key);
    g_signal_connect(chk, "toggled", cb, cm);
    gtk_box_pack_start(GTK_BOX(box), chk, FALSE, FALSE, 0);
    return chk;
}

static GtkWidget *add_size_row(GtkWidget *box, const gchar *text, gint val, const gchar *dim,
                               GtkWidget **slot, CM *cm)
{
    GtkWidget *spin = add_spin_row(box, text, val, 0, 4000, NULL, cm);
    g_object_set_data(G_OBJECT(spin), "dim", (gpointer)dim);
    gtk_spin_button_set_increments(GTK_SPIN_BUTTON(spin), 10, 50);
    gtk_widget_set_sensitive(spin, style_sizable(cm->style));
    track_widget(slot, spin);
    return spin;
}

void on_lang_combo_changed(GtkComboBox *combo, gpointer ud)
{
    CM *cm = (CM *)ud;
    gint idx = gtk_combo_box_get_active(combo);
    GPtrArray *codes = g_object_get_data(G_OBJECT(combo), "codes");
    if (idx < 0 || !codes || (guint)idx >= codes->len) return;
    config_set_str("lang", g_ptr_array_index(codes, idx));
    GKeyFile *kf = config_load();
    apply_lang_pref(kf);
    load_shortcuts(cm, kf);
    g_key_file_free(kf);
    rebuild_popup(cm);
}

static GtkWidget *make_page(void)
{
    GtkWidget *page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(page), 14);
    return page;
}

GtkWidget *cm_config(LXPanel *panel, GtkWidget *instance)
{
    (void)panel;
    CM *cm = lxpanel_plugin_get_data(instance);
    GKeyFile *kf = config_load();
    GtkWidget *dlg = gtk_dialog_new_with_buttons(
        _("Configure BPMenu LXDE"), NULL,
        GTK_DIALOG_DESTROY_WITH_PARENT,
        _("_Close"), GTK_RESPONSE_CLOSE, NULL);
    gtk_window_set_default_size(GTK_WINDOW(dlg), 440, -1);
    GtkWidget *area = gtk_dialog_get_content_area(GTK_DIALOG(dlg));
    GtkWidget *book = gtk_notebook_new();
    GtkWidget *pg_menu = make_page();
    GtkWidget *pg_fullscreen = make_page();
    GtkWidget *pg_shortcuts = build_shortcuts_page(cm);
    GtkWidget *pg_general = make_page();
    gtk_notebook_append_page(GTK_NOTEBOOK(book), pg_menu, gtk_label_new(_("Menu")));
    gtk_notebook_append_page(GTK_NOTEBOOK(book), pg_shortcuts, gtk_label_new(_("Shortcuts")));
    gtk_notebook_append_page(GTK_NOTEBOOK(book), pg_fullscreen, gtk_label_new(_("Fullscreen background")));
    gtk_notebook_append_page(GTK_NOTEBOOK(book), pg_general, gtk_label_new(_("General")));
    GtkWidget *ca = pg_menu;

    add_label(ca, _("Menu style:"));
    GtkWidget *style_combo = gtk_combo_box_text_new();
    for (gint i = 0; i < STYLE_COUNT; i++)
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(style_combo),
                                       _(STYLES[i].label_en));
    gtk_combo_box_set_active(GTK_COMBO_BOX(style_combo), cm->style);
    g_signal_connect(style_combo, "changed", G_CALLBACK(on_style_combo_changed), cm);
    gtk_box_pack_start(GTK_BOX(ca), style_combo, FALSE, FALSE, 0);

    add_spin_row(ca, _("List icon size:"), cm->list_icon_size, 16, 48, "list_icon_size", cm);
    add_spin_row(ca, _("Grid columns (0 = automatic):"), cm->grid_columns, 0, 12, "grid_columns", cm);
    add_spin_row(ca, _("Recent items to remember:"), cm->recent_max, 0, 30, "recent_max", cm);
    add_check_row(ca, _("Open categories on mouse hover"), cm->hover_open, "hover_open",
                  G_CALLBACK(on_bool_check_toggled), cm);

    add_label(ca, _("Menu size (0 = automatic):"));
    add_size_row(ca, _("Width:"), cm->menu_w, "width", &cm->spin_w, cm);
    add_size_row(ca, _("Height:"), cm->menu_h, "height", &cm->spin_h, cm);

    GtkWidget *gbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    add_label(gbox, _("Fullscreen mode background:"));
    GtkWidget *bg_combo = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(bg_combo),
        _("Automatic (pcmanfm wallpaper)"));
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(bg_combo), _("Custom image"));
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(bg_combo), _("Solid color"));
    gtk_combo_box_set_active(GTK_COMBO_BOX(bg_combo), cm->fullscreen_bg_mode);
    g_signal_connect(bg_combo, "changed", G_CALLBACK(on_fullscreen_bg_combo_changed), cm);
    gtk_box_pack_start(GTK_BOX(gbox), bg_combo, FALSE, FALSE, 0);
    GtkWidget *bg_chooser = gtk_file_chooser_button_new(_("Select background image"),
                                                        GTK_FILE_CHOOSER_ACTION_OPEN);
    GtkFileFilter *bg_ff = gtk_file_filter_new();
    gtk_file_filter_set_name(bg_ff, _("Images"));
    gtk_file_filter_add_mime_type(bg_ff, "image/*");
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(bg_chooser), bg_ff);
    if (cm->fullscreen_bg_image) {
        gchar *bg_fn = key_to_filename(cm->fullscreen_bg_image);
        gtk_file_chooser_set_filename(GTK_FILE_CHOOSER(bg_chooser), bg_fn);
        g_free(bg_fn);
    }
    g_object_set_data(G_OBJECT(bg_chooser), "combo", bg_combo);
    g_signal_connect(bg_chooser, "file-set", G_CALLBACK(on_fullscreen_img_set), cm);
    gtk_box_pack_start(GTK_BOX(gbox), bg_chooser, FALSE, FALSE, 0);
    add_spin_row(gbox, _("Background dimming (%):"), cm->fullscreen_bg_dim, 0, 100,
                 "fullscreen_bg_dim", cm);
    add_check_row(gbox, _("Blur the background"), cm->fullscreen_bg_blur, "fullscreen_bg_blur",
                  G_CALLBACK(on_bool_check_toggled), cm);
    gtk_widget_set_sensitive(gbox, cm->style == STYLE_FULLSCREEN);
    g_object_set_data(G_OBJECT(style_combo), "fullscreen-box", gbox);
    gtk_box_pack_start(GTK_BOX(pg_fullscreen), gbox, FALSE, FALSE, 0);
    ca = pg_general;

    add_label(ca, _("Menu button icon:"));
    GtkWidget *chooser = gtk_file_chooser_button_new(_("Select icon"), GTK_FILE_CHOOSER_ACTION_OPEN);
    GtkFileFilter *ff = gtk_file_filter_new();
    gtk_file_filter_set_name(ff, _("Images (PNG, SVG, XPM)"));
    gtk_file_filter_add_mime_type(ff, "image/*");
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(chooser), ff);
    gchar *cur = g_key_file_get_string(kf, "General", "icon_path", NULL);
    if (cur) {
        gchar *cur_fn = key_to_filename(cur);
        gtk_file_chooser_set_filename(GTK_FILE_CHOOSER(chooser), cur_fn);
        g_free(cur_fn);
        g_free(cur);
    }
    g_signal_connect(chooser, "file-set", G_CALLBACK(on_icon_chooser_file_set), cm);
    gtk_box_pack_start(GTK_BOX(ca), chooser, FALSE, FALSE, 0);

    pack_sep(ca, GTK_ORIENTATION_HORIZONTAL, 2);

    add_label(ca, _("Keyboard shortcut:"));
    add_check_row(ca, _("Super key (\xe2\x8a\x9e) opens and closes the menu"), cm->hotkey_enabled,
                  NULL, G_CALLBACK(on_hotkey_check_toggled), cm);
    gtk_widget_set_sensitive(add_label(ca, _("May conflict with other system shortcuts.")), FALSE);

    pack_sep(ca, GTK_ORIENTATION_HORIZONTAL, 2);

    add_label(ca, "Idioma / Language:");
    GtkWidget *lang_combo = gtk_combo_box_text_new();
    GPtrArray *codes = list_languages();
    gchar *lv = g_key_file_get_string(kf, "General", "lang", NULL);
    gint lang_idx = 0;
    for (guint li = 0; li < codes->len; li++) {
        const gchar *code = g_ptr_array_index(codes, li);
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(lang_combo), language_label(code));
        if (lv && g_strcmp0(lv, code) == 0) lang_idx = (gint)li;
    }
    g_free(lv);
    g_key_file_free(kf);
    gtk_combo_box_set_active(GTK_COMBO_BOX(lang_combo), lang_idx);
    g_object_set_data_full(G_OBJECT(lang_combo), "codes", codes, (GDestroyNotify)g_ptr_array_unref);
    g_signal_connect(lang_combo, "changed", G_CALLBACK(on_lang_combo_changed), cm);
    gtk_box_pack_start(GTK_BOX(ca), lang_combo, FALSE, FALSE, 0);

    GdkRectangle geo = { 0, 0, 0, 600 };
    GdkMonitor *mon = cm_monitor(NULL);
    if (mon) gdk_monitor_get_geometry(mon, &geo);
    gtk_box_pack_start(GTK_BOX(area), make_capped_scroll(book, geo.height * 6 / 10), TRUE, TRUE, 0);
    gtk_widget_show_all(area);
    return dlg;
}
