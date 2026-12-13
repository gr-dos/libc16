/* puts - libc16 (docs/spec/stdio.md) */

#include <stdio.h>

int __cdecl puts(const char *s)
{
    if (fputs(s, stdout) == EOF || fputc('\n', stdout) == EOF)
        return EOF;
    return 0;
}
