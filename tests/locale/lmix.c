/* A program of two translation units, this one built without -j and
 * tests/locale/half/lmixj.c with it (docs/spec/locale.md): each calls
 * localeconv and gets the structure for its own CHAR_MAX, so both
 * members link (tests/locale/members). A struct lconv passed between them
 * is read with the reader's plain char: the caveat the spec gives. */

#include <limits.h>
#include <locale.h>
#include "check.h"

int __cdecl lmix_signed(struct lconv **lc);
int __cdecl lmix_read(const struct lconv *lc);

int main(void)
{
    struct lconv *u = localeconv(), *s = NULL;

    CHECK(CHAR_MAX == 255 && u->frac_digits == CHAR_MAX && u->n_sign_posn == CHAR_MAX);
    CHECK(lmix_signed(&s) == 127);
    CHECK(s != NULL && s != u && s->frac_digits == 127);
    CHECK(localeconv() == u);
    /* the unsigned structure's 255, read where plain char is signed */
    CHECK(lmix_read(u) == -1);
    return done();
}
