/* fsetpos - libc16 (docs/spec/stdio.md) */

#include <stdio.h>

int __cdecl fsetpos(FILE *fp, const fpos_t *pos)
{
    return fseek(fp, *pos, SEEK_SET);
}
