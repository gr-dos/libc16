/* mktime - libc16 (docs/spec/time.md; C89 7.12.2.3)
 *
 * The local time is kept as whole days since 1970-01-01 and seconds into
 * the day, so that no intermediate overflows whatever the members hold;
 * it becomes a time_t only once it is known to be in range. It fills *tm
 * as localtime does, but in place: localtime's own result is untouched. */

#include <time.h>
#include "time16.h"

/* LONG_MAX is 24855 days and 11647 seconds; LONG_MIN is -24856 days and
 * 74752 seconds. */
#define MAX_DAYS 24855L
#define MAX_SECS 11647L
#define MIN_DAYS (-24856L)
#define MIN_SECS 74752L

/* The daylight saving check converts the local time to a long, days *
 * 86400 plus the seconds of the day, then subtracts an hour: for |days| <
 * 24800 that is within 2,142,716,399 of 0 and cannot overflow. Day 24800
 * is 2037-11-25 and day -24800 1902-02-07; under the US rules (second
 * Sunday in March to first Sunday in November, in every year) daylight
 * saving time ends by November 7 and starts no earlier than March 8, so
 * no date the check skips is in daylight saving time, and skipping it
 * gives the same answer (standard time). See docs/spec/time.md, mktime,
 * "Bounds". */
#define DST_DAYS 24800L

/* Moves whole days from *secs to *days, leaving *secs from 0 to 86399 */
static void carry(long *days, long *secs)
{
    long d = *secs / 86400;

    *secs -= d * 86400;
    if (*secs < 0) {
        *secs += 86400;
        d--;
    }
    *days += d;
}

time_t __cdecl mktime(struct tm *tm)
{
    long y, days, secs;
    int mon;
    struct tm r;

    if (!__libc16_tzdone)
        tzset();

    /* Years and months. Once tm_mon is folded into the year, the other
     * members move the time at most 34,156 days forward (tm_mday 32767 is
     * 32766 days; 32767 hours, minutes and seconds 119,959,987 seconds,
     * 1,388.4 days; the largest offset, 24:59:59, and an hour of daylight
     * saving, 1.1 days) and 34,159 back (tm_mday -32768, -119,963,648
     * seconds, the offset). From the latest start of a year before 1800,
     * 1799-12-01, that reaches 1893-06-06, and from the earliest after
     * 2140, 2141-01-01, back to 2047-06-24: both outside time_t's range
     * (1901-12-13 to 2038-01-19). So these bounds reject only times that
     * are out of range anyway, and keep y in an int. */
    mon = tm->tm_mon % 12;
    y = tm->tm_year + 1900L + tm->tm_mon / 12;
    if (mon < 0) {
        mon += 12;
        y--;
    }
    if (y < 1800 || y > 2140)
        return (time_t)-1;
    days = __libc16_year_start((int)y) + __libc16_yday((int)y, mon, 1) + (tm->tm_mday - 1L);

    /* Hours, minutes and seconds: at most about 1.2e8 seconds either way */
    secs = tm->tm_hour * 3600L + tm->tm_min * 60L + tm->tm_sec;
    carry(&days, &secs);

    /* Local wall-clock time to UTC */
    secs += timezone;
    if (daylight) {
        if (tm->tm_isdst > 0) {
            secs -= 3600;
        } else if (tm->tm_isdst < 0 && days > -DST_DAYS && days < DST_DAYS) {
            __libc16_civil(days * 86400L + (secs - timezone), -3600, &r);
            if (__libc16_isdst(&r))
                secs -= 3600;
        }
    }
    carry(&days, &secs);
    if (days > MAX_DAYS || (days == MAX_DAYS && secs > MAX_SECS)
        || days < MIN_DAYS || (days == MIN_DAYS && secs < MIN_SECS))
        return (time_t)-1;
    secs = days < 0 ? (days + 1) * 86400L + (secs - 86400L) : days * 86400L + secs;

    /* As localtime would fill it */
    __libc16_civil(secs, -timezone, &r);
    r.tm_isdst = daylight && __libc16_isdst(&r);
    if (r.tm_isdst)
        __libc16_civil(secs, 3600 - timezone, &r);
    *tm = r;
    return secs;
}
