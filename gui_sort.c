/* ============================================================
 *  gui_sort.c - Page "Tri de tableaux"
 *
 *  Onglet "Resultats" :
 *    - Generer / saisir un tableau, choisir l'algorithme et l'ordre
 *    - Trier, comparer les 6 methodes, reinitialiser
 *    - Tableau initial, tableau trie, tableau de resultats
 *  Onglet "Courbes" :
 *    - Campagne de mesures sur plusieurs tailles (6 algorithmes)
 *    - Courbes (echelle lineaire ou logarithmique), export CSV / PNG
 *
 *  Les calculs se font dans un thread separe (GThread) pour que
 *  l'interface ne se bloque pas. Les algorithmes eux-memes sont
 *  dans sorts.c / bench.c : ce fichier ne fait que les appeler.
 *
 *  IMPORTANT : ce fichier doit etre enregistre en UTF-8.
 * ============================================================ */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <gtk/gtk.h>
#include <pango/pangocairo.h>
#include "gui_sort.h"
#include "lang.h"
#include "sorts.h"
#include "arrays.h"
#include "bench.h"
#include "theme.h"

#define MAX_GEN_SIZE   50000    /* taille maximale d'un tableau genere */
#define DISPLAY_ITEMS  200      /* nombre max d'elements affiches */

/* ---------- Libelles associes aux enumerations ---------- */

static const StrId ALGO_NAMES[ALGO_COUNT] = {
    S_ALGO_SELECTION, S_ALGO_INSERTION, S_ALGO_BUBBLE,
    S_ALGO_MERGE, S_ALGO_SHELL, S_ALGO_QUICK
};
static const char *TYPE_NAMES[TYPE_COUNT] = { "int", "float", "char", "double" };
static const StrId CFG_NAMES[INIT_COUNT] = { S_CFG_RANDOM, S_CFG_SORTED, S_CFG_REVERSED };
static const StrId ORDER_NAMES[2] = { S_ORDER_ASC, S_ORDER_DESC };
static const StrId METRIC_NAMES[3] = { S_COL_TIME, S_COL_COMP, S_COL_ASSIGN };

/* Tailles possibles pour la campagne (on garde celles <= taille max) */
static const size_t CAMP_SIZES[] = { 100, 200, 500, 1000, 2000, 5000, 10000, 20000 };
#define CAMP_SIZES_N   8
#define CAMP_MAX_N     8
static const size_t CAMP_MAX_CHOICES[] = { 1000, 5000, 10000, 20000 };
static const char  *CAMP_MAX_LABELS[]  = { "1 000", "5 000", "10 000", "20 000" };

/* Colonnes du tableau de resultats */
enum { COL_ALGO, COL_TIME, COL_COMP, COL_ASSIGN, COL_OK,   /* visibles */
       COL_ALGO_ID, COL_OK_FLAG,                           /* caches   */
       COL_COUNT };
#define VISIBLE_COLS 5

/* ---------- Etat de la page ---------- */

typedef struct {
    GtkWidget *root;
    GtkWidget *title;
    GtkWidget *controls;                 /* panneau de gauche */
    GtkWidget *notebook;
    GtkWidget *tab_results, *tab_curves;

    GtkWidget *sec_data, *lbl_type, *combo_type, *lbl_size, *spin_size,
              *lbl_cfg, *combo_cfg, *btn_gen;
    GtkWidget *sec_manual, *entry_manual, *btn_manual;
    GtkWidget *sec_sort, *lbl_algo, *combo_algo, *lbl_order, *combo_order,
              *btn_run, *btn_compare, *btn_reset;

    GtkWidget *lbl_initial, *info_initial, *view_initial;
    GtkWidget *lbl_sorted,  *info_sorted,  *view_sorted;
    GtkWidget *lbl_results;
    GtkWidget *tree;
    GtkListStore *store;
    GtkTreeViewColumn *cols[VISIBLE_COLS];

    /* onglet Courbes */
    GtkWidget *camp_info;
    GtkWidget *camp_bar, *camp_actions;
    GtkWidget *lbl_metric, *combo_metric, *lbl_maxsize, *combo_maxsize, *check_log;
    GtkWidget *chart, *progress;
    GtkWidget *btn_camp, *btn_csv, *btn_png;

    GtkWidget *status;

    Array initial;      /* tableau de depart (jamais modifie par un tri) */
    Array sorted;       /* dernier resultat trie */
    int has_data;       /* un tableau initial existe */
    int has_sorted;     /* un resultat trie existe */
    int busy;           /* un calcul est en cours */

    BenchTable camp;    /* resultats de la derniere campagne */
    int camp_type, camp_cfg, camp_order;
} SortUI;

static SortUI ui;

/* ---------- Petits outils ---------- */

static void add_class(GtkWidget *w, const char *cls)
{
    gtk_style_context_add_class(gtk_widget_get_style_context(w), cls);
}

static GtkWidget *make_label(const char *cls)
{
    GtkWidget *l = gtk_label_new("");
    gtk_label_set_xalign(GTK_LABEL(l), 0.0f);
    add_class(l, cls);
    return l;
}

static GtkWidget *make_button(const char *cls)
{
    GtkWidget *b = gtk_button_new_with_label("");
    add_class(b, cls);
    return b;
}

static int combo_active(GtkWidget *combo)
{
    int i = gtk_combo_box_get_active(GTK_COMBO_BOX(combo));
    return i < 0 ? 0 : i;
}

/* (Re)remplit une liste deroulante avec des textes traduits */
static void fill_combo(GtkWidget *combo, const StrId *ids, int n)
{
    int keep = combo_active(combo);
    gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(combo));
    for (int i = 0; i < n; i++)
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo), tr(ids[i]));
    gtk_combo_box_set_active(GTK_COMBO_BOX(combo), keep < n ? keep : 0);
}

/* kind : 0 = information, 1 = succes, 2 = erreur */
static void set_status(const char *msg, int kind)
{
    GtkStyleContext *sc = gtk_widget_get_style_context(ui.status);
    gtk_label_set_text(GTK_LABEL(ui.status), msg);
    gtk_style_context_remove_class(sc, "status-ok");
    gtk_style_context_remove_class(sc, "status-error");
    if (kind == 1) gtk_style_context_add_class(sc, "status-ok");
    if (kind == 2) gtk_style_context_add_class(sc, "status-error");
}

/* Active / desactive les boutons selon l'etat (cahier des charges) */
static void update_sensitivity(void)
{
    gtk_widget_set_sensitive(ui.controls,     !ui.busy);
    gtk_widget_set_sensitive(ui.camp_bar,     !ui.busy);
    gtk_widget_set_sensitive(ui.camp_actions, !ui.busy);
    gtk_widget_set_sensitive(ui.btn_run,     ui.has_data);
    gtk_widget_set_sensitive(ui.btn_compare, ui.has_data);
    gtk_widget_set_sensitive(ui.btn_reset,   ui.has_data);
    gtk_widget_set_sensitive(ui.btn_csv, ui.camp.count > 0);
    gtk_widget_set_sensitive(ui.btn_png, ui.camp.count > 0);
}

