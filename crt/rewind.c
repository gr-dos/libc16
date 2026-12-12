/* rewind - libc16 (docs/spec/stdio.md) */

#include <stdio.h>

void __cdecl rewind(FILE *fp)
{
    (void)fseek(fp, 0L, SEEK_SET);
    fp->_flag &= ~_IOERR;
}
