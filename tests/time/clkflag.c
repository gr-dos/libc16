/* clock and the machine's state (docs/spec/time.md, "clock"): it leaves
 * the interrupt flag as it found it, enabled or disabled, and never
 * reads or changes the BIOS midnight flag at 0040:0070h (it reads the
 * count from memory, not through INT 1Ah function 00h, which clears the
 * flag). With interrupts disabled the flag is set to a marker, which no
 * timer interrupt can change, and put back before interrupts are enabled
 * again; diagnostics are printed only after that. */

#include <time.h>
#include "check.h"

#define IF 0x0200u

static unsigned flags(void);
#pragma aux flags = \
    "pushf" \
    "pop ax" \
    value [ax] modify exact [ax];

static void cli(void);
#pragma aux cli = "cli" modify exact [];
static void sti(void);
#pragma aux sti = "sti" modify exact [];

static unsigned char midnight(void);
#pragma aux midnight = \
    "mov ax, 40h" \
    "mov es, ax" \
    "mov al, es:[70h]" \
    value [al] modify exact [ax es];

static void set_midnight(unsigned char v);
#pragma aux set_midnight = \
    "mov ax, 40h" \
    "mov es, ax" \
    "mov es:[70h], dl" \
    parm [dl] modify exact [ax es];

int main(void)
{
    unsigned before, after;
    unsigned char saved, seen, seen1;

    /* interrupts enabled: still enabled */
    sti();
    before = flags();
    (void)clock();
    after = flags();
    CHECK((before & IF) != 0 && (after & IF) != 0);

    /* interrupts disabled: still disabled */
    cli();
    before = flags();
    (void)clock();
    after = flags();
    sti();
    CHECK((before & IF) == 0 && (after & IF) == 0);

    /* the midnight flag, set to markers while nothing else can change
     * it, then restored, all with interrupts disabled */
    cli();
    saved = midnight();
    set_midnight(0x5A);
    (void)clock();
    seen = midnight();
    set_midnight(1);
    (void)clock();
    (void)clock();
    seen1 = midnight();
    set_midnight(saved);
    sti();
    CHECK(seen == 0x5A);
    CHECK(seen1 == 1);
    return done();
}
