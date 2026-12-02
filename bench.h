/* ============================================================
 *  bench.h - Mesure des temps d'execution et stockage des resultats
 * ============================================================ */
#ifndef BENCH_H
#define BENCH_H

#include <stddef.h>
#include "sorts.h"
#include "arrays.h"

/* Resultat d'une mesure (un algorithme, un tableau) */
typedef struct {
    SortAlgo   algo;
    DataType   type;
    InitConfig cfg;          /* a renseigner par l'appelant (non connu de bench_run) */
    SortOrder  order;
    size_t     n;            /* taille du tableau */
    int        repeats;      /* nombre de repetitions */
    double     time_avg;     /* temps moyen en secondes */
    double     time_min;     /* meilleur temps en secondes */
    unsigned long long comparisons;
    unsigned long long assignments;
    int        sorted_ok;    /* 1 si le tableau est bien trie apres le tri */
} BenchResult;

/* Temps courant en secondes (horloge haute resolution) */
double bench_now(void);

/* Mesure un tri sur une COPIE de 'src' (src n'est pas modifie).
 * Le tri est repete 'repeats' fois sur la meme copie initiale ;
 * seule la duree du tri est chronometree (pas la copie, pas la verification).
 * Retourne 0 si ok, -1 en cas d'erreur. */
int bench_run(const Array *src, SortAlgo algo, SortOrder order,
              int repeats, BenchResult *out);

/* ---------- Table de resultats (tableau dynamique) ---------- */
typedef struct {
    BenchResult *items;
    size_t count;
    size_t capacity;
} BenchTable;

void bench_table_init(BenchTable *t);
void bench_table_free(BenchTable *t);
void bench_table_clear(BenchTable *t);
int  bench_table_add(BenchTable *t, const BenchResult *r);   /* 0 = ok */

/* Exporte la table au format CSV (separateur ';'). 0 = ok, -1 = erreur. */
int  bench_table_export_csv(const BenchTable *t, const char *path);

#endif /* BENCH_H */
