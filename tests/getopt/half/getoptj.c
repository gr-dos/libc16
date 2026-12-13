/* crt/getopt.c built with -j (the Makefile adds it): plain char is
 * signed, so optstring's bytes from 80h are negative chars, and must
 * still match the option characters, which getopt reads as unsigned
 * bytes. tests/getopt/gojay links this object before the library, so
 * it is this getopt that runs, not the library's member. */

#include "../../../crt/getopt.c"
