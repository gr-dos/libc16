/* div - libc16 (docs/spec/stdlib.md). The 8086's idiv truncates toward
 * zero, as C89 7.10.6.2 requires, but cannot give the quotient -32768:
 * INT_MIN / 1, the only defined division with that quotient, is done
 * here instead. */

#include <stdlib.h>

div_t __cdecl div(int numer, int denom)
{
    div_t r;

    if (denom == 1) {
        r.quot = numer;
        r.rem = 0;
        return r;
    }
    r.quot = numer / denom;
    r.rem = numer % denom;
    return r;
}
