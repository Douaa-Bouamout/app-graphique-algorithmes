/* ============================================================
 *  arrays.c - Generation, copie, verification et saisie des tableaux
 * ============================================================ */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <float.h>
#include <math.h>
#include <time.h>
#include "arrays.h"

/* ---------- Gestion memoire ---------- */

int array_alloc(Array *arr, DataType type, size_t n)
{
    arr->type = type;
    arr->size = 0;
    arr->data = NULL;
    if (n == 0)
        return 0;                       /* tableau vide : pas d'allocation */
    arr->data = calloc(n, data_type_size(type));
    if (arr->data == NULL)
        return -1;                      /* allocation verifiee */
    arr->size = n;
    return 0;
}

void array_free(Array *arr)
{
    free(arr->data);
    arr->data = NULL;
    arr->size = 0;
}

int array_copy(Array *dst, const Array *src)
{
    array_free(dst);
    if (array_alloc(dst, src->type, src->size) != 0)
        return -1;
    if (src->size > 0)
        memcpy(dst->data, src->data, src->size * data_type_size(src->type));
    return 0;
}

/* ---------- Generation aleatoire ---------- */

static void seed_once(void)
{
    static int done = 0;
    if (!done) {
        srand((unsigned)time(NULL));
        done = 1;
    }
}

/* Entier aleatoire dans [lo, hi] (RAND_MAX peut valoir seulement 32767) */
static int rand_range(int lo, int hi)
{
    unsigned span = (unsigned)(hi - lo) + 1u;
    unsigned r = ((unsigned)rand() * 32768u + (unsigned)rand());
    return lo + (int)(r % span);
}

int array_generate(Array *arr, DataType type, size_t n, InitConfig cfg)
{
    array_free(arr);
    if (array_alloc(arr, type, n) != 0)
        return -1;
    if (n == 0)
        return 0;

    seed_once();
    switch (type) {
    case TYPE_INT: {
        int *p = (int *)arr->data;
        for (size_t i = 0; i < n; i++) p[i] = rand_range(0, 999999);
        break;
    }
    case TYPE_FLOAT: {
        float *p = (float *)arr->data;
        for (size_t i = 0; i < n; i++) p[i] = (float)rand_range(0, 99999) / 100.0f;
        break;
    }
    case TYPE_CHAR: {
        char *p = (char *)arr->data;
        for (size_t i = 0; i < n; i++) p[i] = (char)rand_range(33, 126);
        break;
    }
    case TYPE_DOUBLE: {
        double *p = (double *)arr->data;
        for (size_t i = 0; i < n; i++) p[i] = (double)rand_range(0, 99999999) / 100.0;
        break;
    }
    default:
        array_free(arr);
        return -1;
    }

    if (cfg == INIT_SORTED)
        sort_array(arr->data, n, type, ALGO_QUICK, ORDER_ASC, NULL);
    else if (cfg == INIT_REVERSED)
        sort_array(arr->data, n, type, ALGO_QUICK, ORDER_DESC, NULL);
    return 0;
}

/* ---------- Verification ---------- */

int array_is_sorted(const Array *arr, SortOrder order)
{
    size_t n = arr->size;
    int desc = (order == ORDER_DESC);

#define CHECK_SORTED(TYPE)                                              \
    do {                                                                \
        const TYPE *p = (const TYPE *)arr->data;                        \
        for (size_t i = 1; i < n; i++) {                                \
            if (desc ? (p[i - 1] < p[i]) : (p[i - 1] > p[i])) return 0; \
        }                                                               \
    } while (0)

    if (n < 2) return 1;
    switch (arr->type) {
    case TYPE_INT:    CHECK_SORTED(int);    break;
    case TYPE_FLOAT:  CHECK_SORTED(float);  break;
    case TYPE_CHAR:   CHECK_SORTED(char);   break;
    case TYPE_DOUBLE: CHECK_SORTED(double); break;
    default: return 0;
    }
#undef CHECK_SORTED
    return 1;
}

/* ---------- Affichage ---------- */

