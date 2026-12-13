/* A consumer written for older libc16 releases: libkitchen16's umbrella
 * <kitchen16.h> beside the standard headers, without LIBC16_KITCHEN16
 * (docs/CONSUMERS.md). k16umbo is the same with the opt-in, the umbrella
 * after the standard headers that already include its parts: the
 * declarations agree and both work (make check-k16; #83, PR #82 F4). */

#include <kitchen16.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef LIBC16_KITCHEN16
#include <kitchen16.h>
#include <kitchen16/stdio.h>
#endif
#include "check.h"

int main(void)
{
    char buf[32];

    CHECK(sprintf(buf, "%.2f|%g", atof("2.5"), difftime((time_t)90, (time_t)0)) == 7);
    CHECK(strcmp(buf, "2.50|90") == 0);
    return done();
}
