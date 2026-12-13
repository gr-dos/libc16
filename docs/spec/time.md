# Spec: time

**Header:** `<time.h>`  
**Members:** `tzset` (with `timezone`, `daylight` and `tzname`), `localtime`, `gmtime`, `time`, `strftime`, `mktime`, `asctime`, `ctime`, `clock` (with its private member `clockini`, the start time and an init-table entry), and the private conversions they and `docs/spec/files.md` share  
**Tests:** `tests/time` (run by `tests/run-dos`, in every model)

This is the behavioural spec an implementation is written from (decision 6). It does not describe any existing implementation. `strftime` is formatting code, so a separate session writes it (decision 6); the rest is ordinary library code.

## Sources

- C89 7.12 (date and time): `time_t`, `struct tm`, `clock` (7.12.2.1), `time` (7.12.2.4), `mktime` (7.12.2.3), `asctime` (7.12.3.1), `ctime` (7.12.3.2), `gmtime` (7.12.3.3), `localtime` (7.12.3.4), `strftime` (7.12.3.5), and the "C" locale's names of days and months.
- INT 21h functions 2Ah (get date) and 2Ch (get time), and, in the tests only, 2Bh and 2Dh (set date and time): Ralf Brown's Interrupt List. The DOS clock is local time; 2Ah gives years 1980 to 2099.
- Microsoft C 5.1 run-time library reference: `tzset`, `timezone`, `daylight`, `tzname` and the `TZ` variable.
- The BIOS timer tick count at 0040:006Ch (a `long`, incremented by INT 08h about 18.2 times a second, which goes back to 0 after 1,573,040 = 1800B0h ticks and then sets the midnight flag at 0040:0070h), INT 1Ah function 00h (which returns *and clears* that flag), and the 8253 timer's input clock, 1,193,182 Hz divided by 65,536: Ralf Brown's Interrupt List and its memory map; IBM's PC Technical Reference for the BIOS data area.
- The Gregorian calendar; DOS stores file times as local time (Ralf Brown's Interrupt List, INT 21h function 57h).

## Types

- `time_t` is `long`: seconds since 1970-01-01 00:00:00 UTC, ignoring leap seconds. Negative values are before 1970.
- `struct tm` has C89's members, all `int`, in the order `<time.h>` declares them.

## `void tzset(void)`

Reads `TZ` from the environment (`getenv`, `docs/spec/dos.md`) and sets `timezone`, `daylight` and `tzname`. `TZ` has Microsoft's form `tzn[+|-]hh[:mm[:ss]][dzn]`:

- `tzn`, the standard zone's name, is three or more letters; `tzname[0]` points to a copy of it.
- The offset is the time to add to local standard time to get UTC, so `EST5` is five hours west: `timezone` = 18000. The hours are one or two digits, 0 to 24; minutes and seconds, if present, are two digits each, 0 to 59. A `-` makes it negative (east of UTC); `+` or no sign makes it positive.
- `dzn`, if present, is three or more letters naming the daylight saving zone: `daylight` is then 1 and `tzname[1]` points to a copy of it. Otherwise `daylight` is 0 and `tzname[1]` is `""`.
- Names longer than 15 letters are cut to 15.

If `TZ` is not set, or does not have this form, the zone is UTC with no daylight saving: `timezone` = 0, `daylight` = 0, `tzname[0]` = `"UTC"` and `tzname[1]` = `""`. (Microsoft C uses Pacific time when `TZ` is not set; libc16 does not.) Before the first call, and in a program that never calls `tzset`, `localtime`, `stat` or `utime`, the variables are the same as for an unset `TZ`.

**Daylight saving time** applies when `daylight` is 1, from 2:00 local standard time on the second Sunday in March to 2:00 local daylight time on the first Sunday in November (the United States rules since 2007, in every year), and is one hour ahead of standard time. Microsoft C 5.1 used the earlier United States rules; libc16 uses the current ones.

## `struct tm *localtime(const time_t *t)`

Converts `*t` to local time: `*t` minus `timezone`, plus an hour when daylight saving time applies at that instant. Fills every member of a static `struct tm` (`tm_isdst` 1 or 0), which the next call overwrites, and returns a pointer to it. If `tzset` has not been called, `localtime` calls it first. Every `time_t` from 1970-01-01 (and earlier back to 1901-12-13, the most negative `long`) up to 2038-01-19 has a result; the result is not affected by the range of DOS dates.

## `struct tm *gmtime(const time_t *t)`

Converts `*t` to UTC (C89 7.12.3.3): fills every member of a static `struct tm`, with `tm_isdst` 0, and returns a pointer to it. The next call of `gmtime` overwrites it; `localtime` has its own, so neither call changes the other's result (C89 allows them to share one; libc16's do not, so that `gmtime` does not link `localtime`). Every `time_t` has a result, from 1901-12-13 20:45:52 to 2038-01-19 03:14:07. `TZ`, `timezone` and `daylight` do not affect it.

