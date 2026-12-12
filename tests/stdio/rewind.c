/* rewind (docs/spec/stdio.md): back to the start, clearing both
 * indicators, dropping a pushed-back byte, writing pending output first;
 * on an update stream between reading and writing; and with a failing
 * seek, which still clears the error indicator. */

#include <io.h>
#include <stdio.h>
#include <string.h>
#include "check.h"

static void make(const char *path, const char *text)
{
    FILE *fp = fopen(path, "wb");

    CHECK(fp != NULL && fputs(text, fp) == 0 && fclose(fp) == 0);
}

int main(void)
{
    static char buf[32];
    char line[16];
    FILE *fp;

    /* after reading to the end, with the error indicator set too */
    make("REWIND.TXT", "abc");
    fp = fopen("REWIND.TXT", "rb");
    CHECK(fp != NULL);
    while (fgetc(fp) != EOF)
        ;
    CHECK(fputc('x', fp) == EOF);           /* a read stream: error */
    CHECK(feof(fp) && ferror(fp));
    rewind(fp);
    CHECK(!feof(fp) && !ferror(fp));
    CHECK(ftell(fp) == 0L);
    CHECK(fgetc(fp) == 'a');

    /* a pushed-back byte is dropped */
    CHECK(ungetc('z', fp) == 'z');
    rewind(fp);
    CHECK(fgetc(fp) == 'a' && fgetc(fp) == 'b');
    CHECK(fclose(fp) == 0);

    /* pending buffered output is written before the seek */
    fp = fopen("REWIND.TXT", "wb");
    CHECK(fp != NULL && setvbuf(fp, buf, _IOFBF, sizeof buf) == 0);
    CHECK(fputs("hello", fp) == 0);
    rewind(fp);
    CHECK(fputs("J", fp) == 0);
    CHECK(fclose(fp) == 0);
    fp = fopen("REWIND.TXT", "rb");
    CHECK(fp != NULL && fgets(line, sizeof line, fp) != NULL);
    CHECK(strcmp(line, "Jello") == 0);
    CHECK(fclose(fp) == 0);

    /* update stream: read, rewind, write over the start */
    fp = fopen("REWIND.TXT", "r+b");
    CHECK(fp != NULL);
    CHECK(fgetc(fp) == 'J' && fgetc(fp) == 'e');
    rewind(fp);
    CHECK(fputc('M', fp) == 'M');
    rewind(fp);
    CHECK(fgets(line, sizeof line, fp) != NULL && strcmp(line, "Mello") == 0);

    /* the handle closed under the stream: the seek fails, the error
     * indicator is cleared anyway and end of file is unchanged */
    while (fgetc(fp) != EOF)
        ;
    CHECK(feof(fp));
    CHECK(close(fileno(fp)) == 0);
    CHECK(fputc('x', fp) == EOF && ferror(fp));
    rewind(fp);
    CHECK(!ferror(fp) && feof(fp));

    CHECK(unlink("REWIND.TXT") == 0);
    return done();
}
