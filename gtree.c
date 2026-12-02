/* ============================================================
 *  gtree.c - Arbre general : implementation (voir gtree.h)
 * ============================================================ */
#include <stdlib.h>
#include "gtree.h"

static void add_cost(size_t *c) { if (c) (*c)++; }

void gtree_init(GenTree *t) { t->root = NULL; t->count = 0; }

static size_t free_rec(GenNode *n)
{
    size_t k = 0;
    while (n != NULL) {                       /* liste des freres */
        GenNode *next = n->sibling;
        k += free_rec(n->child);
        free(n);
        k++;
        n = next;
    }
    return k;
}

void gtree_clear(GenTree *t)
{
    free_rec(t->root);
    t->root = NULL;
    t->count = 0;
}

/* Recherche en profondeur (prefixe). Renvoie le noeud ou NULL. Chaque noeud
 * regarde est ajoute a 'visited' (si place) et compte dans *n. */
typedef struct { int key; int *vis; size_t max, n; } Look;

static GenNode *look(GenNode *n, Look *s)
{
    if (n == NULL) return NULL;
    if (s->vis && s->n < s->max) s->vis[s->n] = n->key;
    s->n++;
    if (n->key == s->key) return n;
    for (GenNode *c = n->child; c != NULL; c = c->sibling) {
        GenNode *r = look(c, s);
        if (r) return r;
    }
    return NULL;
}

int gtree_search(const GenTree *t, int key, int *visited, size_t max, size_t *n_visited)
{
    Look s = { key, visited, max, 0 };
    GenNode *r = look(t->root, &s);
    if (n_visited) *n_visited = s.n;
    return r != NULL;
}

int gtree_add(GenTree *t, int parent_key, int key, size_t *cost)
{
    if (t->root == NULL) {
        GenNode *n = (GenNode *)malloc(sizeof *n);
        if (!n) return BST_ERR_MEM;
        n->key = key; n->child = n->sibling = NULL;
        t->root = n;
        t->count = 1;
        return BST_OK;
    }
    Look dup = { key, NULL, 0, 0 };
    if (look(t->root, &dup) != NULL) return BST_ERR_DUP;

    Look s = { parent_key, NULL, 0, 0 };
    GenNode *p = look(t->root, &s);
    if (cost) *cost += s.n;
    if (p == NULL) return GTREE_ERR_PARENT;

    GenNode *n = (GenNode *)malloc(sizeof *n);
    if (!n) return BST_ERR_MEM;
    n->key = key; n->child = n->sibling = NULL;
    GenNode **link = &p->child;                 /* fin de la liste des enfants */
    while (*link != NULL) link = &(*link)->sibling;
    *link = n;
    t->count++;
    return BST_OK;
}

/* Cherche le lien (pointeur vers le pointeur) qui designe le noeud 'key'. */
static GenNode **find_link(GenNode **link, int key, size_t *cost)
{
    for (; *link != NULL; link = &(*link)->sibling) {
        add_cost(cost);
        if ((*link)->key == key) return link;
        GenNode **r = find_link(&(*link)->child, key, cost);
        if (r) return r;
    }
    return NULL;
}

int gtree_delete(GenTree *t, int key, size_t *removed, size_t *cost)
{
    if (t->root == NULL) return BST_ERR_EMPTY;
    GenNode **link = find_link(&t->root, key, cost);
    if (link == NULL) return BST_ERR_NOTFOUND;

    GenNode *n = *link;
    *link = n->sibling;                       /* le noeud sort de la liste des freres */
    n->sibling = NULL;
    size_t k = free_rec(n);                   /* libere le noeud et son sous-arbre */
    t->count -= k;
    if (removed) *removed = k;
    return BST_OK;
}

/* ---------- Parcours ---------- */

typedef struct { int *out; size_t max, n; } Sink;
static void push(Sink *s, int k) { if (s->n < s->max) s->out[s->n++] = k; }

static void pre(const GenNode *n, Sink *s)
{
    if (!n) return;
    push(s, n->key);
    for (const GenNode *c = n->child; c; c = c->sibling) pre(c, s);
}
static void post(const GenNode *n, Sink *s)
{
    if (!n) return;
    for (const GenNode *c = n->child; c; c = c->sibling) post(c, s);
    push(s, n->key);
}

