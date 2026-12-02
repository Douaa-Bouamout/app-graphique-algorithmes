/* ============================================================
 *  arrays.h - Tableaux : creation, generation, saisie manuelle
 *
 *  Un 'Array' contient les donnees (void *) et leur type.
 *  Toujours initialiser avec ARRAY_INIT et liberer avec array_free().
 * ============================================================ */
#ifndef ARRAYS_H
#define ARRAYS_H

#include <stddef.h>
#include "sorts.h"

/* Configuration initiale d'un tableau genere */
typedef enum {
    INIT_RANDOM = 0,     /* aleatoire */
    INIT_SORTED,         /* deja trie (croissant) */
    INIT_REVERSED,       /* trie en ordre decroissant */
    INIT_COUNT
} InitConfig;

/* Tableau de 'size' elements de type 'type' (data == NULL si vide) */
typedef struct {
    DataType type;
    size_t   size;
    void    *data;
} Array;

#define ARRAY_INIT { TYPE_INT, 0, NULL }

/* Nombre maximal de valeurs acceptees en saisie manuelle */
#define MAX_MANUAL_VALUES 1000

/* Alloue (mise a zero) un tableau de n elements. 0 = ok, -1 = erreur.
 * L'ancien contenu de 'arr' n'est PAS libere : voir array_free. */
int  array_alloc(Array *arr, DataType type, size_t n);

/* Libere les donnees et remet le tableau a l'etat vide */
void array_free(Array *arr);

/* Genere un tableau de n elements (l'ancien contenu est libere).
 * n = 0 donne un tableau vide. 0 = ok, -1 = erreur. */
int  array_generate(Array *arr, DataType type, size_t n, InitConfig cfg);

/* Copie src dans dst (l'ancien contenu de dst est libere). 0 = ok */
int  array_copy(Array *dst, const Array *src);

/* Vrai (1) si le tableau est trie dans l'ordre donne (vide ou 1 element : vrai) */
int  array_is_sorted(const Array *arr, SortOrder order);

/* Texte "1, 2, 3, ..." (au plus max_items elements, puis "...").
 * Chaine allouee avec malloc : l'appelant doit la liberer avec free().
 * Retourne NULL si l'allocation echoue. */
char *array_to_string(const Array *arr, size_t max_items);

/* ---------- Saisie manuelle ---------- */
typedef enum {
    PARSE_OK = 0,
    PARSE_EMPTY,        /* aucune valeur saisie */
    PARSE_BAD_TOKEN,    /* une valeur est invalide (voir token_index / token) */
    PARSE_TOO_MANY,     /* plus de MAX_MANUAL_VALUES valeurs */
    PARSE_ALLOC         /* memoire insuffisante */
} ParseStatus;

typedef struct {
    ParseStatus status;
    int  token_index;   /* position (a partir de 1) de la valeur invalide */
    char token[32];     /* texte de la valeur invalide */
} ParseResult;

/* Lit des valeurs separees par espaces, virgules ou points-virgules.
 * Pour float/double, le separateur decimal est le point.
 * Pour char, chaque valeur est un seul caractere visible.
 * Si le statut n'est pas PARSE_OK, 'arr' n'est pas modifie. */
ParseResult array_parse(Array *arr, DataType type, const char *text);

/* Identifiant texte de la configuration (export CSV) */
const char *init_cfg_id(InitConfig c);

#endif /* ARRAYS_H */
