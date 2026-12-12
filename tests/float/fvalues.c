/* fvalues (docs/spec/float.md): every <float.h> macro has the value in the
 * spec. The floating macros initialise static objects, whose bits are
 * compared with binary32 and binary64 patterns, so no floating-point
 * arithmetic (and no -fpc helper) is needed. */

#include <float.h>
#include "check.h"

#if FLT_RADIX != 2 || FLT_ROUNDS != 1
#error FLT_RADIX or FLT_ROUNDS
#endif
#if FLT_MANT_DIG != 24 || DBL_MANT_DIG != 53 || LDBL_MANT_DIG != 53
#error MANT_DIG
#endif
#if FLT_DIG != 6 || DBL_DIG != 15 || LDBL_DIG != 15
#error DIG
#endif
#if FLT_MIN_EXP != -125 || DBL_MIN_EXP != -1021 || LDBL_MIN_EXP != -1021
#error MIN_EXP
#endif
#if FLT_MIN_10_EXP != -37 || DBL_MIN_10_EXP != -307 || LDBL_MIN_10_EXP != -307
#error MIN_10_EXP
#endif
#if FLT_MAX_EXP != 128 || DBL_MAX_EXP != 1024 || LDBL_MAX_EXP != 1024
#error MAX_EXP
#endif
#if FLT_MAX_10_EXP != 38 || DBL_MAX_10_EXP != 308 || LDBL_MAX_10_EXP != 308
#error MAX_10_EXP
#endif

union f32 { float f; unsigned long u; };
union f64 { double d; unsigned long u[2]; };
union l64 { long double d; unsigned long u[2]; };

static union f32 fmax = { FLT_MAX }, feps = { FLT_EPSILON }, fmin = { FLT_MIN };
static union f64 dmax = { DBL_MAX }, deps = { DBL_EPSILON }, dmin = { DBL_MIN };
static union l64 lmax = { LDBL_MAX }, leps = { LDBL_EPSILON }, lmin = { LDBL_MIN };

/* high and low 32 bits of a binary64 */
#define BITS64(x, hi, lo) ((x).u[1] == (hi) && (x).u[0] == (lo))

int main(void)
{
    CHECK(sizeof (float) == 4 && sizeof (double) == 8 && sizeof (long double) == 8);
    CHECK(sizeof FLT_MAX == sizeof (float) && sizeof FLT_EPSILON == sizeof (float)
          && sizeof FLT_MIN == sizeof (float));
    CHECK(sizeof DBL_MAX == sizeof (double) && sizeof DBL_EPSILON == sizeof (double)
          && sizeof DBL_MIN == sizeof (double));
    CHECK(sizeof LDBL_MAX == sizeof (long double) && sizeof LDBL_EPSILON == sizeof (long double)
          && sizeof LDBL_MIN == sizeof (long double));

    CHECK(fmax.u == 0x7F7FFFFFUL);
    CHECK(feps.u == 0x34000000UL);
    CHECK(fmin.u == 0x00800000UL);
    CHECK(BITS64(dmax, 0x7FEFFFFFUL, 0xFFFFFFFFUL));
    CHECK(BITS64(deps, 0x3CB00000UL, 0UL));
    CHECK(BITS64(dmin, 0x00100000UL, 0UL));
    CHECK(BITS64(lmax, 0x7FEFFFFFUL, 0xFFFFFFFFUL));
    CHECK(BITS64(leps, 0x3CB00000UL, 0UL));
    CHECK(BITS64(lmin, 0x00100000UL, 0UL));
    return done();
}
