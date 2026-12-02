/* ============================================================
 *  gui_list.c - Page "Listes chainees"
 *
 *  - Type : simple / double / circulaire (+ pointeur de queue)
 *  - Creer (valeurs saisies ou aleatoires), inserer (debut, fin,
 *    position), supprimer (valeur, position), rechercher, parcourir
 *    (dans les deux sens pour la liste double), vider
 *  - Dessin Cairo des noeuds et des fleches ; la liste circulaire
 *    montre la fleche de retour vers la tete
 *  - Affiche le nombre d'elements et le cout (noeuds parcourus)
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
#include "gui_list.h"
#include "lang.h"
#include "list.h"
#include "theme.h"

#define GUI_MAX      300        /* nombre max d'elements (dessin lisible) */
#define BOX_W        60.0
#define BOX_H        44.0
#define GAP          52.0
#define MARGIN_X     96.0
#define TOP_Y        72.0
#define DRAW_H       230
#define ANIM_MS      450

#define NODE_X(i)    (MARGIN_X + (double)(i) * (BOX_W + GAP))

/* Algorithmes proposes pour les listes (pas de Shell : acces direct necessaire) */
#define LIST_ALGO_N 5
static const SortAlgo LIST_ALGOS[LIST_ALGO_N] = { ALGO_SELECTION, ALGO_INSERTION, ALGO_BUBBLE, ALGO_MERGE, ALGO_QUICK };
static const StrId LIST_ALGO_NAMES[LIST_ALGO_N] = { S_ALGO_SELECTION, S_ALGO_INSERTION, S_ALGO_BUBBLE, S_ALGO_MERGE, S_ALGO_QUICK };
static const StrId ORDER_NAMES[2] = { S_ORDER_ASC, S_ORDER_DESC };

static const StrId TYPE_NAMES[LIST_TYPE_COUNT] = { S_LIST_SIMPLE, S_LIST_DOUBLE, S_LIST_CIRC };

typedef struct {
    GtkWidget *root, *title, *controls, *scroll, *draw, *status;
    GtkWidget *lbl_count, *lbl_cost, *lbl_seq;

    GtkWidget *lbl_type, *combo_type, *check_tail;
    GtkWidget *sec_create, *lbl_values, *entry_values, *btn_create,
              *lbl_rcount, *spin_rcount, *btn_random;
    GtkWidget *sec_ops, *lbl_value, *entry_value, *lbl_pos, *spin_pos,
              *btn_ins_head, *btn_ins_tail, *btn_ins_pos,
              *btn_del_val, *btn_del_pos, *btn_search,
              *btn_fwd, *btn_bwd, *btn_clear;
    GtkWidget *sec_sort, *lbl_algo, *combo_algo, *lbl_order, *combo_order, *btn_sort;

    List   list;
    int    hl_index;          /* noeud mis en evidence (-1 = aucun) */
    int    hl_kind;           /* 0 = cyan (recherche/parcours), 1 = vert (insertion) */
    int    loop_hl;           /* 1 = fleche de retour (circulaire) en evidence */
    int    has_cost;
    size_t last_cost;

    int    busy;              /* animation de parcours en cours */
    int    updating;          /* 1 pendant le rafraichissement des textes */
    int    fresh;             /* aucun message d'operation encore affiche */
    int    scroll_pending;
    guint  anim_id;
    int   *trav;              /* valeurs du parcours en cours */
    size_t trav_n, trav_pos;
    int    trav_back;
} ListUI;

static ListUI ui;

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

static int combo_active(GtkWidget *combo)
{
    int i = gtk_combo_box_get_active(GTK_COMBO_BOX(combo));
    return i < 0 ? 0 : i;
}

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
    ui.fresh = 0;
}

/* Message formate (la chaine de format vient de tr()) */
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

/* Lit un entier dans un champ texte. Renvoie 1 si valide. */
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

static int read_value(int *v)
{
    if (!parse_int(gtk_entry_get_text(GTK_ENTRY(ui.entry_value)), v)) {
        set_status(tr(S_ERR_L_VALUE), 2);
        return 0;
    }
    return 1;
}

static int read_position(size_t *pos)
{
    *pos = (size_t)gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(ui.spin_pos));
    return 1;
}

/* ---------- Affichage ---------- */

static void update_sensitivity(void)
{
    int has = ui.list.count > 0;
    int is_double = ui.list.type == LIST_DOUBLE;

    gtk_widget_set_sensitive(ui.controls, !ui.busy);
    gtk_widget_set_sensitive(ui.check_tail, ui.list.type == LIST_SIMPLE);
    gtk_widget_set_sensitive(ui.btn_del_val, has);
    gtk_widget_set_sensitive(ui.btn_del_pos, has);
    gtk_widget_set_sensitive(ui.btn_search,  has);
    gtk_widget_set_sensitive(ui.btn_fwd,     has);
    gtk_widget_set_sensitive(ui.btn_bwd,     has && is_double);
    gtk_widget_set_sensitive(ui.btn_clear,   has);
    gtk_widget_set_sensitive(ui.btn_sort,    ui.list.count > 1);
}

