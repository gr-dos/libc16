/* asctime alone (docs/spec/time.md): links neither localtime, tzset nor
 * strftime, and no stream (tests/time/members). */

#include <string.h>
#include <time.h>
#include "check.h"

int main(void)
{
    struct tm tm = { 0, 0, 0, 1, 0, 70, 4, 0, 0 };

    CHECK(strcmp(asctime(&tm), "Thu Jan  1 00:00:00 1970\n") == 0);
    return done();
}
