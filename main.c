/* ============================================================
 *  main.c - Fenetre principale : menu lateral (theme Nuit),
 *  page d'accueil, selecteur de langue, pages des modules.
 *  IMPORTANT : ce fichier doit etre enregistre en UTF-8.
 * ============================================================ */
#include <string.h>
#include <math.h>
#include <gtk/gtk.h>
#include "lang.h"
#include "selftest.h"
#include "gui_sort.h"
#include "theme.h"
#include "gui_list.h"
#include "gui_tree.h"

/* Pages (= entrees du menu lateral) */
enum { PAGE_HOME = 0, PAGE_SORT, PAGE_LISTS, PAGE_TREES, PAGE_HELP, PAGE_COUNT };

static const char *PAGE_NAMES[PAGE_COUNT] = { "home", "sort", "lists", "trees", "help" };
static const StrId PAGE_TITLES[PAGE_COUNT] = { S_HOME, S_CARD_SORT, S_CARD_LISTS,
                                               S_CARD_TREES, S_CARD_HELP };
/* Petits symboles du menu (police Segoe UI Symbol sous Windows) */
static const char *NAV_ICONS[PAGE_COUNT] = {
    "\xE2\x8C\x82",   /* ⌂ accueil */
    "\xE2\x87\x85",   /* ⇅ tri */
    "\xE2\x87\x84",   /* ⇄ listes */
    "\xE2\x8B\x94",   /* ⋔ arbres */
    "?"
};

/* Widgets dont le texte change avec la langue */
typedef struct {
    GtkWidget *window;
    GtkWidget *stack;
    GtkWidget *brand;
    GtkWidget *nav_btn[PAGE_COUNT];
    GtkWidget *nav_text[PAGE_COUNT];
    GtkWidget *lbl_lang;
    GtkWidget *combo_lang;

    /* accueil */
    GtkWidget *hero_tag, *hero_title, *hero_desc;
    GtkWidget *btn_start, *btn_help;
    GtkWidget *chart_caption;

    /* pages simples */
    GtkWidget *page_title[PAGE_COUNT];   /* NULL si la page a le sien */
    GtkWidget *page_soon[PAGE_COUNT];    /* NULL si module pret */
    GtkWidget *help_text;
} App;

static App app;

/* ---------- Style (CSS) ---------- */

