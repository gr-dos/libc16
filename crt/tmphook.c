/* The removal of temporary files - libc16 (docs/spec/stdio.md,
 * "Temporary files"). Data only: fclose and freopen link this member and
 * call the pointer when it is not null; only tmpfile sets it. */

#include <stddef.h>
#include "stdio16.h"

void (*__libc16_tmpdel)(FILE *fp);
