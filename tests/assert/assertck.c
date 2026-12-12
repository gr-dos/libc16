/* What the failed assertion in tests/assert/assertf wrote to handle 2 */

#include <fcntl.h>
#include <io.h>
#include <string.h>
#include "check.h"

int main(void)
{
    static const char want[] =
        "Assertion failed: n + ONE == 3, file assertf.c, line 4660\r\n"
        "abnormal program termination\r\n";
    char buf[128];
    int fd, n;

    fd = open("ASSERT.ERR", O_RDONLY | O_BINARY);
    CHECK(fd >= 0);
    n = read(fd, buf, sizeof buf);
    CHECK(n == (int)strlen(want) && memcmp(buf, want, n) == 0);
    CHECK(close(fd) == 0);
    return done();
}
