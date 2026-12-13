/* strings.c - <strings.h> (docs/spec/string.md, "POSIX functions"):
 * strcasecmp and strncasecmp have exactly their __cdecl prototypes
 * whether declared by <strings.h>, <string.h> or both, in either order
 * and twice. tests/check-abi compiles this with -DORDER=1 to 5 in every
 * model; with -DWRONG the pointer types differ and it must not compile.
 * Each pointer is initialised with the function, which -wx -we makes an
 * error unless the types are the same. */

#if ORDER == 1                  /* <strings.h> alone */
#include <strings.h>
#elif ORDER == 2                /* <strings.h> then <string.h> */
#include <strings.h>
#include <string.h>
#elif ORDER == 3                /* the reverse */
#include <string.h>
#include <strings.h>
#elif ORDER == 4                /* each twice, interleaved */
#include <strings.h>
#include <string.h>
#include <strings.h>
#include <string.h>
#elif ORDER == 5                /* <string.h> alone */
#include <string.h>
#else
#error ORDER
#endif

#ifdef WRONG
int (__cdecl *cmp)(const char *, const char *, int) = strcasecmp;
#else
int (__cdecl *cmp)(const char *, const char *) = strcasecmp;
int (__cdecl *ncmp)(const char *, const char *, size_t) = strncasecmp;
#endif

/* size_t is declared, and unsigned */
typedef char size_check[sizeof (size_t) == 2 && (size_t)-1 > 0 ? 1 : -1];
