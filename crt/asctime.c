/* asctime - libc16 (docs/spec/time.md; C89 7.12.3.1)
 *
 * C89's "%.3s %.3s%3d %.2d:%.2d:%.2d %d\n" without printf, and with its
 * own table of abbreviated names, so that it does not link strftime. The
 * array holds the longest string any member values give. */

#include <time.h>

static char result[44];

static const char names[] = "SunMonTueWedThuFriSat" "JanFebMarAprMayJunJulAugSepOctNovDec";

static char *name(char *p, int i, int count, const char *table)
{
    const char *n = (unsigned)i < (unsigned)count ? table + 3 * i : "???";

    p[0] = n[0];
    p[1] = n[1];
    p[2] = n[2];
    return p + 3;
}

/* v with at least digits digits, then padded with spaces to width */
static char *num(char *p, long v, int digits, int width)
{
    char tmp[12];
    int n = 0;
    unsigned long u = v < 0 ? 0UL - (unsigned long)v : (unsigned long)v;

    do {
        tmp[n++] = (char)('0' + (int)(u % 10));
        u /= 10;
    } while (u != 0 || n < digits);
    if (v < 0)
        tmp[n++] = '-';
    while (width-- > n)
        *p++ = ' ';
    while (n > 0)
        *p++ = tmp[--n];
    return p;
}

char * __cdecl asctime(const struct tm *tm)
{
    char *p = result;

    p = name(p, tm->tm_wday, 7, names);
    *p++ = ' ';
    p = name(p, tm->tm_mon, 12, names + 21);
    p = num(p, tm->tm_mday, 1, 3);
    *p++ = ' ';
    p = num(p, tm->tm_hour, 2, 0);
    *p++ = ':';
    p = num(p, tm->tm_min, 2, 0);
    *p++ = ':';
    p = num(p, tm->tm_sec, 2, 0);
    *p++ = ' ';
    p = num(p, tm->tm_year + 1900L, 1, 0);
    *p++ = '\n';
    *p = '\0';
    return result;
}