static void load_css(void)
{
    /* style.css est cherche dans le dossier de travail,
     * puis dans les dossiers parents (cas bin/Debug). */
    const char *candidates[] = { "style.css", "../style.css", "../../style.css", NULL };
    GtkCssProvider *provider = gtk_css_provider_new();

    for (int i = 0; candidates[i] != NULL; i++) {
        if (!g_file_test(candidates[i], G_FILE_TEST_EXISTS))
            continue;
        GError *err = NULL;
        if (gtk_css_provider_load_from_path(provider, candidates[i], &err)) {
            gtk_style_context_add_provider_for_screen(
                gdk_screen_get_default(),
                GTK_STYLE_PROVIDER(provider),
                GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
            g_object_unref(provider);
            return;
        }
        g_printerr("Erreur CSS (%s): %s\n", candidates[i], err->message);
        g_error_free(err);
    }
    g_printerr("style.css introuvable : l'application s'affichera sans design.\n");
    g_object_unref(provider);
}

static void add_class(GtkWidget *w, const char *cls)
{
    gtk_style_context_add_class(gtk_widget_get_style_context(w), cls);
}

static GtkWidget *make_label(const char *cls)
{
    GtkWidget *l = gtk_label_new("");
    add_class(l, cls);
    return l;
}

/* ---------- Dessins (Cairo) ---------- */

/* Logo : carre arrondi cyan avec 3 barres */
static gboolean on_logo_draw(GtkWidget *w, cairo_t *cr, gpointer data)
{
    (void)data;
    double s = gtk_widget_get_allocated_width(w);
    double r = s * 0.28;

    cairo_new_sub_path(cr);
    cairo_arc(cr, s - r, r,     r, -G_PI / 2, 0);
    cairo_arc(cr, s - r, s - r, r, 0,          G_PI / 2);
    cairo_arc(cr, r,     s - r, r, G_PI / 2,   G_PI);
    cairo_arc(cr, r,     r,     r, G_PI,       3 * G_PI / 2);
    cairo_close_path(cr);
    TH_SET(cr, TH_SOFT);                                    /* #b6c8f0 */
    cairo_fill(cr);

    cairo_set_source_rgb(cr, 0.106, 0.165, 0.361);          /* #1b2a5c */
    double bw = s * 0.14, base = s * 0.76;
    double hs[3] = { 0.30, 0.52, 0.38 };
    for (int i = 0; i < 3; i++) {
        double x = s * 0.24 + i * s * 0.20;
        cairo_rectangle(cr, x, base - s * hs[i], bw, s * hs[i]);
        cairo_fill(cr);
    }
    return FALSE;
}

/* Courbes d'exemple (decor de l'accueil) */
static gboolean on_chart_draw(GtkWidget *w, cairo_t *cr, gpointer data)
{
    (void)data;
    double W = gtk_widget_get_allocated_width(w);
    double H = gtk_widget_get_allocated_height(w);
    double left = 12, right = 12, top = 34, bottom = 14;
    double pw = W - left - right, ph = H - top - bottom;
    if (pw < 20 || ph < 20)
        return FALSE;

    /* grille */
    cairo_set_line_width(cr, 1.0);
    TH_SET(cr, TH_CH_GRID);
    for (int i = 0; i <= 4; i++) {
        double y = top + ph * i / 4.0;
        cairo_move_to(cr, left, y);
        cairo_line_to(cr, left + pw, y);
    }
    cairo_stroke(cr);

    /* 3 courbes : k * t^p */
    static const struct { const double *c; double k, p; const char *name; } curves[3] = {
        { TH_S0, 1.00, 2.0, "Bulles" },
        { TH_S1, 0.45, 1.5, "Shell"  },
        { TH_S4, 0.22, 1.0, "Rapide" }
    };
    cairo_set_line_width(cr, 3.0);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
    for (int c = 0; c < 3; c++) {
        TH_SET(cr, curves[c].c);
        for (int s = 0; s <= 60; s++) {
            double t = s / 60.0;
            double x = left + pw * t;
            double y = top + ph * (1.0 - curves[c].k * pow(t, curves[c].p));
            if (s == 0) cairo_move_to(cr, x, y);
            else        cairo_line_to(cr, x, y);
        }
        cairo_stroke(cr);
    }

    /* legende */
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, 12.0);
    for (int c = 0; c < 3; c++) {
        double x = left + c * 90;
        TH_SET(cr, curves[c].c);
        cairo_arc(cr, x + 4, 16, 4, 0, 2 * G_PI);
        cairo_fill(cr);
        TH_SET(cr, TH_MUTED);
        cairo_move_to(cr, x + 14, 20);
        cairo_show_text(cr, curves[c].name);
    }
    return FALSE;
}

/* ---------- Langue / direction ---------- */

static void set_direction_cb(GtkWidget *w, gpointer data)
{
    gtk_widget_set_direction(w, (GtkTextDirection)GPOINTER_TO_INT(data));
    if (GTK_IS_CONTAINER(w))
        gtk_container_forall(GTK_CONTAINER(w), set_direction_cb, data);
}

/* Met a jour tous les textes selon la langue courante */
static void refresh_texts(void)
{
    gtk_window_set_title(GTK_WINDOW(app.window), tr(S_WINDOW_TITLE));
    gtk_label_set_text(GTK_LABEL(app.brand), tr(S_APP_TITLE));
    gtk_label_set_text(GTK_LABEL(app.lbl_lang), tr(S_LANGUAGE));

    for (int i = 0; i < PAGE_COUNT; i++) {
        gtk_label_set_text(GTK_LABEL(app.nav_text[i]), tr(PAGE_TITLES[i]));
        if (app.page_title[i] != NULL)
            gtk_label_set_text(GTK_LABEL(app.page_title[i]), tr(PAGE_TITLES[i]));
        if (app.page_soon[i] != NULL)
            gtk_label_set_text(GTK_LABEL(app.page_soon[i]), tr(S_SOON));
    }

    gtk_label_set_text(GTK_LABEL(app.hero_tag),      tr(S_HERO_TAG));
    gtk_label_set_text(GTK_LABEL(app.hero_title),    tr(S_HERO_TITLE));
    gtk_label_set_text(GTK_LABEL(app.hero_desc),     tr(S_HERO_DESC));
    gtk_button_set_label(GTK_BUTTON(app.btn_start),  tr(S_HERO_START));
    gtk_button_set_label(GTK_BUTTON(app.btn_help),   tr(S_HERO_HELP));
    gtk_label_set_text(GTK_LABEL(app.chart_caption), tr(S_CHART_CAPTION));

    gtk_label_set_text(GTK_LABEL(app.help_text), tr(S_HELP_TEXT));

    gui_sort_refresh_texts();
    gui_list_refresh_texts();
    gui_tree_refresh_texts();
}

