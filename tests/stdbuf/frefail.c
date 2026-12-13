/* freopen when closing the old file fails (docs/spec/stdio.md): the
 * pending output cannot be written (tests/stdbuf/wrhook fails the
 * stream's DOS writes), or the DOS close fails (the handle is closed
 * under the stream). freopen ignores both and still opens the new file:
 * on success the old indicators are clear and the buffer from setvbuf is
 * freed and no longer listed; on a failed open, errno is the open's, not
 * the earlier failure's. No handle or stream slot is left behind. */

#include <errno.h>
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include "check.h"

void __cdecl wrhook_install(void);
void __cdecl wrhook_remove(void);
void __cdecl wrhook_watch(int fd);
void __cdecl wrhook_fail(unsigned skip, unsigned err);

/* the lowest free handle */
static int lowest(void)
{
    int fd = dup(0);

    close(fd);
    return fd;
}

/* a stream with pending output in a buffer setvbuf allocated, whose
 * DOS writes will fail; *buf is the buffer */
static FILE *pending(void **buf)
{
    FILE *fp = fopen("FRA.TXT", "w");

    CHECK(fp != NULL && setvbuf(fp, NULL, _IOFBF, 64) == 0);
    *buf = fp->_base;
    CHECK(fputs("pending", fp) == 0);
    wrhook_watch(fileno(fp));
    wrhook_fail(0, 5);
    return fp;
}

int main(void)
{
    FILE *fp, *fps[5];
    void *buf, *again;
    int low = lowest(), i;

    wrhook_install();

    /* the flush fails: the new file opens, indicators clear, the buffer
     * freed (malloc gives it back) and unlisted (fflush(NULL) passes) */
    fp = pending(&buf);
    CHECK(fflush(fp) == EOF && ferror(fp));
    CHECK(freopen("FRB.TXT", "w", fp) == fp);
    wrhook_watch(-1);
    CHECK(!ferror(fp) && !feof(fp) && fp->_base != buf);
    CHECK(fputs("b", fp) == 0 && fflush(NULL) == 0);
    again = malloc(64);
    CHECK(again == buf);
    free(again);
    CHECK(fclose(fp) == 0);

    /* the flush fails and so does the new open: the open's errno */
    fp = pending(&buf);
    errno = 0;
    CHECK(freopen("NODIR\\X.TXT", "w", fp) == NULL && errno == ENOENT);
    wrhook_watch(-1);
    again = malloc(64);
    CHECK(again == buf);
    free(again);

    /* the DOS close fails (EBADF): the new file opens all the same, and
     * a failed open reports ENOENT */
    CHECK((fp = fopen("FRA.TXT", "r")) != NULL && close(fileno(fp)) == 0);
    CHECK(freopen("FRB.TXT", "r", fp) == fp && fgetc(fp) == 'b');
    CHECK(close(fileno(fp)) == 0);
    errno = 0;
    CHECK(freopen("NODIR\\X.TXT", "r", fp) == NULL && errno == ENOENT);

    /* no handle, and no stream slot, left behind */
    CHECK(lowest() == low);
    for (i = 0; i < 5; i++)
        CHECK((fps[i] = fopen("FRB.TXT", "r")) != NULL);
    for (i = 0; i < 5; i++)
        CHECK(fclose(fps[i]) == 0);

    wrhook_remove();
    CHECK(unlink("FRA.TXT") == 0 && unlink("FRB.TXT") == 0);
    return done();
}
