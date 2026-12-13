/* Without LIBC16_KITCHEN16, the standard headers do not declare
 * libkitchen16's functions, even with its parts on the path (docs/ABI.md):
 * tests/check-abi compiles this with -DCALL=1 (printf), 2 (atof) or 3
 * (difftime) and the stub parts on the path, and expects it to fail with
 * the function's own "no prototype" warning and nothing else; with the
 * macro, each must compile (the positive control). */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int use(time_t t)
{
    if (t == (time_t)-1)
        return 0;
#if CALL == 1
    return printf("%d\n", 1);
#elif CALL == 2
    return (int)atof("2");
#elif CALL == 3
    return (int)difftime(t, (time_t)0);
#else
#error CALL must be 1, 2 or 3
#endif
}
