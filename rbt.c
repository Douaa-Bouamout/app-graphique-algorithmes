/* ============================================================
 *  rbt.c - Arbre rouge-noir : implementation (voir rbt.h)
 *  Algorithmes : Cormen et al. (insertion et suppression avec
 *  corrections), feuilles = pointeurs NULL (considerees noires).
 * ============================================================ */
#include <stdlib.h>
#include <limits.h>
#include "rbt.h"

void rbt_init(Rbt *t) { t->root = NULL; t->count = 0; }

static void free_rec(RbNode *n)
{
    if (!n) return;
    free_rec(n->left);
    free_rec(n->right);
    free(n);
}

void rbt_clear(Rbt *t) { free_rec(t->root); t->root = NULL; t->count = 0; }

static int is_red(const RbNode *n)   { return n != NULL && n->color == RB_RED; }
static int is_black(const RbNode *n) { return n == NULL || n->color == RB_BLACK; }

static void set_color(RbNode *n, RbColor c, RbInfo *info)
{
    if (n == NULL) return;
    if (n->color != c && info) info->recolors++;
    n->color = c;
}

/* ---------- Rotations ---------- */

static void rotate_left(Rbt *t, RbNode *x, RbInfo *info)
{
    RbNode *y = x->right;
    x->right = y->left;
    if (y->left) y->left->parent = x;
    y->parent = x->parent;
    if (!x->parent)                 t->root = y;
    else if (x == x->parent->left)  x->parent->left = y;
    else                            x->parent->right = y;
    y->left = x;
    x->parent = y;
    if (info) info->rotations++;
}

static void rotate_right(Rbt *t, RbNode *x, RbInfo *info)
{
    RbNode *y = x->left;
    x->left = y->right;
    if (y->right) y->right->parent = x;
    y->parent = x->parent;
    if (!x->parent)                 t->root = y;
    else if (x == x->parent->right) x->parent->right = y;
    else                            x->parent->left = y;
    y->right = x;
    x->parent = y;
    if (info) info->rotations++;
}

/* ---------- Insertion ---------- */

static void insert_fixup(Rbt *t, RbNode *z, RbInfo *info)
{
    while (z->parent != NULL && is_red(z->parent)) {
        RbNode *p = z->parent, *g = p->parent;        /* p rouge => p n'est pas la racine => g existe */
        if (p == g->left) {
            RbNode *u = g->right;                     /* oncle */
            if (is_red(u)) {                          /* cas 1 : oncle rouge -> recolorer */
                set_color(p, RB_BLACK, info);
                set_color(u, RB_BLACK, info);
                set_color(g, RB_RED, info);
                z = g;
            } else {
                if (z == p->right) {                  /* cas 2 : triangle -> rotation gauche */
                    z = p;
                    rotate_left(t, z, info);
                }
                set_color(z->parent, RB_BLACK, info); /* cas 3 : ligne -> rotation droite */
                set_color(z->parent->parent, RB_RED, info);
                rotate_right(t, z->parent->parent, info);
            }
        } else {
            RbNode *u = g->left;
            if (is_red(u)) {
                set_color(p, RB_BLACK, info);
                set_color(u, RB_BLACK, info);
                set_color(g, RB_RED, info);
                z = g;
            } else {
                if (z == p->left) {
                    z = p;
                    rotate_right(t, z, info);
                }
                set_color(z->parent, RB_BLACK, info);
                set_color(z->parent->parent, RB_RED, info);
                rotate_left(t, z->parent->parent, info);
            }
        }
    }
    set_color(t->root, RB_BLACK, info);
}

int rbt_insert(Rbt *t, int key, RbInfo *info)
{
    if (info) info->cost = info->rotations = info->recolors = 0;

    RbNode *parent = NULL, *cur = t->root;
    while (cur != NULL) {
        if (info) info->cost++;
        if (key == cur->key) return BST_ERR_DUP;
        parent = cur;
        cur = (key < cur->key) ? cur->left : cur->right;
    }
    RbNode *z = (RbNode *)malloc(sizeof *z);
    if (!z) return BST_ERR_MEM;
    z->key = key; z->color = RB_RED;                  /* un nouveau noeud est rouge */
    z->left = z->right = NULL;
    z->parent = parent;
    if (!parent)              t->root = z;
    else if (key < parent->key) parent->left = z;
    else                        parent->right = z;
    t->count++;
    insert_fixup(t, z, info);
    return BST_OK;
}

