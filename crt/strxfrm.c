/* strxfrm - libc16 (docs/spec/string.md): in the C locale, a copy of at
 * most n characters, the terminator included. n counts down while
 * copying, then the rest of src is only counted; the length is a size_t
 * counter, never a pointer difference, so it is right past 32767. */

#include <string.h>

size_t __cdecl strxfrm(char *dst, const char *src, size_t n)
{
    size_t len = 0;

    for (; n != 0; n--, len++)
        if ((*dst++ = *src++) == '\0')
            return len;
    for (; *src != '\0'; src++)
        len++;
    return len;
}
