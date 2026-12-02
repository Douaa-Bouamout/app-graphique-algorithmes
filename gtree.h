/* ============================================================
 *  gtree.h - Arbre general (n-aire), moteur sans interface
 *
 *  Chaque noeud a un nombre quelconque d'enfants, representes par
 *  la methode "premier enfant / frere suivant" :
 *      child   -> premier enfant
 *      sibling -> frere suivant (meme parent)
 *  Les cles sont uniques. Hauteur = nombre de niveaux (vide = 0).
 *  Les parcours reutilisent BstTravKind (bst.h) ; l'infixe n'a pas
 *  de sens pour un arbre general (GTREE_ERR_UNSUPPORTED).
 * ============================================================ */
#ifndef GTREE_H
#define GTREE_H

#include <stddef.h>
#include "bst.h"

#define GTREE_ERR_PARENT      (-5)   /* parent introuvable          */
#define GTREE_ERR_UNSUPPORTED (-6)   /* parcours non defini         */

typedef struct GenNode {
    int key;
    struct GenNode *child;     /* premier enfant */
    struct GenNode *sibling;   /* frere suivant  */
} GenNode;

typedef struct {
    GenNode *root;
    size_t count;
} GenTree;

void gtree_init(GenTree *t);
void gtree_clear(GenTree *t);

/* Ajoute 'key' comme DERNIER enfant de 'parent_key'. Arbre vide : la cle
 * devient la racine (parent_key ignore). Renvoie BST_OK, BST_ERR_DUP,
 * GTREE_ERR_PARENT ou BST_ERR_MEM. cost = noeuds visites. */
int gtree_add(GenTree *t, int parent_key, int key, size_t *cost);

/* Supprime le noeud et TOUT son sous-arbre. *removed = nombre de noeuds
 * supprimes. Renvoie BST_OK, BST_ERR_NOTFOUND ou BST_ERR_EMPTY. */
int gtree_delete(GenTree *t, int key, size_t *removed, size_t *cost);

/* Recherche en profondeur (prefixe). visited recoit les cles dans l'ordre
 * de visite, jusqu'a la cle cherchee incluse (au plus max).
 * *n_visited = nombre de noeuds visites. Renvoie 1 si trouvee. */
int gtree_search(const GenTree *t, int key, int *visited, size_t max, size_t *n_visited);

/* Parcours BST_PRE, BST_POST ou BST_LEVEL. Renvoie le nombre de cles
 * copiees, GTREE_ERR_UNSUPPORTED (BST_IN) ou BST_ERR_MEM. */
long gtree_traverse(const GenTree *t, BstTravKind kind, int *out, size_t max);

size_t gtree_height(const GenTree *t);
size_t gtree_leaves(const GenTree *t);
size_t gtree_max_degree(const GenTree *t);     /* plus grand nombre d'enfants */

/* Construit par niveaux : le i-eme element (i >= 1) devient enfant du
 * noeud (i-1)/fanout. Les doublons sont ignores (compte dans *dups). */
int gtree_build_levels(GenTree *t, const int *keys, size_t n, int fanout, size_t *dups);

/* n cles distinctes dans [lo, hi], chacune sous un parent au hasard. */
int gtree_fill_random(GenTree *t, size_t n, int lo, int hi);

/* Verifie : nombre de noeuds = count, cles uniques. 1 si coherent. */
int gtree_check(const GenTree *t);

#endif /* GTREE_H */
