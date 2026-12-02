/* ============================================================
 *  selftest.c - Tests automatiques (jeux de tests minimaux du TP)
 *  Messages ASCII uniquement (console Windows).
 * ============================================================ */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "selftest.h"
#include "sorts.h"
#include "arrays.h"
#include "bench.h"
#include "list.h"
#include "bst.h"

static int g_pass = 0, g_fail = 0;

#define CHECK(cond, ...)                                  \
    do {                                                  \
        if (cond) { g_pass++; }                           \
        else { g_fail++; printf("  [ECHEC] "); printf(__VA_ARGS__); printf("\n"); } \
    } while (0)

/* ---------- Tri de reference (qsort) ---------- */
static int cmp_int(const void *a, const void *b)
{ int x = *(const int *)a, y = *(const int *)b; return (x > y) - (x < y); }
static int cmp_float(const void *a, const void *b)
{ float x = *(const float *)a, y = *(const float *)b; return (x > y) - (x < y); }
static int cmp_char(const void *a, const void *b)
{ char x = *(const char *)a, y = *(const char *)b; return (x > y) - (x < y); }
static int cmp_double(const void *a, const void *b)
{ double x = *(const double *)a, y = *(const double *)b; return (x > y) - (x < y); }

static void reference_sort(Array *a, SortOrder order)
{
    int (*cmp)(const void *, const void *) = cmp_int;
    switch (a->type) {
    case TYPE_FLOAT:  cmp = cmp_float;  break;
    case TYPE_CHAR:   cmp = cmp_char;   break;
    case TYPE_DOUBLE: cmp = cmp_double; break;
    default: break;
    }
    size_t sz = data_type_size(a->type);
    qsort(a->data, a->size, sz, cmp);
    if (order == ORDER_DESC) {                 /* inversion de l'ordre */
        char tmp[16];
        char *p = (char *)a->data;
        for (size_t i = 0, j = a->size; i + 1 < j; i++, j--) {
            memcpy(tmp, p + i * sz, sz);
            memcpy(p + i * sz, p + (j - 1) * sz, sz);
            memcpy(p + (j - 1) * sz, tmp, sz);
        }
    }
}

/* ---------- Test 1 : jeu du TP [7, 2, 9, 2, -1] ---------- */
static void test_tp_example(void)
{
    printf("Test 1 : tableau [7, 2, 9, 2, -1] (6 tris, croissant et decroissant)\n");
    const int src[5]  = { 7, 2, 9, 2, -1 };
    const int asc[5]  = { -1, 2, 2, 7, 9 };
    const int desc[5] = { 9, 7, 2, 2, -1 };

    for (int a = 0; a < ALGO_COUNT; a++) {
        for (int o = 0; o < 2; o++) {
            int v[5];
            memcpy(v, src, sizeof v);
            int rc = sort_array(v, 5, TYPE_INT, (SortAlgo)a, (SortOrder)o, NULL);
            const int *exp = (o == ORDER_ASC) ? asc : desc;
            CHECK(rc == 0 && memcmp(v, exp, sizeof v) == 0,
                  "%s %s : resultat incorrect", sort_algo_id((SortAlgo)a),
                  sort_order_id((SortOrder)o));
        }
    }
}

/* ---------- Test 2 : tableaux vide et a un element ---------- */
static void test_small(void)
{
    printf("Test 2 : tableau vide, 1 element, 2 elements\n");
    for (int a = 0; a < ALGO_COUNT; a++) {
        SortStats st;
        int one = 42;
        CHECK(sort_array(NULL, 0, TYPE_INT, (SortAlgo)a, ORDER_ASC, &st) == 0,
              "%s : tableau vide refuse", sort_algo_id((SortAlgo)a));
        CHECK(sort_array(&one, 1, TYPE_INT, (SortAlgo)a, ORDER_ASC, &st) == 0 && one == 42,
              "%s : tableau a 1 element modifie", sort_algo_id((SortAlgo)a));
        int two[2] = { 5, 3 };
        CHECK(sort_array(two, 2, TYPE_INT, (SortAlgo)a, ORDER_ASC, &st) == 0
              && two[0] == 3 && two[1] == 5,
              "%s : tableau a 2 elements", sort_algo_id((SortAlgo)a));
    }
    Array e = ARRAY_INIT;
    CHECK(array_generate(&e, TYPE_INT, 0, INIT_RANDOM) == 0 && e.size == 0 && e.data == NULL,
          "generation d'un tableau de taille 0");
    CHECK(array_is_sorted(&e, ORDER_ASC) == 1, "tableau vide considere trie");
    array_free(&e);
}

