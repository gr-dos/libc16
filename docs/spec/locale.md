# Spec: localization

**Header:** `<locale.h>`  
**Members:** `setlocal` (`setlocale`), `lconv` (`localeconv`) and `lconvs` (`__libc16_localeconv_s`, the same for programs whose plain `char` is signed), in each of the small, compact and large libraries (decision 11)  
**Tests:** `tests/locale` (run by `tests/run-dos`, in every model; `lconv` with and without `-j`)

This is the behavioural spec an implementation is written from (decision 6). It does not describe any existing implementation.

## Sources

- C89 7.4 (`<locale.h>`, `struct lconv`, `setlocale`, `localeconv`) and 5.2.4.2.1 (`CHAR_MAX`).
- The Microsoft C 5.1 run-time library reference, for the values of the `LC_` macros.
- `docs/C90-COVERAGE.md` §3.6 and §5.1 (F2), for the design below, and `docs/ABI.md` for `-j` and `__CHAR_SIGNED__`.

## Scope

libc16 has one locale, `"C"`. Every function that C89 makes depend on the locale already behaves as in the C locale (`docs/spec/ctype.md`, `string.md`, `format.md`, `time.md`), so `<locale.h>` declares what is already true. Other locales, DOS's country information (INT 21h 38h) and code pages are not supported.

## `<locale.h>`

- `NULL`, and `struct lconv` with C89's members in C89's order: the `char *` members `decimal_point`, `thousands_sep`, `grouping`, `int_curr_symbol`, `currency_symbol`, `mon_decimal_point`, `mon_thousands_sep`, `mon_grouping`, `positive_sign` and `negative_sign`, then the `char` members `int_frac_digits`, `frac_digits`, `p_cs_precedes`, `p_sep_by_space`, `n_cs_precedes`, `n_sep_by_space`, `p_sign_posn` and `n_sign_posn`.
- `LC_ALL` 0, `LC_COLLATE` 1, `LC_CTYPE` 2, `LC_MONETARY` 3, `LC_NUMERIC` 4 and `LC_TIME` 5, Microsoft C's values.

## `char *setlocale(int category, const char *locale)`

- `category` other than the six `LC_` values: returns a null pointer.
- `locale` a null pointer (a query), `"C"` or `""` (the native locale, which is also `"C"` here): returns a pointer to the string `"C"`, which the program must not change. The locale stays `"C"`.
- Any other `locale`: returns a null pointer, and the locale is unchanged.

It links no other member.

## `struct lconv *localeconv(void)`

Returns a pointer to a static `struct lconv` with the C locale's values (C89 7.4.2.1): `decimal_point` is `"."`, the other nine strings are `""`, and the eight `char` members are `CHAR_MAX`, meaning "not available". The program must not change it; no library function changes it.

**`CHAR_MAX` and plain `char`'s signedness.** `CHAR_MAX` is 255 when plain `char` is unsigned (`wcc`'s default) and 127 when the program is compiled with `-j` (`<limits.h>`, `docs/ABI.md`). A value stored in the library, which is built without `-j`, would be 255 to one program and -1 to the other, so there are two structures, in two members:

- `localeconv`, whose `char` members hold 255, for programs without `-j`;
- `__libc16_localeconv_s`, whose `char` members hold 127, for programs with `-j`.

`<locale.h>` declares `localeconv` as a function, and when `__CHAR_SIGNED__` is defined (that is, under `-j`) also declares `__libc16_localeconv_s` and defines `localeconv` as an object-like macro naming it (`#define localeconv __libc16_localeconv_s`). So in a program under `-j` every use of the name, a call `localeconv()`, a parenthesised call `(localeconv)()` and the function's address `localeconv` or `&localeconv`, names the function for its own `CHAR_MAX`, from one library, and links only that member; it costs nothing at run time. A program whose translation units differ in `-j` gets both structures, one in each unit, and links both members. Passing a `struct lconv` from one such unit to another is allowed, but the reader interprets its `char` members with its own plain `char`: the unsigned structure's 255 reads as -1 where `char` is signed (*tested*). No run-time workaround is provided; each unit should call `localeconv` itself. The one way left to reach the other structure is to remove the macro: a program under `-j` that does `#undef localeconv` and then calls `localeconv` gets the unsigned structure, whose `char` members read as -1; that is not supported. (Until #83, the macro was function-like, so `(localeconv)()` and the address got the unsigned structure under `-j`.)

Each member holds its own structure (20 bytes of pointers in the small model, 40 with far data, and 8 `char`s) and the two strings, and links nothing.

## Constraints

All are `__cdecl` (`docs/ABI.md`). 8086 instructions only. A program links only the members it calls.

## Tests

`tests/locale/lconv` is built twice, without `-j` (`lconv`) and with it (`lconvj`), in every model. Each checks every member of `*localeconv()` against its own `CHAR_MAX` and the strings above, that two calls return the same pointer, and that `(localeconv)()` and calls through `localeconv` and `&localeconv` taken as function pointers return it too, and `setlocale` with every category and with a null pointer, `"C"`, `""`, `"POSIX"`, `"en_US"` and an invalid category. `tests/locale/members` checks that `lconv` links the member `lconv` and not `lconvs`, and `lconvj` the reverse. `tests/locale/lmix` links a translation unit built without `-j` and one built with it (`tests/locale/half/lmixj.c`); each calls `localeconv` and checks its own `CHAR_MAX` values, and the program links both members.
