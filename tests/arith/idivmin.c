/* The workarounds docs/ABI.md ("Known issues") gives for INT_MIN / 1 and
 * INT_MIN % 1, which the 8086's idiv cannot compute (it raises the divide
 * error, or under DOSBox-X's 8086, where the tests run, gives a wrong
 * result). The operands are globals, so that wcc cannot fold them. Each
 * workaround is checked at INT_MIN and over ordinary operands. Promoting
 * to long links __I4D (tests/arith/members). */

#include <limits.h>
#include "check.h"

int ns[] = { INT_MIN, INT_MIN + 1, -7, -1, 0, 1, 7, INT_MAX };
int ds[] = { 1, -1, 2, -2, 3, 7, -7, 100, INT_MAX, INT_MIN };

/* special-casing the divisor 1 (and -1 for the remainder): plain int
 * division for every other operand */
static int quot1(int n, int d)
{
    return d == 1 ? n : n / d;
}

static int rem1(int n, int d)
{
    return d == 1 || d == -1 ? 0 : n % d;
}

/* promoting to long, where the quotient -32768 is representable */
static int quotl(int n, int d)
{
    return (int)((long)n / d);
}

static int reml(int n, int d)
{
    return (int)((long)n % d);
}

int main(void)
{
    unsigned i, j;

    CHECK(quot1(INT_MIN, 1) == INT_MIN && rem1(INT_MIN, 1) == 0);
    CHECK(quotl(INT_MIN, 1) == INT_MIN && reml(INT_MIN, 1) == 0);
    CHECK(rem1(INT_MIN, -1) == 0 && reml(INT_MIN, -1) == 0);
    for (i = 0; i < sizeof ns / sizeof ns[0]; i++)
        for (j = 0; j < sizeof ds / sizeof ds[0]; j++) {
            int n = ns[i], d = ds[j];

            if (n == INT_MIN && d == -1)
                continue;       /* the quotient is not representable */
            CHECK(quot1(n, d) == quotl(n, d));
            CHECK(rem1(n, d) == reml(n, d));
            CHECK(quotl(n, d) * d + reml(n, d) == n);
        }
    return done();
}
