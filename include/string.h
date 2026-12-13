/* string.h - libc16 (C89 7.11, Microsoft C's _fmemcpy, strdup, stricmp,
 * strlwr, strnicmp and strupr, and POSIX's strnlen, strcasecmp and
 * strncasecmp) */

#ifndef _LIBC16_STRING_H
#define _LIBC16_STRING_H

#include <_libc16.h>

#ifndef _LIBC16_SIZE_T
#define _LIBC16_SIZE_T
typedef unsigned size_t;
#endif

#ifndef NULL
#define NULL ((void *)0)
#endif

void * __cdecl memchr(const void *s, int c, size_t n);
int    __cdecl memcmp(const void *s1, const void *s2, size_t n);
void * __cdecl memcpy(void *dst, const void *src, size_t n);
void * __cdecl memmove(void *dst, const void *src, size_t n);
void * __cdecl memset(void *s, int c, size_t n);
char * __cdecl strcat(char *dst, const char *src);
int    __cdecl strcasecmp(const char *s1, const char *s2);
char * __cdecl strchr(const char *s, int c);
int    __cdecl strcmp(const char *s1, const char *s2);
char * __cdecl strcpy(char *dst, const char *src);
char * __cdecl strdup(const char *s);
char * __cdecl strerror(int errnum);
int    __cdecl stricmp(const char *s1, const char *s2);
size_t __cdecl strlen(const char *s);
char * __cdecl strlwr(char *s);
char * __cdecl strncat(char *dst, const char *src, size_t n);
int    __cdecl strncasecmp(const char *s1, const char *s2, size_t n);
int    __cdecl strncmp(const char *s1, const char *s2, size_t n);
char * __cdecl strncpy(char *dst, const char *src, size_t n);
int    __cdecl strnicmp(const char *s1, const char *s2, size_t n);
size_t __cdecl strnlen(const char *s, size_t maxlen);
char * __cdecl strpbrk(const char *s, const char *accept);
char * __cdecl strrchr(const char *s, int c);
size_t __cdecl strcspn(const char *s, const char *reject);
size_t __cdecl strxfrm(char *dst, const char *src, size_t n);
int    __cdecl strcoll(const char *s1, const char *s2);
char * __cdecl strtok(char *s, const char *delim);
size_t __cdecl strspn(const char *s, const char *accept);
char * __cdecl strstr(const char *s, const char *find);
char * __cdecl strupr(char *s);

void __far * __cdecl _fmemcpy(void __far *dst, const void __far *src, size_t n);

#endif
