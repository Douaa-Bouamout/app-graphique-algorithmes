/* ============================================================
 *  list.h - Listes chainees (moteur, sans interface graphique)
 *
 *  Trois types dans une seule structure :
 *    LIST_SIMPLE   : simplement chainee   (next)
 *    LIST_DOUBLE   : doublement chainee   (next + prev, tete + queue)
 *    LIST_CIRCULAR : circulaire simple    (queue->next == tete)
 *
 *  Le noeud possede toujours un champ prev ; il reste NULL pour les
 *  listes simple et circulaire (seule la liste double l'utilise).
 *
 *  Pointeur de queue :
 *    - double et circulaire : la queue est toujours conservee.
 *    - simple : optionnel (use_tail). Sans queue, l'insertion a la fin
 *      doit parcourir toute la liste (cout O(n)), avec queue O(1).
 *
 *  Cout : chaque operation peut renvoyer (via "cost") le nombre de
 *  noeuds existants parcourus. 0 = acces direct (O(1)).
 *
 *  Positions : numerotees a partir de 0.
 * ============================================================ */
#ifndef LIST_H
#define LIST_H

#include <stddef.h>
#include "sorts.h"      /* SortAlgo, SortOrder, SortStats */

typedef enum { LIST_SIMPLE = 0, LIST_DOUBLE, LIST_CIRCULAR, LIST_TYPE_COUNT } ListType;

/* Codes de retour */
#define LIST_OK          0
#define LIST_ERR_MEM    (-1)   /* malloc a echoue            */
#define LIST_ERR_POS    (-2)   /* position invalide          */
#define LIST_ERR_NOTFOUND (-3) /* valeur absente             */
#define LIST_ERR_EMPTY  (-4)   /* liste vide                 */

#define LIST_MAX_ELEMENTS 1000 /* limite de securite (GUI)   */

typedef struct ListNode {
    int value;
    struct ListNode *next;
    struct ListNode *prev;      /* utilise seulement par LIST_DOUBLE */
} ListNode;

typedef struct {
    ListType  type;
    int       use_tail;         /* simple : 1 = on garde la queue */
    ListNode *head;
    ListNode *tail;             /* NULL si liste vide ou simple sans queue */
    size_t    count;
} List;

/* Initialise une liste vide. use_tail n'a d'effet que pour LIST_SIMPLE
 * (les autres types gardent toujours la queue). */
void list_init(List *l, ListType type, int use_tail);

/* Libere tous les noeuds, la liste redevient vide (type conserve). */
void list_clear(List *l);

/* Change le type : la liste est videe. */
void list_reset_type(List *l, ListType type, int use_tail);

/* Change l'option 'queue' d'une liste SIMPLE (sans effet sur les autres
 * types). Recalcule ou oublie le pointeur de queue. */
void list_set_use_tail(List *l, int use_tail);

/* Insertions. cost (peut etre NULL) = noeuds parcourus. */
int list_insert_head(List *l, int value, size_t *cost);
int list_insert_tail(List *l, int value, size_t *cost);
int list_insert_at(List *l, size_t pos, int value, size_t *cost);   /* 0..count */

/* Suppressions. */
int list_delete_at(List *l, size_t pos, size_t *cost);              /* 0..count-1 */
/* Supprime la 1ere occurrence ; renvoie LIST_OK et met la position
 * supprimee dans *pos_out (peut etre NULL), ou LIST_ERR_NOTFOUND. */
int list_delete_value(List *l, int value, size_t *pos_out, size_t *cost);

/* Recherche : renvoie la position (>= 0) ou LIST_ERR_NOTFOUND. */
long list_search(const List *l, int value, size_t *cost);

/* Copie les valeurs dans out (au plus max). Parcours borne par count :
 * jamais de boucle infinie, meme pour une liste circulaire.
 * backward != 0 : parcours de la queue vers la tete (liste double
 * seulement ; sinon renvoie 0). Renvoie le nombre de valeurs copiees. */
size_t list_to_array(const List *l, int *out, size_t max, int backward);

/* Remplit la liste avec n valeurs aleatoires dans [lo, hi] (liste videe
 * avant). Renvoie LIST_OK ou LIST_ERR_MEM. */
int list_fill_random(List *l, size_t n, int lo, int hi);

/* Verifie les invariants (chainage, count, queue, retour circulaire).
 * Renvoie 1 si la structure est coherente. Utilise par les tests. */
int list_check(const List *l);

/* Trie la liste en place (les noeuds eux-memes, pas un tableau).
 * Algorithmes : ALGO_SELECTION, ALGO_INSERTION, ALGO_BUBBLE, ALGO_MERGE,
 * ALGO_QUICK (ALGO_SHELL n'a pas de sens sur une liste : renvoie
 * LIST_ERR_ALGO). Fonctionne pour les 3 types ; chainage prev, queue et
 * bouclage circulaire sont rebatis a la fin.
 * Mesures (stats peut etre NULL) :
 *   comparisons = comparaisons de deux valeurs
 *   assignments = ecritures : un echange de valeurs = 3, un noeud
 *                 rattache (insertion, fusion, rapide) = 1 */
#define LIST_ERR_ALGO (-5)
int list_sort(List *l, SortAlgo algo, SortOrder order, SortStats *stats);

/* 1 si les valeurs sont dans l'ordre demande. */
int list_is_sorted(const List *l, SortOrder order);

/* Nom ASCII du type ("simple", "double", "circular") */
const char *list_type_id(ListType t);

#endif /* LIST_H */