static void update_info_labels(void)
{
    char *s = g_strdup_printf(tr(S_LIST_COUNT), (unsigned long)ui.list.count);
    gtk_label_set_text(GTK_LABEL(ui.lbl_count), s);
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
    if (ui.hl_index >= 0) {
        GtkAdjustment *adj = gtk_scrolled_window_get_hadjustment(GTK_SCROLLED_WINDOW(ui.scroll));
        double x = NODE_X(ui.hl_index);
        gtk_adjustment_clamp_page(adj, x - GAP, x + BOX_W + GAP);
    }
    return G_SOURCE_REMOVE;
}

/* Redessine la liste (et ajuste la largeur de la zone de dessin) */
static void refresh_view(void)
{
    double w = 2 * MARGIN_X + (double)ui.list.count * (BOX_W + GAP);
    if (w < 480) w = 480;
    gtk_widget_set_size_request(ui.draw, (int)w, DRAW_H);
    gtk_widget_queue_resize(ui.draw);
    gtk_widget_queue_draw(ui.draw);
    update_info_labels();
    update_sensitivity();
    if (ui.hl_index >= 0 && !ui.scroll_pending) {
        ui.scroll_pending = 1;
        g_idle_add(scroll_idle, NULL);
    }
}

static void clear_highlight(void)
{
    ui.hl_index = -1;
    ui.loop_hl = 0;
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
    cairo_move_to(cr, x - pw / 2.0, y - ph / 2.0);     /* centre en (x, y) */
    pango_cairo_show_layout(cr, lay);
    pango_font_description_free(fd);
    g_object_unref(lay);
}

static void round_rect(cairo_t *cr, double x, double y, double w, double h, double r)
{
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r,     r, -G_PI / 2, 0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0, G_PI / 2);
    cairo_arc(cr, x + r,     y + h - r, r, G_PI / 2, G_PI);
    cairo_arc(cr, x + r,     y + r,     r, G_PI, 3 * G_PI / 2);
    cairo_close_path(cr);
}

/* Fleche horizontale de x1 vers x2 a la hauteur y */
static void h_arrow(cairo_t *cr, double x1, double x2, double y)
{
    double dir = x2 >= x1 ? 1.0 : -1.0;
    cairo_move_to(cr, x1, y);
    cairo_line_to(cr, x2 - dir * 5, y);
    cairo_stroke(cr);
    cairo_move_to(cr, x2, y);
    cairo_line_to(cr, x2 - dir * 9, y - 5);
    cairo_line_to(cr, x2 - dir * 9, y + 5);
    cairo_close_path(cr);
    cairo_fill(cr);
}

