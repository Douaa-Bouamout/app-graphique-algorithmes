/* ============================================================
 *  gui_list.h - Page "Listes chainees" (interface GTK)
 *  Aucune logique de liste ici : tout est dans list.c.
 * ============================================================ */
#ifndef GUI_LIST_H
#define GUI_LIST_H

#include <gtk/gtk.h>

GtkWidget *gui_list_build(void);          /* construit la page */
void gui_list_refresh_texts(void);        /* apres changement de langue */
void gui_list_cleanup(void);              /* libere la liste a la fermeture */

#endif /* GUI_LIST_H */
