/* __libc16_localeconv_s - libc16 (docs/spec/locale.md): localeconv for a
 * program compiled with -j, whose plain char is signed, so CHAR_MAX is
 * 127. <locale.h> calls it in place of localeconv. */

#include <locale.h>

struct lconv * __cdecl __libc16_localeconv_s(void);

static char dot[] = ".";
static char none[] = "";

static struct lconv c = {
    dot, none, none, none, none, none, none, none, none, none,
    127, 127, 127, 127, 127, 127, 127, 127
};

struct lconv * __cdecl __libc16_localeconv_s(void)
{
    return &c;
}
