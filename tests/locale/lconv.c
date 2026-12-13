/* localeconv and setlocale (docs/spec/locale.md). Built without -j (lconv)
 * and with it (lconvj, which includes this file): every char member must
 * be this program's own CHAR_MAX, however localeconv is called. */

#include <limits.h>
#include <locale.h>
#include <string.h>
#include "check.h"

static int is(const char *s, const char *want)
{
    return s != NULL && strcmp(s, want) == 0;
}

int main(void)
{
    static const int cats[] = { LC_ALL, LC_COLLATE, LC_CTYPE, LC_MONETARY, LC_NUMERIC, LC_TIME };
    struct lconv *lc = localeconv();
    struct lconv *(__cdecl *f)(void) = localeconv;
    struct lconv *(__cdecl *g)(void) = &localeconv;
    unsigned i;

    /* a call, a parenthesised call and the function's address all give
     * the structure for this program's CHAR_MAX */
    CHECK(lc != NULL && localeconv() == lc);
    CHECK((localeconv)() == lc && f() == lc && g() == lc && (*f)() == lc);
    CHECK(is(lc->decimal_point, "."));
    CHECK(is(lc->thousands_sep, "") && is(lc->grouping, "") && is(lc->int_curr_symbol, "")
          && is(lc->currency_symbol, "") && is(lc->mon_decimal_point, "")
          && is(lc->mon_thousands_sep, "") && is(lc->mon_grouping, "")
          && is(lc->positive_sign, "") && is(lc->negative_sign, ""));
    CHECK(lc->int_frac_digits == CHAR_MAX && lc->frac_digits == CHAR_MAX);
    CHECK(lc->p_cs_precedes == CHAR_MAX && lc->p_sep_by_space == CHAR_MAX);
    CHECK(lc->n_cs_precedes == CHAR_MAX && lc->n_sep_by_space == CHAR_MAX);
    CHECK(lc->p_sign_posn == CHAR_MAX && lc->n_sign_posn == CHAR_MAX);
#ifdef __CHAR_SIGNED__
    CHECK(lc->frac_digits == 127);
#else
    CHECK(lc->frac_digits == 255);
#endif

    CHECK(LC_ALL == 0 && LC_COLLATE == 1 && LC_CTYPE == 2 && LC_MONETARY == 3
          && LC_NUMERIC == 4 && LC_TIME == 5);
    for (i = 0; i < sizeof cats / sizeof cats[0]; i++) {
        CHECK(is(setlocale(cats[i], NULL), "C"));
        CHECK(is(setlocale(cats[i], "C"), "C"));
        CHECK(is(setlocale(cats[i], ""), "C"));
        CHECK(setlocale(cats[i], "POSIX") == NULL);
        CHECK(setlocale(cats[i], "en_US") == NULL);
        CHECK(is(setlocale(cats[i], NULL), "C"));
    }
    CHECK(setlocale(-1, "C") == NULL && setlocale(6, NULL) == NULL);
    CHECK(localeconv() == lc && lc->frac_digits == CHAR_MAX);
    return done();
}
