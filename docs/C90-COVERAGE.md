# libc16 — C90 coverage audit

**Issue:** gr-dos/libc16#48, the first task of the 1.00 tracking issue #47
**Audited:** libc16 0.21 (`a67fab7`), libkitchen16 0.02, Open Watcom `2026-10-01-Build`, 2026-12-04
**Status:** findings for maintainer review. This is a scope and evidence audit. It does not claim that libc16 conforms to C90 as a hosted implementation, and it implements nothing.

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

**Naming.** Issue #47 calls the optional library `libkitchensink16`. The optional library already exists as **`gr-dos/libkitchen16`** (releases 0.01 and 0.02, 2026-11-18; libraries `LIBK16*.LIB`, headers `<math.h>` and `<kitchen16.h>`). It is the library #47 means (Q1, decided).

## 2. Summary

| Header | Clause | Status | Gaps |
|---|---|---|---|
| `<assert.h>` | 7.2 | **Missing** | the whole header: `assert`, `NDEBUG` |
| `<ctype.h>` | 7.3 | **Done** | none (functions only, no macros; C locale) |
| `<errno.h>` | 7.1.4 | **Done** | none |
| `<float.h>` | 5.2.4.2.2 | **Missing** | the whole header, which a freestanding implementation must also provide |
| `<limits.h>` | 5.2.4.2.1 | **Partial (defect)** | `CHAR_MIN` and `CHAR_MAX` are wrong under the default compiler flags (§5.1) |
| `<locale.h>` | 7.4 | **Missing** | the whole header; a C-locale-only version is cheap |
| `<math.h>` | 7.5 | **K** | all of 7.5 is in libkitchen16 0.02; none in libc16 |
| `<setjmp.h>` | 7.6 | **Done** | none |
| `<signal.h>` | 7.7 | **Done** | only `SIGINT` (Ctrl-C) and `SIGABRT` (`abort`) arrive other than through `raise`, which C90 allows |
| `<stdarg.h>` | 7.8 | **Done** | no test of a variadic function compiled with the default register convention (§7.3) |
| `<stddef.h>` | 7.1.6 | **Done** | no test of the type sizes |
| `<stdio.h>` | 7.9 | **Partial** | of 41 functions, 22 in libc16, 6 (formatted output) in libkitchen16, 3 (`scanf` family) planned there, 10 missing; `fpos_t`, `L_tmpnam` and `TMP_MAX` missing |
| `<stdlib.h>` | 7.10 | **Partial** | of 28 functions, 15 in libc16, 2 (`atof`, `strtod`) in libkitchen16, 11 missing; `div_t`, `ldiv_t`, `MB_CUR_MAX` and `wchar_t` missing |
| `<string.h>` | 7.11 | **Partial** | `strspn`, `strtok`, `strcoll` and `strxfrm` missing |
| `<time.h>` | 7.12 | **Partial** | `clock`, `difftime`, `mktime`, `asctime`, `ctime`, `clock_t` and `CLOCKS_PER_SEC` missing |

