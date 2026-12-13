/* freopen (docs/spec/stdio.md) */

#include <errno.h>
#include <io.h>
#include <stdio.h>
#include <string.h>
#include "check.h"

/* The whole of a file, binary; -1 if it cannot be read */
static int slurp(const char *path, char *buf, int size)
{
    FILE *fp = fopen(path, "rb");
    int n;

    if (fp == NULL)
        return -1;
    n = (int)fread(buf, 1, size - 1, fp);
    buf[n] = '\0';
    fclose(fp);
    return n;
}

int main(void)
{
    static char wbuf[64];
    FILE *fp, *fps[5];
    char got[80];
    int i, saved;

    /* a file stream reopened: pending output written, indicators cleared */
    CHECK((fp = fopen("F1.TXT", "w")) != NULL);
    CHECK(setvbuf(fp, wbuf, _IOFBF, sizeof wbuf) == 0);
    CHECK(fputs("one\n", fp) == 0);
    CHECK(slurp("F1.TXT", got, sizeof got) == 0);           /* still pending */
    /* read modes: this stream's input buffer has gone to setvbuf */
    errno = 0;
    CHECK(freopen("F1.TXT", "r", fp) == NULL && errno == EINVAL);
    CHECK(freopen("F1.TXT", "a+", fp) == NULL && errno == EINVAL);
    errno = 0;
    CHECK(freopen(NULL, "w", fp) == NULL && errno == EINVAL);
    errno = 0;
    CHECK(freopen("F2.TXT", "q", fp) == NULL && errno == EINVAL);
    CHECK(freopen("F2.TXT", "wbb", fp) == NULL && errno == EINVAL);
    CHECK(fputs("two\n", fp) == 0);                         /* still open */
    CHECK(freopen("F2.TXT", "wb", fp) == fp);
    CHECK(slurp("F1.TXT", got, sizeof got) == 10 && strcmp(got, "one\r\ntwo\r\n") == 0);
    CHECK(fputs("x\n", fp) == 0 && !ferror(fp));            /* unbuffered, binary */
    CHECK(slurp("F2.TXT", got, sizeof got) == 2 && strcmp(got, "x\n") == 0);
    CHECK(fgetc(fp) == EOF && ferror(fp));                  /* write only */
    CHECK(freopen("F1.TXT", "r", fp) == NULL && errno == EINVAL);
    CHECK(fclose(fp) == 0);

    /* reading: from the start, indicators and pushed-back byte cleared */
    CHECK((fp = fopen("F1.TXT", "r")) != NULL);
    CHECK(fgetc(fp) == 'o' && ungetc('Q', fp) == 'Q');
    CHECK(fputc('z', fp) == EOF && ferror(fp));
    CHECK(freopen("F1.TXT", "rb", fp) == fp);
    CHECK(!ferror(fp) && !feof(fp));
    CHECK(fgets(got, sizeof got, fp) != NULL && strcmp(got, "one\r\n") == 0);
    while (fgetc(fp) != EOF)
        ;
    CHECK(feof(fp));
    CHECK(freopen("F1.TXT", "r", fp) == fp && !feof(fp));
    CHECK(fgets(got, sizeof got, fp) != NULL && strcmp(got, "one\n") == 0);
    /* update and append */
    CHECK(freopen("F2.TXT", "a+", fp) == fp);
    CHECK(fputs("y\n", fp) == 0 && fseek(fp, 0L, SEEK_SET) == 0);
    CHECK(fgets(got, sizeof got, fp) != NULL && strcmp(got, "x\n") == 0);
    CHECK(fgets(got, sizeof got, fp) != NULL && strcmp(got, "y\n") == 0);

    /* a file that does not exist: the old one closed, the slot free */
    errno = 0;
    CHECK(freopen("NONE.TXT", "r", fp) == NULL && errno == ENOENT);
    for (i = 0; i < 5; i++)
        CHECK((fps[i] = fopen("F1.TXT", "r")) != NULL);
    CHECK(fopen("F1.TXT", "r") == NULL && errno == EMFILE);
    for (i = 0; i < 5; i++)
        CHECK(fclose(fps[i]) == 0);

    /* stdout to a file, keeping handle 1, then back */
    CHECK((saved = dup(1)) > 2);
    errno = 0;
    CHECK(freopen("OUT.TXT", "r", stdout) == NULL && errno == EINVAL);
    CHECK(freopen("OUT.TXT", "w", stdout) == stdout && fileno(stdout) == 1);
    CHECK(puts("to the file") == 0);
    CHECK(fflush(stdout) == 0 && dup2(saved, 1) == 0 && close(saved) == 0);
    CHECK(slurp("OUT.TXT", got, sizeof got) == 13 && strcmp(got, "to the file\r\n") == 0);
    t_puts("stdout restored\n");

    /* stderr, and stderr reopened after it was closed */
    CHECK((saved = dup(2)) > 2);
    CHECK(freopen("ERR.TXT", "a", stderr) == stderr && fileno(stderr) == 2);
    CHECK(fputs("e1\n", stderr) == 0);
    CHECK(fclose(stderr) == 0);
    CHECK(freopen("ERR.TXT", "ab", stderr) == stderr && fileno(stderr) == 2);
    CHECK(fputs("e2\n", stderr) == 0);
    CHECK(fclose(stderr) == 0 && dup2(saved, 2) == 0 && close(saved) == 0);
    CHECK(slurp("ERR.TXT", got, sizeof got) == 7 && strcmp(got, "e1\r\ne2\n") == 0);

    /* stdin from a file, text then binary, keeping handle 0 */
    CHECK(freopen("GETCHAR.TXT", "r", stdin) == stdin && fileno(stdin) == 0);
    CHECK(getchar() == 'a' && getchar() == 'b' && getchar() == '\n' && getchar() == 'c');
    CHECK(getchar() == EOF && feof(stdin));
    CHECK(freopen("GETCHAR.TXT", "rb", stdin) == stdin && fileno(stdin) == 0 && !feof(stdin));
    CHECK(fgets(got, sizeof got, stdin) != NULL && strcmp(got, "ab\r\n") == 0);

    unlink("F1.TXT");
    unlink("F2.TXT");
    unlink("OUT.TXT");
    unlink("ERR.TXT");
    return done();
}