static void format_time(double s, char *buf, size_t sz)
{
    if (s < 1e-3)
        snprintf(buf, sz, "%.1f \xC2\xB5s", s * 1e6);    /* microsecondes */
    else if (s < 1.0)
        snprintf(buf, sz, "%.3f ms", s * 1e3);
    else
        snprintf(buf, sz, "%.3f s", s);
}

/* ---------- Affichage des tableaux ---------- */

static void show_array(GtkWidget *view, GtkWidget *info, const Array *a, int valid)
{
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(view));

    if (!valid || a == NULL) {
        gtk_text_buffer_set_text(buf, "", -1);
        gtk_label_set_text(GTK_LABEL(info), "");
        return;
    }

    if (a->size == 0) {
        gtk_text_buffer_set_text(buf, tr(S_EMPTY_ARRAY), -1);
    } else {
        char *s = array_to_string(a, DISPLAY_ITEMS);
        if (s == NULL) {
            gtk_text_buffer_set_text(buf, "", -1);
            set_status(tr(S_ERR_MEMORY), 2);
        } else {
            char *ok = g_utf8_make_valid(s, -1);
            gtk_text_buffer_set_text(buf, ok, -1);
            g_free(ok);
            free(s);
        }
    }

    char *inf = g_strdup_printf(tr(S_SIZE_INFO), (unsigned long)a->size,
                                TYPE_NAMES[a->type]);
    gtk_label_set_text(GTK_LABEL(info), inf);
    g_free(inf);
}

static void refresh_views(void)
{
    show_array(ui.view_initial, ui.info_initial, &ui.initial, ui.has_data);
    show_array(ui.view_sorted,  ui.info_sorted,  &ui.sorted,  ui.has_sorted);
}

/* Efface le resultat (tableau trie + tableau des resultats) */
static void clear_results(void)
{
    array_free(&ui.sorted);
    ui.has_sorted = 0;
    gtk_list_store_clear(ui.store);
}

/* ---------- Tableau des resultats ---------- */

static void add_row(const BenchResult *r)
{
    GtkTreeIter it;
    char t[48], c[32], a[32];

    format_time(r->time_avg, t, sizeof t);
    snprintf(c, sizeof c, "%llu", r->comparisons);
    snprintf(a, sizeof a, "%llu", r->assignments);

    gtk_list_store_append(ui.store, &it);
    gtk_list_store_set(ui.store, &it,
                       COL_ALGO,    tr(ALGO_NAMES[r->algo]),
                       COL_TIME,    t,
                       COL_COMP,    c,
                       COL_ASSIGN,  a,
                       COL_OK,      tr(r->sorted_ok ? S_YES : S_NO),
                       COL_ALGO_ID, (int)r->algo,
                       COL_OK_FLAG, r->sorted_ok,
                       -1);
}

/* Retraduit les lignes deja presentes (apres un changement de langue) */
static void relabel_rows(void)
{
    GtkTreeModel *m = GTK_TREE_MODEL(ui.store);
    GtkTreeIter it;
    if (!gtk_tree_model_get_iter_first(m, &it))
        return;
    do {
        int id = 0, ok = 0;
        gtk_tree_model_get(m, &it, COL_ALGO_ID, &id, COL_OK_FLAG, &ok, -1);
        gtk_list_store_set(ui.store, &it,
                           COL_ALGO, tr(ALGO_NAMES[id]),
                           COL_OK,   tr(ok ? S_YES : S_NO),
                           -1);
    } while (gtk_tree_model_iter_next(m, &it));
}

/* ============================================================
 *  COURBES (Cairo + Pango)
 * ============================================================ */

/* Une couleur et une forme de marqueur par algorithme
 * (la forme aide aussi quand les couleurs sont proches) */
static const double *const ALGO_RGB_PTR[ALGO_COUNT] = {
    TH_S0, TH_S1, TH_S2, TH_S3, TH_S4, TH_S5       /* couleurs definies dans theme.h */
};

static double metric_value(const BenchResult *r, int metric)
{
    switch (metric) {
    case 0:  return r->time_avg;
    case 1:  return (double)r->comparisons;
    default: return (double)r->assignments;
    }
}

static void format_count(double v, char *buf, size_t sz)
{
    if (v >= 1e9)      snprintf(buf, sz, "%.3gG", v / 1e9);
    else if (v >= 1e6) snprintf(buf, sz, "%.3gM", v / 1e6);
    else if (v >= 1e3) snprintf(buf, sz, "%.3gk", v / 1e3);
    else               snprintf(buf, sz, "%.4g", v);
}

/* Temps compact pour les graduations : "50 ms", "2 s", "300 \xC2\xB5s" */
static void format_time_tick(double s, char *buf, size_t sz)
{
    if (s < 1e-3)      snprintf(buf, sz, "%.3g \xC2\xB5s", s * 1e6);
    else if (s < 1.0)  snprintf(buf, sz, "%.3g ms", s * 1e3);
    else               snprintf(buf, sz, "%.3g s", s);
}

static void format_tick(double v, int metric, char *buf, size_t sz)
{
    if (v == 0.0)        snprintf(buf, sz, "0");
    else if (metric == 0) format_time_tick(v, buf, sz);
    else                  format_count(v, buf, sz);
}

/* Pas "agreable" (1, 2, 5 x 10^k) pour environ 'target' graduations */
static double nice_step(double range, int target)
{
    double raw = range / target;
    if (raw <= 0.0) return 1.0;
    double mag = pow(10.0, floor(log10(raw)));
    double m = raw / mag;
    double nice = (m < 1.5) ? 1.0 : (m < 3.0) ? 2.0 : (m < 7.0) ? 5.0 : 10.0;
    return nice * mag;
}

/* Texte avec Pango (gere aussi l'arabe). ha : 0 gauche, 1 centre, 2 droite.
 * va : 0 haut, 1 milieu, 2 bas. */
static void draw_text(cairo_t *cr, const char *text, double x, double y,
                      int ha, int va, int size, const double *rgb)
{
    PangoLayout *lay = pango_cairo_create_layout(cr);
    char fd[32];
    snprintf(fd, sizeof fd, "Sans %d", size);
    PangoFontDescription *d = pango_font_description_from_string(fd);
    pango_layout_set_font_description(lay, d);
    pango_font_description_free(d);
    pango_layout_set_text(lay, text, -1);

    int w = 0, h = 0;
    pango_layout_get_pixel_size(lay, &w, &h);
    double px = x - (ha == 1 ? w / 2.0 : (ha == 2 ? (double)w : 0.0));
    double py = y - (va == 1 ? h / 2.0 : (va == 2 ? (double)h : 0.0));

    cairo_set_source_rgb(cr, rgb[0], rgb[1], rgb[2]);
    cairo_move_to(cr, px, py);
    pango_cairo_show_layout(cr, lay);
    g_object_unref(lay);
}

