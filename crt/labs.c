/* labs - libc16 (docs/spec/stdlib.md) */

#include <stdlib.h>

long __cdecl labs(long j)
{
    return j < 0 ? (long)(0UL - (unsigned long)j) : j;
}
