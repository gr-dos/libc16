/* abs, labs, div and ldiv (docs/spec/stdlib.md): every sign combination,
 * small numerators, the extremes; quot * denom + rem == numer, with the
 * remainder's sign the numerator's; two results held at once, so each is
 * copied out of the function's static object before the next call;
 * div(INT_MIN, 1), which the 8086's idiv cannot compute. */

#include <limits.h>
#include <stdlib.h>
#include "check.h"

static const int ns[] = { 0, 1, -1, 2, -2, 7, -7, 100, -100, 32767, -32767, INT_MIN };
static const int ds[] = { 1, -1, 2, -2, 3, -3, 7, -7, 1000, -1000, 32767, INT_MIN };
static const long lns[] = { 0L, 1L, -1L, 7L, -7L, 65536L, -65536L, 100000L, -100000L,
                            LONG_MAX, -LONG_MAX, LONG_MIN };
static const long lds[] = { 1L, -1L, 3L, -3L, 7L, 65535L, -65536L, 100000L, -100000L,
                            LONG_MAX, LONG_MIN };

#define N(a) (sizeof (a) / sizeof (a)[0])

int main(void)
{
    unsigned i, j;
    div_t a, b;
    ldiv_t la, lb;

    CHECK(abs(0) == 0 && abs(1) == 1 && abs(-1) == 1);
    CHECK(abs(INT_MAX) == INT_MAX && abs(-INT_MAX) == INT_MAX && abs(INT_MIN) == INT_MIN);
    CHECK(labs(0L) == 0L && labs(-1L) == 1L && labs(-100000L) == 100000L);
    CHECK(labs(LONG_MAX) == LONG_MAX && labs(-LONG_MAX) == LONG_MAX && labs(LONG_MIN) == LONG_MIN);

    for (i = 0; i < N(ns); i++)
        for (j = 0; j < N(ds); j++) {
            /* INT_MIN / -1 is undefined; INT_MIN / 1 is checked below,
             * since the 8086's idiv (and so wcc's /) cannot give -32768 */
            if (ns[i] == INT_MIN && (ds[j] == -1 || ds[j] == 1))
                continue;
            a = div(ns[i], ds[j]);
            CHECK(a.quot == ns[i] / ds[j] && a.rem == ns[i] % ds[j]);
            CHECK(a.quot * ds[j] + a.rem == ns[i]);
            CHECK(a.rem == 0 || (a.rem < 0) == (ns[i] < 0));
            CHECK(abs(a.rem) < abs(ds[j]) || ds[j] == INT_MIN);
        }
    for (i = 0; i < N(lns); i++)
        for (j = 0; j < N(lds); j++) {
            if (lns[i] == LONG_MIN && lds[j] == -1L)
                continue;
            la = ldiv(lns[i], lds[j]);
            CHECK(la.quot == lns[i] / lds[j] && la.rem == lns[i] % lds[j]);
            CHECK(la.quot * lds[j] + la.rem == lns[i]);
            CHECK(la.rem == 0L || (la.rem < 0L) == (lns[i] < 0L));
        }

    /* known values, independent of the compiler's own / and % */
    a = div(7, 2);
    b = div(-7, 2);
    CHECK(a.quot == 3 && a.rem == 1 && b.quot == -3 && b.rem == -1);
    a = div(7, -2);
    b = div(-7, -2);
    CHECK(a.quot == -3 && a.rem == 1 && b.quot == 3 && b.rem == -1);
    a = div(INT_MIN, 1);
    CHECK(a.quot == INT_MIN && a.rem == 0);
    la = ldiv(100000L, 7L);
    lb = ldiv(-100000L, 7L);
    CHECK(la.quot == 14285L && la.rem == 5L && lb.quot == -14285L && lb.rem == -5L);
    la = ldiv(LONG_MIN, 10L);
    CHECK(la.quot == -214748364L && la.rem == -8L);
    return done();
}