static gboolean on_draw(GtkWidget *w, cairo_t *cr, gpointer data)
{
    (void)data;
    int W = gtk_widget_get_allocated_width(w);
    int H = gtk_widget_get_allocated_height(w);
    size_t n = ui.list.count;

    TH_SET(cr, TH_CANVAS);
    cairo_rectangle(cr, 0, 0, W, H);
    cairo_fill(cr);

    if (n == 0) {
        draw_text(cr, tr(S_LIST_EMPTY), W / 2.0, H / 2.0, 14, 1, TH_MUTED);
        return FALSE;
    }

    double cx1, cy1, cx2, cy2;
    cairo_clip_extents(cr, &cx1, &cy1, &cx2, &cy2);             /* zone visible */
    cairo_set_line_width(cr, 2.0);

    int circ = ui.list.type == LIST_CIRCULAR;
    int dbl  = ui.list.type == LIST_DOUBLE;
    double mid_y = TOP_Y + BOX_H / 2.0;

    for (size_t i = 0; i < n; i++) {
        double x = NODE_X(i);
        if (x + BOX_W + GAP < cx1 || x - GAP > cx2)
            continue;                                            /* hors ecran */

        int hl = ((int)i == ui.hl_index);

        /* ---- fleches vers le suivant (et le precedent) ---- */
        TH_SET(cr, TH_ARROW);
        if (i + 1 < n) {
            if (dbl) {
                h_arrow(cr, x + BOX_W, x + BOX_W + GAP, TOP_Y + BOX_H * 0.32);
                h_arrow(cr, x + BOX_W + GAP, x + BOX_W, TOP_Y + BOX_H * 0.70);
            } else {
                h_arrow(cr, x + BOX_W, x + BOX_W + GAP, mid_y);
            }
        } else if (!circ) {                                      /* derniere : vers NULL */
            double yy = dbl ? TOP_Y + BOX_H * 0.32 : mid_y;
            h_arrow(cr, x + BOX_W, x + BOX_W + GAP - 12, yy);
            draw_text(cr, "NULL", x + BOX_W + GAP + 12, yy, 10, 1, TH_MUTED);
        }
        if (dbl && i == 0) {                                     /* prev de la tete : NULL */
            double yy = TOP_Y + BOX_H * 0.70;
            TH_SET(cr, TH_ARROW);
            h_arrow(cr, x, x - GAP + 12, yy);
            draw_text(cr, "NULL", x - GAP - 4, yy, 10, 1, TH_MUTED);
        }

        /* ---- le noeud ---- */
        round_rect(cr, x, TOP_Y, BOX_W, BOX_H, 9);
        if (hl) {
            if (ui.hl_kind == 1) TH_SET(cr, TH_OK_FILL);
            else                 TH_SET(cr, TH_CUR_FILL);
        } else {
            TH_SET(cr, TH_NODE);
        }
        cairo_fill_preserve(cr);
        TH_SET(cr, TH_NODE_EDGE);
        cairo_stroke(cr);

    }

    /* valeurs : lues une fois dans un tableau, parcours borne (circulaire sur) */
    {
        size_t want = n;
        int *vals = (int *)malloc(want * sizeof(int));
        if (vals != NULL) {
            size_t got = list_to_array(&ui.list, vals, want, 0);
            for (size_t i = 0; i < got; i++) {
                double x = NODE_X(i);
                if (x + BOX_W + GAP < cx1 || x - GAP > cx2)
                    continue;
                int hl = ((int)i == ui.hl_index);
                char buf[32], idx[16];
                g_snprintf(buf, sizeof buf, "%d", vals[i]);
                g_snprintf(idx, sizeof idx, "%lu", (unsigned long)i);
                if (hl) draw_text(cr, buf, x + BOX_W / 2, mid_y + 3, 13, 1,
                                  ui.hl_kind == 1 ? TH_OK_TEXT : TH_CUR_TEXT);
                else    draw_text(cr, buf, x + BOX_W / 2, mid_y + 3, 13, 1, TH_NODE_TEXT);
                draw_text(cr, idx, x + 9, TOP_Y + 8, 7, 0, TH_MUTED);           /* indice */

                /* etiquettes tete / queue au-dessus du noeud */
                int is_head = (i == 0);
                int is_tail = (i == n - 1) && ui.list.use_tail;
                if (is_head || is_tail) {
                    char *lab;
                    if (is_head && is_tail)     lab = g_strdup_printf("%s / %s", tr(S_LIST_HEAD), tr(S_LIST_TAIL));
                    else if (is_head)                lab = g_strdup(tr(S_LIST_HEAD));
                    else                             lab = g_strdup(tr(S_LIST_TAIL));
                    draw_text(cr, lab, x + BOX_W / 2, TOP_Y - 28, 10, 1, TH_ACCENT);
                    g_free(lab);
                    TH_SET(cr, TH_ACCENT);
                    cairo_move_to(cr, x + BOX_W / 2, TOP_Y - 17);
                    cairo_line_to(cr, x + BOX_W / 2 - 5, TOP_Y - 24 + 4);
                    cairo_line_to(cr, x + BOX_W / 2 + 5, TOP_Y - 24 + 4);
                    cairo_close_path(cr);
                    cairo_fill(cr);
                }
            }
            free(vals);
        }
    }

    /* ---- fleche de retour (liste circulaire) ---- */
    if (circ) {
        double xh = NODE_X(0) + BOX_W / 2;
        double xl = NODE_X(n - 1) + BOX_W / 2;
        double y0 = TOP_Y + BOX_H;
        double depth = 62;
        double sx = xl, ex = xh;
        if (n == 1) { sx = xl + 14; ex = xh - 14; }
        if (ui.loop_hl) TH_SET(cr, TH_LOOP_HL);
        else            TH_SET(cr, TH_ACCENT);
        cairo_set_line_width(cr, 2.0);
        double dash[2] = { 6, 4 };
        cairo_set_dash(cr, dash, 2, 0);
        cairo_move_to(cr, sx, y0);
        cairo_curve_to(cr, sx, y0 + depth, ex, y0 + depth, ex, y0 + 6);
        cairo_stroke(cr);
        cairo_set_dash(cr, NULL, 0, 0);
        cairo_move_to(cr, ex, y0);                                  /* pointe vers le haut */
        cairo_line_to(cr, ex - 5, y0 + 10);
        cairo_line_to(cr, ex + 5, y0 + 10);
        cairo_close_path(cr);
        cairo_fill(cr);

        double lx = (xh + xl) / 2;
        if (lx < cx1 + 110) lx = cx1 + 110;                         /* texte toujours visible */
        if (lx > cx2 - 110) lx = cx2 - 110;
        if (n == 1) lx = xl;
        draw_text(cr, tr(S_LIST_LOOP), lx, y0 + depth * 0.75 + 12, 10, 1,
                  ui.loop_hl ? TH_LOOP_HL : TH_ACCENT);
    }
    return FALSE;
}

