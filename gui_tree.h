/* ============================================================
 *  gui_tree.h - Page "Arbres" (ABR, interface GTK)
 *  Aucune logique d'arbre ici : tout est dans bst.c.
 * ============================================================ */
#ifndef GUI_TREE_H
#define GUI_TREE_H

#include <gtk/gtk.h>

GtkWidget *gui_tree_build(void);
void gui_tree_refresh_texts(void);
void gui_tree_cleanup(void);

#endif /* GUI_TREE_H */
