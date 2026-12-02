/* ============================================================
 *  gui_tree.c - Page "Arbres" : 4 types d'arbres
 *
 *    Arbre general | Arbre binaire | ABR | Arbre rouge-noir
 *  Chaque type garde son propre arbre quand on change de type.
 *
 *  - Construire (valeurs saisies ou aleatoires), inserer / ajouter,
 *    supprimer, rechercher (parcours mis en evidence pas a pas)
 *  - Parcours prefixe, infixe (sauf arbre general), postfixe, largeur
 *  - Dessin Cairo : noeuds, liens parent-enfant
 *  - Nombre de noeuds, hauteur, nombre de feuilles, cout
 *
 *  IMPORTANT : ce fichier doit etre enregistre en UTF-8.
 * ============================================================ */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdarg.h>
#include <time.h>
#include <gtk/gtk.h>
#include <pango/pangocairo.h>
#include "gui_tree.h"
#include "lang.h"
#include "bst.h"
#include "gtree.h"
#include "btree.h"
#include "rbt.h"
#include "theme.h"

#define GUI_MAX     200         /* nombre max de cles */
#define DX          54.0        /* ecart horizontal entre rangs infixes */
#define DY          78.0        /* ecart vertical entre niveaux */
#define MARGIN_X    50.0
#define MARGIN_Y    46.0
#define RADIUS      21.0
#define ANIM_MS     450

/* Position d'un noeud dans le dessin */
typedef struct {
    int key;
    double x;           /* abscisse en "colonnes" (1 colonne = DX) */
    int depth;          /* niveau (0 = racine) -> ordonnee */
    int parent;         /* indice du parent dans le tableau, -1 pour la racine */
    int color;          /* 0 normal, 1 rouge, 2 noir (arbre rouge-noir) */
} Pos;

typedef enum { K_GEN = 0, K_BIN, K_BST, K_RB, K_COUNT } Kind;
static const StrId KIND_NAMES[K_COUNT] = { S_TREE_K_GEN, S_TREE_K_BIN, S_TREE_K_BST, S_TREE_K_RB };
#define GEN_FANOUT 3

static const StrId TRAV_NAMES[BST_TRAV_COUNT] = { S_TREE_PRE, S_TREE_IN, S_TREE_POST, S_TREE_LEVEL };

typedef struct {
    GtkWidget *root, *title, *controls, *scroll, *draw, *status;
    GtkWidget *lbl_stats, *lbl_cost, *lbl_seq;

    GtkWidget *sec_build, *lbl_values, *entry_values, *btn_build,
              *lbl_rcount, *spin_rcount, *btn_random;
    GtkWidget *sec_ops, *lbl_key, *entry_key, *btn_insert, *btn_delete, *btn_search;
    GtkWidget *sec_trav, *btn_trav[BST_TRAV_COUNT], *btn_reset;

    GtkWidget *lbl_kind, *combo_kind, *lbl_hint, *lbl_parent, *entry_parent,
              *lbl_side, *combo_side;
    int   kind, updating;
    GenTree gen;
    Bst   bin, bst;
    Rbt   rb;
    RbInfo rbinfo;
    Pos  *lay;                  /* disposition courante (count elements) */
    size_t lay_n;
    double max_x;

    int  *seq;                  /* cles de l'animation en cours */
    size_t seq_n, seq_pos;      /* seq_pos cles deja visitees */
    int   anim_trav;            /* -1 = recherche, sinon type de parcours */
    int   search_found;
    int   search_key;
    int   has_cur, cur_key, cur_kind;   /* noeud courant (kind 0 cyan, 1 vert) */
    int   has_cost;
    size_t last_cost;

    int   busy, fresh, scroll_pending;
    guint anim_id;
} TreeUI;

static TreeUI ui;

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

static void pack_field(GtkWidget *box, GtkWidget *label, GtkWidget *widget)
{
    gtk_box_pack_start(GTK_BOX(box), label, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), widget, FALSE, FALSE, 0);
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
    ui.fresh = 0;
}

static void status_fmt(int kind, const char *fmt, ...) G_GNUC_PRINTF(2, 3);
static void status_fmt(int kind, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    char *s = g_strdup_vprintf(fmt, ap);
    va_end(ap);
    set_status(s, kind);
    g_free(s);
}

static int parse_int(const char *text, int *out)
{
    char *copy = g_strstrip(g_strdup(text));
    char *end = NULL;
    int ok = 0;
    if (*copy != '\0') {
        errno = 0;
        long v = strtol(copy, &end, 10);
        if (errno == 0 && *end == '\0' && v >= -1000000000L && v <= 1000000000L) {
            *out = (int)v;
            ok = 1;
        }
    }
    g_free(copy);
    return ok;
}

static int read_key(int *k)
{
    if (!parse_int(gtk_entry_get_text(GTK_ENTRY(ui.entry_key)), k)) {
        set_status(tr(S_ERR_L_VALUE), 2);
        return 0;
    }
    return 1;
}

/* "12 -> 7 -> 9" a partir d'un tableau de cles (a liberer avec g_free) */
static char *join_keys(const int *k, size_t n, const char *sep)
{
    GString *gs = g_string_new("");
    for (size_t i = 0; i < n; i++) {
        if (i > 0) g_string_append(gs, sep);
        g_string_append_printf(gs, "%d", k[i]);
    }
    return g_string_free(gs, FALSE);
}

