# Spec: strings and memory

**Header:** `<string.h>`; `<strings.h>` for `strcasecmp` and `strncasecmp`  
**Members:** one per function  
**Tests:** `tests/string` (`strspn` and `strtok` in `tests/string/tokens`, `strcoll` and `strxfrm` in `tests/string/coll`, lengths past 32767 in `tests/string/long`, `strupr` in `tests/string/upper`, `memchr` in `tests/string/memchr`, the copies and fills in `tests/string/copy`, `strnlen` in `tests/string/strnlen`, `strcasecmp` and `strncasecmp` in `tests/string/casecmp`), `tests/memperf` (their time)

This is the behavioural spec an implementation is written from (decision 6). It does not describe any existing implementation.

## Sources

- C89 7.11 (string handling): `memchr`, `memcmp`, `memcpy`, `memmove`, `memset`, `strcat`, `strchr`, `strcmp`, `strcpy`, `strerror`, `strlen`, `strncat`, `strncmp`, `strncpy`, `strpbrk`, `strrchr`, `strcspn`, `strstr`, `strspn`, `strtok`, `strcoll` and `strxfrm`; 7.4.1.1 for the C locale, the only one libc16 has.
- Microsoft C 5.1 run-time library reference, for the Microsoft names `strdup`, `stricmp`, `strlwr`, `strupr` and `strnicmp`; Microsoft C 6.0's and Open Watcom's documentation of `_fmemcpy`.
- POSIX.1-2008 (IEEE Std 1003.1-2008), for `strnlen`, and `strcasecmp` and `strncasecmp` (POSIX's `<strings.h>`, here in `<string.h>`), post-C90 additions (`docs/C90-COVERAGE.md` §6, ticket P1, #63).
- `docs/spec/io.md` for the `errno` values `strerror` describes.

## Standard functions

Full C89 semantics. In particular: comparisons (`memcmp`, `strcmp`, `strncmp`) compare as `unsigned char` and return a negative, zero or positive `int`; `strchr` and `strrchr` find the terminating null when `c` is `'\0'`; `memcpy` of overlapping objects is undefined, and `memmove` copies as if through a temporary; `strncpy` pads with nulls to `n` bytes and does not terminate a source of `n` or more characters; `strncat` appends at most `n` characters and always a terminator; `strpbrk` returns the first character of `s` that is in `accept`, or a null pointer; `strcspn(s, reject)` is the length of the initial part of `s` containing no character of `reject` (`strlen(s)` if `reject` is empty); `strstr(s, find)` returns the first occurrence of the string `find` in `s`, `s` itself if `find` is empty, or a null pointer; `memchr(s, c, n)` returns a pointer to the first of the `n` bytes at `s` equal to `c` converted to `unsigned char`, or a null pointer: it examines exactly those bytes, stopping at none of them, so a null byte is found like any other and nothing past the `n`th is read; `n` of 0 is valid for the `mem` functions and the `strn` functions.

- **`size_t strspn(const char *s, const char *accept)`:** the length of the initial part of `s` that consists only of characters in `accept` (0 if `accept` is empty).
- **`char *strtok(char *s, const char *delim)`:** C89 7.11.5.8. A call with `s` not null starts a new string; a call with a null pointer continues the one before. Each call skips characters in `delim` (which may differ from call to call), returns a pointer to the next token, and overwrites the character that ends it with a null; if only delimiters remain, it returns a null pointer, and so does every later call with a null pointer until a new string is given. The position is kept in one static pointer (a near pointer in the small model, far in compact and large), shared by every caller, so `strtok` is not reentrant. A null-pointer call before any string is given returns a null pointer. A new string may be given before the previous one is exhausted; the rest of the abandoned one is left as it is. Delimiters are compared as characters, so 0x80 to 0xFF work as any other; with an empty `delim` the whole rest of the string is one token. (*tested*: `tests/string/tokens`, each of these in every model.)
- **`int strcoll(const char *s1, const char *s2)`:** in the C locale, `strcmp`. Its own member, which links `strcmp`.
- **`size_t strxfrm(char *dst, const char *src, size_t n)`:** in the C locale the transformation is the identity, so that `strcmp` of two results orders as `strcoll` of the originals. Copies `src`, with its terminator, to `dst` if `strlen(src)` is less than `n`; otherwise copies the first `n` characters and no terminator (C89 says the contents are then indeterminate). Returns `strlen(src)`. With `n` of 0, `dst` may be a null pointer and nothing is written. The implementation copies while counting `n` down, then only counts the rest of `src` (#83, PR #75 F2). Measured against the previous loop, which compared the source position with `n` at every character, for a 20,000-character string, 40 calls each, in BIOS ticks under DOSBox-X's 8086 (small / compact / large): `n` = 0, 39/39/39 before, 24/24/24 now; `n` = 100, the same; the whole string copied, 53/53/53 before, 53/63/63 now. Its code is 49/63/63 bytes before and 46/55/55 now. A third loop, a counter compared with `n` at every character, was 42/51/51 bytes but 34–39 ticks for `n` = 0; the sizing call, `n` = 0, is the common one, so the count-down loop was kept.
- **Lengths past 32767.** `size_t` is 16 bits and `ptrdiff_t` 16 bits signed, so a string may be longer than `PTRDIFF_MAX` (32767), and subtracting two pointers that far apart is undefined in C. The functions that return a length (`strlen`, `strspn`, `strcspn`, `strxfrm`, and `strftime` in `docs/spec/time.md`) therefore subtract no pointers: `strxfrm` counts in a `size_t`, and the others subtract the offsets of the two pointers, converted to `unsigned` (an implementation-defined conversion, C89 6.3.4, which Open Watcom defines as the offset, in every model). An object never crosses the end of its segment, so the offsets do not wrap. The results are right up to 65534 characters, which no object in these models reaches. (*tested*: `tests/string/long`, at 32767, 32768 and 40000 characters in every model; `strxfrm`'s whole copy of them only in the compact and large models, where a second 40,001-byte buffer fits beside the first, and its bounded copy in every model.) Of the other functions, none returns or computes a difference of pointers; the offset form costs nothing in `strlen` and `strftime` and 1 byte in `strspn` and `strcspn` with far data.

## Microsoft functions

- **`char *strdup(const char *s)`:** returns a copy of `s` in memory from `malloc` (`docs/spec/heap.md`), or a null pointer if `malloc` fails.
- **`int stricmp(const char *s1, const char *s2)`:** as `strcmp`, after converting each character from `A`–`Z` to `a`–`z`; no other characters are changed.
- **`char *strlwr(char *s)`:** converts `A`–`Z` in `s` to `a`–`z` in place and returns `s`.
- **`char *strupr(char *s)`:** converts `a`–`z` in `s` to `A`–`Z` in place and returns `s`; no other characters are changed, bytes from 80h up included.
- **`int strnicmp(const char *s1, const char *s2, size_t n)`:** as `strncmp`, comparing as `stricmp` does.
- **`void __far *_fmemcpy(void __far *dst, const void __far *src, size_t n)`:** `memcpy` with far pointers, in every model; the objects need not be in `DGROUP`.

## POSIX functions

Post-C90 additions (#63). Their names begin with `str` and a lowercase letter, which C89 7.13.8 reserves for future additions to `<string.h>`, so declaring them there takes no name from a conforming program. POSIX declares `strcasecmp` and `strncasecmp` in `<strings.h>`. libc16 declares them there, with `size_t` and nothing else (none of the BSD functions POSIX also lists there, such as `ffs`), and also in `<string.h>`, beside `stricmp` and `strnicmp`, as most C libraries do (#88 F1). The two declarations are the same, so the headers may be included in either order or both; `<strings.h>` is declarations only and adds no member.

- **`size_t strnlen(const char *s, size_t maxlen)`:** the number of characters before the first null in `s`, or `maxlen` if there is no null among the first `maxlen` bytes. It reads at most `maxlen` bytes, comparing the count with `maxlen` before reading each, so `s` need not be terminated if it has at least `maxlen` bytes; with `maxlen` 0 it reads nothing. It counts in a `size_t` and subtracts no pointers, so lengths past 32767 are right (see "Lengths past 32767" above). Bytes from 80h are characters like any other. 25, 28 and 28 bytes (small, compact, large), and it links nothing else, against an estimate of about 30. (*tested*: `tests/string/strnlen`: `maxlen` 0, below, at and above the length and `SIZE_MAX`; an array of 5 with no terminator; a null inside; high bytes; lengths of 32767, 32768 and 40000 in every model.)
- **`int strcasecmp(const char *s1, const char *s2)`:** exactly `stricmp`: the same result, not only the same sign, for every argument (POSIX leaves case folding outside the POSIX locale unspecified; in libc16's only locale, C, only `A`–`Z` fold).
- **`int strncasecmp(const char *s1, const char *s2, size_t n)`:** exactly `strnicmp`.

  Each is its own member, a jump to `stricmp` or `strnicmp` with the caller's arguments and return address left as they are: 3 bytes in the small and compact models and 5 (a far jump) in the large model, on top of the function it jumps to (59, 74 and 74 bytes for `stricmp`; 75, 89 and 89 for `strnicmp`). They are real `__cdecl` functions with their own symbols (`_strcasecmp`, `_strncasecmp`), so their addresses can be taken and a program that declares them itself links. A program that calls only `stricmp` or `strnicmp` links neither jump. (*tested*: `tests/string/casecmp`, against `stricmp` and `strnicmp` for equal strings in different case, unequal ones both ways, prefixes, empty strings, `[`, `_` and bytes from 80h, `n` 0 to 5, and through `__cdecl` function pointers; its members include the jumps, and those of `tests/string/string`, which calls `stricmp` and `strnicmp`, do not. Since #88 F6 `casecmp` also checks them against an oracle of its own, independent of `stricmp`: for every pair of byte values 0 to 255, one-character strings compare with the sign of the difference of the bytes after folding only `A`–`Z`, as unsigned bytes, and `strncasecmp` with `n` 1 and 0 too; an embedded null ends the comparison whatever `n`; and strings of 32767, 32768 and 40000 characters, equal after folding but for the end, with `n` just below, at and past the difference (against a second, all-lowercase buffer only in the compact and large models, where it fits). `tests/string/casecmpj` is the same test built with `-j` and linked with `stricmp` and `strnicmp` themselves built with `-j` (`tests/string/half`), so both plain-`char` signednesses are covered in the test and in the functions. `tests/string/strsonly` includes only `<strings.h>` and links only the two jumps, the functions they jump to and `cstart`; `tests/check-abi` checks their exact `__cdecl` prototypes from `<strings.h>` alone, `<string.h>` alone, both in either order and both twice, in every model, with a control that must fail.)

## Copies and fills

`memcpy`, `memmove`, `memset` and `_fmemcpy` move a word at a time with the 8086 string instructions: `rep movsw` (or `rep stosw`) for `n / 2` words, then one `movsb` (`stosb`) when `n` is odd (#42). Each is in assembly. Their results are the same as a byte loop's, `n` of 0 included, which moves nothing; `tests/string/copy` covers every `n` up to 40 at every alignment of source and destination, `memmove`'s overlaps in both directions at every distance up to 7, and `n` above 32767 (*tested*).

- **Registers.** `DS:SI` is the source and `ES:DI` the destination. `ES` is changed. In the small model `ES` is set to `DS` and `DS` is kept, `_fmemcpy` restoring it after loading the source's segment; with far data `DS` is left with the source's segment, which the ABI allows (`docs/ABI.md`, "Registers"). `SI`, `DI` and `BP` are kept. `DS` in the small model is *tested*.
- **Direction flag.** `memmove` copies upwards when `dst`'s offset is at most `src`'s, and otherwise downwards with the direction flag set (`std`): the odd last byte first, then the words from the last down. It clears the flag (`cld`) before returning. The others clear it before copying. The flag is clear on return from every one (*tested*). An interrupt handler that runs during a downward `memmove` finds the flag set, as with any code that uses `std`, and must clear it itself if it uses string instructions.
- **Alignment.** The destination is not aligned first. On an 8086 a word move to or from an odd address takes an extra bus cycle, but is still faster than two byte moves; on an 8088 or V20, whose bus is 8 bits wide, alignment makes no difference.
- **Time.** `tests/memperf` times 20,000 bytes moved or filled 20 times by each member and by a byte loop compiled from C, the way 0.18's members copied; each member must take at most half the loop's time (*tested*, under DOSBox-X).

## `char *strerror(int errnum)`

Returns a pointer to a constant message; the caller must not modify it.

| `errnum` | Message |
|---|---|
| 0 | `No error` |
| `ENOENT` | `No such file or directory` |
| `E2BIG` | `Arg list too long` |
| `ENOEXEC` | `Exec format error` |
| `EBADF` | `Bad file number` |
| `ENOMEM` | `Not enough memory` |
| `EACCES` | `Permission denied` |
| `EEXIST` | `File exists` |
| `EXDEV` | `Cross-device link` |
| `EINVAL` | `Invalid argument` |
| `EMFILE` | `Too many open files` |
| `ENOSPC` | `No space left on device` |
| `EDOM` | `Math argument` |
| `ERANGE` | `Result too large` |
| any other | `Unknown error` |

The texts are the traditional Unix ones, which Microsoft C also uses.

## Constraints

All are `__cdecl`; each is its own member, so a program links only those it calls. 8086 instructions only.
