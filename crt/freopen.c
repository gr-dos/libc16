/* freopen - libc16 (docs/spec/stdio.md; C89 7.9.5.4) */

#include <errno.h>
#include <io.h>
#include <stdio.h>
#include <sys/stat.h>
#include "io16.h"
#include "stdio16.h"

FILE * __cdecl freopen(const char *path, const char *mode, FILE *fp)
{
    int oflag, fd, old = fp->_fd;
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
    /* A stream on handle 0, 1 or 2 (stdin, stdout, stderr) keeps it even
     * if DOS gave a lower one that was free, unless that handle is now
     * another file's (the stream was closed and its handle reused). */
    if ((unsigned)old < 3 && fd != old && DOS_FAILED(__libc16_dos_devinfo(old))) {
        int moved = dup2(fd, old);

        (void)close(fd);
        if (moved != 0)
            return NULL;        /* errno from dup2; the stream closed */
        fd = old;
    }
    fp->_fd = fd;
    fp->_flag = flag;
    return fp;
}
