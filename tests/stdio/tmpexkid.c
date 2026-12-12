/* Run by tmpexit: ends through exit with temporary files open, one with
 * pending buffered output, and a file of its own with pending output,
 * from the directory TMPEX, which holds an unrelated file of one of the
 * temporary files' names (docs/spec/stdio.md, "Temporary files"). */

#include <direct.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    static char buf[64];
    FILE *a, *b, *keep;

    if ((a = tmpfile()) == NULL || (b = tmpfile()) == NULL)
        return 2;
    if (setvbuf(b, buf, _IOFBF, sizeof buf) != 0
        || fputs("pending", b) != 0 || fputs("written", a) != 0)
        return 3;
    if ((keep = fopen("KEEP.TXT", "w")) == NULL
        || setvbuf(keep, NULL, _IOFBF, 0) != 0 || fputs("kept", keep) != 0)
        return 4;
    if (chdir("TMPEX") != 0)
        return 5;
    exit(0);
    return 1;
}