/* ---------- Acces uniforme aux 4 types d'arbres ---------- */

static size_t t_count(void)
{
    switch (ui.kind) {
    case K_GEN: return ui.gen.count;
    case K_BIN: return ui.bin.count;
    case K_BST: return ui.bst.count;
    default:    return ui.rb.count;
    }
}

static size_t t_height(void)
{
    switch (ui.kind) {
    case K_GEN: return gtree_height(&ui.gen);
    case K_BIN: return bst_height(&ui.bin);
    case K_BST: return bst_height(&ui.bst);
    default:    return rbt_height(&ui.rb);
    }
}

static size_t t_leaves(void)
{
    switch (ui.kind) {
    case K_GEN: return gtree_leaves(&ui.gen);
    case K_BIN: return bst_leaves(&ui.bin);
    case K_BST: return bst_leaves(&ui.bst);
    default:    return rbt_leaves(&ui.rb);
    }
}

static void t_clear(void)
{
    switch (ui.kind) {
    case K_GEN: gtree_clear(&ui.gen); break;
    case K_BIN: bst_clear(&ui.bin);   break;
    case K_BST: bst_clear(&ui.bst);   break;
    default:    rbt_clear(&ui.rb);    break;
    }
}

/* ---------- Disposition de l'arbre ---------- */

/* ABR / arbre binaire : rang infixe -> abscisse */
static int fill_bn(const BstNode *n, int depth, Pos *lay, int *next)
{
    if (n == NULL) return -1;
    int li = fill_bn(n->left, depth + 1, lay, next);
    int me = (*next)++;
    lay[me].key = n->key;
    lay[me].x = me;
    lay[me].depth = depth;
    lay[me].parent = -1;
    lay[me].color = 0;
    int ri = fill_bn(n->right, depth + 1, lay, next);
    if (li >= 0) lay[li].parent = me;
    if (ri >= 0) lay[ri].parent = me;
    return me;
}

/* Arbre rouge-noir : meme disposition + couleur */
static int fill_rb(const RbNode *n, int depth, Pos *lay, int *next)
{
    if (n == NULL) return -1;
    int li = fill_rb(n->left, depth + 1, lay, next);
    int me = (*next)++;
    lay[me].key = n->key;
    lay[me].x = me;
    lay[me].depth = depth;
    lay[me].parent = -1;
    lay[me].color = (n->color == RB_RED) ? 1 : 2;
    int ri = fill_rb(n->right, depth + 1, lay, next);
    if (li >= 0) lay[li].parent = me;
    if (ri >= 0) lay[ri].parent = me;
    return me;
}

/* Arbre general : une feuille = une colonne, un parent est centre sur
 * ses enfants. Indices en ordre prefixe. */
static int fill_gen(const GenNode *n, int depth, int parent, Pos *lay, int *idx, double *leafx)
{
    int me = (*idx)++;
    lay[me].key = n->key;
    lay[me].depth = depth;
    lay[me].parent = parent;
    lay[me].color = 0;
    if (n->child == NULL) {
        lay[me].x = (*leafx)++;
    } else {
        double first = 0, last = 0;
        for (const GenNode *c = n->child; c != NULL; c = c->sibling) {
            int ci = fill_gen(c, depth + 1, me, lay, idx, leafx);
            if (c == n->child) first = lay[ci].x;
            last = lay[ci].x;
        }
        lay[me].x = (first + last) / 2.0;
    }
    return me;
}

static void rebuild_layout(void)
{
    g_free(ui.lay);
    ui.lay = NULL;
    ui.lay_n = t_count();
    ui.max_x = 0;
    if (ui.lay_n == 0) return;
    ui.lay = (Pos *)g_malloc(ui.lay_n * sizeof(Pos));
    int next = 0;
    double leafx = 0;
    switch (ui.kind) {
    case K_GEN: fill_gen(ui.gen.root, 0, -1, ui.lay, &next, &leafx); break;
    case K_BIN: fill_bn(ui.bin.root, 0, ui.lay, &next); break;
    case K_BST: fill_bn(ui.bst.root, 0, ui.lay, &next); break;
    default:    fill_rb(ui.rb.root, 0, ui.lay, &next);  break;
    }
    for (size_t i = 0; i < ui.lay_n; i++)
        if (ui.lay[i].x > ui.max_x) ui.max_x = ui.lay[i].x;
}

static double node_x(double x)  { return MARGIN_X + x * DX; }
static double node_y(int depth) { return MARGIN_Y + depth * DY; }

/* ---------- Affichage ---------- */

static void update_sensitivity(void)
{
    int has = t_count() > 0;
    gtk_widget_set_sensitive(ui.controls, !ui.busy);
    gtk_widget_set_sensitive(ui.btn_delete, has);
    gtk_widget_set_sensitive(ui.btn_search, has);
    gtk_widget_set_sensitive(ui.btn_reset,  has);
    for (int i = 0; i < BST_TRAV_COUNT; i++)
        gtk_widget_set_sensitive(ui.btn_trav[i], has && !(ui.kind == K_GEN && i == BST_IN));
}

