# Spec: sorting, searching, integer arithmetic, random numbers and abnormal termination

**Header:** `<stdlib.h>`  
**Members:** `qsort`, `bsearch`, `rand`, `srand`, `abort`, `abs`, `labs`, `div`, `ldiv`, `mblen`, `mbtowc`, `wctomb`, `mbstowcs`, `wcstombs`, in each of the small, compact and large libraries (decision 11)  
**Tests:** `tests/stdlib` (run by `tests/run-dos`, in every model)

This is the behavioural spec an implementation is written from (decision 6). It does not describe any existing implementation.

## Sources

- C89 7.10.5.2 (`qsort`), 7.10.5.1 (`bsearch`), 7.10.6 (`abs`, `div`, `labs`, `ldiv`), 7.10.7 and 7.10.8 (multibyte characters and strings), 7.10.2.1 and 7.10.2.2 (`rand`, `srand`) and 7.10.4.1 (`abort`).
- The generator's multiplier and increment, 1664525 and 1013904223: the linear congruential generator modulo 2³² that *Numerical Recipes in C* (2nd ed., section 7.1, "An Even Quicker Generator") gives, after Knuth's *The Art of Computer Programming*, vol. 2, section 3.2.1, whose theorem A says it has the full period 2³².
- gr-dos/perl16's `docs/M3-RUNTIME-AUDIT.md`, section 7.10, on why the high bits are returned.
- The Microsoft C 5.1 run-time library reference, for what `abort` prints and its exit code.
- INT 21h functions 40h (write) and 4Ch (terminate): Ralf Brown's Interrupt List.
- `docs/ABI.md`, "Callbacks", for the comparison function's type.

## `void qsort(void *base, size_t nmemb, size_t size, int (__cdecl *compar)(const void *, const void *))`

Sorts the array of `nmemb` elements of `size` bytes at `base` into ascending order by `compar`, as C89 says. `compar` returns a negative, zero or positive `int` as its first argument is less than, equal to or greater than its second.

- The sort is not stable: the order of elements that compare equal is unspecified.
- `nmemb` of 0 or 1, or `size` of 0, sorts nothing and calls `compar` not at all.
- `compar` is only ever passed pointers to elements of the array, never to a copy, and it may compare an element with itself.
- **Worst case.** At most a constant times *n* log₂ *n* calls of `compar` for every input of *n* elements, sorted, reversed and all-equal arrays included. There is no quadratic worst case.
- **Memory.** No heap, and stack use that does not grow with `nmemb` or `size`: elements are exchanged in place, a byte or word at a time, so any `size` works.
- **A `compar` that is not consistent** (for example one that returns arbitrary results) leaves the array in an unspecified order, but `qsort` still returns after a bounded number of calls, touches only the array, and leaves it a permutation of what it was.
- The array is one object, inside one segment: `base` plus `nmemb * size` does not pass the end of its segment. With far data (compact and large) `base` is a far pointer, and the array need not be in `DGROUP`.

## `void *bsearch(const void *key, const void *base, size_t nmemb, size_t size, int (__cdecl *compar)(const void *, const void *))`

C89 7.10.5.1: searches the array of `nmemb` elements of `size` bytes at `base`, which is in ascending order by `compar`, for an element that compares equal to `*key`, and returns a pointer to it, or a null pointer if there is none.

- `compar` is called with `key` as its first argument and a pointer to an element of the array as its second, as 7.10.5.1 requires, and returns a negative, zero or positive `int` as the key is less than, equal to or greater than the element.
- If several elements compare equal to the key, which one is returned is unspecified.
- `nmemb` of 0 returns a null pointer without calling `compar`.
- At most ⌊log₂ `nmemb`⌋ + 1 calls of `compar`. No heap, constant stack.
- With far data, `base` and the result are far pointers; the array is one object inside one segment, as for `qsort`.

## `int abs(int j)`, `long labs(long j)`

