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
- **Without `NDEBUG`:** `assert(expression)` is a `void` expression that evaluates `expression` once. If it compares equal to 0, it calls `__libc16_assert` with the text of the argument as written (`#expression`, not macro-expanded), `__FILE__` and `(unsigned)__LINE__`. Otherwise it does nothing more.

`assert` is a macro only; there is no function named `assert`, as 7.2 allows (`#undef assert` leaves nothing to call). The declaration of `__libc16_assert` is guarded, so including the header twice is valid C. `assert` can be used wherever a `void` expression can, for example in a comma expression.

### Line numbers above 65535

C89 6.8.4 requires `#line` to accept only 1 to 32767, so 65535 is beyond the requirement. Our own experiments with `wcc`: it accepts `#line` up to 4294967295 and counts lines in 32 bits, but `__LINE__` has type `int`. Converting it to `unsigned` or `unsigned long` (including a cast, or an `unsigned long` parameter) keeps only the low 16 bits; only an expression such as `__LINE__ + 0UL` keeps the whole value. Passing a `__LINE__` above 65535 to an `unsigned` parameter without a cast gives warning W106, which `-we` makes an error.

So the macro casts `__LINE__` to `unsigned`: an assertion on any line compiles without a warning, and a line above 65535 is reported modulo 65536. Passing the whole line as `unsigned long` was measured and not adopted: in the small, compact and large models it costs 18, 19 and 23 more bytes in `assert`, links `__U4D` (59 bytes, small) for the division, and adds 3 or 4 bytes to *every* assertion in the program, to serve source files longer than 65535 lines.

## `void __libc16_assert(const char *expr, const char *file, unsigned line)`

`__cdecl`; its symbol is `___libc16_assert`. A program does not call it directly: the name is reserved (7.1.3), and only the macro uses it. With far data (compact and large) the two strings are far pointers.

1. Writes to handle 2, with INT 21h function 40h and nothing else, the bytes

   `Assertion failed: ` *expr* `, file ` *file* `, line ` *line* CR LF

   where *line* is `line` in decimal without leading zeros (0 to 65535; see "Line numbers above 65535"). This is the form of Microsoft C 5.1's message. Errors from the writes are ignored, and the message may be written in several calls. Nothing goes through a stream: pending output in `stdout` or `stderr`'s buffer is not written first, and is not written at all (as with `abort`).
2. Calls `abort` (`docs/spec/stdlib.md`), which raises `SIGABRT` if a handler is set, writes `abnormal program termination` and CR LF to handle 2, and ends the program with exit code 3, running no `atexit` function.

Size: 131 bytes of code and 38 of data in the small model, 155 and 38 in compact, 157 and 38 in large, plus `abort`.

It does not return. It links only `abort`, not `FILE`, the stream engine, `errno` or the startup's other members, and does not need the startup (`docs/spec/startup.md`, "Programs without the startup"). A program that never expands `assert` without `NDEBUG` links nothing.

## Tests

`tests/assert`, in every model:

- `assertok`: true assertions, with side effects that must happen exactly once; then `NDEBUG` defined and `<assert.h>` included again, and a false assertion with side effects that must not happen; then `NDEBUG` undefined and the header included a third time, and a true assertion is evaluated again. `assert` in a comma expression. Exit code 0.
- `assertf`: makes handle 2 the file `ASSERT.ERR`, registers an `atexit` function (which must not run), and fails an assertion whose text includes a macro name, under `#line 70196 "assertf.c"`, which compiles without a warning with `-we` and is reported as line 4660 (70196 modulo 65536). Exit code 3.
- `assertck`: checks that `ASSERT.ERR` holds exactly `Assertion failed: n + ONE == 3, file assertf.c, line 4660` CR LF followed by `abnormal program termination` CR LF.
- `assertnd`: `NDEBUG` only, with `n` starting at 0, `assert(++n)` and `assert(0)`; returns `n`, so exit code 0 shows that neither argument was evaluated.
- `tests/assert/members` checks that `assertnd` links only `cstart` (a program whose assertions are all disabled links neither `assert` nor `abort`), that `assertok` links `assert` and `abort` (its enabled assertions reference `__libc16_assert`) and no stream member, and that `assertf` links nothing more for the assertion.
