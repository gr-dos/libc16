/* mbtowc - libc16 (docs/spec/stdlib.md): one byte per character */

#include <stdlib.h>

int __cdecl mbtowc(wchar_t *pwc, const char *s, size_t n)
{
    if (s == NULL)
        return 0;
    if (n == 0)
        return -1;
    if (pwc != NULL)
        *pwc = (unsigned char)*s;
    return *s != '\0';
}
