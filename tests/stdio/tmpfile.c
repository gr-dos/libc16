/* tmpfile (docs/spec/stdio.md, "Temporary files") */

#include <direct.h>
#include <errno.h>
#include <io.h>
#include <stdio.h>
#include <string.h>
#include "check.h"

static int exists(const char *name)
{
    return access(name, 0) == 0;
}

/* An unrelated file holding s */
static int make(const char *name, const char *s)
{
    FILE *fp = fopen(name, "w");

    return fp != NULL && fputs(s, fp) == 0 && fclose(fp) == 0;
}

static int holds(const char *name, const char *s)
{
    char got[16];
    FILE *fp = fopen(name, "r");
    int ok = fp != NULL && fgets(got, sizeof got, fp) != NULL && strcmp(got, s) == 0;

    if (fp != NULL)
        fclose(fp);
    return ok;
}

/* INT 21h 0Eh: 0 for A:, 2 for C:, 3 for D: */
static void set_drive(unsigned char drive);
#pragma aux set_drive = \
    "mov ah, 0eh" \
    "int 21h" \
    parm [dl] modify exact [ax];

int main(void)
{
    FILE *fp, *plain, *fps[5];
    char got[16];
    unsigned i;

    /* a binary update stream, present while open, gone after fclose */
    CHECK((fp = tmpfile()) != NULL);
    CHECK(exists("TMP00001.$$$"));
    CHECK(fwrite("hel\nlo", 1, 6, fp) == 6 && fseek(fp, 0L, SEEK_SET) == 0);
    CHECK(fread(got, 1, sizeof got, fp) == 6 && memcmp(got, "hel\nlo", 6) == 0);
    CHECK(ftell(fp) == 6L);
    CHECK(fclose(fp) == 0);
    CHECK(!exists("TMP00001.$$$") && errno == ENOENT);

    /* an existing file of the next name is skipped and left alone, and a
     * stream from fopen is not removed by fclose */
    CHECK((plain = fopen("TMP00002.$$$", "w")) != NULL && fputs("keep", plain) == 0);
    CHECK((fp = tmpfile()) != NULL && exists("TMP00003.$$$"));
    CHECK(fclose(plain) == 0 && exists("TMP00002.$$$"));

    /* freopen closes it, so removes it; the stream then is not temporary */
    CHECK(freopen("PLAIN.TXT", "w", fp) == fp);
    CHECK(!exists("TMP00003.$$$"));
    CHECK(fputs("plain", fp) == 0 && fclose(fp) == 0 && exists("PLAIN.TXT"));

    /* the table full */
    for (i = 0; i < 5; i++)
        CHECK((fps[i] = tmpfile()) != NULL);
    errno = 0;
    CHECK(tmpfile() == NULL && errno == EMFILE);
    CHECK(exists("TMP00004.$$$") && exists("TMP00008.$$$"));
    for (i = 0; i < 5; i++)
        CHECK(fclose(fps[i]) == 0);
    CHECK(!exists("TMP00004.$$$") && !exists("TMP00008.$$$"));

    /* a change of directory: the file is still removed, and a file of
     * the same name in the new directory kept */
    CHECK(mkdir("TMPSUB") == 0);
    CHECK((fp = tmpfile()) != NULL && exists("TMP00009.$$$"));
    CHECK(chdir("TMPSUB") == 0);
    CHECK(make("TMP00009.$$$", "sub"));
    CHECK(fclose(fp) == 0);
    CHECK(holds("TMP00009.$$$", "sub"));
    CHECK(!exists("..\\TMP00009.$$$"));
    /* and through freopen, from a temporary file made in TMPSUB */
    CHECK((fp = tmpfile()) != NULL && exists("TMP00010.$$$"));
    CHECK(chdir("..") == 0);
    CHECK(make("TMP00010.$$$", "up"));
    CHECK(freopen("PLAIN.TXT", "w", fp) == fp && fclose(fp) == 0);
    CHECK(holds("TMP00010.$$$", "up"));
    CHECK(!exists("TMPSUB\\TMP00010.$$$"));
    CHECK(unlink("TMP00010.$$$") == 0 && unlink("TMPSUB\\TMP00009.$$$") == 0);
    CHECK(rmdir("TMPSUB") == 0);

    /* a change of drive, to D:, with a file of the same name there */
    CHECK((fp = tmpfile()) != NULL && exists("TMP00011.$$$"));
    set_drive(3);
    CHECK(make("TMP00011.$$$", "d"));
    CHECK(fclose(fp) == 0);
    CHECK(holds("TMP00011.$$$", "d") && holds("D:TMP00011.$$$", "d"));
    CHECK(!exists("C:TMP00011.$$$"));
    CHECK(unlink("TMP00011.$$$") == 0);
    set_drive(2);
    CHECK(!exists("TMP00011.$$$"));

    /* closing and reopening the standard streams, outside the table,
     * while a temporary file is open: the hook leaves it alone (#83, PR
     * #81 F2), and the unrelated files are kept */
    CHECK((fp = tmpfile()) != NULL && exists("TMP00012.$$$"));
    CHECK((i = dup(2)) > 2);
    CHECK(fclose(stderr) == 0 && exists("TMP00012.$$$"));
    CHECK(freopen("STDERR.TXT", "w", stderr) == stderr && exists("TMP00012.$$$"));
    CHECK(fputs("err", stderr) == 0 && fclose(stderr) == 0);
    CHECK(dup2(i, 2) == 0 && close(i) == 0);
    CHECK(freopen("STDERR.TXT", "r", stdin) == stdin && exists("TMP00012.$$$"));
    CHECK(fgets(got, sizeof got, stdin) != NULL && strcmp(got, "err") == 0);
    CHECK(fclose(stdin) == 0 && exists("TMP00012.$$$"));
    CHECK(holds("STDERR.TXT", "err") && unlink("STDERR.TXT") == 0);
    CHECK(fclose(fp) == 0 && !exists("TMP00012.$$$"));

    /* freopen whose new open fails: the temporary file is closed and
     * removed all the same, through the hook fclose uses, and its slot is
     * free (#83, PR #80 F3) */
    CHECK((fp = tmpfile()) != NULL && exists("TMP00013.$$$"));
    errno = 0;
    CHECK(freopen("NODIR\\X.TXT", "w", fp) == NULL && errno == ENOENT);
    CHECK(!exists("TMP00013.$$$"));
    for (i = 0; i < 5; i++)
        CHECK((fps[i] = fopen("PLAIN.TXT", "r")) != NULL);
    for (i = 0; i < 5; i++)
        CHECK(fclose(fps[i]) == 0);

    /* freopen that fails before closing (a bad mode, a null path): the
     * temporary stream stays open, usable and tracked, and fclose still
     * removes its file (#87 F5) */
    CHECK((fp = tmpfile()) != NULL && exists("TMP00014.$$$"));
    CHECK(fputs("tmp", fp) == 0);
    errno = 0;
    CHECK(freopen("X.TXT", "q", fp) == NULL && errno == EINVAL);
    errno = 0;
    CHECK(freopen(NULL, "w", fp) == NULL && errno == EINVAL);
    CHECK(exists("TMP00014.$$$") && !exists("X.TXT"));
    CHECK(fputs("more", fp) == 0 && fseek(fp, 0L, SEEK_SET) == 0);
    CHECK(fread(got, 1, 7, fp) == 7 && memcmp(got, "tmpmore", 7) == 0);
    CHECK(fclose(fp) == 0 && !exists("TMP00014.$$$"));

    CHECK((plain = fopen("TMP00002.$$$", "r")) != NULL);
    CHECK(fgets(got, sizeof got, plain) != NULL && strcmp(got, "keep") == 0);
    CHECK(fclose(plain) == 0);
    CHECK(unlink("TMP00002.$$$") == 0 && unlink("PLAIN.TXT") == 0);
    return done();
}
