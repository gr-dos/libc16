/* With LIBC16_KITCHEN16, the standard headers and the parts in mixed
 * orders, some twice, give one set of declarations (docs/ABI.md):
 * tests/check-abi compiles this with -DORDER=1 to 3, with and without -j.
 * Each declaration is checked against its exact type with -we: an object
 * of the function's pointer type is initialised with it. */

#if ORDER == 1
#include <kitchen16/time.h>
#include <stdio.h>
#include <kitchen16/stdlib.h>
#include <time.h>
#include <kitchen16/stdio.h>
#include <stdlib.h>
#elif ORDER == 2
#include <stdlib.h>
#include <kitchen16/stdio.h>
#include <time.h>
#include <stdio.h>
#include <kitchen16/stdlib.h>
#include <kitchen16/time.h>
#include <stdlib.h>
#elif ORDER == 3
#include <time.h>
#include <kitchen16/time.h>
#include <stdlib.h>
#include <kitchen16/stdlib.h>
#include <stdio.h>
#include <kitchen16/stdio.h>
#include <time.h>
#include <stdio.h>
#else
#error ORDER must be 1, 2 or 3
#endif
#include <stdarg.h>

#if !defined K16_STUB_STDIO || !defined K16_STUB_STDLIB || !defined K16_STUB_TIME
#error a part is missing
#endif

int (__cdecl *const p_printf)(const char *, ...) = printf;
int (__cdecl *const p_sscanf)(const char *, const char *, ...) = sscanf;
int (__cdecl *const p_vfprintf)(FILE *, const char *, va_list) = vfprintf;
double (__cdecl *const p_atof)(const char *) = atof;
double (__cdecl *const p_strtod)(const char *, char **) = strtod;
double (__cdecl *const p_difftime)(time_t, time_t) = difftime;