static void on_lang_changed(GtkComboBox *combo, gpointer data)
{
    (void)data;
    int idx = gtk_combo_box_get_active(combo);
    if (idx < 0)
        return;

    lang_set((Lang)idx);

    GtkTextDirection dir = lang_is_rtl() ? GTK_TEXT_DIR_RTL : GTK_TEXT_DIR_LTR;
    gtk_widget_set_default_direction(dir);
    set_direction_cb(app.window, GINT_TO_POINTER((int)dir));

    refresh_texts();
}

/* ---------- Navigation ---------- */

static void go_to(const char *name)
{
    gtk_stack_set_visible_child_name(GTK_STACK(app.stack), name);
}

static void on_nav_clicked(GtkButton *btn, gpointer data)
{
    (void)btn;
    go_to(PAGE_NAMES[GPOINTER_TO_INT(data)]);
}

static void on_goto_clicked(GtkButton *btn, gpointer data)
{
    (void)btn;
    go_to((const char *)data);
}

/* Met en evidence l'entree du menu qui correspond a la page affichee */
static void update_nav(void)
{
    const char *name = gtk_stack_get_visible_child_name(GTK_STACK(app.stack));
    for (int i = 0; i < PAGE_COUNT; i++) {
        GtkStyleContext *sc = gtk_widget_get_style_context(app.nav_btn[i]);
        if (name != NULL && g_strcmp0(name, PAGE_NAMES[i]) == 0)
            gtk_style_context_add_class(sc, "nav-active");
        else
            gtk_style_context_remove_class(sc, "nav-active");
    }
}

static void on_page_changed(GObject *obj, GParamSpec *pspec, gpointer data)
{
    (void)obj; (void)pspec; (void)data;
    update_nav();
}

/* ---------- Construction : menu lateral ---------- */

static GtkWidget *make_nav_button(int idx)
{
    GtkWidget *btn = gtk_button_new();
    gtk_button_set_relief(GTK_BUTTON(btn), GTK_RELIEF_NONE);
    add_class(btn, "nav");

    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    GtkWidget *icon = make_label("nav-icon");
    gtk_label_set_text(GTK_LABEL(icon), NAV_ICONS[idx]);
    gtk_widget_set_size_request(icon, 22, -1);

    app.nav_text[idx] = gtk_label_new("");
    gtk_label_set_xalign(GTK_LABEL(app.nav_text[idx]), 0.0f);

    gtk_box_pack_start(GTK_BOX(row), icon, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(row), app.nav_text[idx], TRUE, TRUE, 0);
    gtk_container_add(GTK_CONTAINER(btn), row);

    g_signal_connect(btn, "clicked", G_CALLBACK(on_nav_clicked), GINT_TO_POINTER(idx));
    app.nav_btn[idx] = btn;
    return btn;
}

