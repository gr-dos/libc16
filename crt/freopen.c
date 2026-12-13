/* freopen - libc16 (docs/spec/stdio.md; C89 7.9.5.4) */

#include <errno.h>
#include <io.h>
#include <stdio.h>
#include <sys/stat.h>
#include "io16.h"
#include "stdio16.h"

FILE * __cdecl freopen(const char *path, const char *mode, FILE *fp)
{
    int oflag, fd, home;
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
    /* stdin, stdout and stderr go on handle 0, 1 and 2 even if DOS gave
     * a lower one that was free, unless that handle is now another file's
     * (the stream was closed and its handle reused). The stream is known
     * by its FILE, not by the handle it had, so one reopened on another
     * handle while its own was taken goes back once that is free. */
    home = __libc16_stdhome(fp);
    if (home >= 0 && fd != home && DOS_FAILED(__libc16_dos_devinfo(home))) {
        int moved = dup2(fd, home);

        (void)close(fd);
        if (moved != 0)
            return NULL;        /* errno from dup2; the stream closed */
        fd = home;
    }
    fp->_fd = fd;
    fp->_flag = flag;
    return fp;
}
