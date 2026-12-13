/* ptrint (docs/spec/stdint.md): a data pointer converted to intptr_t or
 * uintptr_t and back compares equal to the original, for an object in
 * DGROUP, on the stack and in a far segment of its own; so does a
 * function pointer where intptr_t is as wide (the large model). In the
 * compact and large models the value is the segment in the high word and
 * the offset in the low one. The exact-width types hold their limits,
 * and are two's complement; the header links nothing. */

#include <dos.h>
#include <stdint.h>
#include "check.h"

static int in_dgroup;
#ifndef __SMALL__
static char __far far_data[4];
#endif

static int fn(void)
{
    return 7;
}

/* through both types, and the value seen as segment:offset */
static int round_trip(void *p)
{
    intptr_t i = (intptr_t)p;
    uintptr_t u = (uintptr_t)p;

    if ((void *)i != p || (void *)u != p)
        return 0;
#ifndef __SMALL__
    if ((unsigned)u != FP_OFF(p) || (unsigned)(u >> 16) != FP_SEG(p))
        return 0;
#endif
    return 1;
}

int main(void)
{
    int on_stack;
    volatile int8_t i8 = INT8_MAX;
    volatile uint16_t u16 = UINT16_MAX;
    volatile int32_t i32 = INT32_MIN;
    volatile uint64_t u64 = UINT64_C(0xFFFFFFFFFFFFFFFF);

    CHECK(round_trip(&in_dgroup));
    CHECK(round_trip(&on_stack));
#ifndef __SMALL__
    CHECK(round_trip((void *)far_data));
#endif
#ifdef __LARGE__
    {
        int (*f)(void) = fn;
        intptr_t i = (intptr_t)f;

        f = (int (*)(void))i;
        CHECK(f() == 7);
    }
#else
    CHECK(fn() == 7);
#endif
    CHECK((void *)(intptr_t)0 == (void *)0);

    i8++;
    CHECK(i8 == INT8_MIN);
    u16++;
    CHECK(u16 == 0);
    CHECK((uint32_t)i32 == UINT32_C(0x80000000) && -(i32 + 1) == INT32_MAX);
    CHECK(u64 == UINT64_MAX && (uint32_t)u64 == UINT32_MAX);
    CHECK(sizeof (int64_t) == 8 && sizeof (intmax_t) == 8);
    return done();
}
