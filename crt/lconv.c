/* localeconv - libc16 (docs/spec/locale.md): the C locale's values, for a
 * program whose plain char is unsigned, so CHAR_MAX is 255. lconvs has
 * the same for -j. */

#include <locale.h>

static char dot[] = ".";
static char none[] = "";

static struct lconv c = {
    dot, none, none, none, none, none, none, none, none, none,
    (char)255, (char)255, (char)255, (char)255, (char)255, (char)255, (char)255, (char)255
};

struct lconv * __cdecl localeconv(void)
{
    return &c;
}
