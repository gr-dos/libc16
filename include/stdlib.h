/* stdlib.h - libc16 (C89 7.10, the parts libc16 implements, and
 * Microsoft C's _fullpath and _MAX_PATH) */

#ifndef _LIBC16_STDLIB_H
#define _LIBC16_STDLIB_H

#include <_libc16.h>

#ifndef _LIBC16_SIZE_T
#define _LIBC16_SIZE_T
typedef unsigned size_t;
#endif

#ifndef NULL
#define NULL ((void *)0)
#endif

#ifndef _LIBC16_WCHAR_T
#define _LIBC16_WCHAR_T
typedef unsigned short wchar_t;
#endif

/* The C locale's multibyte characters are single bytes */
#define MB_CUR_MAX 1

#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1

/* div and ldiv's results (C89 7.10). Returned through a static object in
 * DGROUP, as wcc returns every structure (docs/ABI.md). */
typedef struct { int quot; int rem; } div_t;
typedef struct { long quot; long rem; } ldiv_t;

/* The largest value rand returns */
#define RAND_MAX 32767

/* Longest full path, with its terminator: drive, colon, a 64-byte
 * directory and a separator and 8.3 name. */
#define _MAX_PATH 80

void          __cdecl abort(void);
int           __cdecl abs(int j);
int           __cdecl atexit(void (__cdecl *func)(void));
void *        __cdecl bsearch(const void *key, const void *base, size_t nmemb, size_t size,
                              int (__cdecl *compar)(const void *, const void *));
int           __cdecl atoi(const char *nptr);
long          __cdecl atol(const char *nptr);
void *        __cdecl calloc(size_t n, size_t size);
div_t         __cdecl div(int numer, int denom);
void          __cdecl exit(int status);
void          __cdecl free(void *p);
char *        __cdecl _fullpath(char *buf, const char *path, size_t size);
char *        __cdecl getenv(const char *name);
long          __cdecl labs(long j);
ldiv_t        __cdecl ldiv(long numer, long denom);
void *        __cdecl malloc(size_t size);
int           __cdecl mblen(const char *s, size_t n);
size_t        __cdecl mbstowcs(wchar_t *pwcs, const char *s, size_t n);
int           __cdecl mbtowc(wchar_t *pwc, const char *s, size_t n);
void          __cdecl qsort(void *base, size_t nmemb, size_t size,
                            int (__cdecl *compar)(const void *, const void *));
int           __cdecl rand(void);
void *        __cdecl realloc(void *p, size_t size);
void          __cdecl srand(unsigned seed);
long          __cdecl strtol(const char *nptr, char **endptr, int base);
unsigned long __cdecl strtoul(const char *nptr, char **endptr, int base);
int           __cdecl system(const char *cmd);
size_t        __cdecl wcstombs(char *s, const wchar_t *pwcs, size_t n);
int           __cdecl wctomb(char *s, wchar_t wc);

/* With LIBC16_KITCHEN16 defined, libkitchen16's part of this header
 * (docs/ABI.md): its #include of this header is then a no-op. */
#ifdef LIBC16_KITCHEN16
#include <kitchen16/stdlib.h>
#endif

#endif
