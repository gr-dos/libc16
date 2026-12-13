/* ctime alone (docs/spec/time.md): links localtime, which it is defined
 * by, but not strftime, and no stream or formatted output
 * (tests/time/members). Run with TZ unset. */

#include <string.h>
#include <time.h>
#include "check.h"

int main(void)
{
    static const time_t t = 0;

    CHECK(strcmp(ctime(&t), "Thu Jan  1 00:00:00 1970\n") == 0);
    return done();
}
