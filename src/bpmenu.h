/*
 * BPMenu LXDE - start menu plugin for LXPanel
 * bpmenu.h: shared types and declarations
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

#ifndef BPMENU_H
#define BPMENU_H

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

#ifndef LOCALEDIR
#define LOCALEDIR "/usr/share/locale"
#endif
#define GETTEXT_DOMAIN "bpmenu-lxde"
#define _(s) tr(s)
#define N_(s) s
#define CM_ICON_SIZE_FOOTER 16

typedef enum {
    STYLE_CLASSIC,
    STYLE_TILES,
    STYLE_CENTERED,
    STYLE_FULLSCREEN,
    STYLE_CASCADE,
    STYLE_TABBED,
    STYLE_SIDEBAR,
    STYLE_COUNT
} MenuStyle;

typedef struct { const gchar *key, *label_en; } StyleInfo;

enum { GRID_ALL, GRID_FAV, GRID_RECENT };

enum { BG_AUTO, BG_CUSTOM, BG_SOLID };

typedef struct { const gchar *key, *label_en, *icon; } Cat;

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
    MenuStyle    style;
    gint         list_icon_size;
    gint         grid_columns;
    gint         recent_max;
    gboolean     hover_open;
    GtkWidget   *main_stack;
    const gchar *home_page;
    GtkWidget   *pinned_flow;
    GtkWidget   *recent_flow;
    GtkWidget   *grid_flow;
    GtkWidget   *grid_scroll;
    GtkWidget   *recent_lb;
    GtkWidget   *tab_first;
    GtkWidget   *inner;
    const gchar *cat_filter;
    GtkWidget   *cat_all_btn;
    GtkWidget   *cat_combo;
    gdouble      scale;
    gint         avail_w;
    gint         avail_h;
    gint         list_icon_px;
    guint        prebuild_id;
    GtkWidget   *kb_btn;
    GPtrArray   *shortcuts;
    gint         menu_w;
    gint         menu_h;
    GtkWidget   *grip;
    gboolean     grip_top;
    gboolean     grip_right;
    gboolean     dragging;
    gboolean     drag_moved;
    gint         drag_w0;
    gint         drag_h0;
    gint         drag_x0;
    gint         drag_y0;
    gdouble      drag_px;
    gdouble      drag_py;
    guint        grip_timer;
    guint        grab_id;
    gint         grab_tries;
    GtkWidget   *spin_w;
    GtkWidget   *spin_h;
    GtkWidget   *mode_btn[3];
    gint         grid_mode;
    GList       *recent;
    guint        recent_idle;
    GtkWidget   *cascade_menu;
    gint         fullscreen_bg_mode;
    gchar       *fullscreen_bg_image;
    gint         fullscreen_bg_dim;
    gboolean     fullscreen_bg_blur;
    GdkPixbuf   *bg_pixbuf;
    gchar       *bg_key;
} CM;

typedef struct { gchar *label, *icon, *path; } Shortcut;

extern const StyleInfo STYLES[STYLE_COUNT];
extern const Cat CATS[];
extern const gchar KEY_FAV[];
extern const gchar KEY_RECENT[];
extern const gchar KEY_ALL[];

const gchar *tr(const gchar *s);
guint32 mo_u32(const gchar *d, gsize off, gboolean swap);
GHashTable *load_mo(const gchar *path);
GPtrArray *locale_dirs(void);
gchar *find_mo(const gchar *code);
void load_translations(const gchar *pref);
void apply_lang_pref(GKeyFile *kf);
gint cmp_str_ptr(gconstpointer a, gconstpointer b);
GPtrArray *list_languages(void);
const gchar *language_label(const gchar *code);
void migrate_old_config(const gchar *dir);
gchar *config_file(const gchar *name);
GKeyFile *config_load(void);
void config_save(GKeyFile *kf);
gint kf_int(GKeyFile *kf, const gchar *key, gint def, gint lo, gint hi);
gboolean kf_bool(GKeyFile *kf, const gchar *key, gboolean def);
void config_set_int(const gchar *key, gint v);
void config_set_bool(const gchar *key, gboolean v);
void config_set_str(const gchar *key, const gchar *v);
gchar *size_key(MenuStyle st, const gchar *dim);
void load_settings(CM *cm, GKeyFile *kf);
gchar *filename_to_key(const gchar *fn);
gchar *key_to_filename(const gchar *key);
GHashTable *load_fav_set(void);
void save_fav_set(GHashTable *ht);
gboolean is_favorite(CM *cm, const gchar *id);
void add_favorite(CM *cm, const gchar *id);
void remove_favorite(CM *cm, const gchar *id);
GList *load_recent(void);
void save_recent(CM *cm);
void record_recent(CM *cm, const gchar *id);
GdkPixbuf *load_scaled_pixbuf(const gchar *filename, gint size);
GtkWidget *make_icon_image(GtkIconTheme *th, const gchar *name, gint sz);
GtkWidget *app_icon_image(GAppInfo *info, gint sz);
const gchar *fav_icon_name(void);
const gchar *recent_icon_name(void);
gboolean app_in_cat(GAppInfo *info, const gchar *key);
gint cmp_apps(gconstpointer a, gconstpointer b, gpointer ud);
void build_app_data(CM *cm);
GAppInfo *find_app_by_id(CM *cm, const gchar *id);
GList *collect_favorites(CM *cm);
GList *collect_recent(CM *cm);
GList *apps_for_key(CM *cm, const gchar *key, const gchar **empty);
gboolean app_matches(const gchar *needle, GAppInfo *info);
gint cmp_cats_alpha(gconstpointer a, gconstpointer b);
const gchar *pick_icon(GtkIconTheme *th, const gchar *a, const gchar *b, const gchar *c);
GPtrArray *sorted_categories(CM *cm);
gboolean do_refresh_apps(gpointer data);
void on_apps_dir_changed(GFileMonitor *mon, GFile *file, GFile *other, GFileMonitorEvent ev, gpointer data);
void setup_monitors(CM *cm);
GdkMonitor *cm_monitor(GtkWidget *w);
gboolean style_sizable(MenuStyle st);
void update_metrics(CM *cm);
gint scaled(CM *cm, gint px);
gint fit_h(CM *cm, gint px, gint total);
gint fit_w(CM *cm, gint px);
void apply_menu_size(CM *cm, GtkWidget *win);
gboolean popup_visible(CM *cm);
void hide_popup(CM *cm);
void toggle_popup(CM *cm);
void reset_view(CM *cm);
void schedule_pointer_grab(CM *cm);
void position_popup(CM *cm);
void show_popup(CM *cm);
gboolean point_in_widget(GtkWidget *w, gdouble rx, gdouble ry);
gboolean pointer_inside(GtkWidget *w);
gboolean on_popup_button_press(GtkWidget *popup, GdkEventButton *ev, gpointer ud);
gboolean on_popup_key_press(GtkWidget *w, GdkEventKey *ev, gpointer ud);
void reset_alt_view(CM *cm);
void force_close(CM *cm);
void clear_widget_ptrs(CM *cm);
GtkWidget *build_popup(CM *cm);
gboolean ensure_popup(CM *cm);
void schedule_prebuild(CM *cm);
void rebuild_popup(CM *cm);
gboolean on_panel_btn_press(GtkWidget *widget, GdkEventButton *ev, gpointer ud);
gboolean filter_all(GtkListBoxRow *row, gpointer ud);
gboolean filter_flow(GtkFlowBoxChild *child, gpointer ud);
GtkListBoxRow *find_first_visible_row(GtkListBox *lb, CM *cm);
gboolean select_first_result(gpointer data);
void on_search_changed(GtkEditable *editable, gpointer ud);
void select_relative_row(CM *cm, gint direction);
gboolean on_search_key_press(GtkWidget *w, GdkEventKey *ev, gpointer ud);
void search_changed_alt(CM *cm, const gchar *text);
void on_ctx_properties(GtkMenuItem *item, gpointer ud);
void on_ctx_add_desktop(GtkMenuItem *item, gpointer ud);
void on_ctx_toggle_fav(GtkMenuItem *item, gpointer ud);
void on_ctx_menu_hide(GtkWidget *menu, gpointer ud);
void show_app_context_menu(CM *cm, GAppInfo *info, GdkEventButton *ev);
gboolean on_listbox_right_click(GtkWidget *lb, GdkEventButton *ev, gpointer ud);
gboolean on_tile_press(GtkWidget *w, GdkEventButton *ev, gpointer ud);
gboolean refresh_recent_idle(gpointer data);
void launch_app(CM *cm, GAppInfo *info);
void refresh_recent(CM *cm);
void refresh_favorites(CM *cm);
void on_app_launch(GtkWidget *w, gpointer ud);
void on_app_activated(GtkListBox *lb, GtkListBoxRow *row, gpointer ud);
void on_shortcut_clicked(GtkWidget *w, gpointer ud);
void on_run_clicked(GtkButton *btn, gpointer ud);
void on_logout_clicked(GtkButton *btn, gpointer ud);
void clear_container(GtkWidget *w);
void cancel_source(guint *id);
void track_widget(GtkWidget **slot, GtkWidget *w);
GtkWidget *flat_btn(GtkWidget *btn);
GtkWidget *make_radio(GtkWidget *group);
void set_margins(GtkWidget *w, gint top, gint bottom, gint side);
GtkWidget *make_stack(void);
GtkWidget *make_scroll(GtkWidget *child, gint w, gint h);
GtkWidget *make_capped_scroll(GtkWidget *child, gint max_h);
void pack_sep(GtkWidget *box, GtkOrientation o, gint pad);
void scroll_to_widget(GtkWidget *w);
GtkWidget *make_app_row(GAppInfo *info, gint icon_sz);
gint style_cols(CM *cm);
gint tile_width(CM *cm);
gint tile_icon(CM *cm);
gint recent_tile_width(CM *cm);
void fill_app_listbox(CM *cm, GtkListBox *lb, GList *apps, const gchar *empty, gint margin);
GtkWidget *make_tile(CM *cm, GAppInfo *info, gint icon_sz, gboolean vertical, gint width);
GtkWidget *make_flow(gint cols);
void make_flow_responsive(CM *cm, GtkWidget *flow, GtkWidget *scroll, gint tile_w, gint reserve, GtkAlign align);
void fill_grid(CM *cm, GtkWidget *flow, GList *apps, gint icon_sz, gboolean vertical, gint width, const gchar *empty);
GtkWidget *first_matching_tile(CM *cm);
void show_apps(CM *cm, const gchar *key);
void select_category(CM *cm, const gchar *key);
GtkWidget *make_flat_button(CM *cm, const gchar *icon, gint icon_px, const gchar *label, GCallback cb);
GtkWidget *make_action_btn(CM *cm, const gchar *icon, gint px, const gchar *tip, GCallback cb);
GtkWidget *build_right_shortcuts(CM *cm);
void apply_css(void);
void add_cat_row(CM *cm, const gchar *key, const gchar *icon, const gchar *label);
void populate_cats_lb(CM *cm);
void populate_all_lb(CM *cm);
gboolean on_applist_motion(GtkWidget *w, GdkEventMotion *ev, gpointer ud);
gboolean on_applist_leave(GtkWidget *w, GdkEventCrossing *ev, gpointer ud);
GtkWidget *make_section_label(const gchar *text);
GtkWidget *make_user_bar(CM *cm, gboolean actions);
GtkWidget *make_search_entry(CM *cm);
GtkWidget *make_list_scroll(CM *cm, GtkWidget **lb_out);
GtkWidget *make_all_scroll(CM *cm, gint h);
void on_alt_cat_activated(GtkListBox *lb, GtkListBoxRow *row, gpointer ud);
gboolean on_sb_cats_motion(GtkWidget *w, GdkEventMotion *ev, gpointer ud);
GtkWidget *make_cats_scroll(CM *cm, gboolean sidebar, gint h);
GtkWidget *make_popup_window(GtkWidget **frame_out);
void finish_popup(CM *cm, GtkWidget *win);
void alpha_header(GtkListBoxRow *row, GtkListBoxRow *before, gpointer ud);
GtkWidget *make_tab(CM *cm, GtkWidget *group, const gchar *icon, const gchar *label, const gchar *page);
void set_cat_filter(CM *cm, const gchar *key);
void on_chip_toggled(GtkToggleButton *btn, gpointer ud);
GtkWidget *make_cat_chips(CM *cm, gboolean vertical, gint w, gint h);
void on_cat_combo_changed(GtkComboBox *combo, gpointer ud);
GtkWidget *make_cat_combo(CM *cm);
void kb_clear(CM *cm);
gboolean grid_nav_key(CM *cm, GdkEventKey *ev);
void schedule_leave_timer(CM *cm);
void set_fav_active(CM *cm, gboolean active);
void close_all_views(CM *cm);
void open_all_apps(CM *cm);
void open_favorites(CM *cm);
void open_category(CM *cm, const gchar *key);
void on_cat_activated(GtkListBox *lb, GtkListBoxRow *row, gpointer ud);
void on_toggle_view(GtkButton *btn, gpointer ud);
void on_fav_btn_clicked(GtkButton *btn, gpointer ud);
gboolean on_area_enter(GtkWidget *w, GdkEventCrossing *ev, gpointer ud);
gboolean on_fav_enter(GtkWidget *w, GdkEventCrossing *ev, gpointer ud);
gboolean on_area_leave(GtkWidget *w, GdkEventCrossing *ev, gpointer ud);
gboolean reset_to_shortcuts_cb(gpointer ud);
gboolean on_cats_motion(GtkWidget *w, GdkEventMotion *ev, gpointer ud);
GtkWidget *build_popup_classic(CM *cm);
void on_centered_all(GtkButton *btn, gpointer ud);
void on_centered_back(GtkButton *btn, gpointer ud);
GtkWidget *build_popup_centered(CM *cm);
GtkWidget *make_menu_entry(GtkWidget *img, const gchar *text);
GtkWidget *menu_icon(CM *cm, const gchar *name);
void on_cascade_hide(GtkWidget *menu, gpointer ud);
void fill_menu_apps(CM *cm, GtkWidget *menu, GList *apps, const gchar *empty);
void add_submenu(CM *cm, GtkWidget *menu, GtkWidget *img, const gchar *label, GList *apps, const gchar *empty);
GtkWidget *build_cascade_menu(CM *cm);
void show_cascade_menu(CM *cm);
void on_fullscreen_mode_toggled(GtkToggleButton *btn, gpointer ud);
void fullscreen_set_mode(CM *cm, gint mode, gboolean sync);
gchar *pcmanfm_wallpaper(void);
void fullscreen_prepare_bg(CM *cm, gint w, gint h);
gboolean on_fullscreen_draw(GtkWidget *w, cairo_t *cr, gpointer ud);
GtkWidget *build_popup_fullscreen(CM *cm);
void on_tabbed_back(GtkButton *btn, gpointer ud);
void on_tabbed_tab_toggled(GtkToggleButton *btn, gpointer ud);
GtkWidget *build_popup_tabbed(CM *cm);
GtkWidget *build_popup_sidebar(CM *cm);
GtkWidget *build_popup_tiles(CM *cm);
void on_icon_chooser_file_set(GtkFileChooserButton *chooser, gpointer ud);
void on_hotkey_check_toggled(GtkToggleButton *btn, gpointer ud);
void reload_and_rebuild(CM *cm);
void sync_size_spin(CM *cm, GtkWidget *spin, gint val);
void on_style_combo_changed(GtkComboBox *combo, gpointer ud);
void on_fullscreen_bg_combo_changed(GtkComboBox *combo, gpointer ud);
void on_fullscreen_img_set(GtkFileChooserButton *chooser, gpointer ud);
void on_int_spin_changed(GtkSpinButton *spin, gpointer ud);
void on_bool_check_toggled(GtkToggleButton *btn, gpointer ud);
void on_lang_combo_changed(GtkComboBox *combo, gpointer ud);
GtkWidget *cm_config(LXPanel *panel, GtkWidget *instance);
GtkWidget *build_shortcuts_page(CM *cm);
Shortcut *shortcut_new(const gchar *label, const gchar *icon, const gchar *path);
void shortcut_free(gpointer p);
gchar *shortcut_path(const Shortcut *s);
gchar *shortcut_uri(const Shortcut *s);
void free_shortcuts(CM *cm);
void load_shortcuts(CM *cm, GKeyFile *kf);
GPtrArray *shortcuts_copy_resolved(CM *cm);
void save_shortcuts_config(GPtrArray *list);
void reset_shortcuts_config(void);
GdkFilterReturn super_key_filter(GdkXEvent *xev, GdkEvent *ev, gpointer ud);
int super_grab_error_handler(Display *d, XErrorEvent *ev);
void grab_super(CM *cm);
void ungrab_super(CM *cm);
void update_grip_corner(CM *cm);
void schedule_grip_update(CM *cm);
void attach_resize_grip(CM *cm, GtkWidget *win);
void cm_free(gpointer data);
GtkWidget *cm_constructor(LXPanel *panel, config_setting_t *settings);

#endif
