/* tmpfile's files are removed at termination (docs/spec/stdio.md,
 * "Temporary files"); tmpchk checks after the program has ended. */

#include <stdio.h>
#include <stdlib.h>
#include "check.h"

int main(void)
{
    static char buf[64];
    FILE *a, *b, *keep;

    CHECK((a = tmpfile()) != NULL && (b = tmpfile()) != NULL);
    CHECK(setvbuf(b, buf, _IOFBF, sizeof buf) == 0);
    CHECK(fputs("pending", b) == 0 && fputs("written", a) == 0);
    /* a stream of the program's own, with output pending at exit */
    CHECK((keep = fopen("KEEP.TXT", "w")) != NULL);
    CHECK(setvbuf(keep, NULL, _IOFBF, 0) == 0 && fputs("kept", keep) == 0);
    exit(done());
    return 1;
}
