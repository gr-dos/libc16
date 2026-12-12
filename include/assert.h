/* assert.h - libc16 (C89 7.2; docs/spec/assert.md). Deliberately has no
 * include guard around assert: each inclusion defines it again from whether
 * NDEBUG is defined at that point. */

#include <_libc16.h>

#ifndef _LIBC16_ASSERT_H
#define _LIBC16_ASSERT_H
void __cdecl __libc16_assert(const char *expr, const char *file, unsigned line);
#endif

#undef assert
#ifdef NDEBUG
#define assert(ignore) ((void)0)
#else
#define assert(expression) \
    ((expression) ? (void)0 : __libc16_assert(#expression, __FILE__, (unsigned)__LINE__))
#endif
