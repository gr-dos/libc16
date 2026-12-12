/* strcoll - libc16 (docs/spec/string.md): strcmp, in the C locale */

#include <string.h>

int __cdecl strcoll(const char *s1, const char *s2)
{
    return strcmp(s1, s2);
}
