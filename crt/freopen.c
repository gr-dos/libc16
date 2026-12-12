/* freopen - libc16 (docs/spec/stdio.md; C89 7.9.5.4) */

#include <errno.h>
#include <io.h>
#include <stdio.h>
#include <sys/stat.h>
#include "stdio16.h"

FILE * __cdecl freopen(const char *path, const char *mode, FILE *fp)
{
    int oflag, fd;
    unsigned char flag;

    /* Nothing changes unless path and mode will do. */
    if (path == NULL)
        goto invalid;
    if ((oflag = __libc16_fmode(mode, &flag)) == -1)
        return NULL;
    /* A read needs an input buffer: none for stdout and stderr, and none
     * left for a stream setvbuf gave an output buffer. */
    if ((flag & _IOREAD) && (fp->_bufsiz == 0 || (fp->_flag & _IOWBUF))) {
invalid:
        errno = EINVAL;
        return NULL;
    }
    /* Closed as fclose does, failures ignored. */
    if (fp->_flag != 0) {
        if (fp->_flag & _IOWBUF)
            (void)__libc16_bufctl(fp, BUF_CLOSE);
        (void)close(fp->_fd);
        fp->_flag = 0;
        if (__libc16_tmpdel != NULL)
            __libc16_tmpdel(fp);
    }
    fp->_ptr = fp->_base;
    fp->_cnt = 0;
    if ((fd = open(path, oflag, S_IREAD | S_IWRITE)) == -1)
        return NULL;
    fp->_fd = fd;
    fp->_flag = flag;
    return fp;
}
