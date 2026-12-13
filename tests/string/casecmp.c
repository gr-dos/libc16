/* strcasecmp and strncasecmp (docs/spec/string.md, "POSIX functions"):
 * the same results as stricmp and strnicmp, which they jump to, for
 * equal strings in either case, each order of unequal ones, a prefix,
 * empty strings, characters between 'Z' and 'a' and from 80h (not folded),
 * and n of 0, below, at and past a difference. Through function pointers
 * too, so the symbols are called as __cdecl functions. Only these two
 * are called by name, so their members are linked with stricmp's and
 * strnicmp's; tests/string/string, which calls only stricmp and strnicmp,
 * links neither.
 *
 * Since #88 F6, also against an oracle computed here: for every pair of
 * byte values a and b (0 to 255), the strings "a" and "b" compare with
 * the sign of fold(a) - fold(b), folding only A-Z, on unsigned bytes,
 * and strncasecmp with n 1 and 0 too; an embedded null ends the
 * comparison; and strings of 32767, 32768 and 40000 characters, in
 * every model. casecmpj is this file built with -j and linked with
 * stricmp and strnicmp themselves built with -j. */

#include <string.h>
#include "check.h"

#define BIG 40000u

static char big[BIG + 2];
#if defined __COMPACT__ || defined __LARGE__
static char low[BIG + 2];
#endif

/* the oracle: ASCII folding of an unsigned byte */
static int fold(int c)
{
    return c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c;
}

static int sign(int v)
{
    return v < 0 ? -1 : v > 0;
}

static const char *const pairs[][2] = {
    { "abc", "ABC" }, { "Hello", "hELLO" }, { "", "" }, { "a", "" },
    { "abc", "abd" }, { "ABD", "abc" }, { "ab", "abc" }, { "[", "{" },
    { "_", "a" }, { "\x80", "\xa0" }, { "\xc4", "\xe4" }, { "Zz", "zZ" },
};

int main(void)
{
    int (__cdecl *cmp)(const char *, const char *) = strcasecmp;
    int (__cdecl *ncmp)(const char *, const char *, size_t) = strncasecmp;
    unsigned i;
    size_t n;

    for (i = 0; i < sizeof pairs / sizeof pairs[0]; i++) {
        const char *a = pairs[i][0], *b = pairs[i][1];

        /* stricmp's results, also as differences, not only signs */
        CHECK(strcasecmp(a, b) == stricmp(a, b));
        CHECK(strcasecmp(b, a) == stricmp(b, a));
        CHECK(cmp(a, b) == stricmp(a, b));
        for (n = 0; n < 6; n++) {
            CHECK(strncasecmp(a, b, n) == strnicmp(a, b, n));
            CHECK(ncmp(b, a, n) == strnicmp(b, a, n));
        }
    }
    CHECK(strcasecmp("abc", "ABC") == 0 && strcasecmp("abc", "ABD") < 0);
    CHECK(sign(strcasecmp("b", "A")) == 1 && sign(strcasecmp("[", "a")) == -1);
    CHECK(strncasecmp("abcX", "ABCy", 3) == 0 && strncasecmp("abcX", "ABCy", 4) < 0);
    CHECK(strncasecmp("x", "y", 0) == 0);
    CHECK(strcasecmp("\xc4", "\xe4") != 0);     /* no folding from 80h */

    /* every pair of byte values against the oracle */
    {
        char a[2], b[2];
        unsigned x, y, bad = 0;
        int want;

        a[1] = b[1] = '\0';
        for (x = 0; x < 256; x++) {
            a[0] = (char)x;
            for (y = 0; y < 256; y++) {
                b[0] = (char)y;
                want = sign(fold((int)x) - fold((int)y));
                if (sign(strcasecmp(a, b)) != want || sign(strncasecmp(a, b, 1)) != want
                        || strncasecmp(a, b, 0) != 0)
                    bad++;
            }
        }
        CHECK(bad == 0);
    }

    /* an embedded null ends the strings; n past it changes nothing */
    CHECK(strcasecmp("ab\0X", "AB\0y") == 0 && strncasecmp("ab\0X", "AB\0y", 4) == 0);
    CHECK(strcasecmp("ab\0", "ABc") < 0 && strncasecmp("abc", "AB\0", 3) > 0);

    /* 32767, 32768 and 40000 characters: big alternates A and a, so big
     * and big + 1 are equal folded but for the end */
    for (n = 0; n <= BIG; n++)
        big[n] = (char)(n & 1 ? 'a' : 'A');
    for (i = 0; i < 3; i++) {
        size_t len = i == 0 ? 32767u : i == 1 ? 32768u : BIG;
        char saved1 = big[len], saved2 = big[len + 1];

        big[len] = '\0';
        big[len + 1] = '\0';
        CHECK(strcasecmp(big, big + 1) > 0);            /* 'a' or 'A' against the end */
        CHECK(strncasecmp(big, big + 1, len - 1) == 0);
        CHECK(strncasecmp(big, big + 1, len) > 0);
        CHECK(strcasecmp(big, big) == 0 && strncasecmp(big, big, (size_t)-1) == 0);
#if defined __COMPACT__ || defined __LARGE__
        for (n = 0; n < len; n++)
            low[n] = 'a';
        low[len] = '\0';
        CHECK(strcasecmp(big, low) == 0 && strncasecmp(low, big, len + 1) == 0);
        low[len - 1] = 'b';
        CHECK(strcasecmp(big, low) < 0 && strncasecmp(low, big, len) > 0);
        CHECK(strncasecmp(low, big, len - 1) == 0);
#endif
        big[len] = saved1;
        big[len + 1] = saved2;
    }
    return done();
}