static void update_info_labels(void)
{
    char *s;
    if (ui.kind == K_RB)
        s = g_strdup_printf(tr(S_TREE_STATS_RB), (unsigned long)t_count(),
                            (unsigned long)t_height(), (unsigned long)t_leaves(),
                            (unsigned long)rbt_black_height(&ui.rb));
    else
        s = g_strdup_printf(tr(S_TREE_STATS), (unsigned long)t_count(),
                            (unsigned long)t_height(), (unsigned long)t_leaves());
    gtk_label_set_text(GTK_LABEL(ui.lbl_stats), s);
    g_free(s);
    if (ui.has_cost) {
        s = g_strdup_printf(tr(S_LIST_COST), (unsigned long)ui.last_cost);
        gtk_label_set_text(GTK_LABEL(ui.lbl_cost), s);
        g_free(s);
    } else {
        gtk_label_set_text(GTK_LABEL(ui.lbl_cost), tr(S_LIST_NO_COST));
    }
}

static gboolean scroll_idle(gpointer data)
{
    (void)data;
    ui.scroll_pending = 0;
    if (!ui.has_cur) return G_SOURCE_REMOVE;
    for (size_t i = 0; i < ui.lay_n; i++) {
        if (ui.lay[i].key != ui.cur_key) continue;
        double x = node_x(ui.lay[i].x), y = node_y(ui.lay[i].depth);
        GtkAdjustment *ha = gtk_scrolled_window_get_hadjustment(GTK_SCROLLED_WINDOW(ui.scroll));
        GtkAdjustment *va = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(ui.scroll));
        gtk_adjustment_clamp_page(ha, x - 2 * DX, x + 2 * DX);
        gtk_adjustment_clamp_page(va, y - DY, y + DY);
        break;
    }
    return G_SOURCE_REMOVE;
}

static void refresh_view(void)
{
    rebuild_layout();
    size_t h = t_height();
    double w = 2 * MARGIN_X + ui.max_x * DX;
    double hh = 2 * MARGIN_Y + (h > 0 ? (double)(h - 1) * DY : 0);
    if (w < 480) w = 480;
    if (hh < 260) hh = 260;
    gtk_widget_set_size_request(ui.draw, (int)w, (int)hh);
    gtk_widget_queue_resize(ui.draw);
    gtk_widget_queue_draw(ui.draw);
    update_info_labels();
    update_sensitivity();
    if (ui.has_cur && !ui.scroll_pending) {
        ui.scroll_pending = 1;
        g_idle_add(scroll_idle, NULL);
    }
}

static void clear_highlight(void)
{
    ui.has_cur = 0;
    ui.seq_pos = 0;
    ui.seq_n = 0;
}

/* ---------- Dessin Cairo ---------- */

static void draw_text(cairo_t *cr, const char *text, double x, double y,
                      int size, int bold, const double *rgb)
{
    PangoLayout *lay = pango_cairo_create_layout(cr);
    char font[48];
    g_snprintf(font, sizeof font, "Sans %s%d", bold ? "Bold " : "", size);
    PangoFontDescription *fd = pango_font_description_from_string(font);
    pango_layout_set_font_description(lay, fd);
    pango_layout_set_text(lay, text, -1);
    int pw, ph;
    pango_layout_get_pixel_size(lay, &pw, &ph);
    TH_SET(cr, rgb);
    cairo_move_to(cr, x - pw / 2.0, y - ph / 2.0);
    pango_cairo_show_layout(cr, lay);
    pango_font_description_free(fd);
    g_object_unref(lay);
}

/* Cle visitee pendant l'animation ? */
static int is_visited(int key)
{
    for (size_t i = 0; i < ui.seq_pos && i < ui.seq_n; i++)
        if (ui.seq[i] == key) return 1;
    return 0;
}

