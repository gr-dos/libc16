/* locale.h - libc16 (C89 7.4; docs/spec/locale.md). The C locale only. */

#ifndef _LIBC16_LOCALE_H
#define _LIBC16_LOCALE_H

#include <_libc16.h>

#ifndef NULL
#define NULL ((void *)0)
#endif

#define LC_ALL      0
#define LC_COLLATE  1
#define LC_CTYPE    2
#define LC_MONETARY 3
#define LC_NUMERIC  4
#define LC_TIME     5

struct lconv {
    char *decimal_point;
    char *thousands_sep;
    char *grouping;
    char *int_curr_symbol;
    char *currency_symbol;
    char *mon_decimal_point;
    char *mon_thousands_sep;
    char *mon_grouping;
    char *positive_sign;
    char *negative_sign;
    char int_frac_digits;
    char frac_digits;
    char p_cs_precedes;
    char p_sep_by_space;
    char n_cs_precedes;
    char n_sep_by_space;
    char p_sign_posn;
    char n_sign_posn;
};

char *         __cdecl setlocale(int category, const char *locale);
struct lconv * __cdecl localeconv(void);

/* The char members are CHAR_MAX, which depends on whether plain char is
 * signed (-j): a program compiled with -j gets a structure of its own.
 * The macro is object-like, so that a call, a parenthesised call and the
 * function's address all name the function for the program's CHAR_MAX. */
#ifdef __CHAR_SIGNED__
struct lconv * __cdecl __libc16_localeconv_s(void);
#define localeconv __libc16_localeconv_s
#endif

#endif
