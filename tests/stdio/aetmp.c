/* Temporary files and atexit at termination (docs/spec/stdio.md,
 * "Temporary files"; #83, PR #81 F5): aetmpa and aetmpt register an
 * atexit function that reads a temporary stream and makes another
 * temporary file, with atexit's termination routine and tmpexit's in
 * each order. Each exits with 0 only if the function ran once with the
 * stream open; both files are gone after. */

#include <errno.h>
#include <io.h>
#include <process.h>
#include <stdio.h>
#include "check.h"

static void run(const char *name)
{
    CHECK(spawnl(P_WAIT, name, name, NULL) == 0);
    CHECK(access("TMP00001.$$$", 0) == -1 && errno == ENOENT);
    CHECK(access("TMP00002.$$$", 0) == -1 && errno == ENOENT);
}

int main(void)
{
    run("AETMPA.EXE");
    run("AETMPT.EXE");
    return done();
}
