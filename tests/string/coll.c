/* strcoll and strxfrm in the C locale (docs/spec/string.md) */

#include <string.h>
#include "check.h"

static int sign(int v)
{
    return v < 0 ? -1 : v > 0;
}

int main(void)
{
    static const char *const words[] = { "", "a", "ab", "b", "B", "\x80", "\xff", "abc" };
    char x[8], y[8];
    char buf[6];
    unsigned i, j;

    for (i = 0; i < sizeof words / sizeof words[0]; i++)
        for (j = 0; j < sizeof words / sizeof words[0]; j++) {
            CHECK(sign(strcoll(words[i], words[j])) == sign(strcmp(words[i], words[j])));
            CHECK(strxfrm(x, words[i], sizeof x) == strlen(words[i]));
            CHECK(strxfrm(y, words[j], sizeof y) == strlen(words[j]));
            CHECK(sign(strcmp(x, y)) == sign(strcoll(words[i], words[j])));
        }

    /* n too small: n characters, no terminator, the full length returned */
    memset(buf, '#', sizeof buf);
    CHECK(strxfrm(buf, "hello", 3) == 5);
    CHECK(memcmp(buf, "hel###", 6) == 0);
    memset(buf, '#', sizeof buf);
    CHECK(strxfrm(buf, "hello", 5) == 5);
    CHECK(memcmp(buf, "hello#", 6) == 0);
    memset(buf, '#', sizeof buf);
    CHECK(strxfrm(buf, "hello", 6) == 5);
    CHECK(memcmp(buf, "hello", 6) == 0);
    CHECK(strxfrm(NULL, "hello", 0) == 5);
    return done();
}