`gmtime` links the calendar arithmetic that `localtime` uses but not `tzset`, `localtime` or `getenv`, so it does not need the startup (`docs/spec/startup.md`, "Programs without the startup").

## `time_t time(time_t *t)`

Returns the current calendar time (C89 7.12.2.4), and also stores it in `*t` if `t` is not a null pointer. The current time is the DOS date and time (INT 21h 2Ah and 2Ch), which is local time, converted to a `time_t` with the zone's rules as for a file's time (`docs/spec/files.md`, "DOS dates and times"): `*t` minus `timezone` would be the wall-clock time, an hour less in daylight saving time; in the hour that repeats when daylight saving time ends, the time is taken as daylight time. `tzset` is called first if it has not been. Hundredths of a second are dropped.

- **Midnight.** The date and the time are two DOS calls. `time` reads the date, the time, and the date again; if the two dates differ, the time passed midnight between the calls, and it reads the time again, using the second date. So the result is never a day off.
- **Range.** A DOS date and time later than 2038-01-19 03:14:07 UTC has no `time_t`: `time` then returns `(time_t)-1`, C89's value for a time that is not available, and stores it in `*t` too. Every earlier DOS date and time, from 1980-01-01 00:00:00 local time, has one.

`time` links `tzset`, and so `getenv` and the startup.

## `time_t mktime(struct tm *tm)`

C89 7.12.2.3: the `time_t` of the local time in `*tm`, the inverse of `localtime`. `tm_wday` and `tm_yday` are ignored, and the other members may be outside their normal ranges:

- **Normalising.** The time is `tm_year` + 1900 years, plus `tm_mon` months (so 12 is January of the next year and -1 December of the one before), plus `tm_mday` - 1 days, plus `tm_hour` hours, `tm_min` minutes and `tm_sec` seconds, each of which may be negative or larger than its range: a `tm_mday` of 0 is the last day of the month before, and a `tm_sec` of 60 the first second of the next minute. The arithmetic does not overflow for any values of the members.
- **Bounds.** The implementation rejects at once a year (after `tm_mon` is folded into it) before 1800 or after 2140. This never rejects a representable time: the other members, the largest offset (24:59:59) and daylight saving move the time at most 34,156 days forward or 34,159 back (`tm_mday` ±32767 days, `tm_hour`, `tm_min` and `tm_sec` together ±1,388.5 days, the offset and the hour 1.1 days), and from 1799-12-01 or 2141-01-01 that does not reach 1901-12-13 to 2038-01-19. When `tm_isdst` is negative, the daylight saving check is skipped within 24,800 days of 1970-01-01 either way, before 1902-02-07 and from 2037-11-25, where the check's own arithmetic could overflow a `long`; those dates are December to February, never in daylight saving time under the US rules, so the result is the same. Both depend on the US rules of `tzset` (second Sunday in March to first Sunday in November): a zone with other rules would need the second bound checked again.
- **The zone.** The result is that local time converted as `localtime` would convert it back, with `TZ`'s rules (`tzset` is called first if it has not been). `tm_isdst` says which offset to use: positive, daylight saving time (an hour ahead of standard time) if the zone has it, and standard time if it does not; zero, standard time; negative, whichever applies at that wall-clock time, as for a file's time (`docs/spec/files.md`): in the hour that is skipped in March the time is taken as standard time (so 02:30 becomes 03:30 daylight time), and in the hour that repeats in November as daylight time.
- **The result.** If the time is in `time_t`'s range, from 1901-12-13 20:45:52 to 2038-01-19 03:14:07 UTC, `mktime` sets every member of `*tm`, `tm_wday`, `tm_yday` and `tm_isdst` included, as `localtime` of the result would, and returns it. Otherwise it returns `(time_t)-1` and leaves `*tm` unchanged. (-1 is also the `time_t` of 1969-12-31 23:59:59 UTC, which `mktime` returns for that time with `*tm` set.)
- It does not call `localtime` or change `localtime`'s result (C89 7.12.3).

