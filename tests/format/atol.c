/* atol (docs/spec/format.md): the initial decimal number, as strtol reads
 * it, as a long; 0 without one; errno unchanged; values beyond long are
 * taken modulo 2^32. */

#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include "check.h"

int main(void)
{
    errno = 1234;
    CHECK(atol("0") == 0L);
    CHECK(atol("123") == 123L);
    CHECK(atol("-123") == -123L);
    CHECK(atol("+70000") == 70000L);
    CHECK(atol(" \t\n\v\f\r42x") == 42L);
    CHECK(atol("2147483647") == LONG_MAX);
    CHECK(atol("-2147483648") == LONG_MIN);
    CHECK(atol("2147483648") == LONG_MIN);          /* modulo 2^32 */
    CHECK(atol("4294967297") == 1L);
    CHECK(atol("-4294967295") == 1L);
    CHECK(atol("0012") == 12L);
    CHECK(atol("") == 0L && atol("x1") == 0L && atol("-") == 0L && atol("+-1") == 0L);
    CHECK(atol("- 1") == 0L && atol("0x10") == 0L);
    CHECK(errno == 1234);
    return done();
}
