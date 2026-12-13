/* mbchar.c built with -j (the Makefile adds it): plain char is signed,
 * so bytes 0x80 to 0xFF are negative chars, and must still convert to
 * the wide characters 0x80 to 0xFF and back. */

#include "mbchar.c"