`mktime` links `tzset` (and so `getenv` and the startup) and the calendar arithmetic, but not `localtime`, `gmtime` or `strftime`.

## `char *asctime(const struct tm *tm)`

C89 7.12.3.1: the time in `*tm` as a string in the form

    Sun Sep 16 01:03:52 1973\n

that is, the weekday and month names abbreviated to three letters, the day of the month in three characters (a space first if it is one digit), the hour, minute and second in two digits each, and `tm_year` + 1900, then `\n`, in a static array that the next call overwrites. The names are the C locale's, from a table of the abbreviations of its own: `asctime` does not link `strftime`.

This is C89's own definition of `asctime`, which formats with `"%.3s %.3s%3d %.2d:%.2d:%.2d %d\n"`. Values outside the members' normal ranges, which C89 does not define, give a string that never overflows the array: a `tm_wday` or `tm_mon` out of range gives `???` for the name, and each number is written in full, with its sign, as that format would write it (`tm_mday` at least three characters, padded with spaces; the hour, minute and second at least two digits, so -1 is `-01`; the year `tm_year` + 1900 computed without overflow). The array, 44 bytes, has room for every `int` in every member.

## `char *ctime(const time_t *t)`

C89 7.12.3.2: `asctime(localtime(t))`. So it uses, and overwrites, `localtime`'s result and `asctime`'s array; it links both, and so `tzset`.

## `clock_t clock(void)`

C89 7.12.2.1 asks for the processor time used by the program. DOS does not keep processor time, so libc16's `clock` returns the **elapsed (wall-clock) time since the program started**, in milliseconds (C90 coverage decision Q7). It is not processor time, and a program should not take it as such. `<time.h>` defines `clock_t` as `long` and `CLOCKS_PER_SEC` as 1000. The time comes from the BIOS tick count, so it advances in steps of about 55 ms.

