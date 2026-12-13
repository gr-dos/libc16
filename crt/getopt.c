/* getopt - libc16 (docs/spec/getopt.md; POSIX.1-2008 getopt)
 *
 * One option character per call. next points at the next option
 * character of the cluster in argv[optind] ("-abc"), or is null between
 * arguments; it is reset when optind is set to 0. Messages go to the
 * stderr stream with fputs, as perror's do, and only if opterr is
 * nonzero and optstring does not begin with ':'. */

#include <stdio.h>
#include <unistd.h>

char *optarg;
int optind = 1;
int opterr = 1;
int optopt;

static const char *next;

/* The messages, after the program's name; the ? is replaced by the
 * option character. */
static char bad[] = ": invalid option -- ?\n";
static char missing[] = ": option requires an argument -- ?\n";

int __cdecl getopt(int argc, char *const argv[], const char *optstring)
{
    const char *o;
    const char *a;
    char *what = NULL;
    int c;

    optarg = NULL;
    if (optind == 0) {
        optind = 1;
        next = NULL;
    }
    if (next == NULL) {
        if (optind >= argc || (a = argv[optind]) == NULL || a[0] != '-' || a[1] == '\0')
            return -1;
        if (a[1] == '-' && a[2] == '\0') {
            optind++;
            return -1;
        }
        next = a + 1;
    }
    c = (unsigned char)*next++;
    optopt = c;
    /* compared as unsigned bytes, as c was read, whatever plain char's
     * signedness (#88 F2) */
    for (o = optstring; *o != '\0' && (unsigned char)*o != c; o++)
        ;
    if (c == ':' || *o == '\0') {
        bad[sizeof bad - 3] = (char)c;
        what = bad;
    } else if (o[1] == ':') {
        /* the argument: the rest of this one, or all of the next */
        if (*next != '\0')
            optarg = (char *)next;
        else if (optind + 1 < argc)
            optarg = argv[++optind];
        if (optarg == NULL) {
            missing[sizeof missing - 3] = (char)c;
            what = missing;
        }
        next = NULL;
        optind++;
    }
    if (next != NULL && *next == '\0') {
        optind++;
        next = NULL;
    }
    if (what == NULL)
        return c;
    if (optstring[0] == ':')
        return what == missing ? ':' : '?';
    if (opterr) {
        (void)fputs(argv[0], stderr);
        (void)fputs(what, stderr);
    }
    return '?';
}
