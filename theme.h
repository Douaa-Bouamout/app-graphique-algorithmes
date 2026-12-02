/* ============================================================
 *  theme.h - Palette de l'application (theme "Bleu ciel")
 *  Une seule source pour les couleurs des dessins Cairo.
 *  (Les couleurs de l'interface GTK sont dans style.css :
 *   gardez les memes valeurs pour rester coherent.)
 * ============================================================ */
#ifndef THEME_H
#define THEME_H

static const double TH_BG[3] = { 0.933, 0.953, 0.988 };   /* #eef3fc */
static const double TH_PANEL[3] = { 1.000, 1.000, 1.000 };   /* #ffffff */
static const double TH_TEXT[3] = { 0.106, 0.153, 0.314 };   /* #1b2750 */
static const double TH_MUTED[3] = { 0.365, 0.424, 0.588 };   /* #5d6c96 */
static const double TH_CANVAS[3] = { 0.961, 0.973, 0.996 };   /* #f5f8fe */
static const double TH_NODE[3] = { 1.000, 1.000, 1.000 };   /* #ffffff */
static const double TH_NODE_EDGE[3] = { 0.616, 0.702, 0.890 };   /* #9db3e3 */
static const double TH_NODE_TEXT[3] = { 0.106, 0.153, 0.314 };   /* #1b2750 */
static const double TH_LINE[3] = { 0.557, 0.643, 0.839 };   /* #8ea4d6 */
static const double TH_ARROW[3] = { 0.365, 0.424, 0.588 };   /* #5d6c96 */
static const double TH_ACCENT[3] = { 0.184, 0.290, 0.690 };   /* #2f4ab0 */
static const double TH_SOFT[3] = { 0.714, 0.784, 0.941 };   /* #b6c8f0 */
static const double TH_VISIT_FILL[3] = { 0.859, 0.902, 0.984 };   /* #dbe6fb */
static const double TH_VISIT_EDGE[3] = { 0.184, 0.290, 0.690 };   /* #2f4ab0 */
static const double TH_CUR_FILL[3] = { 0.961, 0.647, 0.141 };   /* #f5a524 */
static const double TH_CUR_TEXT[3] = { 0.227, 0.145, 0.000 };   /* #3a2500 */
static const double TH_OK_FILL[3] = { 0.184, 0.620, 0.431 };   /* #2f9e6e */
static const double TH_OK_TEXT[3] = { 1.000, 1.000, 1.000 };   /* #ffffff */
static const double TH_LOOP_HL[3] = { 0.851, 0.467, 0.024 };   /* #d97706 */
static const double TH_RED_NODE[3] = { 0.839, 0.271, 0.271 };   /* #d64545 */
static const double TH_BLACK_NODE[3] = { 0.106, 0.153, 0.314 };   /* #1b2750 */
static const double TH_WHITE[3] = { 1.000, 1.000, 1.000 };   /* #ffffff */
static const double TH_CH_BG[3] = { 0.961, 0.973, 0.996 };   /* #f5f8fe */
static const double TH_CH_GRID[3] = { 0.867, 0.902, 0.969 };   /* #dde6f7 */
static const double TH_CH_AXIS[3] = { 0.714, 0.784, 0.941 };   /* #b6c8f0 */
static const double TH_S0[3] = { 0.863, 0.149, 0.149 };   /* #dc2626 */
static const double TH_S1[3] = { 0.851, 0.467, 0.024 };   /* #d97706 */
static const double TH_S2[3] = { 0.486, 0.227, 0.929 };   /* #7c3aed */
static const double TH_S3[3] = { 0.020, 0.588, 0.412 };   /* #059669 */
static const double TH_S4[3] = { 0.008, 0.518, 0.780 };   /* #0284c7 */
static const double TH_S5[3] = { 0.859, 0.153, 0.467 };   /* #db2777 */

/* Utilisation : TH_SET(cr, TH_ACCENT); */
#define TH_SET(cr, c)  cairo_set_source_rgb((cr), (c)[0], (c)[1], (c)[2])

#endif /* THEME_H */
