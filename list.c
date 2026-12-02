/* ============================================================
 *  list.c - Listes chainees : implementation (voir list.h)
 * ============================================================ */
#include <stdlib.h>
#include "list.h"

static void add_cost(size_t *cost, size_t n)
{
    if (cost) *cost += n;
}

void list_init(List *l, ListType type, int use_tail)
{
    l->type = type;
    l->use_tail = (type == LIST_SIMPLE) ? (use_tail != 0) : 1;
    l->head = l->tail = NULL;
    l->count = 0;
}

void list_clear(List *l)
{
    if (l->count > 0 && l->head != NULL) {
        ListNode *cur = l->head;
        size_t n = l->count;               /* borne : sert aussi au circulaire */
        while (n-- > 0 && cur != NULL) {
            ListNode *nx = cur->next;
            free(cur);
            cur = nx;
        }
    }
    l->head = l->tail = NULL;
    l->count = 0;
}

void list_reset_type(List *l, ListType type, int use_tail)
{
    list_clear(l);
    list_init(l, type, use_tail);
}

void list_set_use_tail(List *l, int use_tail)
{
    if (l->type != LIST_SIMPLE) return;
    l->use_tail = (use_tail != 0);
    if (!l->use_tail || l->head == NULL) { l->tail = NULL; return; }
    ListNode *last = l->head;
    while (last->next != NULL) last = last->next;
    l->tail = last;
}

static ListNode *new_node(int value)
{
    ListNode *n = (ListNode *)malloc(sizeof *n);
    if (n) { n->value = value; n->next = NULL; n->prev = NULL; }
    return n;
}

/* Met a jour le pointeur de queue seulement si on le conserve */
static void set_tail(List *l, ListNode *n)
{
    if (l->use_tail) l->tail = n;
}

/* Insere dans une liste vide */
static void insert_first(List *l, ListNode *n)
{
    l->head = n;
    set_tail(l, n);
    if (l->type == LIST_CIRCULAR) n->next = n;      /* boucle sur lui-meme */
    l->count = 1;
}

int list_insert_head(List *l, int value, size_t *cost)
{
    ListNode *n = new_node(value);
    if (!n) return LIST_ERR_MEM;
    (void)cost;                                      /* acces direct : cout 0 */
    if (l->count == 0) { insert_first(l, n); return LIST_OK; }

    n->next = l->head;
    if (l->type == LIST_DOUBLE) l->head->prev = n;
    l->head = n;
    if (l->type == LIST_CIRCULAR) l->tail->next = n; /* la queue pointe sur la nouvelle tete */
    l->count++;
    return LIST_OK;
}

int list_insert_tail(List *l, int value, size_t *cost)
{
    ListNode *n = new_node(value);
    if (!n) return LIST_ERR_MEM;
    if (l->count == 0) { insert_first(l, n); return LIST_OK; }

    ListNode *last = l->tail;
    if (!l->use_tail) {                              /* simple sans queue : on parcourt */
        last = l->head;
        while (last->next != NULL) { last = last->next; add_cost(cost, 1); }
        add_cost(cost, 1);                           /* le dernier noeud lui-meme */
    }
    last->next = n;
    if (l->type == LIST_DOUBLE) n->prev = last;
    if (l->type == LIST_CIRCULAR) n->next = l->head; /* retour vers la tete */
    set_tail(l, n);
    l->count++;
    return LIST_OK;
}

/* Renvoie le noeud a la position pos (0 <= pos < count).
 * Liste double : on part de l'extremite la plus proche. */
static ListNode *node_at(const List *l, size_t pos, size_t *cost)
{
    ListNode *cur;
    if (l->type == LIST_DOUBLE && pos > l->count / 2) {
        cur = l->tail;
        for (size_t i = l->count - 1; i > pos; i--) { cur = cur->prev; add_cost(cost, 1); }
    } else {
        cur = l->head;
        for (size_t i = 0; i < pos; i++) { cur = cur->next; add_cost(cost, 1); }
    }
    add_cost(cost, 1);                               /* noeud atteint */
    return cur;
}

int list_insert_at(List *l, size_t pos, int value, size_t *cost)
{
    if (pos > l->count) return LIST_ERR_POS;
    if (pos == 0) return list_insert_head(l, value, cost);
    if (pos == l->count) return list_insert_tail(l, value, cost);

    ListNode *n = new_node(value);
    if (!n) return LIST_ERR_MEM;
    ListNode *prev = node_at(l, pos - 1, cost);      /* noeud avant la position */
    n->next = prev->next;
    if (l->type == LIST_DOUBLE) {
        n->prev = prev;
        prev->next->prev = n;
    }
    prev->next = n;
    l->count++;
    return LIST_OK;
}

/* Detache et libere le noeud suivant "prev" (prev != NULL), ou la tete. */
static void remove_head(List *l)
{
    ListNode *old = l->head;
    if (l->count == 1) {
        l->head = l->tail = NULL;
    } else {
        l->head = old->next;
        if (l->type == LIST_DOUBLE) l->head->prev = NULL;
        if (l->type == LIST_CIRCULAR) l->tail->next = l->head;
    }
    free(old);
    l->count--;
}

