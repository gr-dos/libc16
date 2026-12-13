/* mblen - libc16 (docs/spec/stdlib.md): one byte per character */

#include <stdlib.h>

int __cdecl mblen(const char *s, size_t n)
{
    if (s == NULL)
        return 0;
    if (n == 0)
        return -1;
    return *s != '\0';
}
