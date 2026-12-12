/* With LIBC16_KITCHEN16, the standard headers alone declare libkitchen16's
 * functions (docs/ABI.md): tests/check-abi compiles this with the macro
 * and tests/abi/k16 on the path, and expects it to fail without the path. */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#if !defined K16_STUB_STDIO || !defined K16_STUB_STDLIB || !defined K16_STUB_TIME
#error the parts were not included
#endif

int use(FILE *fp, time_t t)
{
    return printf("%d\n", 1) + (int)atof("2") + (int)difftime(t, (time_t)0)
           + fputs("x", fp);
}
