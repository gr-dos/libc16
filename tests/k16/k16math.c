/* libkitchen16's floating-point arithmetic, conversions and <math.h>
 * with libc16 (make check-k16; #83, PR #82 F1). The operands are in
 * variables, so that the compiler folds nothing and the -fpc helpers are
 * called. Comparisons with zero use a variable zero (libkitchen16's
 * docs/spec/fpc.md). */

#include <math.h>
#include <stdio.h>
#include <string.h>
#include "check.h"

static double zero = 0.0, one = 1.0, two = 2.0, three = 3.0, tenth = 0.1;

static int close_to(double x, double y, double eps)
{
    return fabs(x - y) < eps;
}

int main(void)
{
    char buf[32];
    double ip, x;
    int e;
    long l;
    unsigned long u;

    /* arithmetic */
    CHECK(one + two == three && three - two == one && two * three == 6.0);
    CHECK(one / three * three == one);
    CHECK(tenth + 2.0 * tenth != 0.3 && close_to(tenth + 2.0 * tenth, 0.3, 1e-16));
    CHECK(-two < zero);
    CHECK(two > one);
    CHECK(!(one > two));

    /* conversions */
    x = 123456.75;
    l = (long)x;
    CHECK(l == 123456L && (long)-x == -123456L);
    CHECK((double)-7L == -7.0 && (int)(-2.5 * one) == -2);
    u = 4000000000UL;
    x = (double)u;
    CHECK(x == 4.0e9 && (unsigned long)x == u);
    CHECK((float)tenth != tenth && close_to((float)tenth, tenth, 1e-8));

    /* <math.h> */
    CHECK(sqrt(4.0 * one) == two && close_to(sqrt(two) * sqrt(two), two, 1e-15));
    CHECK(pow(two, 10.0) == 1024.0 && exp(zero) == one && log(one) == zero);
    CHECK(close_to(exp(one), 2.718281828459045, 1e-15) && close_to(log10(1000.0 * one), 3.0, 1e-15));
    CHECK(sin(zero) == zero && cos(zero) == one);
    CHECK(close_to(atan2(one, one) * 4.0, 3.14159265358979323846, 1e-15));
    CHECK(floor(-1.5 * one) == -2.0 && ceil(-1.5 * one) == -1.0);
    CHECK(fmod(7.5 * one, two) == 1.5 && fabs(-two) == two);
    CHECK(modf(3.25 * one, &ip) == 0.25 && ip == three);
    CHECK(frexp(8.0 * one, &e) == 0.5 && e == 4 && ldexp(0.5 * one, 4) == 8.0);

    /* and through sprintf */
    CHECK(sprintf(buf, "%.15g", sqrt(two)) > 0 && strcmp(buf, "1.4142135623731") == 0);
    return done();
}