long gtree_traverse(const GenTree *t, BstTravKind kind, int *out, size_t max)
{
    Sink s = { out, max, 0 };
    switch (kind) {
    case BST_PRE:  pre(t->root, &s);  break;
    case BST_POST: post(t->root, &s); break;
    case BST_LEVEL: {
        if (t->root == NULL) break;
        const GenNode **q = (const GenNode **)malloc(t->count * sizeof *q);
        if (!q) return BST_ERR_MEM;
        size_t head = 0, tail = 0;
        q[tail++] = t->root;
        while (head < tail) {
            const GenNode *n = q[head++];
            push(&s, n->key);
            for (const GenNode *c = n->child; c; c = c->sibling) q[tail++] = c;
        }
        free(q);
        break;
    }
    default: return GTREE_ERR_UNSUPPORTED;
    }
    return (long)s.n;
}

/* ---------- Statistiques ---------- */

static size_t height_rec(const GenNode *n)
{
    if (!n) return 0;
    size_t best = 0;
    for (const GenNode *c = n->child; c; c = c->sibling) {
        size_t h = height_rec(c);
        if (h > best) best = h;
    }
    return 1 + best;
}
size_t gtree_height(const GenTree *t) { return height_rec(t->root); }

static size_t leaves_rec(const GenNode *n)
{
    if (!n) return 0;
    if (!n->child) return 1;
    size_t k = 0;
    for (const GenNode *c = n->child; c; c = c->sibling) k += leaves_rec(c);
    return k;
}
size_t gtree_leaves(const GenTree *t) { return leaves_rec(t->root); }

static size_t degree_rec(const GenNode *n)
{
    if (!n) return 0;
    size_t d = 0, best = 0;
    for (const GenNode *c = n->child; c; c = c->sibling) {
        d++;
        size_t x = degree_rec(c);
        if (x > best) best = x;
    }
    return d > best ? d : best;
}
size_t gtree_max_degree(const GenTree *t) { return degree_rec(t->root); }

/* ---------- Construction ---------- */

int gtree_build_levels(GenTree *t, const int *keys, size_t n, int fanout, size_t *dups)
{
    if (fanout < 1) fanout = 1;
    gtree_clear(t);
    if (dups) *dups = 0;
    if (n == 0) return BST_OK;
    int *placed = (int *)malloc(n * sizeof(int));     /* cles effectivement placees, dans l'ordre */
    if (!placed) return BST_ERR_MEM;
    size_t np = 0;
    for (size_t i = 0; i < n; i++) {
        int rc;
        if (np == 0) rc = gtree_add(t, 0, keys[i], NULL);
        else         rc = gtree_add(t, placed[(np - 1) / (size_t)fanout], keys[i], NULL);
        if (rc == BST_ERR_DUP) { if (dups) (*dups)++; continue; }
        if (rc != BST_OK) { free(placed); gtree_clear(t); return rc; }
        placed[np++] = keys[i];
    }
    free(placed);
    return BST_OK;
}

int gtree_fill_random(GenTree *t, size_t n, int lo, int hi)
{
    if (hi < lo) { int x = lo; lo = hi; hi = x; }
    gtree_clear(t);
    long span = (long)hi - (long)lo + 1;
    if ((long)n > span) n = (size_t)span;
    if (n == 0) return BST_OK;
    int *placed = (int *)malloc(n * sizeof(int));
    if (!placed) return BST_ERR_MEM;
    size_t np = 0, tries = 0, limit = n * 50 + 100;
    while (np < n && tries++ < limit) {
        int k = lo + (int)(rand() % span);
        int parent = np ? placed[(size_t)rand() % np] : 0;
        int rc = gtree_add(t, parent, k, NULL);
        if (rc == BST_ERR_DUP) continue;
        if (rc != BST_OK) { free(placed); gtree_clear(t); return rc; }
        placed[np++] = k;
    }
    free(placed);
    return BST_OK;
}

/* ---------- Verification ---------- */

static int check_rec(const GenNode *n, size_t *seen, size_t limit)
{
    for (; n != NULL; n = n->sibling) {
        if (++(*seen) > limit) return 0;
        if (!check_rec(n->child, seen, limit)) return 0;
    }
    return 1;
}

int gtree_check(const GenTree *t)
{
    size_t seen = 0;
    if (t->root && t->root->sibling) return 0;        /* la racine n'a pas de frere */
    if (!check_rec(t->root, &seen, t->count)) return 0;
    if (seen != t->count) return 0;
    int *k = (int *)malloc((t->count + 1) * sizeof(int));
    if (!k) return 0;
    long n = gtree_traverse(t, BST_PRE, k, t->count);
    int ok = (n == (long)t->count);
    for (long i = 0; i < n && ok; i++)
        for (long j = i + 1; j < n; j++)
            if (k[i] == k[j]) { ok = 0; break; }
    free(k);
    return ok;
}