static gboolean on_draw(GtkWidget *w, cairo_t *cr, gpointer data)
{
    (void)data;
    int W = gtk_widget_get_allocated_width(w);
    int H = gtk_widget_get_allocated_height(w);

    TH_SET(cr, TH_CANVAS);
    cairo_rectangle(cr, 0, 0, W, H);
    cairo_fill(cr);

    if (ui.lay_n == 0) {
        draw_text(cr, tr(S_TREE_EMPTY), W / 2.0, H / 2.0, 14, 1, TH_MUTED);
        return FALSE;
    }

    double cx1, cy1, cx2, cy2;
    cairo_clip_extents(cr, &cx1, &cy1, &cx2, &cy2);

    /* ---- liens parent -> enfant (sous les noeuds) ---- */
    cairo_set_line_width(cr, 2.0);
    for (size_t i = 0; i < ui.lay_n; i++) {
        int p = ui.lay[i].parent;
        if (p < 0) continue;
        double x1 = node_x(ui.lay[p].x), y1 = node_y(ui.lay[p].depth);
        double x2 = node_x(ui.lay[i].x), y2 = node_y(ui.lay[i].depth);
        if ((x1 < cx1 - DX && x2 < cx1 - DX) || (x1 > cx2 + DX && x2 > cx2 + DX)) continue;
        if ((y1 < cy1 - DY && y2 < cy1 - DY) || (y1 > cy2 + DY && y2 > cy2 + DY)) continue;
        int on_path = is_visited(ui.lay[i].key) && is_visited(ui.lay[p].key)
                      && ui.anim_trav == -1;
        if (on_path) TH_SET(cr, TH_ACCENT);
        else         TH_SET(cr, TH_LINE);
        cairo_move_to(cr, x1, y1);
        cairo_line_to(cr, x2, y2);
        cairo_stroke(cr);
    }

    /* ---- noeuds ---- */
    for (size_t i = 0; i < ui.lay_n; i++) {
        double x = node_x(ui.lay[i].x), y = node_y(ui.lay[i].depth);
        if (x < cx1 - RADIUS || x > cx2 + RADIUS || y < cy1 - RADIUS || y > cy2 + RADIUS)
            continue;

        int key = ui.lay[i].key;
        int cur = ui.has_cur && key == ui.cur_key;
        int vis = is_visited(key);
        const double *fill, *edge, *txt;

        if (cur && ui.cur_kind == 1) { fill = TH_OK_FILL;    edge = TH_OK_FILL;    txt = TH_OK_TEXT; }
        else if (cur)                { fill = TH_CUR_FILL;   edge = TH_CUR_FILL;   txt = TH_CUR_TEXT; }
        else if (vis)                { fill = TH_VISIT_FILL; edge = TH_VISIT_EDGE; txt = TH_NODE_TEXT; }
        else                         { fill = TH_NODE;       edge = TH_NODE_EDGE;  txt = TH_NODE_TEXT; }
        double ring = 2.0;
        if (ui.lay[i].color && !cur) {                           /* rouge-noir */
            const double *c = (ui.lay[i].color == 1) ? TH_RED_NODE : TH_BLACK_NODE;
            fill = c; txt = TH_WHITE;
            edge = vis ? TH_CUR_FILL : c;
            if (vis) ring = 4.0;
        }

        cairo_new_path(cr);                                      /* sinon cairo_arc relie au texte precedent */
        cairo_arc(cr, x, y, RADIUS, 0, 2 * G_PI);
        TH_SET(cr, fill);
        cairo_fill_preserve(cr);
        TH_SET(cr, edge);
        cairo_set_line_width(cr, ring);
        cairo_stroke(cr);

        char buf[32];
        g_snprintf(buf, sizeof buf, "%d", key);
        draw_text(cr, buf, x, y, 11, 1, txt);
    }
    return FALSE;
}

/* ---------- Animation (recherche et parcours) ---------- */

static void stop_anim(void)
{
    if (ui.anim_id != 0) {
        g_source_remove(ui.anim_id);
        ui.anim_id = 0;
    }
    g_free(ui.seq);
    ui.seq = NULL;
    ui.seq_n = ui.seq_pos = 0;
    ui.busy = 0;
}

static void finish_animation(void)
{
    char *txt = join_keys(ui.seq, ui.seq_n, ui.anim_trav < 0 ? "  \xE2\x86\x92  " : "   ");

    if (ui.anim_trav >= 0) {                                     /* parcours */
        gtk_label_set_text(GTK_LABEL(ui.lbl_seq), txt);
        status_fmt(1, tr(S_MSG_T_TRAV), tr(TRAV_NAMES[ui.anim_trav]));
        ui.has_cost = 1;
        ui.last_cost = ui.seq_n;
        ui.has_cur = 0;
    } else {                                                     /* recherche */
        ui.has_cost = 1;
        ui.last_cost = ui.seq_n;
        if (ui.search_found) {
            status_fmt(1, tr(S_MSG_T_FOUND), ui.search_key, txt);
            ui.cur_kind = 1;                                     /* vert */
        } else {
            status_fmt(2, tr(S_MSG_T_NOTFOUND), ui.search_key, txt);
        }
    }
    g_free(txt);

    /* On garde la sequence visible (chemin) : seulement l'animation s'arrete */
    int keep_n = (int)ui.seq_n;
    int *keep = ui.seq;
    ui.seq = NULL;                       /* stop_anim ne la liberera pas */
    stop_anim();
    ui.seq = keep;
    ui.seq_n = ui.seq_pos = (size_t)keep_n;
    if (ui.anim_trav >= 0) {             /* apres un parcours : plus de surbrillance */
        g_free(ui.seq);
        ui.seq = NULL;
        ui.seq_n = ui.seq_pos = 0;
    }
    refresh_view();
}

static gboolean anim_tick(gpointer data)
{
    (void)data;
    if (ui.seq == NULL) { ui.anim_id = 0; return G_SOURCE_REMOVE; }

    if (ui.seq_pos < ui.seq_n) {
        ui.seq_pos++;
        ui.has_cur = 1;
        ui.cur_key = ui.seq[ui.seq_pos - 1];
        ui.cur_kind = 0;
        refresh_view();
        return G_SOURCE_CONTINUE;
    }
    ui.anim_id = 0;
    finish_animation();
    return G_SOURCE_REMOVE;
}

static void start_animation(int *seq, size_t n, int trav_kind)
{
    stop_anim();
    ui.seq = seq;
    ui.seq_n = n;
    ui.seq_pos = 0;
    ui.anim_trav = trav_kind;
    ui.busy = 1;
    ui.has_cur = 0;
    gtk_label_set_text(GTK_LABEL(ui.lbl_seq), "");
    update_sensitivity();
    ui.anim_id = g_timeout_add(ANIM_MS, anim_tick, NULL);
    anim_tick(NULL);                                             /* 1er pas immediat */
}

/* ---------- Actions ---------- */

static void reset_state(void)
{
    stop_anim();
    clear_highlight();
    ui.has_cost = 0;
    gtk_label_set_text(GTK_LABEL(ui.lbl_seq), "");
}

