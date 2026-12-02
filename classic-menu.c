#include <gtk/gtk.h>
#include <gdk/gdkx.h>
#include <gio/gio.h>
#include <gio/gdesktopappinfo.h>
#include <glib.h>
#include <string.h>
#include <glib/gstdio.h>
#include <errno.h>
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <lxpanel/plugin.h>
#include <libfm-1.0/fm.h>
#include <libfm-1.0/fm-file-properties.h>

static gboolean use_english = FALSE;

static void detect_lang(void)
{
    const gchar * const *names = g_get_language_names();
    for (gint i = 0; names[i]; i++) {
        if (g_str_has_prefix(names[i], "en")) { use_english = TRUE;  return; }
        if (g_str_has_prefix(names[i], "es")) { use_english = FALSE; return; }
    }
}

static void apply_lang_pref(GKeyFile *kf)
{
    gchar *lang = g_key_file_get_string(kf, "General", "lang", NULL);
    if (lang && g_strcmp0(lang, "es") == 0)      use_english = FALSE;
    else if (lang && g_strcmp0(lang, "en") == 0) use_english = TRUE;
    else                                          detect_lang();
    g_free(lang);
}

#define TR(es, en) (use_english ? (en) : (es))

#define CM_ICON_SIZE_LIST   20
#define CM_ICON_SIZE_FOOTER 16

typedef struct { const gchar *key, *label_es, *label_en, *icon; } Cat;
static const Cat CATS[] = {
    { "Network",     "Internet",                  "Internet",       "applications-internet"    },
    { "AudioVideo",  "Sonido y Vídeo",             "Sound & Video",  "applications-multimedia"  },
    { "Development", "Programación",               "Programming",    "applications-development" },
    { "Office",      "Oficina",                    "Office",         "applications-office"      },
    { "Graphics",    "Gráficos",                   "Graphics",       "applications-graphics"    },
    { "Game",        "Juegos",                     "Games",          "applications-games"       },
    { "Education",   "Educación",                  "Education",      "applications-education"   },
    { "Science",     "Ciencia",                    "Science",        "applications-science"     },
    { "Settings",    "Preferencias",               "Preferences",    "preferences-system"       },
    { "System",      "Herramientas del sistema",   "System Tools",   "applications-system"      },
    { "Utility",     "Accesorios",                 "Accessories",    "applications-utilities"   },
    { NULL, NULL, NULL, NULL }
};

typedef struct {
    GtkWidget   *panel_btn;
    GtkWidget   *panel_img;
    GtkWidget   *popup;
    GtkWidget   *search_entry;
    gint         icon_size;
    GtkWidget   *left_stack;
    GtkWidget   *toggle_btn;
    GtkWidget   *cats_lb;
    GtkWidget   *all_lb;
    GtkWidget   *right_stack;
    GtkWidget   *all_scroll;
    GtkWidget   *cat_apps_lb;
    GtkWidget   *catapps_scroll;
    GtkWidget   *favorites_lb;
    GtkWidget   *fav_scroll;
    GtkWidget   *fav_btn;
    GHashTable  *apps_by_cat;
    GList       *all_apps;
    GHashTable  *fav_set;
    gboolean     showing_all;
    gboolean     showing_favorites;
    const gchar *sel_cat;
    const gchar *hover_cat;
    gboolean     hotkey_enabled;
    gint         super_pressed_kc;
    guint32      super_press_time;
    guint        leave_timer;
    guint        refresh_timer;
    gboolean     inhibit_reset;
    GList       *monitors;
} CM;

static gchar *config_file(const gchar *name)
{
    static gchar *dir = NULL;
    if (!dir) {
        dir = g_build_filename(g_get_user_config_dir(), "classic-menu", NULL);
        if (g_mkdir_with_parents(dir, 0700) != 0)
            g_warning("classic-menu: no se pudo crear %s: %s", dir, g_strerror(errno));
    }
    return g_build_filename(dir, name, NULL);
}

static GKeyFile *config_load(gchar **out_path)
{
    gchar *p = config_file("config.ini");
    GKeyFile *kf = g_key_file_new();
    g_key_file_load_from_file(kf, p, G_KEY_FILE_NONE, NULL);
    *out_path = p;
    return kf;
}

static void config_save(GKeyFile *kf, const gchar *path)
{
    GError *err = NULL;
    if (!g_key_file_save_to_file(kf, path, &err)) {
        g_warning("classic-menu: no se pudo guardar %s: %s", path, err->message);
        g_error_free(err);
    }
}

static gchar *filename_to_key(const gchar *fn)
{
    gchar *utf8 = g_filename_to_utf8(fn, -1, NULL, NULL, NULL);
    return utf8 ? utf8 : g_strdup(fn);
}

static gchar *key_to_filename(const gchar *key)
{
    gchar *fn = g_filename_from_utf8(key, -1, NULL, NULL, NULL);
    return fn ? fn : g_strdup(key);
}

static GdkPixbuf *load_scaled_pixbuf(const gchar *filename, gint size)
{
    GError *err = NULL;
    GdkPixbuf *pb = gdk_pixbuf_new_from_file_at_scale(filename, -1, size, TRUE, &err);
    if (pb) return pb;
    g_warning("classic-menu: gdk_pixbuf_new_from_file_at_scale falló para %s: %s",
              filename, err ? err->message : "razón desconocida");
    g_clear_error(&err);

    GdkPixbuf *raw = gdk_pixbuf_new_from_file(filename, &err);
    if (!raw) {
        g_warning("classic-menu: gdk_pixbuf_new_from_file también falló para %s: %s"
                  " (¿falta el loader de gdk-pixbuf para este formato? probar "
                  "'sudo gdk-pixbuf-query-loaders --update-cache')",
                  filename, err ? err->message : "razón desconocida");
        g_clear_error(&err);
        return NULL;
    }
    gint w = gdk_pixbuf_get_width(raw), h = gdk_pixbuf_get_height(raw);
    gint nh = size, nw = h > 0 ? (w * size) / h : size;
    pb = gdk_pixbuf_scale_simple(raw, nw > 0 ? nw : size, nh, GDK_INTERP_BILINEAR);
    g_object_unref(raw);
    return pb;
}

static GHashTable *load_fav_set(void)
{
    GHashTable *ht = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
    gchar *p = config_file("favorites.txt");
    gchar *contents = NULL;
    if (g_file_get_contents(p, &contents, NULL, NULL)) {
        gchar **lines = g_strsplit(contents, "\n", -1);
        for (gint i = 0; lines[i]; i++) {
            g_strstrip(lines[i]);
            if (*lines[i])
                g_hash_table_insert(ht, g_strdup(lines[i]), GINT_TO_POINTER(1));
        }
        g_strfreev(lines); g_free(contents);
    }
    g_free(p); return ht;
}

static void save_fav_set(GHashTable *ht)
{
    GString *buf = g_string_new(NULL);
    GHashTableIter iter; gpointer key;
    g_hash_table_iter_init(&iter, ht);
    while (g_hash_table_iter_next(&iter, &key, NULL))
        g_string_append_printf(buf, "%s\n", (gchar *)key);
    gchar *p = config_file("favorites.txt");
    g_file_set_contents(p, buf->str, buf->len, NULL);
    g_free(p); g_string_free(buf, TRUE);
}

static gboolean is_favorite(CM *cm, const gchar *id)
{
    if (!id || !cm->fav_set) return FALSE;
    return g_hash_table_contains(cm->fav_set, id);
}
static void add_favorite(CM *cm, const gchar *id)
{
    if (!id) return;
    g_hash_table_insert(cm->fav_set, g_strdup(id), GINT_TO_POINTER(1));
    save_fav_set(cm->fav_set);
}
static void remove_favorite(CM *cm, const gchar *id)
{
    if (!id) return;
    g_hash_table_remove(cm->fav_set, id);
    save_fav_set(cm->fav_set);
}

static GtkWidget *make_icon_image(GtkIconTheme *th, const gchar *name, gint sz)
{
    GdkPixbuf *pb = gtk_icon_theme_load_icon(th, name, sz, GTK_ICON_LOOKUP_FORCE_SIZE, NULL);
    GtkWidget *img;
    if (pb) {
        img = gtk_image_new_from_pixbuf(pb);
        g_object_unref(pb);
    } else {

        img = gtk_image_new_from_icon_name(name, GTK_ICON_SIZE_MENU);
        gtk_image_set_pixel_size(GTK_IMAGE(img), sz);
    }
    return img;
}

static GdkPixbuf *load_app_icon(GAppInfo *info, gint sz)
{
    GtkIconTheme *th = gtk_icon_theme_get_default();
    GIcon *icon = g_app_info_get_icon(info);
    GdkPixbuf *pb = NULL;
    if (icon) {
        if (G_IS_THEMED_ICON(icon)) {
            const gchar * const *ns = g_themed_icon_get_names(G_THEMED_ICON(icon));
            for (gint i = 0; ns && ns[i] && !pb; i++)
                pb = gtk_icon_theme_load_icon(th, ns[i], sz, GTK_ICON_LOOKUP_FORCE_SIZE, NULL);
        } else if (G_IS_FILE_ICON(icon)) {
            GFile *f = g_file_icon_get_file(G_FILE_ICON(icon));
            gchar *path = g_file_get_path(f);
            if (path) { pb = gdk_pixbuf_new_from_file_at_scale(path, sz, sz, TRUE, NULL); g_free(path); }
        }
    }
    if (!pb)
        pb = gtk_icon_theme_load_icon(th, "application-x-executable", sz, GTK_ICON_LOOKUP_FORCE_SIZE, NULL);
    return pb;
}