static GtkWidget *build_sidebar(void)
{
    GtkWidget *sb = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    add_class(sb, "sidebar");
    gtk_widget_set_size_request(sb, 250, -1);
    gtk_container_set_border_width(GTK_CONTAINER(sb), 16);

    /* Logo + nom du projet */
    GtkWidget *brand_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_widget_set_margin_bottom(brand_row, 22);
    gtk_widget_set_margin_top(brand_row, 6);

    GtkWidget *logo = gtk_drawing_area_new();
    gtk_widget_set_size_request(logo, 40, 40);
    gtk_widget_set_valign(logo, GTK_ALIGN_CENTER);
    g_signal_connect(logo, "draw", G_CALLBACK(on_logo_draw), NULL);

    app.brand = make_label("brand-name");
    gtk_label_set_xalign(GTK_LABEL(app.brand), 0.0f);
    gtk_label_set_line_wrap(GTK_LABEL(app.brand), TRUE);
    gtk_label_set_max_width_chars(GTK_LABEL(app.brand), 14);

    gtk_box_pack_start(GTK_BOX(brand_row), logo, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(brand_row), app.brand, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(sb), brand_row, FALSE, FALSE, 0);

    /* Entrees du menu */
    for (int i = 0; i < PAGE_COUNT; i++)
        gtk_box_pack_start(GTK_BOX(sb), make_nav_button(i), FALSE, FALSE, 0);

    /* Espace flexible */
    GtkWidget *spacer = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_vexpand(spacer, TRUE);
    gtk_box_pack_start(GTK_BOX(sb), spacer, TRUE, TRUE, 0);

    /* Langue */
    app.lbl_lang = make_label("lang-label");
    gtk_label_set_xalign(GTK_LABEL(app.lbl_lang), 0.0f);
    gtk_box_pack_start(GTK_BOX(sb), app.lbl_lang, FALSE, FALSE, 0);

    app.combo_lang = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.combo_lang), "Français");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.combo_lang), "English");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.combo_lang), "العربية");
    gtk_combo_box_set_active(GTK_COMBO_BOX(app.combo_lang), (int)lang_get());
    g_signal_connect(app.combo_lang, "changed", G_CALLBACK(on_lang_changed), NULL);
    gtk_box_pack_start(GTK_BOX(sb), app.combo_lang, FALSE, FALSE, 0);

    return sb;
}

/* ---------- Construction : pages ---------- */

static GtkWidget *build_home_page(void)
{
    GtkWidget *page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 18);
    gtk_container_set_border_width(GTK_CONTAINER(page), 48);

    app.hero_tag = make_label("hero-tag");
    gtk_widget_set_halign(app.hero_tag, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(page), app.hero_tag, FALSE, FALSE, 0);

    app.hero_title = make_label("hero-title");
    gtk_label_set_xalign(GTK_LABEL(app.hero_title), 0.0f);
    gtk_label_set_line_wrap(GTK_LABEL(app.hero_title), TRUE);
    gtk_label_set_max_width_chars(GTK_LABEL(app.hero_title), 26);
    gtk_box_pack_start(GTK_BOX(page), app.hero_title, FALSE, FALSE, 0);

    app.hero_desc = make_label("hero-desc");
    gtk_label_set_xalign(GTK_LABEL(app.hero_desc), 0.0f);
    gtk_label_set_line_wrap(GTK_LABEL(app.hero_desc), TRUE);
    gtk_label_set_max_width_chars(GTK_LABEL(app.hero_desc), 55);
    gtk_box_pack_start(GTK_BOX(page), app.hero_desc, FALSE, FALSE, 0);

    GtkWidget *buttons = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    app.btn_start = gtk_button_new_with_label("");
    add_class(app.btn_start, "btn-primary");
    g_signal_connect(app.btn_start, "clicked", G_CALLBACK(on_goto_clicked), (gpointer)"sort");
    app.btn_help = gtk_button_new_with_label("");
    add_class(app.btn_help, "btn-secondary");
    g_signal_connect(app.btn_help, "clicked", G_CALLBACK(on_goto_clicked), (gpointer)"help");
    gtk_box_pack_start(GTK_BOX(buttons), app.btn_start, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(buttons), app.btn_help, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(page), buttons, FALSE, FALSE, 0);

    /* Panneau avec les courbes d'exemple */
    GtkWidget *panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    add_class(panel, "panel");
    gtk_container_set_border_width(GTK_CONTAINER(panel), 16);
    gtk_widget_set_vexpand(panel, TRUE);
    gtk_widget_set_margin_top(panel, 8);

    app.chart_caption = make_label("muted");
    gtk_label_set_xalign(GTK_LABEL(app.chart_caption), 0.0f);
    gtk_box_pack_start(GTK_BOX(panel), app.chart_caption, FALSE, FALSE, 0);

    GtkWidget *chart = gtk_drawing_area_new();
    gtk_widget_set_size_request(chart, -1, 160);
    gtk_widget_set_vexpand(chart, TRUE);
    gtk_widget_set_hexpand(chart, TRUE);
    g_signal_connect(chart, "draw", G_CALLBACK(on_chart_draw), NULL);
    gtk_box_pack_start(GTK_BOX(panel), chart, TRUE, TRUE, 0);

    gtk_box_pack_start(GTK_BOX(page), panel, TRUE, TRUE, 0);
    return page;
}

