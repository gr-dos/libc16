/* setlocale - libc16 (docs/spec/locale.md): only the C locale */

#include <locale.h>

char * __cdecl setlocale(int category, const char *locale)
{
    static char c[] = "C";

    if ((unsigned)category > LC_TIME)
        return NULL;
    if (locale != NULL && locale[0] != '\0' && (locale[0] != 'C' || locale[1] != '\0'))
        return NULL;
    return c;
}