/* ---------- Test 3 : 4 types x 3 configurations x 6 tris x 2 ordres ---------- */
static void test_all_combinations(void)
{
    printf("Test 3 : 4 types x 3 configurations x 6 tris x 2 ordres (n = 300)\n");
    for (int t = 0; t < TYPE_COUNT; t++) {
        for (int c = 0; c < INIT_COUNT; c++) {
            Array src = ARRAY_INIT;
            if (array_generate(&src, (DataType)t, 300, (InitConfig)c) != 0) {
                CHECK(0, "generation impossible (%s)", data_type_id((DataType)t));
                continue;
            }
            for (int o = 0; o < 2; o++) {
                Array ref = ARRAY_INIT;
                array_copy(&ref, &src);
                reference_sort(&ref, (SortOrder)o);
                for (int a = 0; a < ALGO_COUNT; a++) {
                    Array w = ARRAY_INIT;
                    array_copy(&w, &src);
                    int rc = sort_array(w.data, w.size, w.type, (SortAlgo)a, (SortOrder)o, NULL);
                    CHECK(rc == 0 && memcmp(w.data, ref.data, w.size * data_type_size(w.type)) == 0
                          && array_is_sorted(&w, (SortOrder)o),
                          "%s / %s / %s / %s", data_type_id((DataType)t),
                          init_cfg_id((InitConfig)c), sort_algo_id((SortAlgo)a),
                          sort_order_id((SortOrder)o));
                    array_free(&w);
                }
                array_free(&ref);
            }
            array_free(&src);
        }
    }
}

/* ---------- Test 4 : compteurs (valeurs theoriques) ---------- */
static void test_counters(void)
{
    printf("Test 4 : compteurs de comparaisons (n = 100)\n");
    Array sorted = ARRAY_INIT;
    array_generate(&sorted, TYPE_INT, 100, INIT_SORTED);
    SortStats st;

    int *w = (int *)malloc(100 * sizeof(int));
    if (w == NULL) { CHECK(0, "allocation"); array_free(&sorted); return; }

    memcpy(w, sorted.data, 100 * sizeof(int));
    sort_array(w, 100, TYPE_INT, ALGO_SELECTION, ORDER_ASC, &st);
    CHECK(st.comparisons == 4950ULL, "selection : %llu comparaisons (attendu 4950)", st.comparisons);

    memcpy(w, sorted.data, 100 * sizeof(int));
    sort_array(w, 100, TYPE_INT, ALGO_INSERTION, ORDER_ASC, &st);
    CHECK(st.comparisons == 99ULL, "insertion sur trie : %llu comparaisons (attendu 99)", st.comparisons);

    memcpy(w, sorted.data, 100 * sizeof(int));
    sort_array(w, 100, TYPE_INT, ALGO_BUBBLE, ORDER_ASC, &st);
    CHECK(st.comparisons == 99ULL, "bulles sur trie : %llu comparaisons (attendu 99)", st.comparisons);

    free(w);
    array_free(&sorted);
}

