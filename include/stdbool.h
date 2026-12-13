/* stdbool.h - libc16 (C99 7.16; docs/spec/stdbool.md). bool is wcc's
 * _Bool, which -za (strict C89) does not have. */

#ifndef _LIBC16_STDBOOL_H
#define _LIBC16_STDBOOL_H

#include <_libc16.h>

#ifdef _NO_EXT_KEYS
#error <stdbool.h> needs _Bool, which wcc does not have with -za: compile without -za, or with -za99
#endif

#define bool  _Bool
#define true  1
#define false 0
#define __bool_true_false_are_defined 1

#endif