static void update_kind_widgets(void)
{
    int need_parent = (ui.kind == K_GEN || ui.kind == K_BIN);
    gtk_widget_set_visible(ui.lbl_parent, need_parent);
    gtk_widget_set_visible(ui.entry_parent, need_parent);
    gtk_widget_set_visible(ui.lbl_side, ui.kind == K_BIN);
    gtk_widget_set_visible(ui.combo_side, ui.kind == K_BIN);
    gtk_widget_set_visible(ui.lbl_hint, need_parent);
    gtk_label_set_text(GTK_LABEL(ui.lbl_hint),
                       ui.kind == K_GEN ? tr(S_TREE_HINT_GEN) :
                       ui.kind == K_BIN ? tr(S_TREE_HINT_BIN) : "");
}

static void on_kind_changed(GtkComboBox *combo, gpointer data)
{
    (void)combo; (void)data;
    if (ui.updating) return;
    int k = gtk_combo_box_get_active(GTK_COMBO_BOX(ui.combo_kind));
    if (k < 0 || k >= K_COUNT || k == ui.kind) return;
    reset_state();
    ui.kind = k;
    update_kind_widgets();
    set_status(tr(S_MSG_T_READY), 0);
    ui.fresh = 1;
    refresh_view();
}

static void on_build(GtkWidget *w, gpointer data)
{
    (void)w; (void)data;
    gchar **tok = g_strsplit_set(gtk_entry_get_text(GTK_ENTRY(ui.entry_values)),
                                 " ,;\t\n", -1);
    int vals[GUI_MAX * 4];
    size_t n = 0;
    int pos = 0;

    for (int i = 0; tok[i] != NULL; i++) {
        if (tok[i][0] == '\0') continue;
        pos++;
        int v;
        if (!parse_int(tok[i], &v)) {
            status_fmt(2, tr(S_ERR_BAD_TOKEN), pos, tok[i]);
            g_strfreev(tok);
            return;
        }
        if (n >= GUI_MAX * 4) {
            status_fmt(2, tr(S_ERR_T_FULL), GUI_MAX);
            g_strfreev(tok);
            return;
        }
        vals[n++] = v;
    }
    g_strfreev(tok);
    if (n == 0) { set_status(tr(S_ERR_EMPTY), 2); return; }

    reset_state();
    t_clear();
    size_t dups = 0;
    int rc = BST_OK;

    if (ui.kind == K_GEN || ui.kind == K_BIN) {
        if (n > GUI_MAX) { status_fmt(2, tr(S_ERR_T_FULL), GUI_MAX); refresh_view(); return; }
        rc = (ui.kind == K_GEN) ? gtree_build_levels(&ui.gen, vals, n, GEN_FANOUT, &dups)
                                : btree_build_levels(&ui.bin, vals, n, &dups);
    } else {
        for (size_t i = 0; i < n && rc == BST_OK; i++) {
            if (t_count() >= GUI_MAX) {
                status_fmt(2, tr(S_ERR_T_FULL), GUI_MAX);
                refresh_view();
                return;
            }
            int r = (ui.kind == K_BST) ? bst_insert(&ui.bst, vals[i], NULL)
                                       : rbt_insert(&ui.rb, vals[i], NULL);
            if (r == BST_ERR_DUP) dups++;
            else if (r != BST_OK) rc = r;
        }
    }
    if (rc != BST_OK) {
        t_clear();
        set_status(tr(S_ERR_MEMORY), 2);
        refresh_view();
        return;
    }
    status_fmt(1, tr(S_MSG_T_BUILT), (unsigned long)t_count(), (unsigned long)dups);
    refresh_view();
}

static void on_random(GtkWidget *w, gpointer data)
{
    (void)w; (void)data;
    size_t n = (size_t)gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(ui.spin_rcount));
    int rc;
    reset_state();
    switch (ui.kind) {
    case K_GEN: rc = gtree_fill_random(&ui.gen, n, 0, 999); break;
    case K_BIN: rc = btree_fill_random(&ui.bin, n, 0, 999); break;
    case K_BST: rc = bst_fill_random(&ui.bst, n, 0, 999);   break;
    default:    rc = rbt_fill_random(&ui.rb, n, 0, 999);    break;
    }
    if (rc != BST_OK) set_status(tr(S_ERR_MEMORY), 2);
    else status_fmt(1, tr(S_MSG_T_BUILT), (unsigned long)t_count(), 0UL);
    refresh_view();
}

static void mark_new(int k, size_t cost)
{
    reset_state();
    ui.has_cur = 1;
    ui.cur_key = k;
    ui.cur_kind = 1;                                             /* vert */
    ui.has_cost = 1;
    ui.last_cost = cost;
}

