/* strnlen (docs/spec/string.md, "POSIX functions"): the length of the
 * string, or maxlen if that is less, at every boundary: maxlen 0, below,
 * at and above the length, SIZE_MAX; an array with no terminator at all,
 * whose length is maxlen; a terminator at the maxlen-th byte; bytes from
 * 80h; and lengths of 32767, 32768 and 40000, past PTRDIFF_MAX. */

#include <stdint.h>
#include <string.h>
#include "check.h"

#define BIG 40000u

static char big[BIG + 1];

int main(void)
{
    static const char five[5] = { 'a', 'b', 'c', 'd', 'e' };   /* no terminator */
    static const char high[] = "\x80\xff\x01";
    size_t n;

    CHECK(strnlen("", 0) == 0 && strnlen("", 1) == 0 && strnlen("", SIZE_MAX) == 0);
    CHECK(strnlen("abc", 0) == 0);
    CHECK(strnlen("abc", 1) == 1 && strnlen("abc", 2) == 2);
    CHECK(strnlen("abc", 3) == 3 && strnlen("abc", 4) == 3);
    CHECK(strnlen("abc", 100) == 3 && strnlen("abc", SIZE_MAX) == 3);
    CHECK(strnlen(five, 5) == 5 && strnlen(five, 3) == 3);
    CHECK(strnlen("ab\0cd", 5) == 2);
    CHECK(strnlen(high, 10) == 3);

    for (n = 32767u; n != 32769u; n++) {
        memset(big, 'a', n);
        big[n] = '\0';
        CHECK(strnlen(big, SIZE_MAX) == n);
        CHECK(strnlen(big, n + 1) == n && strnlen(big, n) == n);
        CHECK(strnlen(big, n - 1) == n - 1);
    }
    memset(big, 'a', BIG);
    big[BIG] = '\0';
    CHECK(strnlen(big, SIZE_MAX) == BIG && strnlen(big, 32768u) == 32768u);
    return done();
}
