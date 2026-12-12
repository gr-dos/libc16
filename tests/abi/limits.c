/* limits.c - compile-time checks of <limits.h> and <stddef.h> (docs/ABI.md).
 * tests/check-abi compiles this with and without -j: it compiles only if
 * every value matches the compiler's own types under the flags used. */

#include <limits.h>
#include <stddef.h>

#define CHECK(name, cond) typedef char name[(cond) ? 1 : -1]

/* usable in #if, and one of the two plain char ranges */
#if CHAR_BIT != 8 || MB_LEN_MAX != 1
#error CHAR_BIT or MB_LEN_MAX
#endif
#if !(CHAR_MIN == 0 && CHAR_MAX == UCHAR_MAX) && \
    !(CHAR_MIN == SCHAR_MIN && CHAR_MAX == SCHAR_MAX)
#error CHAR_MIN and CHAR_MAX are not a plain char range
#endif

/* plain char: both limits representable, and CHAR_MAX + 1 wraps to CHAR_MIN */
CHECK(char_min, (char)CHAR_MIN == CHAR_MIN);
CHECK(char_max, (char)CHAR_MAX == CHAR_MAX);
CHECK(char_wrap, (char)(CHAR_MAX + 1) == CHAR_MIN);

/* the unsigned maxima are all bits set; the signed limits are two's complement */
CHECK(uchar_max, UCHAR_MAX == (unsigned char)-1);
CHECK(ushrt_max, USHRT_MAX == (unsigned short)-1);
CHECK(uint_max, UINT_MAX == (unsigned)-1);
CHECK(ulong_max, ULONG_MAX == (unsigned long)-1);
CHECK(ullong_max, ULLONG_MAX == (unsigned long long)-1);
CHECK(schar_max, SCHAR_MAX == UCHAR_MAX / 2 && SCHAR_MIN == -SCHAR_MAX - 1);
CHECK(shrt_max, SHRT_MAX == USHRT_MAX / 2 && SHRT_MIN == -SHRT_MAX - 1);
CHECK(int_max, INT_MAX == UINT_MAX / 2 && INT_MIN == -INT_MAX - 1);
CHECK(long_max, LONG_MAX == ULONG_MAX / 2 && LONG_MIN == -LONG_MAX - 1);
CHECK(llong_max, LLONG_MAX == ULLONG_MAX / 2 && LLONG_MIN == -LLONG_MAX - 1);
CHECK(schar_wrap, (signed char)(SCHAR_MAX + 1) == SCHAR_MIN);

/* <stddef.h> */
CHECK(size_t_size, sizeof (size_t) == 2 && (size_t)-1 == UINT_MAX);
CHECK(sizeof_type, sizeof (sizeof (int)) == sizeof (size_t));
CHECK(ptrdiff_t_size, sizeof (ptrdiff_t) == 2 && (ptrdiff_t)-1 < 0);
CHECK(wchar_t_size, sizeof (wchar_t) == sizeof L'x' && sizeof (wchar_t) == 2);
CHECK(wchar_t_range, (wchar_t)L'\xffff' == L'\xffff' && (wchar_t)-1 == USHRT_MAX);

struct offsets { int a; long b; char c; };
CHECK(offsetof_b, offsetof(struct offsets, b) == sizeof (int));
CHECK(offsetof_c, offsetof(struct offsets, c) == sizeof (int) + sizeof (long));
