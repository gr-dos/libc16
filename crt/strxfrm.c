/* strxfrm - libc16 (docs/spec/string.md): in the C locale, a copy of at
 * most n characters, the terminator included */

#include <string.h>

size_t __cdecl strxfrm(char *dst, const char *src, size_t n)
{
    const char *s = src;

    while (*s != '\0') {
        if ((size_t)(s - src) < n)
            *dst++ = *s;
        s++;
    }
    if ((size_t)(s - src) < n)
        *dst = '\0';
    return s - src;
}