/* Marqueur de forme 'shape' centre en (x, y) */
static void draw_marker(cairo_t *cr, int shape, double x, double y, double r)
{
    switch (shape % 6) {
    case 0:  cairo_arc(cr, x, y, r, 0, 2 * G_PI); break;                       /* rond */
    case 1:  cairo_rectangle(cr, x - r, y - r, 2 * r, 2 * r); break;           /* carre */
    case 2:  cairo_move_to(cr, x, y - r - 1); cairo_line_to(cr, x + r + 1, y + r);
             cairo_line_to(cr, x - r - 1, y + r); cairo_close_path(cr); break; /* triangle */
    case 3:  cairo_move_to(cr, x, y - r - 1); cairo_line_to(cr, x + r + 1, y);
             cairo_line_to(cr, x, y + r + 1); cairo_line_to(cr, x - r - 1, y);
             cairo_close_path(cr); break;                                      /* losange */
    case 4:  cairo_move_to(cr, x - r - 1, y - r); cairo_line_to(cr, x + r + 1, y - r);
             cairo_line_to(cr, x, y + r + 1); cairo_close_path(cr); break;     /* triangle inverse */
    default: cairo_move_to(cr, x - r, y); cairo_line_to(cr, x + r, y);
             cairo_move_to(cr, x, y - r); cairo_line_to(cr, x, y + r);
             cairo_set_line_width(cr, 2.0); cairo_stroke(cr); return;          /* plus */
    }
    cairo_fill(cr);
}

/* Dessine les courbes dans une zone W x H (ecran ou fichier PNG) */
static void draw_chart(cairo_t *cr, double W, double H, int metric, int logscale)
{
    const double *BG    = TH_CH_BG;
    const double *GRID  = TH_CH_GRID;
    const double *AXIS  = TH_CH_AXIS;
    const double *MUTED = TH_MUTED;

    cairo_set_source_rgb(cr, BG[0], BG[1], BG[2]);
    cairo_paint(cr);

    const BenchTable *t = &ui.camp;
    if (t->count == 0) {
        draw_text(cr, tr(S_CURVE_EMPTY), W / 2, H / 2, 1, 1, 12, MUTED);
        return;
    }

    const double left = 96, right = 28, top = 58, bottom = 44;
    const double pw = W - left - right, ph = H - top - bottom;
    if (pw < 60 || ph < 60)
        return;

    /* Etendue des donnees */
    double xmin = 1e300, xmax = 0, ymin = 1e300, ymax = 0;
    for (size_t i = 0; i < t->count; i++) {
        double x = (double)t->items[i].n;
        double v = metric_value(&t->items[i], metric);
        if (x < xmin) xmin = x;
        if (x > xmax) xmax = x;
        if (v > ymax) ymax = v;
        if (v > 0 && v < ymin) ymin = v;
    }
    if (ymax <= 0) {
        draw_text(cr, tr(S_CURVE_EMPTY), W / 2, H / 2, 1, 1, 12, MUTED);
        return;
    }

    double xlo, xhi, ylo, yhi;
    if (logscale) {
        xlo = xmin;
        xhi = (xmax > xmin) ? xmax : xmin * 10.0;
        ylo = pow(10.0, floor(log10(ymin)));
        yhi = pow(10.0, ceil(log10(ymax)));
        if (yhi <= ylo) yhi = ylo * 10.0;
    } else {
        xlo = 0.0;
        xhi = xmax;
        ylo = 0.0;
        yhi = ymax * 1.05;
    }

#define MAPX(x) (left + pw * (logscale ? (log10(x) - log10(xlo)) / (log10(xhi) - log10(xlo)) \
                                       : ((x) - xlo) / (xhi - xlo)))
#define MAPY(y) (top + ph * (1.0 - (logscale ? (log10(y) - log10(ylo)) / (log10(yhi) - log10(ylo)) \
                                             : ((y) - ylo) / (yhi - ylo))))

    char buf[64];
    cairo_set_line_width(cr, 1.0);

    /* Graduations et grille : axe Y */
    if (logscale) {
        for (int k = (int)ceil(log10(ylo) - 1e-9); k <= (int)floor(log10(yhi) + 1e-9); k++) {
            double v = pow(10.0, k), y = MAPY(v);
            cairo_set_source_rgb(cr, GRID[0], GRID[1], GRID[2]);
            cairo_move_to(cr, left, y); cairo_line_to(cr, left + pw, y); cairo_stroke(cr);
            format_tick(v, metric, buf, sizeof buf);
            draw_text(cr, buf, left - 8, y, 2, 1, 9, MUTED);
        }
    } else {
        double st = nice_step(yhi - ylo, 5);
        for (double v = ylo; v <= yhi + st * 1e-6; v += st) {
            double y = MAPY(v);
            cairo_set_source_rgb(cr, GRID[0], GRID[1], GRID[2]);
            cairo_move_to(cr, left, y); cairo_line_to(cr, left + pw, y); cairo_stroke(cr);
            format_tick(v, metric, buf, sizeof buf);
            draw_text(cr, buf, left - 8, y, 2, 1, 9, MUTED);
        }
    }

    /* Graduations et grille : axe X (on affiche les tailles mesurees) */
    double lastx = -1e9;
    for (size_t i = 0; i < t->count; i++) {
        if (t->items[i].algo != ALGO_SELECTION) continue;     /* une fois par taille */
        double n = (double)t->items[i].n, x = MAPX(n);
        cairo_set_source_rgb(cr, GRID[0], GRID[1], GRID[2]);
        cairo_move_to(cr, x, top); cairo_line_to(cr, x, top + ph); cairo_stroke(cr);
        if (x - lastx >= 48) {
            snprintf(buf, sizeof buf, "%.0f", n);
            draw_text(cr, buf, x, top + ph + 8, 1, 0, 9, MUTED);
            lastx = x;
        }
    }

    /* Axes */
    cairo_set_source_rgb(cr, AXIS[0], AXIS[1], AXIS[2]);
    cairo_set_line_width(cr, 1.5);
    cairo_move_to(cr, left, top); cairo_line_to(cr, left, top + ph);
    cairo_line_to(cr, left + pw, top + ph); cairo_stroke(cr);

    /* Courbes */
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    for (int a = 0; a < ALGO_COUNT; a++) {
        cairo_set_source_rgb(cr, ALGO_RGB_PTR[a][0], ALGO_RGB_PTR[a][1], ALGO_RGB_PTR[a][2]);
        cairo_set_line_width(cr, 2.5);
        int pen = 0;
        for (size_t i = 0; i < t->count; i++) {
            const BenchResult *r = &t->items[i];
            if ((int)r->algo != a) continue;
            double v = metric_value(r, metric);
            if (logscale && v <= 0) { pen = 0; continue; }    /* log(0) impossible */
            double x = MAPX((double)r->n), y = MAPY(v);
            if (!pen) { cairo_move_to(cr, x, y); pen = 1; }
            else      cairo_line_to(cr, x, y);
        }
        cairo_stroke(cr);

        for (size_t i = 0; i < t->count; i++) {
            const BenchResult *r = &t->items[i];
            if ((int)r->algo != a) continue;
            double v = metric_value(r, metric);
            if (logscale && v <= 0) continue;
            draw_marker(cr, a, MAPX((double)r->n), MAPY(v), 3.5);
        }
    }

    /* Legende */
    double step = pw / ALGO_COUNT;
    for (int a = 0; a < ALGO_COUNT; a++) {
        double lx = left + a * step;
        cairo_set_source_rgb(cr, ALGO_RGB_PTR[a][0], ALGO_RGB_PTR[a][1], ALGO_RGB_PTR[a][2]);
        draw_marker(cr, a, lx + 5, 16, 4.0);
        draw_text(cr, tr(ALGO_NAMES[a]), lx + 16, 16, 0, 1, 9, MUTED);
    }

    /* Titres des axes */
    char title[96];
    snprintf(title, sizeof title, "%s%s", tr(METRIC_NAMES[metric]), logscale ? "  (log)" : "");
    draw_text(cr, title, left, top - 8, 0, 2, 10, MUTED);
    snprintf(title, sizeof title, "%s%s", tr(S_AXIS_SIZE), logscale ? "  (log)" : "");
    draw_text(cr, title, left + pw, H - 4, 2, 2, 10, MUTED);

