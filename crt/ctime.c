/* ctime - libc16 (docs/spec/time.md; C89 7.12.3.2) */

#include <time.h>

char * __cdecl ctime(const time_t *t)
{
    return asctime(localtime(t));
}