/* ---------- Test 5 : saisie manuelle ---------- */
static void test_parse(void)
{
    printf("Test 5 : saisie manuelle\n");
    Array a = ARRAY_INIT;
    ParseResult r;

    r = array_parse(&a, TYPE_INT, "7 2 9 2 -1");
    CHECK(r.status == PARSE_OK && a.size == 5 && ((int *)a.data)[4] == -1, "int valide");

    r = array_parse(&a, TYPE_INT, "1, 2; 3");
    CHECK(r.status == PARSE_OK && a.size == 3, "separateurs , et ;");

    r = array_parse(&a, TYPE_INT, "4 5 abc 6");
    CHECK(r.status == PARSE_BAD_TOKEN && r.token_index == 3 && strcmp(r.token, "abc") == 0,
          "valeur invalide signalee (position 3)");
    CHECK(a.size == 3, "tableau inchange apres erreur");

    r = array_parse(&a, TYPE_INT, "   ");
    CHECK(r.status == PARSE_EMPTY, "saisie vide");

    r = array_parse(&a, TYPE_INT, "3000000000");
    CHECK(r.status == PARSE_BAD_TOKEN, "entier hors limites");

    r = array_parse(&a, TYPE_DOUBLE, "1.5 2.25 -3");
    CHECK(r.status == PARSE_OK && a.size == 3 && ((double *)a.data)[1] == 2.25, "double valide");

    r = array_parse(&a, TYPE_FLOAT, "1.5 nan");
    CHECK(r.status == PARSE_BAD_TOKEN, "nan refuse");

    r = array_parse(&a, TYPE_CHAR, "d a c b");
    CHECK(r.status == PARSE_OK && a.size == 4 && ((char *)a.data)[0] == 'd', "char valide");

    r = array_parse(&a, TYPE_CHAR, "a bc");
    CHECK(r.status == PARSE_BAD_TOKEN && r.token_index == 2, "char : plusieurs caracteres refuse");

    char *s = array_to_string(&a, 3);
    CHECK(s != NULL && strcmp(s, "d, a, c, ...") == 0, "affichage tronque : %s", s ? s : "(null)");
    free(s);

    array_free(&a);
}

/* ---------- Test 6 : mesure ---------- */
static void test_bench(void)
{
    printf("Test 6 : mesure des temps et export CSV\n");
    Array src = ARRAY_INIT;
    array_generate(&src, TYPE_INT, 2000, INIT_RANDOM);

    BenchTable tab;
    bench_table_init(&tab);
    for (int a = 0; a < ALGO_COUNT; a++) {
        BenchResult r;
        int rc = bench_run(&src, (SortAlgo)a, ORDER_ASC, 5, &r);
        CHECK(rc == 0 && r.sorted_ok && r.time_avg >= 0.0 && r.comparisons > 0,
              "bench %s", sort_algo_id((SortAlgo)a));
        r.cfg = INIT_RANDOM;
        CHECK(bench_table_add(&tab, &r) == 0, "ajout a la table");
        printf("    %-10s n=%lu  moyenne=%.6f s  comp=%llu  aff=%llu\n",
               sort_algo_id((SortAlgo)a), (unsigned long)r.n, r.time_avg,
               r.comparisons, r.assignments);
    }
    CHECK(tab.count == ALGO_COUNT, "table : %lu lignes", (unsigned long)tab.count);
    CHECK(bench_table_export_csv(&tab, "selftest_resultats.csv") == 0, "export CSV");
    CHECK(array_is_sorted(&src, ORDER_ASC) == 0, "le tableau source n'a pas ete modifie");

    bench_table_free(&tab);
    array_free(&src);
}


/* ---------- Tests des listes chainees ---------- */
static int la(const List *l, int *buf, size_t max, int back)
{ return (int)list_to_array(l, buf, max, back); }

static int same(const List *l, const int *exp, size_t n, int back)
{
    int buf[64];
    if (!list_check(l)) return 0;
    if (l->count != n) return 0;
    if ((size_t)la(l, buf, 64, back) != n) return 0;
    return n == 0 || memcmp(buf, exp, n * sizeof(int)) == 0;
}

