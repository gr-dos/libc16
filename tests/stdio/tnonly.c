/* tmpnam alone (docs/spec/stdio.md, "Temporary files"; #83, PR #81 F7):
 * it links its own member, which holds the name generation, and DOS's
 * error mapping, and none of tmpfile, tmpexit, aerun, the stream table,
 * open or fclose (tests/stdio/members). */

#include <stdio.h>
#include "check.h"

static int same(const char *a, const char *b)
{
    while (*a == *b && *a != '\0')
        a++, b++;
    return *a == *b;
}

int main(void)
{
    char a[L_tmpnam];

    CHECK(tmpnam(a) == a && same(a, "TMP00001.$$$"));
    CHECK(same(tmpnam(NULL), "TMP00002.$$$"));
    return done();
}
