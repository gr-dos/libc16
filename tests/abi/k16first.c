/* With LIBC16_KITCHEN16, a part included before its standard header gives
 * the same declarations (docs/ABI.md). */

#include <kitchen16/stdio.h>
#include <kitchen16/time.h>
#include <kitchen16/stdlib.h>
#include <stdio.h>
#include <time.h>
#include <stdlib.h>

int use(time_t t)
{
    return printf("%ld\n", (long)t) + (int)atof("2") + (int)difftime(t, (time_t)0)
           + (int)div(7, 2).quot;
}