static void test_list_type(ListType t, int use_tail)
{
    const char *nm = list_type_id(t);
    List l; list_init(&l, t, use_tail);
    size_t cost;

    /* liste vide */
    CHECK(list_check(&l) && l.count == 0, "%s: liste vide init", nm);
    CHECK(list_search(&l, 5, NULL) == LIST_ERR_NOTFOUND, "%s: recherche dans liste vide", nm);
    CHECK(list_delete_at(&l, 0, NULL) == LIST_ERR_EMPTY, "%s: suppression liste vide", nm);
    CHECK(list_delete_value(&l, 1, NULL, NULL) == LIST_ERR_EMPTY, "%s: suppr. valeur liste vide", nm);

    /* insertion dans une liste vide + un seul noeud */
    CHECK(list_insert_tail(&l, 10, NULL) == LIST_OK, "%s: insertion liste vide", nm);
    { int e[] = {10}; CHECK(same(&l, e, 1, 0), "%s: un seul noeud", nm); }
    if (t == LIST_CIRCULAR)
        CHECK(l.head->next == l.head, "%s: un noeud boucle sur lui-meme", nm);
    CHECK(list_delete_at(&l, 0, NULL) == LIST_OK && l.count == 0 && list_check(&l),
          "%s: suppression du seul noeud", nm);

    /* construction 1 2 3 4 5 */
    for (int i = 3; i <= 5; i++) list_insert_tail(&l, i, NULL);
    list_insert_head(&l, 2, NULL);
    list_insert_head(&l, 1, NULL);
    { int e[] = {1,2,3,4,5}; CHECK(same(&l, e, 5, 0), "%s: construction 1..5", nm); }

    /* insertion a une position */
    CHECK(list_insert_at(&l, 2, 99, NULL) == LIST_OK, "%s: insertion pos 2", nm);
    { int e[] = {1,2,99,3,4,5}; CHECK(same(&l, e, 6, 0), "%s: apres insertion pos 2", nm); }
    CHECK(list_insert_at(&l, 6, 77, NULL) == LIST_OK, "%s: insertion pos = count (fin)", nm);
    CHECK(list_insert_at(&l, 0, 66, NULL) == LIST_OK, "%s: insertion pos 0 (debut)", nm);
    { int e[] = {66,1,2,99,3,4,5,77}; CHECK(same(&l, e, 8, 0), "%s: apres insertions bords", nm); }
    CHECK(list_insert_at(&l, 9, 1, NULL) == LIST_ERR_POS, "%s: position invalide refusee", nm);
    CHECK(l.count == 8 && list_check(&l), "%s: liste intacte apres erreur", nm);

    /* recherche */
    cost = 0;
    CHECK(list_search(&l, 99, &cost) == 3 && cost == 4, "%s: recherche 99 -> pos 3 (cout %lu)", nm, (unsigned long)cost);
    cost = 0;
    CHECK(list_search(&l, 1234, &cost) == LIST_ERR_NOTFOUND && cost == 8, "%s: valeur absente (cout %lu)", nm, (unsigned long)cost);

    /* suppression tete, queue, milieu */
    CHECK(list_delete_at(&l, 0, NULL) == LIST_OK, "%s: suppression tete", nm);
    CHECK(list_delete_at(&l, l.count - 1, NULL) == LIST_OK, "%s: suppression queue", nm);
    { int e[] = {1,2,99,3,4,5}; CHECK(same(&l, e, 6, 0), "%s: apres tete+queue", nm); }
    { size_t p = 99; CHECK(list_delete_value(&l, 99, &p, NULL) == LIST_OK && p == 2, "%s: suppression par valeur", nm); }
    { int e[] = {1,2,3,4,5}; CHECK(same(&l, e, 5, 0), "%s: apres suppression valeur", nm); }
    CHECK(list_delete_value(&l, 42, NULL, NULL) == LIST_ERR_NOTFOUND, "%s: suppression valeur absente", nm);
    CHECK(list_delete_at(&l, 5, NULL) == LIST_ERR_POS, "%s: suppression pos invalide", nm);

    /* doublons : on supprime la 1ere occurrence */
    list_insert_tail(&l, 3, NULL);
    { size_t p = 99; list_delete_value(&l, 3, &p, NULL); CHECK(p == 2, "%s: doublon -> 1ere occurrence", nm); }
    { int e[] = {1,2,4,5,3}; CHECK(same(&l, e, 5, 0), "%s: apres doublon", nm); }

    /* parcours arriere */
    if (t == LIST_DOUBLE) {
        int e[] = {3,5,4,2,1};
        CHECK(same(&l, e, 5, 1), "%s: parcours arriere", nm);
    } else {
        int b[8];
        CHECK(list_to_array(&l, b, 8, 1) == 0, "%s: pas de parcours arriere", nm);
    }

    /* circulaire : parcours borne, retour a la tete */
    if (t == LIST_CIRCULAR) {
        int b[8];
        CHECK(l.tail->next == l.head, "circular: queue -> tete");
        CHECK(list_to_array(&l, b, 8, 0) == 5, "circular: parcours complet = count");
        ListNode *c = l.head;
        for (size_t i = 0; i < l.count; i++) c = c->next;
        CHECK(c == l.head, "circular: apres count pas on revient a la tete");
    }

    /* couts d'insertion */
    list_clear(&l);
    for (int i = 0; i < 10; i++) list_insert_tail(&l, i, NULL);
    cost = 0; list_insert_head(&l, -1, &cost);
    CHECK(cost == 0, "%s: insertion tete cout 0", nm);
    cost = 0; list_insert_tail(&l, 100, &cost);
    if (t == LIST_SIMPLE && !use_tail)
        CHECK(cost == 11, "simple sans queue: insertion fin cout %lu (attendu 11)", (unsigned long)cost);
    else
        CHECK(cost == 0, "%s: insertion fin cout 0 (queue gardee)", nm);

    /* changement de l'option queue (liste simple) */
    if (t == LIST_SIMPLE) {
        list_set_use_tail(&l, 0);
        CHECK(list_check(&l) && l.tail == NULL, "simple: oubli de la queue");
        list_set_use_tail(&l, 1);
        CHECK(list_check(&l) && l.tail != NULL && l.tail->value == 100, "simple: queue recalculee");
        list_set_use_tail(&l, use_tail);
    }

    /* vider */
    list_clear(&l);
    CHECK(l.count == 0 && l.head == NULL && list_check(&l), "%s: vidage", nm);
    list_clear(&l);                                  /* double vidage sans danger */
    CHECK(list_check(&l), "%s: double vidage", nm);

    /* aleatoire + coherence */
    CHECK(list_fill_random(&l, 50, 0, 9) == LIST_OK && l.count == 50 && list_check(&l),
          "%s: remplissage aleatoire", nm);
    list_clear(&l);
}

