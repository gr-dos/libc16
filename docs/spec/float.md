# Spec: characteristics of floating types

**Header:** `<float.h>`  
**Members:** none: the header is macros only  
**Tests:** `tests/float` (run by `tests/run-dos`, in every model)

This is the behavioural spec an implementation is written from (decision 6). It does not describe any existing implementation.

## Sources

- C89 5.2.4.2.2 (the characteristics of floating types) and 7.1.5.
- IEEE 754-1985, for the binary32 and binary64 formats.
- Our own experiments with `wcc`: `sizeof (float)` is 4 and `sizeof (double)` and `sizeof (long double)` are 8, in every model; floating constants are converted to the nearest representable value.
- gr-dos/libkitchen16's `docs/spec/fpc.md`: its `-fpc` helpers implement binary64 arithmetic rounding to nearest, ties to even.

## What it describes

`<float.h>` describes `wcc`'s floating types: `float` is IEEE binary32, and `double` and `long double` are both IEEE binary64. It is part of libc16 (C90 coverage decision Q2) because even a freestanding implementation must provide it, and it costs nothing: it declares no function and links nothing. It does not mean that libc16 does floating-point arithmetic. A program that does links gr-dos/libkitchen16 and is compiled with `-fpc` (`docs/C90-COVERAGE.md` §5.2), and these values are a contract that libkitchen16's helpers meet.

Every macro is a constant expression; those of integer type can be used in `#if`.

| Macro | Value |
|---|---|
| `FLT_RADIX` | `2` |
| `FLT_ROUNDS` | `1` (to nearest), the rounding of libkitchen16's helpers |
| `FLT_MANT_DIG`, `DBL_MANT_DIG`, `LDBL_MANT_DIG` | `24`, `53`, `53` |
| `FLT_DIG`, `DBL_DIG`, `LDBL_DIG` | `6`, `15`, `15` |
| `FLT_MIN_EXP`, `DBL_MIN_EXP`, `LDBL_MIN_EXP` | `(-125)`, `(-1021)`, `(-1021)` |
| `FLT_MIN_10_EXP`, `DBL_MIN_10_EXP`, `LDBL_MIN_10_EXP` | `(-37)`, `(-307)`, `(-307)` |
| `FLT_MAX_EXP`, `DBL_MAX_EXP`, `LDBL_MAX_EXP` | `128`, `1024`, `1024` |
| `FLT_MAX_10_EXP`, `DBL_MAX_10_EXP`, `LDBL_MAX_10_EXP` | `38`, `308`, `308` |
| `FLT_MAX` | `3.40282347E+38F`: binary32 `7F7FFFFF` |
| `FLT_EPSILON` | `1.19209290E-07F`: `34000000` (2⁻²³) |
| `FLT_MIN` | `1.17549435E-38F`: `00800000` (2⁻¹²⁶) |
| `DBL_MAX`, `LDBL_MAX` | `1.7976931348623157E+308`, with `L` for `LDBL_MAX`: binary64 `7FEFFFFFFFFFFFFF` |
| `DBL_EPSILON`, `LDBL_EPSILON` | `2.2204460492503131E-16` (`L`): `3CB0000000000000` (2⁻⁵²) |
| `DBL_MIN`, `LDBL_MIN` | `2.2250738585072014E-308` (`L`): `0010000000000000` (2⁻¹⁰²²) |

Each decimal constant has 9 (`float`) or 17 (`double`) significant digits, enough to convert to exactly the bit pattern shown. `FLT_MIN` and `DBL_MIN` are the smallest *normalised* values; binary32 and binary64 also have subnormals below them, which C89 does not describe.

## Tests

`tests/float`, in every model, with no floating-point arithmetic (so no `-fpc` helper is linked):

- `fvalues`: the integer macros are checked with `#if`; each floating macro initialises a static `float`, `double` or `long double`, whose bytes are compared with the bit pattern in the table. It also checks that `sizeof` the three types is 4, 8 and 8, and that each macro has its type (by `sizeof` of the macro).
- `tests/float/members` checks that `fvalues` links nothing for `<float.h>`.
