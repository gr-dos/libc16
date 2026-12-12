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

    if (now < __libc16_clock_last)
        __libc16_clock_days++;
    __libc16_clock_last = now;
    if (__libc16_clock_days > MAX_TICKS / DAY_TICKS)
        return (clock_t)-1;
    t = __libc16_clock_days * DAY_TICKS + (long)now - __libc16_clock_start;
    if (t > MAX_TICKS)
        return (clock_t)-1;
    return (clock_t)((unsigned long long)t * 65536000ULL / 1193182UL);
}