/* ---------- Suppression ---------- */

static void transplant(Rbt *t, RbNode *u, RbNode *v)
{
    if (!u->parent)                t->root = v;
    else if (u == u->parent->left) u->parent->left = v;
    else                           u->parent->right = v;
    if (v) v->parent = u->parent;
}

static RbNode *minimum(RbNode *n) { while (n->left) n = n->left; return n; }

static void delete_fixup(Rbt *t, RbNode *x, RbNode *xp, RbInfo *info)
{
    /* x : noeud "doublement noir" (peut etre NULL), xp : son parent */
    while (x != t->root && is_black(x)) {
        if (x == xp->left) {
            RbNode *w = xp->right;                    /* frere (jamais NULL ici) */
            if (is_red(w)) {                          /* cas 1 : frere rouge */
                set_color(w, RB_BLACK, info);
                set_color(xp, RB_RED, info);
                rotate_left(t, xp, info);
                w = xp->right;
            }
            if (is_black(w->left) && is_black(w->right)) {   /* cas 2 : neveux noirs */
                set_color(w, RB_RED, info);
                x = xp;
                xp = x->parent;
            } else {
                if (is_black(w->right)) {             /* cas 3 : neveu loin noir */
                    set_color(w->left, RB_BLACK, info);
                    set_color(w, RB_RED, info);
                    rotate_right(t, w, info);
                    w = xp->right;
                }
                set_color(w, xp->color, info);        /* cas 4 */
                set_color(xp, RB_BLACK, info);
                set_color(w->right, RB_BLACK, info);
                rotate_left(t, xp, info);
                x = t->root;
                break;
            }
        } else {
            RbNode *w = xp->left;
            if (is_red(w)) {
                set_color(w, RB_BLACK, info);
                set_color(xp, RB_RED, info);
                rotate_right(t, xp, info);
                w = xp->left;
            }
            if (is_black(w->left) && is_black(w->right)) {
                set_color(w, RB_RED, info);
                x = xp;
                xp = x->parent;
            } else {
                if (is_black(w->left)) {
                    set_color(w->right, RB_BLACK, info);
                    set_color(w, RB_RED, info);
                    rotate_left(t, w, info);
                    w = xp->left;
                }
                set_color(w, xp->color, info);
                set_color(xp, RB_BLACK, info);
                set_color(w->left, RB_BLACK, info);
                rotate_right(t, xp, info);
                x = t->root;
                break;
            }
        }
    }
    set_color(x, RB_BLACK, info);
}

int rbt_delete(Rbt *t, int key, RbInfo *info)
{
    if (info) info->cost = info->rotations = info->recolors = 0;
    if (t->root == NULL) return BST_ERR_EMPTY;

    RbNode *z = t->root;
    while (z != NULL && z->key != key) {
        if (info) info->cost++;
        z = (key < z->key) ? z->left : z->right;
    }
    if (z == NULL) return BST_ERR_NOTFOUND;
    if (info) info->cost++;

    RbNode *y = z, *x, *xp;
    RbColor y_color = y->color;
    if (z->left == NULL) {
        x = z->right; xp = z->parent;
        transplant(t, z, z->right);
    } else if (z->right == NULL) {
        x = z->left; xp = z->parent;
        transplant(t, z, z->left);
    } else {
        y = minimum(z->right);                        /* successeur */
        y_color = y->color;
        x = y->right;
        if (y->parent == z) {
            xp = y;
        } else {
            xp = y->parent;
            transplant(t, y, y->right);
            y->right = z->right;
            y->right->parent = y;
        }
        transplant(t, z, y);
        y->left = z->left;
        y->left->parent = y;
        y->color = z->color;                          /* le successeur prend la couleur de z */
    }
    free(z);
    t->count--;
    if (y_color == RB_BLACK)
        delete_fixup(t, x, xp, info);
    return BST_OK;
}

/* ---------- Recherche, parcours, statistiques ---------- */

