/* stdint.c - compile-time checks of <stdint.h> (docs/spec/stdint.md).
 * tests/check-abi compiles this in every model, with and without -j and
 * with -za: it compiles only if every type is exactly the one specified
 * and every limit has the value and type C99 7.18.2 requires. With
 * -DWRONG=1 to 3 it must not compile, which shows that the checks can
 * fail. */

#include <limits.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdint.h>             /* twice is harmless */

#define CHECK(name, cond) typedef char name[(cond) ? 1 : -1]

/* the exact type: pointers to it and to T convert both ways without a
 * cast (-wx -we makes any mismatch an error) */
#define SAME(t, T) T *to_##t = (t *)0; t *from_##t = (T *)0

SAME(int8_t, signed char);
SAME(uint8_t, unsigned char);
SAME(int16_t, int);
SAME(uint16_t, unsigned);
SAME(int32_t, long);
SAME(uint32_t, unsigned long);
SAME(int64_t, long long);
SAME(uint64_t, unsigned long long);
SAME(int_least8_t, signed char);
SAME(uint_least8_t, unsigned char);
SAME(int_least16_t, int);
SAME(uint_least16_t, unsigned);
SAME(int_least32_t, long);
SAME(uint_least32_t, unsigned long);
SAME(int_least64_t, long long);
SAME(uint_least64_t, unsigned long long);
SAME(int_fast8_t, int);
SAME(uint_fast8_t, unsigned);
SAME(int_fast16_t, int);
SAME(uint_fast16_t, unsigned);
SAME(int_fast32_t, long);
SAME(uint_fast32_t, unsigned long);
SAME(int_fast64_t, long long);
SAME(uint_fast64_t, unsigned long long);
SAME(intmax_t, long long);
SAME(uintmax_t, unsigned long long);
#ifdef __SMALL__
SAME(intptr_t, int);
SAME(uintptr_t, unsigned);
#else
SAME(intptr_t, long);
SAME(uintptr_t, unsigned long);
#endif

/* a data pointer fits; in the large model a function pointer too */
CHECK(intptr_size, sizeof (intptr_t) == sizeof (void *) && sizeof (uintptr_t) == sizeof (void *));
CHECK(fnptr_size, sizeof (void (*)(void)) <= sizeof (intptr_t));

/* the type of an expression after promotion: its size, and its sign
 * (e * 0 - 1 is -1 for a signed type, whose half is 0, and all ones for
 * an unsigned one; no comparison with 0, which wcc warns of) */