static void on_insert(GtkWidget *w, gpointer data)
{
    (void)w; (void)data;
    int k, parent = 0;
    size_t cost = 0;
    if (!read_key(&k)) return;
    if (t_count() >= GUI_MAX) { status_fmt(2, tr(S_ERR_T_FULL), GUI_MAX); return; }

    int need_parent = (ui.kind == K_GEN || ui.kind == K_BIN) && t_count() > 0;
    if (need_parent && !parse_int(gtk_entry_get_text(GTK_ENTRY(ui.entry_parent)), &parent)) {
        set_status(tr(S_ERR_L_VALUE), 2);
        return;
    }

    int rc;
    switch (ui.kind) {
    case K_GEN: rc = gtree_add(&ui.gen, parent, k, &cost); break;
    case K_BIN: {
        int side = gtk_combo_box_get_active(GTK_COMBO_BOX(ui.combo_side)) == 1 ? BTREE_RIGHT : BTREE_LEFT;
        rc = btree_add(&ui.bin, parent, side, k, &cost);
        break;
    }
    case K_BST: rc = bst_insert(&ui.bst, k, &cost); break;
    default:    rc = rbt_insert(&ui.rb, k, &ui.rbinfo); cost = ui.rbinfo.cost; break;
    }
    if (rc == BST_ERR_DUP)     { status_fmt(2, tr(S_ERR_T_DUP), k); return; }
    if (rc == GTREE_ERR_PARENT) { status_fmt(2, tr(S_ERR_T_PARENT), parent); return; }
    if (rc == BTREE_ERR_SLOT)  { status_fmt(2, tr(S_ERR_T_SLOT), parent); return; }
    if (rc != BST_OK)          { set_status(tr(S_ERR_MEMORY), 2); return; }

    mark_new(k, cost);
    if (ui.kind == K_RB)
        status_fmt(1, tr(S_MSG_T_RB_INS), k, (unsigned long)ui.rbinfo.rotations,
                   (unsigned long)ui.rbinfo.recolors);
    else if (need_parent)
        status_fmt(1, tr(S_MSG_T_ADDED), k, parent);
    else if (ui.kind == K_GEN || ui.kind == K_BIN)
        status_fmt(1, tr(S_MSG_T_ADDED_ROOT), k);
    else
        status_fmt(1, tr(S_MSG_T_INSERTED), k);
    refresh_view();
}

static void on_delete(GtkWidget *w, gpointer data)
{
    (void)w; (void)data;
    int k, succ = 0, rc;
    size_t cost = 0, removed = 0;
    BstDelCase which = BST_DEL_LEAF;
    if (!read_key(&k)) return;

    switch (ui.kind) {
    case K_GEN: rc = gtree_delete(&ui.gen, k, &removed, &cost); break;
    case K_BIN: rc = btree_delete(&ui.bin, k, &removed, &cost); break;
    case K_BST: rc = bst_delete(&ui.bst, k, &which, &succ, &cost); break;
    default:    rc = rbt_delete(&ui.rb, k, &ui.rbinfo); cost = ui.rbinfo.cost; break;
    }
    if (rc == BST_ERR_EMPTY) { set_status(tr(S_ERR_T_EMPTY), 2); return; }

    reset_state();
    ui.has_cost = 1;
    ui.last_cost = cost;
    if (rc == BST_ERR_NOTFOUND) {
        status_fmt(2, tr(S_MSG_T_NOTFOUND), k, "-");
    } else if (ui.kind == K_GEN || ui.kind == K_BIN) {
        status_fmt(1, tr(S_MSG_T_DEL_SUB), k, (unsigned long)removed);
    } else if (ui.kind == K_RB) {
        status_fmt(1, tr(S_MSG_T_RB_DEL), k, (unsigned long)ui.rbinfo.rotations,
                   (unsigned long)ui.rbinfo.recolors);
    } else if (which == BST_DEL_LEAF) {
        status_fmt(1, tr(S_MSG_T_DEL_LEAF), k);
    } else if (which == BST_DEL_ONE_CHILD) {
        status_fmt(1, tr(S_MSG_T_DEL_ONE), k);
    } else {
        status_fmt(1, tr(S_MSG_T_DEL_TWO), k, succ);
    }
    refresh_view();
}

static void on_search(GtkWidget *w, gpointer data)
{
    (void)w; (void)data;
    int k;
    if (!read_key(&k)) return;
    if (t_count() == 0) { set_status(tr(S_ERR_T_EMPTY), 2); return; }

    size_t cap = t_count();
    int *path = (int *)g_malloc(cap * sizeof(int));
    size_t len = 0;
    int found;
    switch (ui.kind) {
    case K_GEN: found = gtree_search(&ui.gen, k, path, cap, &len); break;
    case K_BIN: found = btree_search(&ui.bin, k, path, cap, &len); break;
    case K_BST: found = bst_search(&ui.bst, k, path, cap, &len);   break;
    default:    found = rbt_search(&ui.rb, k, path, cap, &len);    break;
    }
    ui.search_found = found;
    ui.search_key = k;
    start_animation(path, len, -1);
}

static void on_traverse(GtkWidget *w, gpointer data)
{
    (void)w;
    int kind = GPOINTER_TO_INT(data);
    if (t_count() == 0) { set_status(tr(S_ERR_T_EMPTY), 2); return; }

    size_t cap = t_count();
    int *seq = (int *)g_malloc(cap * sizeof(int));
    long n;
    switch (ui.kind) {
    case K_GEN: n = gtree_traverse(&ui.gen, (BstTravKind)kind, seq, cap); break;
    case K_BIN: n = bst_traverse(&ui.bin, (BstTravKind)kind, seq, cap);   break;
    case K_BST: n = bst_traverse(&ui.bst, (BstTravKind)kind, seq, cap);   break;
    default:    n = rbt_traverse(&ui.rb, (BstTravKind)kind, seq, cap);    break;
    }
    if (n < 0) { g_free(seq); set_status(tr(S_ERR_MEMORY), 2); return; }
    start_animation(seq, (size_t)n, kind);
}

static void on_reset(GtkWidget *w, gpointer data)
{
    (void)w; (void)data;
    reset_state();
    t_clear();
    set_status(tr(S_MSG_T_RESET), 0);
    refresh_view();
}