C89 7.10.6.1 and 7.10.6.3: the absolute value. The result for `INT_MIN` and `LONG_MIN`, which have none, is undefined in C89; libc16 returns `INT_MIN` and `LONG_MIN` (two's complement negation). Neither links any member or helper.

## `div_t div(int numer, int denom)`, `ldiv_t ldiv(long numer, long denom)`

C89 7.10.6.2 and 7.10.6.4: the quotient and remainder of `numer / denom` together, in a structure. `<stdlib.h>` defines

    typedef struct { int quot; int rem; } div_t;
    typedef struct { long quot; long rem; } ldiv_t;

The quotient is truncated toward zero and `quot * denom + rem == numer`, so `rem` has the sign of `numer`, in every case. `div(INT_MIN, 1)` is `{INT_MIN, 0}`: the 8086's `idiv` cannot give the quotient -32768 (it raises the divide error, or under DOSBox-X's 8086 gives a wrong result; the 80186 and later can), so `div` returns `numer` itself when `denom` is 1. A zero `denom`, and `INT_MIN` / -1 or `LONG_MIN` / -1, are undefined in C89: they may raise the divide-error trap (INT 0), as `/` does (`docs/spec/arith.md`), and do not corrupt memory.

They return the structure as `wcc` returns every structure from a `__cdecl` function (`docs/ABI.md`, "Structure return values"): through a static object in `DGROUP`, 4 bytes for `div` and 8 for `ldiv`, whose offset is in `AX`. `ldiv` links `__I4D` (`docs/spec/arith.md`); `div` links nothing.

## Multibyte characters

libc16's only locale is `"C"` (`docs/spec/locale.md`), whose multibyte characters are single bytes: every byte from 0 to 255 is a character by itself, and the wide character for it is its value as an `unsigned char`. There are no shift states. `<stdlib.h>` defines `MB_CUR_MAX` as 1 (and `<limits.h>`'s `MB_LEN_MAX` is 1), and `wchar_t` as in `<stddef.h>`, `unsigned short`, under one guard so that either header may come first. Wide characters above 255 have no multibyte character.

- **`int mblen(const char *s, size_t n)`:** with `s` a null pointer, 0 (no state-dependent encodings). Otherwise -1 if `n` is 0, 0 if `*s` is the null character, and 1 otherwise.
- **`int mbtowc(wchar_t *pwc, const char *s, size_t n)`:** with `s` a null pointer, 0. Otherwise -1 if `n` is 0 (and `*pwc` is not changed); else stores `(unsigned char)*s` in `*pwc` if `pwc` is not a null pointer, and returns 0 if it is the null character and 1 otherwise.
- **`int wctomb(char *s, wchar_t wc)`:** with `s` a null pointer, 0. Otherwise -1 if `wc` is above 255 (nothing stored); else stores `wc` in `*s` and returns 1.
- **`size_t mbstowcs(wchar_t *pwcs, const char *s, size_t n)`:** converts the bytes of `s` to wide characters in `pwcs`, at most `n` of them, stopping after the null character, which is stored if there is room but not counted. Returns the number stored, not counting the null. It never fails.
- **`size_t wcstombs(char *s, const wchar_t *pwcs, size_t n)`:** converts the wide characters of `pwcs` to bytes in `s`, at most `n` bytes, stopping after the null wide character, which is stored as a null byte if there is room but not counted. Returns the number of bytes stored, not counting the null; or `(size_t)-1` if it meets a wide character above 255, having stored the bytes before it.

Each is its own member and links nothing.

## `int rand(void)`, `void srand(unsigned seed)`

C89 7.10.2: `rand` returns a pseudo-random `int` from 0 to `RAND_MAX`, which `<stdlib.h>` defines as 32767, and `srand` starts a new sequence; the same seed gives the same sequence. Before any call of `srand` the sequence is that of `srand(1)`.

The generator is a 32-bit linear congruential one, fixed so that sequences are the same in every release and model:

- the state is an `unsigned long`, *x*;
- `srand(seed)` sets *x* to `seed` (zero-extended);
- `rand()` sets *x* to (1664525 *x* + 1013904223) mod 2³² and returns bits 31 to 17 of the new *x*, that is *x* >> 17, from 0 to 32767.

C89's example generator returns bits 30 to 16 of a similar sequence; the low bits of such a generator have short periods (bit *k* has period 2^(*k*+1)), so the highest bits are the ones returned. The period of *x* is 2³² for every seed.

`rand` and `srand` are separate members sharing the state, so a program that never calls `srand` does not link it. Neither links any other member except the compiler's 32-bit multiply (`docs/spec/arith.md`), if they use it.

## `void abort(void)`

