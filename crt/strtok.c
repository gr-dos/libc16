/* strtok - libc16 (docs/spec/string.md; C89 7.11.5.8) */

#include <string.h>

static char *next;      /* where the next call with a null pointer starts */

static int in(char c, const char *set)
{
    for (; *set != '\0'; set++)
        if (*set == c)
            return 1;
    return 0;
}

char * __cdecl strtok(char *s, const char *delim)
{
    char *tok;

    if (s == NULL) {
        s = next;
        if (s == NULL)
            return NULL;
    }
    while (*s != '\0' && in(*s, delim))
        s++;
    if (*s == '\0') {
        next = NULL;
        return NULL;
    }
    tok = s;
    while (*s != '\0' && !in(*s, delim))
        s++;
    if (*s != '\0')
        *s++ = '\0';
    next = s;
    return tok;
}
