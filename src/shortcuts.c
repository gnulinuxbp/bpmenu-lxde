/*
 * BPMenu LXDE - start menu plugin for LXPanel
 * shortcuts.c: user editable shortcut list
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

static const struct { const gchar *token, *en, *icon; } DEFAULTS[] = {
    { "@home",      N_("Home folder"), "user-home"        },
    { "@documents", N_("Documents"),   "folder-documents" },
    { "@pictures",  N_("Pictures"),    "folder-pictures"  },
    { "@music",     N_("Music"),       "folder-music"     },
    { "@videos",    N_("Videos"),      "folder-videos"    },
    { "@downloads", N_("Downloads"),   "folder-download"  },
};

Shortcut *shortcut_new(const gchar *label, const gchar *icon, const gchar *path)
{
    Shortcut *s = g_new0(Shortcut, 1);
    s->label = g_strdup(label ? label : "");
    s->icon = g_strdup(icon && *icon ? icon : "folder");
    s->path = g_strdup(path ? path : "");
    return s;
}

void shortcut_free(gpointer p)
{
    Shortcut *s = p;
    if (!s) return;
    g_free(s->label);
    g_free(s->icon);
    g_free(s->path);
    g_free(s);
}

gchar *shortcut_path(const Shortcut *s)
{
    const gchar *p = s->path;
    if (!p || !*p) return NULL;
    if (g_strcmp0(p, "@home") == 0) return g_strdup(g_get_home_dir());
    const gchar *dir = NULL;
    if (g_strcmp0(p, "@documents") == 0) dir = g_get_user_special_dir(G_USER_DIRECTORY_DOCUMENTS);
    else if (g_strcmp0(p, "@pictures") == 0) dir = g_get_user_special_dir(G_USER_DIRECTORY_PICTURES);
    else if (g_strcmp0(p, "@music") == 0) dir = g_get_user_special_dir(G_USER_DIRECTORY_MUSIC);
    else if (g_strcmp0(p, "@videos") == 0) dir = g_get_user_special_dir(G_USER_DIRECTORY_VIDEOS);
    else if (g_strcmp0(p, "@downloads") == 0) dir = g_get_user_special_dir(G_USER_DIRECTORY_DOWNLOAD);
    else if (p[0] == '@') return NULL;
    if (dir) return g_strdup(dir);
    if (p[0] == '~' && (p[1] == '/' || p[1] == '\0'))
        return g_strconcat(g_get_home_dir(), p + 1, NULL);
    if (p[0] == '@') return NULL;
    return g_strdup(p);
}

gchar *shortcut_uri(const Shortcut *s)
{
    gchar *path = shortcut_path(s);
    if (!path) return NULL;
    if (strstr(path, "://")) return path;
    gchar *uri = g_filename_to_uri(path, NULL, NULL);
    g_free(path);
    return uri;
}

void free_shortcuts(CM *cm)
{
    if (cm->shortcuts) {
        g_ptr_array_unref(cm->shortcuts);
        cm->shortcuts = NULL;
    }
}

void load_shortcuts(CM *cm, GKeyFile *kf)
{
    free_shortcuts(cm);
    cm->shortcuts = g_ptr_array_new_with_free_func(shortcut_free);
    if (g_key_file_get_boolean(kf, "Shortcuts", "custom", NULL)) {
        gint n = g_key_file_get_integer(kf, "Shortcuts", "count", NULL);
        for (gint i = 0; i < n && i < 64; i++) {
            gchar *kl = g_strdup_printf("label%d", i);
            gchar *ki = g_strdup_printf("icon%d", i);
            gchar *kp = g_strdup_printf("path%d", i);
            gchar *label = g_key_file_get_string(kf, "Shortcuts", kl, NULL);
            gchar *icon = g_key_file_get_string(kf, "Shortcuts", ki, NULL);
            gchar *path = g_key_file_get_string(kf, "Shortcuts", kp, NULL);
            if (path && *path)
                g_ptr_array_add(cm->shortcuts, shortcut_new(label, icon, path));
            g_free(kl); g_free(ki); g_free(kp);
            g_free(label); g_free(icon); g_free(path);
        }
        return;
    }
    for (gsize i = 0; i < G_N_ELEMENTS(DEFAULTS); i++)
        g_ptr_array_add(cm->shortcuts, shortcut_new(_(DEFAULTS[i].en), DEFAULTS[i].icon, DEFAULTS[i].token));
}

GPtrArray *shortcuts_copy_resolved(CM *cm)
{
    GPtrArray *out = g_ptr_array_new_with_free_func(shortcut_free);
    for (guint i = 0; cm->shortcuts && i < cm->shortcuts->len; i++) {
        const Shortcut *s = g_ptr_array_index(cm->shortcuts, i);
        gchar *path = shortcut_path(s);
        if (!path) continue;
        g_ptr_array_add(out, shortcut_new(s->label, s->icon, path));
        g_free(path);
    }
    return out;
}

void save_shortcuts_config(GPtrArray *list)
{
    GKeyFile *kf = config_load();
    g_key_file_remove_group(kf, "Shortcuts", NULL);
    g_key_file_set_boolean(kf, "Shortcuts", "custom", TRUE);
    g_key_file_set_integer(kf, "Shortcuts", "count", (gint)list->len);
    for (guint i = 0; i < list->len; i++) {
        const Shortcut *s = g_ptr_array_index(list, i);
        gchar *kl = g_strdup_printf("label%u", i);
        gchar *ki = g_strdup_printf("icon%u", i);
        gchar *kp = g_strdup_printf("path%u", i);
        g_key_file_set_string(kf, "Shortcuts", kl, s->label);
        g_key_file_set_string(kf, "Shortcuts", ki, s->icon);
        g_key_file_set_string(kf, "Shortcuts", kp, s->path);
        g_free(kl); g_free(ki); g_free(kp);
    }
    config_save(kf);
    g_key_file_free(kf);
}

void reset_shortcuts_config(void)
{
    GKeyFile *kf = config_load();
    g_key_file_remove_group(kf, "Shortcuts", NULL);
    config_save(kf);
    g_key_file_free(kf);
}
