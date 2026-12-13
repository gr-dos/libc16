/* Structure return values (docs/ABI.md, "Structure return values"): a
 * __cdecl function returning a 1-, 2-, 3-, 4- or 8-byte structure copies
 * it into a static object in DGROUP and returns its offset in AX, and
 * the caller copies it from there at once. Checked between C functions,
 * and against tests/sret/sretasm, which implements each side of the
 * convention by hand: asm_mkN returns a structure as a callee does,
 * with DX, ES and, with far data, DS changed; asm_get calls c_mkN and
 * reads the result at DGROUP:AX itself. */

#include "check.h"

struct s1 { char b[1]; };
struct s2 { char b[2]; };
struct s3 { char b[3]; };
struct s4 { char b[4]; };
struct s8 { char b[8]; };
struct sl { int i; long l; int j; };    /* 8 bytes of mixed members */

#define MK(n) \
    struct s##n __cdecl c_mk##n(int k) \
    { \
        struct s##n r; \
        int i; \
        for (i = 0; i < n; i++) \
            r.b[i] = (char)(k + i); \
        return r; \
    } \
    struct s##n __cdecl asm_mk##n(int k);

MK(1)
MK(2)
MK(3)
MK(4)
MK(8)

int __cdecl asm_get(int n, int k);

static struct sl __cdecl c_mkl(int k)
{
    struct sl r;

    r.i = k;
    r.l = 100000L * k;
    r.j = -k;
    return r;
}

/* the n bytes at p are k, k + 1, ... */
static int is(const char *p, int n, int k)
{
    int i;

    for (i = 0; i < n; i++)
        if (p[i] != (char)(k + i))
            return 0;
    return 1;
}

int main(void)
{
    struct s1 a1, b1;
    struct s2 a2, b2;
    struct s3 a3, b3;
    struct s4 a4, b4;
    struct s8 a8, b8;
    struct sl al, bl;

    CHECK(sizeof a1 == 1 && sizeof a2 == 2 && sizeof a3 == 3);
    CHECK(sizeof a4 == 4 && sizeof a8 == 8 && sizeof al == 8);

    /* C callee, C caller: values, and independent copies of the one
     * static object each function returns */
#define CC(n) \
    a##n = c_mk##n(10); \
    b##n = c_mk##n(50); \
    CHECK(is(a##n.b, n, 10) && is(b##n.b, n, 50)); \
    b##n = c_mk##n(90); \
    CHECK(is(b##n.b, n, 90) && is(a##n.b, n, 10));
    CC(1) CC(2) CC(3) CC(4) CC(8)
    al = c_mkl(3);
    bl = c_mkl(-7);
    CHECK(al.i == 3 && al.l == 300000L && al.j == -3);
    CHECK(bl.i == -7 && bl.l == -700000L && bl.j == 7);

    /* hand-written callee, C caller */
#define AC(n) \
    a##n = asm_mk##n(20); \
    b##n = asm_mk##n(60); \
    CHECK(is(a##n.b, n, 20) && is(b##n.b, n, 60));
    AC(1) AC(2) AC(3) AC(4) AC(8)

    /* C callee, hand-written caller: 0 if every byte was at DGROUP:AX */
    CHECK(asm_get(1, 30) == 0);
    CHECK(asm_get(2, 31) == 0);
    CHECK(asm_get(3, 32) == 0);
    CHECK(asm_get(4, 33) == 0);
    CHECK(asm_get(8, 34) == 0);
    return done();
}