#undef MAPX
#undef MAPY
}

static gboolean on_chart_draw(GtkWidget *w, cairo_t *cr, gpointer data)
{
    (void)data;
    draw_chart(cr, gtk_widget_get_allocated_width(w), gtk_widget_get_allocated_height(w),
               combo_active(ui.combo_metric),
               gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(ui.check_log)));
    return FALSE;
}

static void on_chart_option_changed(GtkWidget *w, gpointer data)
{
    (void)w; (void)data;
    gtk_widget_queue_draw(ui.chart);
}

static void update_camp_info(void)
{
    if (ui.camp.count == 0) {
        gtk_label_set_text(GTK_LABEL(ui.camp_info), tr(S_CURVE_HINT));
    } else {
        char *s = g_strdup_printf(tr(S_CURVE_INFO), TYPE_NAMES[ui.camp_type],
                                  tr(CFG_NAMES[ui.camp_cfg]),
                                  tr(ORDER_NAMES[ui.camp_order]));
        gtk_label_set_text(GTK_LABEL(ui.camp_info), s);
        g_free(s);
    }
}

/* ---------- Campagne de mesures (thread) ---------- */

typedef struct {
    DataType   type;
    InitConfig cfg;
    SortOrder  order;
    size_t     sizes[CAMP_MAX_N];
    int        nsizes;
    BenchTable tab;
    int        total;
    gint       progress;       /* ecrit par le thread, lu par l'interface */
    gint       finished;       /* passe a 1 quand le thread a termine     */
    int        error;
} CampJob;

static gpointer camp_worker(gpointer data)
{
    CampJob *j = (CampJob *)data;

    for (int s = 0; s < j->nsizes && !j->error; s++) {
        size_t n = j->sizes[s];
        Array arr = ARRAY_INIT;
        if (array_generate(&arr, j->type, n, j->cfg) != 0) {
            j->error = 1;
            break;
        }
        int reps = (n <= 2000) ? 5 : (n <= 10000 ? 3 : 1);
        for (int a = 0; a < ALGO_COUNT; a++) {
            BenchResult r;
            if (bench_run(&arr, (SortAlgo)a, j->order, reps, &r) != 0) {
                j->error = 1;
                break;
            }
            r.cfg = j->cfg;
            if (bench_table_add(&j->tab, &r) != 0) {
                j->error = 1;
                break;
            }
            g_atomic_int_inc(&j->progress);
        }
        array_free(&arr);
    }

    g_atomic_int_set(&j->finished, 1);        /* dernier acces a 'j' */
    return NULL;
}

/* Appele toutes les 100 ms dans le thread de l'interface */
static gboolean camp_poll(gpointer data)
{
    CampJob *j = (CampJob *)data;
    int done = g_atomic_int_get(&j->progress);
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(ui.progress),
                                  j->total > 0 ? (double)done / j->total : 0.0);

    if (!g_atomic_int_get(&j->finished)) {
        char *msg = g_strdup_printf(tr(S_MSG_CAMP_RUNNING), done, j->total);
        set_status(msg, 0);
        g_free(msg);
        return G_SOURCE_CONTINUE;
    }

    /* Termine */
    ui.busy = 0;
    gtk_widget_hide(ui.progress);

    if (j->error) {
        set_status(tr(S_ERR_SORT), 2);
    } else {
        bench_table_free(&ui.camp);
        ui.camp = j->tab;                         /* on reprend la table */
        bench_table_init(&j->tab);                /* (j ne la liberera pas) */
        ui.camp_type  = (int)j->type;
        ui.camp_cfg   = (int)j->cfg;
        ui.camp_order = (int)j->order;

        char *msg = g_strdup_printf(tr(S_MSG_CAMP_DONE), (unsigned long)ui.camp.count);
        set_status(msg, 1);
        g_free(msg);
    }

    bench_table_free(&j->tab);
    free(j);
    update_camp_info();
    update_sensitivity();
    gtk_widget_queue_draw(ui.chart);
    return G_SOURCE_REMOVE;
}

static void on_campaign(GtkWidget *w, gpointer data)
{
    (void)w; (void)data;
    if (ui.busy)
        return;

    CampJob *j = (CampJob *)calloc(1, sizeof *j);
    if (j == NULL) {
        set_status(tr(S_ERR_MEMORY), 2);
        return;
    }
    bench_table_init(&j->tab);
    j->type  = (DataType)combo_active(ui.combo_type);
    j->cfg   = (InitConfig)combo_active(ui.combo_cfg);
    j->order = (SortOrder)combo_active(ui.combo_order);

    size_t maxn = CAMP_MAX_CHOICES[combo_active(ui.combo_maxsize)];
    for (int i = 0; i < CAMP_SIZES_N; i++)
        if (CAMP_SIZES[i] <= maxn)
            j->sizes[j->nsizes++] = CAMP_SIZES[i];
    j->total = j->nsizes * ALGO_COUNT;

    ui.busy = 1;
    update_sensitivity();
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(ui.progress), 0.0);
    gtk_widget_show(ui.progress);

    char *msg = g_strdup_printf(tr(S_MSG_CAMP_RUNNING), 0, j->total);
    set_status(msg, 0);
    g_free(msg);

    GThread *th = g_thread_new("camp-worker", camp_worker, j);
    g_thread_unref(th);
    g_timeout_add(100, camp_poll, j);
}

