/* Every public header, twice, in one translation unit: they compile
 * together, in any of wcc's language modes and with plain char either
 * way (tests/check-abi; docs/ABI.md, "Consumer build"). check-abi also
 * checks that this list names every header in include/. <stdbool.h>
 * needs _Bool, which -za (_NO_EXT_KEYS) does not have (its own check). */
#include <assert.h>
#include <conio.h>
#include <ctype.h>
#include <direct.h>
#include <dos.h>
#include <errno.h>
#include <fcntl.h>
#include <float.h>
#include <io.h>
#include <libc16.h>
#include <limits.h>
#include <locale.h>
#include <process.h>
#include <setjmp.h>
#include <signal.h>
#include <stdarg.h>
#ifndef _NO_EXT_KEYS
#include <stdbool.h>
#endif
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/utime.h>
#include <_libc16.h>

#include <assert.h>
#include <conio.h>
#include <ctype.h>
#include <direct.h>
#include <dos.h>
#include <errno.h>
#include <fcntl.h>
#include <float.h>
#include <io.h>
#include <libc16.h>
#include <limits.h>
#include <locale.h>
#include <process.h>
#include <setjmp.h>
#include <signal.h>
#include <stdarg.h>
#ifndef _NO_EXT_KEYS
#include <stdbool.h>
#endif
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/utime.h>
#include <_libc16.h>

int main(void)
{
    return 0;
}
