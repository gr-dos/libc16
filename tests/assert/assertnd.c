/* assertnd (docs/spec/assert.md): with NDEBUG, assert evaluates nothing and
 * the program links neither assert nor abort (tests/assert/members). The
 * exit status is n, which stays 0. */

#define NDEBUG
#include <assert.h>

int main(void)
{
    int n = 0;

    assert(++n);
    assert(0);
    return n;
}
