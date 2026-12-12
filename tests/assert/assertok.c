/* assertok (docs/spec/assert.md): true assertions evaluate their argument
 * once; under NDEBUG the argument is not evaluated; the header can be
 * included again to turn assertions off and on. */

#include <assert.h>
#include "check.h"

static int n;

static int bump(void)
{
    return ++n;
}

static void with_assertions(void)
{
    assert(bump() == 1);
    CHECK(n == 1);
    (void)(assert(bump()), n++);   /* assert is a void expression */
    CHECK(n == 3);
}

#define NDEBUG
#include <assert.h>

static void without_assertions(void)
{
    assert(bump() == 0);            /* false, but not evaluated */
    assert(0);
    CHECK(n == 3);
}

#undef NDEBUG
#include <assert.h>

static void with_assertions_again(void)
{
    assert(bump() == 4);
    CHECK(n == 4);
}

int main(void)
{
    with_assertions();
    without_assertions();
    with_assertions_again();
    return done();
}
