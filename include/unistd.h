/* unistd.h - libc16: POSIX's getopt and its variables
 * (docs/spec/getopt.md). Only these: the POSIX functions libc16 has
 * otherwise are declared where Microsoft C declares them (<io.h>,
 * <direct.h>, <process.h>). */

#ifndef _LIBC16_UNISTD_H
#define _LIBC16_UNISTD_H

#include <_libc16.h>

extern char * __cdecl optarg;
extern int __cdecl optind;
extern int __cdecl opterr;
extern int __cdecl optopt;

int __cdecl getopt(int argc, char *const argv[], const char *optstring);

#endif
