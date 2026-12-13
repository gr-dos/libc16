/* mktime alone (docs/spec/time.md): links neither localtime, gmtime nor
 * strftime, and no stream (tests/time/members). */

#include <time.h>
#include "check.h"

int main(void)
{
    struct tm tm = { 0, 0, 0, 1, 0, 70, 0, 0, 0 };

    CHECK(mktime(&tm) == 0L && tm.tm_wday == 4);
    return done();
}
