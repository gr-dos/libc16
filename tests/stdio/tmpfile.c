/* tmpfile (docs/spec/stdio.md, "Temporary files") */

#include <errno.h>
#include <io.h>
#include <stdio.h>
#include <string.h>
#include "check.h"

static int exists(const char *name)
{
    return access(name, 0) == 0;
}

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

    CHECK((plain = fopen("TMP00002.$$$", "r")) != NULL);
    CHECK(fgets(got, sizeof got, plain) != NULL && strcmp(got, "keep") == 0);
    CHECK(fclose(plain) == 0);
    CHECK(unlink("TMP00002.$$$") == 0 && unlink("PLAIN.TXT") == 0);
    return done();
}
