/*
 * BPMenu LXDE - start menu plugin for LXPanel
 * settings_shortcuts.c: shortcut editor page of the configuration dialog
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

enum { COL_LABEL, COL_ICON, COL_PATH, COL_COUNT };

typedef struct {
    CM *cm;
    GtkWidget *tree;
    GtkListStore *store;
} Editor;

typedef struct {
    GtkWidget *dlg;
    GtkWidget *label;
    GtkWidget *path;
} EditFields;

static GPtrArray *store_to_array(GtkListStore *store)
{
    GPtrArray *arr = g_ptr_array_new_with_free_func(shortcut_free);
    GtkTreeModel *m = GTK_TREE_MODEL(store);
    GtkTreeIter it;
    gboolean ok = gtk_tree_model_get_iter_first(m, &it);
    while (ok) {
        gchar *l = NULL, *i = NULL, *p = NULL;
        gtk_tree_model_get(m, &it, COL_LABEL, &l, COL_ICON, &i, COL_PATH, &p, -1);
        g_ptr_array_add(arr, shortcut_new(l, i, p));
        g_free(l); g_free(i); g_free(p);
        ok = gtk_tree_model_iter_next(m, &it);
    }
    return arr;
}

static void fill_store(Editor *ed, GPtrArray *arr)
{
    gtk_list_store_clear(ed->store);
    for (guint i = 0; i < arr->len; i++) {
        const Shortcut *s = g_ptr_array_index(arr, i);
        gtk_list_store_insert_with_values(ed->store, NULL, -1,
            COL_LABEL, s->label, COL_ICON, s->icon, COL_PATH, s->path, -1);
    }
}

static void commit(Editor *ed)
{
    GPtrArray *arr = store_to_array(ed->store);
    save_shortcuts_config(arr);
    g_ptr_array_unref(arr);
    reload_and_rebuild(ed->cm);
}

static gboolean selected_iter(Editor *ed, GtkTreeIter *it)
{
    return gtk_tree_selection_get_selected(
        gtk_tree_view_get_selection(GTK_TREE_VIEW(ed->tree)), NULL, it);
}

static GtkWidget *top_window(Editor *ed)
{
    return gtk_widget_get_toplevel(ed->tree);
}

static gchar *pick_folder(GtkWidget *parent, const gchar *start)
{
    GtkWidget *fc = gtk_file_chooser_dialog_new(_("Select folder"), GTK_WINDOW(parent),
        GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER,
        _("_Cancel"), GTK_RESPONSE_CANCEL, _("_OK"), GTK_RESPONSE_ACCEPT, NULL);
    if (start && *start && g_path_is_absolute(start))
        gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(fc), start);
    gchar *res = NULL;
    if (gtk_dialog_run(GTK_DIALOG(fc)) == GTK_RESPONSE_ACCEPT)
        res = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(fc));
    gtk_widget_destroy(fc);
    return res;
}

static void on_browse_clicked(GtkButton *btn, gpointer ud)
{
    (void)btn;
    EditFields *f = (EditFields *)ud;
    gchar *dir = pick_folder(f->dlg, gtk_entry_get_text(GTK_ENTRY(f->path)));
    if (!dir) return;
    gtk_entry_set_text(GTK_ENTRY(f->path), dir);
    const gchar *cur = gtk_entry_get_text(GTK_ENTRY(f->label));
    if (!cur || !*cur) {
        gchar *base = g_path_get_basename(dir);
        gtk_entry_set_text(GTK_ENTRY(f->label), base);
        g_free(base);
    }
    g_free(dir);
}

static gboolean run_edit_dialog(GtkWidget *parent, gchar **label, gchar **icon, gchar **path)
{
    GtkWidget *dlg = gtk_dialog_new_with_buttons(_("Edit shortcut"), GTK_WINDOW(parent),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        _("_Cancel"), GTK_RESPONSE_CANCEL, _("_OK"), GTK_RESPONSE_OK, NULL);
    gtk_dialog_set_default_response(GTK_DIALOG(dlg), GTK_RESPONSE_OK);
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 8);
    gtk_container_set_border_width(GTK_CONTAINER(grid), 14);

    GtkWidget *e_label = gtk_entry_new();
    GtkWidget *e_path = gtk_entry_new();
    GtkWidget *e_icon = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(e_label), *label ? *label : "");
    gtk_entry_set_text(GTK_ENTRY(e_path), *path ? *path : "");
    gtk_entry_set_text(GTK_ENTRY(e_icon), *icon ? *icon : "folder");
    gtk_entry_set_activates_default(GTK_ENTRY(e_label), TRUE);
    gtk_entry_set_activates_default(GTK_ENTRY(e_path), TRUE);
    gtk_entry_set_activates_default(GTK_ENTRY(e_icon), TRUE);
    gtk_widget_set_hexpand(e_path, TRUE);
    gtk_widget_set_size_request(e_path, 280, -1);

    EditFields f = { dlg, e_label, e_path };
    GtkWidget *browse = gtk_button_new_with_label(_("Browse..."));
    g_signal_connect(browse, "clicked", G_CALLBACK(on_browse_clicked), &f);

    const gchar *names[3] = { _("Name:"), _("Folder or address:"), _("Icon:") };
    for (gint i = 0; i < 3; i++) {
        GtkWidget *l = gtk_label_new(names[i]);
        gtk_label_set_xalign(GTK_LABEL(l), 0.0);
        gtk_grid_attach(GTK_GRID(grid), l, 0, i, 1, 1);
    }
    gtk_grid_attach(GTK_GRID(grid), e_label, 1, 0, 2, 1);
    gtk_grid_attach(GTK_GRID(grid), e_path, 1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), browse, 2, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), e_icon, 1, 2, 2, 1);
    gtk_box_pack_start(GTK_BOX(gtk_dialog_get_content_area(GTK_DIALOG(dlg))), grid, TRUE, TRUE, 0);
    gtk_widget_show_all(dlg);

    gboolean ok = FALSE;
    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_OK) {
        const gchar *p = gtk_entry_get_text(GTK_ENTRY(e_path));
        if (p && *p) {
            const gchar *l = gtk_entry_get_text(GTK_ENTRY(e_label));
            const gchar *i = gtk_entry_get_text(GTK_ENTRY(e_icon));
            g_free(*path);
            *path = g_strdup(p);
            g_free(*label);
            *label = (l && *l) ? g_strdup(l) : g_path_get_basename(p);
            g_free(*icon);
            *icon = g_strdup(i && *i ? i : "folder");
            ok = TRUE;
        }
    }
    gtk_widget_destroy(dlg);
    return ok;
}

static void edit_selected(Editor *ed)
{
    GtkTreeIter it;
    if (!selected_iter(ed, &it)) return;
    gchar *l = NULL, *i = NULL, *p = NULL;
    gtk_tree_model_get(GTK_TREE_MODEL(ed->store), &it, COL_LABEL, &l, COL_ICON, &i, COL_PATH, &p, -1);
    if (run_edit_dialog(top_window(ed), &l, &i, &p)) {
        gtk_list_store_set(ed->store, &it, COL_LABEL, l, COL_ICON, i, COL_PATH, p, -1);
        commit(ed);
    }
    g_free(l); g_free(i); g_free(p);
}

static void on_add_clicked(GtkButton *btn, gpointer ud)
{
    (void)btn;
    Editor *ed = (Editor *)ud;
    gchar *dir = pick_folder(top_window(ed), g_get_home_dir());
    if (!dir) return;
    gchar *base = g_path_get_basename(dir);
    GtkTreeIter it;
    gtk_list_store_insert_with_values(ed->store, &it, -1,
        COL_LABEL, base, COL_ICON, "folder", COL_PATH, dir, -1);
    gtk_tree_selection_select_iter(gtk_tree_view_get_selection(GTK_TREE_VIEW(ed->tree)), &it);
    g_free(base);
    g_free(dir);
    commit(ed);
}

static void on_edit_clicked(GtkButton *btn, gpointer ud)
{
    (void)btn;
    edit_selected((Editor *)ud);
}

static void on_row_activated(GtkTreeView *tv, GtkTreePath *path, GtkTreeViewColumn *col, gpointer ud)
{
    (void)tv; (void)path; (void)col;
    edit_selected((Editor *)ud);
}

static void on_remove_clicked(GtkButton *btn, gpointer ud)
{
    (void)btn;
    Editor *ed = (Editor *)ud;
    GtkTreeIter it;
    if (!selected_iter(ed, &it)) return;
    gtk_list_store_remove(ed->store, &it);
    commit(ed);
}

static void move_selected(Editor *ed, gboolean up)
{
    GtkTreeIter it, other;
    if (!selected_iter(ed, &it)) return;
    other = it;
    gboolean ok = up ? gtk_tree_model_iter_previous(GTK_TREE_MODEL(ed->store), &other)
                     : gtk_tree_model_iter_next(GTK_TREE_MODEL(ed->store), &other);
    if (!ok) return;
    gtk_list_store_swap(ed->store, &it, &other);
    commit(ed);
}

static void on_move_clicked(GtkButton *btn, gpointer ud)
{
    move_selected((Editor *)ud, GPOINTER_TO_INT(g_object_get_data(G_OBJECT(btn), "up")));
}

static void on_reset_clicked(GtkButton *btn, gpointer ud)
{
    (void)btn;
    Editor *ed = (Editor *)ud;
    reset_shortcuts_config();
    reload_and_rebuild(ed->cm);
    GPtrArray *arr = shortcuts_copy_resolved(ed->cm);
    fill_store(ed, arr);
    g_ptr_array_unref(arr);
}

static GtkWidget *editor_button(const gchar *label, GCallback cb, Editor *ed)
{
    GtkWidget *b = gtk_button_new_with_label(label);
    g_signal_connect(b, "clicked", cb, ed);
    return b;
}

GtkWidget *build_shortcuts_page(CM *cm)
{
    GtkWidget *page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(page), 14);
    Editor *ed = g_new0(Editor, 1);
    ed->cm = cm;
    ed->store = gtk_list_store_new(COL_COUNT, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING);
    GPtrArray *arr = shortcuts_copy_resolved(cm);
    fill_store(ed, arr);
    g_ptr_array_unref(arr);

    ed->tree = gtk_tree_view_new_with_model(GTK_TREE_MODEL(ed->store));
    g_object_unref(ed->store);
    gtk_tree_view_set_reorderable(GTK_TREE_VIEW(ed->tree), FALSE);
    GtkTreeViewColumn *col = gtk_tree_view_column_new();
    gtk_tree_view_column_set_title(col, _("Name"));
    GtkCellRenderer *r = gtk_cell_renderer_pixbuf_new();
    gtk_tree_view_column_pack_start(col, r, FALSE);
    gtk_tree_view_column_add_attribute(col, r, "icon-name", COL_ICON);
    r = gtk_cell_renderer_text_new();
    gtk_tree_view_column_pack_start(col, r, TRUE);
    gtk_tree_view_column_add_attribute(col, r, "text", COL_LABEL);
    gtk_tree_view_append_column(GTK_TREE_VIEW(ed->tree), col);
    r = gtk_cell_renderer_text_new();
    g_object_set(r, "ellipsize", PANGO_ELLIPSIZE_MIDDLE, NULL);
    col = gtk_tree_view_column_new_with_attributes(_("Path"), r, "text", COL_PATH, NULL);
    gtk_tree_view_column_set_expand(col, TRUE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(ed->tree), col);
    g_signal_connect(ed->tree, "row-activated", G_CALLBACK(on_row_activated), ed);

    GtkWidget *sc = make_scroll(ed->tree, -1, 170);
    gtk_scrolled_window_set_shadow_type(GTK_SCROLLED_WINDOW(sc), GTK_SHADOW_IN);
    gtk_box_pack_start(GTK_BOX(page), sc, TRUE, TRUE, 0);

    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 6);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 6);
    gtk_grid_set_column_homogeneous(GTK_GRID(grid), TRUE);
    gtk_grid_attach(GTK_GRID(grid), editor_button(_("Add..."), G_CALLBACK(on_add_clicked), ed), 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), editor_button(_("Edit..."), G_CALLBACK(on_edit_clicked), ed), 1, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), editor_button(_("Remove"), G_CALLBACK(on_remove_clicked), ed), 2, 0, 1, 1);
    GtkWidget *up = editor_button(_("Up"), G_CALLBACK(on_move_clicked), ed);
    g_object_set_data(G_OBJECT(up), "up", GINT_TO_POINTER(1));
    gtk_grid_attach(GTK_GRID(grid), up, 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), editor_button(_("Down"), G_CALLBACK(on_move_clicked), ed), 1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), editor_button(_("Defaults"), G_CALLBACK(on_reset_clicked), ed), 2, 1, 1, 1);
    gtk_box_pack_start(GTK_BOX(page), grid, FALSE, FALSE, 0);
    g_object_set_data_full(G_OBJECT(page), "editor", ed, g_free);
    return page;
}
