/* mbstowcs - libc16 (docs/spec/stdlib.md): one byte per character */

#include <stdlib.h>

size_t __cdecl mbstowcs(wchar_t *pwcs, const char *s, size_t n)
{
    size_t i;

    for (i = 0; i < n; i++) {
        pwcs[i] = (unsigned char)s[i];
        if (s[i] == '\0')
            break;
    }
    return i;
}