/* ---------- Animation du parcours ---------- */

static void stop_anim(void)
{
    if (ui.anim_id != 0) {
        g_source_remove(ui.anim_id);
        ui.anim_id = 0;
    }
    g_free(ui.trav);
    ui.trav = NULL;
    ui.trav_n = ui.trav_pos = 0;
    ui.busy = 0;
}

static void finish_traversal(void)
{
    int circ = ui.list.type == LIST_CIRCULAR;
    size_t n = ui.trav_n;

    /* Texte du parcours : 1 -> 2 -> 3 (retour a la tete si circulaire) */
    GString *gs = g_string_new("");
    for (size_t i = 0; i < n; i++) {
        if (i > 0) g_string_append(gs, ui.trav_back ? "  \xE2\x86\x90  " : "  \xE2\x86\x92  ");
        g_string_append_printf(gs, "%d", ui.trav[i]);
    }
    if (circ && n > 0)
        g_string_append_printf(gs, "  \xE2\x86\x92  (%d)  \xE2\x86\xBA", ui.trav[0]);   /* retour */
    gtk_label_set_text(GTK_LABEL(ui.lbl_seq), gs->str);
    g_string_free(gs, TRUE);

    ui.has_cost = 1;
    ui.last_cost = n;
    status_fmt(1, circ ? tr(S_MSG_L_TRAVERSED_CIRC) : tr(S_MSG_L_TRAVERSED), (unsigned long)n);

    stop_anim();                       /* libere trav, busy = 0 */
    clear_highlight();
    refresh_view();
}

static gboolean anim_tick(gpointer data)
{
    (void)data;
    if (ui.trav == NULL) { ui.anim_id = 0; return G_SOURCE_REMOVE; }

    if (ui.trav_pos < ui.trav_n) {
        size_t p = ui.trav_pos++;
        ui.hl_kind = 0;
        ui.loop_hl = 0;
        ui.hl_index = ui.trav_back ? (int)(ui.list.count - 1 - p) : (int)p;
        refresh_view();
        return G_SOURCE_CONTINUE;
    }
    if (ui.list.type == LIST_CIRCULAR && ui.trav_pos == ui.trav_n) {
        ui.trav_pos++;                 /* etape finale : on montre le retour a la tete */
        ui.hl_index = 0;
        ui.hl_kind = 0;
        ui.loop_hl = 1;
        refresh_view();
        return G_SOURCE_CONTINUE;
    }
    ui.anim_id = 0;                    /* la source se supprime en retournant REMOVE */
    finish_traversal();
    return G_SOURCE_REMOVE;
}

static void start_traversal(int backward)
{
    size_t n = ui.list.count;
    if (n == 0) { set_status(tr(S_ERR_L_EMPTY), 2); return; }

    stop_anim();
    ui.trav = (int *)g_malloc(n * sizeof(int));
    ui.trav_n = list_to_array(&ui.list, ui.trav, n, backward);
    ui.trav_pos = 0;
    ui.trav_back = backward;
    ui.busy = 1;
    gtk_label_set_text(GTK_LABEL(ui.lbl_seq), "");
    update_sensitivity();
    ui.anim_id = g_timeout_add(ANIM_MS, anim_tick, NULL);
    anim_tick(NULL);                   /* 1er pas immediat */
}

/* ---------- Actions ---------- */

static void on_type_changed(GtkComboBox *combo, gpointer data)
{
    (void)combo; (void)data;
    if (ui.updating) return;
    stop_anim();
    int type = combo_active(ui.combo_type);
    int tail = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(ui.check_tail));
    list_reset_type(&ui.list, (ListType)type, tail);
    clear_highlight();
    ui.has_cost = 0;
    gtk_label_set_text(GTK_LABEL(ui.lbl_seq), "");
    set_status(tr(S_MSG_L_TYPE), 0);
    refresh_view();
}

static void on_tail_toggled(GtkToggleButton *b, gpointer data)
{
    (void)data;
    if (ui.updating) return;
    list_set_use_tail(&ui.list, gtk_toggle_button_get_active(b));
    refresh_view();
}

