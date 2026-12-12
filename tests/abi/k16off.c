/* Without LIBC16_KITCHEN16, the standard headers include no part, even with
 * the parts on the path (docs/ABI.md). */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#if defined K16_STUB_STDIO || defined K16_STUB_STDLIB || defined K16_STUB_TIME
#error a part was included
#endif

int use(void)
{
    return puts("x");
}
