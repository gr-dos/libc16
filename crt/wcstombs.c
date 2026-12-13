/* wcstombs - libc16 (docs/spec/stdlib.md): one byte per character */

#include <stdlib.h>

size_t __cdecl wcstombs(char *s, const wchar_t *pwcs, size_t n)
{
    size_t i;

    for (i = 0; i < n; i++) {
        if (pwcs[i] > 255)
            return (size_t)-1;
        s[i] = (char)pwcs[i];
        if (pwcs[i] == 0)
            break;
    }
    return i;
}