static void remove_after(List *l, ListNode *prev)
{
    ListNode *cur = prev->next;
    prev->next = cur->next;
    if (l->type == LIST_DOUBLE && cur->next) cur->next->prev = prev;
    if (cur == l->tail) {                             /* on supprimait la queue */
        set_tail(l, prev);
        if (l->type == LIST_CIRCULAR) prev->next = l->head;
    }
    free(cur);
    l->count--;
}

int list_delete_at(List *l, size_t pos, size_t *cost)
{
    if (l->count == 0) return LIST_ERR_EMPTY;
    if (pos >= l->count) return LIST_ERR_POS;
    if (pos == 0) { remove_head(l); return LIST_OK; }

    ListNode *prev = node_at(l, pos - 1, cost);
    remove_after(l, prev);
    return LIST_OK;
}

int list_delete_value(List *l, int value, size_t *pos_out, size_t *cost)
{
    if (l->count == 0) return LIST_ERR_EMPTY;
    long p = list_search(l, value, cost);
    if (p < 0) return LIST_ERR_NOTFOUND;
    if (pos_out) *pos_out = (size_t)p;
    /* La suppression reutilise le chainage trouve : on ne recompte pas
     * le parcours (deja compte par la recherche). */
    return list_delete_at(l, (size_t)p, NULL);
}

long list_search(const List *l, int value, size_t *cost)
{
    ListNode *cur = l->head;
    for (size_t i = 0; i < l->count && cur != NULL; i++, cur = cur->next) {
        add_cost(cost, 1);
        if (cur->value == value) return (long)i;
    }
    return LIST_ERR_NOTFOUND;
}

size_t list_to_array(const List *l, int *out, size_t max, int backward)
{
    size_t n = 0;
    if (backward) {
        if (l->type != LIST_DOUBLE) return 0;
        for (ListNode *c = l->tail; c != NULL && n < l->count && n < max; c = c->prev)
            out[n++] = c->value;
    } else {
        ListNode *c = l->head;
        while (c != NULL && n < l->count && n < max) {   /* borne par count */
            out[n++] = c->value;
            c = c->next;
        }
    }
    return n;
}

int list_fill_random(List *l, size_t n, int lo, int hi)
{
    if (hi < lo) { int t = lo; lo = hi; hi = t; }
    list_clear(l);
    long span = (long)hi - (long)lo + 1;
    for (size_t i = 0; i < n; i++) {
        int v = lo + (int)(rand() % span);
        int rc = list_insert_tail(l, v, NULL);
        if (rc != LIST_OK) { list_clear(l); return rc; }
    }
    return LIST_OK;
}

int list_check(const List *l)
{
    if (l->count == 0)
        return l->head == NULL && l->tail == NULL;
    if (l->head == NULL) return 0;

    /* parcours borne : on doit trouver count noeuds exactement */
    ListNode *cur = l->head, *last = NULL;
    for (size_t i = 0; i < l->count; i++) {
        if (cur == NULL) return 0;
        if (l->type == LIST_DOUBLE) {
            if (i == 0 && cur->prev != NULL) return 0;
            if (i > 0 && cur->prev != last) return 0;
        }
        last = cur;
        cur = cur->next;
    }
    if (l->type == LIST_CIRCULAR) {
        if (cur != l->head) return 0;                 /* retour a la tete */
    } else {
        if (cur != NULL) return 0;                    /* fin de liste */
    }
    if (l->use_tail && l->tail != last) return 0;
    if (!l->use_tail && l->tail != NULL) return 0;
    return 1;
}

const char *list_type_id(ListType t)
{
    switch (t) {
    case LIST_SIMPLE:   return "simple";
    case LIST_DOUBLE:   return "double";
    case LIST_CIRCULAR: return "circular";
    default:            return "?";
    }
}

/* ============================================================
 *  Tri de la liste (voir list.h)
 *  On detache la liste en chaine simple terminee par NULL, on trie en
 *  relirant les noeuds (ou en echangeant les valeurs), puis on rebatit
 *  prev / queue / bouclage.
 * ============================================================ */

typedef struct {
    SortOrder order;
    unsigned long long comps, assigns;
} SortCtx;

/* 1 si x doit se trouver APRES y (donc "x et y sont mal ranges"). */
static int after(SortCtx *c, const ListNode *x, const ListNode *y)
{
    c->comps++;
    return c->order == ORDER_ASC ? x->value > y->value : x->value < y->value;
}

static void swap_values(SortCtx *c, ListNode *a, ListNode *b)
{
    int t = a->value; a->value = b->value; b->value = t;
    c->assigns += 3;
}

static void sort_selection(SortCtx *c, ListNode *head)
{
    for (ListNode *p = head; p != NULL; p = p->next) {
        ListNode *best = p;
        for (ListNode *q = p->next; q != NULL; q = q->next)
            if (after(c, best, q)) best = q;
        if (best != p) swap_values(c, p, best);
    }
}

