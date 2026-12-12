/* limits.h - libc16 (C89 5.2.4.2.1). Plain char is unsigned in wcc unless
 * the program is compiled with -j, which defines __CHAR_SIGNED__. */

#ifndef _LIBC16_LIMITS_H
#define _LIBC16_LIMITS_H

#include <_libc16.h>

#define CHAR_BIT   8
#define SCHAR_MIN  (-128)
#define SCHAR_MAX  127
#define UCHAR_MAX  255
#ifdef __CHAR_SIGNED__
#define CHAR_MIN   SCHAR_MIN
#define CHAR_MAX   SCHAR_MAX
#else
#define CHAR_MIN   0
#define CHAR_MAX   UCHAR_MAX
#endif
#define MB_LEN_MAX 1
#define SHRT_MIN   (-32767 - 1)
#define SHRT_MAX   32767
#define USHRT_MAX  65535U
#define INT_MIN    (-32767 - 1)
#define INT_MAX    32767
#define UINT_MAX   65535U
#define LONG_MIN   (-2147483647L - 1)
#define LONG_MAX   2147483647L
#define ULONG_MAX  4294967295UL
#define LLONG_MIN  (-9223372036854775807LL - 1)
#define LLONG_MAX  9223372036854775807LL
#define ULLONG_MAX 18446744073709551615ULL

#endif
