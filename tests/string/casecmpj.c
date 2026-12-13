/* casecmp.c built with -j (the Makefile adds it), and linked with
 * stricmp and strnicmp themselves built with -j
 * (tests/string/half/stricmpj.c, strnicj.c): plain char is signed in
 * the test and in the functions, and bytes from 80h must still compare
 * as unsigned. */

#include "casecmp.c"