/* ---------- Construction ---------- */

static GtkWidget *add_button(GtkWidget *box, const char *cls, GCallback cb, gpointer data)
{
    GtkWidget *b = make_button(cls);
    g_signal_connect(b, "clicked", cb, data);
    gtk_box_pack_start(GTK_BOX(box), b, FALSE, FALSE, 0);
    return b;
}

static GtkWidget *build_controls(void)
{
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_set_border_width(GTK_CONTAINER(box), 16);
    add_class(box, "panel");
    ui.controls = box;

    /* ---- Type d'arbre ---- */
    ui.lbl_kind = make_label("field-label");
    ui.combo_kind = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(ui.combo_kind), "-");
    gtk_combo_box_set_active(GTK_COMBO_BOX(ui.combo_kind), 0);
    g_signal_connect(ui.combo_kind, "changed", G_CALLBACK(on_kind_changed), NULL);
    pack_field(box, ui.lbl_kind, ui.combo_kind);
    gtk_box_pack_start(GTK_BOX(box), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 8);

    /* ---- Construction ---- */
    ui.sec_build = make_label("section-title");
    gtk_box_pack_start(GTK_BOX(box), ui.sec_build, FALSE, FALSE, 0);

    ui.lbl_values = make_label("field-label");
    ui.entry_values = gtk_entry_new();
    g_signal_connect(ui.entry_values, "activate", G_CALLBACK(on_build), NULL);
    pack_field(box, ui.lbl_values, ui.entry_values);
    ui.lbl_hint = make_label("muted");
    gtk_label_set_line_wrap(GTK_LABEL(ui.lbl_hint), TRUE);
    gtk_box_pack_start(GTK_BOX(box), ui.lbl_hint, FALSE, FALSE, 0);
    ui.btn_build = add_button(box, "btn-primary", G_CALLBACK(on_build), NULL);

    ui.lbl_rcount = make_label("field-label");
    ui.spin_rcount = gtk_spin_button_new_with_range(0, GUI_MAX, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(ui.spin_rcount), 8);
    gtk_spin_button_set_numeric(GTK_SPIN_BUTTON(ui.spin_rcount), TRUE);
    pack_field(box, ui.lbl_rcount, ui.spin_rcount);
    ui.btn_random = add_button(box, "btn-secondary", G_CALLBACK(on_random), NULL);

    gtk_box_pack_start(GTK_BOX(box), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 8);

    /* ---- Operations ---- */
    ui.sec_ops = make_label("section-title");
    gtk_box_pack_start(GTK_BOX(box), ui.sec_ops, FALSE, FALSE, 0);

    ui.lbl_key = make_label("field-label");
    ui.entry_key = gtk_entry_new();
    g_signal_connect(ui.entry_key, "activate", G_CALLBACK(on_insert), NULL);
    pack_field(box, ui.lbl_key, ui.entry_key);

    ui.lbl_parent = make_label("field-label");
    ui.entry_parent = gtk_entry_new();
    g_signal_connect(ui.entry_parent, "activate", G_CALLBACK(on_insert), NULL);
    pack_field(box, ui.lbl_parent, ui.entry_parent);
    ui.lbl_side = make_label("field-label");
    ui.combo_side = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(ui.combo_side), "-");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(ui.combo_side), "-");
    gtk_combo_box_set_active(GTK_COMBO_BOX(ui.combo_side), 0);
    pack_field(box, ui.lbl_side, ui.combo_side);
    GtkWidget *extra[] = { ui.lbl_parent, ui.entry_parent, ui.lbl_side, ui.combo_side, ui.lbl_hint };
    for (size_t i = 0; i < sizeof extra / sizeof *extra; i++)
        gtk_widget_set_no_show_all(extra[i], TRUE);

    ui.btn_insert = add_button(box, "btn-secondary", G_CALLBACK(on_insert), NULL);
    ui.btn_delete = add_button(box, "btn-secondary", G_CALLBACK(on_delete), NULL);
    ui.btn_search = add_button(box, "btn-primary",   G_CALLBACK(on_search), NULL);

    gtk_box_pack_start(GTK_BOX(box), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 8);

    /* ---- Parcours ---- */
    ui.sec_trav = make_label("section-title");
    gtk_box_pack_start(GTK_BOX(box), ui.sec_trav, FALSE, FALSE, 0);
    for (int i = 0; i < BST_TRAV_COUNT; i++)
        ui.btn_trav[i] = add_button(box, "btn-secondary", G_CALLBACK(on_traverse), GINT_TO_POINTER(i));

    ui.btn_reset = add_button(box, "btn-secondary", G_CALLBACK(on_reset), NULL);
    gtk_widget_set_margin_top(ui.btn_reset, 8);
    return box;
}

