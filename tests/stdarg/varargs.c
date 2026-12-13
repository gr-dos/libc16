/* varargs (docs/ABI.md, "Variadic functions"): <stdarg.h> in functions
 * compiled as a consumer compiles them, with the default register
 * convention, and in __cdecl ones; a va_list passed on to another function
 * of either convention; every kind of argument C89 can pass without
 * floating point. */

#include <stdarg.h>
#include "check.h"

struct s3 { char a, b, c; };          /* odd size: a 4-byte slot */
struct s6 { int x; long y; };

/* C89 7.8.1.2: va_arg's type must give a pointer type when * is appended,
 * so a function pointer type needs a typedef. */
typedef int (*fn_t)(int);
/* and a __cdecl one: near in the small and compact models, far in the
 * large model, like any code pointer */
typedef int (__cdecl *cfn_t)(int);

static int nchecks;

/* Reads the arguments that kinds[] describes and checks their values. */
static void vcheck(const char *kinds, va_list ap)
{
    for (; *kinds != '\0'; kinds++) {
        switch (*kinds) {
        case 'c':   /* char, promoted to int */
            CHECK(va_arg(ap, int) == 'q');
            break;
        case 'h':   /* short, promoted to int */
            CHECK(va_arg(ap, int) == -1234);
            break;
        case 'i':
            CHECK(va_arg(ap, int) == -32768);
            break;
        case 'u':
            CHECK(va_arg(ap, unsigned) == 65535U);
            break;
        case 'l':
            CHECK(va_arg(ap, long) == -123456789L);
            break;
        case 'L':
            CHECK(va_arg(ap, unsigned long) == 0xDEADBEEFUL);
            break;
        case 'q':
            CHECK(va_arg(ap, long long) == -0x123456789ABCDEFLL);
            break;
        case 'p': {
            const char *p = va_arg(ap, const char *);
            CHECK(p[0] == 'o' && p[1] == 'k' && p[2] == '\0');
            break;
        }
        case 'f': {
            fn_t f = va_arg(ap, fn_t);
            CHECK(f(20) == 21);
            break;
        }
        case 'F': {
            cfn_t f = va_arg(ap, cfn_t);
            CHECK(f(41) == 43);
            break;
        }
        case '3': {
            struct s3 s = va_arg(ap, struct s3);
            CHECK(s.a == 1 && s.b == 2 && s.c == 3);
            break;
        }
        case '6': {
            struct s6 s = va_arg(ap, struct s6);
            CHECK(s.x == 7 && s.y == 70000L);
            break;
        }
        }
        nchecks++;
    }
}

static void __cdecl vcheck_cdecl(const char *kinds, va_list ap)
{
    vcheck(kinds, ap);
}

/* default register convention, as a consumer's own function */
static void check_default(const char *kinds, ...)
{
    va_list ap;

    va_start(ap, kinds);
    vcheck(kinds, ap);
    va_end(ap);
}

static void __cdecl check_cdecl(const char *kinds, ...)
{
    va_list ap;

    va_start(ap, kinds);
    vcheck_cdecl(kinds, ap);
    va_end(ap);
}

/* va_start after several named parameters of different sizes */
static void check_named(char c, long l, const char *kinds, ...)
{
    va_list ap;

    CHECK(c == 'z' && l == 99L);
    va_start(ap, kinds);
    vcheck(kinds, ap);
    va_end(ap);
    /* a second traversal from the start */
    va_start(ap, kinds);
    CHECK(va_arg(ap, int) == 'q');
    va_end(ap);
}

/* va_start after a final named parameter of each size C89 7.8.1.1
 * allows (a type unchanged by the default argument promotions): an int
 * (2 bytes), a long (4) and an odd-sized structure (3, a 4-byte slot).
 * The first unnamed argument is the kinds string; a char or short final
 * parameter would be undefined (it is promoted), and is not tested. */
static void check_after_int(int n, ...)
{
    va_list ap;
    const char *kinds;

    CHECK(n == -2);
    va_start(ap, n);
    kinds = va_arg(ap, const char *);
    vcheck(kinds, ap);
    va_end(ap);
}

static void check_after_long(long n, ...)
{
    va_list ap;
    const char *kinds;

    CHECK(n == 0x12345678L);
    va_start(ap, n);
    kinds = va_arg(ap, const char *);
    vcheck(kinds, ap);
    va_end(ap);
}

static void check_after_s3(struct s3 n, ...)
{
    va_list ap;
    const char *kinds;

    CHECK(n.a == 4 && n.b == 5 && n.c == 6);
    va_start(ap, n);
    kinds = va_arg(ap, const char *);
    vcheck(kinds, ap);
    va_end(ap);
}

static void __cdecl check_after_s3_cdecl(struct s3 n, ...)
{
    va_list ap;
    const char *kinds;

    CHECK(n.a == 4 && n.b == 5 && n.c == 6);
    va_start(ap, n);
    kinds = va_arg(ap, const char *);
    vcheck_cdecl(kinds, ap);
    va_end(ap);
}

static int add1(int i)
{
    return i + 1;
}

static int __cdecl add2(int i)
{
    return i + 2;
}

int main(void)
{
    struct s3 s3;
    struct s6 s6;
    struct s3 n3;
    char c = 'q';
    short h = -1234;

    s3.a = 1; s3.b = 2; s3.c = 3;
    s6.x = 7; s6.y = 70000L;
    n3.a = 4; n3.b = 5; n3.c = 6;

#define ARGS "chiulLqpfF36", c, h, -32767 - 1, 65535U, -123456789L, \
    0xDEADBEEFUL, -0x123456789ABCDEFLL, "ok", add1, add2, s3, s6
#if defined __LARGE__
    CHECK(sizeof(cfn_t) == 4);
#else
    CHECK(sizeof(cfn_t) == 2);
#endif
    check_default(ARGS);
    check_cdecl(ARGS);
    check_named('z', 99L, ARGS);
    check_default("");
    check_default("i", -32767 - 1);
    check_cdecl("3i", s3, -32767 - 1);
    check_after_int(-2, ARGS);
    check_after_long(0x12345678L, ARGS);
    check_after_s3(n3, ARGS);
    check_after_s3_cdecl(n3, ARGS);
    check_after_s3(n3, "3i", s3, -32767 - 1);
    CHECK(nchecks == 7 * 12 + 1 + 2 + 2);
    return done();
}
