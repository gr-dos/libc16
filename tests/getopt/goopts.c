/* goopts (docs/spec/getopt.md): getopt over argument vectors built here,
 * each scan restarted with optind = 0: options alone and in clusters,
 * arguments attached and separate, an argument that begins with '-', the
 * end at "--", "-", a non-option, a null entry and argc; an unknown
 * option, ':' as an option, and a missing argument, with and without
 * messages (opterr, a leading ':'), and the messages themselves, read
 * back from a file put on handle 2; a byte from 80h as an option; and a
 * restart in the middle of a cluster. Then (#88 F5) an empty optstring,
 * an empty argument (a non-null optarg), an unknown option inside a
 * cluster, 0xFF returned as 255, valid options with opterr 0, and calls
 * after -1, with and without a restart. */

#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "check.h"

#define ARGC(v) ((int)(sizeof v / sizeof v[0]) - 1)

/* each vector ends with its null entry, as main's does */
static char *basic[] = { "PROG", "-a", "-b", "val", "-cfoo", "file", "-a", NULL };
static char *cluster[] = { "PROG", "-ab", "-ax", "y", "-axz", NULL };
static char *dashes[] = { "PROG", "-a", "--", "-b", NULL };
static char *dash[] = { "PROG", "-", "-a", NULL };
static char *nonopt[] = { "PROG", "file", "-a", NULL };
static char *nullv[] = { "PROG", "-a", NULL, "-b", NULL };
static char *minus[] = { "PROG", "-b", "-a", "-b", "--", NULL };
static char *unknown[] = { "PROG", "-z", "-a:", NULL };
static char *last[] = { "PROG", "-a", "-b", NULL };
static char *inner[] = { "PROG", "-ab", NULL };
static char *high[] = { "PROG", "-\xe9", NULL };
static char *abc[] = { "PROG", "-abc", NULL };
static char *empty[] = { "PROG", "-b", "", "-b", NULL };
static char *mid[] = { "PROG", "-azb", "-a", NULL };
static char *ff[] = { "PROG", "-\xff", NULL };
static char *after[] = { "PROG", "-a", "--", "-b", "file", NULL };
static char *quiet[] = { "PROG", "-a", "-bx", NULL };

static int next(char **v, int argc, const char *opts)
{
    return getopt(argc, v, opts);
}

