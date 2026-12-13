/* The standard headers with the parts on the path and no call of
 * libkitchen16 (docs/ABI.md, "The LIBC16_KITCHEN16 opt-in"): tests/check-abi
 * builds this with and without LIBC16_KITCHEN16, links each with libc16
 * alone, and requires identical programs: the opt-in adds no member, byte
 * or floating-point helper to a program that does not call libkitchen16. */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main(void)
{
    time_t t = time(NULL);
    char buf[8];
    FILE *fp = fopen("X", "r");

    if (fp != NULL && fgets(buf, sizeof buf, fp) != NULL)
        t += atol(buf);
    puts(ctime(&t));
    return abs((int)(t & 1));
}
