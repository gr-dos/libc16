/* fgetpos - libc16 (docs/spec/stdio.md) */

#include <stdio.h>

int __cdecl fgetpos(FILE *fp, fpos_t *pos)
{
    long r = ftell(fp);

    if (r == -1L)
        return -1;
    *pos = r;
    return 0;
}
