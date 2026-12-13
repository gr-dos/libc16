/* <stdio.h> does not declare gets (docs/spec/stdio.md, decision Q5):
 * tests/check-abi expects this not to compile with the consumer flags. */

#include <stdio.h>

char *call_gets(char *buf)
{
    return gets(buf);
}