/* ---------- Export CSV / PNG ---------- */

/* Boite "Enregistrer sous". Retourne un chemin a liberer avec g_free, ou NULL. */
static char *ask_save_path(const char *title, const char *default_name)
{
    GtkWidget *top = gtk_widget_get_toplevel(ui.root);
    GtkWidget *dlg = gtk_file_chooser_dialog_new(
        title, GTK_IS_WINDOW(top) ? GTK_WINDOW(top) : NULL,
        GTK_FILE_CHOOSER_ACTION_SAVE,
        tr(S_DLG_CANCEL), GTK_RESPONSE_CANCEL,
        tr(S_DLG_SAVE),   GTK_RESPONSE_ACCEPT, NULL);
    gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(dlg), TRUE);
    gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(dlg), default_name);

    char *path = NULL;
    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT)
        path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
    gtk_widget_destroy(dlg);
    return path;
}

/* Ajoute l'extension si l'utilisateur l'a oubliee */
static char *ensure_ext(const char *path, const char *ext)
{
    char *low = g_ascii_strdown(path, -1);
    gboolean has = g_str_has_suffix(low, ext);
    g_free(low);
    return has ? g_strdup(path) : g_strconcat(path, ext, NULL);
}

static void report_export(int ok, const char *path)
{
    if (ok) {
        char *msg = g_strdup_printf(tr(S_MSG_EXPORT_OK), path);
        set_status(msg, 1);
        g_free(msg);
    } else {
        set_status(tr(S_ERR_EXPORT), 2);
    }
}

static void on_export_csv(GtkWidget *w, gpointer data)
{
    (void)w; (void)data;
    if (ui.camp.count == 0)
        return;
    char *path = ask_save_path(tr(S_DLG_SAVE_CSV), "resultats.csv");
    if (path == NULL)
        return;
    char *full = ensure_ext(path, ".csv");
    g_free(path);
    report_export(bench_table_export_csv(&ui.camp, full) == 0, full);
    g_free(full);
}

static void on_export_png(GtkWidget *w, gpointer data)
{
    (void)w; (void)data;
    if (ui.camp.count == 0)
        return;
    char *path = ask_save_path(tr(S_DLG_SAVE_PNG), "courbes.png");
    if (path == NULL)
        return;
    char *full = ensure_ext(path, ".png");
    g_free(path);

    cairo_surface_t *sf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 1100, 650);
    cairo_t *cr = cairo_create(sf);
    draw_chart(cr, 1100, 650, combo_active(ui.combo_metric),
               gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(ui.check_log)));
    cairo_destroy(cr);
    int ok = (cairo_surface_write_to_png(sf, full) == CAIRO_STATUS_SUCCESS);
    cairo_surface_destroy(sf);

    report_export(ok, full);
    g_free(full);
}

/* ============================================================
 *  Tri d'un tableau / comparaison des 6 methodes (thread)
 * ============================================================ */

typedef struct {
    int       compare;                 /* 1 = les 6 algorithmes, 0 = un seul */
    SortAlgo  algo;
    SortOrder order;
    int       repeats;
    Array     src;                     /* copie privee du tableau initial */
    Array     sorted;                  /* resultat pour l'affichage */
    BenchResult res[ALGO_COUNT];
    int       nres;
    int       error;
} Job;

static gpointer worker(gpointer data);
static gboolean job_done(gpointer data);

static gpointer worker(gpointer data)
{
    Job *j = (Job *)data;
    int first = j->compare ? 0 : (int)j->algo;
    int last  = j->compare ? ALGO_COUNT - 1 : (int)j->algo;

    for (int a = first; a <= last; a++) {
        BenchResult r;
        if (bench_run(&j->src, (SortAlgo)a, j->order, j->repeats, &r) != 0) {
            j->error = 1;
            break;
        }
        j->res[j->nres++] = r;
    }

    /* Tableau trie pour l'affichage (non chronometre) */
    if (!j->error) {
        SortAlgo show = j->compare ? ALGO_QUICK : j->algo;
        if (array_copy(&j->sorted, &j->src) != 0 ||
            sort_array(j->sorted.data, j->sorted.size, j->sorted.type,
                       show, j->order, NULL) != 0)
            j->error = 1;
    }

    g_idle_add(job_done, j);            /* retour dans le thread de l'interface */
    return NULL;
}

/* Execute dans le thread de l'interface */
static gboolean job_done(gpointer data)
{
    Job *j = (Job *)data;
    ui.busy = 0;

    if (j->error) {
        set_status(tr(S_ERR_SORT), 2);
    } else {
        clear_results();
        for (int i = 0; i < j->nres; i++)
            add_row(&j->res[i]);

        ui.sorted = j->sorted;                       /* on prend le tableau */
        memset(&j->sorted, 0, sizeof j->sorted);     /* (j ne le liberera pas) */
        ui.has_sorted = 1;
        show_array(ui.view_sorted, ui.info_sorted, &ui.sorted, 1);

        /* Message de fin */
        int best = 0;
        for (int i = 1; i < j->nres; i++)
            if (j->res[i].time_avg < j->res[best].time_avg) best = i;
        char t[48];
        format_time(j->res[best].time_avg, t, sizeof t);
        char *msg = g_strdup_printf(
            tr(j->compare ? S_MSG_DONE_COMPARE : S_MSG_DONE_SORT),
            tr(ALGO_NAMES[j->res[best].algo]), t);
        set_status(msg, 1);
        g_free(msg);

        /* On montre l'onglet des resultats */
        gtk_notebook_set_current_page(GTK_NOTEBOOK(ui.notebook), 0);
    }

    array_free(&j->src);
    array_free(&j->sorted);
    free(j);
    update_sensitivity();
    return G_SOURCE_REMOVE;
}

static void start_job(int compare)
{
    if (!ui.has_data) {
        set_status(tr(S_MSG_NEED_DATA), 2);
        return;
    }

    Job *j = (Job *)calloc(1, sizeof *j);
    if (j == NULL) {
        set_status(tr(S_ERR_MEMORY), 2);
        return;
    }
    if (array_copy(&j->src, &ui.initial) != 0) {
        free(j);
        set_status(tr(S_ERR_MEMORY), 2);
        return;
    }

    size_t n = ui.initial.size;
    j->compare = compare;
    j->algo    = (SortAlgo)combo_active(ui.combo_algo);
    j->order   = (SortOrder)combo_active(ui.combo_order);
    j->repeats = (n <= 5000) ? 5 : (n <= 20000 ? 3 : 1);   /* grands tableaux : moins de repetitions */

    ui.busy = 1;
    update_sensitivity();
    set_status(tr(S_MSG_RUNNING), 0);

    GThread *t = g_thread_new("sort-worker", worker, j);
    g_thread_unref(t);
}

