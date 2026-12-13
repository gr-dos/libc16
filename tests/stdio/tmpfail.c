/* tmpnam and tmpfile when DOS fails (docs/spec/stdio.md, "Temporary
 * files"; #83, PR #81 F4). tests/stdio/nmhook makes the attribute check
 * of each name fail with a chosen DOS error, and can make every open find
 * an existing file. It can also make the check find a file for a number
 * of names, or for every name (#87 F4): the whole name space exhausted,
 * and the rollover from TMP32767.$$$ to TMP00001.$$$. */

#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <string.h>
#include "check.h"

void __cdecl nmhook_install(void);
void __cdecl nmhook_remove(void);
void __cdecl nmhook_attr(unsigned err);
void __cdecl nmhook_taken(unsigned n);
unsigned __cdecl nmhook_count(void);
void __cdecl nmhook_open(int on);

static int exists(const char *name)
{
    return access(name, 0) == 0;
}

/* nnnnn of TMPnnnnn.$$$ */
static unsigned number(const char *name)
{
    unsigned n = 0;
    int i;

    for (i = 3; i < 8; i++)
        n = n * 10 + (unsigned)(name[i] - '0');
    return n;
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

    /* every name taken: tmpnam checks each of the TMP_MAX names once,
     * then returns a null pointer with EEXIST, and so does tmpfile, which
     * opens and creates nothing (#87 F4) */
    nmhook_attr(2);
    nmhook_taken(0xFFFFu);
    errno = 0;
    CHECK(tmpnam(a) == NULL && errno == EEXIST);
    CHECK(nmhook_count() == TMP_MAX);
    nmhook_attr(2);
    nmhook_taken(0xFFFFu);
    nmhook_open(1);                     /* an open would find NMHOOK.DAT */
    errno = 0;
    CHECK(tmpfile() == NULL && errno == EEXIST);
    CHECK(nmhook_count() == TMP_MAX);
    nmhook_open(0);

    /* the sequence is where it was: the next name is free; then the names
     * up to TMP32766.$$$ are taken, so the next is TMP32767.$$$, and the
     * one after it TMP00001.$$$ */
    nmhook_attr(2);
    nmhook_taken(0);
    CHECK(tmpnam(a) == a && nmhook_count() == 1);
    i = (int)number(a);
    CHECK(i > 0 && i < 32766);
    nmhook_attr(2);
    nmhook_taken((unsigned)(32766 - i));
    CHECK(tmpnam(a) == a && strcmp(a, "TMP32767.$$$") == 0);
    CHECK(nmhook_count() == (unsigned)(32767 - i));
    nmhook_attr(2);
    CHECK(tmpnam(a) == a && strcmp(a, "TMP00001.$$$") == 0);
    CHECK(nmhook_count() == 1);
    /* and with TMP00001.$$$ to TMP00003.$$$ taken after a rollover */
    nmhook_attr(2);
    nmhook_taken((unsigned)(32766 - 1));
    CHECK(tmpnam(a) == a && strcmp(a, "TMP32767.$$$") == 0);
    nmhook_attr(2);
    nmhook_taken(3);
    CHECK(tmpnam(a) == a && strcmp(a, "TMP00004.$$$") == 0);
    CHECK(nmhook_count() == 4);
    nmhook_attr(0);
    CHECK(!exists("TMP32767.$$$") && !exists("TMP00004.$$$"));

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