int rbt_search(const Rbt *t, int key, int *path, size_t max, size_t *path_len)
{
    size_t n = 0;
    const RbNode *c = t->root;
    int found = 0;
    while (c) {
        if (path && n < max) path[n] = c->key;
        n++;
        if (key == c->key) { found = 1; break; }
        c = (key < c->key) ? c->left : c->right;
    }
    if (path_len) *path_len = n;
    return found;
}

typedef struct { int *out; size_t max, n; } Sink;
static void push(Sink *s, int k) { if (s->n < s->max) s->out[s->n++] = k; }

static void pre(const RbNode *n, Sink *s)  { if (!n) return; push(s, n->key); pre(n->left, s); pre(n->right, s); }
static void in(const RbNode *n, Sink *s)   { if (!n) return; in(n->left, s); push(s, n->key); in(n->right, s); }
static void post(const RbNode *n, Sink *s) { if (!n) return; post(n->left, s); post(n->right, s); push(s, n->key); }

long rbt_traverse(const Rbt *t, BstTravKind kind, int *out, size_t max)
{
    Sink s = { out, max, 0 };
    switch (kind) {
    case BST_PRE:  pre(t->root, &s);  break;
    case BST_IN:   in(t->root, &s);   break;
    case BST_POST: post(t->root, &s); break;
    case BST_LEVEL: {
        if (!t->root) break;
        const RbNode **q = (const RbNode **)malloc(t->count * sizeof *q);
        if (!q) return BST_ERR_MEM;
        size_t head = 0, tail = 0;
        q[tail++] = t->root;
        while (head < tail) {
            const RbNode *n = q[head++];
            push(&s, n->key);
            if (n->left)  q[tail++] = n->left;
            if (n->right) q[tail++] = n->right;
        }
        free(q);
        break;
    }
    default: break;
    }
    return (long)s.n;
}

static size_t height_rec(const RbNode *n)
{
    if (!n) return 0;
    size_t l = height_rec(n->left), r = height_rec(n->right);
    return 1 + (l > r ? l : r);
}
size_t rbt_height(const Rbt *t) { return height_rec(t->root); }

static size_t leaves_rec(const RbNode *n)
{
    if (!n) return 0;
    if (!n->left && !n->right) return 1;
    return leaves_rec(n->left) + leaves_rec(n->right);
}
size_t rbt_leaves(const Rbt *t) { return leaves_rec(t->root); }

size_t rbt_black_height(const Rbt *t)
{
    size_t h = 0;
    for (const RbNode *n = t->root; n; n = n->left)
        if (n->color == RB_BLACK) h++;
    return h;
}

int rbt_fill_random(Rbt *t, size_t n, int lo, int hi)
{
    if (hi < lo) { int x = lo; lo = hi; hi = x; }
    rbt_clear(t);
    long span = (long)hi - (long)lo + 1;
    if ((long)n > span) n = (size_t)span;
    size_t tries = 0, limit = n * 50 + 100;
    while (t->count < n && tries++ < limit) {
        int rc = rbt_insert(t, lo + (int)(rand() % span), NULL);
        if (rc == BST_ERR_MEM) { rbt_clear(t); return BST_ERR_MEM; }
    }
    return BST_OK;
}

/* ---------- Verification ---------- */

/* Renvoie la hauteur noire du sous-arbre, ou -1 si une propriete est violee. */
static long check_rec(const RbNode *n, const RbNode *parent, long lo, long hi,
                      size_t *seen, size_t limit)
{
    if (!n) return 1;                                  /* feuille NULL : noire */
    if (++(*seen) > limit) return -1;
    if (n->parent != parent) return -1;
    if ((long)n->key <= lo || (long)n->key >= hi) return -1;
    if (n->color == RB_RED && (is_red(n->left) || is_red(n->right))) return -1;
    long l = check_rec(n->left, n, lo, n->key, seen, limit);
    long r = check_rec(n->right, n, n->key, hi, seen, limit);
    if (l < 0 || r < 0 || l != r) return -1;
    return l + (n->color == RB_BLACK ? 1 : 0);
}

int rbt_check(const Rbt *t)
{
    if (t->root && t->root->color != RB_BLACK) return 0;
    size_t seen = 0;
    long bh = check_rec(t->root, NULL, (long)INT_MIN - 1, (long)INT_MAX + 1, &seen, t->count);
    return bh >= 0 && seen == t->count;
}
