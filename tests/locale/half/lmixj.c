/* The half of tests/locale/lmix built with -j (the Makefile adds it). */

#include <limits.h>
#include <locale.h>

int __cdecl lmix_signed(struct lconv **out)
{
    struct lconv *lc = localeconv();

    *out = lc;
    if (CHAR_MAX != 127 || lc->frac_digits != CHAR_MAX || lc->n_sign_posn != CHAR_MAX)
        return -1;
    return CHAR_MAX;
}

int __cdecl lmix_read(const struct lconv *lc)
{
    return lc->frac_digits;
}
