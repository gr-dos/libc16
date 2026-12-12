/* __libc16_assert - libc16 (docs/spec/assert.md)
 *
 * Writes "Assertion failed: EXPR, file FILE, line LINE" and CR LF to
 * handle 2 with INT 21h 40h, ignoring errors, then calls abort. Links
 * only abort: no stream, errno or other member. */

#include <assert.h>
#include <stdlib.h>
#include "io16.h"

static void put(const char *s)
{
    const char *e = s;

    while (*e != '\0')
        e++;
    __libc16_dos_write_far(2, s, (unsigned)(e - s));
}

void __cdecl __libc16_assert(const char *expr, const char *file, unsigned line)
{
    char num[8];
    char *p = num + sizeof num - 1;

    *p = '\0';
    do {
        *--p = (char)('0' + line % 10);
        line /= 10;
    } while (line != 0);

    put("Assertion failed: ");
    put(expr);
    put(", file ");
    put(file);
    put(", line ");
    put(p);
    put("\r\n");
    abort();
}
