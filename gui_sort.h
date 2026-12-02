/* ============================================================
 *  gui_sort.h - Page "Tri de tableaux" (interface GTK)
 *  Cette page ne contient AUCUN algorithme : elle appelle
 *  sorts.c / arrays.c / bench.c.
 * ============================================================ */
#ifndef GUI_SORT_H
#define GUI_SORT_H

#include <gtk/gtk.h>

/* Construit la page et la retourne (a ajouter au GtkStack) */
GtkWidget *gui_sort_build(void);

/* A appeler apres chaque changement de langue */
void gui_sort_refresh_texts(void);

/* Libere les tableaux (a appeler a la fermeture) */
void gui_sort_cleanup(void);

#endif /* GUI_SORT_H */
