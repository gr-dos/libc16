/* assertf (docs/spec/assert.md): makes handle 2 the file ASSERT.ERR,
 * registers an atexit function, which must not run, and fails an
 * assertion; the program must end with exit code 3 (abort). assertck
 * then checks what was written. */

#include <assert.h>
#include <fcntl.h>
#include <io.h>
#include <stdlib.h>
#include <sys/stat.h>
#include "testio.h"

#define ONE 1

/* INT 21h 46h: make handle 2 refer to what fd refers to */
static unsigned dup_to_2(int fd);
#pragma aux dup_to_2 = \
    "mov cx, 2" \
    "mov ah, 46h" \
    "int 21h" \
    "sbb ax, ax" \
    parm [bx] value [ax] modify exact [ax cx];

static void __cdecl handler(void)
{
    t_puts("not ok the failed assertion called an atexit function\r\n");
}

int main(void)
{
    int fd = open("ASSERT.ERR", O_WRONLY | O_CREAT | O_TRUNC | O_BINARY, S_IREAD | S_IWRITE);
    int n = 1;

    if (atexit(handler) != 0 || fd < 0 || dup_to_2(fd) != 0 || close(fd) != 0) {
        t_puts("not ok setup\r\n");
        return 1;
    }
    t_puts("asserting\r\n");
/* 70196 is reported as 4660, modulo 65536 (docs/spec/assert.md) */
#line 70196 "assertf.c"
    assert(n + ONE == 3);
    t_puts("not ok the failed assertion returned\r\n");
    return 1;
}
