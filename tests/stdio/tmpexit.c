/* tmpfile's files are removed at termination, by their absolute paths
 * (docs/spec/stdio.md, "Temporary files"): tmpexkid ends with two open,
 * from another directory holding an unrelated file of one of their
 * names, and one reopened on REOPEN.TXT, which stays. DOS's current
 * directory outlives the child, so this program changes back before
 * checking. */

#include <direct.h>
#include <errno.h>
#include <io.h>
#include <process.h>
#include <stdio.h>
#include <string.h>
#include "check.h"

int main(void)
{
    char got[16];
    FILE *fp;

    CHECK(mkdir("TMPEX") == 0);
    CHECK((fp = fopen("TMPEX\\TMP00001.$$$", "w")) != NULL);
    CHECK(fputs("other", fp) == 0 && fclose(fp) == 0);

    CHECK(spawnl(P_WAIT, "TMPEXKID.EXE", "TMPEXKID.EXE", NULL) == 0);
    CHECK(chdir("..") == 0);

    CHECK(access("TMP00001.$$$", 0) == -1 && errno == ENOENT);
    CHECK(access("TMP00002.$$$", 0) == -1 && errno == ENOENT);
    CHECK(access("TMP00003.$$$", 0) == -1 && errno == ENOENT);
    CHECK(access("TMP00004.$$$", 0) == -1 && errno == ENOENT);
    CHECK((fp = fopen("REOPEN.TXT", "r")) != NULL);
    CHECK(fgets(got, sizeof got, fp) != NULL && strcmp(got, "reopened") == 0);
    CHECK(fclose(fp) == 0 && unlink("REOPEN.TXT") == 0);
    CHECK((fp = fopen("TMPEX\\TMP00001.$$$", "r")) != NULL);
    CHECK(fgets(got, sizeof got, fp) != NULL && strcmp(got, "other") == 0);
    CHECK(fclose(fp) == 0);
    CHECK((fp = fopen("KEEP.TXT", "r")) != NULL);
    CHECK(fgets(got, sizeof got, fp) != NULL && strcmp(got, "kept") == 0);
    CHECK(fclose(fp) == 0);

    CHECK(unlink("KEEP.TXT") == 0 && unlink("TMPEX\\TMP00001.$$$") == 0);
    CHECK(rmdir("TMPEX") == 0);
    return done();
}