static void on_create(GtkWidget *w, gpointer data)
{
    (void)w; (void)data;
    const char *text = gtk_entry_get_text(GTK_ENTRY(ui.entry_values));
    gchar **tok = g_strsplit_set(text, " ,;\t\n", -1);
    int vals[GUI_MAX];
    size_t n = 0;
    int pos = 0;

    for (int i = 0; tok[i] != NULL; i++) {
        if (tok[i][0] == '\0') continue;                         /* separateurs repetes */
        pos++;
        int v;
        if (!parse_int(tok[i], &v)) {
            status_fmt(2, tr(S_ERR_BAD_TOKEN), pos, tok[i]);
            g_strfreev(tok);
            return;
        }
        if (n >= GUI_MAX) {
            status_fmt(2, tr(S_ERR_L_FULL), GUI_MAX);
            g_strfreev(tok);
            return;
        }
        vals[n++] = v;
    }
    g_strfreev(tok);

    if (n == 0) { set_status(tr(S_ERR_EMPTY), 2); return; }

    stop_anim();
    list_clear(&ui.list);
    for (size_t i = 0; i < n; i++) {
        if (list_insert_tail(&ui.list, vals[i], NULL) != LIST_OK) {
            list_clear(&ui.list);
            set_status(tr(S_ERR_MEMORY), 2);
            refresh_view();
            return;
        }
    }
    clear_highlight();
    ui.has_cost = 0;
    gtk_label_set_text(GTK_LABEL(ui.lbl_seq), "");
    status_fmt(1, tr(S_MSG_L_CREATED), (unsigned long)n);
    refresh_view();
}

static void on_random(GtkWidget *w, gpointer data)
{
    (void)w; (void)data;
    int n = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(ui.spin_rcount));
    stop_anim();
    if (list_fill_random(&ui.list, (size_t)n, 0, 99) != LIST_OK) {
        set_status(tr(S_ERR_MEMORY), 2);
        refresh_view();
        return;
    }
    clear_highlight();
    ui.has_cost = 0;
    gtk_label_set_text(GTK_LABEL(ui.lbl_seq), "");
    status_fmt(1, tr(S_MSG_L_CREATED), (unsigned long)ui.list.count);
    refresh_view();
}

/* kind : 0 = debut, 1 = fin, 2 = position */
static void do_insert(int kind)
{
    int v;
    size_t pos = 0, cost = 0;
    if (!read_value(&v)) return;
    if (ui.list.count >= GUI_MAX) { status_fmt(2, tr(S_ERR_L_FULL), GUI_MAX); return; }

    if (kind == 2) {
        read_position(&pos);
        if (pos > ui.list.count) {
            status_fmt(2, tr(S_ERR_L_POS), (unsigned long)ui.list.count);
            return;
        }
    } else {
        pos = (kind == 0) ? 0 : ui.list.count;
    }

    int rc = list_insert_at(&ui.list, pos, v, &cost);
    if (rc != LIST_OK) {
        set_status(rc == LIST_ERR_POS ? tr(S_ERR_L_VALUE) : tr(S_ERR_MEMORY), 2);
        return;
    }
    stop_anim();
    ui.hl_index = (int)pos;
    ui.hl_kind = 1;
    ui.loop_hl = 0;
    ui.has_cost = 1;
    ui.last_cost = cost;
    gtk_label_set_text(GTK_LABEL(ui.lbl_seq), "");
    status_fmt(1, tr(S_MSG_L_INSERTED), v, (unsigned long)pos);
    refresh_view();
}

static void on_ins_head(GtkWidget *w, gpointer d) { (void)w; (void)d; do_insert(0); }
static void on_ins_tail(GtkWidget *w, gpointer d) { (void)w; (void)d; do_insert(1); }
static void on_ins_pos (GtkWidget *w, gpointer d) { (void)w; (void)d; do_insert(2); }

static void on_del_val(GtkWidget *w, gpointer d)
{
    (void)w; (void)d;
    int v;
    size_t pos = 0, cost = 0;
    if (!read_value(&v)) return;

    int rc = list_delete_value(&ui.list, v, &pos, &cost);
    if (rc == LIST_ERR_EMPTY)    { set_status(tr(S_ERR_L_EMPTY), 2); return; }
    ui.has_cost = 1;
    ui.last_cost = cost;
    if (rc == LIST_ERR_NOTFOUND) {
        clear_highlight();
        status_fmt(2, tr(S_MSG_L_NOTFOUND), v);
        refresh_view();
        return;
    }
    clear_highlight();
    gtk_label_set_text(GTK_LABEL(ui.lbl_seq), "");
    status_fmt(1, tr(S_MSG_L_DELETED), v, (unsigned long)pos);
    refresh_view();
}