GtkWidget *gui_tree_build(void)
{
    memset(&ui, 0, sizeof ui);
    gtree_init(&ui.gen);
    bst_init(&ui.bin);
    bst_init(&ui.bst);
    rbt_init(&ui.rb);
    ui.kind = K_BST;
    ui.anim_trav = -1;
    ui.fresh = 1;
    srand((unsigned)time(NULL) + 17u);

    ui.root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(ui.root), 18);

    ui.title = make_label("page-title");
    gtk_box_pack_start(GTK_BOX(ui.root), ui.title, FALSE, FALSE, 0);

    GtkWidget *body = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 16);
    gtk_box_pack_start(GTK_BOX(ui.root), body, TRUE, TRUE, 0);

    GtkWidget *left = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(left),
                                   GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(left, 330, -1);
    gtk_container_add(GTK_CONTAINER(left), build_controls());
    gtk_box_pack_start(GTK_BOX(body), left, FALSE, FALSE, 0);

    GtkWidget *right = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    add_class(right, "panel");
    gtk_container_set_border_width(GTK_CONTAINER(right), 16);
    gtk_box_pack_start(GTK_BOX(body), right, TRUE, TRUE, 0);

    GtkWidget *info = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 24);
    ui.lbl_stats = make_label("section-title");
    ui.lbl_cost  = make_label("muted");
    gtk_box_pack_start(GTK_BOX(info), ui.lbl_stats, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(info), ui.lbl_cost, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(right), info, FALSE, FALSE, 0);

    ui.scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(ui.scroll),
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    ui.draw = gtk_drawing_area_new();
    gtk_widget_set_size_request(ui.draw, 480, 260);
    g_signal_connect(ui.draw, "draw", G_CALLBACK(on_draw), NULL);
    gtk_container_add(GTK_CONTAINER(ui.scroll), ui.draw);
    gtk_box_pack_start(GTK_BOX(right), ui.scroll, TRUE, TRUE, 0);

    ui.lbl_seq = make_label("array-view");
    gtk_label_set_line_wrap(GTK_LABEL(ui.lbl_seq), TRUE);
    gtk_label_set_selectable(GTK_LABEL(ui.lbl_seq), TRUE);
    gtk_box_pack_start(GTK_BOX(right), ui.lbl_seq, FALSE, FALSE, 0);

    ui.status = make_label("status");
    gtk_label_set_line_wrap(GTK_LABEL(ui.status), TRUE);
    gtk_box_pack_start(GTK_BOX(ui.root), ui.status, FALSE, FALSE, 0);

    update_kind_widgets();
    update_sensitivity();
    return ui.root;
}

void gui_tree_refresh_texts(void)
{
    if (ui.root == NULL)
        return;

    gtk_label_set_text(GTK_LABEL(ui.title), tr(S_CARD_TREES));
    ui.updating = 1;
    gtk_label_set_text(GTK_LABEL(ui.lbl_kind), tr(S_TREE_KIND));
    gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(ui.combo_kind));
    for (int i = 0; i < K_COUNT; i++)
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(ui.combo_kind), tr(KIND_NAMES[i]));
    gtk_combo_box_set_active(GTK_COMBO_BOX(ui.combo_kind), ui.kind);
    int side = gtk_combo_box_get_active(GTK_COMBO_BOX(ui.combo_side));
    gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(ui.combo_side));
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(ui.combo_side), tr(S_TREE_LEFT));
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(ui.combo_side), tr(S_TREE_RIGHT));
    gtk_combo_box_set_active(GTK_COMBO_BOX(ui.combo_side), side == 1 ? 1 : 0);
    ui.updating = 0;
    gtk_label_set_text(GTK_LABEL(ui.lbl_parent), tr(S_TREE_PARENT));
    gtk_label_set_text(GTK_LABEL(ui.lbl_side), tr(S_TREE_SIDE));
    update_kind_widgets();
    gtk_label_set_text(GTK_LABEL(ui.sec_build), tr(S_TREE_BUILD_SEC));
    gtk_label_set_text(GTK_LABEL(ui.lbl_values), tr(S_LIST_VALUES));
    gtk_button_set_label(GTK_BUTTON(ui.btn_build), tr(S_TREE_BUILD));
    gtk_label_set_text(GTK_LABEL(ui.lbl_rcount), tr(S_LIST_RANDOM_COUNT));
    gtk_button_set_label(GTK_BUTTON(ui.btn_random), tr(S_LIST_RANDOM));

    gtk_label_set_text(GTK_LABEL(ui.sec_ops), tr(S_LIST_OPS));
    gtk_label_set_text(GTK_LABEL(ui.lbl_key), tr(S_LIST_VALUE));
    gtk_button_set_label(GTK_BUTTON(ui.btn_insert), tr(S_TREE_INSERT));
    gtk_button_set_label(GTK_BUTTON(ui.btn_delete), tr(S_TREE_DELETE));
    gtk_button_set_label(GTK_BUTTON(ui.btn_search), tr(S_TREE_SEARCH));

    gtk_label_set_text(GTK_LABEL(ui.sec_trav), tr(S_TREE_TRAV_SEC));
    for (int i = 0; i < BST_TRAV_COUNT; i++)
        gtk_button_set_label(GTK_BUTTON(ui.btn_trav[i]), tr(TRAV_NAMES[i]));
    gtk_button_set_label(GTK_BUTTON(ui.btn_reset), tr(S_TREE_RESET));

    if (ui.fresh)
        gtk_label_set_text(GTK_LABEL(ui.status), tr(S_MSG_T_READY));
    update_info_labels();
    gtk_widget_queue_draw(ui.draw);
}

void gui_tree_cleanup(void)
{
    stop_anim();
    gtree_clear(&ui.gen);
    bst_clear(&ui.bin);
    bst_clear(&ui.bst);
    rbt_clear(&ui.rb);
    g_free(ui.lay);
    ui.lay = NULL;
}