static void refresh_favorites(CM *cm);
static void hide_popup(CM *cm);
static void on_fav_btn_clicked(GtkButton *btn, gpointer ud);
static gboolean reset_to_shortcuts_cb(gpointer ud);
static gboolean on_applist_motion(GtkWidget *w, GdkEventMotion *ev, gpointer ud);
static gboolean on_applist_leave(GtkWidget *w, GdkEventCrossing *ev, gpointer ud);
static void populate_cat_apps(CM *cm, const gchar *key);
static void close_all_views(CM *cm);
static void open_all_apps(CM *cm);
static void open_favorites(CM *cm);
static void open_category(CM *cm, const gchar *key);
static gboolean on_panel_btn_press(GtkWidget *widget, GdkEventButton *ev, gpointer ud);
static void on_ctx_menu_hide(GtkWidget *menu, gpointer ud);
static gboolean do_pointer_grab(gpointer data);
static void grab_super(CM *cm);
static void ungrab_super(CM *cm);
static void on_hotkey_check_toggled(GtkToggleButton *btn, gpointer ud);

static void cancel_leave_timer(CM *cm)
{
    if (cm->leave_timer) {
        g_source_remove(cm->leave_timer);
        cm->leave_timer = 0;
    }
}

static void schedule_leave_timer(CM *cm)
{
    if (!cm->leave_timer)
        cm->leave_timer = g_timeout_add(200, reset_to_shortcuts_cb, cm);
}

static void set_fav_active(CM *cm, gboolean active)
{
    if (!cm->fav_btn) return;
    g_signal_handlers_block_by_func(cm->fav_btn, on_fav_btn_clicked, cm);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(cm->fav_btn), active);
    g_signal_handlers_unblock_by_func(cm->fav_btn, on_fav_btn_clicked, cm);
}

static void close_all_views(CM *cm)
{

    cancel_leave_timer(cm);

    cm->showing_all = FALSE;
    gtk_button_set_label(GTK_BUTTON(cm->toggle_btn), TR("☰  Todas las apps", "☰  All apps"));
    gtk_stack_set_visible_child_name(GTK_STACK(cm->left_stack), "cats");

    cm->showing_favorites = FALSE;
    set_fav_active(cm, FALSE);

    cm->sel_cat = NULL;
    gtk_list_box_unselect_all(GTK_LIST_BOX(cm->cats_lb));

    gtk_stack_set_visible_child_name(GTK_STACK(cm->right_stack), "shortcuts");
}

static void open_all_apps(CM *cm)
{
    close_all_views(cm);
    cm->showing_all = TRUE;
    gtk_button_set_label(GTK_BUTTON(cm->toggle_btn), TR("←  Categorías", "←  Categories"));
    gtk_stack_set_visible_child_name(GTK_STACK(cm->left_stack), "all");
}

static void open_favorites(CM *cm)
{
    close_all_views(cm);
    cm->showing_favorites = TRUE;
    set_fav_active(cm, TRUE);
    refresh_favorites(cm);
    gtk_stack_set_visible_child_name(GTK_STACK(cm->right_stack), "favorites");
}

static void open_category(CM *cm, const gchar *key)
{
    close_all_views(cm);
    cm->sel_cat = key;
    populate_cat_apps(cm, key);
    gtk_stack_set_visible_child_name(GTK_STACK(cm->right_stack), "catapps");
}

typedef struct { CM *cm; GAppInfo *info; } AppCtx;

static void on_ctx_properties(GtkMenuItem *item, gpointer ud)
{
    (void)item;
    AppCtx *ctx = (AppCtx *)ud;
    if (!G_IS_DESKTOP_APP_INFO(ctx->info)) return;
    const gchar *path = g_desktop_app_info_get_filename(G_DESKTOP_APP_INFO(ctx->info));
    if (!path) return;
    hide_popup(ctx->cm);
    FmPath *fmp = fm_path_new_for_path(path);
    FmFileInfo *fi = fm_file_info_new_from_native_file(fmp, path, NULL);
    fm_path_unref(fmp);
    if (!fi) return;
    FmFileInfoList *list = fm_file_info_list_new();
    fm_file_info_list_push_tail(list, fi);
    fm_file_info_unref(fi);
    fm_show_file_properties(NULL, list);
    fm_file_info_list_unref(list);
}

static void on_ctx_add_desktop(GtkMenuItem *item, gpointer ud)
{
    (void)item;
    AppCtx *ctx = (AppCtx *)ud;
    if (!G_IS_DESKTOP_APP_INFO(ctx->info)) return;
    const gchar *desktop_dir = g_get_user_special_dir(G_USER_DIRECTORY_DESKTOP);
    if (!desktop_dir) return;
    const gchar *path = g_desktop_app_info_get_filename(G_DESKTOP_APP_INFO(ctx->info));
    if (!path) return;
    const gchar *id = g_app_info_get_id(ctx->info);
    if (!id) return;
    g_mkdir_with_parents(desktop_dir, 0755);
    gchar *dst = g_build_filename(desktop_dir, id, NULL);
    if (g_file_test(dst, G_FILE_TEST_EXISTS) || g_file_test(dst, G_FILE_TEST_IS_SYMLINK))
        g_unlink(dst);
    GFile *fdst = g_file_new_for_path(dst);
    GError *err = NULL;
    g_file_make_symbolic_link(fdst, path, NULL, &err);
    if (err) g_error_free(err);
    g_object_unref(fdst); g_free(dst);
}

static void on_ctx_add_fav(GtkMenuItem *item, gpointer ud)
{
    (void)item;
    AppCtx *ctx = (AppCtx *)ud;
    add_favorite(ctx->cm, g_app_info_get_id(ctx->info));
    refresh_favorites(ctx->cm);
}
static void on_ctx_rem_fav(GtkMenuItem *item, gpointer ud)
{
    (void)item;
    AppCtx *ctx = (AppCtx *)ud;
    remove_favorite(ctx->cm, g_app_info_get_id(ctx->info));
    refresh_favorites(ctx->cm);
}

#define CTX_ITEM(menu_, label_, cb_, cm_, info_) do {           \
    GtkWidget *_it = gtk_menu_item_new_with_label(label_);      \
    AppCtx *_ctx = g_new(AppCtx, 1);                            \
    _ctx->cm = (cm_); _ctx->info = (info_);                     \
    g_object_set_data_full(G_OBJECT(_it), "ctx", _ctx, g_free);\
    g_signal_connect(_it, "activate", G_CALLBACK(cb_), _ctx);  \
    gtk_menu_shell_append(GTK_MENU_SHELL(menu_), _it);          \
} while(0)

static void on_ctx_menu_hide(GtkWidget *menu, gpointer ud)
{
    (void)menu;
    CM *cm = (CM *)ud;
    if (gtk_widget_get_visible(cm->popup))
        g_idle_add(do_pointer_grab, cm);
    else
        cm->inhibit_reset = FALSE;
}

static void show_app_context_menu(CM *cm, GAppInfo *info, GdkEventButton *ev)
{
    GdkDisplay *dpy = gtk_widget_get_display(cm->popup);
    cm->inhibit_reset = TRUE;
    gdk_seat_ungrab(gdk_display_get_default_seat(dpy));

    gboolean fav = is_favorite(cm, g_app_info_get_id(info));
    GtkWidget *menu = gtk_menu_new();

    gtk_style_context_add_class(gtk_widget_get_style_context(menu), "cm-ctxmenu");
    CTX_ITEM(menu, TR("  Propiedades", "  Properties"), on_ctx_properties,  cm, info);
    CTX_ITEM(menu, TR("  Añadir al escritorio", "  Add to desktop"),  on_ctx_add_desktop, cm, info);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), gtk_separator_menu_item_new());
    if (fav)
        CTX_ITEM(menu, TR("✕  Quitar de favoritos", "✕  Remove from favorites"), on_ctx_rem_fav, cm, info);
    else
        CTX_ITEM(menu, TR("★  Agregar a favoritos", "★  Add to favorites"), on_ctx_add_fav, cm, info);
    gtk_widget_show_all(menu);
    g_signal_connect(menu, "hide", G_CALLBACK(on_ctx_menu_hide), cm);
    gtk_menu_popup_at_pointer(GTK_MENU(menu), (GdkEvent *)ev);
}

static gboolean on_listbox_right_click(GtkWidget *lb, GdkEventButton *ev, gpointer ud)
{
    if (ev->button != 3) return FALSE;
    CM *cm = (CM *)ud;
    GtkListBoxRow *row = gtk_list_box_get_row_at_y(GTK_LIST_BOX(lb), (gint)ev->y);
    if (!row) return FALSE;
    GAppInfo *info = G_APP_INFO(g_object_get_data(G_OBJECT(row), "appinfo"));
    if (!info) return FALSE;
    show_app_context_menu(cm, info, ev);
    return TRUE;
}

static void clear_listbox(GtkListBox *lb)
{
    GList *ch = gtk_container_get_children(GTK_CONTAINER(lb));
    for (GList *c = ch; c; c = c->next)
        gtk_widget_destroy(GTK_WIDGET(c->data));
    g_list_free(ch);
}

static GtkWidget *make_app_row(GAppInfo *info, gint icon_sz, CM *cm)
{
    GtkWidget *row = gtk_list_box_row_new();

    gtk_widget_set_can_focus(row, FALSE);
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(box), 4);
    GdkPixbuf *pb = load_app_icon(info, icon_sz);
    GtkWidget *img = pb ? gtk_image_new_from_pixbuf(pb)
                        : gtk_image_new_from_icon_name("application-x-executable", GTK_ICON_SIZE_MENU);
    if (pb) g_object_unref(pb);
    GtkWidget *lbl = gtk_label_new(g_app_info_get_display_name(info));
    gtk_label_set_xalign(GTK_LABEL(lbl), 0.0);
    gtk_label_set_ellipsize(GTK_LABEL(lbl), PANGO_ELLIPSIZE_END);
    gtk_box_pack_start(GTK_BOX(box), img, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), lbl, TRUE,  TRUE,  0);
    gtk_container_add(GTK_CONTAINER(row), box);
    g_object_set_data_full(G_OBJECT(row), "appinfo", g_object_ref(info), g_object_unref);
    const gchar *desc = g_app_info_get_description(info);
    if (desc && *desc)
        gtk_widget_set_tooltip_text(row, desc);
    return row;
}

