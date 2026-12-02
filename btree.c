/* ============================================================
 *  btree.c - Arbre binaire quelconque : implementation
 * ============================================================ */
#include <stdlib.h>
#include "btree.h"

typedef struct { int key; int *vis; size_t max, n; } Look;

static BstNode *look(BstNode *n, Look *s)
{
    if (n == NULL) return NULL;
    if (s->vis && s->n < s->max) s->vis[s->n] = n->key;
    s->n++;
    if (n->key == s->key) return n;
    BstNode *r = look(n->left, s);
    return r ? r : look(n->right, s);
}

int btree_search(const Bst *t, int key, int *visited, size_t max, size_t *n_visited)
{
    Look s = { key, visited, max, 0 };
    BstNode *r = look(t->root, &s);
    if (n_visited) *n_visited = s.n;
    return r != NULL;
}

int btree_add(Bst *t, int parent_key, int side, int key, size_t *cost)
{
    if (t->root == NULL) {
        BstNode *n = (BstNode *)malloc(sizeof *n);
        if (!n) return BST_ERR_MEM;
        n->key = key; n->left = n->right = NULL;
        t->root = n;
        t->count = 1;
        return BST_OK;
    }
    Look dup = { key, NULL, 0, 0 };
    if (look(t->root, &dup) != NULL) return BST_ERR_DUP;

    Look s = { parent_key, NULL, 0, 0 };
    BstNode *p = look(t->root, &s);
    if (cost) *cost += s.n;
    if (p == NULL) return BTREE_ERR_PARENT;

    BstNode **slot = (side == BTREE_LEFT) ? &p->left : &p->right;
    if (*slot != NULL) return BTREE_ERR_SLOT;

    BstNode *n = (BstNode *)malloc(sizeof *n);
    if (!n) return BST_ERR_MEM;
    n->key = key; n->left = n->right = NULL;
    *slot = n;
    t->count++;
    return BST_OK;
}

static size_t free_rec(BstNode *n)
{
    if (!n) return 0;
    size_t k = free_rec(n->left) + free_rec(n->right) + 1;
    free(n);
    return k;
}

static BstNode **find_link(BstNode **link, int key, size_t *cost)
{
    if (*link == NULL) return NULL;
    if (cost) (*cost)++;
    if ((*link)->key == key) return link;
    BstNode **r = find_link(&(*link)->left, key, cost);
    return r ? r : find_link(&(*link)->right, key, cost);
}

int btree_delete(Bst *t, int key, size_t *removed, size_t *cost)
{
    if (t->root == NULL) return BST_ERR_EMPTY;
    BstNode **link = find_link(&t->root, key, cost);
    if (link == NULL) return BST_ERR_NOTFOUND;
    BstNode *n = *link;
    *link = NULL;
    size_t k = free_rec(n);
    t->count -= k;
    if (removed) *removed = k;
    return BST_OK;
}

int btree_build_levels(Bst *t, const int *keys, size_t n, size_t *dups)
{
    bst_clear(t);
    if (dups) *dups = 0;
    if (n == 0) return BST_OK;
    int *placed = (int *)malloc(n * sizeof(int));
    if (!placed) return BST_ERR_MEM;
    size_t np = 0;
    for (size_t i = 0; i < n; i++) {
        int rc;
        if (np == 0) rc = btree_add(t, 0, BTREE_LEFT, keys[i], NULL);
        else         rc = btree_add(t, placed[(np - 1) / 2],
                                    (np % 2 == 1) ? BTREE_LEFT : BTREE_RIGHT, keys[i], NULL);
        if (rc == BST_ERR_DUP) { if (dups) (*dups)++; continue; }
        if (rc != BST_OK) { free(placed); bst_clear(t); return rc; }
        placed[np++] = keys[i];
    }
    free(placed);
    return BST_OK;
}

int btree_fill_random(Bst *t, size_t n, int lo, int hi)
{
    if (hi < lo) { int x = lo; lo = hi; hi = x; }
    bst_clear(t);
    long span = (long)hi - (long)lo + 1;
    if ((long)n > span) n = (size_t)span;
    if (n == 0) return BST_OK;
    int *placed = (int *)malloc(n * sizeof(int));
    if (!placed) return BST_ERR_MEM;
    size_t np = 0, tries = 0, limit = n * 200 + 200;
    while (np < n && tries++ < limit) {
        int k = lo + (int)(rand() % span);
        int parent = np ? placed[(size_t)rand() % np] : 0;
        int rc = btree_add(t, parent, rand() % 2 ? BTREE_LEFT : BTREE_RIGHT, k, NULL);
        if (rc == BST_ERR_DUP || rc == BTREE_ERR_SLOT) continue;     /* on retente */
        if (rc != BST_OK) { bst_clear(t); free(placed); return rc; }
        placed[np++] = k;
    }
    free(placed);
    return BST_OK;
}

static int check_rec(const BstNode *n, size_t *seen, size_t limit)
{
    if (!n) return 1;
    if (++(*seen) > limit) return 0;
    return check_rec(n->left, seen, limit) && check_rec(n->right, seen, limit);
}

int btree_check(const Bst *t)
{
    size_t seen = 0;
    if (!check_rec(t->root, &seen, t->count) || seen != t->count) return 0;
    int *k = (int *)malloc((t->count + 1) * sizeof(int));
    if (!k) return 0;
    long n = bst_traverse(t, BST_PRE, k, t->count);
    int ok = (n == (long)t->count);
    for (long i = 0; i < n && ok; i++)
        for (long j = i + 1; j < n; j++)
            if (k[i] == k[j]) { ok = 0; break; }
    free(k);
    return ok;
}
