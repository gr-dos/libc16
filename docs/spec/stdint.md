# Spec: integer types of given widths

**Header:** `<stdint.h>`  
**Members:** none: the header is types and macros only  
**Tests:** `tests/check-abi` (`tests/abi/stdint.c`, every model, with and without `-j` and with `-za`); `tests/stdint` (run by `tests/run-dos`, in every model)

This is the behavioural spec an implementation is written from (decision 6). It does not describe any existing implementation.

## Sources

- C99 7.18 (integer types `<stdint.h>`) and 6.4.4.1 (the type of an integer constant). The header is a post-C90 addition (`docs/C90-COVERAGE.md` §6, ticket P1, #63); C90 programs that do not include it are unaffected.
- Our own experiments with `wcc`: `char` is 8 bits, `short` and `int` 16, `long` 32 and `long long` 64, in every model and in every language mode, `-za` included; all are two's complement with no padding bits. A data pointer is 2 bytes in the small model and 4 (offset in the low word, segment in the high one) in the compact and large models; a function pointer is 2 bytes except in the large model, where it is 4.
- `docs/ABI.md`, "Memory models"; `<stddef.h>`, `<signal.h>` and `<stdlib.h>` for `ptrdiff_t` (`int`), `size_t` (`unsigned`), `sig_atomic_t` (`int`) and `wchar_t` (`unsigned short`).

## What it describes

The header declares no function and no object, so including it links nothing and changes no program's size. It works in every mode `wcc` accepts for libc16's headers, `-za` (strict C89) included, since `long long` is accepted there too.

### Types

| Types | Signed | Unsigned |
|---|---|---|
| `int8_t`, `int_least8_t` | `signed char` | `unsigned char` |
| `int16_t`, `int_least16_t` | `int` | `unsigned` |
| `int32_t`, `int_least32_t` | `long` | `unsigned long` |
| `int64_t`, `int_least64_t` | `long long` | `unsigned long long` |
| `int_fast8_t`, `int_fast16_t` | `int` | `unsigned` |
| `int_fast32_t` | `long` | `unsigned long` |
| `int_fast64_t` | `long long` | `unsigned long long` |
| `intptr_t` | `int` (small), `long` (compact, large) | `unsigned`, `unsigned long` |
| `intmax_t` | `long long` | `unsigned long long` |

The unsigned type of each row is `u` and its name (`uint8_t`, `uint_fast16_t`, `uintptr_t`, `uintmax_t`, ...). Each is exactly the type shown, not merely one of the same size: `int16_t *` and `int *` are the same type, and `int16_t *` and `short *` are not, although `short` is also 16 bits. `int` was chosen for the 16-bit types because it is what `int` arithmetic, `size_t` (`unsigned`) and `ptrdiff_t` already use.

- **The fast 8-bit types are `int` and `unsigned`.** The 8086 can operate on bytes, but a byte operand must be extended to a word for most arithmetic, indexing and every function argument, so a 16-bit type is the fastest that holds 8 bits.
- **`intptr_t` holds any data pointer.** Converting a data pointer to `intptr_t` or `uintptr_t` and back gives a pointer equal to the original, in every model, for an object anywhere (`DGROUP`, the stack, or a far segment in the compact and large models). In the compact and large models the value is the segment times 65536 plus the offset, so two pointers to the same byte through different segments give different values; arithmetic on the integer is not pointer arithmetic. Function pointers fit too in the small model (2 bytes) and the large model (4 bytes); in the compact model a function pointer is 2 bytes and also fits, though C99 does not promise any of this.
- **`long long` is 64 bits.** Arithmetic on `int64_t` and `uint64_t` beyond addition, subtraction and comparison calls the compiler's helpers in libc16 (`docs/ABI.md`, "Arithmetic helpers"), as `long long` does.

### Limits

Every limit is an integer constant expression usable in `#if`, with the type an object of its type has after the integer promotions (C99 7.18.2), so the 8-bit limits are `int` and `UINT16_MAX` is `unsigned`:

| Macros | Value |
|---|---|
| `INT8_MIN`, `INT8_MAX`, `UINT8_MAX` | -128, 127, 255 |
| `INT16_MIN`, `INT16_MAX`, `UINT16_MAX` | -32768, 32767, 65535 |
| `INT32_MIN`, `INT32_MAX`, `UINT32_MAX` | -2147483648, 2147483647, 4294967295 |
| `INT64_MIN`, `INT64_MAX`, `UINT64_MAX` | -9223372036854775808, 9223372036854775807, 18446744073709551615 |
| `INT_LEASTn_MIN` ... | those of the exact-width type of the same width |
| `INT_FAST8_MIN`, `INT_FAST8_MAX`, `UINT_FAST8_MAX` | those of 16 bits, the type being `int` |
| `INT_FASTn_MIN` ... (16, 32, 64) | those of the exact-width type |
| `INTPTR_MIN`, `INTPTR_MAX`, `UINTPTR_MAX` | those of 16 bits (small), 32 bits (compact, large) |
| `INTMAX_MIN`, `INTMAX_MAX`, `UINTMAX_MAX` | those of 64 bits |
| `PTRDIFF_MIN`, `PTRDIFF_MAX` | -32768, 32767 (`int`) |
| `SIG_ATOMIC_MIN`, `SIG_ATOMIC_MAX` | -32768, 32767 (`int`) |
| `SIZE_MAX` | 65535 (`unsigned`) |
| `WCHAR_MIN`, `WCHAR_MAX` | 0 and 65535, `unsigned` (`wchar_t` is `unsigned short`, which promotes to `unsigned`) |

The minima are written as an expression (`(-32767 - 1)`), because a constant such as `-32768` is the negation of `32768`, which is a `long`.

**Not provided:** `WINT_MIN` and `WINT_MAX`. C99 puts them here, but they describe `wint_t`, which is declared by `<wchar.h>` and `<wctype.h>`; libc16 has neither, and defining the limits of a type that does not exist would mislead. They are added with `wint_t` if those headers are.

### Constant macros

`INTn_C(value)` and `UINTn_C(value)` for n = 8, 16, 32 and 64, and `INTMAX_C` and `UINTMAX_C`, expand to an integer constant with the value given and the type of the least type after promotion: `INT8_C`, `UINT8_C` and `INT16_C` add nothing (`int`), `UINT16_C` adds `U`, `INT32_C` `L`, `UINT32_C` `UL`, `INT64_C` and `INTMAX_C` `LL`, and `UINT64_C` and `UINTMAX_C` `ULL`. The argument must be an unsuffixed decimal, octal or hexadecimal constant within the type's range, or a macro that expands to one: the suffix is pasted through a second, private macro (`_LIBC16_PASTE`), so the argument is expanded first and `UINT32_C(SECTORS)`, with `SECTORS` defined as `1024`, is `1024UL`, not `SECTORSUL` (#88 F3). The results can be used in `#if`.

## Not provided: `<inttypes.h>`

Deferred (#63): its `PRI*` and `SCN*` macros are only useful with libkitchen16's formatted I/O, which does not yet support C99's length modifiers (`hh`, `ll`, `j`, `z`, `t`).

## Tests

`tests/abi/stdint.c` is compiled by `tests/check-abi` in every model, with and without `-j` and with `-za`, and includes the header twice. It compiles only if every type is exactly the one in the table (a pointer to each converts to and from a pointer to that type without a diagnostic, which `-wx -we` makes an error), each limit has its value and its promoted type (size, and sign), the signed limits are two's complement and the maxima half the unsigned type's, `SIZE_MAX` and `PTRDIFF_MAX` agree with `<limits.h>`, each constant macro has its type, also with an argument that is a macro expanding to a decimal, hexadecimal or octal constant (value, type, and in `#if`), and the limits work in `#if`. Three controls must not compile, showing the checks can fail: `int16_t` taken as `short`, `65535` taken as `unsigned` (it is `long`), and `-32768` taken as `int`.

`tests/stdint/ptrint` converts pointers to an object in `DGROUP`, one on the stack and (compact and large) one in a far segment to `intptr_t` and `uintptr_t` and back, and checks that each compares equal to the original and, in the compact and large models, that the value is segment and offset; in the large model it converts a function pointer through `intptr_t` and calls it. It checks the exact-width types at their limits, and that it links only `cstart`.