static gboolean app_in_cat(GAppInfo *info, const gchar *key)
{
    if (!G_IS_DESKTOP_APP_INFO(info)) return FALSE;
    const gchar *cats = g_desktop_app_info_get_categories(G_DESKTOP_APP_INFO(info));
    if (!cats) return FALSE;
    gchar **parts = g_strsplit(cats, ";", -1);
    gboolean found = FALSE;
    for (gint i = 0; parts[i] && !found; i++)
        found = (g_strcmp0(parts[i], key) == 0);
    g_strfreev(parts);
    return found;
}

static gint cmp_apps(gconstpointer a, gconstpointer b, gpointer ud)
{
    (void)ud;
    return g_utf8_collate(g_app_info_get_display_name((GAppInfo *)a),
                          g_app_info_get_display_name((GAppInfo *)b));
}

static void build_app_data(CM *cm)
{
    GList *all = g_app_info_get_all(), *it;
    GList *visible = NULL;
    for (it = all; it; it = it->next)
        if (g_app_info_should_show(G_APP_INFO(it->data)))
            visible = g_list_prepend(visible, g_object_ref(it->data));
    g_list_free_full(all, g_object_unref);
    cm->all_apps = g_list_sort_with_data(visible, cmp_apps, NULL);

    cm->apps_by_cat = g_hash_table_new_full(
        g_str_hash, g_str_equal, NULL, (GDestroyNotify)g_list_free);
    for (gint i = 0; CATS[i].key; i++) {
        GList *list = NULL;
        for (it = cm->all_apps; it; it = it->next)
            if (app_in_cat(G_APP_INFO(it->data), CATS[i].key))
                list = g_list_prepend(list, it->data);
        if (list)
            g_hash_table_insert(cm->apps_by_cat, (gpointer)CATS[i].key, g_list_reverse(list));
    }
}

static void refresh_favorites(CM *cm)
{
    clear_listbox(GTK_LIST_BOX(cm->favorites_lb));
    gboolean any = FALSE;
    for (GList *it = cm->all_apps; it; it = it->next) {
        GAppInfo *info = G_APP_INFO(it->data);
        if (!is_favorite(cm, g_app_info_get_id(info))) continue;
        gtk_list_box_insert(GTK_LIST_BOX(cm->favorites_lb), make_app_row(info, CM_ICON_SIZE_LIST, cm), -1);
        any = TRUE;
    }
    if (!any) {
        GtkWidget *row = gtk_list_box_row_new();
        GtkWidget *lbl = gtk_label_new(TR("Sin favoritos aún", "No favorites yet"));
        gtk_widget_set_margin_top(lbl, 6);
        gtk_widget_set_sensitive(lbl, FALSE);
        gtk_container_add(GTK_CONTAINER(row), lbl);
        gtk_list_box_row_set_activatable(GTK_LIST_BOX_ROW(row), FALSE);
        gtk_widget_set_can_focus(row, FALSE);
        gtk_list_box_insert(GTK_LIST_BOX(cm->favorites_lb), row, -1);
    }
    gtk_widget_show_all(cm->favorites_lb);
}

static void hide_popup(CM *cm)
{
    if (!gtk_widget_get_visible(cm->popup)) return;
    GdkDisplay *dpy = gtk_widget_get_display(cm->popup);
    gdk_seat_ungrab(gdk_display_get_default_seat(dpy));
    gtk_grab_remove(cm->popup);
    gtk_widget_hide(cm->popup);
    gtk_widget_unset_state_flags(cm->panel_btn, GTK_STATE_FLAG_ACTIVE);
}

static void reset_view(CM *cm)
{
    cancel_leave_timer(cm);
    close_all_views(cm);
    cm->hover_cat = NULL;
    gtk_widget_set_sensitive(cm->toggle_btn, TRUE);
}

static gboolean do_pointer_grab(gpointer data)
{
    CM *cm = (CM *)data;
    if (!gtk_widget_get_visible(cm->popup)) { cm->inhibit_reset = FALSE; return G_SOURCE_REMOVE; }
    GdkWindow *gdk_win = gtk_widget_get_window(cm->popup);
    if (!gdk_win) return G_SOURCE_CONTINUE;
    GdkSeat *seat = gdk_display_get_default_seat(gdk_window_get_display(gdk_win));
    GdkGrabStatus st = gdk_seat_grab(seat, gdk_win,
                  GDK_SEAT_CAPABILITY_ALL_POINTING | GDK_SEAT_CAPABILITY_KEYBOARD,
                  TRUE, NULL, NULL, NULL, NULL);
    if (st == GDK_GRAB_SUCCESS) {
        cm->inhibit_reset = FALSE;

        gtk_widget_grab_focus(cm->search_entry);
        return G_SOURCE_REMOVE;
    }
    return G_SOURCE_CONTINUE;
}

static void show_popup(CM *cm)
{
    if (gtk_widget_get_visible(cm->popup)) return;
    gtk_widget_set_state_flags(cm->panel_btn, GTK_STATE_FLAG_ACTIVE, FALSE);
    gtk_entry_set_text(GTK_ENTRY(cm->search_entry), "");
    reset_view(cm);
    gtk_widget_show_all(cm->popup);
    lxpanel_plugin_adjust_popup_position(cm->popup, cm->panel_btn);
    GdkWindow *btn_win = gtk_widget_get_window(cm->panel_btn);
    guint32 present_time = btn_win ? gdk_x11_get_server_time(btn_win) : GDK_CURRENT_TIME;
    gtk_window_present_with_time(GTK_WINDOW(cm->popup), present_time);
    gtk_widget_grab_focus(cm->search_entry);
    gtk_grab_add(cm->popup);
    g_idle_add(do_pointer_grab, cm);
}

static void on_app_activated(GtkListBox *lb, GtkListBoxRow *row, gpointer ud)
{
    (void)lb;
    CM *cm = (CM *)ud;
    GAppInfo *info = G_APP_INFO(g_object_get_data(G_OBJECT(row), "appinfo"));
    if (!info) return;
    GError *e = NULL;
    if (!g_app_info_launch(info, NULL, NULL, &e) && e)
        g_error_free(e);
    hide_popup(cm);
}

static gboolean filter_all(GtkListBoxRow *row, gpointer ud)
{
    CM *cm = (CM *)ud;
    const gchar *needle = gtk_entry_get_text(GTK_ENTRY(cm->search_entry));
    if (!needle || !*needle) return TRUE;
    GAppInfo *info = G_APP_INFO(g_object_get_data(G_OBJECT(row), "appinfo"));
    if (!info) return FALSE;
    gchar *name = g_utf8_strdown(g_app_info_get_display_name(info), -1);
    gchar *ndl  = g_utf8_strdown(needle, -1);
    gboolean m  = strstr(name, ndl) != NULL;
    if (!m) {
        const gchar *desc = g_app_info_get_description(info);
        if (desc) { gchar *d = g_utf8_strdown(desc, -1); m = strstr(d, ndl) != NULL; g_free(d); }
    }
    g_free(name); g_free(ndl);
    return m;
}

static gboolean select_first_result(gpointer data)
{
    CM *cm = (CM *)data;
    const gchar *text = gtk_entry_get_text(GTK_ENTRY(cm->search_entry));
    if (!text || !*text) return G_SOURCE_REMOVE;
    GtkListBox *lb = GTK_LIST_BOX(cm->all_lb);
    for (gint i = 0; ; i++) {
        GtkListBoxRow *row = gtk_list_box_get_row_at_index(lb, i);
        if (!row) break;
        if (filter_all(row, cm)) {
            gtk_list_box_select_row(lb, row);
            break;
        }
    }
    return G_SOURCE_REMOVE;
}

static void on_search_changed(GtkEditable *editable, gpointer ud)
{
    (void)editable;
    CM *cm = (CM *)ud;
    const gchar *text = gtk_entry_get_text(GTK_ENTRY(cm->search_entry));
    gtk_list_box_invalidate_filter(GTK_LIST_BOX(cm->all_lb));
    if (text && *text) {

        if (!cm->showing_all) open_all_apps(cm);
        gtk_widget_set_sensitive(cm->toggle_btn, FALSE);
        gtk_list_box_unselect_all(GTK_LIST_BOX(cm->all_lb));
        g_idle_add(select_first_result, cm);
    } else {
        gtk_widget_set_sensitive(cm->toggle_btn, TRUE);
        gtk_stack_set_visible_child_name(GTK_STACK(cm->left_stack),
                                         cm->showing_all ? "all" : "cats");
        gtk_list_box_unselect_all(GTK_LIST_BOX(cm->all_lb));
    }
}

static void populate_cat_apps(CM *cm, const gchar *key)
{
    clear_listbox(GTK_LIST_BOX(cm->cat_apps_lb));
    GList *apps = g_hash_table_lookup(cm->apps_by_cat, key);
    if (!apps) {
        GtkWidget *row = gtk_list_box_row_new();
        GtkWidget *lbl = gtk_label_new(TR("Sin aplicaciones", "No applications"));
        gtk_widget_set_margin_top(lbl, 12);
        gtk_container_add(GTK_CONTAINER(row), lbl);
        gtk_list_box_row_set_activatable(GTK_LIST_BOX_ROW(row), FALSE);
        gtk_widget_set_can_focus(row, FALSE);
        gtk_list_box_insert(GTK_LIST_BOX(cm->cat_apps_lb), row, -1);
    } else {
        for (GList *it = apps; it; it = it->next)
            gtk_list_box_insert(GTK_LIST_BOX(cm->cat_apps_lb),
                                make_app_row(G_APP_INFO(it->data), CM_ICON_SIZE_LIST, cm), -1);
    }
    gtk_widget_show_all(cm->cat_apps_lb);
}

