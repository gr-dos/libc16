/* tmpnam (docs/spec/stdio.md, "Temporary files") */

#include <direct.h>
#include <errno.h>
#include <io.h>
#include <stdio.h>
#include <string.h>
#include "check.h"

int main(void)
{
    static char names[40][L_tmpnam];
    char a[L_tmpnam], *p;
    FILE *fp;
    unsigned i, j;

    CHECK(L_tmpnam == 13 && TMP_MAX == 32767);

    /* an existing file and directory are skipped */
    CHECK((fp = fopen("TMP00002.$$$", "w")) != NULL && fclose(fp) == 0);
    CHECK(mkdir("TMP00005.$$$") == 0);

    CHECK(tmpnam(a) == a && strcmp(a, "TMP00001.$$$") == 0);
    p = tmpnam(NULL);
    CHECK(p != NULL && p != a && strcmp(p, "TMP00003.$$$") == 0);
    CHECK(tmpnam(NULL) == p && strcmp(p, "TMP00004.$$$") == 0);
    CHECK(tmpnam(a) == a && strcmp(a, "TMP00006.$$$") == 0);
    CHECK(strcmp(p, "TMP00004.$$$") == 0);

    /* 40 more, all different, none existing */
    for (i = 0; i < 40; i++) {
        CHECK(tmpnam(names[i]) == names[i]);
        CHECK(strlen(names[i]) == 12 && memcmp(names[i], "TMP", 3) == 0
              && strcmp(names[i] + 8, ".$$$") == 0);
        CHECK(access(names[i], 0) == -1 && errno == ENOENT);
        for (j = 0; j < i; j++)
            CHECK(strcmp(names[i], names[j]) != 0);
    }
    CHECK(strcmp(names[39], "TMP00046.$$$") == 0);

    CHECK(unlink("TMP00002.$$$") == 0 && rmdir("TMP00005.$$$") == 0);
    return done();
}
