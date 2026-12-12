/* perror (docs/spec/stdio.md): makes handle 2 the file PERROR.ERR and
 * writes messages to stderr with perror, in text mode (dup2 gives handle
 * 2 the file's mode); perrchk then
 * checks the file. */

#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <sys/stat.h>
#include "check.h"

int main(void)
{
    static char buf[64];
    int fd = open("PERROR.ERR", O_WRONLY | O_CREAT | O_TRUNC | O_TEXT, S_IREAD | S_IWRITE);

    CHECK(fd >= 0 && dup2(fd, 2) == 0 && close(fd) == 0);

    errno = ENOENT;
    perror("prog");
    CHECK(errno == ENOENT);
    errno = EBADF;
    perror(NULL);
    errno = 0;
    perror("");
    errno = 99;
    perror("x");

    /* after stderr's pending buffered output */
    CHECK(setvbuf(stderr, buf, _IOFBF, sizeof buf) == 0);
    fputs("pending ", stderr);
    errno = EACCES;
    perror("late");
    CHECK(errno == EACCES);     /* a buffered perror that succeeds */
    CHECK(fflush(stderr) == 0);
    CHECK(!ferror(stderr));
    return done();
}
