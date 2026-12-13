/* bools (docs/spec/stdbool.md): values converted to bool at run time,
 * not only in constant expressions, are 0 or 1: a long whose low word is
 * 0, a pointer, a byte of 0x100's low part; one byte each in an array;
 * and a bool is 1 in arithmetic. The header links nothing. */

#include <stdbool.h>
#include "check.h"

static volatile long big = 0x10000L;
static volatile unsigned word = 0x100;
static volatile int zero;
static int target;

static bool is(int (*f)(void))
{
    return f;               /* a function pointer converts too */
}

static int nothing(void)
{
    return 0;
}

int main(void)
{
    bool b[4];
    volatile bool v;
    int *p = &target;

    b[0] = big;
    b[1] = word;
    b[2] = p;
    b[3] = zero;
    CHECK(b[0] == true && b[1] == true && b[2] == true && b[3] == false);
    CHECK(sizeof b == 4);
    v = -1;
    CHECK(v == 1 && v + v == 2);
    v = !v;
    CHECK(v == false);
    CHECK(is(nothing) && !is((int (*)(void))0));
    return done();
}
