/* getchar - libc16 (docs/spec/stdio.md); <stdio.h> also has a macro */

#include <stdio.h>

#undef getchar

int __cdecl getchar(void)
{
    return fgetc(stdin);
}
