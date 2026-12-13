/* stdbool.c - compile-time checks of <stdbool.h> (docs/spec/stdbool.md).
 * tests/check-abi compiles this in every model, with and without -j: it
 * compiles only if bool is _Bool (a conversion to it gives 0 or 1, not a
 * truncation) and the macros have their values, in #if too. With -za it
 * must not compile, and the reason must be the header's #error. With
 * -DWRONG, bool is unsigned char, as a header without _Bool might make
 * it, and the conversions must fail. */

#ifdef WRONG
#define _Bool unsigned char
#endif

#include <stdbool.h>
#include <stdbool.h>            /* twice is harmless */

#define CHECK(name, cond) typedef char name[(cond) ? 1 : -1]

#if true != 1 || false != 0 || __bool_true_false_are_defined != 1
#error true, false or __bool_true_false_are_defined
#endif

/* the type: _Bool exactly, one byte */
_Bool *to = (bool *)0;
bool *from = (_Bool *)0;
CHECK(size, sizeof (bool) == 1);

/* any nonzero scalar converts to 1, where unsigned char would keep the
 * low byte */
CHECK(two, (bool)2 == 1);
CHECK(word, (bool)256 == true);
CHECK(dword, (bool)0x10000L == true);
CHECK(zero, (bool)0 == false && (bool)0L == false);
CHECK(neg, (bool)-1 == 1);
CHECK(sum, true + true == 2);

/* C99 7.16: a program may undefine and redefine bool, true and false */
#undef bool
#undef true
#undef false
#define bool int
bool redefined = 3;