int main(void)
{
    int saved, fd, n;
    char msgs[200];
    static const char want[] =
        "PROG: invalid option -- z\n"
        "PROG: invalid option -- :\n"
        "PROG: option requires an argument -- b\n"
        "PROG: option requires an argument -- b\n"
        "PROG: invalid option -- a\n"
        "PROG: invalid option -- z\n";

    /* the initial values */
    CHECK(optind == 1 && opterr == 1 && optarg == NULL);

    /* alone, attached, separate; a non-option ends the scan */
    CHECK(next(basic, ARGC(basic), "ab:c:") == 'a' && optind == 2 && optarg == NULL && optopt == 'a');
    CHECK(next(basic, ARGC(basic), "ab:c:") == 'b' && optind == 4 && strcmp(optarg, "val") == 0);
    CHECK(next(basic, ARGC(basic), "ab:c:") == 'c' && optind == 5 && strcmp(optarg, "foo") == 0);
    CHECK(optarg == basic[4] + 2);              /* inside the argument itself */
    CHECK(next(basic, ARGC(basic), "ab:c:") == -1 && optind == 5 && optarg == NULL);
    CHECK(next(basic, ARGC(basic), "ab:c:") == -1 && optind == 5);

    /* clusters: optind moves only after the last character */
    optind = 0;
    CHECK(next(cluster, ARGC(cluster), "abx:z") == 'a' && optind == 1);
    CHECK(next(cluster, ARGC(cluster), "abx:z") == 'b' && optind == 2);
    CHECK(next(cluster, ARGC(cluster), "abx:z") == 'a' && optind == 2);
    CHECK(next(cluster, ARGC(cluster), "abx:z") == 'x' && optind == 4 && optarg == cluster[3]);
    CHECK(next(cluster, ARGC(cluster), "abx:z") == 'a' && optind == 4);
    CHECK(next(cluster, ARGC(cluster), "abx:z") == 'x' && optind == 5 && strcmp(optarg, "z") == 0);
    CHECK(next(cluster, ARGC(cluster), "abx:z") == -1 && optind == 5);

    /* "--" is skipped and ends; "-" alone, a non-option and a null entry
     * end without being skipped */
    optind = 0;
    CHECK(next(dashes, ARGC(dashes), "ab") == 'a');
    CHECK(next(dashes, ARGC(dashes), "ab") == -1 && optind == 3);
    optind = 0;
    CHECK(next(dash, ARGC(dash), "a") == -1 && optind == 1);
    optind = 0;
    CHECK(next(nonopt, ARGC(nonopt), "a") == -1 && optind == 1);
    optind = 0;
    CHECK(next(nullv, 4, "ab") == 'a' && next(nullv, 4, "ab") == -1 && optind == 2);
    optind = 0;
    CHECK(next(basic, 0, "a") == -1 && next(basic, 1, "a") == -1 && optind == 1);

    /* an argument may begin with '-', or be "--" */
    optind = 0;
    CHECK(next(minus, ARGC(minus), "ab:") == 'b' && optarg == minus[2] && optind == 3);
    CHECK(next(minus, ARGC(minus), "ab:") == 'b' && optarg == minus[4] && optind == 5);
    CHECK(next(minus, ARGC(minus), "ab:") == -1);

    /* the messages go to the stderr stream: put a file on handle 2 */
    CHECK((saved = dup(2)) > 2);
    CHECK((fd = open("MSGS.TXT", O_RDWR | O_CREAT | O_TRUNC | O_BINARY, 0600)) > 2);
    CHECK(dup2(fd, 2) == 0 && close(fd) == 0);

    /* unknown options, ':' among them: '?' and optopt, a message each */
    optind = 0;
    CHECK(next(unknown, ARGC(unknown), "ab:") == '?' && optopt == 'z' && optind == 2);
    CHECK(next(unknown, ARGC(unknown), "ab:") == 'a' && optind == 2);
    CHECK(next(unknown, ARGC(unknown), "ab:") == '?' && optopt == ':' && optind == 3);
    CHECK(next(unknown, ARGC(unknown), "ab:") == -1);

    /* a missing argument, at the end of the vector and of a cluster */
    optind = 0;
    CHECK(next(last, ARGC(last), "ab:") == 'a');
    CHECK(next(last, ARGC(last), "ab:") == '?' && optopt == 'b' && optind == 3 && optarg == NULL);
    CHECK(next(last, ARGC(last), "ab:") == -1);
    optind = 0;
    CHECK(next(inner, ARGC(inner), "ab:") == 'a');
    CHECK(next(inner, ARGC(inner), "ab:") == '?' && optopt == 'b' && optind == 2);

    /* silent: opterr 0, '?' still; a leading ':', and ':' for a missing
     * argument */
    opterr = 0;
    optind = 0;
    CHECK(next(unknown, ARGC(unknown), "ab:") == '?' && optopt == 'z');
    optind = 0;
    CHECK(next(last, ARGC(last), "ab:") == 'a' && next(last, ARGC(last), "ab:") == '?');
    opterr = 1;
    optind = 0;
    CHECK(next(unknown, ARGC(unknown), ":ab:") == '?' && optopt == 'z');
    optind = 0;
    CHECK(next(last, ARGC(last), ":ab:") == 'a');
    CHECK(next(last, ARGC(last), ":ab:") == ':' && optopt == 'b' && optind == 3);

    /* an empty optstring: every option is unknown */
    optind = 0;
    CHECK(next(last, ARGC(last), "") == '?' && optopt == 'a' && optind == 2);

    /* an unknown option inside a cluster, and the valid ones after it */
    optind = 0;
    CHECK(next(mid, ARGC(mid), "ab") == 'a' && optind == 1);
    CHECK(next(mid, ARGC(mid), "ab") == '?' && optopt == 'z' && optind == 1);
    CHECK(next(mid, ARGC(mid), "ab") == 'b' && optind == 2);
    CHECK(next(mid, ARGC(mid), "ab") == 'a' && optind == 3);
    CHECK(next(mid, ARGC(mid), "ab") == -1);

    CHECK(fflush(stderr) == 0);
    CHECK(dup2(saved, 2) == 0 && close(saved) == 0);
    CHECK((fd = open("MSGS.TXT", O_RDONLY | O_BINARY)) >= 0);
    n = read(fd, msgs, sizeof msgs);
    CHECK(close(fd) == 0 && unlink("MSGS.TXT") == 0);
    CHECK(n == (int)sizeof want - 1 && memcmp(msgs, want, n) == 0);

    /* a byte from 80h is an option like any other, and positive */
    optind = 0;
    CHECK(next(high, ARGC(high), "\xe9") == 0xe9 && optopt == 0xe9);

    /* optind = 0 restarts even in the middle of a cluster; optind = 1
     * restarts after a scan that returned -1 */
    optind = 0;
    CHECK(next(abc, ARGC(abc), "abc") == 'a' && next(abc, ARGC(abc), "abc") == 'b');
    optind = 0;
    CHECK(next(abc, ARGC(abc), "abc") == 'a' && next(abc, ARGC(abc), "abc") == 'b');
    CHECK(next(abc, ARGC(abc), "abc") == 'c' && next(abc, ARGC(abc), "abc") == -1);
    optind = 1;
    CHECK(next(abc, ARGC(abc), "abc") == 'a');
    /* a required argument may be empty: optarg is "", not null */
    optind = 0;
    CHECK(next(empty, ARGC(empty), "b:") == 'b' && optarg == empty[2] && *optarg == '\0' && optind == 3);
    CHECK(next(empty, ARGC(empty), "b:") == '?' && optarg == NULL && optind == 4);

    /* 0xFF is 255, not -1 */
    optind = 0;
    CHECK(next(ff, ARGC(ff), "\xff") == 255 && optopt == 255);

    /* valid options with opterr 0: the same results */
    opterr = 0;
    optind = 0;
    CHECK(next(quiet, ARGC(quiet), "ab:") == 'a');
    CHECK(next(quiet, ARGC(quiet), "ab:") == 'b' && strcmp(optarg, "x") == 0);
    CHECK(next(quiet, ARGC(quiet), "ab:") == -1 && optind == 3);
    opterr = 1;

    /* after -1: an operand, "-" or the end returns -1 again with optind
     * unchanged; after "--", optind points past it, so a further call
     * without a restart reads the next argument as it stands, here "-b"
     * (docs/spec/getopt.md, "After -1") */
    optind = 0;
    CHECK(next(after, ARGC(after), "ab") == 'a');
    CHECK(next(after, ARGC(after), "ab") == -1 && optind == 3);
    CHECK(next(after, ARGC(after), "ab") == 'b' && optind == 4);
    CHECK(next(after, ARGC(after), "ab") == -1 && optind == 4);
    CHECK(next(after, ARGC(after), "ab") == -1 && optind == 4);
    return done();
}
