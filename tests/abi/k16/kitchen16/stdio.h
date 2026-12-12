/* A stand-in for libkitchen16's part of <stdio.h> (docs/ABI.md, "The
 * LIBC16_KITCHEN16 opt-in"), with the same guard and includes and a few
 * of its declarations, so tests/check-abi tests the opt-in without
 * fetching libkitchen16. */

#ifndef _LIBKITCHEN16_STDIO_H
#define _LIBKITCHEN16_STDIO_H

#include <_libc16.h>
#include <stddef.h>
#include <stdarg.h>
#include <stdio.h>

#define K16_STUB_STDIO 1

int __cdecl vfprintf(FILE *fp, const char *format, va_list ap);
int __cdecl printf(const char *format, ...);
int __cdecl sscanf(const char *s, const char *format, ...);

#endif
