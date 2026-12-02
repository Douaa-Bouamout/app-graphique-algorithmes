/* ============================================================
 *  bst.c - Arbre binaire de recherche : implementation (voir bst.h)
 * ============================================================ */
#include <stdlib.h>
#include <limits.h>
#include "bst.h"

static void add_cost(size_t *c) { if (c) (*c)++; }

void bst_init(Bst *t) { t->root = NULL; t->count = 0; }

static void free_rec(BstNode *n)
{
    if (!n) return;
    free_rec(n->left);
    free_rec(n->right);
    free(n);
}

void bst_clear(Bst *t)
{
    free_rec(t->root);
    t->root = NULL;
    t->count = 0;
}

int bst_insert(Bst *t, int key, size_t *cost)
{
    BstNode **link = &t->root;                 /* lien a remplir */
    while (*link != NULL) {
        add_cost(cost);
        if (key == (*link)->key) return BST_ERR_DUP;
        link = (key < (*link)->key) ? &(*link)->left : &(*link)->right;
    }
    BstNode *n = (BstNode *)malloc(sizeof *n);
    if (!n) return BST_ERR_MEM;
    n->key = key; n->left = n->right = NULL;
    *link = n;
    t->count++;
    return BST_OK;
}

int bst_search(const Bst *t, int key, int *path, size_t max, size_t *path_len)
{
    size_t n = 0;
    const BstNode *cur = t->root;
    int found = 0;
    while (cur != NULL) {
        if (path && n < max) path[n] = cur->key;
        n++;
        if (key == cur->key) { found = 1; break; }
        cur = (key < cur->key) ? cur->left : cur->right;
    }
    if (path_len) *path_len = n;
    return found;
}

int bst_delete(Bst *t, int key, BstDelCase *which, int *succ, size_t *cost)
{
    if (t->root == NULL) return BST_ERR_EMPTY;

    BstNode **link = &t->root;
    while (*link != NULL && (*link)->key != key) {
        add_cost(cost);
        link = (key < (*link)->key) ? &(*link)->left : &(*link)->right;
    }
    if (*link == NULL) return BST_ERR_NOTFOUND;
    add_cost(cost);                             /* le noeud trouve */

    BstNode *n = *link;
    if (n->left == NULL && n->right == NULL) {              /* feuille */
        *link = NULL;
        if (which) *which = BST_DEL_LEAF;
    } else if (n->left == NULL || n->right == NULL) {       /* un enfant */
        *link = n->left ? n->left : n->right;
        if (which) *which = BST_DEL_ONE_CHILD;
    } else {                                                /* deux enfants */
        BstNode **sl = &n->right;                           /* successeur : min du sous-arbre droit */
        while ((*sl)->left != NULL) { add_cost(cost); sl = &(*sl)->left; }
        BstNode *s = *sl;
        *sl = s->right;                                     /* le successeur n'a pas d'enfant gauche */
        s->left = n->left;
        s->right = n->right;                                /* (deja mis a jour si sl == &n->right) */
        *link = s;
        if (which) *which = BST_DEL_TWO_CHILDREN;
        if (succ) *succ = s->key;
    }
    free(n);
    t->count--;
    return BST_OK;
}

/* ---------- Parcours ---------- */

typedef struct { int *out; size_t max, n; } Sink;

static void push(Sink *s, int key) { if (s->n < s->max) s->out[s->n++] = key; }

static void pre(const BstNode *n, Sink *s)
{ if (!n) return; push(s, n->key); pre(n->left, s); pre(n->right, s); }
static void in(const BstNode *n, Sink *s)
{ if (!n) return; in(n->left, s); push(s, n->key); in(n->right, s); }
static void post(const BstNode *n, Sink *s)
{ if (!n) return; post(n->left, s); post(n->right, s); push(s, n->key); }

long bst_traverse(const Bst *t, BstTravKind kind, int *out, size_t max)
{
    Sink s = { out, max, 0 };
    switch (kind) {
    case BST_PRE:  pre(t->root, &s);  break;
    case BST_IN:   in(t->root, &s);   break;
    case BST_POST: post(t->root, &s); break;
    case BST_LEVEL: {
        if (t->root == NULL) break;
        const BstNode **q = (const BstNode **)malloc(t->count * sizeof *q);
        if (!q) return BST_ERR_MEM;
        size_t head = 0, tail = 0;
        q[tail++] = t->root;
        while (head < tail) {                               /* file FIFO */
            const BstNode *n = q[head++];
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

/* ---------- Statistiques ---------- */

static size_t height_rec(const BstNode *n)
{
    if (!n) return 0;
    size_t l = height_rec(n->left), r = height_rec(n->right);
    return 1 + (l > r ? l : r);
}
size_t bst_height(const Bst *t) { return height_rec(t->root); }

static size_t leaves_rec(const BstNode *n)
{
    if (!n) return 0;
    if (!n->left && !n->right) return 1;
    return leaves_rec(n->left) + leaves_rec(n->right);
}
size_t bst_leaves(const Bst *t) { return leaves_rec(t->root); }

int bst_fill_random(Bst *t, size_t n, int lo, int hi)
{
    if (hi < lo) { int x = lo; lo = hi; hi = x; }
    bst_clear(t);
    long span = (long)hi - (long)lo + 1;
    if ((long)n > span) n = (size_t)span;
    size_t tries = 0, limit = n * 50 + 100;
    while (t->count < n && tries++ < limit) {
        int rc = bst_insert(t, lo + (int)(rand() % span), NULL);
        if (rc == BST_ERR_MEM) { bst_clear(t); return BST_ERR_MEM; }
    }
    return BST_OK;
}

/* ---------- Verification ---------- */

static int check_rec(const BstNode *n, long lo, long hi, size_t *seen, size_t limit)
{
    if (!n) return 1;
    if (++(*seen) > limit) return 0;                        /* cycle / compteur faux */
    if ((long)n->key <= lo || (long)n->key >= hi) return 0;
    return check_rec(n->left, lo, n->key, seen, limit)
        && check_rec(n->right, n->key, hi, seen, limit);
}

int bst_check(const Bst *t)
{
    size_t seen = 0;
    if (!check_rec(t->root, (long)INT_MIN - 1, (long)INT_MAX + 1, &seen, t->count))
        return 0;
    return seen == t->count;
}
