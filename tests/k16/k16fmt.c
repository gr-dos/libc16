/* libkitchen16 through libc16's standard headers alone, with
 * LIBC16_KITCHEN16 (make check-k16; docs/CONSUMERS.md; #83, PR #82 F1):
 * printf, sprintf, vfprintf, fprintf, sscanf, fscanf, strtod, atof and
 * difftime, checked against their exact results. Built with and without
 * -j (k16fmtj). */

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "check.h"

#ifndef LIBC16_KITCHEN16
#error built without the opt-in
#endif

static int vf(FILE *fp, const char *format, ...)
{
    va_list ap;
    int n;

    va_start(ap, format);
    n = vfprintf(fp, format, ap);
    va_end(ap);
    return n;
}

int main(void)
{
    char buf[64], word[16], *end;
    double d, e;
    int i, n;
    long l;
    FILE *fp;

    /* integers and strings */
    CHECK(sprintf(buf, "%d %ld %s %c %x|%5d|%-3s|", -12, 123456789L, "abc", 'z', 255, 42, "a") == 33);
    CHECK(strcmp(buf, "-12 123456789 abc z ff|   42|a  |") == 0);
    CHECK(sprintf(buf, "%d%n", 314, &n) == 3 && n == 3);

    /* floating conversions */
    CHECK(sprintf(buf, "%.3f %e %g", 3.14159, 12345.678, 0.0001) > 0);
    CHECK(strcmp(buf, "3.142 1.234568e+04 0.0001") == 0);
    CHECK(sprintf(buf, "%.20g", 1.0 / 3.0) > 0 && strcmp(buf, "0.33333333333333331483") == 0);
    CHECK(sprintf(buf, "%.17g", 0.1) > 0 && strcmp(buf, "0.10000000000000001") == 0);
    CHECK(sprintf(buf, "%.0f %.0f %8.2f", 2.5, 3.5, -1.5) > 0 && strcmp(buf, "2 4    -1.50") == 0);

    /* scanning */
    CHECK(sscanf("42 3.5 hello -7", "%d %lf %15s %ld", &i, &d, word, &l) == 4);
    CHECK(i == 42 && d == 3.5 && strcmp(word, "hello") == 0 && l == -7L);
    CHECK(sscanf("x", "%d", &i) == 0);

    /* conversions */
    CHECK(strtod("1.25e2xyz", &end) == 125.0 && strcmp(end, "xyz") == 0);
    CHECK(atof("-0.5") == -0.5 && atof("1e-3") == 0.001);

    /* difftime */
    CHECK(difftime((time_t)100, (time_t)40) == 60.0);
    CHECK(difftime((time_t)-5, (time_t)2147483647L) == -2147483652.0);

    /* a file, written with fprintf and vfprintf, read with fscanf */
    CHECK((fp = fopen("K16.TXT", "w")) != NULL);
    CHECK(fprintf(fp, "%d %.2f\n", 7, 2.25) == 7);
    CHECK(vf(fp, "%s|%5.1f\n", "v", 1.5) == 8);
    CHECK(fclose(fp) == 0);
    CHECK((fp = fopen("K16.TXT", "r")) != NULL);
    CHECK(fscanf(fp, "%d %lf %1s|%lf", &i, &d, word, &e) == 4);
    CHECK(i == 7 && d == 2.25 && strcmp(word, "v") == 0 && e == 1.5);
    CHECK(fscanf(fp, "%d", &i) == EOF);
    CHECK(fclose(fp) == 0 && remove("K16.TXT") == 0);

    /* standard output, through libc16's stdout */
    CHECK(printf("printf %d %.1f %s\n", 5, 0.5, "end") == 17);
    return done();
}