/* ---------- Boutons ---------- */

static void on_generate(GtkWidget *w, gpointer data)
{
    (void)w; (void)data;
    gtk_spin_button_update(GTK_SPIN_BUTTON(ui.spin_size));

    DataType   type = (DataType)combo_active(ui.combo_type);
    InitConfig cfg  = (InitConfig)combo_active(ui.combo_cfg);
    int n = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(ui.spin_size));
    if (n < 0) n = 0;

    clear_results();
    if (array_generate(&ui.initial, type, (size_t)n, cfg) != 0) {
        ui.has_data = 0;
        refresh_views();
        update_sensitivity();
        set_status(tr(S_ERR_MEMORY), 2);
        return;
    }
    ui.has_data = 1;
    refresh_views();
    update_sensitivity();

    char *msg = g_strdup_printf(tr(S_MSG_GENERATED), (unsigned long)ui.initial.size);
    set_status(msg, 1);
    g_free(msg);
}

static void on_manual(GtkWidget *w, gpointer data)
{
    (void)w; (void)data;
    DataType type = (DataType)combo_active(ui.combo_type);
    const char *text = gtk_entry_get_text(GTK_ENTRY(ui.entry_manual));

    /* array_parse ne modifie pas ui.initial en cas d'erreur */
    ParseResult r = array_parse(&ui.initial, type, text);
    char *msg = NULL;

    switch (r.status) {
    case PARSE_OK:
        clear_results();
        ui.has_data = 1;
        refresh_views();
        update_sensitivity();
        msg = g_strdup_printf(tr(S_MSG_MANUAL_OK), (unsigned long)ui.initial.size);
        set_status(msg, 1);
        break;
    case PARSE_EMPTY:
        set_status(tr(S_ERR_EMPTY), 2);
        break;
    case PARSE_BAD_TOKEN: {
        char *tok = g_utf8_make_valid(r.token, -1);
        msg = g_strdup_printf(tr(S_ERR_BAD_TOKEN), r.token_index, tok);
        g_free(tok);
        set_status(msg, 2);
        break;
    }
    case PARSE_TOO_MANY:
        msg = g_strdup_printf(tr(S_ERR_TOO_MANY), MAX_MANUAL_VALUES);
        set_status(msg, 2);
        break;
    default:
        set_status(tr(S_ERR_MEMORY), 2);
        break;
    }
    g_free(msg);
}

static void on_run(GtkWidget *w, gpointer data)
{
    (void)w; (void)data;
    start_job(0);
}

static void on_compare(GtkWidget *w, gpointer data)
{
    (void)w; (void)data;
    start_job(1);
}

static void on_reset(GtkWidget *w, gpointer data)
{
    (void)w; (void)data;
    clear_results();
    refresh_views();
    set_status(tr(S_MSG_RESET), 0);
}

/* ---------- Textes (changement de langue) ---------- */

void gui_sort_refresh_texts(void)
{
    if (ui.root == NULL)
        return;

    gtk_label_set_text(GTK_LABEL(ui.title),    tr(S_CARD_SORT));

    gtk_label_set_text(GTK_LABEL(ui.sec_data), tr(S_SORT_DATA));
    gtk_label_set_text(GTK_LABEL(ui.lbl_type), tr(S_SORT_TYPE));
    gtk_label_set_text(GTK_LABEL(ui.lbl_size), tr(S_SORT_SIZE));
    gtk_label_set_text(GTK_LABEL(ui.lbl_cfg),  tr(S_SORT_CONFIG));
    fill_combo(ui.combo_cfg, CFG_NAMES, INIT_COUNT);
    gtk_button_set_label(GTK_BUTTON(ui.btn_gen), tr(S_SORT_GENERATE));

    gtk_label_set_text(GTK_LABEL(ui.sec_manual), tr(S_SORT_MANUAL));
    gtk_entry_set_placeholder_text(GTK_ENTRY(ui.entry_manual), tr(S_SORT_MANUAL_HINT));
    gtk_button_set_label(GTK_BUTTON(ui.btn_manual), tr(S_SORT_APPLY));

    gtk_label_set_text(GTK_LABEL(ui.sec_sort),  tr(S_SORT_SECTION));
    gtk_label_set_text(GTK_LABEL(ui.lbl_algo),  tr(S_SORT_ALGORITHM));
    fill_combo(ui.combo_algo, ALGO_NAMES, ALGO_COUNT);
    gtk_label_set_text(GTK_LABEL(ui.lbl_order), tr(S_SORT_ORDER));
    fill_combo(ui.combo_order, ORDER_NAMES, 2);
    gtk_button_set_label(GTK_BUTTON(ui.btn_run),     tr(S_SORT_RUN));
    gtk_button_set_label(GTK_BUTTON(ui.btn_compare), tr(S_SORT_COMPARE));
    gtk_button_set_label(GTK_BUTTON(ui.btn_reset),   tr(S_SORT_RESET));

    gtk_label_set_text(GTK_LABEL(ui.lbl_initial), tr(S_INITIAL_ARRAY));
    gtk_label_set_text(GTK_LABEL(ui.lbl_sorted),  tr(S_SORTED_ARRAY));
    gtk_label_set_text(GTK_LABEL(ui.lbl_results), tr(S_RESULTS));

    static const StrId col_ids[VISIBLE_COLS] = {
        S_COL_ALGO, S_COL_TIME, S_COL_COMP, S_COL_ASSIGN, S_COL_SORTED
    };
    for (int i = 0; i < VISIBLE_COLS; i++)
        gtk_tree_view_column_set_title(ui.cols[i], tr(col_ids[i]));

    /* Onglets et courbes */
    gtk_label_set_text(GTK_LABEL(ui.tab_results), tr(S_TAB_RESULTS));
    gtk_label_set_text(GTK_LABEL(ui.tab_curves),  tr(S_TAB_CURVES));
    gtk_label_set_text(GTK_LABEL(ui.lbl_metric),  tr(S_CURVE_METRIC));
    fill_combo(ui.combo_metric, METRIC_NAMES, 3);
    gtk_label_set_text(GTK_LABEL(ui.lbl_maxsize), tr(S_CURVE_MAXSIZE));
    gtk_button_set_label(GTK_BUTTON(ui.check_log), tr(S_CURVE_LOG));
    gtk_button_set_label(GTK_BUTTON(ui.btn_camp),  tr(S_CURVE_RUN));
    gtk_button_set_label(GTK_BUTTON(ui.btn_csv),   tr(S_CURVE_CSV));
    gtk_button_set_label(GTK_BUTTON(ui.btn_png),   tr(S_CURVE_PNG));
    update_camp_info();
    gtk_widget_queue_draw(ui.chart);

    relabel_rows();
    refresh_views();

    /* Message d'accueil seulement s'il n'y a encore rien eu a dire */
    if (!ui.has_data && !ui.busy)
        set_status(tr(S_MSG_READY), 0);
}

