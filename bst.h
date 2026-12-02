/* ============================================================
 *  bst.h - Arbre binaire de recherche (moteur, sans interface)
 *
 *  Regles :
 *    - cle < cle du noeud  -> sous-arbre gauche
 *    - cle > cle du noeud  -> sous-arbre droit
 *    - les DOUBLONS sont refuses (BST_ERR_DUP)
 *  Hauteur : nombre de niveaux (arbre vide = 0, un noeud = 1).
 *  Suppression d'un noeud a deux enfants : remplace par son
 *  SUCCESSEUR infixe (plus petite cle du sous-arbre droit).
 *  Cout : nombre de noeuds visites (comparaisons de cles).
 * ============================================================ */
#ifndef BST_H
#define BST_H

#include <stddef.h>

#define BST_OK            0
#define BST_ERR_MEM     (-1)
#define BST_ERR_DUP     (-2)   /* cle deja presente        */
#define BST_ERR_NOTFOUND (-3)  /* cle absente              */
#define BST_ERR_EMPTY   (-4)   /* arbre vide               */

typedef struct BstNode {
    int key;
    struct BstNode *left;       /* cles plus petites */
    struct BstNode *right;      /* cles plus grandes */
} BstNode;

typedef struct {
    BstNode *root;
    size_t   count;             /* nombre de noeuds */
} Bst;

typedef enum { BST_DEL_LEAF = 0, BST_DEL_ONE_CHILD, BST_DEL_TWO_CHILDREN } BstDelCase;
typedef enum { BST_PRE = 0, BST_IN, BST_POST, BST_LEVEL, BST_TRAV_COUNT } BstTravKind;

void bst_init(Bst *t);
void bst_clear(Bst *t);                                   /* libere tous les noeuds */

int  bst_insert(Bst *t, int key, size_t *cost);           /* BST_OK / BST_ERR_DUP / BST_ERR_MEM */

/* Recherche. path (peut etre NULL) recoit les cles visitees depuis la
 * racine (au plus max). *path_len = nombre de noeuds visites.
 * Renvoie 1 si la cle existe, 0 sinon. */
int  bst_search(const Bst *t, int key, int *path, size_t max, size_t *path_len);

/* Suppression. *which = cas traite ; *succ = cle du successeur utilise
 * (cas deux enfants). Renvoie BST_OK, BST_ERR_NOTFOUND ou BST_ERR_EMPTY. */
int  bst_delete(Bst *t, int key, BstDelCase *which, int *succ, size_t *cost);

/* Parcours : copie les cles dans out (au plus max). Renvoie le nombre
 * de cles copiees, ou BST_ERR_MEM (parcours en largeur). */
long bst_traverse(const Bst *t, BstTravKind kind, int *out, size_t max);

size_t bst_height(const Bst *t);                          /* niveaux */
size_t bst_leaves(const Bst *t);                          /* feuilles */

/* Remplit avec n cles DISTINCTES aleatoires dans [lo, hi] (arbre vide
 * avant). Si l'intervalle est trop petit, moins de cles sont creees. */
int  bst_fill_random(Bst *t, size_t n, int lo, int hi);

/* Verifie : propriete ABR, nombre de noeuds = count. 1 si coherent. */
int  bst_check(const Bst *t);

#endif /* BST_H */
