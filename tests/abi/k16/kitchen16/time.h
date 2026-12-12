/* A stand-in for libkitchen16's part of <time.h> (see stdio.h here) */

#ifndef _LIBKITCHEN16_TIME_H
#define _LIBKITCHEN16_TIME_H

#include <_libc16.h>

#ifndef _LIBC16_TIME_T
#define _LIBC16_TIME_T
typedef long time_t;
#endif

#define K16_STUB_TIME 1

double __cdecl difftime(time_t t1, time_t t0);

#endif
