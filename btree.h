/* ============================================================
 *  btree.h - Arbre binaire quelconque (non ordonne), moteur
 *
 *  Meme noeud que l'ABR (BstNode, bst.h) mais SANS regle d'ordre :
 *  l'utilisateur choisit le parent et le cote (gauche ou droite).
 *  Les cles sont uniques. Les parcours, la hauteur et le nombre de
 *  feuilles sont ceux de bst.h (bst_traverse, bst_height, bst_leaves).
 * ============================================================ */
#ifndef BTREE_H
#define BTREE_H

#include <stddef.h>
#include "bst.h"

#define BTREE_ERR_PARENT (-5)    /* parent introuvable            */
#define BTREE_ERR_SLOT   (-6)    /* la place est deja occupee     */

#define BTREE_LEFT   0
#define BTREE_RIGHT  1

/* Ajoute 'key' comme enfant gauche/droit de 'parent_key'. Arbre vide :
 * racine (parent et cote ignores). */
int btree_add(Bst *t, int parent_key, int side, int key, size_t *cost);

/* Supprime le noeud et tout son sous-arbre. */
int btree_delete(Bst *t, int key, size_t *removed, size_t *cost);

/* Recherche en profondeur (prefixe) : visited = ordre de visite jusqu'a
 * la cle trouvee. Renvoie 1 si trouvee. */
int btree_search(const Bst *t, int key, int *visited, size_t max, size_t *n_visited);

/* Construit par niveaux (arbre complet) : le i-eme element est l'enfant
 * (gauche si i impair, droit si i pair) du noeud (i-1)/2. */
int btree_build_levels(Bst *t, const int *keys, size_t n, size_t *dups);

/* n cles distinctes, chacune a une place libre tiree au hasard. */
int btree_fill_random(Bst *t, size_t n, int lo, int hi);

/* Verifie : count, cles uniques, pas de cycle. 1 si coherent. */
int btree_check(const Bst *t);

#endif /* BTREE_H */
