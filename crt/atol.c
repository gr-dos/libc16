/* atol - libc16 (docs/spec/format.md; C89 7.10.1.3)
 *
 * As atoi, it reads the number itself rather than linking strtol. The
 * value is accumulated modulo 2^32 in unsigned arithmetic, overflow
 * included, which is the result the spec gives. */

#include <stdlib.h>

long __cdecl atol(const char *nptr)
{
    const unsigned char *s = (const unsigned char *)nptr;
    unsigned long value = 0;
    char negative = 0;

    /* Space, \t, \n, \v, \f and \r: the "C" locale's white space. */
    while (*s == ' ' || (*s >= '\t' && *s <= '\r'))
        s++;
    if (*s == '-') {
        negative = 1;
        s++;
    } else if (*s == '+') {
        s++;
    }
    while (*s >= '0' && *s <= '9')
        value = (value << 3) + (value << 1) + (*s++ - '0');
    if (negative)
        value = 0 - value;
    return (long)value;
}
