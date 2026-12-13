/* clock (docs/spec/time.md) against the live BIOS tick count: the
 * conversion and the overflow are checked deterministically in
 * tests/time/clkconv, so this checks only what needs the timer running.
 * Each result is bracketed by the count read just before and just after
 * the call, rather than held to a fixed time since startup or a one-tick
 * window, so that a slow machine cannot fail it. Every wait for the count
 * is bounded, so that a stopped timer fails the test instead of hanging
 * it. It sets the DOS time to just before midnight to check the wrap, and
 * sets the date and time back afterwards, whatever happened. */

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

/* Polls of the count before a wait gives up: far more than a tick (55 ms)
 * takes on any machine that can run this, yet a few seconds at most */
#define POLLS 2000000UL

static int stopped;     /* a wait gave up: the timer is not running */

/* Waits until the count has moved n times, or gives up */
static unsigned long wait_ticks(unsigned n)
{
    unsigned long t = bios_ticks(), u, polls;

    while (n-- > 0) {
        for (polls = 0; (u = bios_ticks()) == t; polls++)
            if (polls == POLLS) {
                stopped = 1;
                return t;
            }
        t = u;
    }
    return t;
}

/* clock() bracketed by the count: its result must lie between the times
 * of the counts read just before and just after it (unless it counted a
 * midnight wrap in between, which only the midnight check below does) */
static clock_t bracketed(void)
{
    unsigned days = __libc16_clock_days;
    long base = (long)days * 1573040L - __libc16_clock_start;
    unsigned long a, b;
    clock_t c;

    a = bios_ticks();
    c = clock();
    b = bios_ticks();
    if (b >= a && __libc16_clock_days == days)
        CHECK(c >= expect(base + (long)a) && c <= expect(base + (long)b));
    return c;
}

int main(void)
{
    unsigned long date, now, t0, t1, polls;
    clock_t c, c0, c1;
    unsigned i;

    CHECK(CLOCKS_PER_SEC == 1000 && sizeof (clock_t) == 4 && (clock_t)-1 < 0);

    /* the start: the count at startup is at or before the first call */
    c = bracketed();
    CHECK(c >= 0 && __libc16_clock_days == 0);

    /* it never decreases, and each result is the count's time */
    c0 = clock();
    for (i = 0; i < 20 && !stopped; i++) {
        c = bracketed();
        CHECK(c >= c0);
        c0 = c;
        wait_ticks(1);
    }
    CHECK(!stopped);

    /* midnight: restart the state, set 23:59:59.50, wait for the wrap
     * (bounded), and then always set the date and time back */
    date = get_date();
    now = get_time();
    __libc16_clock_last = bios_ticks();
    __libc16_clock_days = 0;
    __libc16_clock_start = (long)__libc16_clock_last;
    if (set_time(23 << 8 | 59, 59 << 8 | 50) == 0) {
        c0 = clock();
        t0 = bios_ticks();
        for (polls = 0; (t1 = bios_ticks()) >= t0 && polls < 40 * POLLS; polls++)
            t0 = t1;
        c1 = clock();
        CHECK(t1 < t0);         /* the count wrapped */
        CHECK(__libc16_clock_days == 1);
        CHECK(c1 > c0 && c1 - c0 < 2000);
        wait_ticks(2);
        CHECK(clock() > c1 && !stopped);
    } else {
        CHECK(0);
    }
    /* the date and time as they were (a day later if the test crossed a
     * real midnight is not worth handling) */
    CHECK(set_date((unsigned)(date >> 16), (unsigned)date) == 0);
    CHECK(set_time((unsigned)(now >> 16), (unsigned)now) == 0);
    return done();
}
