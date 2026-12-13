/* A child for tests/stdio/frestd: writes a line to handle 1, wherever
 * its parent has sent it. */

#include "testio.h"

int main(void)
{
    t_puts("kid\r\n");
    return 0;
}
