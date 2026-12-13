/* gostream (docs/spec/getopt.md, "Messages"; #88 F4): getopt's messages
 * follow the stderr FILE, not handle 2.
 *
 * - stderr closed, its handle 2 taken by OTHER.TXT, and reopened on
 *   ERR.TXT, so on another handle: valid options write nothing, and an
 *   unknown one writes its message to ERR.TXT, none to OTHER.TXT;
 * - stderr's handle made read-only, so the write fails: getopt still
 *   returns '?' (and ':' with a leading ':'), with optopt, and the
 *   stream's error indicator is set;
 * - stderr fully buffered with setvbuf: the message is buffered between
 *   two other lines, nothing reaches the file before fflush, and the
 *   three come out in order.
 *
 * stderr is put back on the console, on handle 2, at the end. */

#include <fcntl.h>
#include <io.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "check.h"

#define ARGC(v) ((int)(sizeof v / sizeof v[0]) - 1)

static char *valid[] = { "PROG", "-a", "-bx", "--", NULL };
static char *bad[] = { "PROG", "-z", NULL };
static char *missing[] = { "PROG", "-b", NULL };
static char buf[128];

/* the file holds exactly want; stderr is a text stream, so each \n of
 * its output is \r\n in the file */
static int holds(const char *name, const char *want)
{
    char got[100];
    int fd = open(name, O_RDONLY | O_BINARY), n;

    if (fd < 0)
        return 0;
    n = read(fd, got, sizeof got);
    close(fd);
    return n == (int)strlen(want) && memcmp(got, want, n) == 0;
}

int main(void)
{
    int saved, other, ro;

    CHECK((saved = dup(2)) > 2);

    /* stderr on a handle other than 2 */
    CHECK(fclose(stderr) == 0);
    other = open("OTHER.TXT", O_WRONLY | O_CREAT | O_TRUNC | O_BINARY, 0600);
    CHECK(other == 2);
    CHECK(freopen("ERR.TXT", "w", stderr) == stderr && fileno(stderr) > 2);
    optind = 0;
    CHECK(getopt(ARGC(valid), valid, "ab:") == 'a');
    CHECK(getopt(ARGC(valid), valid, "ab:") == 'b');
    CHECK(getopt(ARGC(valid), valid, "ab:") == -1);
    CHECK(fflush(stderr) == 0 && holds("ERR.TXT", ""));
    optind = 0;
    CHECK(getopt(ARGC(bad), bad, "ab:") == '?' && optopt == 'z');
    CHECK(fclose(stderr) == 0 && close(2) == 0);
    CHECK(holds("ERR.TXT", "PROG: invalid option -- z\r\n"));
    CHECK(holds("OTHER.TXT", ""));

    /* a write that fails: stderr back on handle 2, then a read-only
     * file put under it */
    CHECK(freopen("ERR.TXT", "w", stderr) == stderr && fileno(stderr) == 2);
    CHECK((ro = open("OTHER.TXT", O_RDONLY | O_BINARY)) > 2);
    CHECK(dup2(ro, 2) == 0 && close(ro) == 0);
    clearerr(stderr);
    optind = 0;
    CHECK(getopt(ARGC(bad), bad, "ab:") == '?' && optopt == 'z' && optind == 2);
    CHECK(ferror(stderr));
    clearerr(stderr);
    optind = 0;
    CHECK(getopt(ARGC(missing), missing, "ab:") == '?' && optopt == 'b');
    CHECK(ferror(stderr));
    optind = 0;
    CHECK(getopt(ARGC(missing), missing, ":ab:") == ':' && optopt == 'b');
    (void)fclose(stderr);               /* nothing pending; its handle closed */
    CHECK(holds("ERR.TXT", "") && holds("OTHER.TXT", ""));

    /* fully buffered: in order, and only at fflush */
    CHECK(freopen("ERR.TXT", "w", stderr) == stderr && fileno(stderr) == 2);
    CHECK(setvbuf(stderr, buf, _IOFBF, sizeof buf) == 0);
    CHECK(fputs("before\n", stderr) == 0);
    optind = 0;
    CHECK(getopt(ARGC(bad), bad, "ab:") == '?');
    CHECK(fputs("after\n", stderr) == 0);
    CHECK(holds("ERR.TXT", ""));
    CHECK(fflush(stderr) == 0);
    CHECK(holds("ERR.TXT", "before\r\nPROG: invalid option -- z\r\nafter\r\n"));
    CHECK(fclose(stderr) == 0);

    /* the console back on handle 2, free now, and stderr on it */
    CHECK(freopen("CON", "w", stderr) == stderr && fileno(stderr) == 2);
    CHECK(close(saved) == 0);
    CHECK(unlink("ERR.TXT") == 0 && unlink("OTHER.TXT") == 0);
    return done();
}
