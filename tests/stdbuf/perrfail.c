/* perror when stderr cannot be written (docs/spec/stdio.md):
 * tests/stdbuf/wrhook fails every DOS write to handle 2. perror returns
 * normally, sets stderr's error indicator, and the program goes on;
 * stderr is unbuffered, so each of its four parts is a write. */

#include <errno.h>
#include <stdio.h>
#include "check.h"

void __cdecl wrhook_install(void);
void __cdecl wrhook_remove(void);
void __cdecl wrhook_watch(int fd);
unsigned __cdecl wrhook_count(void);
void __cdecl wrhook_fail(unsigned skip, unsigned err);

int main(void)
{
    wrhook_install();
    wrhook_watch(2);
    wrhook_fail(0, 5);
    errno = ENOENT;
    perror("prog");
    CHECK(ferror(stderr));
    CHECK(wrhook_count() == 4);
    CHECK(errno == EACCES);     /* DOS error 5, from the failed writes */

    /* and again, with the indicator already set */
    errno = ENOENT;
    perror(NULL);
    CHECK(ferror(stderr) && wrhook_count() == 6);
    wrhook_watch(-1);
    wrhook_remove();
    clearerr(stderr);
    CHECK(!ferror(stderr));
    return done();
}