static void sort_bubble(SortCtx *c, ListNode *head, size_t n)
{
    for (size_t pass = 0; pass + 1 < n; pass++) {
        int swapped = 0;
        ListNode *p = head;
        for (size_t i = 0; i + 1 < n - pass; i++, p = p->next)
            if (after(c, p, p->next)) { swap_values(c, p, p->next); swapped = 1; }
        if (!swapped) break;
    }
}

static ListNode *sort_insertion(SortCtx *c, ListNode *head)
{
    ListNode *sorted = NULL;
    while (head != NULL) {
        ListNode *x = head;
        head = head->next;
        if (sorted == NULL || after(c, sorted, x)) {          /* en tete */
            x->next = sorted;
            sorted = x;
        } else {
            ListNode *s = sorted;
            while (s->next != NULL && !after(c, s->next, x)) s = s->next;
            x->next = s->next;
            s->next = x;
        }
        c->assigns++;
    }
    return sorted;
}

static ListNode *merge_two(SortCtx *c, ListNode *a, ListNode *b)
{
    ListNode dummy, *t = &dummy;
    while (a != NULL && b != NULL) {
        if (after(c, a, b)) { t->next = b; b = b->next; }
        else                { t->next = a; a = a->next; }
        t = t->next;
        c->assigns++;
    }
    while (a != NULL) { t->next = a; a = a->next; t = t->next; c->assigns++; }
    while (b != NULL) { t->next = b; b = b->next; t = t->next; c->assigns++; }
    t->next = NULL;
    return dummy.next;
}

static ListNode *sort_merge(SortCtx *c, ListNode *head, size_t n)
{
    if (n < 2) return head;
    size_t half = n / 2;
    ListNode *mid = head;
    for (size_t i = 1; i < half; i++) mid = mid->next;
    ListNode *right = mid->next;
    mid->next = NULL;
    return merge_two(c, sort_merge(c, head, half), sort_merge(c, right, n - half));
}

/* Rapide : pivot = 1er noeud ; trois sous-listes (avant / egaux / apres). */
static ListNode *sort_quick(SortCtx *c, ListNode *head, ListNode **tail_out)
{
    if (head == NULL) { *tail_out = NULL; return NULL; }
    if (head->next == NULL) { *tail_out = head; return head; }

    ListNode *pivot = head, *rest = head->next;
    ListNode *lh = NULL, *eh = pivot, *et = pivot, *rh = NULL;
    pivot->next = NULL;
    while (rest != NULL) {
        ListNode *x = rest;
        rest = rest->next;
        if (after(c, pivot, x)) { x->next = lh; lh = x; }       /* x doit preceder le pivot */
        else if (after(c, x, pivot)) { x->next = rh; rh = x; }  /* x vient apres */
        else { et->next = x; et = x; x->next = NULL; }          /* egal */
        c->assigns++;
    }
    ListNode *lt, *rt;
    lh = sort_quick(c, lh, &lt);
    rh = sort_quick(c, rh, &rt);
    et->next = rh;
    *tail_out = rh ? rt : et;
    if (lh) { lt->next = eh; return lh; }
    return eh;
}

int list_sort(List *l, SortAlgo algo, SortOrder order, SortStats *stats)
{
    SortCtx c = { order, 0, 0 };
    if (stats) stats->comparisons = stats->assignments = 0;
    if (algo != ALGO_SELECTION && algo != ALGO_INSERTION && algo != ALGO_BUBBLE &&
        algo != ALGO_MERGE && algo != ALGO_QUICK)
        return LIST_ERR_ALGO;
    if (l->count < 2) return LIST_OK;

    /* detacher : chaine simple terminee par NULL */
    ListNode *last = l->head;
    for (size_t i = 1; i < l->count; i++) last = last->next;
    last->next = NULL;

    ListNode *head = l->head, *dummy_tail;
    switch (algo) {
    case ALGO_SELECTION: sort_selection(&c, head); break;
    case ALGO_BUBBLE:    sort_bubble(&c, head, l->count); break;
    case ALGO_INSERTION: head = sort_insertion(&c, head); break;
    case ALGO_MERGE:     head = sort_merge(&c, head, l->count); break;
    default:             head = sort_quick(&c, head, &dummy_tail); break;
    }

    /* rebatir prev, queue, bouclage */
    ListNode *prev = NULL, *cur = head;
    for (size_t i = 0; i < l->count; i++) {
        cur->prev = (l->type == LIST_DOUBLE) ? prev : NULL;
        prev = cur;
        cur = cur->next;
    }
    l->head = head;
    l->tail = l->use_tail ? prev : NULL;
    if (l->type == LIST_CIRCULAR) prev->next = head;

    if (stats) { stats->comparisons = c.comps; stats->assignments = c.assigns; }
    return LIST_OK;
}

int list_is_sorted(const List *l, SortOrder order)
{
    const ListNode *cur = l->head;
    for (size_t i = 0; i + 1 < l->count; i++, cur = cur->next) {
        if (order == ORDER_ASC  && cur->value > cur->next->value) return 0;
        if (order == ORDER_DESC && cur->value < cur->next->value) return 0;
    }
    return 1;
}