static void on_del_pos(GtkWidget *w, gpointer d)
{
    (void)w; (void)d;
    size_t pos, cost = 0;
    read_position(&pos);
    if (ui.list.count == 0) { set_status(tr(S_ERR_L_EMPTY), 2); return; }
    if (pos >= ui.list.count) {
        status_fmt(2, tr(S_ERR_L_POS), (unsigned long)(ui.list.count - 1));
        return;
    }
    /* valeur supprimee, pour le message */
    int *vals = (int *)g_malloc(ui.list.count * sizeof(int));
    list_to_array(&ui.list, vals, ui.list.count, 0);
    int v = vals[pos];
    g_free(vals);

    int rc = list_delete_at(&ui.list, pos, &cost);
    if (rc != LIST_OK) { set_status(tr(S_ERR_L_POS), 2); return; }
    clear_highlight();
    ui.has_cost = 1;
    ui.last_cost = cost;
    gtk_label_set_text(GTK_LABEL(ui.lbl_seq), "");
    status_fmt(1, tr(S_MSG_L_DELETED), v, (unsigned long)pos);
    refresh_view();
}

static void on_search(GtkWidget *w, gpointer d)
{
    (void)w; (void)d;
    int v;
    size_t cost = 0;
    if (!read_value(&v)) return;
    if (ui.list.count == 0) { set_status(tr(S_ERR_L_EMPTY), 2); return; }

    long p = list_search(&ui.list, v, &cost);
    ui.has_cost = 1;
    ui.last_cost = cost;
    ui.loop_hl = 0;
    if (p < 0) {
        clear_highlight();
        status_fmt(2, tr(S_MSG_L_NOTFOUND), v);
    } else {
        ui.hl_index = (int)p;
        ui.hl_kind = 0;
        status_fmt(1, tr(S_MSG_L_FOUND), v, (unsigned long)p);
    }
    refresh_view();
}

static void on_fwd(GtkWidget *w, gpointer d) { (void)w; (void)d; start_traversal(0); }
static void on_bwd(GtkWidget *w, gpointer d) { (void)w; (void)d; start_traversal(1); }

static void on_clear(GtkWidget *w, gpointer d)
{
    (void)w; (void)d;
    stop_anim();
    list_clear(&ui.list);
    clear_highlight();
    ui.has_cost = 0;
    gtk_label_set_text(GTK_LABEL(ui.lbl_seq), "");
    set_status(tr(S_MSG_L_CLEARED), 0);
    refresh_view();
}

static void on_sort(GtkWidget *w, gpointer d)
{
    (void)w; (void)d;
    if (ui.list.count == 0) { set_status(tr(S_ERR_L_EMPTY), 2); return; }
    int a = combo_active(ui.combo_algo), o = combo_active(ui.combo_order);
    if (a >= LIST_ALGO_N) a = 0;
    SortStats st;
    int rc = list_sort(&ui.list, LIST_ALGOS[a], o == 1 ? ORDER_DESC : ORDER_ASC, &st);
    if (rc != LIST_OK) { set_status(tr(S_ERR_MEMORY), 2); return; }

    stop_anim();
    clear_highlight();
    ui.has_cost = 0;
    int *vals = (int *)g_malloc(ui.list.count * sizeof(int));
    size_t n = list_to_array(&ui.list, vals, ui.list.count, 0);
    GString *gs = g_string_new("");
    for (size_t i = 0; i < n; i++)
        g_string_append_printf(gs, i ? "  %d" : "%d", vals[i]);
    gtk_label_set_text(GTK_LABEL(ui.lbl_seq), gs->str);
    g_string_free(gs, TRUE);
    g_free(vals);

    status_fmt(1, tr(S_MSG_L_SORTED), tr(LIST_ALGO_NAMES[a]), tr(ORDER_NAMES[o == 1 ? 1 : 0]),
               (unsigned long)st.comparisons, (unsigned long)st.assignments);
    refresh_view();
}

/* ---------- Construction ---------- */

static GtkWidget *add_button(GtkWidget *box, const char *cls, GCallback cb)
{
    GtkWidget *b = make_button(cls);
    g_signal_connect(b, "clicked", cb, NULL);
    gtk_box_pack_start(GTK_BOX(box), b, FALSE, FALSE, 0);
    return b;
}