char *array_to_string(const Array *arr, size_t max_items)
{
    size_t shown = (arr->size < max_items) ? arr->size : max_items;
    size_t cap = shown * 32 + 16;
    char *s = (char *)malloc(cap);
    if (s == NULL) return NULL;
    s[0] = '\0';

    size_t len = 0;
    for (size_t i = 0; i < shown; i++) {
        char buf[40];
        switch (arr->type) {
        case TYPE_INT:    snprintf(buf, sizeof buf, "%d",   ((int *)arr->data)[i]); break;
        case TYPE_FLOAT:  snprintf(buf, sizeof buf, "%.4g", (double)((float *)arr->data)[i]); break;
        case TYPE_CHAR:   snprintf(buf, sizeof buf, "%c",   ((char *)arr->data)[i]); break;
        case TYPE_DOUBLE: snprintf(buf, sizeof buf, "%.6g", ((double *)arr->data)[i]); break;
        default:          buf[0] = '?'; buf[1] = '\0'; break;
        }
        if (i > 0) { memcpy(s + len, ", ", 2); len += 2; }
        size_t bl = strlen(buf);
        memcpy(s + len, buf, bl);
        len += bl;
    }
    if (shown < arr->size) {
        memcpy(s + len, ", ...", 5);
        len += 5;
    }
    s[len] = '\0';
    return s;
}

/* ---------- Saisie manuelle ---------- */

static int is_sep(char c)
{
    return c == ' ' || c == ',' || c == ';' || c == '\t' || c == '\n' || c == '\r';
}

/* Lit la valeur suivante dans *p. Retourne 0 s'il n'y en a plus. */
static int next_token(const char **p, char *buf, size_t bufsz)
{
    const char *s = *p;
    while (*s && is_sep(*s)) s++;
    if (*s == '\0') { *p = s; return 0; }
    size_t k = 0;
    while (*s && !is_sep(*s)) {
        if (k + 1 < bufsz) buf[k++] = *s;
        s++;
    }
    buf[k] = '\0';
    *p = s;
    return 1;
}

/* Convertit un texte en valeur du type donne. 1 = ok, 0 = invalide. */
static int convert(DataType t, const char *tok, void *dst)
{
    char *end = NULL;
    switch (t) {
    case TYPE_INT: {
        errno = 0;
        long v = strtol(tok, &end, 10);
        if (end == tok || *end != '\0' || errno == ERANGE || v < INT_MIN || v > INT_MAX)
            return 0;
        *(int *)dst = (int)v;
        return 1;
    }
    case TYPE_FLOAT: {
        errno = 0;
        double v = strtod(tok, &end);
        if (end == tok || *end != '\0' || errno == ERANGE || !isfinite(v) || fabs(v) > (double)FLT_MAX)
            return 0;
        *(float *)dst = (float)v;
        return 1;
    }
    case TYPE_DOUBLE: {
        errno = 0;
        double v = strtod(tok, &end);
        if (end == tok || *end != '\0' || errno == ERANGE || !isfinite(v))
            return 0;
        *(double *)dst = v;
        return 1;
    }
    case TYPE_CHAR:
        if (tok[0] == '\0' || tok[1] != '\0' || !isgraph((unsigned char)tok[0]))
            return 0;
        *(char *)dst = tok[0];
        return 1;
    default:
        return 0;
    }
}

ParseResult array_parse(Array *arr, DataType type, const char *text)
{
    ParseResult r;
    memset(&r, 0, sizeof r);
    r.status = PARSE_OK;

    if (text == NULL) { r.status = PARSE_EMPTY; return r; }

    /* Passe 1 : validation et comptage */
    char tok[32];
    double scratch;                       /* zone alignee pour une valeur */
    const char *p = text;
    size_t count = 0;
    while (next_token(&p, tok, sizeof tok)) {
        count++;
        if (count > MAX_MANUAL_VALUES) { r.status = PARSE_TOO_MANY; return r; }
        if (!convert(type, tok, &scratch)) {
            r.status = PARSE_BAD_TOKEN;
            r.token_index = (int)count;
            strncpy(r.token, tok, sizeof r.token - 1);
            return r;
        }
    }
    if (count == 0) { r.status = PARSE_EMPTY; return r; }

    /* Passe 2 : remplissage */
    Array tmp = ARRAY_INIT;
    if (array_alloc(&tmp, type, count) != 0) { r.status = PARSE_ALLOC; return r; }

    size_t sz = data_type_size(type);
    p = text;
    for (size_t i = 0; i < count && next_token(&p, tok, sizeof tok); i++)
        convert(type, tok, (char *)tmp.data + i * sz);

    array_free(arr);
    *arr = tmp;
    return r;
}

const char *init_cfg_id(InitConfig c)
{
    static const char *ids[INIT_COUNT] = { "aleatoire", "trie_croissant", "trie_decroissant" };
    return (c >= 0 && c < INIT_COUNT) ? ids[c] : "?";
}
