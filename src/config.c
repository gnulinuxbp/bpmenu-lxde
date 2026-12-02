/*
 * BPMenu LXDE - start menu plugin for LXPanel
 * config.c: settings, favorites and recent items storage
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

void migrate_old_config(const gchar *dir)
{
    static const gchar *names[] = { "config.ini", "favorites.txt", "recent.txt", NULL };
    gchar *old = g_build_filename(g_get_user_config_dir(), "classic-menu", NULL);
    if (g_file_test(old, G_FILE_TEST_IS_DIR)) {
        for (gint i = 0; names[i]; i++) {
            gchar *from = g_build_filename(old, names[i], NULL);
            gchar *to = g_build_filename(dir, names[i], NULL);
            gchar *data = NULL;
            gsize len = 0;
            if (g_file_get_contents(from, &data, &len, NULL)) {
                g_file_set_contents(to, data, len, NULL);
                g_free(data);
            }
            g_free(from);
            g_free(to);
        }
    }
    g_free(old);
}

gchar *config_file(const gchar *name)
{
    static gchar *dir = NULL;
    if (!dir) {
        dir = g_build_filename(g_get_user_config_dir(), "bpmenu-lxde", NULL);
        gboolean fresh = !g_file_test(dir, G_FILE_TEST_IS_DIR);
        if (g_mkdir_with_parents(dir, 0700) != 0)
            g_warning("bpmenu-lxde: no se pudo crear %s: %s", dir, g_strerror(errno));
        else if (fresh)
            migrate_old_config(dir);
    }
    return g_build_filename(dir, name, NULL);
}

GKeyFile *config_load(void)
{
    gchar *p = config_file("config.ini");
    GKeyFile *kf = g_key_file_new();
    g_key_file_load_from_file(kf, p, G_KEY_FILE_NONE, NULL);
    g_free(p);
    return kf;
}

void config_save(GKeyFile *kf)
{
    gchar *p = config_file("config.ini");
    GError *err = NULL;
    if (!g_key_file_save_to_file(kf, p, &err)) {
        g_warning("bpmenu-lxde: no se pudo guardar %s: %s", p, err->message);
        g_error_free(err);
    }
    g_free(p);
}

gint kf_int(GKeyFile *kf, const gchar *key, gint def, gint lo, gint hi)
{
    GError *e = NULL;
    gint v = g_key_file_get_integer(kf, "General", key, &e);
    if (e) { g_error_free(e); return def; }
    return CLAMP(v, lo, hi);
}

gboolean kf_bool(GKeyFile *kf, const gchar *key, gboolean def)
{
    GError *e = NULL;
    gboolean v = g_key_file_get_boolean(kf, "General", key, &e);
    if (e) { g_error_free(e); return def; }
    return v;
}

static void config_store(const gchar *key, const gchar *v, gboolean raw)
{
    GKeyFile *kf = config_load();
    if (raw)
        g_key_file_set_value(kf, "General", key, v);
    else
        g_key_file_set_string(kf, "General", key, v);
    config_save(kf);
    g_key_file_free(kf);
}

void config_set_int(const gchar *key, gint v)
{
    gchar *s = g_strdup_printf("%d", v);
    config_store(key, s, TRUE);
    g_free(s);
}

void config_set_bool(const gchar *key, gboolean v)
{
    config_store(key, v ? "true" : "false", TRUE);
}

void config_set_str(const gchar *key, const gchar *v)
{
    config_store(key, v, FALSE);
}

gchar *size_key(MenuStyle st, const gchar *dim)
{
    return g_strdup_printf("%s_%s", STYLES[st].key, dim);
}

void load_settings(CM *cm, GKeyFile *kf)
{
    gchar *st = g_key_file_get_string(kf, "General", "style", NULL);
    cm->style = STYLE_CLASSIC;
    for (gint i = 0; i < STYLE_COUNT; i++)
        if (g_strcmp0(st, STYLES[i].key) == 0) cm->style = (MenuStyle)i;
    g_free(st);
    cm->list_icon_size = kf_int(kf, "list_icon_size", 20, 16, 48);
    cm->grid_columns   = kf_int(kf, "grid_columns", 0, 0, 12);
    cm->recent_max     = kf_int(kf, "recent_max", 8, 0, 30);
    cm->hover_open     = kf_bool(kf, "hover_open", TRUE);
    gboolean sizable = style_sizable(cm->style);
    gchar *kw = size_key(cm->style, "width");
    gchar *kh = size_key(cm->style, "height");
    gint sw = kf_int(kf, kw, 0, 0, 4000);
    gint sh = kf_int(kf, kh, 0, 0, 4000);
    cm->menu_w = sizable && sw > 0 ? MAX(sw, 240) : 0;
    cm->menu_h = sizable && sh > 0 ? MAX(sh, 200) : 0;
    g_free(kw);
    g_free(kh);
    load_shortcuts(cm, kf);
    gchar *bg = g_key_file_get_string(kf, "General", "fullscreen_bg", NULL);
    cm->fullscreen_bg_mode = g_strcmp0(bg, "custom") == 0 ? BG_CUSTOM
                      : g_strcmp0(bg, "solid") == 0 ? BG_SOLID : BG_AUTO;
    g_free(bg);
    g_free(cm->fullscreen_bg_image);
    cm->fullscreen_bg_image = g_key_file_get_string(kf, "General", "fullscreen_bg_image", NULL);
    cm->fullscreen_bg_dim   = kf_int(kf, "fullscreen_bg_dim", 60, 0, 100);
    cm->fullscreen_bg_blur  = kf_bool(kf, "fullscreen_bg_blur", TRUE);
}

gchar *filename_to_key(const gchar *fn)
{
    gchar *utf8 = g_filename_to_utf8(fn, -1, NULL, NULL, NULL);
    return utf8 ? utf8 : g_strdup(fn);
}

gchar *key_to_filename(const gchar *key)
{
    gchar *fn = g_filename_from_utf8(key, -1, NULL, NULL, NULL);
    return fn ? fn : g_strdup(key);
}

static GList *read_lines(const gchar *name)
{
    GList *out = NULL;
    gchar *p = config_file(name);
    gchar *contents = NULL;
    if (g_file_get_contents(p, &contents, NULL, NULL)) {
        gchar **lines = g_strsplit(contents, "\n", -1);
        for (gint i = 0; lines[i]; i++) {
            g_strstrip(lines[i]);
            if (*lines[i]) out = g_list_prepend(out, g_strdup(lines[i]));
        }
        g_strfreev(lines);
        g_free(contents);
    }
    g_free(p);
    return g_list_reverse(out);
}

static void write_text(const gchar *name, GString *buf)
{
    gchar *p = config_file(name);
    g_file_set_contents(p, buf->str, buf->len, NULL);
    g_free(p);
    g_string_free(buf, TRUE);
}

GHashTable *load_fav_set(void)
{
    GHashTable *ht = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
    GList *lines = read_lines("favorites.txt");
    for (GList *l = lines; l; l = l->next)
        g_hash_table_insert(ht, l->data, GINT_TO_POINTER(1));
    g_list_free(lines);
    return ht;
}

void save_fav_set(GHashTable *ht)
{
    GString *buf = g_string_new(NULL);
    GHashTableIter iter;
    gpointer key;
    g_hash_table_iter_init(&iter, ht);
    while (g_hash_table_iter_next(&iter, &key, NULL))
        g_string_append_printf(buf, "%s\n", (gchar *)key);
    write_text("favorites.txt", buf);
}

gboolean is_favorite(CM *cm, const gchar *id)
{
    if (!id || !cm->fav_set) return FALSE;
    return g_hash_table_contains(cm->fav_set, id);
}

void add_favorite(CM *cm, const gchar *id)
{
    if (!id) return;
    g_hash_table_insert(cm->fav_set, g_strdup(id), GINT_TO_POINTER(1));
    save_fav_set(cm->fav_set);
}

void remove_favorite(CM *cm, const gchar *id)
{
    if (!id) return;
    g_hash_table_remove(cm->fav_set, id);
    save_fav_set(cm->fav_set);
}

GList *load_recent(void)
{
    return read_lines("recent.txt");
}

void save_recent(CM *cm)
{
    GString *buf = g_string_new(NULL);
    for (GList *it = cm->recent; it; it = it->next)
        g_string_append_printf(buf, "%s\n", (gchar *)it->data);
    write_text("recent.txt", buf);
}

void record_recent(CM *cm, const gchar *id)
{
    if (!id || cm->recent_max <= 0) return;
    for (GList *l = cm->recent; l; l = l->next) {
        if (g_strcmp0(l->data, id) == 0) {
            g_free(l->data);
            cm->recent = g_list_delete_link(cm->recent, l);
            break;
        }
    }
    cm->recent = g_list_prepend(cm->recent, g_strdup(id));
    while (g_list_length(cm->recent) > 30) {
        GList *last = g_list_last(cm->recent);
        g_free(last->data);
        cm->recent = g_list_delete_link(cm->recent, last);
    }
    save_recent(cm);
}