static GtkWidget *build_controls(void)
{
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_set_border_width(GTK_CONTAINER(box), 16);
    add_class(box, "panel");
    ui.controls = box;

    /* ---- Type ---- */
    ui.lbl_type = make_label("field-label");
    ui.combo_type = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(ui.combo_type), "-");
    gtk_combo_box_set_active(GTK_COMBO_BOX(ui.combo_type), 0);
    g_signal_connect(ui.combo_type, "changed", G_CALLBACK(on_type_changed), NULL);
    pack_field(box, ui.lbl_type, ui.combo_type);

    ui.check_tail = gtk_check_button_new_with_label("");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(ui.check_tail), TRUE);
    g_signal_connect(ui.check_tail, "toggled", G_CALLBACK(on_tail_toggled), NULL);
    gtk_box_pack_start(GTK_BOX(box), ui.check_tail, FALSE, FALSE, 2);

    gtk_box_pack_start(GTK_BOX(box), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 8);

    /* ---- Creation ---- */
    ui.sec_create = make_label("section-title");
    gtk_box_pack_start(GTK_BOX(box), ui.sec_create, FALSE, FALSE, 0);

    ui.lbl_values = make_label("field-label");
    ui.entry_values = gtk_entry_new();
    g_signal_connect(ui.entry_values, "activate", G_CALLBACK(on_create), NULL);
    pack_field(box, ui.lbl_values, ui.entry_values);
    ui.btn_create = add_button(box, "btn-primary", G_CALLBACK(on_create));

    ui.lbl_rcount = make_label("field-label");
    ui.spin_rcount = gtk_spin_button_new_with_range(0, GUI_MAX, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(ui.spin_rcount), 6);
    gtk_spin_button_set_numeric(GTK_SPIN_BUTTON(ui.spin_rcount), TRUE);
    pack_field(box, ui.lbl_rcount, ui.spin_rcount);
    ui.btn_random = add_button(box, "btn-secondary", G_CALLBACK(on_random));

    gtk_box_pack_start(GTK_BOX(box), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 8);

    /* ---- Operations ---- */
    ui.sec_ops = make_label("section-title");
    gtk_box_pack_start(GTK_BOX(box), ui.sec_ops, FALSE, FALSE, 0);

    ui.lbl_value = make_label("field-label");
    ui.entry_value = gtk_entry_new();
    g_signal_connect(ui.entry_value, "activate", G_CALLBACK(on_ins_tail), NULL);
    pack_field(box, ui.lbl_value, ui.entry_value);

    ui.lbl_pos = make_label("field-label");
    ui.spin_pos = gtk_spin_button_new_with_range(0, GUI_MAX, 1);
    gtk_spin_button_set_numeric(GTK_SPIN_BUTTON(ui.spin_pos), TRUE);
    pack_field(box, ui.lbl_pos, ui.spin_pos);

    ui.btn_ins_head = add_button(box, "btn-secondary", G_CALLBACK(on_ins_head));
    ui.btn_ins_tail = add_button(box, "btn-secondary", G_CALLBACK(on_ins_tail));
    ui.btn_ins_pos  = add_button(box, "btn-secondary", G_CALLBACK(on_ins_pos));
    ui.btn_del_val  = add_button(box, "btn-secondary", G_CALLBACK(on_del_val));
    ui.btn_del_pos  = add_button(box, "btn-secondary", G_CALLBACK(on_del_pos));
    ui.btn_search   = add_button(box, "btn-primary",   G_CALLBACK(on_search));
    ui.btn_fwd      = add_button(box, "btn-secondary", G_CALLBACK(on_fwd));
    ui.btn_bwd      = add_button(box, "btn-secondary", G_CALLBACK(on_bwd));
    ui.btn_clear    = add_button(box, "btn-secondary", G_CALLBACK(on_clear));

    gtk_box_pack_start(GTK_BOX(box), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 8);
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
    ui.btn_sort = add_button(box, "btn-primary", G_CALLBACK(on_sort));
    return box;
}

GtkWidget *gui_list_build(void)
{
    memset(&ui, 0, sizeof ui);
    list_init(&ui.list, LIST_SIMPLE, 1);
    ui.hl_index = -1;
    ui.fresh = 1;
    srand((unsigned)time(NULL));

    ui.root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(ui.root), 18);

    ui.title = make_label("page-title");
    gtk_box_pack_start(GTK_BOX(ui.root), ui.title, FALSE, FALSE, 0);

    GtkWidget *body = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 16);
    gtk_box_pack_start(GTK_BOX(ui.root), body, TRUE, TRUE, 0);

    /* gauche : commandes (defilantes) */
    GtkWidget *left = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(left),
                                   GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(left, 330, -1);
    gtk_container_add(GTK_CONTAINER(left), build_controls());
    gtk_box_pack_start(GTK_BOX(body), left, FALSE, FALSE, 0);

    /* droite : infos + dessin + parcours */
    GtkWidget *right = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    add_class(right, "panel");
    gtk_container_set_border_width(GTK_CONTAINER(right), 16);
    gtk_box_pack_start(GTK_BOX(body), right, TRUE, TRUE, 0);

    GtkWidget *info = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 24);
    ui.lbl_count = make_label("section-title");
    ui.lbl_cost  = make_label("muted");
    gtk_box_pack_start(GTK_BOX(info), ui.lbl_count, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(info), ui.lbl_cost, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(right), info, FALSE, FALSE, 0);

    ui.scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(ui.scroll),
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_NEVER);
    ui.draw = gtk_drawing_area_new();
    gtk_widget_set_size_request(ui.draw, 480, DRAW_H);
    g_signal_connect(ui.draw, "draw", G_CALLBACK(on_draw), NULL);
    gtk_container_add(GTK_CONTAINER(ui.scroll), ui.draw);
    gtk_widget_set_size_request(ui.scroll, -1, DRAW_H + 16);
    gtk_box_pack_start(GTK_BOX(right), ui.scroll, FALSE, FALSE, 0);

    ui.lbl_seq = make_label("array-view");
    gtk_label_set_line_wrap(GTK_LABEL(ui.lbl_seq), TRUE);
    gtk_label_set_selectable(GTK_LABEL(ui.lbl_seq), TRUE);
    gtk_box_pack_start(GTK_BOX(right), ui.lbl_seq, FALSE, FALSE, 0);

    ui.status = make_label("status");
    gtk_label_set_line_wrap(GTK_LABEL(ui.status), TRUE);
    gtk_box_pack_start(GTK_BOX(ui.root), ui.status, FALSE, FALSE, 0);

    update_sensitivity();
    return ui.root;
}