#define SIGNED(e) (((e) * 0 - 1) / 2 == 0)
#define TYPE(name, e, T) \
    CHECK(name##_size, sizeof (e) == sizeof (T)); \
    CHECK(name##_sign, SIGNED(e) == SIGNED((T)0))

/* the value is the type's own limit: half the unsigned type's all ones,
 * and two's complement below */
#define LIMITS(n, t, ut, MIN, MAX, PT) \
    TYPE(n##_min, MIN, PT); TYPE(n##_max, MAX, PT); \
    CHECK(n##_size, sizeof (t) == sizeof (ut)); \
    CHECK(n##_minv, MIN == -(MAX) - 1 && (t)(MIN) == MIN); \
    CHECK(n##_maxv, MAX == (ut)-1 >> 1 && (t)(MAX) == MAX)
#define ULIMIT(n, t, MAX, PT) \
    TYPE(n##_max, MAX, PT); CHECK(n##_maxv, MAX == (t)-1)

LIMITS(i8, int8_t, uint8_t, INT8_MIN, INT8_MAX, int);
ULIMIT(u8, uint8_t, UINT8_MAX, int);
LIMITS(i16, int16_t, uint16_t, INT16_MIN, INT16_MAX, int);
ULIMIT(u16, uint16_t, UINT16_MAX, unsigned);
LIMITS(i32, int32_t, uint32_t, INT32_MIN, INT32_MAX, long);
ULIMIT(u32, uint32_t, UINT32_MAX, unsigned long);
LIMITS(i64, int64_t, uint64_t, INT64_MIN, INT64_MAX, long long);
ULIMIT(u64, uint64_t, UINT64_MAX, unsigned long long);
LIMITS(il8, int_least8_t, uint_least8_t, INT_LEAST8_MIN, INT_LEAST8_MAX, int);
ULIMIT(ul8, uint_least8_t, UINT_LEAST8_MAX, int);
LIMITS(il16, int_least16_t, uint_least16_t, INT_LEAST16_MIN, INT_LEAST16_MAX, int);
ULIMIT(ul16, uint_least16_t, UINT_LEAST16_MAX, unsigned);
LIMITS(il32, int_least32_t, uint_least32_t, INT_LEAST32_MIN, INT_LEAST32_MAX, long);
ULIMIT(ul32, uint_least32_t, UINT_LEAST32_MAX, unsigned long);
LIMITS(il64, int_least64_t, uint_least64_t, INT_LEAST64_MIN, INT_LEAST64_MAX, long long);
ULIMIT(ul64, uint_least64_t, UINT_LEAST64_MAX, unsigned long long);
LIMITS(if8, int_fast8_t, uint_fast8_t, INT_FAST8_MIN, INT_FAST8_MAX, int);
ULIMIT(uf8, uint_fast8_t, UINT_FAST8_MAX, unsigned);
LIMITS(if16, int_fast16_t, uint_fast16_t, INT_FAST16_MIN, INT_FAST16_MAX, int);
ULIMIT(uf16, uint_fast16_t, UINT_FAST16_MAX, unsigned);
LIMITS(if32, int_fast32_t, uint_fast32_t, INT_FAST32_MIN, INT_FAST32_MAX, long);
ULIMIT(uf32, uint_fast32_t, UINT_FAST32_MAX, unsigned long);
LIMITS(if64, int_fast64_t, uint_fast64_t, INT_FAST64_MIN, INT_FAST64_MAX, long long);
ULIMIT(uf64, uint_fast64_t, UINT_FAST64_MAX, unsigned long long);
LIMITS(imax, intmax_t, uintmax_t, INTMAX_MIN, INTMAX_MAX, long long);
ULIMIT(umax, uintmax_t, UINTMAX_MAX, unsigned long long);
#ifdef __SMALL__
LIMITS(iptr, intptr_t, uintptr_t, INTPTR_MIN, INTPTR_MAX, int);
ULIMIT(uptr, uintptr_t, UINTPTR_MAX, unsigned);
#else
LIMITS(iptr, intptr_t, uintptr_t, INTPTR_MIN, INTPTR_MAX, long);
ULIMIT(uptr, uintptr_t, UINTPTR_MAX, unsigned long);
#endif

/* the other types' limits */
LIMITS(pd, ptrdiff_t, size_t, PTRDIFF_MIN, PTRDIFF_MAX, int);
LIMITS(sa, sig_atomic_t, unsigned, SIG_ATOMIC_MIN, SIG_ATOMIC_MAX, int);
ULIMIT(sz, size_t, SIZE_MAX, unsigned);
ULIMIT(wc, wchar_t, WCHAR_MAX, unsigned);
TYPE(wc_min, WCHAR_MIN, unsigned);
CHECK(wc_minv, WCHAR_MIN == 0);
CHECK(sz_uint, SIZE_MAX == UINT_MAX && PTRDIFF_MAX == INT_MAX);

/* the constant macros: the least type's value, after promotion */
TYPE(c_i8, INT8_C(-128), int);
TYPE(c_u8, UINT8_C(255), int);
TYPE(c_i16, INT16_C(32767), int);
TYPE(c_u16, UINT16_C(65535), unsigned);
TYPE(c_i32, INT32_C(1), long);
TYPE(c_u32, UINT32_C(1), unsigned long);
TYPE(c_i64, INT64_C(1), long long);
TYPE(c_u64, UINT64_C(1), unsigned long long);
TYPE(c_imax, INTMAX_C(1), long long);
TYPE(c_umax, UINTMAX_C(1), unsigned long long);
CHECK(c_u64v, UINT64_C(0xFFFFFFFFFFFFFFFF) == UINT64_MAX);

/* an argument that is a macro is expanded before the suffix is added
 * (#88 F3): decimal, hexadecimal and octal */
#define SECTORS 1024
#define MASK    0xFFFF
#define MODE    0644
#define HUGE    0x7FFFFFFFFFFFFFFF
TYPE(m_u16, UINT16_C(MASK), unsigned);
TYPE(m_i32, INT32_C(SECTORS), long);
TYPE(m_u32, UINT32_C(MODE), unsigned long);
TYPE(m_i64, INT64_C(HUGE), long long);
TYPE(m_u64, UINT64_C(SECTORS), unsigned long long);
TYPE(m_imax, INTMAX_C(MODE), long long);
TYPE(m_umax, UINTMAX_C(MASK), unsigned long long);
TYPE(m_i8, INT8_C(SECTORS), int);
TYPE(m_u8, UINT8_C(MODE), int);
CHECK(m_values, UINT16_C(MASK) == 65535u && INT32_C(SECTORS) == 1024 && UINT32_C(MODE) == 420
    && INT64_C(HUGE) == INT64_MAX && UINT64_C(SECTORS) == 1024 && INTMAX_C(MODE) == 420
    && UINTMAX_C(MASK) == 65535 && INT8_C(SECTORS) == 1024 && UINT8_C(MODE) == 420);
#if UINT32_C(SECTORS) != 1024 || UINT16_C(MASK) != 65535 || INT64_C(MODE) != 420 \
    || UINTMAX_C(HUGE) != 9223372036854775807 || INT32_C(0x10) != 16
#error constant macros of macros in #if
#endif

/* every limit can be used in #if */
#if INT8_MIN != -128 || INT8_MAX != 127 || UINT8_MAX != 255
#error 8-bit limits
#endif
#if INT16_MIN != -32768 || INT16_MAX != 32767 || UINT16_MAX != 65535
#error 16-bit limits
#endif
#if INT32_MIN != -2147483647 - 1 || INT32_MAX != 2147483647 || UINT32_MAX != 4294967295
#error 32-bit limits
#endif
#if INT64_MAX != 9223372036854775807 || UINT64_MAX != 18446744073709551615U
#error 64-bit limits
#endif
#if defined(__SMALL__) != (UINTPTR_MAX == 65535)
#error UINTPTR_MAX
#endif
#if SIZE_MAX != 65535 || PTRDIFF_MAX != 32767 || WCHAR_MAX != 65535 || WCHAR_MIN != 0
#error other limits
#endif

/* controls, which must not compile: int16_t is not short, though the
 * same size; 65535 without U is long, not unsigned; and -32768 is not
 * an int constant */
#if WRONG == 1
typedef int16_t w1;
SAME(w1, short);
#elif WRONG == 2
TYPE(w2, 65535, unsigned);
#elif WRONG == 3
TYPE(w3, -32768, int);
#endif
