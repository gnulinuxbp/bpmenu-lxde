/*
 * BPMenu LXDE - start menu plugin for LXPanel
 * superkey.c: Super key grab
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

static gboolean super_grab_failed = FALSE;

static const unsigned int SUPER_MODS[] = { 0, Mod2Mask, LockMask, Mod2Mask | LockMask };

typedef struct { GdkWindow *gdk_root; Display *dpy; Window root; KeyCode kl, kr; } SuperKeys;

static void super_keys_init(SuperKeys *k)
{
    k->gdk_root = gdk_screen_get_root_window(gdk_screen_get_default());
    k->dpy = GDK_DISPLAY_XDISPLAY(gdk_display_get_default());
    k->root = GDK_WINDOW_XID(k->gdk_root);
    k->kl = XKeysymToKeycode(k->dpy, XK_Super_L);
    k->kr = XKeysymToKeycode(k->dpy, XK_Super_R);
}

GdkFilterReturn super_key_filter(GdkXEvent *xev, GdkEvent *ev, gpointer ud)
{
    (void)ev;
    XEvent *xe = (XEvent *)xev;
    CM *cm = (CM *)ud;
    if (!cm->hotkey_enabled) return GDK_FILTER_CONTINUE;
    if (xe->type != KeyPress && xe->type != KeyRelease) return GDK_FILTER_CONTINUE;
    KeySym sym = XLookupKeysym(&xe->xkey, 0);
    if (sym != XK_Super_L && sym != XK_Super_R) return GDK_FILTER_CONTINUE;

    if (xe->type == KeyPress) {
        if (xe->xkey.state & ~(Mod2Mask | LockMask)) return GDK_FILTER_CONTINUE;
        cm->super_pressed_kc = (gint)xe->xkey.keycode;
        cm->super_press_time = xe->xkey.time;
        return GDK_FILTER_REMOVE;
    }

    if (cm->super_pressed_kc != (gint)xe->xkey.keycode) {
        cm->super_pressed_kc = 0;
        return GDK_FILTER_REMOVE;
    }
    guint32 held_ms = xe->xkey.time - cm->super_press_time;
    cm->super_pressed_kc = 0;
    if (held_ms > 400) return GDK_FILTER_REMOVE;
    toggle_popup(cm);
    return GDK_FILTER_REMOVE;
}

int super_grab_error_handler(Display *d, XErrorEvent *ev)
{
    (void)d;
    if (ev->error_code == BadAccess)
        super_grab_failed = TRUE;
    return 0;
}

void grab_super(CM *cm)
{
    SuperKeys k;
    super_keys_init(&k);

    super_grab_failed = FALSE;
    XErrorHandler prev_handler = XSetErrorHandler(super_grab_error_handler);
    for (gsize i = 0; i < G_N_ELEMENTS(SUPER_MODS); i++) {
        if (k.kl) XGrabKey(k.dpy, k.kl, SUPER_MODS[i], k.root, True, GrabModeAsync, GrabModeAsync);
        if (k.kr) XGrabKey(k.dpy, k.kr, SUPER_MODS[i], k.root, True, GrabModeAsync, GrabModeAsync);
    }
    XSync(k.dpy, False);
    XSetErrorHandler(prev_handler);

    if (super_grab_failed)
        g_warning("bpmenu-lxde: no se pudo capturar la tecla Super (¿el "
                  "gestor de ventanas u otra aplicación ya la usa?); el "
                  "atajo de teclado no funcionará. Se puede desactivar en "
                  "Configurar BPMenu LXDE > Atajo de teclado para evitar "
                  "este aviso.");

    gdk_window_add_filter(k.gdk_root, super_key_filter, cm);
}

void ungrab_super(CM *cm)
{
    SuperKeys k;
    super_keys_init(&k);
    for (gsize i = 0; i < G_N_ELEMENTS(SUPER_MODS); i++) {
        if (k.kl) XUngrabKey(k.dpy, k.kl, SUPER_MODS[i], k.root);
        if (k.kr) XUngrabKey(k.dpy, k.kr, SUPER_MODS[i], k.root);
    }
    gdk_window_remove_filter(k.gdk_root, super_key_filter, cm);
}
