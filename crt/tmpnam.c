/* tmpnam - libc16 (docs/spec/stdio.md, "Temporary files"), and the names
 * tmpfile uses: TMPnnnnn.$$$ in the current directory. */

#include <errno.h>
#include <stdio.h>
#include "io16.h"
#include "stdio16.h"

static unsigned count;

void __libc16_tmpname(char *buf, unsigned n)
{
    int i;

    buf[0] = 'T';
    buf[1] = 'M';
    buf[2] = 'P';
    for (i = 7; i >= 3; i--) {
        buf[i] = (char)('0' + n % 10);
        n /= 10;
    }
    buf[8] = '.';
    buf[9] = buf[10] = buf[11] = '$';
    buf[12] = '\0';
}

unsigned __libc16_tmpnext(char *buf)
{
    unsigned i;
    unsigned long r;

    for (i = 0; i < TMP_MAX; i++) {
        if (++count > TMP_MAX)
            count = 1;
        __libc16_tmpname(buf, count);
        /* Taken if DOS gives its attributes, free if DOS says there is no
         * such file (error 2); any other error is passed on. */
        r = __libc16_dos_getattr(buf);
        if (!DOS_FAILED(r))
            continue;
        if (DOS_AX(r) == 2)
            return count;
        (void)__libc16_doserr(DOS_AX(r));
        return 0;
    }
    errno = EEXIST;
    return 0;
}

char * __cdecl tmpnam(char *s)
{
    static char name[L_tmpnam];

    if (s == NULL)
        s = name;
    return __libc16_tmpnext(s) != 0 ? s : NULL;
}
