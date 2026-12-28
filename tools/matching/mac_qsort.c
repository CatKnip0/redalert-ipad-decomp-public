/* Based on code copyright (c) 1992, 1993 The Regents of the University of California, see THIRD_PARTY.md.
   qsort as in the C library of Mac OS X 10.5 and 10.6 (Bentley and McIlroy, FreeBSD's version, with a depth limit). It is not
   stable: elements that compare as equal come out in another order than with the merge sort of glibc.
   GCC sorts with it in many places where elements can be equal (which variables share a register, for one), so the order decides
   the code. mac_sort.sh links this file into the compilers. */
#include <stddef.h>
typedef int cmp_t(const void *, const void *);
static void swapfunc(char *a, char *b, size_t n) { while (n--) { char t = *a; *a++ = *b; *b++ = t; } }
#define swap(a, b) swapfunc(a, b, es)
#define vecswap(a, b, n) if ((n) > 0) swapfunc(a, b, n)
#define min(a, b) ((a) < (b) ? (a) : (b))
static char *med3(char *a, char *b, char *c, cmp_t *cmp)
{
    return cmp(a, b) < 0 ? (cmp(b, c) < 0 ? b : (cmp(a, c) < 0 ? c : a)) : (cmp(b, c) > 0 ? b : (cmp(a, c) < 0 ? a : c));
}
static void heap(char *base, size_t nmemb, size_t es, cmp_t *cmp)
{
    size_t i, j, l; char k[256];
#define B(i) (base + ((i) - 1) * es)
#define CPY(a, b) __builtin_memcpy(a, b, es)
    for (l = nmemb / 2 + 1; --l;)
        for (i = l; (j = i * 2) <= nmemb; i = j) {
            if (j < nmemb && cmp(B(j), B(j + 1)) < 0) ++j;
            if (cmp(B(j), B(i)) <= 0) break;
            swap(B(j), B(i));
        }
    while (nmemb > 1) {
        CPY(k, B(nmemb)); CPY(B(nmemb), B(1)); --nmemb;
        for (i = 1; (j = i * 2) <= nmemb; i = j) {
            if (j < nmemb && cmp(B(j), B(j + 1)) < 0) ++j;
            CPY(B(i), B(j));
        }
        for (;;) {
            j = i; i = j / 2;
            if (j == 1 || cmp(k, B(i)) < 0) { CPY(B(j), k); break; }
            CPY(B(j), B(i));
        }
    }
}
static void sort(char *a, size_t n, size_t es, cmp_t *cmp, int depth)
{
    char *pa, *pb, *pc, *pd, *pl, *pm, *pn; long d, r; int moved;
loop:
    if (depth-- <= 0 && es <= 256) { heap(a, n, es, cmp); return; }
    moved = 0;
    if (n < 7) {
        for (pm = a + es; pm < a + n * es; pm += es)
            for (pl = pm; pl > a && cmp(pl - es, pl) > 0; pl -= es) swap(pl, pl - es);
        return;
    }
    pm = a + (n / 2) * es;
    if (n > 7) {
        pl = a; pn = a + (n - 1) * es;
        if (n > 40) {
            d = (n / 8) * es;
            pl = med3(pl, pl + d, pl + 2 * d, cmp);
            pm = med3(pm - d, pm, pm + d, cmp);
            pn = med3(pn - 2 * d, pn - d, pn, cmp);
        }
        pm = med3(pl, pm, pn, cmp);
    }
    swap(a, pm);
    pa = pb = a + es;
    pc = pd = a + (n - 1) * es;
    for (;;) {
        while (pb <= pc && (r = cmp(pb, a)) <= 0) {
            if (r == 0) { moved = 1; swap(pa, pb); pa += es; }
            pb += es;
        }
        while (pb <= pc && (r = cmp(pc, a)) >= 0) {
            if (r == 0) { moved = 1; swap(pc, pd); pd -= es; }
            pc -= es;
        }
        if (pb > pc) break;
        swap(pb, pc); moved = 1; pb += es; pc -= es;
    }
    if (!moved) {
        for (pm = a + es; pm < a + n * es; pm += es)
            for (pl = pm; pl > a && cmp(pl - es, pl) > 0; pl -= es) swap(pl, pl - es);
        return;
    }
    pn = a + n * es;
    r = min(pa - a, pb - pa); vecswap(a, pb - r, r);
    r = min(pd - pc, pn - pd - (long)es); vecswap(pb, pn - r, r);
    if ((r = pb - pa) > (long)es) sort(a, r / es, es, cmp, depth);
    if ((r = pd - pc) > (long)es) { a = pn - r; n = r / es; goto loop; }
}
void qsort(void *a, size_t n, size_t es, cmp_t *cmp)
{
    int bits = 0; size_t x = n;
    while (x) { bits++; x >>= 1; }
    if (n > 1) sort(a, n, es, cmp, 2 * (bits - 1) > 0 ? 2 * (bits - 1) : 1);
}
