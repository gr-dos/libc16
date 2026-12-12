/* abs - libc16 (docs/spec/stdlib.md) */

#include <stdlib.h>

int __cdecl abs(int j)
{
    return j < 0 ? (int)(0U - (unsigned)j) : j;
}
