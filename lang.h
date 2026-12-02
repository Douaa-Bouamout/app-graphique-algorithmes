/* ============================================================
 *  lang.h - Gestion des langues (FR / EN / AR)
 *  Tous les textes de l'interface passent par tr(id).
 * ============================================================ */
#ifndef LANG_H
#define LANG_H

/* Langues disponibles */
typedef enum {
    LANG_FR = 0,
    LANG_EN,
    LANG_AR,
    LANG_COUNT
} Lang;

/* Identifiants des textes. Pour ajouter un texte : l'ajouter ici
 * (avant S_COUNT) puis dans le tableau de lang.c. */
typedef enum {
    S_WINDOW_TITLE = 0,
    S_APP_TITLE,
    S_APP_SUBTITLE,
    S_HOME,
    S_LANGUAGE,

    S_CARD_SORT,
    S_CARD_SORT_DESC,
    S_CARD_LISTS,
    S_CARD_LISTS_DESC,
    S_CARD_TREES,
    S_CARD_TREES_DESC,
    S_CARD_HELP,
    S_CARD_HELP_DESC,

    S_SOON,
    S_HELP_TEXT,

    /* ---- Page d'accueil (menu lateral) ---- */
    S_HERO_TAG,
    S_HERO_TITLE,
    S_HERO_DESC,
    S_HERO_START,
    S_HERO_HELP,
    S_CHART_CAPTION,

    /* ---- Module Tri : libelles ---- */
    S_SORT_DATA,
    S_SORT_TYPE,
    S_SORT_SIZE,
    S_SORT_CONFIG,
    S_CFG_RANDOM,
    S_CFG_SORTED,
    S_CFG_REVERSED,
    S_SORT_GENERATE,
    S_SORT_MANUAL,
    S_SORT_MANUAL_HINT,
    S_SORT_APPLY,
    S_SORT_SECTION,
    S_SORT_ALGORITHM,
    S_SORT_ORDER,
    S_ORDER_ASC,
    S_ORDER_DESC,
    S_SORT_RUN,
    S_SORT_COMPARE,
    S_SORT_RESET,

    S_ALGO_SELECTION,
    S_ALGO_INSERTION,
    S_ALGO_BUBBLE,
    S_ALGO_MERGE,
    S_ALGO_SHELL,
    S_ALGO_QUICK,

    S_INITIAL_ARRAY,
    S_SORTED_ARRAY,
    S_RESULTS,
    S_COL_ALGO,
    S_COL_TIME,
    S_COL_COMP,
    S_COL_ASSIGN,
    S_COL_SORTED,
    S_YES,
    S_NO,
    S_EMPTY_ARRAY,
    S_SIZE_INFO,        /* "%lu element(s) - %s" */

    /* ---- Module Tri : messages ---- */
    S_MSG_READY,
    S_MSG_GENERATED,    /* %lu */
    S_MSG_MANUAL_OK,    /* %lu */
    S_MSG_NEED_DATA,
    S_MSG_RUNNING,
    S_MSG_DONE_SORT,    /* %s algo, %s temps */
    S_MSG_DONE_COMPARE, /* %s algo, %s temps */
    S_MSG_RESET,
    S_ERR_EMPTY,
    S_ERR_BAD_TOKEN,    /* %d position, %s valeur */
    S_ERR_TOO_MANY,     /* %d maximum */
    S_ERR_MEMORY,
    S_ERR_SORT,

    /* ---- Module Tri : courbes (etape 5) ---- */
    S_TAB_RESULTS,
    S_TAB_CURVES,
    S_CURVE_METRIC,
    S_CURVE_MAXSIZE,
    S_CURVE_LOG,
    S_CURVE_RUN,
    S_CURVE_CSV,
    S_CURVE_PNG,
    S_CURVE_HINT,
    S_CURVE_EMPTY,
    S_CURVE_INFO,        /* %s type, %s configuration, %s ordre */
    S_AXIS_SIZE,
    S_MSG_CAMP_RUNNING,  /* %d fait, %d total */
    S_MSG_CAMP_DONE,     /* %lu */
    S_MSG_EXPORT_OK,     /* %s chemin */
    S_ERR_EXPORT,
    S_DLG_SAVE_CSV,
    S_DLG_SAVE_PNG,
    S_DLG_CANCEL,
    S_DLG_SAVE,

    /* ---- Module Listes (etape 6) ---- */
    S_LIST_TYPE,
    S_LIST_SIMPLE,
    S_LIST_DOUBLE,
    S_LIST_CIRC,
    S_LIST_TAIL_PTR,
    S_LIST_CREATE_SEC,
    S_LIST_VALUES,
    S_LIST_CREATE,
    S_LIST_RANDOM_COUNT,
    S_LIST_RANDOM,
    S_LIST_OPS,
    S_LIST_VALUE,
    S_LIST_POSITION,
    S_LIST_INS_HEAD,
    S_LIST_INS_TAIL,
    S_LIST_INS_POS,
    S_LIST_DEL_VAL,
    S_LIST_DEL_POS,
    S_LIST_SEARCH,
    S_LIST_TRAV_FWD,
    S_LIST_TRAV_BWD,
    S_LIST_CLEAR,
    S_LIST_EMPTY,
    S_LIST_HEAD,
    S_LIST_TAIL,
    S_LIST_LOOP,
    S_LIST_COUNT,
    S_LIST_COST,
    S_LIST_NO_COST,
    S_MSG_L_READY,
    S_MSG_L_CREATED,
    S_MSG_L_INSERTED,
    S_MSG_L_DELETED,
    S_MSG_L_FOUND,
    S_MSG_L_NOTFOUND,
    S_MSG_L_TRAVERSED,
    S_MSG_L_TRAVERSED_CIRC,
    S_MSG_L_CLEARED,
    S_MSG_L_TYPE,
    S_ERR_L_VALUE,
    S_ERR_L_POS,
    S_ERR_L_EMPTY,
    S_ERR_L_FULL,


    /* ---- Module Arbres (etape 7) ---- */
    S_TREE_BUILD_SEC,
    S_TREE_BUILD,
    S_TREE_INSERT,
    S_TREE_DELETE,
    S_TREE_SEARCH,
    S_TREE_TRAV_SEC,
    S_TREE_PRE,
    S_TREE_IN,
    S_TREE_POST,
    S_TREE_LEVEL,
    S_TREE_RESET,
    S_TREE_EMPTY,
    S_TREE_STATS,
    S_MSG_T_READY,
    S_MSG_T_BUILT,
    S_MSG_T_INSERTED,
    S_ERR_T_DUP,
    S_MSG_T_FOUND,
    S_MSG_T_NOTFOUND,
    S_MSG_T_DEL_LEAF,
    S_MSG_T_DEL_ONE,
    S_MSG_T_DEL_TWO,
    S_MSG_T_TRAV,
    S_MSG_T_RESET,
    S_ERR_T_EMPTY,
    S_ERR_T_FULL,
    S_TREE_KIND,
    S_TREE_K_GEN,
    S_TREE_K_BIN,
    S_TREE_K_BST,
    S_TREE_K_RB,
    S_TREE_PARENT,
    S_TREE_SIDE,
    S_TREE_LEFT,
    S_TREE_RIGHT,
    S_TREE_HINT_GEN,
    S_TREE_HINT_BIN,
    S_TREE_STATS_RB,
    S_MSG_T_ADDED,
    S_MSG_T_ADDED_ROOT,
    S_ERR_T_PARENT,
    S_ERR_T_SLOT,
    S_MSG_T_DEL_SUB,
    S_MSG_T_RB_INS,
    S_MSG_T_RB_DEL,
    S_LIST_SORT_SEC,
    S_LIST_SORT_RUN,
    S_MSG_L_SORTED,

    S_COUNT
} StrId;

/* Change / lit la langue courante */
void lang_set(Lang l);
Lang lang_get(void);

/* Retourne true si la langue courante s'ecrit de droite a gauche */
int  lang_is_rtl(void);

/* Retourne le texte (UTF-8) dans la langue courante */
const char *tr(StrId id);

#endif /* LANG_H */
