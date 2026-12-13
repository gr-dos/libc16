/* The body of aetmpa and aetmpt, run by aetmp: an atexit function uses a
 * temporary stream and makes another temporary file, which C89 7.10.4.3
 * allows, since the functions run before the files are removed. It also
 * closes a second temporary stream and opens an ordinary file, KEEP.TXT,
 * in the slot that frees (#87 F5): termination must neither close it as
 * a temporary stream nor remove it. aetmpa
 * links atexit's object first, so its termination routine is first in
 * the table; aetmpt links tmpexit's first. The function checks what it
 * can and reports a failure through exit's status. */

#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static FILE *t, *w;
static int runs;

static void __cdecl later(void)
{
    char got[4];
    FILE *u, *k;

    if (++runs != 1)
        exit(7);
    if (access("TMP00001.$$$", 0) != 0)
        exit(3);
    if (fseek(t, 0L, SEEK_SET) != 0 || fread(got, 1, 3, t) != 3
            || memcmp(got, "abc", 3) != 0)
        exit(4);
    /* w's slot, freed, goes to the next fopen: the first free one */
    if (fclose(w) != 0 || access("TMP00002.$$$", 0) == 0)
        exit(8);
    if ((k = fopen("KEEP.TXT", "w")) != w || fputs("kept", k) != 0)
        exit(9);
    if ((u = tmpfile()) == NULL || fputs("late", u) != 0
            || access("TMP00003.$$$", 0) != 0)
        exit(5);
}

int main(void)
{
    if ((t = tmpfile()) == NULL || fputs("abc", t) != 0)
        return 2;
    if ((w = tmpfile()) == NULL || access("TMP00002.$$$", 0) != 0)
        return 10;
    if (atexit(later) != 0)
        return 6;
    return 0;
}
