# Spec: boolean type and values

**Header:** `<stdbool.h>`  
**Members:** none: the header is macros only  
**Tests:** `tests/check-abi` (`tests/abi/stdbool.c`, every model, with and without `-j`, and with `-za`); `tests/stdbool` (run by `tests/run-dos`, in every model)

This is the behavioural spec an implementation is written from (decision 6). It does not describe any existing implementation.

## Sources

- C99 7.16 (boolean type and values `<stdbool.h>`) and 6.3.1.2 (conversion to `_Bool`). The header is a post-C90 addition (`docs/C90-COVERAGE.md` §6, ticket P1, #63).
- Our own experiments with `wcc`: `_Bool` is a keyword in its default mode and with `-za99` (and `-zastd=c89` or `c99`), one byte, and converting any nonzero scalar to it gives 1. With `-za` (strict C89) `_Bool` is not a keyword, and `wcc` defines `_NO_EXT_KEYS`.

## What it describes

| Macro | Expansion |
|---|---|
| `bool` | `_Bool` |
| `true` | `1` |
| `false` | `0` |
| `__bool_true_false_are_defined` | `1` |

`true`, `false` and `__bool_true_false_are_defined` are integer constants usable in `#if`. `bool` is the compiler's own `_Bool`, never a typedef of a narrower integer type: converting a value to `bool` gives 1 for any nonzero value (`(bool)256`, a `long` of `0x10000`, a non-null data or function pointer) and 0 for zero, where `unsigned char` would keep only the low byte. A `bool` is 1 byte. As C99 7.16 allows, a program may `#undef` and redefine `bool`, `true` and `false`.

The header declares nothing else and links nothing.

### With `-za`

`-za` removes `_Bool`, and no other type behaves like it, so the header does not fall back to one: it stops the compilation with

    #error <stdbool.h> needs _Bool, which wcc does not have with -za: compile without -za, or with -za99

A replacement such as `unsigned char` or `int` would compile, but `bool b = 256;` would give 0, and `b == true` would fail for a nonzero value that is not 1, silently. The condition is `_NO_EXT_KEYS`, which `wcc` defines only for `-za`. A C89 program that wants a boolean type under `-za` must define its own.

## Tests

`tests/abi/stdbool.c` is compiled by `tests/check-abi` in every model, with and without `-j`, and includes the header twice. It compiles only if `bool` is exactly `_Bool` (pointer compatibility), one byte, and conversions of 2, 256, `0x10000L` and -1 give 1 and of 0 give 0, if the three macros have their values in `#if`, and if `bool`, `true` and `false` can be undefined and `bool` redefined. With `-za` it must fail with the header's `#error`, and with `-DWRONG` (`_Bool` replaced by `unsigned char`) the conversion checks must fail.

`tests/stdbool/bools` converts at run time a `long` of `0x10000`, an `unsigned` of `0x100`, a data pointer, a function pointer and 0, checks a `bool` array's size and `bool` arithmetic and `!`, and checks that it links only `cstart`.