static void on_cat_activated(GtkListBox *lb, GtkListBoxRow *row, gpointer ud)
{
    (void)lb;
    CM *cm = (CM *)ud;
    const gchar *key = g_object_get_data(G_OBJECT(row), "cat-key");
    if (!key) return;

    cm->hover_cat = key;

    gboolean already_open = !cm->showing_favorites && !cm->showing_all && key == cm->sel_cat;
    cancel_leave_timer(cm);

    if (already_open) {
        close_all_views(cm);
        return;
    }
    open_category(cm, key);
}

static void on_toggle_view(GtkButton *btn, gpointer ud)
{
    (void)btn;
    CM *cm = (CM *)ud;
    if (cm->showing_all) close_all_views(cm); else open_all_apps(cm);
}

static void on_fav_btn_clicked(GtkButton *btn, gpointer ud)
{
    (void)btn;
    CM *cm = (CM *)ud;
    if (cm->showing_favorites) close_all_views(cm); else open_favorites(cm);
}

static gboolean on_fav_enter(GtkWidget *w, GdkEventCrossing *ev, gpointer ud)
{
    (void)w;
    if (ev->detail == GDK_NOTIFY_INFERIOR) return FALSE;
    CM *cm = (CM *)ud;
    cancel_leave_timer(cm);

    if (!cm->showing_favorites) open_favorites(cm);
    return FALSE;
}

static gboolean on_fav_leave(GtkWidget *w, GdkEventCrossing *ev, gpointer ud)
{
    (void)w;
    if (ev->detail == GDK_NOTIFY_INFERIOR) return FALSE;
    CM *cm = (CM *)ud;
    if (cm->inhibit_reset) return FALSE;
    if (cm->showing_favorites)
        schedule_leave_timer(cm);
    return FALSE;
}

static void on_shortcut_clicked(GtkButton *btn, gpointer ud)
{
    CM *cm = (CM *)ud;
    const gchar *uri = g_object_get_data(G_OBJECT(btn), "uri");
    if (uri) {
        GError *e = NULL;
        g_app_info_launch_default_for_uri(uri, NULL, &e);
        if (e) g_error_free(e);
    }
    hide_popup(cm);
}

static GtkWidget *make_shortcut_btn(GtkIconTheme *th, const gchar *label,
                                    const gchar *icon_name, const gchar *uri, CM *cm)
{
    GtkWidget *btn = gtk_button_new();
    gtk_button_set_relief(GTK_BUTTON(btn), GTK_RELIEF_NONE);
    gtk_style_context_add_class(gtk_widget_get_style_context(btn), "cm-btn");
    gtk_widget_set_can_focus(btn, FALSE);
    gtk_widget_set_halign(btn, GTK_ALIGN_FILL);
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(box), 4);
    gtk_box_pack_start(GTK_BOX(box), make_icon_image(th, icon_name, CM_ICON_SIZE_LIST), FALSE, FALSE, 0);
    GtkWidget *lbl = gtk_label_new(label);
    gtk_label_set_xalign(GTK_LABEL(lbl), 0.0);
    gtk_box_pack_start(GTK_BOX(box), lbl, TRUE, TRUE, 0);
    gtk_container_add(GTK_CONTAINER(btn), box);
    if (uri) g_object_set_data_full(G_OBJECT(btn), "uri", g_strdup(uri), g_free);
    g_signal_connect(btn, "clicked", G_CALLBACK(on_shortcut_clicked), cm);
    return btn;
}

static void on_run_clicked(GtkButton *btn, gpointer ud)
{
    (void)btn;
    CM *cm = (CM *)ud;
    hide_popup(cm);
    GtkWidget *dlg = gtk_dialog_new_with_buttons(
        TR("Ejecutar", "Run"), NULL, GTK_DIALOG_MODAL,
        TR("_Cancelar", "_Cancel"), GTK_RESPONSE_CANCEL,
        TR("_Ejecutar", "_Run"),    GTK_RESPONSE_OK, NULL);
    gtk_window_set_default_size(GTK_WINDOW(dlg), 420, -1);
    gtk_dialog_set_default_response(GTK_DIALOG(dlg), GTK_RESPONSE_OK);
    GtkWidget *entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry), TR("Ingresa un comando...", "Enter a command..."));
    gtk_entry_set_activates_default(GTK_ENTRY(entry), TRUE);
    GtkWidget *ca = gtk_dialog_get_content_area(GTK_DIALOG(dlg));
    gtk_container_set_border_width(GTK_CONTAINER(ca), 16);
    gtk_box_pack_start(GTK_BOX(ca), entry, TRUE, TRUE, 0);
    gtk_widget_show_all(dlg);
    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_OK) {
        const gchar *cmd = gtk_entry_get_text(GTK_ENTRY(entry));
        if (cmd && *cmd) g_spawn_command_line_async(cmd, NULL);
    }
    gtk_widget_destroy(dlg);
}

static GtkWidget *build_right_shortcuts(CM *cm)
{
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkIconTheme *th = gtk_icon_theme_get_default();

    typedef struct { const gchar *es, *en, *icon; GUserDirectory dir; gboolean home; } SC;
    static const SC SCS[] = {
        { "Carpeta personal", "Home folder", "user-home",        0,                          TRUE  },
        { "Documentos",       "Documents",   "folder-documents", G_USER_DIRECTORY_DOCUMENTS, FALSE },
        { "Imágenes",         "Pictures",    "folder-pictures",  G_USER_DIRECTORY_PICTURES,  FALSE },
        { "Música",           "Music",       "folder-music",     G_USER_DIRECTORY_MUSIC,     FALSE },
        { "Vídeos",           "Videos",      "folder-videos",    G_USER_DIRECTORY_VIDEOS,    FALSE },
        { "Descargas",        "Downloads",   "folder-download",  G_USER_DIRECTORY_DOWNLOAD,  FALSE },
    };
    for (gsize i = 0; i < G_N_ELEMENTS(SCS); i++) {
        gchar *uri;
        if (SCS[i].home) {
            uri = g_filename_to_uri(g_get_home_dir(), NULL, NULL);
        } else {
            const gchar *path = g_get_user_special_dir(SCS[i].dir);
            uri = path ? g_filename_to_uri(path, NULL, NULL) : NULL;
        }
        if (uri) {
            gtk_box_pack_start(GTK_BOX(vbox),
                               make_shortcut_btn(th, TR(SCS[i].es, SCS[i].en), SCS[i].icon, uri, cm),
                               FALSE, FALSE, 0);
            g_free(uri);
        }
    }

    return vbox;
}

static void on_logout_clicked(GtkButton *btn, gpointer ud)
{
    (void)btn;
    CM *cm = (CM *)ud;
    hide_popup(cm);
    g_spawn_command_line_async("lxde-logout", NULL);
}

static gboolean on_popup_button_press(GtkWidget *popup, GdkEventButton *ev, gpointer ud)
{
    if (ev->type != GDK_BUTTON_PRESS) return FALSE;
    CM *cm = (CM *)ud;
    GdkWindow *popup_win = gtk_widget_get_window(popup);
    if (!popup_win) return FALSE;
    gdouble rx = ev->x_root, ry = ev->y_root;

    GdkWindow *btn_win = gtk_widget_get_window(cm->panel_btn);
    if (btn_win) {
        GtkAllocation alloc;
        gtk_widget_get_allocation(cm->panel_btn, &alloc);
        gint bx, by;
        gdk_window_get_origin(btn_win, &bx, &by);
        bx += alloc.x; by += alloc.y;
        if (rx >= bx && ry >= by &&
            rx < bx + alloc.width && ry < by + alloc.height) {
            hide_popup(cm);
            return TRUE;
        }
    }

    gint px, py;
    gdk_window_get_origin(popup_win, &px, &py);
    if (rx >= px && ry >= py &&
        rx < px + gdk_window_get_width(popup_win) &&
        ry < py + gdk_window_get_height(popup_win))
        return FALSE;
    hide_popup(cm);
    return TRUE;
}

static gboolean on_popup_key_press(GtkWidget *w, GdkEventKey *ev, gpointer ud)
{
    (void)w;
    CM *cm = (CM *)ud;
    if (ev->keyval == GDK_KEY_Escape  ||
        ev->keyval == GDK_KEY_Super_L ||
        ev->keyval == GDK_KEY_Super_R)
    { hide_popup(cm); return TRUE; }
    return FALSE;
}

static void apply_css(void)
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

        ".cm-list row:selected {"
        "  background-image: none;"
        "  background-color: alpha(@theme_fg_color, 0.08);"
        "  box-shadow: inset 0 0 0 2px alpha(@theme_fg_color, 0.4);"
        "  border-radius: 4px;"
        "  color: @theme_fg_color;"
        "}"
        ".cm-list row:selected:focus { outline: none; }"

        ".cm-btn { background-image: none; box-shadow: none; }"
        ".cm-btn:hover, .cm-btn:checked {"
        "  background-image: none;"
        "  background-color: alpha(@theme_fg_color, 0.08);"
        "  box-shadow: inset 0 0 0 2px alpha(@theme_fg_color, 0.4);"
        "}"

        ".cm-ctxmenu menuitem:hover, .cm-ctxmenu menuitem:selected {"
        "  background-image: none;"
        "  background-color: alpha(@theme_fg_color, 0.08);"
        "  box-shadow: inset 0 0 0 2px alpha(@theme_fg_color, 0.4);"
        "  color: @theme_fg_color;"
        "}", -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),
        GTK_STYLE_PROVIDER(p), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(p);
}

