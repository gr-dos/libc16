/* strnlen - libc16 (docs/spec/string.md, "POSIX functions")
 *
 * Counts in a size_t, comparing with maxlen before each byte is read, so
 * no byte past the maxlen-th is read and no pointers are subtracted. */

#include <string.h>

size_t __cdecl strnlen(const char *s, size_t maxlen)
{
    size_t n;

    for (n = 0; n < maxlen && s[n] != '\0'; n++)
        ;
    return n;
}
