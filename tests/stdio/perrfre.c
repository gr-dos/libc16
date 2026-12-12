/* perror after freopen (docs/spec/stdio.md): perror writes through the
 * stderr stream, not to DOS handle 2 directly, so after freopen
 * redirects stderr its message is in the newly associated file. */

#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <string.h>
#include "check.h"

int main(void)
{
    static const char want[] = "example: No such file or directory\r\n";
    char got[64];
    int fd, n;

    CHECK(freopen("PERRFRE.ERR", "w", stderr) == stderr);
    errno = ENOENT;
    perror("example");
    CHECK(errno == ENOENT && !ferror(stderr));
    CHECK(fclose(stderr) == 0);

    fd = open("PERRFRE.ERR", O_RDONLY | O_BINARY);
    CHECK(fd >= 0);
    n = read(fd, got, sizeof got);
    CHECK(n == (int)strlen(want) && memcmp(got, want, n) == 0);
    CHECK(close(fd) == 0 && unlink("PERRFRE.ERR") == 0);
    return done();
}
