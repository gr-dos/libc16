/* The standard headers with libkitchen16's real parts on the path, and no
 * call of libkitchen16 (make check-k16; #83, PR #82 F2): built with and
 * without LIBC16_KITCHEN16 (k16hdr1, k16hdr0) and linked with libc16
 * alone, the two programs must be identical, byte for byte. So the
 * opt-in costs a program that does not call libkitchen16 nothing: the
 * same members, size and DGROUP, and no floating-point helper. */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main(void)
{
    time_t t = time(NULL);

    puts(t != (time_t)-1 ? "ok" : "not ok");
    return abs(atoi("0"));
}
