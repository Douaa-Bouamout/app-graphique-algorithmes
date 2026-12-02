/* ============================================================
 *  sorts.c - Implementation des tris (pour int, float, char, double)
 *  Le code des algorithmes est ecrit une seule fois dans
 *  sort_template.h puis instancie pour chaque type.
 * ============================================================ */
#include <stdlib.h>
#include "sorts.h"

/* Concatenation de noms : XCAT(selection, int) -> selection_int */
#define CAT(a, b)  a##_##b
#define XCAT(a, b) CAT(a, b)

#define T   int
#define SUF int
#include "sort_template.h"
#undef T
#undef SUF

#define T   float
#define SUF float
#include "sort_template.h"
#undef T
#undef SUF

#define T   char
#define SUF char
#include "sort_template.h"
#undef T
#undef SUF

#define T   double
#define SUF double
#include "sort_template.h"
#undef T
#undef SUF

int sort_array(void *data, size_t n, DataType type,
               SortAlgo algo, SortOrder order, SortStats *stats)
{
    SortStats local;
    if (stats == NULL) stats = &local;
    stats->comparisons = 0;
    stats->assignments = 0;

    if (n == 0) return 0;               /* tableau vide : rien a faire */
    if (data == NULL) return -1;

    int desc = (order == ORDER_DESC);
    switch (type) {
    case TYPE_INT:    return run_int((int *)data, n, algo, desc, stats);
    case TYPE_FLOAT:  return run_float((float *)data, n, algo, desc, stats);
    case TYPE_CHAR:   return run_char((char *)data, n, algo, desc, stats);
    case TYPE_DOUBLE: return run_double((double *)data, n, algo, desc, stats);
    default:          return -1;
    }
}

size_t data_type_size(DataType t)
{
    switch (t) {
    case TYPE_INT:    return sizeof(int);
    case TYPE_FLOAT:  return sizeof(float);
    case TYPE_CHAR:   return sizeof(char);
    case TYPE_DOUBLE: return sizeof(double);
    default:          return 0;
    }
}

const char *sort_algo_id(SortAlgo a)
{
    static const char *ids[ALGO_COUNT] = {
        "selection", "insertion", "bulles", "fusion", "shell", "rapide"
    };
    return (a >= 0 && a < ALGO_COUNT) ? ids[a] : "?";
}

const char *sort_order_id(SortOrder o)
{
    return (o == ORDER_DESC) ? "decroissant" : "croissant";
}

const char *data_type_id(DataType t)
{
    static const char *ids[TYPE_COUNT] = { "int", "float", "char", "double" };
    return (t >= 0 && t < TYPE_COUNT) ? ids[t] : "?";
}
