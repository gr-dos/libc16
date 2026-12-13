/* A program that declares gets itself (docs/spec/stdio.md, decision Q5):
 * it compiles, and tests/check-abi expects the link with libc16 to fail
 * because _gets is undefined, so that no member defines it. With
 * -DCONTROL it calls fgets instead, and must link. */

#include <stdio.h>

#ifdef CONTROL
#define CALL(b) fgets(b, sizeof b, stdin)
#else
char * __cdecl gets(char *buf);
#define CALL(b) gets(b)
#endif

int main(void)
{
    char buf[80];

    return CALL(buf) == NULL;
}
