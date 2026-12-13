/* strcasecmp and strncasecmp (docs/spec/string.md, "POSIX functions"):
 * the same results as stricmp and strnicmp, which they jump to, for
 * equal strings in either case, each order of unequal ones, a prefix,
 * empty strings, characters between 'Z' and 'a' and from 80h (not folded),
 * and n of 0, below, at and past a difference. Through function pointers
 * too, so the symbols are called as __cdecl functions. Only these two
 * are called by name, so their members are linked with stricmp's and
 * strnicmp's; tests/string/string, which calls only stricmp and strnicmp,
 * links neither. */

#include <string.h>
#include "check.h"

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
    return done();
}
