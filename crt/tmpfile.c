/* tmpfile - libc16 (docs/spec/stdio.md, "Temporary files"; C89 7.9.4.3)
 *
 * The file is created with the next free name and O_EXCL, and its name's
 * number kept by the stream's slot (crt/tmpexit.asm). fclose and freopen
 * remove it through __libc16_tmpdel, and the termination routine closes
 * what is still open. */

#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <sys/stat.h>
#include "stdio16.h"

/* After fp has been closed: removes its file if it is temporary. */
static void tmpdel(FILE *fp)
{
    unsigned i = (unsigned)(fp - __libc16_streams);
    char name[L_tmpnam];

    if (i < STREAMS && __libc16_tmps[i] != 0) {
        __libc16_tmpname(name, __libc16_tmps[i]);
        __libc16_tmps[i] = 0;
        (void)unlink(name);
    }
}

void __libc16_tmpdone(void)
{
    unsigned i;

    for (i = 0; i < STREAMS; i++)
        if (__libc16_tmps[i] != 0)
            (void)fclose(&__libc16_streams[i]);
}

FILE * __cdecl tmpfile(void)
{
    char name[L_tmpnam];
    FILE *fp;
    unsigned n;
    int fd;

    if ((fp = __libc16_stream()) == NULL)
        return NULL;
    /* The slot stays free until _flag is set. */
    do {
        if ((n = __libc16_tmpnext(name)) == 0)
            return NULL;
        fd = open(name, O_RDWR | O_CREAT | O_EXCL | O_BINARY, S_IREAD | S_IWRITE);
    } while (fd == -1 && errno == EEXIST);
    if (fd == -1)
        return NULL;
    __libc16_tmpdel = tmpdel;
    __libc16_tmps[fp - __libc16_streams] = n;
    fp->_fd = fd;
    fp->_flag = _IOREAD | _IOWRT;
    return fp;
}
