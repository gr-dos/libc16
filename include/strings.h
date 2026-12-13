/* strings.h - libc16: POSIX's strcasecmp and strncasecmp, also declared
 * by <string.h> (docs/spec/string.md, "POSIX functions"). Only these and
 * size_t; none of the BSD functions POSIX lists here. */

#ifndef _LIBC16_STRINGS_H
#define _LIBC16_STRINGS_H

#include <_libc16.h>

#ifndef _LIBC16_SIZE_T
#define _LIBC16_SIZE_T
typedef unsigned size_t;
#endif

int __cdecl strcasecmp(const char *s1, const char *s2);
int __cdecl strncasecmp(const char *s1, const char *s2, size_t n);

#endif
