/*
 * BPMenu LXDE - start menu plugin for LXPanel
 * metrics.c: font and screen based size scaling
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

GdkMonitor *cm_monitor(GtkWidget *w)
{
    GdkDisplay *d = gdk_display_get_default();
    GdkWindow *gw = w ? gtk_widget_get_window(w) : NULL;
    GdkMonitor *mon = gw ? gdk_display_get_monitor_at_window(d, gw)
                         : gdk_display_get_primary_monitor(d);
    if (!mon) mon = gdk_display_get_monitor(d, 0);
    return mon;
}

gboolean style_sizable(MenuStyle st)
{
    return st != STYLE_FULLSCREEN && st != STYLE_CASCADE;
}

void update_metrics(CM *cm)
{
    GdkMonitor *mon = cm_monitor(cm->panel_btn);
    GdkRectangle wa = { 0, 0, 1024, 768 };
    if (mon) gdk_monitor_get_workarea(mon, &wa);
    gint xdpi = 0;
    gchar *font = NULL;
    g_object_get(gtk_settings_get_default(), "gtk-xft-dpi", &xdpi, "gtk-font-name", &font, NULL);
    gdouble sc = xdpi > 0 ? xdpi / 1024.0 / 96.0 : 1.0;
    if (font) {
        PangoFontDescription *fd = pango_font_description_from_string(font);
        if (fd) {
            gdouble pt = pango_font_description_get_size(fd) / (gdouble)PANGO_SCALE;
            if (!pango_font_description_get_size_is_absolute(fd) && pt > 0) sc *= pt / 10.0;
            pango_font_description_free(fd);
        }
        g_free(font);
    }
    cm->scale = CLAMP(sc, 0.8, 2.5);
    cm->avail_w = wa.width > 0 ? wa.width : 1024;
    cm->avail_h = wa.height > 0 ? wa.height : 768;
    cm->list_icon_px = MAX(12, (gint)(cm->list_icon_size * cm->scale + 0.5));
}

gint scaled(CM *cm, gint px)
{
    return (gint)(px * cm->scale + 0.5);
}

gint fit_h(CM *cm, gint px, gint total)
{
    if (cm->menu_h > 0) return scaled(cm, 60);
    gdouble need = total * cm->scale;
    gdouble f = need > cm->avail_h ? cm->avail_h / need : 1.0;
    return MAX(60, (gint)(px * cm->scale * f + 0.5));
}

gint fit_w(CM *cm, gint px)
{
    return cm->menu_w > 0 ? scaled(cm, 90) : scaled(cm, px);
}

void apply_menu_size(CM *cm, GtkWidget *win)
{
    if (cm->menu_w <= 0 && cm->menu_h <= 0) return;
    gint w = cm->menu_w > 0 ? MIN(cm->menu_w, cm->avail_w) : -1;
    gint h = cm->menu_h > 0 ? MIN(cm->menu_h, cm->avail_h) : -1;
    gtk_window_set_default_size(GTK_WINDOW(win), w, h);
}
