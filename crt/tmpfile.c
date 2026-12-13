/* tmpfile - libc16 (docs/spec/stdio.md, "Temporary files"; C89 7.9.4.3)
 *
 * The file is created in the current directory with the next free name
 * and O_EXCL, and its absolute path kept by the stream's slot
 * (crt/tmpexit.asm), so that it is removed by that path even if the
 * current drive or directory changes. fclose and freopen remove it
 * through __libc16_tmpdel, and the termination routine closes what is
 * still open. */

#include <direct.h>
#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <sys/stat.h>
#include "stdio16.h"

/* After fp has been closed: removes its file if it is temporary. fp may
 * be stdin, stdout or stderr, outside the table, so it is compared with
 * each slot rather than subtracted from the table's address, and each
 * path is indexed in its own row of __libc16_tmps. */
static void tmpdel(FILE *fp)
{
    unsigned i;

    for (i = 0; i < STREAMS; i++)
        if (fp == &__libc16_streams[i]) {
            if (__libc16_tmps[i][0] != '\0') {
                (void)unlink(__libc16_tmps[i]);
                __libc16_tmps[i][0] = '\0';
            }
            break;
        }
}

void __libc16_tmpdone(void)
{
    unsigned i;

    for (i = 0; i < STREAMS; i++)
        if (__libc16_tmps[i][0] != '\0')
            (void)fclose(&__libc16_streams[i]);
}

FILE * __cdecl tmpfile(void)
{
    FILE *fp;
    char *path;
    unsigned len, tries;
    int fd;

    if ((fp = __libc16_stream()) == NULL)
        return NULL;
    /* The slot stays free until _flag is set. The current directory is at
     * most 66 characters, so a \ and a name of 12 fit in FILENAME_MAX. */
    path = __libc16_tmps[fp - __libc16_streams];
    if (getcwd(path, FILENAME_MAX - 13) == NULL)
        goto fail;
    for (len = 0; path[len] != '\0'; len++)
        ;
    if (path[len - 1] != '\\')
        path[len++] = '\\';
    /* A name free when tmpnext looked may exist by the open; at most
     * TMP_MAX opens are tried, so that this cannot go on for ever. */
    tries = TMP_MAX;
    do {
        if (tries-- == 0) {
            errno = EEXIST;
            goto fail;
        }
        if (__libc16_tmpnext(path + len) == 0)
            goto fail;
        fd = open(path, O_RDWR | O_CREAT | O_EXCL | O_BINARY, S_IREAD | S_IWRITE);
    } while (fd == -1 && errno == EEXIST);
    if (fd == -1)
        goto fail;
    __libc16_tmpdel = tmpdel;
    fp->_fd = fd;
    fp->_flag = _IOREAD | _IOWRT;
    return fp;
fail:
    path[0] = '\0';
    return NULL;
}
