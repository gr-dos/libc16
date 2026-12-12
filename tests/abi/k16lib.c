/* With LIBC16_KITCHEN16, <stdlib.h> and <time.h> include their parts and
 * not <stdio.h> (docs/ABI.md). */

#include <stdlib.h>
#include <time.h>

#if !defined K16_STUB_STDLIB || !defined K16_STUB_TIME
#error the parts were not included
#endif
#if defined _LIBC16_STDIO_H || defined K16_STUB_STDIO
#error <stdio.h> was included
#endif

double use(time_t t)
{
    return strtod("1", NULL) + difftime(t, time(NULL));
}
