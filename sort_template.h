/* ============================================================
 *  sort_template.h - Modele des 6 tris, instancie pour chaque type
 *
 *  Ce fichier est INCLUS PLUSIEURS FOIS par sorts.c (pas de garde).
 *  Avant l'inclusion, sorts.c definit :
 *     T   : le type des elements (int, float, char, double)
 *     SUF : le suffixe ajoute aux noms de fonctions (int, float, ...)
 *
 *  Convention : BEFORE(x, y) vaut vrai si x doit etre place
 *  strictement avant y (selon l'ordre croissant ou decroissant).
 *  Chaque BEFORE compte une comparaison.
 * ============================================================ */

#define FN(name) XCAT(name, SUF)

#define BEFORE(x, y) (st->comparisons++, desc ? ((x) > (y)) : ((x) < (y)))

/* Echange = 3 affectations */
#define SWAP(x, y) do { T tmp_ = (x); (x) = (y); (y) = tmp_; \
                        st->assignments += 3; } while (0)

/* ---------- Tri par selection ---------- */
static void FN(selection)(T *a, size_t n, int desc, SortStats *st)
{
    if (n < 2) return;
    for (size_t i = 0; i + 1 < n; i++) {
        size_t m = i;
        for (size_t j = i + 1; j < n; j++)
            if (BEFORE(a[j], a[m])) m = j;
        if (m != i) SWAP(a[i], a[m]);
    }
}

/* ---------- Tri par insertion ---------- */
static void FN(insertion)(T *a, size_t n, int desc, SortStats *st)
{
    for (size_t i = 1; i < n; i++) {
        T key = a[i];
        st->assignments++;
        size_t j = i;
        while (j > 0 && BEFORE(key, a[j - 1])) {
            a[j] = a[j - 1];
            st->assignments++;
            j--;
        }
        a[j] = key;
        st->assignments++;
    }
}

/* ---------- Tri a bulles (avec arret anticipe) ---------- */
static void FN(bubble)(T *a, size_t n, int desc, SortStats *st)
{
    size_t end = n;
    int swapped = 1;
    while (swapped && end > 1) {
        swapped = 0;
        for (size_t j = 0; j + 1 < end; j++) {
            if (BEFORE(a[j + 1], a[j])) {
                SWAP(a[j], a[j + 1]);
                swapped = 1;
            }
        }
        end--;
    }
}

/* ---------- Tri Shell (ecarts n/2, n/4, ..., 1) ---------- */
static void FN(shell)(T *a, size_t n, int desc, SortStats *st)
{
    for (size_t gap = n / 2; gap > 0; gap /= 2) {
        for (size_t i = gap; i < n; i++) {
            T tmp = a[i];
            st->assignments++;
            size_t j = i;
            while (j >= gap && BEFORE(tmp, a[j - gap])) {
                a[j] = a[j - gap];
                st->assignments++;
                j -= gap;
            }
            a[j] = tmp;
            st->assignments++;
        }
    }
}

/* ---------- Tri fusion (recursif, tableau auxiliaire 'buf') ---------- */
static void FN(merge_rec)(T *a, T *buf, size_t lo, size_t hi,
                          int desc, SortStats *st)
{
    if (hi - lo < 2) return;
    size_t mid = lo + (hi - lo) / 2;
    FN(merge_rec)(a, buf, lo, mid, desc, st);
    FN(merge_rec)(a, buf, mid, hi, desc, st);

    size_t i = lo, j = mid, k = lo;
    while (i < mid && j < hi) {
        if (BEFORE(a[j], a[i])) buf[k++] = a[j++];
        else                    buf[k++] = a[i++];
        st->assignments++;
    }
    while (i < mid) { buf[k++] = a[i++]; st->assignments++; }
    while (j < hi)  { buf[k++] = a[j++]; st->assignments++; }
    for (k = lo; k < hi; k++) { a[k] = buf[k]; st->assignments++; }
}

/* ---------- Tri rapide ----------
 * Pivot = element du milieu, partition de Hoare : pas de degenerescence
 * sur les tableaux tries et bon comportement avec beaucoup de doublons.
 * On recurse sur la plus petite partie et on boucle sur l'autre
 * (profondeur de pile en O(log n)). */
static void FN(quick_rec)(T *a, long lo, long hi, int desc, SortStats *st)
{
    while (lo < hi) {
        T pivot = a[lo + (hi - lo) / 2];
        st->assignments++;
        long i = lo, j = hi;
        while (i <= j) {
            while (BEFORE(a[i], pivot)) i++;
            while (BEFORE(pivot, a[j])) j--;
            if (i <= j) {
                if (i != j) SWAP(a[i], a[j]);
                i++;
                j--;
            }
        }
        if (j - lo < hi - i) {
            FN(quick_rec)(a, lo, j, desc, st);
            lo = i;
        } else {
            FN(quick_rec)(a, i, hi, desc, st);
            hi = j;
        }
    }
}

/* ---------- Point d'entree pour ce type ---------- */
static int FN(run)(T *a, size_t n, SortAlgo algo, int desc, SortStats *st)
{
    switch (algo) {
    case ALGO_SELECTION: FN(selection)(a, n, desc, st); break;
    case ALGO_INSERTION: FN(insertion)(a, n, desc, st); break;
    case ALGO_BUBBLE:    FN(bubble)(a, n, desc, st);    break;
    case ALGO_SHELL:     FN(shell)(a, n, desc, st);     break;
    case ALGO_MERGE: {
        if (n < 2) break;
        T *buf = (T *)malloc(n * sizeof(T));
        if (buf == NULL) return -1;          /* allocation verifiee */
        FN(merge_rec)(a, buf, 0, n, desc, st);
        free(buf);                           /* et liberee */
        break;
    }
    case ALGO_QUICK:
        if (n > 1) FN(quick_rec)(a, 0, (long)n - 1, desc, st);
        break;
    default:
        return -1;
    }
    return 0;
}

#undef SWAP
#undef BEFORE
#undef FN