/* ---------- Construction de la page ---------- */

static GtkWidget *make_text_view(GtkWidget **view_out, int min_height)
{
    GtkWidget *tv = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(tv), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(tv), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(tv), GTK_WRAP_WORD_CHAR);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(tv), 8);
    gtk_text_view_set_right_margin(GTK_TEXT_VIEW(tv), 8);
    gtk_text_view_set_top_margin(GTK_TEXT_VIEW(tv), 6);
    gtk_text_view_set_bottom_margin(GTK_TEXT_VIEW(tv), 6);
    add_class(tv, "array-view");

    GtkWidget *sw = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sw),
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_min_content_height(GTK_SCROLLED_WINDOW(sw), min_height);
    gtk_scrolled_window_set_shadow_type(GTK_SCROLLED_WINDOW(sw), GTK_SHADOW_IN);
    gtk_container_add(GTK_CONTAINER(sw), tv);

    *view_out = tv;
    return sw;
}

/* Titre de section + etiquette d'info sur une meme ligne */
static GtkWidget *make_header_row(GtkWidget **title_out, GtkWidget **info_out)
{
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    *title_out = make_label("section-title");
    *info_out  = make_label("muted");
    gtk_box_pack_start(GTK_BOX(row), *title_out, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(row), *info_out, FALSE, FALSE, 0);
    return row;
}

static void pack_field(GtkWidget *box, GtkWidget *label, GtkWidget *widget)
{
    gtk_box_pack_start(GTK_BOX(box), label, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), widget, FALSE, FALSE, 0);
}

static GtkWidget *build_controls(void)
{
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_set_border_width(GTK_CONTAINER(box), 16);
    add_class(box, "panel");
    ui.controls = box;

    /* ---- Donnees ---- */
    ui.sec_data = make_label("section-title");
    gtk_box_pack_start(GTK_BOX(box), ui.sec_data, FALSE, FALSE, 0);

    ui.lbl_type = make_label("field-label");
    ui.combo_type = gtk_combo_box_text_new();
    for (int i = 0; i < TYPE_COUNT; i++)
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(ui.combo_type), TYPE_NAMES[i]);
    gtk_combo_box_set_active(GTK_COMBO_BOX(ui.combo_type), 0);
    pack_field(box, ui.lbl_type, ui.combo_type);

    ui.lbl_size = make_label("field-label");
    ui.spin_size = gtk_spin_button_new_with_range(0, MAX_GEN_SIZE, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(ui.spin_size), 10);
    gtk_spin_button_set_numeric(GTK_SPIN_BUTTON(ui.spin_size), TRUE);
    pack_field(box, ui.lbl_size, ui.spin_size);

    ui.lbl_cfg = make_label("field-label");
    ui.combo_cfg = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(ui.combo_cfg), "-");
    gtk_combo_box_set_active(GTK_COMBO_BOX(ui.combo_cfg), 0);
    pack_field(box, ui.lbl_cfg, ui.combo_cfg);

    ui.btn_gen = make_button("btn-primary");
    gtk_widget_set_margin_top(ui.btn_gen, 4);
    g_signal_connect(ui.btn_gen, "clicked", G_CALLBACK(on_generate), NULL);
    gtk_box_pack_start(GTK_BOX(box), ui.btn_gen, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(box), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 8);

    /* ---- Saisie manuelle ---- */
    ui.sec_manual = make_label("section-title");
    gtk_box_pack_start(GTK_BOX(box), ui.sec_manual, FALSE, FALSE, 0);

    ui.entry_manual = gtk_entry_new();
    g_signal_connect(ui.entry_manual, "activate", G_CALLBACK(on_manual), NULL);
    gtk_box_pack_start(GTK_BOX(box), ui.entry_manual, FALSE, FALSE, 0);

    ui.btn_manual = make_button("btn-secondary");
    g_signal_connect(ui.btn_manual, "clicked", G_CALLBACK(on_manual), NULL);
    gtk_box_pack_start(GTK_BOX(box), ui.btn_manual, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(box), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 8);

    /* ---- Tri ---- */
    ui.sec_sort = make_label("section-title");
    gtk_box_pack_start(GTK_BOX(box), ui.sec_sort, FALSE, FALSE, 0);

    ui.lbl_algo = make_label("field-label");
    ui.combo_algo = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(ui.combo_algo), "-");
    gtk_combo_box_set_active(GTK_COMBO_BOX(ui.combo_algo), 0);
    pack_field(box, ui.lbl_algo, ui.combo_algo);

    ui.lbl_order = make_label("field-label");
    ui.combo_order = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(ui.combo_order), "-");
    gtk_combo_box_set_active(GTK_COMBO_BOX(ui.combo_order), 0);
    pack_field(box, ui.lbl_order, ui.combo_order);

    ui.btn_run = make_button("btn-primary");
    gtk_widget_set_margin_top(ui.btn_run, 4);
    g_signal_connect(ui.btn_run, "clicked", G_CALLBACK(on_run), NULL);
    gtk_box_pack_start(GTK_BOX(box), ui.btn_run, FALSE, FALSE, 0);

    ui.btn_compare = make_button("btn-secondary");
    g_signal_connect(ui.btn_compare, "clicked", G_CALLBACK(on_compare), NULL);
    gtk_box_pack_start(GTK_BOX(box), ui.btn_compare, FALSE, FALSE, 0);

    ui.btn_reset = make_button("btn-secondary");
    g_signal_connect(ui.btn_reset, "clicked", G_CALLBACK(on_reset), NULL);
    gtk_box_pack_start(GTK_BOX(box), ui.btn_reset, FALSE, FALSE, 0);

    return box;
}

