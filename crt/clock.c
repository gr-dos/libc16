/* clock - libc16 (docs/spec/time.md; C89 7.12.2.1)
 *
 * Elapsed milliseconds since the start that clockini recorded. A count
 * lower than the last one read is a midnight wrap. The conversion is
 * floor(T * 65536000 / 1193182) for T ticks, in 64 bits, exact for every
 * T up to the overflow limit. */

#include <time.h>

/* crt/clockini.asm */
extern long __cdecl __libc16_clock_start;
extern unsigned long __cdecl __libc16_clock_last;
extern unsigned __cdecl __libc16_clock_days;

#define DAY_TICKS 1573040L      /* 1800B0h: the BIOS count's day */
#define MAX_TICKS 39098187L     /* the most ticks whose time fits a long */

/* __libc16_clock_days once the time has overflowed: then clock returns -1
 * for good, whatever the count does, and the days never wrap to 0.
 *
 * 25 wraps are not always too many: with a count at startup above the
 * count now, fewer than 25 days' ticks have passed (a start of 1500000
 * and a count of 0 after 25 wraps is 37826000 ticks, below MAX_TICKS).
 * So up to MAX_TICKS / DAY_TICKS + 1 = 25 wraps the ticks themselves are
 * compared with MAX_TICKS; 26 days and the count (40899040 + 1573039)
 * still fit a long. 26 wraps are always past it (39326001 ticks at
 * least), so below the sentinel the days never pass 26: each call counts
 * at most one wrap, and the call that counts the 26th sets it. */
#define OVERFLOWED 0xFFFFu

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

clock_t __cdecl clock(void)
{
    unsigned long now = bios_ticks();
    long t;

    if (__libc16_clock_days == OVERFLOWED)
        return (clock_t)-1;
    if (now < __libc16_clock_last)
        __libc16_clock_days++;
    __libc16_clock_last = now;
    if (__libc16_clock_days > MAX_TICKS / DAY_TICKS + 1)
        goto overflow;
    t = __libc16_clock_days * DAY_TICKS + (long)now - __libc16_clock_start;
    if (t > MAX_TICKS)
        goto overflow;
    return (clock_t)((unsigned long long)t * 65536000ULL / 1193182UL);
overflow:
    __libc16_clock_days = OVERFLOWED;
    return (clock_t)-1;
}
