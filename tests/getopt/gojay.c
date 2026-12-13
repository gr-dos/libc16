/* gojay (docs/spec/getopt.md; #88 F2): getopt compiled with plain char
 * signed (tests/getopt/half/getoptj.c, linked before the library) still
 * matches option characters from 80h, alone, clustered, and taking an
 * argument, and returns each as a positive unsigned byte: 0xE9 and 0xFF
 * (as a signed char, -1, the value that ends the scan) among them. An
 * unknown high byte is still '?' with optopt positive. */

#include <stddef.h>
#include <unistd.h>
#include "check.h"

#define ARGC(v) ((int)(sizeof v / sizeof v[0]) - 1)

static char *high[] = { "PROG", "-\xe9", "-\xff\x80", "-\xa0" "arg", "-\xfe", NULL };

int main(void)
{
    static const char opts[] = "\xe9\xff\x80\xa0:";

    opterr = 0;
    CHECK(getopt(ARGC(high), high, opts) == 0xe9 && optind == 2);
    CHECK(getopt(ARGC(high), high, opts) == 0xff && optind == 2);
    CHECK(getopt(ARGC(high), high, opts) == 0x80 && optind == 3);
    CHECK(getopt(ARGC(high), high, opts) == 0xa0 && optind == 4 && optarg == high[3] + 2);
    CHECK(getopt(ARGC(high), high, opts) == '?' && optopt == 0xfe && optind == 5);
    CHECK(getopt(ARGC(high), high, opts) == -1);
    return done();
}
