# Spec: diagnostics

**Header:** `<assert.h>`  
**Members:** `assert` (the function `__libc16_assert`), in each of the small, compact and large libraries (decision 11)  
**Tests:** `tests/assert` (run by `tests/run-dos`, in every model)

This is the behavioural spec an implementation is written from (decision 6). It does not describe any existing implementation.

## Sources

- C89 7.2 (`<assert.h>`, `NDEBUG`, `assert`) and 7.1.2 (a header may be included more than once).
- The Microsoft C 5.1 run-time library reference, for the form of the message.
- INT 21h function 40h (write): Ralf Brown's Interrupt List.
- `docs/spec/stdlib.md` (`abort`) and `docs/ABI.md` (`__cdecl`).

## The header

`<assert.h>` has no include guard around `assert`, as 7.2 requires: every inclusion first does `#undef assert` and then defines it again from whether `NDEBUG` is defined *at that point*. A program can therefore turn assertions off and on again in one source file.

- **With `NDEBUG` defined:** `#define assert(ignore) ((void)0)`. The argument is not evaluated, so its side effects do not happen.
- **Without `NDEBUG`:** `assert(expression)` is a `void` expression that evaluates `expression` once. If it compares equal to 0, it calls `__libc16_assert` with the text of the argument as written (`#expression`, not macro-expanded), `__FILE__` and `__LINE__`. Otherwise it does nothing more.

`assert` is a macro only; there is no function named `assert`, as 7.2 allows (`#undef assert` leaves nothing to call). The declaration of `__libc16_assert` is guarded, so including the header twice is valid C. `assert` can be used wherever a `void` expression can, for example in a comma expression.

## `void __libc16_assert(const char *expr, const char *file, unsigned line)`

`__cdecl`; its symbol is `___libc16_assert`. A program does not call it directly: the name is reserved (7.1.3), and only the macro uses it. With far data (compact and large) the two strings are far pointers.

1. Writes to handle 2, with INT 21h function 40h and nothing else, the bytes

   `Assertion failed: ` *expr* `, file ` *file* `, line ` *line* CR LF

   where *line* is `line` in decimal without leading zeros (0 to 65535). This is the form of Microsoft C 5.1's message. Errors from the writes are ignored, and the message may be written in several calls. Nothing goes through a stream: pending output in `stdout` or `stderr`'s buffer is not written first, and is not written at all (as with `abort`).
2. Calls `abort` (`docs/spec/stdlib.md`), which raises `SIGABRT` if a handler is set, writes `abnormal program termination` and CR LF to handle 2, and ends the program with exit code 3, running no `atexit` function.

Size: 131 bytes of code and 38 of data in the small model, 155 and 38 in compact, 157 and 38 in large, plus `abort`.

It does not return. It links only `abort`, not `FILE`, the stream engine, `errno` or the startup's other members, and does not need the startup (`docs/spec/startup.md`, "Programs without the startup"). A program that never expands `assert` without `NDEBUG` links nothing.

## Tests

`tests/assert`, in every model:

- `assertok`: true assertions, with side effects that must happen exactly once; then `NDEBUG` defined and `<assert.h>` included again, and a false assertion with side effects that must not happen; then `NDEBUG` undefined and the header included a third time, and a true assertion is evaluated again. `assert` in a comma expression. Exit code 0.
- `assertf`: makes handle 2 the file `ASSERT.ERR`, registers an `atexit` function (which must not run), and fails an assertion whose text includes a macro name, under `#line 4660 "assertf.c"`. Exit code 3.
- `assertck`: checks that `ASSERT.ERR` holds exactly `Assertion failed: n + ONE == 3, file assertf.c, line 4660` CR LF followed by `abnormal program termination` CR LF.
- `tests/assert/members` checks that `assertok` links `assert` and `abort` (its enabled assertions reference `__libc16_assert`) and no stream member, and that `assertf` links nothing more for the assertion.
