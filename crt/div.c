/* div - libc16 (docs/spec/stdlib.md). The 8086's idiv truncates toward
 * zero, as C89 7.10.6.2 requires. */

#include <stdlib.h>

div_t __cdecl div(int numer, int denom)
{
    div_t r;

    r.quot = numer / denom;
    r.rem = numer % denom;
    return r;
}