- **The start.** An entry in the init table (`docs/ABI.md`, "Init table") reads the tick count before `main`. That entry is in its own member, `clockini`, which only `clock` links: a program that does not call `clock` links neither and is unchanged (`tests/check-selective`). A program with its own entry point, which runs no init table (`docs/spec/startup.md`), must not call `clock`.
- **Reading the count.** The count is the two words at 0040:006Ch, which INT 08h updates. `clock` reads both with interrupts disabled (`pushf`, `cli`, the two loads, `popf`), so it never sees one word from before a tick and the other from after it. `popf` restores the interrupt flag the caller had, so a caller that runs with interrupts disabled keeps them disabled. It reads the memory directly and **never calls INT 1Ah function 00h**, which would clear the midnight flag that DOS needs to advance its date.
- **Midnight.** The count goes back to 0 after 1,573,040 ticks (one BIOS day, 86,399,853 ms: 147 ms short of 24 hours). `clock` keeps the count it last read; a count lower than that is taken as one wrap past midnight, and counted.
- **Several days.** A count alone cannot show more than one wrap. So `clock` is correct only if consecutive observations of the count are **strictly less than one BIOS day** (1,573,040 ticks) apart: from the init-table entry's reading at startup to the first call, and from each call to the next. Calling once per calendar day is not enough: a call on Monday at 08:00 and the next on Tuesday at 10:00 are 26 hours apart, the count has passed midnight and then gone above Monday's value, and the wrap is missed. A missed wrap is not detected; the result is then short by a whole number of BIOS days (86,399,853 ms each), and stays short. Setting the DOS or BIOS time while the program runs changes the count, and so `clock`'s result (setting it back is taken as a wrap). Combining the count with the DOS date (INT 21h 2Ah) would remove the first limitation, but it would need date arithmetic on every call, and DOS 2.x updates its date only when something reads the time; it is not done.
- **The conversion.** With *T* the ticks since the start (the days counted, times 1,573,040, plus the count, less the count at the start), `clock` returns ⌊*T* × 65,536,000 / 1,193,182⌋: a tick is 65,536 / 1,193,182 s, about 54.9254 ms, and the result is rounded down. The product is computed in 64 bits, so it is exact: *T* is less than 2²⁶ wherever there is a result, and the product less than 2⁵². (In 32 bits, *T* × 54,925 alone would overflow after 78,197 ticks, about 72 minutes.)
- **A 32-bit alternative, measured and not taken** (#83, PR #79 F3). The same exact result can be had in 32 bits: ⌊*T* × 32,768,000 / 596,591⌋ (the fraction reduced) is 54*T* + ⌊*T* × 552,086 / 596,591⌋, and the second term is estimated as (*T* >> 16) × 60,648 + ((*T* & 0FFFFh) × 60,648 >> 16), within 543 of it for every *T* up to 39,098,187, then corrected by one unsigned division of the remainder *T* × 552,086 − *x* × 596,591, which, computed modulo 2³², is within ±3.3 × 10⁸ and so exact as a signed `long`. A host program checked it against the 64-bit expression for every *T* from 0 to 39,098,187. Measured with the consumer flags (small / compact / large): the `clock` member grows from 150/155/161 bytes to 289/299/315, since it calls the 32-bit multiply and divide helpers several times; a program that calls only `clock` grows by 16 bytes in every model (580 to 596 bytes small), the 64-bit helpers it no longer links almost paying for it; a program that already uses `long long` multiplication and division grows by 144 to 160 bytes, since it keeps those helpers. Neither needs static data; the stack use is a few words either way. On DOSBox-X's 8086, 2,000 conversions take 17 BIOS ticks (about 0.47 ms each) in 64 bits and 3 (about 0.08 ms) in 32, in every model. `clock` advances in 55 ms steps and is called rarely, and libc16 favours size, so the 64-bit conversion is kept.
- **Overflow.** The result fits in a `long` up to *T* = 39,098,187 ticks (2,147,483,605 ms, about 24.86 days). Beyond that `clock` returns `(clock_t)-1`, C89's value for a time that is not available, from then on: the first call that finds the limit passed sets the day count to a sentinel, 0FFFFh, which later calls test first, so neither further midnight wraps nor the 16-bit day count's own wrap can bring a result back. No storage is added. The limit is on the ticks, not on the wraps: 25 wraps can be fewer than 39,098,187 ticks when the count at startup was above the count now (a start of 1,500,000 and a count of 0 after 25 wraps is 37,826,000 ticks, a result of 2,077,608,224 ms), so up to 25 wraps the ticks are compared with the limit (before #87 F1 the 25th wrap alone gave -1). 26 wraps are always past it (at least 26 × 1,573,040 − 1,573,039 = 39,326,001 ticks), so the call that counts the 26th sets the sentinel, and below it the day count never passes 26; the ticks of 25 days and a count, at most 40,899,039, fit in a `long`.
- **Child processes.** Time spent in a child run by `system`, `libc16_systeme` or the `spawn` functions is included, since it is elapsed time.

`clock` links `clockini` and the 64-bit multiply and divide helpers (`docs/spec/arith.md`), and nothing else.

## `size_t strftime(char *s, size_t max, const char *format, const struct tm *tm)`

C89 7.12.3.5 in the "C" locale. Copies `format` to `s`, replacing each conversion with the text below and copying other characters unchanged, and null-terminates it. Returns the number of characters stored, not counting the terminator, if they and the terminator fit in `max` bytes; otherwise returns 0 and the contents of `s` are indeterminate.

| Conversion | Replaced by |
|---|---|
| `%a`, `%A` | abbreviated and full weekday name: `Sun` … `Sat`, `Sunday` … `Saturday` |
| `%b`, `%B` | abbreviated and full month name: `Jan` … `Dec`, `January` … `December` |
| `%c` | date and time, as `%a %b %d %H:%M:%S %Y` |
| `%d` | day of the month, `01` to `31` |
| `%H`, `%I` | hour, `00` to `23`, and `01` to `12` |
| `%j` | day of the year, `001` to `366` |
| `%m` | month, `01` to `12` |
| `%M`, `%S` | minute `00` to `59`, second `00` to `60` |
| `%p` | `AM` or `PM` |
| `%U`, `%W` | week of the year, `00` to `53`, with the first Sunday (`%U`) or Monday (`%W`) as the first day of week 1 |
| `%w` | weekday, `0` (Sunday) to `6` |
| `%x`, `%X` | date as `%m/%d/%y`, time as `%H:%M:%S` |
| `%y`, `%Y` | year without century, `00` to `99`, and with century |
| `%Z` | `tzname[0]`, or `tzname[1]` when `tm_isdst` is positive; nothing if that name is empty |
| `%%` | `%` |

The members used are those C89 lists for each conversion; values outside their normal ranges give unspecified text but never a write past `max` bytes. Any other character after `%` is undefined in C89; libc16 copies the `%` and the character unchanged. A `%` at the end of `format` is copied.

`strftime` does not call `tzset`, and does not link it: `%Z`'s reference to `tzname` links only the member that holds the time zone variables.

## Constraints

- All are `__cdecl` (`docs/ABI.md`). A program links only the members it calls: `mktime` links neither `localtime` nor `gmtime`, `asctime` does not link `strftime` or `localtime`, `strftime` does not link `localtime`, `gmtime` links neither `localtime` nor `tzset`, `time` does not link `localtime` or `gmtime`, and none links the stdio functions.
- 8086 instructions only (`scripts/check-8086`).

## Tests

`tests/time` covers: `tzset` with `TZ` unset, `UTC0`, `EST5EDT`, `CET-1`, `NST3:30` and invalid values; `localtime` at 1970, the year 2000, a leap day, the end of a leap year, 2038-01-19 03:14:07 UTC, a negative `time_t`, and either side of both daylight saving transitions; `strftime` with every conversion on several dates, the exact `max` boundary (fits, and one byte short), an empty format, and `%Z` with and without a daylight zone.

`tests/time/mktime` covers `mktime` with `TZ` unset and with `EST5EDT` (expected values computed on the host from the rules above by `tests/time/mkmktime`; `tests/check-generated`, which `make check-gen` and `make test` run, regenerates them and fails, showing the first difference, if the committed tables differ; it needs only Perl, never a consumer's build): ordinary dates, every member out of range in both directions (`tm_sec` 60 and -1, `tm_mon` 12 and -1, `tm_mday` 0, 32 and -365, negative hours and minutes, and each member at 32767 and -32768), leap days, both ends of `time_t`'s range and one second past each (returning -1 and leaving `*tm` alone), 1969-12-31 23:59:59, and, under `EST5EDT`, `tm_isdst` positive, zero and negative in summer and winter, in the skipped hour and in the repeated hour; that `tm_wday` and `tm_yday` are ignored on input and set on output; and that `localtime`'s result is not changed. It also runs with `UTC0`, `CET-1`, `NST3:30` and the largest offsets either way, `WWW24:59:59` and `EEE-24:59:59`, each with and without a daylight zone: at `LONG_MAX` and `LONG_MIN` given as that zone's local time (with `tm_isdst` as `localtime` gives it, and -1), one second beyond each (returning -1 with `*tm` unchanged), and normalisation across day and year boundaries (`tm_sec` 60 and -1, `tm_hour` 24, -1 and 48, `tm_mday` 0 and 366, `tm_mon` 12, `tm_min` -1440). `tests/time/mkonly`, `asconly` and `ctonly` call `mktime`, `asctime` and `ctime` each alone, and their exact members (`tests/time/members`, every model) show that `mktime` links no `localtime`, `gmtime`, `strftime` or stream member, `asctime` no `localtime`, `tzset`, `strftime` or stream member, and `ctime` no `strftime` or stream member. `tests/time/asctime` covers `asctime` on C89's example, 1970-01-01, every weekday and month, one-digit days, and out-of-range members up to `INT_MIN` and `INT_MAX` in every field (the string's exact text and length), and `ctime` with `TZ` unset and with `EST5EDT`.

`tests/time/ticks` covers `clock` against the live timer: `CLOCKS_PER_SEC` and `clock_t`; that each result lies between the times of the BIOS count read just before and just after the call (so the count at startup is at or before the first call, with no fixed limit on how long startup takes); that it never decreases over 20 ticks; and midnight: it sets the DOS time (INT 21h 2Dh) to 23:59:59.50, waits for the BIOS count to wrap, and checks that `clock` counted the wrap and went on increasing across it. Every wait for the count is bounded, so a stopped timer fails the test rather than hanging it. It sets the date and time back afterwards whether or not the checks passed, as `tests/time/clock` does.

`tests/time/clkconv` checks the conversion deterministically, against values computed on the host by `tests/time/mkclock` (Perl's 64-bit integers, not the library's expression): for *T* = 0, 1, 2 and 3 ticks, about 1 and 10 seconds, where *T* × 65,536,000 passes 2³², where the result passes 65,535, *T*'s own word boundaries (32,767, 32,768, 65,535 to 65,537), where *T* × 54,925 passes 2³², one BIOS day and either side of it, several days, the last value before overflow and the one before it, and the first three past it (`(clock_t)-1`, and then still -1 on the next call); then realistic states after 24, 25 and 26 midnight wraps (a count at startup and a count now each between 0 and 1,573,039, the BIOS count itself set for the call and put back before interrupts are enabled): the review's 37,826,000 ticks, the fewest and the most ticks of 25 wraps, the limit's last value, the limit and the first tick past it after 25 wraps, both in mid-day and with a count of 0, and the fewest ticks of 26 wraps, each once with all its wraps counted before the call and once with the last counted by the call; then overflow by midnight wraps alone (the 26th), further wraps after it, and a wrap of the 16-bit day count from 0FFFEh, all of which stay -1. For each, it sets the private state so that exactly *T* ticks have passed, with interrupts disabled from reading the count to `clock`'s return, so that the count cannot move in between. `tests/check-generated` (`make check-gen`) checks that the tables are what `mkclock` prints.

`tests/time/clkflag` checks that `clock` leaves the interrupt flag as it was, called with interrupts enabled and with them disabled, and that it does not change the BIOS midnight flag at 0040:0070h: with interrupts disabled, so that no timer interrupt can touch it, the flag is set to 5Ah and then to 1, `clock` is called, the flag is read back, and the original value is restored before interrupts are enabled and before anything is printed. The startup snapshot (`clockini`) cannot be called from a test; it reads the count with the same instructions as `clock` and writes only its own BSS, which a review of `crt/clockini.asm` confirms.

`tests/time/gmtime` covers `gmtime` at 0, a leap day and the day after it, the last second of a leap year, -1, -86400, the most negative and most positive `long`, and a few other values (expected fields from the host's `gmtime`), run with `TZ` unset and with `EST5EDT`, which must give the same results. It checks that `gmtime` returns the same static object every time and that a call of `localtime` does not change it, nor `gmtime` `localtime`'s.

`tests/time/clock` sets the DOS date and time (INT 21h 2Bh and 2Dh) and calls `time` at each of: 1980-01-01 00:00:00, either side of both daylight saving changes in 2024 (01:59:58 and 03:00:00 on March 10; 00:59:59, 01:30:00 in the repeated hour, and 02:00:00 on November 3), a leap day's last second, 2000-01-01, July 4 2024 at noon, the last representable second, the one after it, and 2099-12-31 23:59:58. It runs with `TZ` unset and with `EST5EDT` (expected values from the host). It checks that `time(&x)` stores what it returns, that `time` called `tzset` (`daylight` is 1 under `EST5EDT` with no call of `tzset` first), and that `localtime` of the result gives the DOS date and time back. It sets each time at .50 seconds, because DOSBox-X reads a time set at .00 back a few hundredths early, and sets the clock back to where it was at the end.