void gui_list_refresh_texts(void)
{
    if (ui.root == NULL)
        return;
    ui.updating = 1;                   /* evite de vider la liste en refaisant les combos */

    gtk_label_set_text(GTK_LABEL(ui.title), tr(S_CARD_LISTS));
    gtk_label_set_text(GTK_LABEL(ui.lbl_type), tr(S_LIST_TYPE));
    fill_combo(ui.combo_type, TYPE_NAMES, LIST_TYPE_COUNT);
    gtk_button_set_label(GTK_BUTTON(ui.check_tail), tr(S_LIST_TAIL_PTR));

    gtk_label_set_text(GTK_LABEL(ui.sec_create), tr(S_LIST_CREATE_SEC));
    gtk_label_set_text(GTK_LABEL(ui.lbl_values), tr(S_LIST_VALUES));
    gtk_button_set_label(GTK_BUTTON(ui.btn_create), tr(S_LIST_CREATE));
    gtk_label_set_text(GTK_LABEL(ui.lbl_rcount), tr(S_LIST_RANDOM_COUNT));
    gtk_button_set_label(GTK_BUTTON(ui.btn_random), tr(S_LIST_RANDOM));

    gtk_label_set_text(GTK_LABEL(ui.sec_ops), tr(S_LIST_OPS));
    gtk_label_set_text(GTK_LABEL(ui.lbl_value), tr(S_LIST_VALUE));
    gtk_label_set_text(GTK_LABEL(ui.lbl_pos), tr(S_LIST_POSITION));
    gtk_button_set_label(GTK_BUTTON(ui.btn_ins_head), tr(S_LIST_INS_HEAD));
    gtk_button_set_label(GTK_BUTTON(ui.btn_ins_tail), tr(S_LIST_INS_TAIL));
    gtk_button_set_label(GTK_BUTTON(ui.btn_ins_pos),  tr(S_LIST_INS_POS));
    gtk_button_set_label(GTK_BUTTON(ui.btn_del_val),  tr(S_LIST_DEL_VAL));
    gtk_button_set_label(GTK_BUTTON(ui.btn_del_pos),  tr(S_LIST_DEL_POS));
    gtk_button_set_label(GTK_BUTTON(ui.btn_search),   tr(S_LIST_SEARCH));
    gtk_button_set_label(GTK_BUTTON(ui.btn_fwd),      tr(S_LIST_TRAV_FWD));
    gtk_button_set_label(GTK_BUTTON(ui.btn_bwd),      tr(S_LIST_TRAV_BWD));
    gtk_button_set_label(GTK_BUTTON(ui.btn_clear),    tr(S_LIST_CLEAR));

    gtk_label_set_text(GTK_LABEL(ui.sec_sort), tr(S_LIST_SORT_SEC));
    gtk_label_set_text(GTK_LABEL(ui.lbl_algo), tr(S_SORT_ALGORITHM));
    fill_combo(ui.combo_algo, LIST_ALGO_NAMES, LIST_ALGO_N);
    gtk_label_set_text(GTK_LABEL(ui.lbl_order), tr(S_SORT_ORDER));
    fill_combo(ui.combo_order, ORDER_NAMES, 2);
    gtk_button_set_label(GTK_BUTTON(ui.btn_sort), tr(S_LIST_SORT_RUN));

    if (ui.fresh) {
        gtk_label_set_text(GTK_LABEL(ui.status), tr(S_MSG_L_READY));
        ui.fresh = 1;                  /* set_status n'a pas ete appele */
    }
    ui.updating = 0;
    update_info_labels();
    gtk_widget_queue_draw(ui.draw);
}

void gui_list_cleanup(void)
{
    stop_anim();
    list_clear(&ui.list);
}
