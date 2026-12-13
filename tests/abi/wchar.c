/* wchar_t is exactly unsigned short (docs/spec/stdlib.md), whichever of
 * <stddef.h> and <stdlib.h> declares it: tests/check-abi compiles this
 * with -DORDER=1 to 5, and with -DWRONG, which must not compile, to show
 * that the check tells unsigned short from unsigned int, which has the
 * same size. */

#if ORDER == 1                  /* <stddef.h> then <stdlib.h> */
#include <stddef.h>
#include <stdlib.h>
#elif ORDER == 2                /* the reverse */
#include <stdlib.h>
#include <stddef.h>
#elif ORDER == 3                /* <stddef.h> alone */
#include <stddef.h>
#elif ORDER == 4                /* <stdlib.h> alone */
#include <stdlib.h>
#elif ORDER == 5                /* each twice, interleaved */
#include <stdlib.h>
#include <stddef.h>
#include <stdlib.h>
#include <stddef.h>
#else
#error ORDER
#endif

/* pointers to the same type are compatible both ways; with -wx -we any
 * other type is an error */
#ifdef WRONG
unsigned int *to = (wchar_t *)0;
wchar_t *from = (unsigned int *)0;
#else
unsigned short *to = (wchar_t *)0;
wchar_t *from = (unsigned short *)0;
#endif

/* and it is unsigned */
typedef char unsigned_check[(wchar_t)-1 > 0 ? 1 : -1];
