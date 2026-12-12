/* asctime and ctime (docs/spec/time.md); run with TZ unset (argument
 * "utc") and with EST5EDT ("est"), which changes only ctime. */

#include <limits.h>
#include <string.h>
#include <time.h>
#include "check.h"

static struct tm mk(int sec, int min, int hour, int mday, int mon, int year, int wday)
{
    struct tm tm;

    tm.tm_sec = sec;
    tm.tm_min = min;
    tm.tm_hour = hour;
    tm.tm_mday = mday;
    tm.tm_mon = mon;
    tm.tm_year = year;
    tm.tm_wday = wday;
    tm.tm_yday = 0;
    tm.tm_isdst = 0;
    return tm;
}

static int is(const char *got, const char *want)
{
    return strcmp(got, want) == 0;
}

int main(int argc, char **argv)
{
    static const char days[] = "SunMonTueWedThuFriSat";
    static const char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
    static const time_t t0 = 0L, tbig = 2147483647L;
    struct tm tm;
    char *s;
    int i;

    CHECK(argc == 2);
    tm = mk(52, 3, 1, 16, 8, 73, 0);
    CHECK(is(asctime(&tm), "Sun Sep 16 01:03:52 1973\n"));
    tm = mk(0, 0, 0, 1, 0, 70, 4);
    s = asctime(&tm);
    CHECK(is(s, "Thu Jan  1 00:00:00 1970\n") && strlen(s) == 25);
    tm = mk(59, 59, 23, 31, 11, 8099, 5);
    CHECK(is(asctime(&tm), "Fri Dec 31 23:59:59 9999\n"));
    tm = mk(9, 8, 7, 9, 0, -1900, 6);
    CHECK(is(asctime(&tm), "Sat Jan  9 07:08:09 0\n"));

    for (i = 0; i < 7; i++) {
        tm = mk(0, 0, 0, 10, 0, 100, i);
        s = asctime(&tm);
        CHECK(memcmp(s, days + 3 * i, 3) == 0);
    }
    for (i = 0; i < 12; i++) {
        tm = mk(0, 0, 0, 10, i, 100, 0);
        s = asctime(&tm);
        CHECK(memcmp(s + 4, months + 3 * i, 3) == 0);
    }

    /* out of range */
    tm = mk(-1, -1, -1, -1, 12, -2000, 7);
    CHECK(is(asctime(&tm), "??\? ??\? -1 -01:-01:-01 -100\n"));
    tm = mk(INT_MIN, INT_MIN, INT_MIN, INT_MIN, INT_MIN, INT_MIN, INT_MIN);
    s = asctime(&tm);
    CHECK(is(s, "??\? ??\?-32768 -32768:-32768:-32768 -30868\n"));
    tm = mk(INT_MAX, INT_MAX, INT_MAX, INT_MAX, INT_MAX, INT_MAX, INT_MAX);
    CHECK(is(asctime(&tm), "??\? ??\?32767 32767:32767:32767 34667\n"));
    tm = mk(100, 100, 100, 100, -1, 100, -1);
    CHECK(is(asctime(&tm), "??\? ??\?100 100:100:100 2000\n"));

    /* the same array every time */
    tm = mk(0, 0, 0, 1, 0, 70, 4);
    CHECK(asctime(&tm) == s);

    if (strcmp(argv[1], "est") == 0) {
        CHECK(is(ctime(&t0), "Wed Dec 31 19:00:00 1969\n"));
        CHECK(is(ctime(&tbig), "Mon Jan 18 22:14:07 2038\n"));
    } else {
        CHECK(is(ctime(&t0), "Thu Jan  1 00:00:00 1970\n"));
        CHECK(is(ctime(&tbig), "Tue Jan 19 03:14:07 2038\n"));
    }
    /* ctime returns asctime's array */
    CHECK(ctime(&t0) == s);
    return done();
}
