/* clock (docs/spec/time.md): elapsed milliseconds from the BIOS tick
 * count. Reads the count itself to compare; sets the private state to
 * check the conversion and the overflow; sets the DOS time to just
 * before midnight to check the wrap, and sets the date and time back at
 * the end. */

#include <time.h>
#include "check.h"

/* clock's private state (crt/clockini.asm) */
extern long __cdecl __libc16_clock_start;
extern unsigned long __cdecl __libc16_clock_last;
extern unsigned __cdecl __libc16_clock_days;

static unsigned long bios_ticks(void);
#pragma aux bios_ticks = \
    "mov ax, 40h" \
    "mov es, ax" \
    "pushf" \
    "cli" \
    "mov ax, es:[6ch]" \
    "mov dx, es:[6eh]" \
    "popf" \
    value [dx ax] modify exact [ax dx es];

static unsigned char set_date(unsigned year, unsigned mon_day);
#pragma aux set_date = \
    "mov ah, 2bh" \
    "int 21h" \
    parm [cx] [dx] value [al] modify exact [ax];

static unsigned char set_time(unsigned hour_min, unsigned sec_hund);
#pragma aux set_time = \
    "mov ah, 2dh" \
    "int 21h" \
    parm [cx] [dx] value [al] modify exact [ax];

static unsigned long get_date(void);
#pragma aux get_date = \
    "mov ah, 2ah" \
    "int 21h" \
    "mov ax, dx" \
    "mov dx, cx" \
    value [dx ax] modify exact [ax cx dx];

static unsigned long get_time(void);
#pragma aux get_time = \
    "mov ah, 2ch" \
    "int 21h" \
    "mov ax, dx" \
    "mov dx, cx" \
    value [dx ax] modify exact [ax cx dx];

static long expect(long t)
{
    return (long)((unsigned long long)t * 65536000ULL / 1193182UL);
}

/* Waits until the count has moved n times */
static unsigned long wait_ticks(unsigned n)
{
    unsigned long t = bios_ticks(), u;

    while (n-- > 0) {
        while ((u = bios_ticks()) == t)
            ;
        t = u;
    }
    return t;
}

int main(void)
{
    unsigned long date, now, t0, t1;
    clock_t c, c0, c1;
    long tt;
    unsigned i;

    CHECK(CLOCKS_PER_SEC == 1000 && sizeof (clock_t) == 4 && (clock_t)-1 < 0);

    /* the start: a few ticks at most before main */
    c = clock();
    CHECK(c >= 0 && c < 300);

    /* it never decreases, and advances 54 or 55 ms a tick */
    t0 = wait_ticks(1);
    c0 = clock();
    for (i = 0; i < 40; i++) {
        c = clock();
        wait_ticks(1);
        c1 = clock();
        CHECK(c1 >= c);
    }
    t1 = bios_ticks();
    c1 = clock();
    CHECK(c1 - c0 >= (long)(t1 - t0 - 1) * 54 && c1 - c0 <= (long)(t1 - t0 + 1) * 55);

    /* the exact conversion, with T set through the private state */
    now = wait_ticks(1);
    __libc16_clock_last = now;
    __libc16_clock_days = 0;
    __libc16_clock_start = (long)now - 1000L;
    t1 = bios_ticks();
    c = clock();
    CHECK(c == expect(1000L + (long)(t1 - now)) || c == expect(1001L + (long)(t1 - now)));
    __libc16_clock_days = 3;
    __libc16_clock_start = (long)now - 12345L;
    t1 = bios_ticks();
    c = clock();
    tt = 3L * 1573040L + 12345L + (long)(t1 - now);
    CHECK(c == expect(tt) || c == expect(tt + 1));

    /* the last value before overflow, then -1 */
    now = wait_ticks(1);
    __libc16_clock_last = now;
    __libc16_clock_days = 24;
    __libc16_clock_start = (long)now - (39098187L - 24L * 1573040L) + 3;   /* 3 ticks short */
    c = clock();
    CHECK(c > 2147483000L && c <= 2147483605L);
    wait_ticks(4);
    CHECK(clock() == (clock_t)-1);
    CHECK(clock() == (clock_t)-1);

    /* overflow is permanent: further midnight wraps (a last count above
     * any real one), and the 16-bit day count's own wrap, never bring a
     * result back */
    for (i = 0; i < 3; i++) {
        __libc16_clock_last = 0xFFFFFFFFUL;
        CHECK(clock() == (clock_t)-1);
    }
    __libc16_clock_last = 0xFFFFFFFFUL;
    __libc16_clock_days = 0xFFFE;       /* a wrap away from 0xFFFF */
    __libc16_clock_start = (long)bios_ticks();
    CHECK(clock() == (clock_t)-1);
    __libc16_clock_last = 0xFFFFFFFFUL; /* and from 0 */
    CHECK(clock() == (clock_t)-1);
    CHECK(clock() == (clock_t)-1);
    /* the transition by days alone: 25 wraps is past the limit */
    __libc16_clock_days = 24;
    __libc16_clock_last = 0xFFFFFFFFUL;
    __libc16_clock_start = (long)bios_ticks();
    CHECK(clock() == (clock_t)-1);
    __libc16_clock_days = 0;            /* the state reset by hand */
    __libc16_clock_last = bios_ticks();
    CHECK(clock() >= 0);

    /* midnight: restart the state, set 23:59:59.50, wait for the wrap */
    date = get_date();
    now = get_time();
    __libc16_clock_last = bios_ticks();
    __libc16_clock_days = 0;
    __libc16_clock_start = (long)__libc16_clock_last;
    CHECK(set_time(23 << 8 | 59, 59 << 8 | 50) == 0);
    c0 = clock();
    t0 = bios_ticks();
    while ((t1 = bios_ticks()) >= t0)
        t0 = t1;
    c1 = clock();
    CHECK(__libc16_clock_days == 1);
    CHECK(c1 > c0 && c1 - c0 < 2000);
    wait_ticks(2);
    CHECK(clock() > c1);

    /* the date and time as they were (a day later if the test crossed a
     * real midnight is not worth handling) */
    CHECK(set_date((unsigned)(date >> 16), (unsigned)date) == 0);
    CHECK(set_time((unsigned)(now >> 16), (unsigned)now) == 0);
    return done();
}
