/*
 * BPMenu LXDE - start menu plugin for LXPanel
 * i18n.c: translation catalog loader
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

static GHashTable *tr_table = NULL;

const gchar *tr(const gchar *s)
{
    if (!tr_table) return s;
    const gchar *t = g_hash_table_lookup(tr_table, s);
    return t ? t : s;
}

guint32 mo_u32(const gchar *d, gsize off, gboolean swap)
{
    guint32 v;
    memcpy(&v, d + off, 4);
    return swap ? GUINT32_SWAP_LE_BE(v) : v;
}

GHashTable *load_mo(const gchar *path)
{
    gchar *data = NULL;
    gsize len = 0;
    if (!g_file_get_contents(path, &data, &len, NULL)) return NULL;
    GHashTable *ht = NULL;
    if (len >= 28) {
        guint32 magic;
        memcpy(&magic, data, 4);
        gboolean ok = TRUE, swap = FALSE;
        if (magic == 0x950412deU) swap = FALSE;
        else if (magic == 0xde120495U) swap = TRUE;
        else ok = FALSE;
        if (ok) {
            gsize n = mo_u32(data, 8, swap);
            gsize o_off = mo_u32(data, 12, swap);
            gsize t_off = mo_u32(data, 16, swap);
            if (o_off + 8 * n <= len && t_off + 8 * n <= len) {
                ht = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, g_free);
                for (gsize i = 0; i < n; i++) {
                    gsize olen = mo_u32(data, o_off + 8 * i, swap);
                    gsize ooff = mo_u32(data, o_off + 8 * i + 4, swap);
                    gsize tlen = mo_u32(data, t_off + 8 * i, swap);
                    gsize toff = mo_u32(data, t_off + 8 * i + 4, swap);
                    if (olen == 0 || ooff + olen >= len || toff + tlen >= len) continue;
                    gchar *k = g_strndup(data + ooff, olen);
                    gchar *v = g_strndup(data + toff, tlen);
                    if (*v) g_hash_table_replace(ht, k, v);
                    else { g_free(k); g_free(v); }
                }
            }
        }
    }
    g_free(data);
    return ht;
}

GPtrArray *locale_dirs(void)
{
    GPtrArray *dirs = g_ptr_array_new_with_free_func(g_free);
    g_ptr_array_add(dirs, g_build_filename(g_get_user_data_dir(), "locale", NULL));
    g_ptr_array_add(dirs, g_strdup(LOCALEDIR));
    return dirs;
}

gchar *find_mo(const gchar *code)
{
    gchar *found = NULL;
    GPtrArray *dirs = locale_dirs();
    for (guint i = 0; i < dirs->len && !found; i++) {
        gchar *p = g_build_filename(g_ptr_array_index(dirs, i), code, "LC_MESSAGES",
                                    GETTEXT_DOMAIN ".mo", NULL);
        if (g_file_test(p, G_FILE_TEST_IS_REGULAR)) found = p;
        else g_free(p);
    }
    g_ptr_array_unref(dirs);
    return found;
}

void load_translations(const gchar *pref)
{
    if (tr_table) {
        g_hash_table_destroy(tr_table);
        tr_table = NULL;
    }
    gchar *path = NULL;
    if (pref && g_strcmp0(pref, "auto") != 0) {
        if (g_strcmp0(pref, "en") != 0) path = find_mo(pref);
    } else {
        const gchar * const *names = g_get_language_names();
        for (gint i = 0; names[i] && !path; i++) {
            if (g_strcmp0(names[i], "C") == 0) break;
            path = find_mo(names[i]);
        }
    }
    if (path) {
        tr_table = load_mo(path);
        g_free(path);
    }
}

void apply_lang_pref(GKeyFile *kf)
{
    gchar *lang = g_key_file_get_string(kf, "General", "lang", NULL);
    load_translations(lang);
    g_free(lang);
}

gint cmp_str_ptr(gconstpointer a, gconstpointer b)
{
    return g_strcmp0(*(gchar * const *)a, *(gchar * const *)b);
}

GPtrArray *list_languages(void)
{
    GPtrArray *arr = g_ptr_array_new_with_free_func(g_free);
    g_ptr_array_add(arr, g_strdup("auto"));
    g_ptr_array_add(arr, g_strdup("en"));
    GPtrArray *extra = g_ptr_array_new_with_free_func(g_free);
    GPtrArray *dirs = locale_dirs();
    for (guint i = 0; i < dirs->len; i++) {
        GDir *d = g_dir_open(g_ptr_array_index(dirs, i), 0, NULL);
        if (!d) continue;
        const gchar *name;
        while ((name = g_dir_read_name(d))) {
            if (g_strcmp0(name, "en") == 0) continue;
            gboolean dup = FALSE;
            for (guint k = 0; k < extra->len && !dup; k++)
                dup = g_strcmp0(g_ptr_array_index(extra, k), name) == 0;
            if (dup) continue;
            gchar *mo = g_build_filename(g_ptr_array_index(dirs, i), name, "LC_MESSAGES",
                                         GETTEXT_DOMAIN ".mo", NULL);
            if (g_file_test(mo, G_FILE_TEST_IS_REGULAR))
                g_ptr_array_add(extra, g_strdup(name));
            g_free(mo);
        }
        g_dir_close(d);
    }
    g_ptr_array_unref(dirs);
    g_ptr_array_sort(extra, cmp_str_ptr);
    for (guint i = 0; i < extra->len; i++)
        g_ptr_array_add(arr, g_strdup(g_ptr_array_index(extra, i)));
    g_ptr_array_unref(extra);
    return arr;
}

const gchar *language_label(const gchar *code)
{
    static const struct { const gchar *code, *name; } NAMES[] = {
        { "en", "English" }, { "es", "Español" }, { "pt", "Português" }, { "pt_BR", "Português (Brasil)" },
        { "fr", "Français" }, { "de", "Deutsch" }, { "it", "Italiano" }, { "ru", "Русский" },
        { "zh_CN", "中文 (简体)" }, { "ja", "日本語" }, { "pl", "Polski" }, { "nl", "Nederlands" },
        { "ca", "Català" }, { "gl", "Galego" }, { "eu", "Euskara" },
    };
    if (g_strcmp0(code, "auto") == 0) return _("Automatic (based on system)");
    for (gsize i = 0; i < G_N_ELEMENTS(NAMES); i++)
        if (g_strcmp0(NAMES[i].code, code) == 0) return NAMES[i].name;
    return code;
}