static void test_lists(void)
{
    printf("-- listes chainees --\n");
    test_list_type(LIST_SIMPLE, 0);
    test_list_type(LIST_SIMPLE, 1);
    test_list_type(LIST_DOUBLE, 1);
    test_list_type(LIST_CIRCULAR, 1);

    /* stress : suites d'operations aleatoires, structure toujours coherente */
    for (int t = 0; t < LIST_TYPE_COUNT; t++) {
        List l; list_init(&l, (ListType)t, t == LIST_SIMPLE ? 0 : 1);
        int ok = 1;
        srand(12345 + t);
        for (int i = 0; i < 2000 && ok; i++) {
            int op = rand() % 5, v = rand() % 20;
            size_t n = l.count;
            switch (op) {
            case 0: list_insert_head(&l, v, NULL); break;
            case 1: list_insert_tail(&l, v, NULL); break;
            case 2: list_insert_at(&l, n ? (size_t)rand() % (n + 1) : 0, v, NULL); break;
            case 3: if (n) list_delete_at(&l, (size_t)rand() % n, NULL); break;
            default: list_delete_value(&l, v, NULL, NULL); break;
            }
            if (!list_check(&l)) ok = 0;
        }
        CHECK(ok, "stress liste type %d", t);
        list_clear(&l);
    }
}

/* ---------- Tests de l'arbre binaire de recherche ---------- */
static int bst_eq(const Bst *t, BstTravKind k, const int *e, size_t n)
{
    int b[64];
    long r = bst_traverse(t, k, b, 64);
    return r == (long)n && (n == 0 || memcmp(b, e, n * sizeof(int)) == 0);
}

