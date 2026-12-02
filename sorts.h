/* ============================================================
 *  sorts.h - Les 6 algorithmes de tri (independants de l'interface)
 *
 *  Algorithmes : selection, insertion, bulles, fusion, Shell, rapide
 *  Types       : int, float, char, double
 *  Ordre       : croissant ou decroissant
 *  Mesures     : nombre de comparaisons et d'affectations
 * ============================================================ */
#ifndef SORTS_H
#define SORTS_H

#include <stddef.h>

/* Type des elements du tableau */
typedef enum {
    TYPE_INT = 0,
    TYPE_FLOAT,
    TYPE_CHAR,
    TYPE_DOUBLE,
    TYPE_COUNT
} DataType;

/* Algorithme de tri */
typedef enum {
    ALGO_SELECTION = 0,
    ALGO_INSERTION,
    ALGO_BUBBLE,
    ALGO_MERGE,
    ALGO_SHELL,
    ALGO_QUICK,
    ALGO_COUNT
} SortAlgo;

/* Ordre du tri */
typedef enum {
    ORDER_ASC = 0,
    ORDER_DESC
} SortOrder;

/* Compteurs remplis pendant le tri
 * - comparisons : nombre de comparaisons entre deux elements
 * - assignments : nombre d'affectations d'elements
 *                 (un echange compte pour 3 affectations) */
typedef struct {
    unsigned long long comparisons;
    unsigned long long assignments;
} SortStats;

/* Trie le tableau 'data' de 'n' elements du type 'type'.
 * 'stats' peut etre NULL.
 * Retourne 0 si tout va bien, -1 en cas d'erreur
 * (parametre invalide ou allocation impossible pour le tri fusion). */
int sort_array(void *data, size_t n, DataType type,
               SortAlgo algo, SortOrder order, SortStats *stats);

/* Taille en octets d'un element du type donne */
size_t data_type_size(DataType t);

/* Identifiants texte (utilises pour l'export CSV) */
const char *sort_algo_id(SortAlgo a);
const char *sort_order_id(SortOrder o);
const char *data_type_id(DataType t);

#endif /* SORTS_H */
