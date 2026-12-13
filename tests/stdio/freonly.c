/* freopen alone redirects stdout (docs/spec/stdio.md): with no fopen or
 * setvbuf in the program, it links no stream table, fopen, buffering
 * engine, malloc, free or setvbuf, only the light bufhook and tmphook
 * pointers (tests/stdio/members). */

#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <string.h>
#include "check.h"

int main(void)
{
    char got[16];
    int saved = dup(1), fd, n;

    CHECK(saved > 2);
    CHECK(freopen("FREONLY.TXT", "w", stdout) == stdout && fileno(stdout) == 1);
    CHECK(fputs("only\n", stdout) == 0);
    CHECK(dup2(saved, 1) == 0 && close(saved) == 0);
    fd = open("FREONLY.TXT", O_RDONLY | O_BINARY);
    n = read(fd, got, sizeof got);
    CHECK(fd >= 0 && n == 6 && memcmp(got, "only\r\n", 6) == 0);
    CHECK(close(fd) == 0 && unlink("FREONLY.TXT") == 0);
    return done();
}
