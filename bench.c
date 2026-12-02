/* ============================================================
 *  bench.c - Chronometrage, repetitions, moyenne, table, export CSV
 * ============================================================ */
#ifndef _WIN32
#define _POSIX_C_SOURCE 199309L
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include "bench.h"

double bench_now(void)
{
#ifdef _WIN32
    static LARGE_INTEGER freq;
    LARGE_INTEGER c;
    if (freq.QuadPart == 0)
        QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart / (double)freq.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
#endif
}

int bench_run(const Array *src, SortAlgo algo, SortOrder order,
              int repeats, BenchResult *out)
{
    if (src == NULL || out == NULL || repeats < 1)
        return -1;

    memset(out, 0, sizeof *out);
    out->algo    = algo;
    out->type    = src->type;
    out->order   = order;
    out->n       = src->size;
    out->repeats = repeats;

    Array work = ARRAY_INIT;
    if (array_alloc(&work, src->type, src->size) != 0)
        return -1;

    size_t bytes = src->size * data_type_size(src->type);
    double total = 0.0, best = 1e300;
    SortStats st = { 0, 0 };

    for (int r = 0; r < repeats; r++) {
        /* copie identique du tableau initial (non chronometree) */
        if (bytes > 0)
            memcpy(work.data, src->data, bytes);

        double t0 = bench_now();
        int rc = sort_array(work.data, work.size, work.type, algo, order, &st);
        double t1 = bench_now();

        if (rc != 0) {
            array_free(&work);
            return -1;
        }
        double dt = t1 - t0;
        total += dt;
        if (dt < best) best = dt;
    }

    out->time_avg    = total / repeats;
    out->time_min    = best;
    out->comparisons = st.comparisons;
    out->assignments = st.assignments;
    out->sorted_ok   = array_is_sorted(&work, order);   /* hors chronometre */

    array_free(&work);
    return 0;
}

/* ---------- Table de resultats ---------- */

void bench_table_init(BenchTable *t)
{
    t->items = NULL;
    t->count = 0;
    t->capacity = 0;
}

void bench_table_free(BenchTable *t)
{
    free(t->items);
    bench_table_init(t);
}

void bench_table_clear(BenchTable *t)
{
    t->count = 0;
}

int bench_table_add(BenchTable *t, const BenchResult *r)
{
    if (t->count == t->capacity) {
        size_t newcap = (t->capacity == 0) ? 64 : t->capacity * 2;
        BenchResult *p = (BenchResult *)realloc(t->items, newcap * sizeof *p);
        if (p == NULL)
            return -1;                  /* l'ancienne table reste valide */
        t->items = p;
        t->capacity = newcap;
    }
    t->items[t->count++] = *r;
    return 0;
}

int bench_table_export_csv(const BenchTable *t, const char *path)
{
    FILE *f = fopen(path, "w");
    if (f == NULL)
        return -1;

    fprintf(f, "algorithme;type;configuration;ordre;n;repetitions;"
               "temps_moyen_s;temps_min_s;comparaisons;affectations;trie\n");
    for (size_t i = 0; i < t->count; i++) {
        const BenchResult *r = &t->items[i];
        fprintf(f, "%s;%s;%s;%s;%lu;%d;%.9f;%.9f;%llu;%llu;%s\n",
                sort_algo_id(r->algo), data_type_id(r->type),
                init_cfg_id(r->cfg), sort_order_id(r->order),
                (unsigned long)r->n, r->repeats,
                r->time_avg, r->time_min,
                r->comparisons, r->assignments,
                r->sorted_ok ? "oui" : "non");
    }
    int err = ferror(f);
    if (fclose(f) != 0) err = 1;
    return err ? -1 : 0;
}
