# libc16 — C90 coverage audit

**Issue:** gr-dos/libc16#48, the first task of the 1.00 tracking issue #47
**Audited:** libc16 0.21 (`a67fab7`), libkitchen16 0.02, Open Watcom `2026-10-01-Build`, 2026-12-04; libkitchen16's rows reconciled with its release 0.04 (2026-12-12, #83)
**Matrix version:** 1.00, for libc16 1.00 (#89), reconciled 2026-12-13 against the release candidate: every function and function-like macro marked **Done** is declared in `include/`, and every function among them is defined in each of `LIBC16.LIB`, `LIBC16C.LIB` and `LIBC16L.LIB`; none marked **K** or **Unsupported** is declared by libc16's headers without the opt-in or defined in any of its libraries; and each **Done** function is named in a spec and called by a test. The counts in §2 are those of the candidate. This matrix ships in the release's `docs/`.
**Status:** reviewed. The maintainer's decisions (§10) and review findings F1–F5 (PR #49) are incorporated. This is a scope and evidence audit. It does not claim that libc16 conforms to C90 as a hosted implementation, and it implements nothing.

## 1. Reference and method

**Reference.** ISO/IEC 9899:1990, clause 7 (Library), which is the same text as ANSI X3.159-1989, section 4; ANSI's 4.*n* is ISO's 7.*n*. Clause numbers below are ISO's. libc16's specs cite them as "C89 7.*n*", meaning the same clauses. Clause 4 lists the headers that a freestanding implementation must provide: `<float.h>`, `<limits.h>`, `<stdarg.h>` and `<stddef.h>`. This document cites clauses and does not reproduce the standard's text. Later editions are cited only where they are the source of an addition (C99 is ISO/IEC 9899:1999).

**Evidence.** Each row below rests on what was checked, never on the README:

| Code | Meaning |
|---|---|
| H | declared in a public header in `include/` (read for 0.21) |
| L | defined by a member of `LIBC16.LIB` (`wlib -l` of a fresh `make lib`). Every function that a header declares is in the library, and every public library symbol is declared, apart from the startup's `_cstart_` |
| S | specified in `docs/spec/*.md` |
| T | exercised by a test program under `tests/`, which `tests/run-dos` runs in all three models |
| X | compiler experiment for this audit: `wcc` with the consumer flags (`docs/ABI.md`, "Consumer build"), then `wdis`, or a `wlink` with `nodefaultlibs` |

All sizes are bytes of code, plus static data where it is shown, for one member. They come from `wdis` of the 0.21 objects (`build/s/obj` and `build/l/obj`). Sizes for things that do not exist yet are marked **estimate**. libkitchen16 figures come from its `docs/DESIGN.md` §8 (`make size`), which counts the whole program delta, libc16 members included.

**Status vocabulary.**

| Status | Meaning |
|---|---|
| **Done** | declared, linked, specified and tested with C90 semantics |
| **Partial** | provided, but with a documented gap or deviation from C90 |
| **Missing** | not provided; a core candidate |
| **K** | provided by the optional library (libkitchen16), not libc16 |
| **K-planned** | belongs in the optional library and is not there yet |
| **Unsupported** | deliberately not provided; reason given |

**Naming.** Issue #47 calls the optional library `libkitchensink16`. The optional library already exists as **`gr-dos/libkitchen16`** (releases 0.01 and 0.02, 2026-11-18, then 0.03 and 0.04, 2026-12-12; libraries `LIBK16*.LIB`, headers `<math.h>` and `<kitchen16.h>`, and since 0.04 the parts `<kitchen16/stdio.h>`, `<kitchen16/stdlib.h>` and `<kitchen16/time.h>`, which `<kitchen16.h>` includes). It is the library #47 means (Q1, decided).

## 2. Summary

| Header | Clause | Status | Gaps |
|---|---|---|---|
| `<assert.h>` | 7.2 | **Done** | none (since #51) |
| `<ctype.h>` | 7.3 | **Done** | none (functions only, no macros; C locale) |
| `<errno.h>` | 7.1.4 | **Done** | none |
| `<float.h>` | 5.2.4.2.2 | **Done** | none (since #51; macros only, decision Q2) |
| `<limits.h>` | 5.2.4.2.1 | **Done** | `CHAR_MIN` and `CHAR_MAX` follow `-j` since #50 (§3.5, §5.1) |
| `<locale.h>` | 7.4 | **Done** | none: the C locale only (#58) |
| `<math.h>` | 7.5 | **K** | all of 7.5 is in libkitchen16 (since 0.01); none in libc16 |
| `<setjmp.h>` | 7.6 | **Done** | none |
| `<signal.h>` | 7.7 | **Done** | only `SIGINT` (Ctrl-C) and `SIGABRT` (`abort`) arrive other than through `raise`, which C90 allows |
| `<stdarg.h>` | 7.8 | **Done** | none (consumer-convention test since #52) |
| `<stddef.h>` | 7.1.6 | **Done** | none (type sizes checked since #50) |
| `<stdio.h>` | 7.9 | **Partial** | of 41 functions, 31 in libc16 (`puts`, `getchar`, `rewind` and `perror` since #53, `fgetpos` and `fsetpos` since #57, `freopen` since #60, `tmpfile` and `tmpnam` since #61), 9 in libkitchen16 (formatted output, and since 0.04 the `scanf` family), none missing, and `gets` unsupported (Q5) |
| `<stdlib.h>` | 7.10 | **Partial** | of 28 functions, 26 in libc16 (`abs`, `labs`, `div`, `ldiv`, `atol` and `bsearch` since #54, the five multibyte functions since #58), and 2 (`atof`, `strtod`) in libkitchen16: none missing |
| `<string.h>` | 7.11 | **Done** | none (`strspn`, `strtok`, `strcoll` and `strxfrm` since #55) |
| `<time.h>` | 7.12 | **Partial** | `difftime` in libkitchen16 (since 0.04): none missing |

C90 has 146 library functions and function-like macros (counting `assert`, the three `va_` macros and `offsetof`, but not `errno` or the macro forms of `getc`, `putc` and so on). libc16 0.21 provides 80. libkitchen16 provides 30 more: the 22 in `<math.h>`, 6 in `<stdio.h>` (`printf`, `fprintf`, `sprintf` and their `v` forms; it also has C99's `snprintf` and `vsnprintf`), and `atof` and `strtod`. 36 are in neither library: 31 core candidates; `gets`, deliberately unsupported (Q5); and `difftime` and the three `scanf` functions, which belong in libkitchen16. Three whole headers were missing from libc16 0.21: `<assert.h>`, `<float.h>` and `<locale.h>`. #51 added `<assert.h>` (`assert` makes 81 provided, 30 core candidates left) and `<float.h>`; #53 added `puts`, `getchar`, `rewind` and `perror` (85 provided, 26 left); #54 `abs`, `labs`, `div`, `ldiv`, `atol` and `bsearch` (91, 20 left); #55 `strspn`, `strtok`, `strcoll` and `strxfrm` (95, 16 left); #56 `mktime`, `asctime` and `ctime` (98, 13 left); #57 `fgetpos` and `fsetpos` (100, 11 left); #58 `setlocale`, `localeconv` and the five multibyte functions (107, 4 left); #59 `clock` (108, 3 left); #60 `freopen` (109, 2 left); #61 `tmpnam` and `tmpfile` (111, none left). `<math.h>` is provided only by libkitchen16. libkitchen16 0.04 added `difftime`, `fscanf`, `scanf` and `sscanf` (34 in libkitchen16), so of the 146 only `gets` (Q5) is in neither library. **libc16 1.00:** 111 in libc16, 34 in libkitchen16 (0.04), `gets` unsupported, none missing.

**What "K" verifies.** A **K** row means the function is implemented, specified and tested in a released libkitchen16 (0.04 for `difftime`, the `scanf` family, `%n` and `%p`), built against a released libc16 (0.07). libc16's `LIBC16_KITCHEN16` opt-in (#62), first released in 1.00, is tested two ways: `tests/check-abi`, part of `make test`, with stub parts; and the optional `make check-k16` (`docs/CONSUMERS.md`; #83, PR #82 F1), which fetches the pinned, checksum-verified libkitchen16 0.04, and builds and runs programs with its real headers and libraries and the libc16 being built, in all three models. A **K** row is not re-tested by `make test`.

## 3. Inventory by header

Evidence columns use the codes from §1. The "Notes / model" column records DOS and Watcom limits and differences between the small, compact and large models. Where nothing is said, the behaviour is the same in all three models and tested in all three.

### 3.1 `<assert.h>` (7.2): Done (#51)

| Interface | Status | Evidence | Notes |
|---|---|---|---|
| `assert(expr)` | Done | H L S T (`tests/assert`, `docs/spec/assert.md`) | No include guard around `assert`: each inclusion defines it again from the current `NDEBUG` (7.2). A failure calls the member `assert` (`__libc16_assert`), which writes Microsoft C's `Assertion failed: EXPR, file FILE, line N` to handle 2 with INT 21h 40h and calls `abort`. It links only `abort`, no stream member. 131 bytes plus 38 of data (small), 155 (compact), 157 (large). Linked only when `assert` is used without `NDEBUG` (`tests/assert/assertnd`). Lines above 65535 are reported modulo 65536: `wcc`'s `__LINE__` is an `int` (`docs/spec/assert.md`). |
| `NDEBUG` | Done | H T | supplied by the user |

### 3.2 `<ctype.h>` (7.3): Done

| Interface | Status | Evidence | Notes |
|---|---|---|---|
| `isalnum` `isalpha` `iscntrl` `isdigit` `isgraph` `islower` `isprint` `ispunct` `isspace` `isupper` `isxdigit` | Done | H L S T (`tests/ctype`, every value from `EOF` to 255) | C locale; bytes 80h–FFh are in no class. Functions only, by design (`docs/spec/ctype.md`: no 256-byte table), 19–47 bytes each. C90 allows function-only. The cost is a call per character in hot loops; if measurements ever justify macros, a table is the trade. |
| `tolower` `toupper` | Done | H L S T | 27 bytes each |

### 3.3 `<errno.h>` (7.1.4): Done

| Interface | Status | Evidence | Notes |
|---|---|---|---|
| `errno` | Done | H L S T | `extern int`, which 7.1.4 allows as an identifier with external linkage. Zero at startup (BSS). |
| `EDOM` `ERANGE` | Done | H T (`strtol` sets `ERANGE`) | 33 and 34, Microsoft C's values. libc16 never sets `EDOM`; libkitchen16's `<math.h>` does. |
| other `E*` | extension | H S | Microsoft C's set; `E` plus a digit or capital is reserved by 7.13.1, so these are allowed |

### 3.4 `<float.h>` (5.2.4.2.2): Done (#51)

| Interface | Status | Evidence | Notes |
|---|---|---|---|
| `FLT_RADIX` `FLT_ROUNDS` | Done | H S T (`tests/float`, `docs/spec/float.md`) | 2 and 1 (to nearest) |
| `FLT_`/`DBL_`/`LDBL_` `MANT_DIG` `DIG` `MIN_EXP` `MIN_10_EXP` `MAX_EXP` `MAX_10_EXP` `MAX` `EPSILON` `MIN` | Done | H S T X | `tests/float` checks each floating constant's bits without FP arithmetic. wcc's `float` is IEEE binary32 and `double` and `long double` are binary64 (X: `sizeof (long double) == 8`). libkitchen16's `-fpc` helpers implement binary64 with round-to-nearest (its `docs/spec/fpc.md`). |

This header is pure macros, with no code, no data and no link cost. It is one of the four headers that even a freestanding implementation must provide. Without it, `#include <float.h>` fails for every consumer, because `-x` hides Open Watcom's copy. **Decided (Q2):** libc16 ships it. It describes the compiler, costs nothing at run time, and does not imply that the core provides floating-point arithmetic, which still needs libkitchen16 and `-fpc` (§5.2). Its constants are a contract that libkitchen16 must also meet.

### 3.5 `<limits.h>` (5.2.4.2.1): Done (defect fixed, #50)

| Interface | Status | Evidence | Notes |
|---|---|---|---|
| `CHAR_BIT` `SCHAR_MIN` `SCHAR_MAX` `UCHAR_MAX` `MB_LEN_MAX` `SHRT_*` `USHRT_MAX` `INT_*` `UINT_MAX` `LONG_*` `ULONG_MAX` | Done | H T (`tests/abi/limits.c`) | Values are right for wcc in every model. `MB_LEN_MAX` is 1, consistent with a single-byte C locale. |
| `CHAR_MIN` `CHAR_MAX` | Done | H T X (`tests/abi/limits.c`, with and without `-j`) | Until #50 the header hard-coded `SCHAR_MIN` and `SCHAR_MAX` ("plain char is signed"). wcc's plain `char` is **unsigned** unless the program compiles with `-j` (X: `(char)-1 < 0` is a constant 0 without `-j`; with `-j`, wcc defines `__CHAR_SIGNED__`), so with the documented consumer flags the values were wrong. The header now selects them with `#ifdef __CHAR_SIGNED__`: 0 and 255 by default, -128 and 127 with `-j` (GR-DOS). `tests/check-abi` compiles the check with and without `-j` in every model. Nothing in `crt/` uses these macros, so no member changed. |
| `LLONG_*` `ULLONG_MAX` | extension | H | C99. Kept separate (§6). |

### 3.6 `<locale.h>` (7.4): Done (#58)

| Interface | Status | Evidence | Notes |
|---|---|---|---|
| `struct lconv`, `LC_ALL` `LC_COLLATE` `LC_CTYPE` `LC_MONETARY` `LC_NUMERIC` `LC_TIME`, `NULL` | Done | H S T (`docs/spec/locale.md`, `tests/locale`) | C89's members in C89's order; Microsoft C's `LC_` values, 0 to 5 (#58) |
| `setlocale` | Done | H L S T (`tests/locale/lconv`) | C locale only: `"C"`, `""` and a null pointer give `"C"`; anything else, or an invalid category, a null pointer (#58): 41, 54 and 54 bytes (small, compact, large) plus 2 of data. |
| `localeconv` | Done | H L S T (`tests/locale/lconv`, built with and without `-j`, in every model) | Two members (F2): `localeconv`, whose `char` members hold 255, and `__libc16_localeconv_s`, holding 127, which `<locale.h>` calls through a macro when `__CHAR_SIGNED__` is defined; a program links only the one its flags select (`tests/locale/members`) (#58): 4, 6 and 6 bytes of code and 31, 51 and 51 of data each. |

**`localeconv` and `char` signedness (F2).** The library is built once per model, without `-j`. A consumer may be built either way (GR-DOS uses `-j`; the others do not). So the `CHAR_MAX` stored in the `char` members must be chosen at the consumer's compile time, not the library's. The proposed design, to be settled in the ticket before the spec:

- Two members, each with its own static `struct lconv`: one whose `char` members hold 255, and one whose `char` members hold 127. `<locale.h>` maps `localeconv` to one of them by `__CHAR_SIGNED__`, for example `#define localeconv __libc16_localeconv_s` under `-j`. One library build serves both kinds of consumer, and a program links only the member its own flags select.
- Alternatives to rule out or prefer, with reasons recorded: a function that takes the consumer's `CHAR_MAX` as a hidden argument through a macro; or a single structure whose `char` members are stored as 127, which is wrong for unsigned consumers. The two-member design is the only one found so far that is right for both.
- Tests: a program built with and without `-j`, in every model, checks every `char` member against its own `CHAR_MAX`, and checks the link map for the expected member.
- No other library interface was found to depend on plain `char`'s signedness: the `<ctype.h>` functions take `int`, and the string functions compare as `unsigned char`. The ticket should repeat that check over the headers.

Every library function already behaves as in the C locale (`docs/spec/ctype.md`, `format.md`, `time.md`), so C-locale-only `<locale.h>` declares what is already true. Full locales (code pages, NLS country information from INT 21h 38h, collation) are **K-planned** or unsupported (§8.3).

### 3.7 `<math.h>` (7.5): K

| Interface | Status | Evidence | Notes |
|---|---|---|---|
| `HUGE_VAL` | K | libkitchen16 `include/math.h` | An `extern const double`, not a constant expression; 7.5 requires only a `double` expression |
| `acos` `asin` `atan` `atan2` `cos` `sin` `tan` `cosh` `sinh` `tanh` `exp` `frexp` `ldexp` `log` `log10` `modf` `pow` `sqrt` `ceil` `fabs` `floor` `fmod` | K | libkitchen16 H, S (`docs/spec/math.md`) | All 22 functions. They need `-fpc` (§5.2). Measured: `sqrt` adds 1,432 bytes to a small-model program and `pow` 11,480, most of it the shared `fpc` core and kernels. |

The borderline cases are `fabs`, `frexp`, `ldexp`, `modf`, `floor` and `ceil`, which are bit operations on a `double` and need no FP arithmetic. They are cheap on their own, but each returns a `double`, so a caller is already a `-fpc` program that links libkitchen16's helpers. Moving them to libc16 saves nothing and splits `<math.h>`. **Recommendation:** leave all of `<math.h>` in libkitchen16 (§8).

### 3.8 `<setjmp.h>` (7.6): Done

| Interface | Status | Evidence | Notes |
|---|---|---|---|
| `jmp_buf` | Done | H S | 8 words in every model (`docs/ABI.md`, "setjmp and longjmp") |
| `setjmp` | Done | H L S T (`tests/setjmp`, `tests/signal`) | A function, which 7.6 allows; 43 bytes small, 42 large |
| `longjmp` | Done | H L S T | `longjmp(env, 0)` returns 1 (tested). Jumping out of a signal handler is tested (`tests/signal`). |

### 3.9 `<signal.h>` (7.7): Done

| Interface | Status | Evidence | Notes |
|---|---|---|---|
| `sig_atomic_t` `SIG_DFL` `SIG_ERR` `SIG_IGN` | Done | H S T | |
| `SIGABRT` `SIGFPE` `SIGILL` `SIGINT` `SIGSEGV` `SIGTERM` | Done | H S T | Microsoft C's numbers. Only `SIGINT` (from INT 23h, Ctrl-C) and `SIGABRT` (from `abort`) are delivered without `raise`, which 7.7 allows. An integer divide by zero raises the 8086's INT 0, which goes to DOS, not `SIGFPE`; that operation is undefined in C. |
| `signal` `raise` | Done | H L S T (`tests/signal`) | Handlers are `__cdecl` (decision 2) |

### 3.10 `<stdarg.h>` (7.8): Done

| Interface | Status | Evidence | Notes |
|---|---|---|---|
| `va_list` | Done | H S X (`docs/ABI.md`, "Variadic functions") | `char *`: near in small, far in compact and large. This is a **cross-library ABI**: libkitchen16's `v*printf` take it (§8.4; `docs/ABI.md`, "Cross-library ABI", since #52). |
| `va_start` `va_arg` `va_end` | Done | H S T X (`docs/ABI.md`, "Variadic functions"; `tests/stdarg/varargs`); used by `crt/open.c` | X (`-ms`, `-ml`): a default-convention variadic function receives all of its arguments on the stack, named ones included, so `&last` works. Arguments take 2-byte slots, and a `double` takes 8 (libkitchen16 `docs/ABI.md`). `tests/stdarg/varargs` (#52) checks this in every model with integer, pointer and structure arguments, in default-convention and `__cdecl` functions. |

### 3.11 `<stddef.h>` (7.1.6): Done

| Interface | Status | Evidence | Notes |
|---|---|---|---|
| `NULL` | Done | H S (`docs/ABI.md`, "Memory models") | `((void *)0)`, near or far as the model makes `void *` |
| `offsetof` | Done | H S T (`tests/abi/limits.c`, `tests/dos/dos.c`) | |
| `size_t` | Done | H S T | `unsigned` (16 bits) in every model; no object is larger than 64 KiB (`docs/ABI.md`) |
| `ptrdiff_t` | Done | H S T | `int`. With far data, the difference of two pointers into one object larger than 32 KiB does not fit; 7.6.2 makes that undefined, as in Microsoft C. |
| `wchar_t` | Done | H S T X | `unsigned short`, the same type as wcc's `L'x'` (X) |

### 3.12 `<stdio.h>` (7.9): Partial

Types and macros:

| Interface | Status | Evidence | Notes |
|---|---|---|---|
| `FILE` `size_t` `NULL` `EOF` `SEEK_*` `stdin` `stdout` `stderr` | Done | H S T | |
| `_IOFBF` `_IOLBF` `_IONBF` `BUFSIZ` | Done | H S T | `BUFSIZ` 512 (7.9.1 requires at least 256) |
| `FOPEN_MAX` | Done | H S | 8, with the standard streams; 7.9.3 requires at least 8 |
| `FILENAME_MAX` | Done | H | 80, the same as `_MAX_PATH` |
| `fpos_t` | Done | H S T | `long`, `ftell`'s position, which counts file bytes in text mode too (#57) |
| `L_tmpnam` `TMP_MAX` | Done | H T | 13 and 32767, as Microsoft C (#61) |

Functions:

| Function | Status | Evidence | Notes |
|---|---|---|---|
| `remove` `rename` | Done | H L S T (`tests/files/rename`) | also in `<io.h>`; 94 and 284 bytes |
| `tmpfile` | Done | H L S T (`tests/stdio/tmpfile`, `tmpfail`, `tmpexit` and `tmpexkid`) | **F3 done (#61):** created with the next free name and `O_CREAT \| O_EXCL` on every DOS version (no INT 21h 5Ah), `wb+` in the stream table; removed, by the absolute path recorded at creation (review F1: a change of current directory or drive neither leaves it behind nor removes another file), by `fclose` and `freopen` through a pointer only `tmpfile` sets (`tmphook`), and at termination by a routine in `tmpexit`, which also holds the paths by slot, linked only by `tmpfile`. 271, 322 and 342 bytes (small, compact, large; 275, 356 and 376 since #83, whose hook compares the stream with each slot instead of subtracting pointers, PR #81 F2; 296, 378 and 397 with at most `TMP_MAX` tries, F4; 306, 366 and 385 since #87 F2, which indexes each slot's path in its own row instead of stepping one pointer across the rows), and `getcwd` (107, 124 and 126); `tmpexit` 4, 6 and 8 (14, 16 and 24 since #83, which runs the `atexit` functions first, PR #81 F5, with `aerun`, 2 or 4 bytes of BSS, that `atexit` also links and sets, 6, 6 and 12 bytes more) plus 400 of BSS (`FILENAME_MAX` for each of 5 slots) and a termination entry. **Common overhead:** `fclose` grew by 13, 17 and 26 bytes (69 to 82, 83 to 100, 85 to 111) and `freopen` by 14, 20 and 26, plus `tmphook`'s pointer, 2 bytes (4 in the large model), in every program that calls either; the members files show they link nothing else of it. |
| `tmpnam` | Done | H L S T (`tests/stdio/tmpnam`, `tmpfail`) | `TMPnnnnn.$$$` in the current directory, skipping existing files and directories; `TMP` and `TEMP` not used (#61). A DOS error other than "not found" fails at once (#83, PR #81 F4). 185, 225 and 227 bytes plus 15 of data (195, 235 and 239 since #83), with the name generation `tmpfile` shares: over the 100–200 estimate with far data. **Alone** (`tests/stdio/tnonly`, #83, PR #81 F7) it links only `tmpnam`, `doserr` (47, 52 and 52 bytes plus a 19-byte table, since F4; most programs that touch a file link it anyway) and `errno` (4 bytes of BSS): 242, 287 and 291 bytes of code and 38 of data, 280, 325 and 329 in all; no `tmpfile`, `tmpexit`, `aerun`, stream table, `open` or `fclose`. |
| `fclose` `fflush` `fopen` `setbuf` `setvbuf` | Done | H L S T (`tests/stdio`, `tests/stdbuf`) | Every stream starts unbuffered, `stdout` included, which 7.9.3 allows; `setvbuf` may be called at any time (an extension) |
| `freopen` | Done | H L S T (`tests/stdio/freopen`) | Reopens in place, any stream including the standard ones, which keep handles 0, 1 and 2 (since #83, PR #80 F1, also when a lower handle is free: the new handle is moved back with `dup2`, unless another file has taken it; since #87 F3 also after a reopen on another handle, once their own is free); a null `path`, a bad mode, or a read mode on a stream without an input buffer (`stdout`, `stderr`, a stream with a `setvbuf` buffer) fail with `EINVAL` and change nothing; otherwise the old file is flushed and closed, failures ignored, and a failed open leaves the stream closed (#60). 140, 191 and 200 bytes (small, compact, large); with the tmpfile hook (#61) 154, 211 and 226, and since #83 225, 285 and 304 plus `dup2` (94, 98 and 100), which a program that restores a redirection with `dup2` links anyway; since #87 F3, which knows a standard stream by its `FILE` rather than its last handle, 234, 297 and 318 plus `stdhome` (35, 43 and 43 bytes and 1 of data), whose weak references to `stdin`, `stdout` and `stderr` link none of them; it shares `fopen`'s mode parsing, now the member `fmode` (112, 122 and 122), so `fopen` went from 155, 181 and 185 bytes to 69, 97 and 103 plus `fmode`, 26 to 40 bytes more in all. |
| `fprintf` `printf` `sprintf` `vfprintf` `vprintf` `vsprintf` | K | libkitchen16 `<kitchen16/stdio.h>`, S (`fmt.md`, `fmtio.md`) | Declared in `<kitchen16/stdio.h>` (and through `<kitchen16.h>`); `<stdio.h>` includes it with `LIBC16_KITCHEN16` (§8.4, Q3; #62). `%n` and `%p`, which C90 requires, are supported since 0.04 (Q4, ticket K2): `%p` is `OOOO` with near data and `SSSS:OOOO` with far. |
| `fscanf` `scanf` `sscanf` | K | libkitchen16 `<kitchen16/stdio.h>`, S (`scan.md`) | Since 0.04, with the C99 `v` forms. An integer-only `sscanf` links the same engine as `%lf` (4,956 bytes and 752 of DGROUP small, libkitchen16 DESIGN §8) and no `fpc` helper. |
| `fgetc` `fgets` `fputc` `fputs` `getc` `putc` `putchar` `ungetc` | Done | H L S T | `getc`, `putc` and `putchar` are both functions and macros |
| `getchar` | Done | H L S T (`tests/stdio/putsget`) | A macro over `fgetc(stdin)` plus a function member (#53): 11, 14 and 16 bytes (small, compact, large). |
| `gets` | **Unsupported** | S T (`docs/spec/stdio.md`; `tests/check-abi`: not declared) | **Decided (Q5):** deliberately excluded. Its interface cannot express the destination's capacity, so no call is safe (C11 removed it). Not a 1.00 gap; `fgets` is the replacement. |
| `puts` | Done | H L S T (`tests/stdio/putsget`) | `fputs` and `fputc('\n')` to `stdout`, so through its buffer if it has one (#53): 49, 58 and 62 bytes. |
| `fread` `fwrite` | Done | H L S T | |
| `fgetpos` `fsetpos` | Done | H L S T (`tests/stdio/fpos`) | `ftell` and `fseek(SEEK_SET)` (#57): `fgetpos` 42, 50 and 52 bytes (small, compact, large), `fsetpos` 25, 33 and 35. |
| `fseek` `ftell` | Done | H L S T (`tests/stdio/seek`) | |
| `rewind` | Done | H L S T (`tests/stdio/rewind`) | `fseek(fp, 0L, SEEK_SET)`, then clears the error indicator even if the seek fails (#53): 26, 34 and 36 bytes; links `fseek` and `ftell`. |
| `clearerr` `feof` `ferror` | Done | H L S T | functions and macros |
| `perror` | Done | H L S T (`tests/stdio/perror`) | Writes through `stderr` with `fputs`, not straight to handle 2, so it follows `stderr`'s pending buffered output and its redirection (#53): 83, 112 and 122 bytes plus 5 of data; links `fputs`, `stderr` and `strerror` (37 bytes plus 274 of message data). |

### 3.13 `<stdlib.h>` (7.10): Partial

Types and macros:

| Interface | Status | Evidence | Notes |
|---|---|---|---|
| `size_t` `NULL` `EXIT_FAILURE` `EXIT_SUCCESS` `RAND_MAX` | Done | H | `RAND_MAX` 32767 |
| `div_t` `ldiv_t` | Done | H T | with `div` and `ldiv` (#54) |
| `wchar_t` | Done | H T | `unsigned short`, under the guard `_LIBC16_WCHAR_T` shared with `<stddef.h>` (#58) |
| `MB_CUR_MAX` | Done | H T | 1 (#58) |

Functions:

| Function | Status | Evidence | Notes |
|---|---|---|---|
| `atof` `strtod` | K | libkitchen16 `<kitchen16/stdlib.h>`, S (`conv.md`) | Declared in `<kitchen16/stdlib.h>` (and through `<kitchen16.h>`); `<stdlib.h>` includes it with `LIBC16_KITCHEN16` (§8.4; #62). Correctly rounded. `strtod` adds 2,364 bytes and 704 of DGROUP to a small-model program. |
| `atoi` | Done | H L S T (`tests/format/atoi`) | |
| `atol` | Done | H L S T (`tests/format/atol`) | Reads the number itself, as `atoi` does, so it links neither `strtol` nor a helper; `errno` unchanged (#54): 128, 121 and 121 bytes (small, compact, large). |
| `strtol` `strtoul` | Done | H L S T | C locale |
| `rand` `srand` | Done | H L S T | fixed LCG, the same sequence in every model |
| `calloc` `free` `malloc` `realloc` | Done | H L S T (`tests/heap`, `heapperf`) | Small model: the heap is in DGROUP. Compact and large: a far heap across segments, at most 65,530 bytes per block. `calloc` checks for overflow (tested). |
| `abort` `atexit` `exit` | Done | H L S T (`tests/stdlib`, `tests/startup`) | `atexit` takes at least 32 functions (`atexit32`); `exit` writes pending stream output; `abort` raises `SIGABRT` and does not flush (7.10.4.1 allows that) |
| `getenv` `system` | Done | H L S T (`tests/process`) | `system(NULL)` reports whether `COMSPEC` exists |
| `bsearch` | Done | H L S T (`tests/stdlib/bsearch`) | `__cdecl` callback with the key first; at most ⌊log₂ *n*⌋ + 1 calls (#54): 81, 96 and 100 bytes. |
| `qsort` | Done | H L S T | not stable; guaranteed *n* log *n* |
| `abs` `labs` | Done | H L S T (`tests/stdlib/div`) | 14 and 27 bytes in every model (#54) |
| `div` `ldiv` | Done | H L S T (`tests/stdlib/div`) | They return structures through a static object in `DGROUP` (`CONST`), as every `__cdecl` structure return does (Q6: `docs/ABI.md`, "Structure return values"). `div` returns `INT_MIN / 1` without `idiv`, which cannot give -32768 on the 8086 (#54): `div` 49, 51 and 51 bytes plus 4 of data; `ldiv` 71, 73 and 77 plus 8, and links `__I4D`. |
| `mblen` `mbtowc` `wctomb` `mbstowcs` `wcstombs` | Done | H L S T (`tests/stdlib/mbchar`) | C locale, one byte per character, no shift states; a wide character above 255 has no multibyte form (#58): 36 to 58 bytes each in the small model, 45 to 79 with far data. |

### 3.14 `<string.h>` (7.11): Done (#55)

| Function | Status | Evidence | Notes |
|---|---|---|---|
| `memcpy` `memmove` `memset` | Done | H L S T (`tests/string/copy`, `memperf`) | word at a time, in assembly |
| `memchr` `memcmp` | Done | H L S T | |
| `strcat` `strchr` `strcmp` `strcpy` `strcspn` `strerror` `strlen` `strncat` `strncmp` `strncpy` `strpbrk` `strrchr` `strstr` | Done | H L S T (`tests/string`) | `strerror` has a fixed table of 14 messages (274 bytes of data) |
| `strspn` | Done | H L S T (`tests/string/tokens`) | 39, 43 and 43 bytes (small, compact, large; #55); 39, 44 and 44 since #83, which subtracts offsets rather than pointers past 32767 (PR #75 F4) |
| `strtok` | Done | H L S T (`tests/string/tokens`) | One static pointer, 2 bytes of `_BSS` (4 with far data); not reentrant (#55): 120, 179 and 179 bytes, more than the estimate because each byte is tested against `delim` without linking `strspn` or `strcspn`. |
| `strcoll` | Done | H L S T (`tests/string/coll`) | Calls `strcmp` (#55): 17, 25 and 27 bytes. |
| `strxfrm` | Done | H L S T (`tests/string/coll`) | The identity copy, at most `n` bytes, returning `strlen(src)` (#55): 49, 63 and 63 bytes; 46, 55 and 55 since #83 (PR #75 F2). |

### 3.15 `<time.h>` (7.12): Partial

| Interface | Status | Evidence | Notes |
|---|---|---|---|
| `NULL` `size_t` `time_t` `struct tm` | Done | H S | `time_t` is `long` seconds since 1970 UTC, which covers 1901–2038. DOS dates run from 1980 to 2107, and `time` returns -1 after 2038-01-19 (`docs/spec/time.md`). |
| `clock_t` `CLOCKS_PER_SEC` | Done | H T | `long` and 1000 (#59) |
| `clock` | Done | H L S T (`tests/time/ticks`) | **Decided (Q7), designed (F4) and done (#59):** elapsed milliseconds since start from the BIOS tick count, not processor time; read with interrupts off, never through INT 1Ah 00h; a midnight wrap is counted when the count goes down, so consecutive observations (startup to the first call, then call to call) must be strictly less than one BIOS day apart, and a missed wrap leaves the result a whole BIOS day short; ⌊*T* × 65,536,000 / 1,193,182⌋ in 64 bits; `(clock_t)-1` after 24.86 days, permanently (since #83), judged by the ticks even after 25 midnight wraps (#87 F1); child processes included. 133, 137 and 143 bytes (small, compact, large), 150, 155 and 161 since the overflow was made permanent (#83, PR #79 F1), plus `clockini` (43 bytes and 10 of BSS, with its init-table entry), linked only by `clock`, and the 64-bit multiply and divide helpers. |
| `difftime` | K | libkitchen16 `<kitchen16/time.h>`, S (`time.md`) | Since 0.04, exact for every pair; 232/248/264 bytes. It returns `double`, so it needs `-fpc`; libc16 must not depend on libkitchen16, so it belongs there (§8). `<time.h>` includes the part with `LIBC16_KITCHEN16` (#62). |
| `mktime` | Done | H L S T (`tests/time/mktime`, under `TZ` unset and `EST5EDT`) | Normalises every member without overflow (the local time is kept as days and seconds), honours `tm_isdst`, returns -1 leaving `*tm` alone outside `time_t`'s range, and fills `*tm` itself rather than through `localtime` (#56): 705, 742 and 776 bytes (small, compact, large), more than the estimate, mostly 32-bit arithmetic; links `timecal`, `tzset` and the 32-bit helpers. |
| `time` `gmtime` `localtime` | Done | H L S T (`tests/time`) | `localtime` follows `TZ` (`tzset`) |
| `strftime` | Done | H L S T | every C90 conversion, C locale; 808 bytes plus 188 of data, small |
| `asctime` `ctime` | Done | H L S T (`tests/time/asctime`) | `asctime` is C89's format without `printf`, with its own 57-byte name table rather than `strftime`'s, in a 44-byte array that holds any member values (`???` for an unknown name); `ctime` is `asctime(localtime(t))` (#56): `asctime` 376, 462 and 466 bytes, `ctime` 21, 29 and 33. |

**`clock` design (F4).** To investigate and specify before implementing; document whatever cannot be avoided:

- **Reading the count.** The count at 0040:006Ch is two words that INT 08h updates. Read it on the 8086 either with interrupts off (`pushf`/`cli`, two loads, `popf`) or by reading until two reads agree. Say which, and why it is safe in a program that has interrupts off itself.
- **Midnight.** The count returns to 0 after 1,573,040 ticks (0x1800B0) and the BIOS sets the flag at 0040:0070h. INT 1Ah function 00h returns and *clears* that flag, which DOS needs in order to advance its date. So `clock` must read the memory directly and never call INT 1Ah 00h. It detects a wrap from a count lower than the one before.
- **Multi-day runs.** One wrap between two calls can be detected from the count alone; more cannot. Either combine the count with the DOS date (INT 21h 2Ah) at start and at each call, or document that the result is wrong if no call is made for more than a day. Measure the cost of the date call.
- **Overflow.** In milliseconds a `long` lasts 2³¹ ms, about 24.8 days. Beyond that, `clock` returns `(clock_t)-1`, which 7.12.2.1 permits when the time is not representable. A tick is 65,536 / 1,193,182 s, about 54.9254 ms. The spec must give the exact conversion and its rounding, and show that no intermediate overflows 32 bits at any count up to the `long` limit; a plain ticks × 54,925 (then ÷ 1,000) overflows an unsigned 32-bit value after 78,197 ticks, about 72 minutes. One approach: split the count into whole days and the ticks within a day, convert each part separately with the 32-bit helpers (`__U4M`, `__U4D`), and add the results.
- **Child processes.** Time spent in a child run by `system`, `libc16_systeme` or `spawn*` is included, because it is elapsed time. Document it.
- **Selective linking.** The init-table entry and its saved start are in `clock`'s member or one only it links (§7.1).

## 4. Models, DOS versions and the 8086

- **Headers.** One set of headers for the small, compact and large models; any other model is a compile error (`<_libc16.h>`). Every C90 type above has the same size in all three except pointers (`va_list`, `NULL`, the `FILE *`s): data pointers are 2 bytes in small and 4 in compact and large. Code pointers (`atexit`, `signal`, `qsort` callbacks) are 2 bytes in small and compact and 4 in large.
- **Members.** Each member is built for all three models from the same source. Every test runs in all three. The far-data members are 10–40% larger (for example `fread` is 261 bytes small and 324 large, and `malloc` 386 and 670). §3 gives small-model sizes unless a difference matters.
- **Heap.** It differs by model (§3.13). That affects `tmpfile`, `freopen` and `strdup`-like additions only through `malloc`. None of the missing C90 functions needs the heap, except `tmpfile` if it keeps its list there (it need not).
- **DOS version.** The core startup and every C90 function provided need DOS 2.0. Among the candidates only `tmpfile`/`tmpnam` could want a later DOS (and `clock` reads BIOS data, which is present on every PC-compatible): INT 21h 5Ah, unique file, and 5Bh, create new, are DOS 3.0. A DOS 2.0 fallback must be specified, or the functions must document DOS 3.0.
- **8086.** `scripts/check-8086` scans every member and test object. None of the candidates needs more than 8086 instructions.

## 5. Compiler-provided facilities

### 5.1 `char` signedness

wcc's plain `char` is unsigned by default and signed with `-j` (X). The headers have no other dependency on it (`docs/ABI.md`), apart from `<limits.h>`, whose `CHAR_MIN` and `CHAR_MAX` now follow it (§3.5, #50). Fixing `<limits.h>` is not enough for `localeconv`: a structure built into the library has one byte value whatever the consumer's flags, so §3.6 proposes a member for each signedness, selected in the header (F2).

### 5.2 Floating point

Experiment (X): a program that does `double` arithmetic, compiled with the consumer flags and linked with libc16 alone:

| `wcc` option | Unresolved symbols |
|---|---|
| (default, `-fpi`), `-fpi87` | `FIDRQQ`, `FIWRQQ` (8087 emulator fix-ups), `__CHP` (round toward zero for a conversion to an integer) |
| `-fpc` | `__FDA`, `__FDM`, `__FDD`, `__FDC`, `__FDI4`, `__FDU4`, `__I4FD`, `__FSFD`, `__FSM` (soft-float calls) |

So libc16 alone supports no floating-point arithmetic in any model. libkitchen16 supplies the `-fpc` helpers (binary64, no FPU) and requires `-fpc`. No library supplies the `-fpi` emulator or 8087 support. That fits #47 ("no 8087 requirement for the core"), but it means a consumer that accidentally compiles with the default `-fpi` fails to link rather than misbehaving. That failure is the safe outcome, and libkitchen16's ABI documents it. `float` and `double` declarations, `sizeof`, and constant initialisers need no helpers.

### 5.3 Integer helpers

The 32- and 64-bit helpers are in libc16 and tested (`docs/spec/arith.md`). The known gap is the `E` variants of the 64-bit multiply and divide (`docs/ABI.md`, "Known issues"), which C90 does not involve (`long long` is C99), and which fail at link time.

### 5.4 Other compiler facts

wcc defines `__STDC__`, `__STDC_VERSION__` and `_Bool` in its default mode (not with `-za`, which defines `_NO_EXT_KEYS` instead; `<stdbool.h>` stops there, #63). These are relevant to C99 additions (§6). `long double` is the same as `double`.

## 6. Extensions provided now (outside C90)

These are kept separate from the C90 inventory. They are already in the headers, so they are part of the ABI that 1.00 must keep.

| Source | Interfaces |
|---|---|
| C99 | `LLONG_MIN`, `LLONG_MAX` and `ULLONG_MAX`; `long long` helpers; `_IOLBF` behaviour from C99 7.19.3; `<stdint.h>` and `<stdbool.h>` (#63) |
| POSIX | `strnlen`, `strcasecmp`, `strncasecmp` (`<string.h>`; the last two also `<strings.h>`); `getopt`, `optarg`, `optind`, `opterr`, `optopt` (`<unistd.h>`) (#63) |
| POSIX / Microsoft | `fdopen`, `fileno` (macro only), `strdup`, `getcwd`, `chdir`, `mkdir`, `rmdir`, `access`, `chmod`, `stat`, `fstat`, `utime`, `open`, `close`, `read`, `write`, `lseek`, `dup`, `dup2`, `isatty`, `unlink`, `getpid`, `isascii`; `<fcntl.h>`, `<sys/types.h>`, `<sys/stat.h>`, `<sys/utime.h>` |
| Microsoft C / DOS | `stricmp`, `strnicmp`, `strlwr`, `strupr`, `_fmemcpy`, `_fullpath`, `_MAX_PATH`, `_doserrno`, `tzset`, `timezone`, `daylight`, `tzname`, `chsize`, `filelength`, `setmode`, the `spawn*` family, `<dos.h>` (`int86`…`bdos`, `_dos_*`, `_harderr`, `MK_FP`, `_psp`), `<conio.h>` (`kbhit`, `getch`, `putch`) |
| libc16 | `libc16_ltoa`, `libc16_ultoa`, `libc16_glob`, `libc16_globfree`, `libc16_systeme` |

**Namespace.** The standard headers also declare names that a strictly conforming C90 program may define itself: `fdopen` (`<stdio.h>`); `tzset`, `timezone`, `daylight` and `tzname` (`<time.h>`); `NSIG` (`<signal.h>`). Names such as `strdup` and `isascii` are in reserved families (7.13), and underscore names are reserved, so those are allowed. No program has hit a clash yet. The additions of #63 take no name from a C90 program: `strnlen`, `strcasecmp` and `strncasecmp` are in the `str` family reserved for `<string.h>`, and `<stdint.h>`, `<stdbool.h>`, `<strings.h>` and `<unistd.h>` are headers a C90 program does not include. **Decided (Q8):** this behaviour is documented, here and in the specs, and not changed. No existing name is hidden behind a new feature macro, since that would break consumers.

**Candidate additions from #47, audited first** (those marked **Done** were added in #63):

| Candidate | Today | Note |
|---|---|---|
| `<stdint.h>` | **Done** (#63) | Header only, no member (`docs/spec/stdint.md`). Exact, least and fast types to 64 bits (`long long`, accepted even with `-za`), the fast 8-bit types `int`; `intptr_t` `int` in the small model and `long` in the compact and large; limits with their promoted types and the constant macros; `WINT_MIN`/`WINT_MAX` left out with `wint_t`. Tested by `tests/check-abi` (with and without `-j`, with `-za`, and failing controls) and `tests/stdint`. |
| `<stdbool.h>` | **Done** (#63) | Header only, no member (`docs/spec/stdbool.md`). `bool` is `_Bool`; with `-za`, which has no `_Bool`, the header stops at an `#error` naming the cause rather than falling back to a type that truncates. Tested by `tests/check-abi` and `tests/stdbool`. |
| `<inttypes.h>` | missing | The `PRI*`/`SCN*` macros matter only with libkitchen16's `printf` (which lacks C99 length modifiers: `hh`, `ll`, `j`, `z`, `t`). `strtoimax` and `imaxabs` are cheap. Defer until the formatting side supports them. |
| `strnlen` | **Done** (#63) | In `<string.h>` (`docs/spec/string.md`, "POSIX functions"): 25, 28 and 28 bytes (small, compact, large), linking nothing else, against an estimate of about 30. Tested by `tests/string/strnlen`. |
| `strcasecmp` `strncasecmp` | **Done** (#63) | In `<strings.h>`, which declares only them and `size_t`, and in `<string.h>` (`docs/spec/string.md`, "POSIX functions"): `stricmp` and `strnicmp` exactly, each a member of its own that jumps to it, 3, 3 and 5 bytes (small, compact, large) on top of `stricmp` (59, 74 and 74) or `strnicmp` (75, 89 and 89); real symbols, so their address can be taken. Tested by `tests/string/casecmp`. |
| `getopt` | **Done** (#63) | POSIX, in a new `<unistd.h>` that declares only it and `optarg`, `optind`, `opterr` and `optopt` (`docs/spec/getopt.md`); no GNU permutation, `::` or `getopt_long`; `optind = 0` restarts. 309, 460 and 464 bytes of code (small, compact, large) and 63 of data, against an estimate of 300–500; its messages go to the `stderr` stream with `fputs`, as `perror`'s do, so it links no formatted output. Tested by `tests/getopt`. |
| `snprintf` `vsnprintf` | K | in libkitchen16 already |
| `environ` | missing | deferred at 0.06 (`docs/CONSUMERS.md`, Tcl16 and perl16) |
| `opendir` `readdir` `closedir` | missing | deferred at 0.06, with a Tcl16-local adapter |

## 7. Selective linking, measurements and test gaps

### 7.1 Selective linking

Every C90 function provided is its own member (`rand` and `srand` share their state as a communal variable, not through a member), and `tests/check-selective` proves that an unused member changes nothing. Every candidate in §3 can be its own member. The dependencies worth controlling:

- `perror` links `strerror` and its 274-byte table. `assert` links `abort` and writes to handle 2 directly (as `abort` does), linking no stream member (#51). `perror` was to do the same, but #53 writes through `stderr` with `fputs` instead: C89 7.9.10.4 writes to the stream, so a direct write would overtake `stderr`'s pending output when it is buffered and miss a `freopen` of it (#60). It links `fputs` and the `stderr` member, but not the buffering engine.
- `getchar`, `puts`, `rewind` and `fgetpos`/`fsetpos` link only the stream members they call through.
- `mktime` links `timecal` and the time zone members (`tzset`, 640 bytes plus `getenv`), as `localtime` does. `asctime` should not link `strftime` (808 bytes) just for names: share the two name tables in a member of their own if both need them, and measure.
- **`tmpfile` (F3).** Programs that call `fclose` or `exit` but not `tmpfile` must not link name generation, tracking or deletion.
  - **Exit.** Cleanup at exit is an entry in the termination table (`docs/spec/startup.md`), contributed by `tmpfile`'s member. `exit` itself does not change.
  - **`fclose`.** `fclose` must delete the file when the stream is closed. The existing model is the buffering hook: `fclose` calls `__libc16_bufctl` only through a pointer that `setvbuf` links (`crt/bufhook.c`, `crt/stdio16.h`). `tmpfile` could set a similar pointer that `fclose` calls when it is not null, so that only `tmpfile` links the deletion code.
  - **Marking temporary streams.** All eight bits of `FILE`'s `_flag` are in use. `FILE`'s layout is cross-library ABI (§8.4), so a new bit is not available. Instead `tmpfile` keeps its own table, for example of names indexed by stream slot, and the hook looks the stream up in it.
  - **Cost and checks.** The pointer test adds a few bytes to `fclose` for every program, plus the pointer's data. Measure that in every model and record it as unavoidable common overhead, or find a design without it. `tests/check-selective` and a link-map check must show that `fclose`-only and `exit`-only programs link none of `tmpfile`'s members.
- `clock` measures from program start (Q7), so it needs an init-table entry. Only `clock` may link that entry; a program that does not call `clock` must be unchanged (check-selective).
- `setlocale`/`localeconv` link nothing.

Recorded measurements for each new member should be the ones `docs/CONSUMERS.md` already uses: code bytes per model from `wdis`, and what else it links.

### 7.2 libkitchen16 measurements to take

Both were taken for libkitchen16 0.04 (its `docs/DESIGN.md` §8): an integer-only `printf` links everything `printf("%g")` does (5,570 bytes against 5,582 small) but no `fpc` helper, and an integer-only `sscanf` links the same as `%lf %e` (4,956 bytes and 752 of DGROUP against 4,964 and 720). Neither moves anything to libc16 (§8.4).


- **Integer-only `printf`.** libkitchen16's size table measures `printf("%g")` (5,358 bytes small). It does not show whether a program that only formats integers and strings links the floating-point conversion and the `fpc` core. That is **unknown**. The measurement is still worth taking, to optimise libkitchen16, but whatever it shows, the standard formatter stays in libkitchen16 (decided, §8.4): libc16 does not get a competing reduced `printf`. The core's explicit conversion helpers, `libc16_ltoa` and `libc16_ultoa`, remain the small alternative.
- **`sscanf`'s cost**, for libkitchen16's own optimisation: what an integer-only use (`%d %s %c %[`) links, compared with `%e %f %g`, which need `strtod` (2,364 bytes plus 704 DGROUP). The whole `scanf` family belongs in libkitchen16 whatever the result.

### 7.3 Test gaps in what exists

| Gap | Suggested test |
|---|---|
| `<limits.h>` and `<stddef.h>` values were not checked | done (#50): `tests/abi/limits.c`, run by `tests/check-abi`; it was a compile-time check program, built with and without `-j`, in every model: `CHAR_MIN`, `CHAR_MAX`, `sizeof` of `size_t`, `ptrdiff_t` and `wchar_t`, `wchar_t` against `L'x'`, `offsetof` |
| `<stdarg.h>` was used only inside the library (`crt/open.c`, `__cdecl`) | done (#52): `tests/stdarg/varargs`, a default-convention variadic function reading `int`, `long`, `long long`, pointers and structures, in every model |
| `fileno` and the `feof`/`ferror`/`getc`/`putc` macros against their functions | `#undef` tests that call the function forms |
| `EOF` and out-of-range arguments to `<ctype.h>` with `-j` | covered for values; add a `-j` build if `char` signedness ever matters there |

## 8. Cost groups and the proposed boundary

### 8.1 Inexpensive core facilities (libc16)

Each is under about 300 bytes on its own, needs no FP and links no heap:

- headers only: `<float.h>` (decided: libc16, Q2), `<assert.h>`, `<locale.h>` (C locale), `MB_CUR_MAX`, `div_t`/`ldiv_t`, `wchar_t` in `<stdlib.h>`, `fpos_t`, `L_tmpnam`, `TMP_MAX`, `clock_t`, `CLOCKS_PER_SEC`;
- `<stdlib.h>`: `abs`, `labs`, `div`, `ldiv`, `atol`, `bsearch`, the five C-locale multibyte functions;
- `<string.h>`: `strspn`, `strtok`, `strcoll`, `strxfrm`;
- `<stdio.h>`: `getchar`, `puts`, `rewind`, `fgetpos`, `fsetpos`, `perror` (`gets` is excluded, Q5);
- `<time.h>`: `mktime`, `asctime`, `ctime`, `clock` (as decided in Q7, after the F4 design);
- `<locale.h>`: `setlocale`, `localeconv`.

### 8.2 Moderate, still core

These need design but no FP: `freopen`, `tmpnam`, `tmpfile`.

### 8.3 Expensive groups (libkitchen16 or unsupported)

| Group | Placement | Basis |
|---|---|---|
| FP arithmetic (`-fpc` helpers) | K (done) | 960 bytes for the first operation, 2,448 for all |
| FP text conversion (`strtod`, `atof`, `%e %f %g`) | K (done) | 2,364 (`strtod`), 4,814 (`snprintf("%g")`) |
| `<math.h>` | K (done) | 1,432 (`sqrt`) to 11,480 (`pow`) |
| `difftime` | K (done, 0.04) | returns `double` |
| formatted output | K (done) | All of it, integer-only uses included, whatever it costs (decided); measurements only guide libkitchen16 (§7.2) |
| formatted input (`scanf` family) | K (done, 0.04) | All of it, integer-only uses included (decided) |
| full locales, code pages, collation, DBCS multibyte | unsupported for 1.00 | DOS's country information is partial before DOS 3.3 (INT 21h 38h; 65h, extended information, is 3.3); a locale needs tables per code page |
| wide-character I/O (`<wchar.h>`, `<wctype.h>`) | out of scope | Amendment 1 (1995), not C90 |
| 8087 / `-fpi` emulator | unsupported | #47: no 8087 requirement; `-fpc` is the FP ABI |

### 8.4 Boundary rules proposed for #47

1. libc16 never references a libkitchen16 symbol (libkitchen16 DESIGN §2 already says this). Therefore **any interface that takes or returns `double` goes to libkitchen16**, however simple (`difftime`, all of `<math.h>`, `atof`).
2. libkitchen16 adds no startup, allocator, stream state or `errno` of its own. It uses libc16's `FILE`, `errno`, `va_list` and the termination table. libc16 0.16 kept `FILE`'s layout stable for exactly this reason. **`FILE`'s layout, `va_list` and `errno` are therefore cross-library ABI** and should be named as such in `docs/ABI.md`.
3. Declarations stay in libkitchen16's headers, which libkitchen16 owns (Q3, decided). A program that links libkitchen16 opts in with the macro `LIBC16_KITCHEN16` (decided; given as `-DLIBC16_KITCHEN16` or a `#define` before the first libc16 header). libc16's `<stdio.h>` then includes libkitchen16's `<stdio.h>` declarations, and `<stdlib.h>` its `<stdlib.h>` declarations, so a C90 program needs no extra `#include`. Without the macro, the headers are as today and declare only what libc16 provides (DESIGN §4). Done in #62, for `<time.h>`'s part (`difftime`) too; `docs/ABI.md` ("The `LIBC16_KITCHEN16` opt-in") is the specification. Details:
   - **Splitting `<kitchen16.h>`.** Done in libkitchen16 0.04 (ticket K3): the parts are `<kitchen16/stdio.h>`, `<kitchen16/stdlib.h>` and `<kitchen16/time.h>`, and `<kitchen16.h>` includes the three. As planned: before 0.04 it declared both groups and includes `<stdio.h>` itself, so including it from `<stdlib.h>` would bring all of `<stdio.h>` with it. It should be split into one header per standard header. For example, `<kitchen16/stdio.h>` would hold the `printf` family and need `FILE`, `va_list` and `size_t`. `<kitchen16/stdlib.h>` would hold `strtod` and `atof`. When `difftime` is added, `<kitchen16/time.h>` would hold it and `<time.h>` would include it the same way. `<kitchen16.h>` keeps its name and must work exactly as it does today for existing programs (decided). It does that by including the parts, or, if that turns out to be impractical, by repeating their declarations; duplicate declarations of the same functions are valid C, as long as they stay identical.
   - **Placement.** Each libc16 header includes its part at the end, after its own types are defined. The part's own `#include <stdio.h>` is then a no-op under the include guard.
   - **No link dependency.** This is a header-level opt-in only. libc16's library still references nothing of libkitchen16's. Defining the macro without libkitchen16's `include/` on the path fails to compile, visibly, because `-x` hides every other header.
   - **Testing.** libc16's tests use stubs of the three parts (`tests/abi/k16`), so that the opt-in is tested without fetching libkitchen16; the real headers and libraries are exercised by an optional integration target only. libkitchen16's `tests/hdr` tests the opt-in against its own stubs until a libc16 release supports it.
4. A function whose cheapest implementation needs no FP stays in libc16 even if it is "formatting-like" (`asctime`, `perror`, `assert`), provided it does not link the stream engine.
5. **All standard formatted input and output is libkitchen16's** (decided): the `printf` and `scanf` families, integer-only uses included, whatever their measured size. libc16 does not provide a competing reduced standard formatter or scanner. Explicit conversion helpers with the `libc16_` prefix (`libc16_ltoa`, `libc16_ultoa`) remain appropriate in the core.

## 9. Recommended tickets, in order

The sequence is approved. Each one is small, has its own spec and tests in every model, records member sizes per model, and keeps `tests/check-selective` passing. Spec first, as decision 6 requires.

| # | Ticket | Kind | Why first |
|---|---|---|---|
| 1 | `<limits.h>`: `CHAR_MIN`/`CHAR_MAX` from `__CHAR_SIGNED__`; check tests for `<limits.h>`/`<stddef.h>` with and without `-j`; repeat the check that no other header depends on plain `char`'s signedness | defect | wrong values today; needed by `localeconv` |
| 2 | `<float.h>` in libc16 (Q2) and `<assert.h>` | headers | required (freestanding) or cheap and common |
| 3 | `<stdarg.h>` consumer-convention test; name `FILE`, `va_list` and `errno` as cross-library ABI in `docs/ABI.md` | test, doc | protects libkitchen16 |
| 4 | `puts`, `getchar`, `rewind`, `perror` | stdio | most used by consumers that dropped `printf` |
| 5 | Structure-return experiments in all three models, recorded in `docs/ABI.md` (Q6); then `abs`, `labs`, `div`, `ldiv`, `div_t`, `ldiv_t`, `atol`, `bsearch` | stdlib, ABI | tiny |
| 6 | `strspn`, `strtok`, `strcoll`, `strxfrm` | string | tiny |
| 7 | `mktime`, `asctime`, `ctime` | time | `mktime` is the gap ports hit most |
| 8 | `fgetpos`, `fsetpos`, `fpos_t`; record `gets` as unsupported in `docs/spec/stdio.md` (Q5) | stdio | completes the unformatted set |
| 9 | `<locale.h>` C locale, with `localeconv`'s design for both signednesses and its tests with and without `-j` in every model (F2); `wchar_t`, `MB_CUR_MAX` and the five multibyte functions in `<stdlib.h>` | locale | depends on ticket 1 |
| 10 | `clock`, `clock_t`, `CLOCKS_PER_SEC` 1000 (Q7), after the F4 investigation: tick reads, midnight, multi-day runs, overflow, child processes | time | design first |
| 11 | `freopen` | stdio | moderate |
| 12 | `tmpnam`, `tmpfile`, `L_tmpnam`, `TMP_MAX` (DOS 2.0 fallback); cleanup through a hook and the termination table, so `fclose` and `exit` users link none of it, with the common overhead measured (F3) | stdio | moderate |
| 13 | `<stdio.h>` and `<stdlib.h>`: include libkitchen16's parts under `LIBC16_KITCHEN16` (§8.4), tested with stub parts | headers | with K3, so that the names agree. **Done** (#62), `<time.h>` too |
| K1 | libkitchen16: `difftime`; `sscanf`, then `fscanf`/`scanf`; measure integer-only `printf` and `sscanf` to optimise the library (not to move them) | optional | separate repository; does not block core 1.00. **Done** (libkitchen16 0.04) |
| K2 | libkitchen16: `%n` and `%p` in the `printf` family (`%p` as `SSSS:OOOO` with far data and `OOOO` in small is a proposal; specify it) | optional | completes 7.9.6.1. **Done** (libkitchen16 0.04, as proposed) |
| K3 | libkitchen16: split `<kitchen16.h>` into per-standard-header parts. `<kitchen16.h>` is not renamed and still works as today, including the parts or repeating them; a test includes it alone, and with the parts | optional | needed by ticket 13. **Done** (libkitchen16 0.04) |
| P1 | after the C90 core: `<stdint.h>`, `<stdbool.h>`, `strnlen`, `strcasecmp`/`strncasecmp`, `getopt` | post-C90 | separate from C90. **Done** (#63); `<inttypes.h>`, `environ` and `opendir` still deferred (§6) |

### 9.1 Acceptance criteria for core 1.00

1. Every C90 header exists in the libc16 release tree, `<float.h>` included (Q2), except `<math.h>`, which libkitchen16 provides. With `LIBC16_KITCHEN16`, `<stdio.h>` and `<stdlib.h>` declare every C90 function in them that libkitchen16 provides (done: #62, with `<time.h>` and `difftime` too, matching libkitchen16's parts from K3; `tests/check-abi`).
2. Every agreed core interface in §3 is **Done** in libc16, or listed as **Unsupported** with its reason in this document (as `gets` is). None remains **Missing**. Interfaces assigned to libkitchen16 are **K** in a released libkitchen16, or **K-planned** with a tracked libkitchen16 issue. Unfinished libkitchen16 work does **not** block core 1.00 (F1); since libkitchen16 0.04 none is left (`difftime`, the `scanf` family and `%n`/`%p` are **K**).
3. Every core interface has a spec, a test run in all three models, and sizes per model recorded in `docs/CONSUMERS.md` or the spec. `tests/check-selective` and `check-8086` pass.
4. The defect in §3.5 is fixed and its check is in `make test`.
5. Every existing consumer pinned in `docs/CONSUMERS.md` builds against 1.00, unchanged or with documented changes. Adding members that a program does not use never changes its size (`tests/check-selective`). Changes to members it does use may change its size. Each such change is measured and explained per consumer and model, and a significant regression needs the maintainer's approval (F5).
6. `docs/ABI.md` names the interfaces libkitchen16 depends on and the 1.00 policy for changing them (done: "Cross-library ABI", #52).
7. This matrix is updated to 1.00 and shipped in the release's `docs/` (done, #89: `make stage` ships every document, and `scripts/check-dist` checks that this one is in the ZIP).

## 10. Decisions

- **Q1. Decided:** the optional library is `gr-dos/libkitchen16`. #47's list should be updated, because libkitchen16 already has the `printf` family, `strtod`/`atof` and `<math.h>`.
- **Q2. Decided:** `<float.h>` ships in libc16. It describes the compiler, costs nothing at run time, and does not imply that the core provides floating-point arithmetic.
- **Q3. Decided:** the declarations stay in libkitchen16's header, split if necessary. `<stdio.h>` and `<stdlib.h>` include them when the program defines an opt-in macro (§8.4; tickets 13 and K3). The macro is `LIBC16_KITCHEN16`. `<kitchen16.h>` keeps its name and its current behaviour.
- **Q4. Decided:** `%n` and `%p` are to be added to libkitchen16 (ticket K2). Done in libkitchen16 0.04.
- **Q5. Decided:** `gets` is deliberately excluded and documented as unsupported, because its interface cannot express the destination's capacity. It is not a core 1.00 gap.
- **Q6. Decided:** before `div` and `ldiv`, run structure-return experiments in the small, compact and large models, and record the results in `docs/ABI.md` for future structure-returning interfaces.
- **Q7. Decided:** `clock` is elapsed time since program start from BIOS ticks, with `CLOCKS_PER_SEC` 1000 and about 55 ms granularity, subject to the F4 investigation (§3.15). Its initialisation is linked only by `clock`.
- **Q8. Decided:** the current extension names are documented as they are (§6). None is hidden behind a new feature macro, and no consumer is broken.
- **Formatting. Decided:** all standard formatted input and output, integer-only variants included, is libkitchen16's whatever its measured size (§8.4, rule 5). The `libc16_` conversion helpers stay in the core.

### Review findings incorporated (PR #49)

| Finding | Where |
|---|---|
| F1: core 1.00 is independent of libkitchen16's completion | §9.1, criterion 2; ticket K1 |
| F2: `localeconv` across plain `char` signedness | §3.6, §5.1; tickets 1 and 9 |
| F3: selective linking of `tmpfile`'s cleanup | §3.12, §7.1; ticket 12 |
| F4: `clock`'s rollover and elapsed-time semantics | §3.15; ticket 10 |
| F5: a realistic consumer size criterion | §9.1, criterion 5 |
