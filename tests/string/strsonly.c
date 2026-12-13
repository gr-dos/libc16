/* strsonly (docs/spec/string.md, "POSIX functions"): a program that
 * includes <strings.h> and not <string.h> calls strcasecmp and
 * strncasecmp; the header adds no member, so it links only them, the
 * functions they jump to, and the startup. */

#include <strings.h>
#include "check.h"

int main(void)
{
    CHECK(strcasecmp("MiXeD", "mixed") == 0 && strcasecmp("a", "B") < 0);
    CHECK(strncasecmp("ABCx", "abcy", 3) == 0 && strncasecmp("ABCx", "abcy", 4) < 0);
    return done();
}
