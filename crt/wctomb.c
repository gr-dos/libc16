/* wctomb - libc16 (docs/spec/stdlib.md): one byte per character */

#include <stdlib.h>

int __cdecl wctomb(char *s, wchar_t wc)
{
    if (s == NULL)
        return 0;
    if (wc > 255)
        return -1;
    *s = (char)wc;
    return 1;
}
