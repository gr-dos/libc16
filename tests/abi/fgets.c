/* The positive control for tests/abi/gets.c: the same call through fgets,
 * which <stdio.h> declares, compiles with the same flags, so gets.c fails
 * because gets is undeclared and not for another reason. */

#include <stdio.h>

char *call_gets(char *buf)
{
    return fgets(buf, 80, stdin);
}