static gint cmp_cats_alpha(gconstpointer a, gconstpointer b)
{
    const Cat *ca = *(const Cat **)a, *cb = *(const Cat **)b;
    return g_utf8_collate(TR(ca->label_es, ca->label_en), TR(cb->label_es, cb->label_en));
}

static void populate_cats_lb(CM *cm)
{
    GtkIconTheme *th = gtk_icon_theme_get_default();
    GPtrArray *sorted_cats = g_ptr_array_new();
    for (gint i = 0; CATS[i].key; i++)
        if (g_hash_table_contains(cm->apps_by_cat, CATS[i].key))
            g_ptr_array_add(sorted_cats, (gpointer)&CATS[i]);
    g_ptr_array_sort(sorted_cats, cmp_cats_alpha);
    for (guint ci = 0; ci < sorted_cats->len; ci++) {
        const Cat *cat = g_ptr_array_index(sorted_cats, ci);
        GtkWidget *row = gtk_list_box_row_new();
        gtk_widget_set_can_focus(row, FALSE);
        GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
        gtk_container_set_border_width(GTK_CONTAINER(box), 4);
        gtk_box_pack_start(GTK_BOX(box), make_icon_image(th, cat->icon, CM_ICON_SIZE_LIST), FALSE, FALSE, 0);
        GtkWidget *lbl = gtk_label_new(TR(cat->label_es, cat->label_en));
        gtk_label_set_xalign(GTK_LABEL(lbl), 0.0);
        gtk_box_pack_start(GTK_BOX(box), lbl, TRUE, TRUE, 0);
        gtk_container_add(GTK_CONTAINER(row), box);
        g_object_set_data(G_OBJECT(row), "cat-key", (gpointer)cat->key);
        gtk_list_box_insert(GTK_LIST_BOX(cm->cats_lb), row, -1);
    }
    g_ptr_array_free(sorted_cats, TRUE);
    gtk_widget_show_all(cm->cats_lb);
}

static void populate_all_lb(CM *cm)
{
    for (GList *it = cm->all_apps; it; it = it->next)
        gtk_list_box_insert(GTK_LIST_BOX(cm->all_lb),
                            make_app_row(G_APP_INFO(it->data), CM_ICON_SIZE_LIST, cm), -1);
    gtk_widget_show_all(cm->all_lb);
}

static gboolean do_refresh_apps(gpointer data)
{
    CM *cm = (CM *)data;
    cm->refresh_timer = 0;

    gboolean was_open = gtk_widget_get_visible(cm->popup);
    const gchar *keep_cat = cm->sel_cat;

    g_list_free_full(cm->all_apps, g_object_unref);
    cm->all_apps = NULL;
    g_hash_table_destroy(cm->apps_by_cat);
    cm->apps_by_cat = NULL;
    build_app_data(cm);

    clear_listbox(GTK_LIST_BOX(cm->cats_lb));
    populate_cats_lb(cm);
    clear_listbox(GTK_LIST_BOX(cm->all_lb));
    populate_all_lb(cm);
    refresh_favorites(cm);

    if (!was_open) {

        reset_view(cm);
        return G_SOURCE_REMOVE;
    }

    if (keep_cat) {
        cm->sel_cat = keep_cat;
        populate_cat_apps(cm, keep_cat);
        for (gint i = 0; ; i++) {
            GtkListBoxRow *row = gtk_list_box_get_row_at_index(GTK_LIST_BOX(cm->cats_lb), i);
            if (!row) break;
            if (g_object_get_data(G_OBJECT(row), "cat-key") == keep_cat) {
                gtk_list_box_select_row(GTK_LIST_BOX(cm->cats_lb), row);
                break;
            }
        }
    }

    return G_SOURCE_REMOVE;
}

static void on_apps_dir_changed(GFileMonitor *mon, GFile *file, GFile *other,
                                GFileMonitorEvent ev, gpointer data)
{
    (void)mon; (void)file; (void)other;
    if (ev != G_FILE_MONITOR_EVENT_CREATED &&
        ev != G_FILE_MONITOR_EVENT_DELETED &&
        ev != G_FILE_MONITOR_EVENT_RENAMED)
        return;
    CM *cm = (CM *)data;
    if (cm->refresh_timer) g_source_remove(cm->refresh_timer);
    cm->refresh_timer = g_timeout_add(1500, do_refresh_apps, cm);
}

static void setup_monitors(CM *cm)
{
    const gchar * const *sysdirs = g_get_system_data_dirs();
    GPtrArray *dirs = g_ptr_array_new();
    g_ptr_array_add(dirs, g_build_filename(g_get_user_data_dir(), "applications", NULL));
    for (gint i = 0; sysdirs[i]; i++)
        g_ptr_array_add(dirs, g_build_filename(sysdirs[i], "applications", NULL));

    for (guint i = 0; i < dirs->len; i++) {
        GFile *gf = g_file_new_for_path((gchar *)dirs->pdata[i]);
        GFileMonitor *mon = g_file_monitor_directory(gf, G_FILE_MONITOR_NONE, NULL, NULL);
        g_object_unref(gf);
        if (mon) {
            g_signal_connect(mon, "changed", G_CALLBACK(on_apps_dir_changed), cm);
            cm->monitors = g_list_prepend(cm->monitors, mon);
        }
        g_free(dirs->pdata[i]);
    }
    g_ptr_array_free(dirs, TRUE);
}

static GtkListBoxRow *find_first_visible_row(GtkListBox *lb, CM *cm)
{
    for (gint i = 0; ; i++) {
        GtkListBoxRow *row = gtk_list_box_get_row_at_index(lb, i);
        if (!row) return NULL;
        if (filter_all(row, cm)) return row;
    }
}

static void ensure_row_visible(GtkWidget *scroll, GtkWidget *row)
{
    GtkAdjustment *vadj = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(scroll));
    GtkAllocation ra;
    gtk_widget_get_allocation(row, &ra);
    gdouble top  = gtk_adjustment_get_value(vadj);
    gdouble page = gtk_adjustment_get_page_size(vadj);
    if (ra.y < top)
        gtk_adjustment_set_value(vadj, ra.y);
    else if (ra.y + ra.height > top + page)
        gtk_adjustment_set_value(vadj, ra.y + ra.height - page);
}

static void select_relative_row(CM *cm, gint direction)
{
    GtkListBox *lb = GTK_LIST_BOX(cm->all_lb);
    GtkListBoxRow *cur = gtk_list_box_get_selected_row(lb);
    GtkListBoxRow *target = NULL;

    if (cur && filter_all(cur, cm)) {
        gint idx = gtk_list_box_row_get_index(cur);
        for (gint i = idx + direction; !target; i += direction) {
            GtkListBoxRow *row = gtk_list_box_get_row_at_index(lb, i);
            if (!row) break;
            if (filter_all(row, cm)) target = row;
        }
        if (!target) target = cur;
    } else {
        target = find_first_visible_row(lb, cm);
    }
    if (!target) return;

    gtk_list_box_select_row(lb, target);
    ensure_row_visible(cm->all_scroll, GTK_WIDGET(target));
}

static gboolean on_search_key_press(GtkWidget *w, GdkEventKey *ev, gpointer ud)
{
    (void)w;
    CM *cm = (CM *)ud;
    if (ev->keyval != GDK_KEY_Return && ev->keyval != GDK_KEY_KP_Enter &&
        ev->keyval != GDK_KEY_Down && ev->keyval != GDK_KEY_Up)
        return FALSE;
    const gchar *text = gtk_entry_get_text(GTK_ENTRY(cm->search_entry));
    if (!text || !*text) return FALSE;

    if (ev->keyval == GDK_KEY_Down || ev->keyval == GDK_KEY_Up) {
        select_relative_row(cm, ev->keyval == GDK_KEY_Down ? 1 : -1);
        return TRUE;
    }

    GtkListBox *lb = GTK_LIST_BOX(cm->all_lb);
    GtkListBoxRow *row = gtk_list_box_get_selected_row(lb);
    if (!row || !filter_all(row, cm))
        row = find_first_visible_row(lb, cm);
    if (row) g_signal_emit_by_name(lb, "row-activated", row);
    return TRUE;
}

static gboolean pointer_inside(GtkWidget *w)
{
    if (!w || !gtk_widget_get_realized(w)) return FALSE;
    GdkWindow *win = gtk_widget_get_window(w);
    if (!win) return FALSE;
    GdkDevice *ptr = gdk_seat_get_pointer(
        gdk_display_get_default_seat(gdk_window_get_display(win)));
    gint mx, my;
    gdk_device_get_position(ptr, NULL, &mx, &my);
    GtkAllocation a;
    gtk_widget_get_allocation(w, &a);
    gint ox, oy;
    gdk_window_get_origin(win, &ox, &oy);
    return mx >= ox && my >= oy && mx < ox + a.width && my < oy + a.height;
}

static gboolean reset_to_shortcuts_cb(gpointer ud)
{
    CM *cm = (CM *)ud;
    cm->leave_timer = 0;

    if (cm->inhibit_reset ||
        pointer_inside(cm->cats_lb) || pointer_inside(cm->catapps_scroll) ||
        pointer_inside(cm->fav_btn) || pointer_inside(cm->fav_scroll)) {
        schedule_leave_timer(cm);
        return G_SOURCE_REMOVE;
    }

    close_all_views(cm);
    return G_SOURCE_REMOVE;
}

static gboolean on_cats_motion(GtkWidget *w, GdkEventMotion *ev, gpointer ud)
{
    CM *cm = (CM *)ud;

    on_applist_motion(w, ev, NULL);

    GtkListBoxRow *row = gtk_list_box_get_row_at_y(GTK_LIST_BOX(w), (gint)ev->y);
    const gchar *key = row ? g_object_get_data(G_OBJECT(row), "cat-key") : NULL;
    if (!key) { cm->hover_cat = NULL; return FALSE; }

    if (key == cm->hover_cat) return FALSE;
    cm->hover_cat = key;

    cancel_leave_timer(cm);
    if (key == cm->sel_cat && !cm->showing_favorites && !cm->showing_all) return FALSE;
    open_category(cm, key);
    return FALSE;
}

