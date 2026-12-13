/* goargs (docs/spec/getopt.md): getopt over main's own arguments, as
 * DOS and the core startup split them (tests/getopt/cases):
 * -v -o OUT.TXT -qn5 -- -x FILE. The usual loop sees v, o with OUT.TXT,
 * q, and n with 5, and stops after "--" at -x, leaving two operands. It
 * links getopt and what its messages need, and no formatted output. */

#include <string.h>
#include <unistd.h>
#include "check.h"

int main(int argc, char *argv[])
{
    int c, v = 0, q = 0;
    const char *out = NULL, *num = NULL;

    while ((c = getopt(argc, argv, "vqo:n:")) != -1) {
        switch (c) {
        case 'v': v++; break;
        case 'q': q++; break;
        case 'o': out = optarg; break;
        case 'n': num = optarg; break;
        default: CHECK(0); break;
        }
    }
    CHECK(argc == 8);
    CHECK(v == 1 && q == 1);
    CHECK(out != NULL && strcmp(out, "OUT.TXT") == 0);
    CHECK(num != NULL && strcmp(num, "5") == 0);
    CHECK(optind == 6 && argc - optind == 2);
    CHECK(strcmp(argv[optind], "-x") == 0 && strcmp(argv[optind + 1], "FILE") == 0);
    return done();
}