Ends the program abnormally (C89 7.10.4.1), as Microsoft C does: writes `abnormal program termination` and `\r\n` to handle 2 (standard error) with INT 21h function 40h, then terminates with INT 21h function 4Ch with exit code 3. It does not return. It runs nothing else first: not the `atexit` functions or the termination table (`docs/spec/startup.md`), which C89 7.10.4.1 does not call; and it does not write the streams' pending output, which is lost (C89 leaves that to the implementation; `docs/spec/stdio.md`, "Termination"), so `tests/stdbuf/bufabrt` checks it is lost. A failure to write the message is ignored.

First, if a `SIGABRT` handler is set, `abort` resets the disposition to `SIG_DFL` and calls it; if it returns, `abort` goes on as above (`docs/spec/signal.md`, "`abort`").

`abort` references no other member (only the communal variable `___libc16_sigabrt`, `docs/spec/signal.md`), and does not need the startup (`docs/spec/startup.md`, "Programs without the startup").

## Constraints

- Both are `__cdecl` (`docs/ABI.md`). 8086 instructions only.
- `qsort` and `bsearch` link no other member: in particular no heap and no 32-bit helper. Neither links the other.
- `abs`, `labs` and `div` link nothing; `ldiv` links `__I4D`. The five multibyte functions link nothing.
- `atexit` is specified with `exit` in `docs/spec/startup.md`, since they share the termination table.

## Tests

`tests/stdlib/qsort` sorts `int`s, 7-byte records and 300-byte records: empty, one, two and 1,000 elements; sorted, reversed, all equal, few distinct values and pseudo-random. It checks that each result is ordered and a permutation of the input, that `compar` sees only pointers to elements, and the number of calls of `compar` against 3 *n* ⌈log₂ *n*⌉. An inconsistent `compar` must return with a permutation. `tests/stdlib/rand` checks `RAND_MAX`, the first values of the sequence with no `srand`, after `srand(1)`, `srand(0)`, `srand(12345)` and `srand(65535)` (computed on the host from the formula above), that `srand` with the same seed repeats them, and that 10,000 values are all from 0 to 32767 and spread over the range (each eighth of it gets 1,000 to 1,500) with both odd and even values.

`tests/stdlib/bsearch` searches arrays of `int`s and 7-byte records of 0, 1, 2, 3 and 1,000 elements for every element and for keys before, between and after them, checking the result; arrays with duplicate keys, all equal (2, 3 and 1,000 elements) and in groups of 2, 3, 7 and 333 (the last group short), where the result must be some matching element of the array, not necessarily the first or last, and misses between the groups give a null pointer; that `compar` always gets the key first and an element of the array second, and the number of calls against ⌊log₂ *n*⌋ + 1. `tests/stdlib/div` checks `abs` and `labs` at 0, ±1 and the extremes (`INT_MIN` and `LONG_MIN` returned as they are), and `div` and `ldiv` for every sign combination, numerators smaller than denominators, the extremes, and `quot * denom + rem == numer`, with the results of two calls held at once to check that the caller copies each.

`tests/stdlib/mbchar` checks the five multibyte functions on every byte from 1 to 255 and the null character, `n` of 0 and 1, null pointers, wide characters 255, 256 and 65535, and each string function with `n` smaller than, equal to and larger than the string, checking what is stored past the count; `wcstombs` with `n` of 0, an empty wide string, an invalid wide character just past `n` (not reached) and first (`(size_t)-1`, nothing stored), each against sentinel bytes; `mbtowc(NULL, "", 1)`, `mblen(NULL, 0)` and `mbtowc(NULL, NULL, 0)`, which are 0; and `MB_CUR_MAX`, `sizeof (wchar_t)` and that `<stdlib.h>` and `<stddef.h>` declare the same `wchar_t` in either order. It is built twice, without `-j` (`mbchar`) and with it (`mbcharj`, plain `char` signed, so bytes 0x80 to 0xFF are negative `char`s that must still convert to wide characters 0x80 to 0xFF and back), in every model, each linking the same members. `tests/check-abi` checks in every model that `wchar_t` is exactly `unsigned short` (pointers to the two are compatible; `unsigned int`, of the same size, is not), from `<stddef.h>` then `<stdlib.h>`, the reverse, each alone and each included twice.

`tests/stdlib/abort` registers an `atexit` function, makes handle 2 a file, calls `abort`, and checks its exit code and that the function did not run; `abortchk` then checks the file's contents. The `atexit` tests are listed in `docs/spec/startup.md`.
