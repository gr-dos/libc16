/* String lengths past PTRDIFF_MAX, 32767 (docs/spec/string.md): strlen,
 * strspn, strcspn and strxfrm on strings of 32767, 32768 and 40000
 * characters. A difference of pointers that far apart does not fit in
 * ptrdiff_t, so none of them subtracts pointers in C (they subtract
 * offsets, or count in a size_t).
 *
 * strxfrm's bounded writes are checked into a small buffer with a
 * sentinel. Its whole copy needs a second buffer of 40001 bytes, which
 * fits beside the first only with far data (the compact and large
 * models); in the small model both would not fit in DGROUP. */

#include <string.h>
#include "check.h"

#define BIG 40000u

static char big[BIG + 1];
#if defined __COMPACT__ || defined __LARGE__
static char copy[BIG + 2];
#endif

static void at(size_t len)
{
    char small[12];

    memset(big, 'a', len);
    big[len] = '\0';
    CHECK(strlen(big) == len);
    CHECK(strspn(big, "a") == len);
    CHECK(strspn(big, "xa") == len);
    CHECK(strcspn(big, "b") == len);
    CHECK(strxfrm(NULL, big, 0) == len);

    memset(small, '#', sizeof small);
    CHECK(strxfrm(small, big, 10) == len);
    CHECK(memcmp(small, big, 10) == 0 && small[10] == '#' && small[11] == '#');

    /* a different character at the end: spans stop just before it */
    big[len - 1] = 'b';
    CHECK(strspn(big, "a") == len - 1);
    CHECK(strcspn(big, "b") == len - 1);
    big[len - 1] = 'a';

#if defined __COMPACT__ || defined __LARGE__
    memset(copy, '#', sizeof copy);
    CHECK(strxfrm(copy, big, len + 1) == len);
    CHECK(copy[len] == '\0' && copy[len + 1] == '#' && memcmp(copy, big, len) == 0);
    memset(copy, '#', sizeof copy);
    CHECK(strxfrm(copy, big, len) == len);       /* no room for the terminator */
    CHECK(copy[len - 1] == 'a' && copy[len] == '#');
#endif
}

int main(void)
{
    at(32767u);
    at(32768u);
    at(BIG);
    return done();
}
