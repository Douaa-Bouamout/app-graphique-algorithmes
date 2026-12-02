/* ============================================================
 *  rbt.h - Arbre rouge-noir (moteur, sans interface)
 *
 *  ABR auto-equilibre. Proprietes :
 *    1. chaque noeud est rouge ou noir
 *    2. la racine est noire
 *    3. un noeud rouge n'a pas d'enfant rouge
 *    4. tous les chemins d'un noeud vers ses feuilles (NULL) ont le
 *       meme nombre de noeuds noirs (hauteur noire)
 *  Les cles sont uniques. Hauteur <= 2 log2(n+1).
 *  Les compteurs (rotations, recolorations) servent a l'affichage.
 * ============================================================ */
#ifndef RBT_H
#define RBT_H

#include <stddef.h>
#include "bst.h"

typedef enum { RB_RED = 0, RB_BLACK = 1 } RbColor;

typedef struct RbNode {
    int key;
    RbColor color;
    struct RbNode *left, *right, *parent;
} RbNode;

typedef struct {
    RbNode *root;
    size_t  count;
} Rbt;

typedef struct {
    size_t cost;          /* noeuds visites pour trouver la place / la cle */
    size_t rotations;
    size_t recolors;
} RbInfo;

void rbt_init(Rbt *t);
void rbt_clear(Rbt *t);

/* Insertion (BST_OK, BST_ERR_DUP, BST_ERR_MEM). info peut etre NULL. */
int  rbt_insert(Rbt *t, int key, RbInfo *info);

/* Suppression (BST_OK, BST_ERR_NOTFOUND, BST_ERR_EMPTY). */
int  rbt_delete(Rbt *t, int key, RbInfo *info);

/* Recherche : path = cles visitees depuis la racine. Renvoie 1 si trouvee. */
int  rbt_search(const Rbt *t, int key, int *path, size_t max, size_t *path_len);

long rbt_traverse(const Rbt *t, BstTravKind kind, int *out, size_t max);

size_t rbt_height(const Rbt *t);
size_t rbt_leaves(const Rbt *t);
size_t rbt_black_height(const Rbt *t);     /* noeuds noirs sur un chemin racine -> NULL */

int  rbt_fill_random(Rbt *t, size_t n, int lo, int hi);

/* Verifie les 4 proprietes, l'ordre ABR, les liens parent et count. */
int  rbt_check(const Rbt *t);

#endif /* RBT_H */
