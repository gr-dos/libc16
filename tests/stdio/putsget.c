/* puts and getchar (docs/spec/stdio.md): puts to unbuffered and then
 * fully buffered stdout, mixed with fputs and putchar, in text mode (the
 * expect file checks the lines); getchar, function and macro, reading
 * the redirected input GETCHAR.TXT, "ab" CR LF "c", to EOF. */

#include <stdio.h>
#include "check.h"

int main(void)
{
    static char buf[64];

    CHECK(puts("one") == 0);
    CHECK(puts("") == 0);
    fputs("two-", stdout);
    CHECK(puts("three") == 0);

    CHECK(setvbuf(stdout, buf, _IOFBF, sizeof buf) == 0);
    CHECK(puts("buffered") == 0);
    putchar('[');
    CHECK(puts("]") == 0);
    CHECK(fflush(stdout) == 0);
    CHECK(setvbuf(stdout, NULL, _IONBF, 0) == 0);

    CHECK(getchar() == 'a');
    CHECK((getchar)() == 'b');
    CHECK(getchar() == '\n');
    CHECK((getchar)() == 'c');
    CHECK(!feof(stdin));
    CHECK(getchar() == EOF);
    CHECK(feof(stdin) && !ferror(stdin));
    CHECK((getchar)() == EOF);
    return done();
}
