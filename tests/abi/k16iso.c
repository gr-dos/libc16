/* With LIBC16_KITCHEN16, each standard header includes its own part and
 * nothing else of libkitchen16 or of the other two headers, and including
 * it twice is harmless (docs/ABI.md): tests/check-abi compiles this with
 * -DONLY=1 (<stdio.h>), 2 (<stdlib.h>) or 3 (<time.h>), with and without
 * -j. */

#if ONLY == 1
#include <stdio.h>
#include <stdio.h>
#if !defined K16_STUB_STDIO || defined K16_STUB_STDLIB || defined K16_STUB_TIME \
    || defined _LIBC16_STDLIB_H || defined _LIBC16_TIME_H
#error <stdio.h> includes more than its part
#endif
int use(void) { return printf("%d", 1); }
#elif ONLY == 2
#include <stdlib.h>
#include <stdlib.h>
#if !defined K16_STUB_STDLIB || defined K16_STUB_STDIO || defined K16_STUB_TIME \
    || defined _LIBC16_STDIO_H || defined _LIBC16_TIME_H
#error <stdlib.h> includes more than its part
#endif
int use(void) { return (int)atof("1"); }
#elif ONLY == 3
#include <time.h>
#include <time.h>
#if !defined K16_STUB_TIME || defined K16_STUB_STDIO || defined K16_STUB_STDLIB \
    || defined _LIBC16_STDIO_H || defined _LIBC16_STDLIB_H
#error <time.h> includes more than its part
#endif
int use(time_t t) { return (int)difftime(t, (time_t)0); }
#else
#error ONLY must be 1, 2 or 3
#endif