/* Page d'un module (placeholder pour Listes / Arbres, texte pour Aide) */
static GtkWidget *build_module_page(int idx)
{
    if (idx == PAGE_SORT) {                      /* vraie page : gui_sort.c */
        app.page_title[idx] = NULL;
        app.page_soon[idx]  = NULL;
        return gui_sort_build();
    }
    if (idx == PAGE_LISTS) {                     /* vraie page : gui_list.c */
        app.page_title[idx] = NULL;
        app.page_soon[idx]  = NULL;
        return gui_list_build();
    }
    if (idx == PAGE_TREES) {                     /* vraie page : gui_tree.c */
        app.page_title[idx] = NULL;
        app.page_soon[idx]  = NULL;
        return gui_tree_build();
    }

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    gtk_container_set_border_width(GTK_CONTAINER(box), 40);
    gtk_widget_set_valign(box, GTK_ALIGN_CENTER);

    app.page_title[idx] = make_label("page-title");
    gtk_box_pack_start(GTK_BOX(box), app.page_title[idx], FALSE, FALSE, 0);

    if (idx == PAGE_HELP) {
        app.page_soon[idx] = NULL;
        app.help_text = make_label("help-text");
        gtk_label_set_line_wrap(GTK_LABEL(app.help_text), TRUE);
        gtk_label_set_xalign(GTK_LABEL(app.help_text), 0.0f);
        gtk_widget_set_halign(app.help_text, GTK_ALIGN_CENTER);
        gtk_box_pack_start(GTK_BOX(box), app.help_text, FALSE, FALSE, 0);
    } else {
        app.page_soon[idx] = make_label("soon-text");
        gtk_box_pack_start(GTK_BOX(box), app.page_soon[idx], FALSE, FALSE, 0);
    }
    return box;
}

static void build_ui(void)
{
    app.window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_default_size(GTK_WINDOW(app.window), 1280, 780);
    gtk_window_set_position(GTK_WINDOW(app.window), GTK_WIN_POS_CENTER);
    g_signal_connect(app.window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_container_add(GTK_CONTAINER(app.window), hbox);

    gtk_box_pack_start(GTK_BOX(hbox), build_sidebar(), FALSE, FALSE, 0);

    app.stack = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(app.stack), GTK_STACK_TRANSITION_TYPE_CROSSFADE);
    gtk_stack_set_transition_duration(GTK_STACK(app.stack), 180);
    gtk_box_pack_start(GTK_BOX(hbox), app.stack, TRUE, TRUE, 0);

    gtk_stack_add_named(GTK_STACK(app.stack), build_home_page(), PAGE_NAMES[PAGE_HOME]);
    for (int i = PAGE_SORT; i < PAGE_COUNT; i++)
        gtk_stack_add_named(GTK_STACK(app.stack), build_module_page(i), PAGE_NAMES[i]);

    g_signal_connect(app.stack, "notify::visible-child-name",
                     G_CALLBACK(on_page_changed), NULL);
}

int main(int argc, char *argv[])
{
    /* Option de test sans interface : application_projet --test */
    if (argc > 1 && strcmp(argv[1], "--test") == 0)
        return selftest_run();

    gtk_init(&argc, &argv);

    /* Theme sombre de base (menus, listes deroulantes, champs) */
    g_object_set(gtk_settings_get_default(),
                 "gtk-application-prefer-dark-theme", FALSE, NULL);

    load_css();
    build_ui();
    refresh_texts();

    gtk_widget_show_all(app.window);
    update_nav();                       /* "Accueil" actif au demarrage */

    gtk_main();

    gui_sort_cleanup();
    gui_list_cleanup();
    gui_tree_cleanup();
    return 0;
}
