/* What perror wrote to handle 2 in tests/stdio/perror */

#include <fcntl.h>
#include <io.h>
#include <string.h>
#include "check.h"

int main(void)
{
    static const char want[] =
        "prog: No such file or directory\r\n"
        "Bad file number\r\n"
        "No error\r\n"
        "x: Unknown error\r\n"
        "pending late: Permission denied\r\n";
    char buf[256];
    int fd, n;

    fd = open("PERROR.ERR", O_RDONLY | O_BINARY);
    CHECK(fd >= 0);
    n = read(fd, buf, sizeof buf);
    CHECK(n == (int)strlen(want) && memcmp(buf, want, n) == 0);
    CHECK(close(fd) == 0);
    return done();
}
