/* puts's two failure paths (docs/spec/stdio.md): tests/stdbuf/wrhook
 * fails DOS writes to handle 1, which is made the file PUTSFAIL.TXT, with
 * stdout unbuffered so that the string and the newline are separate
 * writes. A failed string write returns EOF and sets the error indicator
 * without attempting the newline; a failed newline write does the same
 * after the string. */

#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include "check.h"

void __cdecl wrhook_install(void);
void __cdecl wrhook_remove(void);
void __cdecl wrhook_watch(int fd);
unsigned __cdecl wrhook_count(void);
void __cdecl wrhook_fail(unsigned skip, unsigned err);

int main(void)
{
    static const char want[] = "ok1\r\nabc";
    char got[32];
    int out = dup(1), fd, n;

    fd = open("PUTSFAIL.TXT", O_WRONLY | O_CREAT | O_TRUNC | O_TEXT, S_IREAD | S_IWRITE);
    CHECK(out >= 0 && fd >= 0 && dup2(fd, 1) == 0 && close(fd) == 0);
    wrhook_install();

    /* no failure: one write for the string, one for the newline */
    wrhook_watch(1);
    CHECK(puts("ok1") == 0 && wrhook_count() == 2 && !ferror(stdout));

    /* the string's write fails: no newline is attempted */
    wrhook_watch(1);
    wrhook_fail(0, 5);
    CHECK(puts("xyz") == EOF);
    CHECK(ferror(stdout) && wrhook_count() == 1);
    clearerr(stdout);

    /* the string is written, the newline's write fails */
    wrhook_watch(1);
    wrhook_fail(1, 5);
    CHECK(puts("abc") == EOF);
    CHECK(ferror(stdout) && wrhook_count() == 2);
    clearerr(stdout);

    wrhook_watch(-1);
    wrhook_remove();
    CHECK(dup2(out, 1) == 0 && close(out) == 0);

    fd = open("PUTSFAIL.TXT", O_RDONLY | O_BINARY);
    n = read(fd, got, sizeof got);
    CHECK(fd >= 0 && n == (int)strlen(want) && memcmp(got, want, n) == 0);
    CHECK(close(fd) == 0 && unlink("PUTSFAIL.TXT") == 0);
    return done();
}
