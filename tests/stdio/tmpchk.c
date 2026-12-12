/* After tmpexit: its temporary files are gone, its own file written */

#include <errno.h>
#include <io.h>
#include <stdio.h>
#include <string.h>
#include "check.h"

int main(void)
{
    char got[16];
    FILE *fp;

    CHECK(access("TMP00001.$$$", 0) == -1 && errno == ENOENT);
    CHECK(access("TMP00002.$$$", 0) == -1 && errno == ENOENT);
    CHECK((fp = fopen("KEEP.TXT", "r")) != NULL);
    CHECK(fgets(got, sizeof got, fp) != NULL && strcmp(got, "kept") == 0);
    CHECK(fclose(fp) == 0 && unlink("KEEP.TXT") == 0);
    return done();
}
