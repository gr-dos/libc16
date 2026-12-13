/* strspn - libc16 (docs/spec/string.md) */

#include <string.h>

size_t __cdecl strspn(const char *s, const char *accept)
{
    const char *p, *a;

    for (p = s; *p != '\0'; p++) {
        for (a = accept; *a != *p; a++) {
            if (*a == '\0')
                return (unsigned)p - (unsigned)s;
        }
    }
    return (unsigned)p - (unsigned)s;
}
