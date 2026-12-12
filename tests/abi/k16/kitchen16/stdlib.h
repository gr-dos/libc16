/* A stand-in for libkitchen16's part of <stdlib.h> (see stdio.h here) */

#ifndef _LIBKITCHEN16_STDLIB_H
#define _LIBKITCHEN16_STDLIB_H

#include <_libc16.h>

#define K16_STUB_STDLIB 1

double __cdecl strtod(const char *s, char **end);
double __cdecl atof(const char *s);

#endif