C90 has 146 library functions and function-like macros (counting `assert`, the three `va_` macros and `offsetof`, but not `errno` or the macro forms of `getc`, `putc` and so on). libc16 0.21 provides 80. libkitchen16 provides 30 more: the 22 in `<math.h>`, 6 in `<stdio.h>` (`printf`, `fprintf`, `sprintf` and their `v` forms; it also has C99's `snprintf` and `vsnprintf`), and `atof` and `strtod`. 36 are in neither library: 32 core candidates, plus `difftime` and the three `scanf` functions, which belong in libkitchen16. Three whole headers are missing from libc16: `<assert.h>`, `<float.h>` and `<locale.h>`. `<math.h>` is provided only by libkitchen16.

## 3. Inventory by header

Evidence columns use the codes from §1. The "Notes / model" column records DOS and Watcom limits and differences between the small, compact and large models. Where nothing is said, the behaviour is the same in all three models and tested in all three.

### 3.1 `<assert.h>` (7.2): Missing

| Interface | Status | Evidence | Notes |
|---|---|---|---|
| `assert(expr)` | Missing | none | The header must not have an include guard, because each inclusion redefines `assert` according to the current `NDEBUG` (7.1.2). The message needs `__FILE__`, `__LINE__` and the expression text written to `stderr`, then `abort` (already a member: 27 bytes plus 30 of data in small). **Estimate:** a private helper of 80–150 bytes. It can format the line number with the `ultoa` code (111 bytes small) or a few inline digits, with no `printf`. Linked only when `assert` is used without `NDEBUG`. |
| `NDEBUG` | Missing | none | supplied by the user |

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

### 3.4 `<float.h>` (5.2.4.2.2): Missing

| Interface | Status | Evidence | Notes |
|---|---|---|---|
| `FLT_RADIX` `FLT_ROUNDS` | Missing | X | |
| `FLT_`/`DBL_`/`LDBL_` `MANT_DIG` `DIG` `MIN_EXP` `MIN_10_EXP` `MAX_EXP` `MAX_10_EXP` `MAX` `EPSILON` `MIN` | Missing | X | wcc's `float` is IEEE binary32 and `double` and `long double` are binary64 (X: `sizeof (long double) == 8`). libkitchen16's `-fpc` helpers implement binary64 with round-to-nearest (its `docs/spec/fpc.md`). |

This header is pure macros, with no code, no data and no link cost. It is one of the four headers that even a freestanding implementation must provide. Without it, `#include <float.h>` fails for every consumer, because `-x` hides Open Watcom's copy. Where it should live is open (Q2): libc16 can ship it at no cost, and its values describe the compiler, not a library. Its constants are a contract that libkitchen16 must also meet.

### 3.5 `<limits.h>` (5.2.4.2.1): Partial, defect

| Interface | Status | Evidence | Notes |
|---|---|---|---|
| `CHAR_BIT` `SCHAR_MIN` `SCHAR_MAX` `UCHAR_MAX` `MB_LEN_MAX` `SHRT_*` `USHRT_MAX` `INT_*` `UINT_MAX` `LONG_*` `ULONG_MAX` | Done | H; `tests/format/strtol` uses `LONG_*` | Values are right for wcc in every model. `MB_LEN_MAX` is 1, consistent with a single-byte C locale. |
| `CHAR_MIN` `CHAR_MAX` | **Partial (defect)** | H X | The header hard-codes `SCHAR_MIN` and `SCHAR_MAX` ("plain char is signed"). wcc's plain `char` is **unsigned** unless the program compiles with `-j` (X: `(char)-1 < 0` is a constant 0 without `-j`; with `-j`, wcc defines `__CHAR_SIGNED__`). With the documented consumer flags, `CHAR_MIN` should be 0 and `CHAR_MAX` 255. GR-DOS's `-j` happens to match the header. `docs/ABI.md` says that "no header depends on whether `char` is signed"; this header does and gets the default wrong. Fix: select the values with `#ifdef __CHAR_SIGNED__`, and test both ways. Nothing in `crt/` uses these macros, so no member changes. |
| `LLONG_*` `ULLONG_MAX` | extension | H | C99. Kept separate (§6). |

### 3.6 `<locale.h>` (7.4): Missing

| Interface | Status | Evidence | Notes |
|---|---|---|---|
| `struct lconv`, `LC_ALL` `LC_COLLATE` `LC_CTYPE` `LC_MONETARY` `LC_NUMERIC` `LC_TIME`, `NULL` | Missing | none | |
| `setlocale` | Missing | none | C locale only: it accepts `"C"`, `""` (which is also `"C"` here) and a null pointer (a query), returns `"C"`, and rejects anything else with a null pointer. **Estimate:** under 60 bytes. |
| `localeconv` | Missing | none | Returns a static `struct lconv` with `decimal_point` `"."`, the other strings `""`, and the `char` members `CHAR_MAX`. That makes it depend on the `CHAR_MAX` fix in §3.5. **Estimate:** about 10 bytes of code and 30–40 of data. |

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
| `va_list` | Done | H X | `char *`: near in small, far in compact and large. This is a **cross-library ABI**: libkitchen16's `v*printf` take it (§8.4). |
| `va_start` `va_arg` `va_end` | Done | H X; used by `crt/open.c` | X (`-ms`, `-ml`): a default-convention variadic function receives all of its arguments on the stack, named ones included, so `&last` works. Arguments take 2-byte slots, and a `double` takes 8 (libkitchen16 `docs/ABI.md`). **Test gap:** no test program defines a variadic function compiled with the consumer flags (§7.3). |

### 3.11 `<stddef.h>` (7.1.6): Done

| Interface | Status | Evidence | Notes |
|---|---|---|---|
| `NULL` | Done | H | `((void *)0)`, near or far as the model makes `void *` |
| `offsetof` | Done | H T (`tests/dos/dos.c`) | |
| `size_t` | Done | H | `unsigned` (16 bits) in every model; no object is larger than 64 KiB (`docs/ABI.md`) |
| `ptrdiff_t` | Done | H | `int`. With far data, the difference of two pointers into one object larger than 32 KiB does not fit; 7.6.2 makes that undefined, as in Microsoft C. |
| `wchar_t` | Done | H X | `unsigned short`, the same type as wcc's `L'x'` (X) |

### 3.12 `<stdio.h>` (7.9): Partial

Types and macros:

| Interface | Status | Evidence | Notes |
|---|---|---|---|
| `FILE` `size_t` `NULL` `EOF` `SEEK_*` `stdin` `stdout` `stderr` | Done | H S T | |
| `_IOFBF` `_IOLBF` `_IONBF` `BUFSIZ` | Done | H S T | `BUFSIZ` 512 (7.9.1 requires at least 256) |
| `FOPEN_MAX` | Done | H S | 8, with the standard streams; 7.9.3 requires at least 8 |
| `FILENAME_MAX` | Done | H | 80, the same as `_MAX_PATH` |
| `fpos_t` | **Missing** | none | `long` would do, as `ftell`'s position already counts file bytes in text mode |
| `L_tmpnam` `TMP_MAX` | **Missing** | none | with `tmpnam` |

Functions:

| Function | Status | Evidence | Notes |
|---|---|---|---|
| `remove` `rename` | Done | H L S T (`tests/files/rename`) | also in `<io.h>`; 94 and 284 bytes |
| `tmpfile` | **Missing** | none | DOS has no delete-on-close. It needs a list of open temporary files that `fclose` and a termination-table entry remove. DOS 3.0's INT 21h 5Ah creates a unique file; under DOS 2.0, generate names and check whether each exists. Moderate cost. |
| `tmpnam` | **Missing** | none | Generates `TMP_MAX` (at least 25) distinct names, perhaps in `TMP` or `TEMP`. **Estimate:** 100–200 bytes. |
| `fclose` `fflush` `fopen` `setbuf` `setvbuf` | Done | H L S T (`tests/stdio`, `tests/stdbuf`) | Every stream starts unbuffered, `stdout` included, which 7.9.3 allows; `setvbuf` may be called at any time (an extension) |
| `freopen` | **Missing** | none | Mainly used to redirect the standard streams. It can reuse `fopen`'s mode parsing; `stdin`, `stdout` and `stderr` are separate members, not slots in the `fopen` table. **Estimate:** 150–250 bytes, measure. |
| `fprintf` `printf` `sprintf` `vfprintf` `vprintf` `vsprintf` | K | libkitchen16 `<kitchen16.h>`, S (`fmt.md`, `fmtio.md`) | Declared in `<kitchen16.h>`; `<stdio.h>` is to include them when the program opts in to libkitchen16 (§8.4, Q3). `%n` and `%p`, which C90 requires, are not supported yet; they are to be added to libkitchen16 (Q4, ticket K2). |
| `fscanf` `scanf` `sscanf` | **K-planned** | none | libkitchen16's DESIGN lists `sscanf` as later work (for Tcl16) |
| `fgetc` `fgets` `fputc` `fputs` `getc` `putc` `putchar` `ungetc` | Done | H L S T | `getc`, `putc` and `putchar` are both functions and macros |
| `getchar` | **Missing** | none | Should be a macro over `fgetc(stdin)` plus a function member, like `putchar` (18 bytes small). |
| `gets` | **Missing** | none | Required by C90; removed in C11 because it cannot be used safely. **Estimate:** under 80 bytes. Provide or exclude deliberately (Q5). |
| `puts` | **Missing** | none | `fputs` to `stdout` plus `'\n'`. **Estimate:** about 40 bytes. Widely used, and a common replacement for `printf("%s\n")` when consumers drop `printf`. |
| `fread` `fwrite` | Done | H L S T | |
| `fgetpos` `fsetpos` | **Missing** | none | Over `ftell` and `fseek` with `fpos_t` = `long`. **Estimate:** 20–40 bytes each. |
| `fseek` `ftell` | Done | H L S T (`tests/stdio/seek`) | |
| `rewind` | **Missing** | none | `fseek(fp, 0L, SEEK_SET)` plus `clearerr`. **Estimate:** about 20 bytes. |
| `clearerr` `feof` `ferror` | Done | H L S T | functions and macros |
| `perror` | **Missing** | none | `s`, `": "`, `strerror(errno)` and `"\n"` to `stderr` (handle 2). **Estimate:** 60–90 bytes; links `strerror` (37 bytes plus 274 of message data). |

### 3.13 `<stdlib.h>` (7.10): Partial

Types and macros:

| Interface | Status | Evidence | Notes |
|---|---|---|---|
| `size_t` `NULL` `EXIT_FAILURE` `EXIT_SUCCESS` `RAND_MAX` | Done | H | `RAND_MAX` 32767 |
| `div_t` `ldiv_t` | **Missing** | none | with `div` and `ldiv` |
| `wchar_t` | **Missing** | none | 7.10 requires it in `<stdlib.h>` too. `<stddef.h>`'s typedef needs a shared guard, as `size_t` has. |
| `MB_CUR_MAX` | **Missing** | none | 1 in the C locale |

Functions:

| Function | Status | Evidence | Notes |
|---|---|---|---|
| `atof` `strtod` | K | libkitchen16 `<kitchen16.h>`, S (`conv.md`) | Declared in `<kitchen16.h>`; `<stdlib.h>` is to include them on opt-in (§8.4). Correctly rounded. `strtod` adds 2,364 bytes and 704 of DGROUP to a small-model program. |
| `atoi` | Done | H L S T (`tests/format/atoi`) | |
| `atol` | **Missing** | none | `strtol(nptr, NULL, 10)` without changing `errno`. **Estimate:** about 20 bytes, plus `strtol` and `strtoul` (158 + 310 small); `atoi` (86 bytes) is the model. |
| `strtol` `strtoul` | Done | H L S T | C locale |
| `rand` `srand` | Done | H L S T | fixed LCG, the same sequence in every model |
| `calloc` `free` `malloc` `realloc` | Done | H L S T (`tests/heap`, `heapperf`) | Small model: the heap is in DGROUP. Compact and large: a far heap across segments, at most 65,530 bytes per block. `calloc` checks for overflow (tested). |
| `abort` `atexit` `exit` | Done | H L S T (`tests/stdlib`, `tests/startup`) | `atexit` takes at least 32 functions (`atexit32`); `exit` writes pending stream output; `abort` raises `SIGABRT` and does not flush (7.10.4.1 allows that) |
| `getenv` `system` | Done | H L S T (`tests/process`) | `system(NULL)` reports whether `COMSPEC` exists |
| `bsearch` | **Missing** | none | The callback is `__cdecl` (decision 2, which already names it). **Estimate:** 60–90 bytes; `qsort` is 222. |
| `qsort` | Done | H L S T | not stable; guaranteed *n* log *n* |
| `abs` `labs` | **Missing** | none | **Estimate:** 10 and 20 bytes |
| `div` `ldiv` | **Missing** | none | They return structures. For `__cdecl` functions returning a 4-byte (`div_t`) or 8-byte (`ldiv_t`) struct, how wcc passes the result must be found by experiment before the spec, the same way `docs/ABI.md` found the other calls (Q6). `ldiv` uses `__I4D` (58 bytes). |
| `mblen` `mbtowc` `wctomb` `mbstowcs` `wcstombs` | **Missing** | none | C locale, single byte: each byte is its own character and `wchar_t` holds its value. **Estimate:** 20–60 bytes each. Real multibyte encodings (DBCS code pages) are §8.3. |

### 3.14 `<string.h>` (7.11): Partial

| Function | Status | Evidence | Notes |
|---|---|---|---|
| `memcpy` `memmove` `memset` | Done | H L S T (`tests/string/copy`, `memperf`) | word at a time, in assembly |
| `memchr` `memcmp` | Done | H L S T | |
| `strcat` `strchr` `strcmp` `strcpy` `strcspn` `strerror` `strlen` `strncat` `strncmp` `strncpy` `strpbrk` `strrchr` `strstr` | Done | H L S T (`tests/string`) | `strerror` has a fixed table of 14 messages (274 bytes of data) |
| `strspn` | **Missing** | none | the complement of `strcspn` (39 bytes). **Estimate:** about 40 bytes. |
| `strtok` | **Missing** | none | One static pointer: near in small, far in compact and large. **Estimate:** 60–80 bytes. |
| `strcoll` | **Missing** | none | `strcmp` in the C locale: a separate member that jumps to `strcmp`, so a program pays only when it calls it |
| `strxfrm` | **Missing** | none | In the C locale, a bounded copy that returns `strlen(src)`. **Estimate:** about 40 bytes. |

### 3.15 `<time.h>` (7.12): Partial

| Interface | Status | Evidence | Notes |
|---|---|---|---|
| `NULL` `size_t` `time_t` `struct tm` | Done | H S | `time_t` is `long` seconds since 1970 UTC, which covers 1901–2038. DOS dates run from 1980 to 2107, and `time` returns -1 after 2038-01-19 (`docs/spec/time.md`). |
| `clock_t` `CLOCKS_PER_SEC` | **Missing** | none | with `clock` |
| `clock` | **Missing** | none | DOS keeps no processor time. The usual DOS meaning is time since the program started, from the BIOS tick count (0040:006Ch, 18.2 ticks a second, wrapping at midnight) recorded by an init-table entry. 7.12.2.1 also allows `(clock_t)-1`. This is a design decision (Q7): `CLOCKS_PER_SEC` cannot be exactly 18.2 as an integer, and Microsoft C uses 1000 with `long`. |
| `difftime` | **K-planned** | none | It returns `double`, so it needs `-fpc` and the long-to-double helper. libc16 must not depend on libkitchen16, so it belongs there (§8). |
| `mktime` | **Missing** | none | The calendar code it needs exists in `timecal` (987 bytes plus 24 of data, small; linked by `gmtime`) and `fromloc` (local time to `time_t`). It needs out-of-range normalisation and `tm_isdst` handling. **Estimate:** 200–400 bytes of new code plus `timecal`. The time-related core function consumers will miss most. |
| `time` `gmtime` `localtime` | Done | H L S T (`tests/time`) | `localtime` follows `TZ` (`tzset`) |
| `strftime` | Done | H L S T | every C90 conversion, C locale; 808 bytes plus 188 of data, small |
| `asctime` `ctime` | **Missing** | none | `asctime`'s fixed format can be built from the day and month names `strftime` already has, without `printf`. `ctime(t)` is `asctime(localtime(t))`. **Estimate:** 150–250 bytes. Both share one static buffer with `localtime` only if the spec says so; libc16's `gmtime` and `localtime` do not share. |

## 4. Models, DOS versions and the 8086

- **Headers.** One set of headers for the small, compact and large models; any other model is a compile error (`<_libc16.h>`). Every C90 type above has the same size in all three except pointers (`va_list`, `NULL`, the `FILE *`s): data pointers are 2 bytes in small and 4 in compact and large. Code pointers (`atexit`, `signal`, `qsort` callbacks) are 2 bytes in small and compact and 4 in large.
- **Members.** Each member is built for all three models from the same source. Every test runs in all three. The far-data members are 10–40% larger (for example `fread` is 261 bytes small and 324 large, and `malloc` 386 and 670). §3 gives small-model sizes unless a difference matters.
- **Heap.** It differs by model (§3.13). That affects `tmpfile`, `freopen` and `strdup`-like additions only through `malloc`. None of the missing C90 functions needs the heap, except `tmpfile` if it keeps its list there (it need not).
- **DOS version.** The core startup and every C90 function provided need DOS 2.0. Among the candidates only `tmpfile`/`tmpnam` could want a later DOS: INT 21h 5Ah, unique file, and 5Bh, create new, are DOS 3.0. A DOS 2.0 fallback must be specified, or the functions must document DOS 3.0.
- **8086.** `scripts/check-8086` scans every member and test object. None of the candidates needs more than 8086 instructions.

## 5. Compiler-provided facilities

### 5.1 `char` signedness

wcc's plain `char` is unsigned by default and signed with `-j` (X). The headers have no other dependency on it (`docs/ABI.md`), apart from the `<limits.h>` defect in §3.5. `localeconv`'s `CHAR_MAX` fields (§3.6) will depend on the fix.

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

wcc defines `__STDC__`, `__STDC_VERSION__` and `_Bool` in its default mode (not with `-za`). These are relevant to C99 additions (§6). `long double` is the same as `double`.

## 6. Extensions provided now (outside C90)

These are kept separate from the C90 inventory. They are already in the headers, so they are part of the ABI that 1.00 must keep.

| Source | Interfaces |
|---|---|
| C99 | `LLONG_MIN`, `LLONG_MAX` and `ULLONG_MAX`; `long long` helpers; `_IOLBF` behaviour from C99 7.19.3 |
| POSIX / Microsoft | `fdopen`, `fileno` (macro only), `strdup`, `getcwd`, `chdir`, `mkdir`, `rmdir`, `access`, `chmod`, `stat`, `fstat`, `utime`, `open`, `close`, `read`, `write`, `lseek`, `dup`, `dup2`, `isatty`, `unlink`, `getpid`, `isascii`; `<fcntl.h>`, `<sys/types.h>`, `<sys/stat.h>`, `<sys/utime.h>` |
| Microsoft C / DOS | `stricmp`, `strnicmp`, `strlwr`, `strupr`, `_fmemcpy`, `_fullpath`, `_MAX_PATH`, `_doserrno`, `tzset`, `timezone`, `daylight`, `tzname`, `chsize`, `filelength`, `setmode`, the `spawn*` family, `<dos.h>` (`int86`…`bdos`, `_dos_*`, `_harderr`, `MK_FP`, `_psp`), `<conio.h>` (`kbhit`, `getch`, `putch`) |
| libc16 | `libc16_ltoa`, `libc16_ultoa`, `libc16_glob`, `libc16_globfree`, `libc16_systeme` |

**Namespace.** The standard headers also declare names that a strictly conforming C90 program may define itself: `fdopen` (`<stdio.h>`); `tzset`, `timezone`, `daylight` and `tzname` (`<time.h>`); `NSIG` (`<signal.h>`). Names such as `strdup` and `isascii` are in reserved families (7.13), and underscore names are reserved, so those are allowed. No program has hit a clash yet. Hiding the unreserved names behind a feature macro would break existing consumers, so the recommendation is to **document, not change** (Q8).

**Candidate additions from #47, audited first:**

| Candidate | Today | Note |
|---|---|---|
| `<stdint.h>` | missing | Header only. `int64_t` needs `long long`, which wcc has. `intptr_t` depends on the model. |
| `<stdbool.h>` | missing | Header only. wcc has `_Bool` unless `-za` (X). |
| `<inttypes.h>` | missing | The `PRI*`/`SCN*` macros matter only with libkitchen16's `printf` (which lacks C99 length modifiers: `hh`, `ll`, `j`, `z`, `t`). `strtoimax` and `imaxabs` are cheap. Defer until the formatting side supports them. |
| `strnlen` | missing | **Estimate:** about 30 bytes |
| `strcasecmp` `strncasecmp` | missing | the same as `stricmp`/`strnicmp` (59 and 75 bytes); separate members or symbol aliases |
| `getopt` | missing | POSIX, with globals `optarg`, `optind`, `opterr` and `optopt`. **Estimate:** 300–500 bytes. Its error messages go to `stderr` without `printf`. |
| `snprintf` `vsnprintf` | K | in libkitchen16 already |
| `environ` | missing | deferred at 0.06 (`docs/CONSUMERS.md`, Tcl16 and perl16) |
| `opendir` `readdir` `closedir` | missing | deferred at 0.06, with a Tcl16-local adapter |

## 7. Selective linking, measurements and test gaps

### 7.1 Selective linking

Every C90 function provided is its own member (`rand` and `srand` share their state as a communal variable, not through a member), and `tests/check-selective` proves that an unused member changes nothing. Every candidate in §3 can be its own member. The dependencies worth controlling:

- `perror` links `strerror` and its 274-byte table. `assert` links `abort`. Neither should link `fputs` or the stream engine: writing to handle 2 directly (as `abort` does) keeps `FILE` out of programs that never use streams.
- `getchar`, `puts`, `rewind` and `fgetpos`/`fsetpos` link only the stream members they call through.
- `mktime` links `timecal` and the time zone members (`tzset`, 640 bytes plus `getenv`), as `localtime` does. `asctime` should not link `strftime` (808 bytes) just for names: share the two name tables in a member of their own if both need them, and measure.
- `tmpfile` must register its cleanup through the termination table (`docs/spec/startup.md`), not through `exit`, so that programs without it are unchanged.
- `clock`, if it measures from program start, needs an init-table entry, which is linked only by `clock`.
- `setlocale`/`localeconv` link nothing.

Recorded measurements for each new member should be the ones `docs/CONSUMERS.md` already uses: code bytes per model from `wdis`, and what else it links.

### 7.2 libkitchen16 measurements to take

- **Integer-only `printf`.** libkitchen16's size table measures `printf("%g")` (5,358 bytes small). It does not show whether a program that only formats integers and strings links the floating-point conversion and the `fpc` core. This is the main question for "core-only consumers should not accidentally link expensive formatting engines" (#47), and it is **unknown**. If it does, an integer-only formatter (in either library) becomes a candidate.
- **`sscanf`'s cost**, before it is placed: an integer-only `%d %s %c %[` scanner could be core-sized, while `%e %f %g` needs `strtod` (2,364 bytes plus 704 DGROUP).

### 7.3 Test gaps in what exists

| Gap | Suggested test |
|---|---|
| `<limits.h>` and `<stddef.h>` values are not checked | a compile-time check program, built with and without `-j`, in every model: `CHAR_MIN`, `CHAR_MAX`, `sizeof` of `size_t`, `ptrdiff_t` and `wchar_t`, `wchar_t` against `L'x'`, `offsetof` |
| `<stdarg.h>` is used only inside the library (`crt/open.c`, `__cdecl`) | a default-convention variadic function in the test suite reading `int`, `long`, `long long`, a pointer and a `struct`, in every model |
| `fileno` and the `feof`/`ferror`/`getc`/`putc` macros against their functions | `#undef` tests that call the function forms |
| `EOF` and out-of-range arguments to `<ctype.h>` with `-j` | covered for values; add a `-j` build if `char` signedness ever matters there |

## 8. Cost groups and the proposed boundary

### 8.1 Inexpensive core facilities (libc16)

Each is under about 300 bytes on its own, needs no FP and links no heap:

- headers only: `<float.h>` (Q2), `<assert.h>`, `<locale.h>` (C locale), `MB_CUR_MAX`, `div_t`/`ldiv_t`, `wchar_t` in `<stdlib.h>`, `fpos_t`, `L_tmpnam`, `TMP_MAX`, `clock_t`, `CLOCKS_PER_SEC`;
- `<stdlib.h>`: `abs`, `labs`, `div`, `ldiv`, `atol`, `bsearch`, the five C-locale multibyte functions;
- `<string.h>`: `strspn`, `strtok`, `strcoll`, `strxfrm`;
- `<stdio.h>`: `getchar`, `puts`, `rewind`, `fgetpos`, `fsetpos`, `perror`, `gets` (Q5);
- `<time.h>`: `mktime`, `asctime`, `ctime`, `clock` (Q7);
- `<locale.h>`: `setlocale`, `localeconv`.

### 8.2 Moderate, still core

These need design but no FP: `freopen`, `tmpnam`, `tmpfile`.

### 8.3 Expensive groups (libkitchen16 or unsupported)

| Group | Placement | Basis |
|---|---|---|
| FP arithmetic (`-fpc` helpers) | K (done) | 960 bytes for the first operation, 2,448 for all |
| FP text conversion (`strtod`, `atof`, `%e %f %g`) | K (done) | 2,364 (`strtod`), 4,814 (`snprintf("%g")`) |
| `<math.h>` | K (done) | 1,432 (`sqrt`) to 11,480 (`pow`) |
| `difftime` | K-planned | returns `double` |
| formatted output | K (done) | Integer-only cost unknown (§7.2) |
| formatted input (`scanf` family) | K-planned | `sscanf` is libkitchen16's next item; an integer-only core `sscanf` is a borderline case for measurement |
| full locales, code pages, collation, DBCS multibyte | unsupported for 1.00 | DOS's country information is partial before DOS 3.3 (INT 21h 38h; 65h, extended information, is 3.3); a locale needs tables per code page |
| wide-character I/O (`<wchar.h>`, `<wctype.h>`) | out of scope | Amendment 1 (1995), not C90 |
| 8087 / `-fpi` emulator | unsupported | #47: no 8087 requirement; `-fpc` is the FP ABI |

### 8.4 Boundary rules proposed for #47

1. libc16 never references a libkitchen16 symbol (libkitchen16 DESIGN §2 already says this). Therefore **any interface that takes or returns `double` goes to libkitchen16**, however simple (`difftime`, all of `<math.h>`, `atof`).
2. libkitchen16 adds no startup, allocator, stream state or `errno` of its own. It uses libc16's `FILE`, `errno`, `va_list` and the termination table. libc16 0.16 kept `FILE`'s layout stable for exactly this reason. **`FILE`'s layout, `va_list` and `errno` are therefore cross-library ABI** and should be named as such in `docs/ABI.md`.
3. Declarations stay in libkitchen16's headers, which libkitchen16 owns (Q3, decided). A program that links libkitchen16 opts in with the macro `LIBC16_KITCHEN16` (decided; given as `-DLIBC16_KITCHEN16` or a `#define` before the first libc16 header). libc16's `<stdio.h>` then includes libkitchen16's `<stdio.h>` declarations, and `<stdlib.h>` its `<stdlib.h>` declarations, so a C90 program needs no extra `#include`. Without the macro, the headers are as today and declare only what libc16 provides (DESIGN §4). Details:
   - **Splitting `<kitchen16.h>`.** Today it declares both groups and includes `<stdio.h>` itself, so including it from `<stdlib.h>` would bring all of `<stdio.h>` with it. It should be split into one header per standard header. For example, `<kitchen16/stdio.h>` would hold the `printf` family and need `FILE`, `va_list` and `size_t`. `<kitchen16/stdlib.h>` would hold `strtod` and `atof`. When `difftime` is added, `<kitchen16/time.h>` would hold it and `<time.h>` would include it the same way. `<kitchen16.h>` keeps its name and must work exactly as it does today for existing programs (decided). It does that by including the parts, or, if that turns out to be impractical, by repeating their declarations; duplicate declarations of the same functions are valid C, as long as they stay identical.
   - **Placement.** Each libc16 header includes its part at the end, after its own types are defined. The part's own `#include <stdio.h>` is then a no-op under the include guard.
   - **No link dependency.** This is a header-level opt-in only. libc16's library still references nothing of libkitchen16's. Defining the macro without libkitchen16's `include/` on the path fails to compile, visibly, because `-x` hides every other header.
   - **Testing.** libc16's tests need a stub of the two part headers, so that the opt-in is tested without fetching libkitchen16. libkitchen16's own tests should include only standard headers with the macro defined.
4. A function whose cheapest implementation needs no FP stays in libc16 even if it is "formatting-like" (`asctime`, `perror`, `assert`), provided it does not link the stream engine.

## 9. Recommended tickets, in order

Each one is small, has its own spec and tests in every model, records member sizes per model, and keeps `tests/check-selective` passing. Spec first, as decision 6 requires.

| # | Ticket | Kind | Why first |
|---|---|---|---|
| 1 | `<limits.h>`: `CHAR_MIN`/`CHAR_MAX` from `__CHAR_SIGNED__`; check tests for `<limits.h>`/`<stddef.h>` with and without `-j` | defect | wrong values today; blocks `localeconv` |
| 2 | `<float.h>` (placement per Q2) and `<assert.h>` | headers | required (freestanding) or cheap and common |
| 3 | `<stdarg.h>` consumer-convention test; name `FILE`, `va_list` and `errno` as cross-library ABI in `docs/ABI.md` | test, doc | protects libkitchen16 |
| 4 | `puts`, `getchar`, `rewind`, `perror` | stdio | most used by consumers that dropped `printf` |
| 5 | `abs`, `labs`, `div`, `ldiv`, `div_t`, `ldiv_t`, `atol`, `bsearch` (after the struct-return experiment, Q6) | stdlib | tiny |
| 6 | `strspn`, `strtok`, `strcoll`, `strxfrm` | string | tiny |
| 7 | `mktime`, `asctime`, `ctime` | time | `mktime` is the gap ports hit most |
| 8 | `fgetpos`, `fsetpos`, `fpos_t`, `gets` (per Q5) | stdio | completes the unformatted set |
| 9 | `<locale.h>` C locale; `wchar_t`, `MB_CUR_MAX` and the five multibyte functions in `<stdlib.h>` | locale | depends on ticket 1 |
| 10 | `clock`, `clock_t`, `CLOCKS_PER_SEC` (per Q7) | time | needs a decision |
| 11 | `freopen` | stdio | moderate |
| 12 | `tmpnam`, `tmpfile`, `L_tmpnam`, `TMP_MAX` (DOS 2.0 fallback) | stdio | moderate; termination-table cleanup |
| 13 | `<stdio.h>` and `<stdlib.h>`: include libkitchen16's parts under `LIBC16_KITCHEN16` (§8.4), tested with stub parts | headers | with K3, so that the names agree |
| K1 | libkitchen16: measure integer-only `printf`; `difftime`; `sscanf` (then `fscanf`/`scanf`) | optional | separate repository |
| K2 | libkitchen16: `%n` and `%p` in the `printf` family (`%p` as `SSSS:OOOO` with far data and `OOOO` in small is a proposal; specify it) | optional | completes 7.9.6.1 |
| K3 | libkitchen16: split `<kitchen16.h>` into per-standard-header parts. `<kitchen16.h>` is not renamed and still works as today, including the parts or repeating them; a test includes it alone, and with the parts | optional | needed by ticket 13 |
| P1 | after the C90 core: `<stdint.h>`, `<stdbool.h>`, `strnlen`, `strcasecmp`/`strncasecmp`, `getopt` | post-C90 | separate from C90 |

### 9.1 Proposed acceptance criteria for core 1.00

1. Every C90 header exists in the libc16 release tree, except `<math.h>`, which libkitchen16 provides (or as Q2 decides). With `LIBC16_KITCHEN16`, `<stdio.h>` and `<stdlib.h>` declare every C90 function in them that libkitchen16 provides.
2. Every C90 interface in §3 is **Done** in libc16, **K** in a released libkitchen16, or listed as **Unsupported** with its reason in this document. Nothing remains **Missing** or **K-planned** without an issue number.
3. Every core interface has a spec, a test run in all three models, and sizes per model recorded in `docs/CONSUMERS.md` or the spec. `tests/check-selective` and `check-8086` pass.
4. The defect in §3.5 is fixed and its check is in `make test`.
5. Every existing consumer pinned in `docs/CONSUMERS.md` builds, unchanged or with documented changes, against 1.00, with no size change except from functions it newly calls.
6. `docs/ABI.md` names the interfaces libkitchen16 depends on and the 1.00 policy for changing them.
7. This matrix is updated to 1.00 and shipped in the release's `docs/` (it is not staged yet: `Makefile` `DOCS`).

## 10. Questions for the maintainer

- **Q1. Decided:** the optional library is `gr-dos/libkitchen16`. #47's list should be updated, because libkitchen16 already has the `printf` family, `strtod`/`atof` and `<math.h>`.
- **Q2.** Should `<float.h>` ship with libc16 (no code; required even for freestanding) or with libkitchen16 (with the FP it describes)? Recommendation: **libc16**, because it describes the compiler and costs nothing.
- **Q3. Decided:** the declarations stay in libkitchen16's header, split if necessary. `<stdio.h>` and `<stdlib.h>` include them when the program defines an opt-in macro (§8.4; tickets 13 and K3). The macro is `LIBC16_KITCHEN16`. `<kitchen16.h>` keeps its name and its current behaviour.
- **Q4. Decided:** `%n` and `%p` are to be added to libkitchen16 (ticket K2).
- **Q5.** Should `gets` be provided for C90 completeness (with a warning in the spec) or excluded deliberately? Recommendation: **provide**; it is small and only linked when called.
- **Q6.** Before `div`/`ldiv`: run the struct-return experiment for `__cdecl` functions in each model.
- **Q7.** `clock`: time since start from BIOS ticks with `CLOCKS_PER_SEC` 1000 (Microsoft's choice; the granularity is about 55 ms), or `(clock_t)-1`? Recommendation: **ticks since start**, with an init-table entry that is linked only by `clock`.
- **Q8.** Should the unreserved extension names in the standard headers (§6) be documented as they are, or hidden behind a feature macro? Recommendation: **document**, because hiding them breaks consumers.
