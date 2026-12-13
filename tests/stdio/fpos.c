/* fgetpos and fsetpos (docs/spec/stdio.md) */

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "check.h"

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
    CHECK(remove("FPOS.TXT") == 0);
    return done();
}
