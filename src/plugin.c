/*
 * BPMenu LXDE - start menu plugin for LXPanel
 * plugin.c: plugin entry point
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

void cm_free(gpointer data)
{
    CM *cm = (CM *)data;
    cancel_source(&cm->leave_timer);
    cancel_source(&cm->refresh_timer);
    for (GList *m = cm->monitors; m; m = m->next) {
        g_file_monitor_cancel(G_FILE_MONITOR(m->data));
        g_object_unref(G_FILE_MONITOR(m->data));
    }
    g_list_free(cm->monitors);
    cancel_source(&cm->prebuild_id);
    kb_clear(cm);
    cancel_source(&cm->grip_timer);
    cancel_source(&cm->grab_id);
    track_widget(&cm->spin_w, NULL);
    track_widget(&cm->spin_h, NULL);
    cancel_source(&cm->recent_idle);
    g_list_free_full(cm->recent, g_free);
    free_shortcuts(cm);
    g_clear_object(&cm->bg_pixbuf);
    g_free(cm->bg_key);
    g_free(cm->fullscreen_bg_image);
    if (cm->cascade_menu) gtk_widget_destroy(cm->cascade_menu);
    ungrab_super(cm);
    if (cm->popup)       gtk_widget_destroy(cm->popup);
    if (cm->all_apps)    g_list_free_full(cm->all_apps, g_object_unref);
    if (cm->apps_by_cat) g_hash_table_destroy(cm->apps_by_cat);
    if (cm->fav_set)     g_hash_table_destroy(cm->fav_set);
    g_free(cm);
}

GtkWidget *cm_constructor(LXPanel *panel, config_setting_t *settings)
{
    (void)settings;
    apply_css();
    CM *cm = g_new0(CM, 1);
    cm->icon_size = panel_get_icon_size(panel);
    build_app_data(cm);
    cm->fav_set = load_fav_set();
    cm->recent = load_recent();

    cm->panel_btn = gtk_button_new();
    gtk_button_set_relief(GTK_BUTTON(cm->panel_btn), GTK_RELIEF_NONE);
    gtk_style_context_add_class(gtk_widget_get_style_context(cm->panel_btn), "cm-panel-btn");

    GdkPixbuf *pb = NULL;
    GKeyFile *kf = config_load();
    gchar *icon_path = g_key_file_get_string(kf, "General", "icon_path", NULL);
    if (icon_path) {
        gchar *icon_fn = key_to_filename(icon_path);
        pb = load_scaled_pixbuf(icon_fn, cm->icon_size);
        g_free(icon_fn);
        g_free(icon_path);
    }
    cm->hotkey_enabled = kf_bool(kf, "hotkey_enabled", FALSE);
    apply_lang_pref(kf);
    load_settings(cm, kf);
    g_key_file_free(kf);

    GtkIconTheme *th = gtk_icon_theme_get_default();
    if (!pb) pb = gtk_icon_theme_load_icon(th, "start-here", cm->icon_size, GTK_ICON_LOOKUP_FORCE_SIZE, NULL);
    if (!pb) pb = gtk_icon_theme_load_icon(th, "view-grid",  cm->icon_size, GTK_ICON_LOOKUP_FORCE_SIZE, NULL);
    if (pb) {
        cm->panel_img = gtk_image_new_from_pixbuf(pb);
        g_object_unref(pb);
    } else {
        cm->panel_img = gtk_image_new_from_icon_name("view-grid", GTK_ICON_SIZE_BUTTON);
        gtk_image_set_pixel_size(GTK_IMAGE(cm->panel_img), cm->icon_size);
    }

    gtk_container_add(GTK_CONTAINER(cm->panel_btn), cm->panel_img);
    g_signal_connect(cm->panel_btn, "button-press-event", G_CALLBACK(on_panel_btn_press), cm);
    gtk_widget_show_all(cm->panel_btn);

    cm->scale = 1.0;
    cm->avail_w = 1024;
    cm->avail_h = 768;
    cm->list_icon_px = cm->list_icon_size;
    setup_monitors(cm);
    schedule_prebuild(cm);
    if (cm->hotkey_enabled) grab_super(cm);

    lxpanel_plugin_set_data(cm->panel_btn, cm, cm_free);
    plugin_widget_set_background(cm->panel_btn, panel);
    return cm->panel_btn;
}

#pragma GCC visibility push(default)
FM_DEFINE_MODULE(lxpanel_gtk, bpmenu_lxde)


LXPanelPluginInit fm_module_init_lxpanel_gtk = {
    .name             = "BPMenu LXDE",
    .description      = "Start menu with seven layouts: classic, tiles, centered, fullscreen, cascade, tabbed and sidebar",
    .new_instance     = cm_constructor,
    .config           = cm_config,
    .one_per_system   = TRUE,
    .expand_available = FALSE,
};
#pragma GCC visibility pop
