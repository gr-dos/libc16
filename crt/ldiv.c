/* ldiv - libc16 (docs/spec/stdlib.md). __I4D truncates toward zero and
 * gives the remainder the numerator's sign (docs/spec/arith.md). */

#include <stdlib.h>

ldiv_t __cdecl ldiv(long numer, long denom)
{
    ldiv_t r;

    r.quot = numer / denom;
    r.rem = numer % denom;
    return r;
}