static gboolean on_cats_leave(GtkWidget *w, GdkEventCrossing *ev, gpointer ud)
{
    (void)w;
    if (ev->detail == GDK_NOTIFY_INFERIOR) return FALSE;
    CM *cm = (CM *)ud;
    cm->hover_cat = NULL;
    if (cm->showing_all || cm->inhibit_reset) return FALSE;
    schedule_leave_timer(cm);
    return FALSE;
}

static gboolean on_catapps_enter(GtkWidget *w, GdkEventCrossing *ev, gpointer ud)
{
    (void)w;
    if (ev->detail == GDK_NOTIFY_INFERIOR) return FALSE;
    cancel_leave_timer((CM *)ud);
    return FALSE;
}

static gboolean on_catapps_leave(GtkWidget *w, GdkEventCrossing *ev, gpointer ud)
{
    (void)w;
    if (ev->detail == GDK_NOTIFY_INFERIOR) return FALSE;
    CM *cm = (CM *)ud;
    if (cm->showing_all || cm->inhibit_reset) return FALSE;
    schedule_leave_timer(cm);
    return FALSE;
}

static gboolean on_applist_motion(GtkWidget *w, GdkEventMotion *ev, gpointer ud)
{
    (void)ud;
    GtkListBoxRow *row = gtk_list_box_get_row_at_y(GTK_LIST_BOX(w), (gint)ev->y);
    if (row)
        gtk_list_box_select_row(GTK_LIST_BOX(w), row);
    else
        gtk_list_box_unselect_all(GTK_LIST_BOX(w));
    return FALSE;
}

static gboolean on_applist_leave(GtkWidget *w, GdkEventCrossing *ev, gpointer ud)
{
    (void)ud;
    if (ev->detail == GDK_NOTIFY_INFERIOR) return FALSE;
    gtk_list_box_unselect_all(GTK_LIST_BOX(w));
    return FALSE;
}

static gboolean on_favorites_enter(GtkWidget *w, GdkEventCrossing *ev, gpointer ud)
{
    (void)w;
    if (ev->detail == GDK_NOTIFY_INFERIOR) return FALSE;
    cancel_leave_timer((CM *)ud);
    return FALSE;
}

static gboolean on_favorites_leave(GtkWidget *w, GdkEventCrossing *ev, gpointer ud)
{
    (void)w;
    if (ev->detail == GDK_NOTIFY_INFERIOR) return FALSE;
    CM *cm = (CM *)ud;
    if (cm->inhibit_reset) return FALSE;
    schedule_leave_timer(cm);
    return FALSE;
}

static GtkWidget *build_popup(CM *cm)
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

    cm->search_entry = gtk_search_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(cm->search_entry), TR("Buscar programas...", "Search programs..."));
    gtk_widget_set_margin_top(cm->search_entry, 6);
    gtk_widget_set_margin_bottom(cm->search_entry, 6);
    gtk_widget_set_margin_start(cm->search_entry, 8);
    gtk_widget_set_margin_end(cm->search_entry, 8);
    g_signal_connect(cm->search_entry, "changed",         G_CALLBACK(on_search_changed),   cm);
    g_signal_connect(cm->search_entry, "key-press-event", G_CALLBACK(on_search_key_press),  cm);
    gtk_box_pack_start(GTK_BOX(frame), cm->search_entry, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(frame), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 0);

    GtkWidget *middle = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_box_pack_start(GTK_BOX(frame), middle, TRUE, TRUE, 0);

    GtkWidget *left_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_size_request(left_vbox, 230, -1);
    gtk_style_context_add_class(gtk_widget_get_style_context(left_vbox), "cm-left");
    gtk_box_pack_start(GTK_BOX(middle), left_vbox, FALSE, FALSE, 0);

    cm->toggle_btn = gtk_button_new_with_label(TR("☰  Todas las apps", "☰  All apps"));
    gtk_button_set_relief(GTK_BUTTON(cm->toggle_btn), GTK_RELIEF_NONE);
    gtk_style_context_add_class(gtk_widget_get_style_context(cm->toggle_btn), "cm-btn");

    gtk_widget_set_can_focus(cm->toggle_btn, FALSE);
    gtk_widget_set_margin_top(cm->toggle_btn, 4);
    gtk_widget_set_margin_start(cm->toggle_btn, 4);
    gtk_widget_set_margin_end(cm->toggle_btn, 4);

    g_signal_connect(cm->toggle_btn, "clicked", G_CALLBACK(on_toggle_view), cm);
    gtk_box_pack_start(GTK_BOX(left_vbox), cm->toggle_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(left_vbox), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 2);

    cm->left_stack = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(cm->left_stack), GTK_STACK_TRANSITION_TYPE_NONE);
    gtk_box_pack_start(GTK_BOX(left_vbox), cm->left_stack, TRUE, TRUE, 0);

    GtkWidget *cats_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(cats_scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(cats_scroll, -1, 290);
    cm->cats_lb = gtk_list_box_new();
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(cm->cats_lb), GTK_SELECTION_SINGLE);
    gtk_style_context_add_class(gtk_widget_get_style_context(cm->cats_lb), "cm-list");
    g_signal_connect(cm->cats_lb, "row-activated", G_CALLBACK(on_cat_activated), cm);
    gtk_widget_add_events(cm->cats_lb, GDK_POINTER_MOTION_MASK | GDK_LEAVE_NOTIFY_MASK);
    g_signal_connect(cm->cats_lb, "motion-notify-event", G_CALLBACK(on_cats_motion), cm);
    g_signal_connect(cm->cats_lb, "leave-notify-event",  G_CALLBACK(on_cats_leave),  cm);
    GtkIconTheme *th = gtk_icon_theme_get_default();
    populate_cats_lb(cm);
    gtk_container_add(GTK_CONTAINER(cats_scroll), cm->cats_lb);
    gtk_stack_add_named(GTK_STACK(cm->left_stack), cats_scroll, "cats");

    cm->all_scroll = gtk_scrolled_window_new(NULL, NULL);
    GtkWidget *all_scroll = cm->all_scroll;
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(all_scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(all_scroll, -1, 290);
    cm->all_lb = gtk_list_box_new();
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(cm->all_lb), GTK_SELECTION_SINGLE);
    gtk_style_context_add_class(gtk_widget_get_style_context(cm->all_lb), "cm-list");
    gtk_list_box_set_filter_func(GTK_LIST_BOX(cm->all_lb), filter_all, cm, NULL);
    g_signal_connect(cm->all_lb, "row-activated",      G_CALLBACK(on_app_activated),      cm);
    g_signal_connect(cm->all_lb, "button-press-event", G_CALLBACK(on_listbox_right_click), cm);

    gtk_widget_add_events(cm->all_lb, GDK_POINTER_MOTION_MASK | GDK_LEAVE_NOTIFY_MASK);
    g_signal_connect(cm->all_lb, "motion-notify-event", G_CALLBACK(on_applist_motion), NULL);
    g_signal_connect(cm->all_lb, "leave-notify-event",  G_CALLBACK(on_applist_leave),  NULL);
    populate_all_lb(cm);
    gtk_container_add(GTK_CONTAINER(all_scroll), cm->all_lb);
    gtk_stack_add_named(GTK_STACK(cm->left_stack), all_scroll, "all");
    gtk_stack_set_visible_child_name(GTK_STACK(cm->left_stack), "cats");

    gtk_box_pack_start(GTK_BOX(middle), gtk_separator_new(GTK_ORIENTATION_VERTICAL), FALSE, FALSE, 0);

    GtkWidget *right_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_size_request(right_vbox, 230, -1);
    gtk_box_pack_start(GTK_BOX(middle), right_vbox, FALSE, FALSE, 0);

    cm->fav_btn = gtk_toggle_button_new();
    gtk_button_set_relief(GTK_BUTTON(cm->fav_btn), GTK_RELIEF_NONE);
    gtk_style_context_add_class(gtk_widget_get_style_context(cm->fav_btn), "cm-btn");
    gtk_widget_set_can_focus(cm->fav_btn, FALSE);
    gtk_widget_set_margin_top(cm->fav_btn, 4);
    gtk_widget_set_margin_start(cm->fav_btn, 4);
    gtk_widget_set_margin_end(cm->fav_btn, 4);
    {
        GtkWidget *fav_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);

        const gchar *fav_icon = gtk_icon_theme_has_icon(th, "emblem-favorite")
                                 ? "emblem-favorite" : "starred";
        gtk_box_pack_start(GTK_BOX(fav_box), make_icon_image(th, fav_icon, CM_ICON_SIZE_LIST),
                           FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(fav_box), gtk_label_new(TR("Favoritos", "Favorites")), FALSE, FALSE, 0);
        gtk_container_add(GTK_CONTAINER(cm->fav_btn), fav_box);
    }
    g_signal_connect(cm->fav_btn, "clicked", G_CALLBACK(on_fav_btn_clicked), cm);
    gtk_widget_add_events(cm->fav_btn, GDK_ENTER_NOTIFY_MASK | GDK_LEAVE_NOTIFY_MASK);
    g_signal_connect(cm->fav_btn, "enter-notify-event", G_CALLBACK(on_fav_enter), cm);
    g_signal_connect(cm->fav_btn, "leave-notify-event",  G_CALLBACK(on_fav_leave),  cm);
    gtk_box_pack_start(GTK_BOX(right_vbox), cm->fav_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(right_vbox), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 2);

    cm->right_stack = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(cm->right_stack), GTK_STACK_TRANSITION_TYPE_NONE);
    gtk_box_pack_start(GTK_BOX(right_vbox), cm->right_stack, TRUE, TRUE, 0);

    gtk_stack_add_named(GTK_STACK(cm->right_stack), build_right_shortcuts(cm), "shortcuts");

    cm->catapps_scroll = gtk_scrolled_window_new(NULL, NULL);
    GtkWidget *catapps_scroll = cm->catapps_scroll;
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(catapps_scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    cm->cat_apps_lb = gtk_list_box_new();
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(cm->cat_apps_lb), GTK_SELECTION_SINGLE);
    gtk_style_context_add_class(gtk_widget_get_style_context(cm->cat_apps_lb), "cm-list");
    g_signal_connect(cm->cat_apps_lb, "row-activated",      G_CALLBACK(on_app_activated),      cm);
    g_signal_connect(cm->cat_apps_lb, "button-press-event", G_CALLBACK(on_listbox_right_click), cm);
    gtk_widget_add_events(cm->cat_apps_lb, GDK_POINTER_MOTION_MASK | GDK_LEAVE_NOTIFY_MASK);
    g_signal_connect(cm->cat_apps_lb, "motion-notify-event", G_CALLBACK(on_applist_motion), NULL);
    g_signal_connect(cm->cat_apps_lb, "leave-notify-event",  G_CALLBACK(on_applist_leave),  NULL);
    gtk_container_add(GTK_CONTAINER(catapps_scroll), cm->cat_apps_lb);
    gtk_widget_add_events(catapps_scroll, GDK_ENTER_NOTIFY_MASK | GDK_LEAVE_NOTIFY_MASK);
    g_signal_connect(catapps_scroll, "enter-notify-event", G_CALLBACK(on_catapps_enter), cm);
    g_signal_connect(catapps_scroll, "leave-notify-event", G_CALLBACK(on_catapps_leave), cm);
    gtk_stack_add_named(GTK_STACK(cm->right_stack), catapps_scroll, "catapps");

    cm->fav_scroll = gtk_scrolled_window_new(NULL, NULL);
    GtkWidget *fav_scroll = cm->fav_scroll;
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(fav_scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    cm->favorites_lb = gtk_list_box_new();
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(cm->favorites_lb), GTK_SELECTION_SINGLE);
    gtk_style_context_add_class(gtk_widget_get_style_context(cm->favorites_lb), "cm-list");
    g_signal_connect(cm->favorites_lb, "row-activated",      G_CALLBACK(on_app_activated),      cm);
    g_signal_connect(cm->favorites_lb, "button-press-event", G_CALLBACK(on_listbox_right_click), cm);
    gtk_widget_add_events(cm->favorites_lb, GDK_POINTER_MOTION_MASK | GDK_LEAVE_NOTIFY_MASK);
    g_signal_connect(cm->favorites_lb, "motion-notify-event", G_CALLBACK(on_applist_motion), NULL);
    g_signal_connect(cm->favorites_lb, "leave-notify-event",  G_CALLBACK(on_applist_leave),  NULL);
    gtk_container_add(GTK_CONTAINER(fav_scroll), cm->favorites_lb);
    gtk_widget_add_events(fav_scroll, GDK_ENTER_NOTIFY_MASK | GDK_LEAVE_NOTIFY_MASK);
    g_signal_connect(fav_scroll, "enter-notify-event", G_CALLBACK(on_favorites_enter), cm);
    g_signal_connect(fav_scroll, "leave-notify-event", G_CALLBACK(on_favorites_leave), cm);
    gtk_stack_add_named(GTK_STACK(cm->right_stack), fav_scroll, "favorites");
    gtk_stack_set_visible_child_name(GTK_STACK(cm->right_stack), "shortcuts");

    gtk_box_pack_start(GTK_BOX(frame), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 0);
    GtkWidget *footer = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_container_set_border_width(GTK_CONTAINER(footer), 6);
    gtk_style_context_add_class(gtk_widget_get_style_context(footer), "cm-footer");

    {
        GtkWidget *run_btn = gtk_button_new();
        gtk_button_set_relief(GTK_BUTTON(run_btn), GTK_RELIEF_NONE);
        gtk_style_context_add_class(gtk_widget_get_style_context(run_btn), "cm-btn");
        gtk_widget_set_can_focus(run_btn, FALSE);
        GtkWidget *run_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        gtk_container_set_border_width(GTK_CONTAINER(run_box), 2);
        gtk_box_pack_start(GTK_BOX(run_box), make_icon_image(th, "system-run", CM_ICON_SIZE_FOOTER), FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(run_box), gtk_label_new(TR("Ejecutar...", "Run...")), FALSE, FALSE, 0);
        gtk_container_add(GTK_CONTAINER(run_btn), run_box);
        g_signal_connect(run_btn, "clicked", G_CALLBACK(on_run_clicked), cm);
        gtk_box_pack_start(GTK_BOX(footer), run_btn, FALSE, FALSE, 0);
    }

    GtkWidget *logout_btn = gtk_button_new();
    gtk_button_set_relief(GTK_BUTTON(logout_btn), GTK_RELIEF_NONE);
    gtk_style_context_add_class(gtk_widget_get_style_context(logout_btn), "cm-btn");
    gtk_widget_set_can_focus(logout_btn, FALSE);
    {
        GtkWidget *lb_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        gtk_box_pack_start(GTK_BOX(lb_box), make_icon_image(th, "system-shutdown", CM_ICON_SIZE_FOOTER), FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(lb_box), gtk_label_new(TR("Salir", "Log out")), FALSE, FALSE, 0);
        gtk_container_add(GTK_CONTAINER(logout_btn), lb_box);
    }
    g_signal_connect(logout_btn, "clicked", G_CALLBACK(on_logout_clicked), cm);
    gtk_box_pack_end(GTK_BOX(footer), logout_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(frame), footer, FALSE, FALSE, 0);

    gtk_widget_add_events(win, GDK_BUTTON_PRESS_MASK);
    g_signal_connect(win, "button-press-event", G_CALLBACK(on_popup_button_press), cm);
    g_signal_connect(win, "key-press-event",    G_CALLBACK(on_popup_key_press),    cm);
    return win;
}

