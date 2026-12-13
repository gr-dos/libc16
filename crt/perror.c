/* perror - libc16 (docs/spec/stdio.md) */

#include <errno.h>
#include <stdio.h>
#include <string.h>

void __cdecl perror(const char *s)
{
    const char *msg = strerror(errno);

    if (s != NULL && *s != '\0') {
        fputs(s, stderr);
        fputs(": ", stderr);
    }
    fputs(msg, stderr);
    fputs("\n", stderr);
}