/* ---------- Tri des listes chainees ---------- */
static void test_list_sort(void)
{
    static const SortAlgo algos[5] = { ALGO_SELECTION, ALGO_INSERTION, ALGO_BUBBLE, ALGO_MERGE, ALGO_QUICK };
    int ref[80], got[80];
    srand(77);
    for (int ty = 0; ty < LIST_TYPE_COUNT; ty++) {
        for (int tail = 0; tail < 2; tail++) {
            if (ty != LIST_SIMPLE && tail) continue;
            for (int a = 0; a < 5; a++) for (int o = 0; o < 2; o++) {
                for (int n = 0; n <= 60; n += (n < 8 ? 1 : 13)) {
                    List l; list_init(&l, (ListType)ty, tail);
                    for (int i = 0; i < n; i++) {
                        int v = rand() % 15 - 7;                 /* beaucoup de doublons */
                        ref[i] = v;
                        list_insert_tail(&l, v, NULL);
                    }
                    qsort(ref, (size_t)n, sizeof(int), cmp_int);
                    if (o == 1)
                        for (int i = 0; i < n / 2; i++) { int t = ref[i]; ref[i] = ref[n-1-i]; ref[n-1-i] = t; }
                    SortStats st;
                    int rc = list_sort(&l, algos[a], (SortOrder)o, &st);
                    size_t got_n = list_to_array(&l, got, 80, 0);
                    CHECK(rc == LIST_OK && list_check(&l) && l.count == (size_t)n &&
                          got_n == (size_t)n && memcmp(got, ref, (size_t)n * sizeof(int)) == 0 &&
                          list_is_sorted(&l, (SortOrder)o),
                          "tri liste type=%d algo=%d ordre=%d n=%d", ty, a, o, n);
                    if (ty == LIST_DOUBLE && n > 1) {            /* prev coherents : retour arriere */
                        size_t b = list_to_array(&l, got, 80, 1);
                        int ok = (b == (size_t)n);
                        for (int i = 0; ok && i < n; i++) ok = got[i] == ref[n-1-i];
                        CHECK(ok, "tri liste double : parcours arriere algo=%d n=%d", a, n);
                    }
                    list_clear(&l);
                }
            }
        }
    }
    /* compteurs connus */
    {
        List l; list_init(&l, LIST_SIMPLE, 1); SortStats st;
        for (int i = 1; i <= 10; i++) list_insert_tail(&l, i, NULL);
        list_sort(&l, ALGO_SELECTION, ORDER_ASC, &st);
        CHECK(st.comparisons == 45 && st.assignments == 0, "selection liste triee : 45 comparaisons, 0 echange");
        list_sort(&l, ALGO_BUBBLE, ORDER_ASC, &st);
        CHECK(st.comparisons == 9 && st.assignments == 0, "bulles liste triee : n-1 comparaisons");
        list_sort(&l, ALGO_BUBBLE, ORDER_DESC, &st);
        CHECK(st.comparisons == 45 && st.assignments == 135, "bulles liste inversee : 45 comparaisons, 45 echanges");
        CHECK(list_sort(&l, ALGO_SHELL, ORDER_ASC, &st) == LIST_ERR_ALGO, "shell refuse sur liste");
        list_clear(&l);
    }
}