static gboolean on_panel_btn_press(GtkWidget *widget, GdkEventButton *ev, gpointer ud)
{
    (void)widget;
    if (ev->type != GDK_BUTTON_PRESS || ev->button != 1) return FALSE;
    CM *cm = (CM *)ud;
    if (gtk_widget_get_visible(cm->popup))
        hide_popup(cm);
    else
        show_popup(cm);
    return TRUE;
}

static void on_icon_chooser_file_set(GtkFileChooserButton *chooser, gpointer ud)
{
    CM *cm = (CM *)ud;
    gchar *fn = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(chooser));
    if (!fn) return;
    gchar *p; GKeyFile *kf = config_load(&p);
    gchar *fn_key = filename_to_key(fn);
    g_key_file_set_string(kf, "General", "icon_path", fn_key);
    g_free(fn_key);
    config_save(kf, p);
    g_key_file_free(kf); g_free(p);
    gint sz = cm->icon_size > 0 ? cm->icon_size : 24;
    GdkPixbuf *pb = load_scaled_pixbuf(fn, sz);
    if (pb) {
        gtk_image_set_from_pixbuf(GTK_IMAGE(cm->panel_img), pb);
        g_object_unref(pb);
        gtk_widget_queue_draw(cm->panel_img);
        gtk_widget_queue_draw(cm->panel_btn);
    } else {
        g_warning("classic-menu: no se pudo cargar el ícono elegido (%s); se mantiene el anterior", fn);
    }
    g_free(fn);
}

static void on_hotkey_check_toggled(GtkToggleButton *btn, gpointer ud)
{
    CM *cm = (CM *)ud;
    cm->hotkey_enabled = gtk_toggle_button_get_active(btn);
    gchar *p; GKeyFile *kf = config_load(&p);
    g_key_file_set_boolean(kf, "General", "hotkey_enabled", cm->hotkey_enabled);
    config_save(kf, p);
    g_key_file_free(kf); g_free(p);
    if (cm->hotkey_enabled)
        grab_super(cm);
    else
        ungrab_super(cm);
}

static void on_lang_combo_changed(GtkComboBox *combo, gpointer ud)
{
    CM *cm = (CM *)ud;
    gint idx = gtk_combo_box_get_active(combo);
    const gchar *val = idx == 1 ? "es" : idx == 2 ? "en" : "auto";

    gchar *p; GKeyFile *kf = config_load(&p);
    g_key_file_set_string(kf, "General", "lang", val);
    apply_lang_pref(kf);
    config_save(kf, p);
    g_key_file_free(kf); g_free(p);

    if (cm->popup) gtk_widget_destroy(cm->popup);
    cm->popup = build_popup(cm);
}

