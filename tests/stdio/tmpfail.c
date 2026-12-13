/* tmpnam and tmpfile when DOS fails (docs/spec/stdio.md, "Temporary
 * files"; #83, PR #81 F4). tests/stdio/nmhook makes the attribute check
 * of each name fail with a chosen DOS error, and can make every open find
 * an existing file. */

#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <string.h>
#include "check.h"

void __cdecl nmhook_install(void);
void __cdecl nmhook_remove(void);
void __cdecl nmhook_attr(unsigned err);
unsigned __cdecl nmhook_count(void);
void __cdecl nmhook_open(int on);

static int exists(const char *name)
{
    return access(name, 0) == 0;
}

int main(void)
{
    char a[L_tmpnam], got[8];
    FILE *fp, *fps[5];
    int fd, i;

    CHECK((fd = open("NMHOOK.DAT", O_WRONLY | O_CREAT | O_BINARY, 0600)) >= 0);
    CHECK(write(fd, "kept", 4) == 4 && close(fd) == 0);
    nmhook_install();

    /* a DOS error other than "file not found" is not a free name: tmpnam
     * returns a null pointer with its errno at once, after one check */
    nmhook_attr(5);
    errno = _doserrno = 0;
    CHECK(tmpnam(a) == NULL && errno == EACCES && _doserrno == 5);
    CHECK(nmhook_count() == 1);
    nmhook_attr(21);                    /* drive not ready */
    CHECK(tmpnam(NULL) == NULL && errno == EACCES && _doserrno == 21);
    CHECK(nmhook_count() == 1);
    nmhook_attr(3);
    CHECK(tmpnam(NULL) == NULL && errno == ENOENT && _doserrno == 3);

    /* and tmpfile passes it on, creating nothing, its slot free */
    nmhook_attr(5);
    CHECK(tmpfile() == NULL && errno == EACCES && nmhook_count() == 1);

    /* "not found" is a free name, as before: the next number */
    nmhook_attr(2);
    CHECK(tmpnam(a) == a && strcmp(a, "TMP00005.$$$") == 0);
    CHECK(nmhook_count() == 1);
    nmhook_attr(0);
    CHECK(!exists(a));

    /* every name free by the check but existing by the open: tmpfile
     * tries TMP_MAX names, then fails with EEXIST; the file each open
     * found is closed, untouched */
    nmhook_open(1);
    nmhook_attr(2);
    errno = 0;
    CHECK(tmpfile() == NULL && errno == EEXIST);
    CHECK(nmhook_count() == TMP_MAX);
    nmhook_open(0);
    nmhook_attr(0);

    /* the next tmpfile works, so nothing was left open or claimed */
    CHECK((fp = tmpfile()) != NULL && fclose(fp) == 0);
    for (i = 0; i < 5; i++)
        CHECK((fps[i] = fopen("NMHOOK.DAT", "rb")) != NULL);
    CHECK(fread(got, 1, sizeof got, fps[0]) == 4 && memcmp(got, "kept", 4) == 0);
    for (i = 0; i < 5; i++)
        CHECK(fclose(fps[i]) == 0);

    nmhook_remove();
    CHECK(unlink("NMHOOK.DAT") == 0);
    return done();
}