/* Onglet "Resultats" */
static GtkWidget *build_results_panel(void)
{
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(box), 16);
    add_class(box, "panel");

    gtk_box_pack_start(GTK_BOX(box),
                       make_header_row(&ui.lbl_initial, &ui.info_initial), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box),
                       make_text_view(&ui.view_initial, 80), FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(box),
                       make_header_row(&ui.lbl_sorted, &ui.info_sorted), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box),
                       make_text_view(&ui.view_sorted, 80), FALSE, FALSE, 0);

    ui.lbl_results = make_label("section-title");
    gtk_box_pack_start(GTK_BOX(box), ui.lbl_results, FALSE, FALSE, 0);

    /* Tableau des resultats */
    ui.store = gtk_list_store_new(COL_COUNT,
                                  G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
                                  G_TYPE_STRING, G_TYPE_STRING,
                                  G_TYPE_INT, G_TYPE_INT);
    ui.tree = gtk_tree_view_new_with_model(GTK_TREE_MODEL(ui.store));
    g_object_unref(ui.store);            /* la vue garde sa propre reference */
    gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(ui.tree), TRUE);
    gtk_tree_view_set_grid_lines(GTK_TREE_VIEW(ui.tree), GTK_TREE_VIEW_GRID_LINES_HORIZONTAL);

    for (int i = 0; i < VISIBLE_COLS; i++) {
        GtkCellRenderer *cr = gtk_cell_renderer_text_new();
        if (i >= 1 && i <= 3)
            g_object_set(cr, "xalign", 1.0f, NULL);   /* nombres alignes a droite */
        ui.cols[i] = gtk_tree_view_column_new_with_attributes("", cr, "text", i, NULL);
        gtk_tree_view_column_set_resizable(ui.cols[i], TRUE);
        gtk_tree_view_column_set_expand(ui.cols[i], i == 0);
        gtk_tree_view_append_column(GTK_TREE_VIEW(ui.tree), ui.cols[i]);
    }

    GtkWidget *sw = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sw),
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_shadow_type(GTK_SCROLLED_WINDOW(sw), GTK_SHADOW_IN);
    gtk_widget_set_vexpand(sw, TRUE);
    gtk_container_add(GTK_CONTAINER(sw), ui.tree);
    gtk_box_pack_start(GTK_BOX(box), sw, TRUE, TRUE, 0);

    return box;
}

/* Onglet "Courbes" */
static GtkWidget *build_curves_panel(void)
{
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(box), 16);
    add_class(box, "panel");

    ui.camp_info = make_label("muted");
    gtk_label_set_line_wrap(GTK_LABEL(ui.camp_info), TRUE);
    gtk_box_pack_start(GTK_BOX(box), ui.camp_info, FALSE, FALSE, 0);

    /* Ligne de reglages */
    ui.camp_bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);

    ui.lbl_metric = make_label("field-label");
    gtk_widget_set_valign(ui.lbl_metric, GTK_ALIGN_CENTER);
    ui.combo_metric = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(ui.combo_metric), "-");
    gtk_combo_box_set_active(GTK_COMBO_BOX(ui.combo_metric), 0);
    g_signal_connect(ui.combo_metric, "changed", G_CALLBACK(on_chart_option_changed), NULL);

    ui.lbl_maxsize = make_label("field-label");
    gtk_widget_set_valign(ui.lbl_maxsize, GTK_ALIGN_CENTER);
    ui.combo_maxsize = gtk_combo_box_text_new();
    for (int i = 0; i < 4; i++)
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(ui.combo_maxsize), CAMP_MAX_LABELS[i]);
    gtk_combo_box_set_active(GTK_COMBO_BOX(ui.combo_maxsize), 2);     /* 10 000 */

    ui.check_log = gtk_check_button_new_with_label("");
    g_signal_connect(ui.check_log, "toggled", G_CALLBACK(on_chart_option_changed), NULL);

    gtk_box_pack_start(GTK_BOX(ui.camp_bar), ui.lbl_metric, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(ui.camp_bar), ui.combo_metric, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(ui.camp_bar), ui.lbl_maxsize, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(ui.camp_bar), ui.combo_maxsize, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(ui.camp_bar), ui.check_log, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), ui.camp_bar, FALSE, FALSE, 0);

    /* Zone de dessin */
    ui.chart = gtk_drawing_area_new();
    gtk_widget_set_size_request(ui.chart, 400, 300);
    gtk_widget_set_hexpand(ui.chart, TRUE);
    gtk_widget_set_vexpand(ui.chart, TRUE);
    g_signal_connect(ui.chart, "draw", G_CALLBACK(on_chart_draw), NULL);
    gtk_box_pack_start(GTK_BOX(box), ui.chart, TRUE, TRUE, 0);

    /* Barre de progression (cachee tant qu'aucune campagne ne tourne) */
    ui.progress = gtk_progress_bar_new();
    gtk_widget_set_no_show_all(ui.progress, TRUE);
    gtk_box_pack_start(GTK_BOX(box), ui.progress, FALSE, FALSE, 0);

    /* Boutons d'action */
    ui.camp_actions = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    ui.btn_camp = make_button("btn-primary");
    g_signal_connect(ui.btn_camp, "clicked", G_CALLBACK(on_campaign), NULL);
    ui.btn_csv = make_button("btn-secondary");
    g_signal_connect(ui.btn_csv, "clicked", G_CALLBACK(on_export_csv), NULL);
    ui.btn_png = make_button("btn-secondary");
    g_signal_connect(ui.btn_png, "clicked", G_CALLBACK(on_export_png), NULL);
    gtk_box_pack_start(GTK_BOX(ui.camp_actions), ui.btn_camp, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(ui.camp_actions), ui.btn_csv, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(ui.camp_actions), ui.btn_png, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), ui.camp_actions, FALSE, FALSE, 0);

    return box;
}

/* Cote droit : deux onglets */
static GtkWidget *build_right_side(void)
{
    ui.notebook = gtk_notebook_new();
    gtk_notebook_set_show_border(GTK_NOTEBOOK(ui.notebook), FALSE);

    ui.tab_results = gtk_label_new("");
    ui.tab_curves  = gtk_label_new("");
    gtk_notebook_append_page(GTK_NOTEBOOK(ui.notebook), build_results_panel(), ui.tab_results);
    gtk_notebook_append_page(GTK_NOTEBOOK(ui.notebook), build_curves_panel(),  ui.tab_curves);
    return ui.notebook;
}

GtkWidget *gui_sort_build(void)
{
    memset(&ui, 0, sizeof ui);            /* tableaux vides (ARRAY_INIT equivalent) */
    bench_table_init(&ui.camp);

    ui.root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(ui.root), 18);

    ui.title = make_label("page-title");
    gtk_box_pack_start(GTK_BOX(ui.root), ui.title, FALSE, FALSE, 0);

    GtkWidget *body = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 16);
    gtk_box_pack_start(GTK_BOX(ui.root), body, TRUE, TRUE, 0);

    /* Panneau de gauche (defilant si la fenetre est petite) */
    GtkWidget *left = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(left),
                                   GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(left, 330, -1);
    gtk_container_add(GTK_CONTAINER(left), build_controls());
    gtk_box_pack_start(GTK_BOX(body), left, FALSE, FALSE, 0);

    /* Panneau de droite (onglets Resultats / Courbes) */
    gtk_box_pack_start(GTK_BOX(body), build_right_side(), TRUE, TRUE, 0);

    /* Barre d'etat */
    ui.status = make_label("status");
    gtk_label_set_line_wrap(GTK_LABEL(ui.status), TRUE);
    gtk_box_pack_start(GTK_BOX(ui.root), ui.status, FALSE, FALSE, 0);

    update_sensitivity();
    return ui.root;
}

void gui_sort_cleanup(void)
{
    array_free(&ui.initial);
    array_free(&ui.sorted);
    bench_table_free(&ui.camp);
}
