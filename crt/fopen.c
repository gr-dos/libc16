/* fopen - libc16 (docs/spec/stdio.md) */

#include <io.h>
#include <stdio.h>
#include <sys/stat.h>
#include "stdio16.h"

FILE * __cdecl fopen(const char *path, const char *mode)
{
    FILE *fp;
    int oflag, fd;
    unsigned char flag;

    if ((oflag = __libc16_fmode(mode, &flag)) == -1)
        return NULL;
    if ((fp = __libc16_stream()) == NULL)
        return NULL;
    /* The slot stays free until _flag is set. */
    if ((fd = open(path, oflag, S_IREAD | S_IWRITE)) == -1)
        return NULL;
    fp->_fd = fd;
    fp->_flag = flag;
    return fp;
}
