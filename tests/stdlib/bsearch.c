/* bsearch (docs/spec/stdlib.md): every element and every gap of sorted
 * arrays of ints and 7-byte records of 0 to 3 and 1,000 elements; arrays
 * with duplicate keys, all equal or in groups, where any matching element
 * may be returned, and misses between the groups; compar
 * gets the key first and an element of the array second; at most
 * floor(log2 n) + 1 calls. */

#include <stdlib.h>
#include <string.h>
#include "check.h"

#define BIG 1000

static int ints[BIG];
static struct rec { char tag; int k; char pad[4]; } recs[BIG];
static const void *lo, *hi;     /* the array being searched */
static const void *thekey;
static unsigned calls;
static int bad;

static int __cdecl cmp_int(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;

    calls++;
    if (a != thekey || (const char *)b < (const char *)lo || (const char *)b >= (const char *)hi)
        bad = 1;
    return x < y ? -1 : x > y;
}

static int __cdecl cmp_rec(const void *a, const void *b)
{
    int x = ((const struct rec *)a)->k, y = ((const struct rec *)b)->k;

    calls++;
    if (a != thekey || (const char *)b < (const char *)lo || (const char *)b >= (const char *)hi)
        bad = 1;
    return x < y ? -1 : x > y;
}

static unsigned limit(unsigned n)
{
    unsigned l = 1;

    while (n > 1) {
        n >>= 1;
        l++;
    }
    return l;
}

static void search_ints(unsigned n)
{
    unsigned i;
    int k;
    int *r;

    for (i = 0; i < n; i++)
        ints[i] = (int)(i * 3 + 1);       /* 1, 4, 7, ... */
    lo = ints;
    hi = ints + n;
    for (k = -1; k <= (int)(n * 3 + 1); k++) {
        calls = 0;
        thekey = &k;
        r = bsearch(&k, ints, n, sizeof ints[0], cmp_int);
        if (k >= 1 && (k - 1) % 3 == 0 && (unsigned)(k - 1) / 3 < n)
            CHECK(r == &ints[(k - 1) / 3]);
        else
            CHECK(r == NULL);
        CHECK(calls <= (n == 0 ? 0 : limit(n)));
    }
}

static void search_recs(unsigned n)
{
    unsigned i;
    struct rec key;
    struct rec *r;

    for (i = 0; i < n; i++) {
        recs[i].tag = 'r';
        recs[i].k = (int)(i * 2);          /* 0, 2, 4, ... */
    }
    lo = recs;
    hi = recs + n;
    for (key.k = -1; key.k <= (int)(n * 2); key.k++) {
        calls = 0;
        thekey = &key;
        r = bsearch(&key, recs, n, sizeof recs[0], cmp_rec);
        if (key.k >= 0 && key.k % 2 == 0 && (unsigned)key.k / 2 < n)
            CHECK(r == &recs[key.k / 2] && r->tag == 'r');
        else
            CHECK(r == NULL);
        CHECK(calls <= (n == 0 ? 0 : limit(n)));
    }
}

/* n ints in groups of g equal keys: 2, ..., 2, 6, ..., 6, 10, ... */
static void search_dups(unsigned n, unsigned g)
{
    unsigned i;
    int k;
    int *r;

    for (i = 0; i < n; i++)
        ints[i] = (int)(i / g * 4 + 2);
    lo = ints;
    hi = ints + n;
    for (k = 0; k <= (int)((n - 1) / g * 4 + 4); k++) {
        calls = 0;
        thekey = &k;
        r = bsearch(&k, ints, n, sizeof ints[0], cmp_int);
        if (k % 4 == 2)
            /* any element of the group: in the array, aligned, equal */
            CHECK(r != NULL && r >= ints && r < ints + n && *r == k);
        else
            CHECK(r == NULL);
        CHECK(calls <= limit(n));
    }
}

int main(void)
{
    static const unsigned sizes[] = { 0, 1, 2, 3, BIG };
    unsigned i;

    CHECK(sizeof (struct rec) == 7 || sizeof (struct rec) == 8);
    for (i = 0; i < sizeof sizes / sizeof sizes[0]; i++) {
        search_ints(sizes[i]);
        search_recs(sizes[i]);
    }
    search_dups(2, 2);          /* all equal */
    search_dups(3, 3);
    search_dups(BIG, BIG);
    search_dups(7, 2);          /* groups, the last one short */
    search_dups(9, 3);
    search_dups(BIG, 7);
    search_dups(BIG, 333);
    CHECK(!bad);
    return done();
}
