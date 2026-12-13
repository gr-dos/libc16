/* Temporary files and atexit at termination (docs/spec/stdio.md,
 * "Temporary files"; #83, PR #81 F5): aetmpa and aetmpt register an
 * atexit function that reads a temporary stream and makes another
 * temporary file, with atexit's termination routine and tmpexit's in
 * each order. Each exits with 0 only if the function ran once with the
 * stream open; the three temporary files are gone after. The function
 * also reuses a closed temporary stream's slot for KEEP.TXT, which must
 * survive termination with what it wrote (#87 F5). */

#include <errno.h>
#include <io.h>
#include <process.h>
#include <stdio.h>
#include <string.h>
#include "check.h"

static int holds(const char *name, const char *s)
{
    char got[8];
    FILE *fp = fopen(name, "r");
    int ok = fp != NULL && fgets(got, sizeof got, fp) != NULL && strcmp(got, s) == 0;

    if (fp != NULL)
        fclose(fp);
    return ok;
}

static void run(const char *name)
{
    CHECK(spawnl(P_WAIT, name, name, NULL) == 0);
    CHECK(access("TMP00001.$$$", 0) == -1 && errno == ENOENT);
    CHECK(access("TMP00002.$$$", 0) == -1 && errno == ENOENT);
    CHECK(access("TMP00003.$$$", 0) == -1 && errno == ENOENT);
    CHECK(holds("KEEP.TXT", "kept") && unlink("KEEP.TXT") == 0);
}

int main(void)
{
    run("AETMPA.EXE");
    run("AETMPT.EXE");
    return done();
}
