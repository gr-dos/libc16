/* freopen keeps the standard streams on handles 0, 1 and 2
 * (docs/spec/stdio.md): with lower handles closed, DOS would give the new
 * file a lower one, and freopen moves it back; a child process inherits
 * the redirection. A closed standard stream whose handle another file has
 * since taken is not moved onto it; once that handle is free again, the
 * next freopen moves the stream back onto it, even with a lower handle
 * free (#87 F3), and a child inherits that. Every handle is put back at
 * the end. */

#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <process.h>
#include <stdio.h>
#include <string.h>
#include "check.h"

static char got[64];

static int is(const char *path, const char *want)
{
    int fd = open(path, O_RDONLY | O_BINARY), n;

    if (fd < 0)
        return 0;
    n = read(fd, got, sizeof got - 1);
    close(fd);
    return n == (int)strlen(want) && memcmp(got, want, n) == 0;
}

/* handle fd is closed */
static int closed(int fd)
{
    int d = dup(fd);

    if (d >= 0) {
        close(d);
        return 0;
    }
    return errno == EBADF;
}

int main(void)
{
    int s0, s1, s2, fd;

    CHECK((s0 = dup(0)) > 2 && (s1 = dup(1)) > 2 && (s2 = dup(2)) > 2);

    /* stdout, handle 0 closed: the file goes to 1, and 0 stays closed */
    CHECK(close(0) == 0);
    CHECK(freopen("FRE1.TXT", "w", stdout) == stdout && fileno(stdout) == 1);
    CHECK(closed(0));
    CHECK(puts("one") == 0 && fflush(stdout) == 0);
    /* a child inherits handle 1 */
    CHECK(spawnl(P_WAIT, "FREKID.EXE", "FREKID.EXE", NULL) == 0);
    CHECK(fclose(stdout) == 0);

    /* stderr, closed before, with handles 0 and 1 closed */
    CHECK(fclose(stderr) == 0 && closed(1) && closed(2));
    CHECK(freopen("FRE2.TXT", "w", stderr) == stderr && fileno(stderr) == 2);
    CHECK(closed(0) && closed(1));
    CHECK(fputs("two\n", stderr) == 0 && fclose(stderr) == 0);

    /* stdout closed and its handle taken by another file: freopen
     * leaves that file alone and gives stdout another handle */
    CHECK(dup2(s0, 0) == 0 && dup2(s2, 2) == 0);
    fd = open("FRE3.TXT", O_WRONLY | O_CREAT | O_TRUNC | O_BINARY, 0x180);
    CHECK(fd == 1);
    CHECK(freopen("FRE4.TXT", "wb", stdout) == stdout && fileno(stdout) > 2);
    CHECK(write(1, "other", 5) == 5 && fputs("four", stdout) == 0);

    /* that file closed, and handle 0 too: stdout, still on its other
     * handle, is reopened on 1, not on 0, the lowest free; the stream is
     * known by its FILE, not by the handle it had (#87 F3) */
    CHECK(close(1) == 0 && close(0) == 0);
    CHECK(freopen("FRE5.TXT", "w", stdout) == stdout && fileno(stdout) == 1);
    CHECK(closed(0));
    CHECK(puts("five") == 0 && fflush(stdout) == 0);
    CHECK(spawnl(P_WAIT, "FREKID.EXE", "FREKID.EXE", NULL) == 0);
    CHECK(fclose(stdout) == 0 && dup2(s0, 0) == 0);

    /* everything back */
    CHECK(dup2(s1, 1) == 0);
    CHECK(close(s0) == 0 && close(s1) == 0 && close(s2) == 0);

    CHECK(is("FRE1.TXT", "one\r\nkid\r\n"));
    CHECK(is("FRE2.TXT", "two\r\n"));
    CHECK(is("FRE3.TXT", "other"));
    CHECK(is("FRE4.TXT", "four"));
    CHECK(is("FRE5.TXT", "five\r\nkid\r\n"));
    unlink("FRE1.TXT");
    unlink("FRE2.TXT");
    unlink("FRE3.TXT");
    unlink("FRE4.TXT");
    unlink("FRE5.TXT");
    return done();
}
