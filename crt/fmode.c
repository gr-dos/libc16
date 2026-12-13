/* fopen's modes - libc16 (docs/spec/stdio.md): a member of its own, which
 * fopen and freopen share. */

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include "stdio16.h"

int __libc16_fmode(const char *mode, unsigned char *flagp)
{
    int oflag;
    unsigned char flag, seen = 0, c;

    switch (*mode++) {
    case 'r':
        oflag = O_RDONLY;
        flag = _IOREAD;
        break;
    case 'w':
        oflag = O_WRONLY | O_CREAT | O_TRUNC;
        flag = _IOWRT;
        break;
    case 'a':
        oflag = O_WRONLY | O_CREAT | O_APPEND;
        flag = _IOWRT;
        break;
    default:
        goto invalid;
    }
    oflag |= O_TEXT;
    /* Then "+", "b", both in either order, or neither: each at most once. */
    while ((c = *mode++) != '\0') {
        if (c == '+' && !(seen & 1)) {
            /* For reading and writing: O_RDWR in place of the access. */
            oflag = (oflag & ~(O_WRONLY | O_RDWR)) | O_RDWR;
            flag = _IOREAD | _IOWRT;
            seen |= 1;
        } else if (c == 'b' && !(seen & 2)) {
            oflag ^= O_TEXT | O_BINARY;
            seen |= 2;
        } else {
invalid:
            errno = EINVAL;
            return -1;
        }
    }
    *flagp = flag;
    return oflag;
}