static GtkWidget *cm_config(LXPanel *panel, GtkWidget *instance)
{
    (void)panel;
    CM *cm = lxpanel_plugin_get_data(instance);
    GtkWidget *dlg = gtk_dialog_new_with_buttons(
        TR("Configurar Menú Clásico", "Configure Classic Menu"), NULL,
        GTK_DIALOG_DESTROY_WITH_PARENT,
        TR("_Cerrar", "_Close"), GTK_RESPONSE_CLOSE, NULL);
    gtk_window_set_default_size(GTK_WINDOW(dlg), 440, -1);
    GtkWidget *ca = gtk_dialog_get_content_area(GTK_DIALOG(dlg));
    gtk_container_set_border_width(GTK_CONTAINER(ca), 14);
    gtk_box_set_spacing(GTK_BOX(ca), 10);

    GtkWidget *lbl_icon = gtk_label_new(TR("Ícono del botón de menú:", "Menu button icon:"));
    gtk_label_set_xalign(GTK_LABEL(lbl_icon), 0.0);
    gtk_box_pack_start(GTK_BOX(ca), lbl_icon, FALSE, FALSE, 0);
    GtkWidget *chooser = gtk_file_chooser_button_new(TR("Seleccionar ícono", "Select icon"), GTK_FILE_CHOOSER_ACTION_OPEN);
    GtkFileFilter *ff = gtk_file_filter_new();
    gtk_file_filter_set_name(ff, TR("Imágenes (PNG, SVG, XPM)", "Images (PNG, SVG, XPM)"));
    gtk_file_filter_add_mime_type(ff, "image/*");
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(chooser), ff);
    gchar *p; GKeyFile *kf = config_load(&p);
    gchar *cur = g_key_file_get_string(kf, "General", "icon_path", NULL);
    if (cur) {
        gchar *cur_fn = key_to_filename(cur);
        gtk_file_chooser_set_filename(GTK_FILE_CHOOSER(chooser), cur_fn);
        g_free(cur_fn);
        g_free(cur);
    }
    g_key_file_free(kf); g_free(p);
    g_signal_connect(chooser, "file-set", G_CALLBACK(on_icon_chooser_file_set), cm);
    gtk_box_pack_start(GTK_BOX(ca), chooser, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(ca), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 2);

    GtkWidget *lbl_hk = gtk_label_new(TR("Atajo de teclado:", "Keyboard shortcut:"));
    gtk_label_set_xalign(GTK_LABEL(lbl_hk), 0.0);
    gtk_box_pack_start(GTK_BOX(ca), lbl_hk, FALSE, FALSE, 0);
    GtkWidget *hotkey_check = gtk_check_button_new_with_label(
        TR("Tecla Super (\xe2\x8a\x9e) abre y cierra el men\xc3\xba",
           "Super key (\xe2\x8a\x9e) opens and closes the menu"));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(hotkey_check), cm->hotkey_enabled);
    g_signal_connect(hotkey_check, "toggled", G_CALLBACK(on_hotkey_check_toggled), cm);
    gtk_box_pack_start(GTK_BOX(ca), hotkey_check, FALSE, FALSE, 0);

    GtkWidget *note = gtk_label_new(TR(
        "Puede causar conflictos con otros atajos del sistema.",
        "May conflict with other system shortcuts."));
    gtk_label_set_xalign(GTK_LABEL(note), 0.0);
    gtk_widget_set_sensitive(note, FALSE);
    gtk_box_pack_start(GTK_BOX(ca), note, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(ca), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 2);

    GtkWidget *lbl_lang = gtk_label_new("Idioma / Language:");
    gtk_label_set_xalign(GTK_LABEL(lbl_lang), 0.0);
    gtk_box_pack_start(GTK_BOX(ca), lbl_lang, FALSE, FALSE, 0);
    GtkWidget *lang_combo = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(lang_combo),
        TR("Automático (según el sistema)", "Automatic (based on system)"));
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(lang_combo), "Español");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(lang_combo), "English");
    gchar *pl; GKeyFile *klf = config_load(&pl);
    gint lang_idx = 0;
    gchar *lv = g_key_file_get_string(klf, "General", "lang", NULL);
    if (lv && g_strcmp0(lv, "es") == 0) lang_idx = 1;
    else if (lv && g_strcmp0(lv, "en") == 0) lang_idx = 2;
    g_free(lv);
    g_key_file_free(klf); g_free(pl);
    gtk_combo_box_set_active(GTK_COMBO_BOX(lang_combo), lang_idx);
    g_signal_connect(lang_combo, "changed", G_CALLBACK(on_lang_combo_changed), cm);
    gtk_box_pack_start(GTK_BOX(ca), lang_combo, FALSE, FALSE, 0);

    gtk_widget_show_all(ca);
    return dlg;
}

static GdkFilterReturn super_key_filter(GdkXEvent *xev, GdkEvent *ev, gpointer ud)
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
    if (gtk_widget_get_visible(cm->popup))
        hide_popup(cm);
    else
        show_popup(cm);
    return GDK_FILTER_REMOVE;
}

static gboolean super_grab_failed = FALSE;

static int super_grab_error_handler(Display *d, XErrorEvent *ev)
{
    (void)d;
    if (ev->error_code == BadAccess)
        super_grab_failed = TRUE;
    return 0;
}

static void grab_super(CM *cm)
{
    GdkDisplay *dpy  = gdk_display_get_default();
    GdkWindow  *root = gdk_screen_get_root_window(gdk_screen_get_default());
    Display    *xdpy = GDK_DISPLAY_XDISPLAY(dpy);
    Window      xroot = GDK_WINDOW_XID(root);
    KeyCode kl = XKeysymToKeycode(xdpy, XK_Super_L);
    KeyCode kr = XKeysymToKeycode(xdpy, XK_Super_R);
    unsigned int mods[] = { 0, Mod2Mask, LockMask, Mod2Mask | LockMask };

    super_grab_failed = FALSE;
    XErrorHandler prev_handler = XSetErrorHandler(super_grab_error_handler);
    for (int i = 0; i < 4; i++) {
        if (kl) XGrabKey(xdpy, kl, mods[i], xroot, True, GrabModeAsync, GrabModeAsync);
        if (kr) XGrabKey(xdpy, kr, mods[i], xroot, True, GrabModeAsync, GrabModeAsync);
    }
    XSync(xdpy, False);
    XSetErrorHandler(prev_handler);

    if (super_grab_failed)
        g_warning("classic-menu: no se pudo capturar la tecla Super (¿el "
                  "gestor de ventanas u otra aplicación ya la usa?); el "
                  "atajo de teclado no funcionará. Se puede desactivar en "
                  "Configurar Menú Clásico > Atajo de teclado para evitar "
                  "este aviso.");

    gdk_window_add_filter(root, super_key_filter, cm);
}

static void ungrab_super(CM *cm)
{
    GdkDisplay *dpy  = gdk_display_get_default();
    GdkWindow  *root = gdk_screen_get_root_window(gdk_screen_get_default());
    Display    *xdpy = GDK_DISPLAY_XDISPLAY(dpy);
    Window      xroot = GDK_WINDOW_XID(root);
    KeyCode kl = XKeysymToKeycode(xdpy, XK_Super_L);
    KeyCode kr = XKeysymToKeycode(xdpy, XK_Super_R);
    unsigned int mods[] = { 0, Mod2Mask, LockMask, Mod2Mask | LockMask };
    for (int i = 0; i < 4; i++) {
        if (kl) XUngrabKey(xdpy, kl, mods[i], xroot);
        if (kr) XUngrabKey(xdpy, kr, mods[i], xroot);
    }
    gdk_window_remove_filter(root, super_key_filter, cm);
    (void)cm;
}

static void cm_free(gpointer data)
{
    CM *cm = (CM *)data;
    if (cm->leave_timer) {
        g_source_remove(cm->leave_timer);
        cm->leave_timer = 0;
    }
    if (cm->refresh_timer) {
        g_source_remove(cm->refresh_timer);
        cm->refresh_timer = 0;
    }
    for (GList *m = cm->monitors; m; m = m->next) {
        g_file_monitor_cancel(G_FILE_MONITOR(m->data));
        g_object_unref(G_FILE_MONITOR(m->data));
    }
    g_list_free(cm->monitors);
    ungrab_super(cm);
    if (cm->popup)       gtk_widget_destroy(cm->popup);
    if (cm->all_apps)    g_list_free_full(cm->all_apps, g_object_unref);
    if (cm->apps_by_cat) g_hash_table_destroy(cm->apps_by_cat);
    if (cm->fav_set)     g_hash_table_destroy(cm->fav_set);
    g_free(cm);
}

static GtkWidget *cm_constructor(LXPanel *panel, config_setting_t *settings)
{
    (void)settings;
    apply_css();
    CM *cm = g_new0(CM, 1);
    cm->icon_size = panel_get_icon_size(panel);
    build_app_data(cm);
    cm->fav_set = load_fav_set();

    cm->panel_btn = gtk_button_new();
    gtk_button_set_relief(GTK_BUTTON(cm->panel_btn), GTK_RELIEF_NONE);
    gtk_style_context_add_class(gtk_widget_get_style_context(cm->panel_btn), "cm-panel-btn");

    cm->hotkey_enabled = FALSE;
    GdkPixbuf *pb = NULL;
    gchar *p; GKeyFile *kf = config_load(&p);
    gchar *icon_path = g_key_file_get_string(kf, "General", "icon_path", NULL);
    if (icon_path) {
        gchar *icon_fn = key_to_filename(icon_path);
        pb = load_scaled_pixbuf(icon_fn, cm->icon_size);
        g_free(icon_fn);
        g_free(icon_path);
    }
    GError *cfg_err = NULL;
    gboolean hk = g_key_file_get_boolean(kf, "General", "hotkey_enabled", &cfg_err);
    if (!cfg_err) cm->hotkey_enabled = hk;
    else g_error_free(cfg_err);
    apply_lang_pref(kf);
    g_key_file_free(kf); g_free(p);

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

    cm->popup = build_popup(cm);
    refresh_favorites(cm);
    setup_monitors(cm);
    if (cm->hotkey_enabled) grab_super(cm);

    lxpanel_plugin_set_data(cm->panel_btn, cm, cm_free);
    plugin_widget_set_background(cm->panel_btn, panel);
    return cm->panel_btn;
}

FM_DEFINE_MODULE(lxpanel_gtk, classic_menu)

LXPanelPluginInit fm_module_init_lxpanel_gtk = {
    .name             = "Menú Clásico",
    .description      = "Menú de inicio estilo clásico con categorías",
    .new_instance     = cm_constructor,
    .config           = cm_config,
    .one_per_system   = TRUE,
    .expand_available = FALSE,
};
