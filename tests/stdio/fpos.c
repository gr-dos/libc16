/* fgetpos and fsetpos (docs/spec/stdio.md) */

#include <errno.h>
#include <io.h>
#include <stdio.h>
#include <string.h>
#include "check.h"

/* Positions past 16 bits (#77 F1): a byte is written at each by seeking
 * past the end first, which DOS extends the file for, so that the file is
 * not written byte by byte. */
static void far_positions(void)
{
    static const long at[] = { 32767L, 32768L, 65535L, 65536L, 100000L };
    fpos_t p[sizeof at / sizeof at[0]], q;
    unsigned i;
    FILE *fp = fopen("FPOSBIG.DAT", "w+b");

    CHECK(fp != NULL);
    for (i = 0; i < sizeof at / sizeof at[0]; i++) {
        CHECK(fseek(fp, at[i], SEEK_SET) == 0);
        CHECK(fgetpos(fp, &p[i]) == 0 && p[i] == at[i]);
        CHECK(fputc('A' + i, fp) == 'A' + i);
    }
    /* each saved position, restored from elsewhere, reads its byte */
    for (i = 0; i < sizeof at / sizeof at[0]; i++) {
        CHECK(fseek(fp, 0L, SEEK_SET) == 0 && fgetc(fp) != EOF);
        CHECK(fsetpos(fp, &p[i]) == 0);
        CHECK(fgetc(fp) == 'A' + (int)i);
        CHECK(fgetpos(fp, &q) == 0 && q == at[i] + 1);
    }
    /* backwards too, and the high word survives in fpos_t */
    for (i = sizeof at / sizeof at[0]; i-- > 0;) {
        CHECK(fsetpos(fp, &p[i]) == 0 && fgetc(fp) == 'A' + (int)i);
    }
    CHECK((unsigned)(p[3] >> 16) == 1 && (unsigned)p[3] == 0);
    CHECK((unsigned)(p[4] >> 16) == 1 && (unsigned)p[4] == 34464u);
    CHECK(fclose(fp) == 0 && remove("FPOSBIG.DAT") == 0);
}

/* fsetpos keeps the error indicator, as fseek does and rewind does not
 * (#77 F2): a write to a read-only stream sets it */
static void keeps_error(void)
{
    fpos_t p;
    FILE *fp = fopen("FPOS.TXT", "rb");

    CHECK(fp != NULL && fgetc(fp) == 'J');
    CHECK(fgetpos(fp, &p) == 0 && p == 1L);
    CHECK(fputc('x', fp) == EOF && ferror(fp));
    CHECK(fgetc(fp) == 'e' && fsetpos(fp, &p) == 0);
    CHECK(ferror(fp));
    CHECK(fgetc(fp) == 'e');
    CHECK(fclose(fp) == 0);
}

/* DOS's seek fails (#77 F3): the stream's handle is closed under it, so
 * INT 21h function 42h returns error 6, invalid handle. fgetpos fails
 * with *pos unchanged and fsetpos fails, both with EBADF. */
static void seek_fails(void)
{
    fpos_t p = 1234L, q = 0L;
    FILE *fp = fopen("FPOS.TXT", "rb");

    CHECK(fp != NULL && close(fileno(fp)) == 0);
    errno = 0;
    CHECK(fgetpos(fp, &p) != 0 && p == 1234L && errno == EBADF);
    errno = 0;
    CHECK(fsetpos(fp, &q) != 0 && errno == EBADF);
    /* fclose still releases the stream, failing on the handle */
    errno = 0;
    CHECK(fclose(fp) == EOF && errno == EBADF);
}

int main(void)
{
    static char buf[16];
    fpos_t p0, p1, p2;
    char line[16];
    FILE *fp;
    int c;

    CHECK(sizeof (fpos_t) == sizeof (long));

    /* text mode: positions count the file's bytes */
    fp = fopen("FPOS.TXT", "wb");
    CHECK(fp != NULL && fputs("ab\r\ncd\r\nef", fp) == 0 && fclose(fp) == 0);
    fp = fopen("FPOS.TXT", "r");
    CHECK(fp != NULL);
    CHECK(fgetpos(fp, &p0) == 0 && p0 == 0L);
    CHECK(fgets(line, sizeof line, fp) != NULL && strcmp(line, "ab\n") == 0);
    CHECK(fgetpos(fp, &p1) == 0 && p1 == 4L);
    CHECK(fgets(line, sizeof line, fp) != NULL && strcmp(line, "cd\n") == 0);
    CHECK(fsetpos(fp, &p1) == 0);
    CHECK(fgets(line, sizeof line, fp) != NULL && strcmp(line, "cd\n") == 0);

    /* at the end: fsetpos clears the end-of-file indicator */
    while (fgetc(fp) != EOF)
        ;
    CHECK(feof(fp));
    CHECK(fgetpos(fp, &p2) == 0 && p2 == 10L);
    CHECK(fsetpos(fp, &p0) == 0 && !feof(fp));
    CHECK(fgetc(fp) == 'a');

    /* a pushed-back byte moves the position back, and fsetpos drops it */
    CHECK(ungetc('z', fp) == 'z');
    CHECK(fgetpos(fp, &p1) == 0 && p1 == 0L);
    CHECK(fsetpos(fp, &p1) == 0 && fgetc(fp) == 'a');

    /* at position 0 a pushed-back byte has no position: *pos unchanged */
    CHECK(fsetpos(fp, &p0) == 0);
    CHECK(ungetc('z', fp) == 'z');
    p2 = 1234L;
    errno = 0;
    CHECK(fgetpos(fp, &p2) != 0 && errno == EINVAL && p2 == 1234L);
    CHECK(fgetc(fp) == 'z');

    /* a negative position: EINVAL, the stream unchanged */
    p2 = -1L;
    errno = 0;
    CHECK(fsetpos(fp, &p2) != 0 && errno == EINVAL);
    CHECK((c = fgetc(fp)) == 'a');
    CHECK(!ferror(fp));
    CHECK(fclose(fp) == 0);

    /* pending buffered output counts, and is written before fsetpos */
    fp = fopen("FPOS.TXT", "wb");
    CHECK(fp != NULL && setvbuf(fp, buf, _IOFBF, sizeof buf) == 0);
    CHECK(fputs("hello", fp) == 0);
    CHECK(fgetpos(fp, &p1) == 0 && p1 == 5L);
    CHECK(fsetpos(fp, &p0) == 0);
    CHECK(fputs("J", fp) == 0 && fclose(fp) == 0);
    fp = fopen("FPOS.TXT", "rb");
    CHECK(fp != NULL && fgets(line, sizeof line, fp) != NULL && strcmp(line, "Jello") == 0);
    CHECK(fclose(fp) == 0);
    keeps_error();
    seek_fails();
    CHECK(remove("FPOS.TXT") == 0);

    far_positions();
    return done();
}