static void test_bst(void)
{
    printf("-- arbres binaires de recherche --\n");
    Bst t; bst_init(&t);
    BstDelCase c; int s = 0;

    /* arbre vide */
    CHECK(bst_height(&t) == 0 && bst_leaves(&t) == 0 && bst_check(&t), "abr: arbre vide");
    CHECK(!bst_search(&t, 1, NULL, 0, NULL), "abr: recherche dans arbre vide");
    CHECK(bst_delete(&t, 1, NULL, NULL, NULL) == BST_ERR_EMPTY, "abr: suppression arbre vide");
    CHECK(bst_eq(&t, BST_LEVEL, NULL, 0) && bst_eq(&t, BST_IN, NULL, 0), "abr: parcours arbre vide");

    /* construction + doublon + 4 parcours */
    int keys[] = {50,30,70,20,40,60,80,35,45};
    for (int i = 0; i < 9; i++) bst_insert(&t, keys[i], NULL);
    CHECK(bst_insert(&t, 40, NULL) == BST_ERR_DUP && t.count == 9, "abr: doublon refuse");
    { int e[] = {50,30,20,40,35,45,70,60,80}; CHECK(bst_eq(&t, BST_PRE, e, 9), "abr: prefixe"); }
    { int e[] = {20,30,35,40,45,50,60,70,80}; CHECK(bst_eq(&t, BST_IN, e, 9), "abr: infixe"); }
    { int e[] = {20,35,45,40,30,60,80,70,50}; CHECK(bst_eq(&t, BST_POST, e, 9), "abr: postfixe"); }
    { int e[] = {50,30,70,20,40,60,80,35,45}; CHECK(bst_eq(&t, BST_LEVEL, e, 9), "abr: largeur"); }
    CHECK(bst_height(&t) == 4 && bst_leaves(&t) == 5, "abr: hauteur 4, 5 feuilles");

    /* recherche : chemin, cle absente */
    int p[16]; size_t pl = 0;
    CHECK(bst_search(&t, 35, p, 16, &pl) && pl == 4 && p[0] == 50 && p[3] == 35, "abr: chemin vers 35");
    CHECK(!bst_search(&t, 99, p, 16, &pl) && pl == 3, "abr: cle absente");

    /* suppression : feuille, un enfant, deux enfants */
    CHECK(bst_delete(&t, 35, &c, &s, NULL) == BST_OK && c == BST_DEL_LEAF && bst_check(&t), "abr: suppression feuille");
    CHECK(bst_delete(&t, 40, &c, &s, NULL) == BST_OK && c == BST_DEL_ONE_CHILD && bst_check(&t), "abr: suppression un enfant");
    CHECK(bst_delete(&t, 50, &c, &s, NULL) == BST_OK && c == BST_DEL_TWO_CHILDREN && s == 60
          && t.root->key == 60 && bst_check(&t), "abr: suppression deux enfants (racine)");
    CHECK(bst_delete(&t, 12345, &c, &s, NULL) == BST_ERR_NOTFOUND, "abr: suppression cle absente");
    bst_clear(&t);

    /* cles deja ordonnees : arbre degenere */
    for (int i = 1; i <= 10; i++) bst_insert(&t, i, NULL);
    CHECK(bst_height(&t) == 10 && bst_leaves(&t) == 1 && bst_check(&t), "abr: cles ordonnees (degenere)");
    bst_clear(&t);

    /* un seul noeud */
    bst_insert(&t, 5, NULL);
    CHECK(bst_height(&t) == 1 && bst_leaves(&t) == 1, "abr: un seul noeud");
    CHECK(bst_delete(&t, 5, &c, NULL, NULL) == BST_OK && t.root == NULL && t.count == 0, "abr: suppression du seul noeud");

    /* stress contre un modele */
    srand(7);
    size_t n = 0; int ok = 1;
    for (int i = 0; i < 3000 && ok; i++) {
        int k = rand() % 200;
        if (rand() % 2) { if (bst_insert(&t, k, NULL) == BST_OK) { n++; } }
        else            { if (bst_delete(&t, k, NULL, NULL, NULL) == BST_OK) { n--; } }
        if (!bst_check(&t) || t.count != n) ok = 0;
    }
    CHECK(ok, "abr: stress insertions/suppressions");
    bst_clear(&t);
    CHECK(bst_fill_random(&t, 30, 0, 99) == BST_OK && t.count == 30 && bst_check(&t), "abr: remplissage aleatoire");
    bst_clear(&t);
}

int selftest_run(void)
{
    g_pass = g_fail = 0;
    printf("=== Tests automatiques - Etape 3 ===\n");
    test_tp_example();
    test_small();
    test_all_combinations();
    test_counters();
    test_parse();
    test_bench();
    test_lists();
    test_list_sort();
    test_bst();
    printf("=== Resultat : %d reussis, %d echoues ===\n", g_pass, g_fail);
    fflush(stdout);
    return g_fail;
}
