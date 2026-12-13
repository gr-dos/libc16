# libc16 ABI

**Toolchain:** open-watcom-v2 `2026-10-01-Build` (decision 1)  
**Target:** DOS real-mode `.EXE`, 8086 instructions only; the small, compact and large memory models (decision 11)

This is the contract between libc16 and the programs that link it. Every statement marked *tested* is checked by `make test` (`tests/check-abi`, `tests/run-dos`); the rest are compiler behaviour observed in the experiments below and still to be covered by tests.

## Consumer build

A consumer compiles with Open Watcom's **default register convention** (decision 2) and only libc16's headers, and links the library of its memory model. `LIBC16` here is a libc16 tree in the release layout: an unpacked release, or a checkout's `build/stage` (README.md, "Using a release"):

```text
wcc -zl -zld -x -ms -0 -s -bt=dos -I$(LIBC16)/include ...
wlink option nodefaultlibs format dos ... library $(LIBC16)/lib/LIBC16.LIB
```

| Model | `wcc` | Library |
|---|---|---|
| small | `-ms` | `lib/LIBC16.LIB` |
| compact | `-mc` | `lib/LIBC16C.LIB` |
| large | `-ml` | `lib/LIBC16L.LIB` |

The headers are the same for every model. Including any of them with another model (`-mt`, `-mm`, `-mh`) is a compile error. Linking a program with another model's library is not detected and does not work.

| Flag | Why |
|---|---|
| `-x` | ignore `INCLUDE` and `WATCOM`, so no Open Watcom header is reachable |
| `-zl` | leave out default-library records |
| `-zld` | leave out file-dependency records |
| `-ms`, `-mc`, `-ml` | the memory model (below), which must match the library |
| `-0` | 8086 instructions only |
| `-s` | no stack checks; libc16 does not provide the stack-check routine |
| `option nodefaultlibs` | resolve nothing from a default library; a missing symbol is a link error |

`-ecc` (making `__cdecl` the default) is **not** supported: the startup calls `main_`.

Other flags that keep the memory model and the register convention may be added, such as GR-DOS's `-os -zp1 -j -ei` for its Microsoft C 5.1 sources. Every structure in libc16's headers has the same layout at any `-zp` (`struct find_t` is packed explicitly; the others have no padding at any packing), and only `<limits.h>` and `<locale.h>` depend on whether `char` is signed: plain `char` is unsigned unless the program is compiled with `-j`, which defines `__CHAR_SIGNED__`, and `CHAR_MIN` and `CHAR_MAX` follow it (0 and 255, or -128 and 127). `tests/check-abi` checks both. `localeconv`'s `char` members are `CHAR_MAX`, so under `-j` `<locale.h>` makes the name `localeconv` an object-like macro for a second member, whose structure holds 127 (calls, parenthesised calls and the function's address all name it) (`docs/spec/locale.md`; `tests/locale`, built both ways). `struct find_t`'s `attrib` is a plain `char`, but DOS sets only bits 0 to 5, so its value is the same either way.

**Language modes.** The headers are for `wcc`'s default mode (C89 with Open Watcom's extensions, `__STDC_VERSION__` 199409), and work with `-za` (strict C89, which defines `_NO_EXT_KEYS`) and `-za99` (C99) too, each with and without `-j`: every public header, included twice in one file, compiles in all six combinations in every model (*tested*: `tests/check-abi`, `tests/abi/allhdrs.c`). The one exception is `<stdbool.h>`, which needs `_Bool` and so stops with an `#error` under `-za` (`docs/spec/stdbool.md`). The libraries themselves are built in the default mode; the mode a consumer picks changes only how its own code is compiled.

## Memory models

| | small | compact | large |
|---|---|---|---|
| Code | one segment, `_TEXT`; near calls | one segment, `_TEXT`; near calls | a segment per module, `module_TEXT`; far calls |
| Data pointers | near, 2 bytes | far, 4 bytes | far, 4 bytes |
| `DS` | `DGROUP`, preserved by every function | not preserved | not preserved |
| `SS` | `DGROUP` | `DGROUP` | `DGROUP` |
| First stack argument, after `push bp` / `mov bp,sp` | `[bp+4]` | `[bp+4]` | `[bp+6]` |

In every model `DGROUP` holds the startup's reserved start, `CONST`, `CONST2`, `_DATA`, the init table, `_BSS` and the stack (`docs/spec/startup.md`), and `SS` is `DGROUP` throughout; `size_t` is `unsigned` and no object is larger than 64 KiB. A far pointer is an offset word followed by a segment word, so `FP_OFF` and `FP_SEG` (`<dos.h>`) apply to every data pointer in the compact and large models.

`<stddef.h>` (C89 7.1.6) follows from that. `size_t` is `unsigned` and `ptrdiff_t` is `int` in every model, so with far data the difference of two pointers into one object larger than 32 KiB does not fit, which C89 7.6.2 leaves undefined, as Microsoft C does. `NULL` is `((void *)0)`, near or far as the model makes `void *`. `wchar_t` is `unsigned short`, the type of `wcc`'s `L'x'`, declared under one guard with `<stdlib.h>`'s (`docs/spec/stdlib.md`, "Multibyte characters"). `offsetof(type, member)` is the member's byte offset as a `size_t`, a constant expression. (*tested*: `tests/abi/limits.c` through `tests/check-abi`, with and without `-j`, for the types' sizes, `wchar_t` against `L'x'` and `offsetof`; `tests/dos/dos.c` for `offsetof` on libc16's own structures.)

Every *tested* statement in this document is tested in each model: `make test` compiles the test programs with `-ms`, `-mc` and `-ml`, links each against its model's library and runs it, and `tests/check-abi` takes the model and checks the `__cdecl` call pattern (with `push ss` / `pop ds` and segment-first pointers for far data) and the distance of the helper calls for it. The startup's model rules are *tested* by `tests/startup/init` (init table entries called near or far, `DS` = `DGROUP` on entry to `main`) and `argfar` (`argv` and its strings in `DGROUP`, writable through far pointers).

The experiments (`wcc -mc` and `-ml` with the consumer flags, then `wdis -a` of our own objects):

- **`DS` is not preserved with far data.** A default-convention function that dereferences a far pointer loads its segment into `DS` (`mov ds,dx` / `lds bx,...`) and returns without restoring it, and a caller never relies on `DS` after a call. Code reaches `DGROUP` through `SS` instead: `mov word ptr ss:_gi,ax` for a global, `push ss` / `mov ax,offset _buf` for its address, `mov dx,ss` for the segment of `&gi`. So in the compact and large models any function may change `DS`, and `SS` is the one register that holds `DGROUP`.
- **`__cdecl` calls with far data.** Before each call to a `__cdecl` function the caller sets `DS` to `DGROUP` (`push ss` / `pop ds`). A data pointer argument is pushed segment first, so the offset is at the lower address (`push dx` / `push ax` for a pointer in `DX:AX`); `call(const char *s, int n)` pushes `n`, then `s`'s segment and offset, calls, and pops 6 bytes.
- **Large-model code.** Each module's code is in a segment named after it (`e_TEXT` for `e.c`), class `CODE`. Every call to another function, to a `__cdecl` library function and to an arithmetic helper is far (`call far ptr`, `jmp far ptr` for a tail call); a call within the module is `push cs` / `call near ptr`. Every function returns with `retf`, so its first stack argument is at `[bp+6]`.
- **Default-convention arguments.** The first far pointer argument is in `DX:AX` (segment in `DX`); with an `int` first, the next far pointer is in `CX:BX`. `main(int argc, char **argv)` therefore has `argc` in `AX` and `argv` in `CX:BX`. A far pointer result is in `DX:AX`.
- **Large objects.** An object larger than the data threshold (`-zt`, 32767 bytes by default) is placed in its own segment of class `FAR_DATA`, initialised or not (`char big[40000];` gives a `FAR_DATA` segment with no data records, which wlink fills with zeros in the image), and reached through `mov ax,seg _big` / `mov ds,ax`. Nothing in the startup is needed for it.
- **`__interrupt` functions** save every register, load `DS` with `DGROUP` themselves (`mov ax,DGROUP` / `mov ds,ax`) and reference no runtime symbol.

## Calling conventions

### Public library functions: `__cdecl`

Every public libc16 function is declared `__cdecl` in its header.

- **Symbol:** `_name` (*tested*).
- **Call:** near in the small and compact models, far in the large model (*tested*).
- **Arguments:** pushed right to left; the caller pops them (`add sp,n`) (*tested*).
- **Return value:** `AX` (16-bit), `DX:AX` (32-bit).
- **Arguments with far data:** a data pointer takes 4 bytes, offset at the lower address; in the large model the return address takes 4 bytes too (*tested*).
- **Registers:** the callee may change `AX`, `BX`, `CX`, `DX` and `ES`, and must preserve `SI`, `DI`, `BP` and `SS`; in the small model it must also preserve `DS`. In the compact and large models `DS` is `DGROUP` on entry and the callee may change it. A default-convention caller saves `BX` and `CX` around a `__cdecl` call.
- **Direction flag:** clear on entry and on return.

### Structure return values

Found by experiment (C90 coverage decision Q6), compiling `__cdecl` functions that return 1-, 2-, 3-, 4- and 8-byte structures, and calls of them, with the consumer flags in each model and reading `wdis -a` of our own objects:

- **The callee** copies the value into a static object of its own in `DGROUP`, which `wcc` puts in `CONST` (writable, like the rest of `DGROUP` under DOS, and part of the program's image), and returns that object's offset in `AX`, whatever the structure's size: even a 1- or 4-byte structure does not come back in `AL`, `AX` or `DX:AX`. In the compact and large models it addresses the object through `SS`, which is `DGROUP`, so the offset is relative to `DGROUP` in every model; `DX` is not a segment.
- **The caller** pops its arguments, then copies the structure from `DGROUP`:`AX` (`ss:[bx]` with far data) at once.

So a structure-returning library function costs its own static object (the structure's size, in `CONST`), and it is not reentrant: an interrupt handler, or a `SIGINT` handler, that calls the same function between the callee's copy and the caller's can change the value the caller reads. C89 lets a signal handler call no library function but `signal` anyway. `div` and `ldiv` (`docs/spec/stdlib.md`) are the first library functions to return structures (*tested*: `tests/stdlib/div`).

The experiments are kept as a regression test, `tests/sret`, in every model (*tested*): 1-, 2-, 3-, 4- and 8-byte structures (and an 8-byte one of `int`, `long` and `int`) keep their sizes, come back with their values, and two results of the same function are independent copies. The convention is checked independently of wcc on each side: a hand-written callee (`tests/sret/sretasm.asm`) fills a static object in `DGROUP`, returns its offset in `AX` and changes `DX` and `ES` (and `DS` with far data), and C callers read it correctly; a hand-written caller calls C callees and finds every byte at `DGROUP`:`AX`.

### Callbacks

Library functions that take function pointers (`qsort`, `bsearch`, `atexit` and so on) take `__cdecl` function-pointer types. Passing a default-convention function is a compile error, E1071 (*tested*), so the application must declare its callback `__cdecl`.

### Variadic functions

`<stdarg.h>` is macros over the stack: `va_list` is `char *` (a far pointer with far data, into `SS`), and each argument takes its size rounded up to a whole word, the first at the lowest address. A variadic function takes all its arguments on the stack even with the default register convention, so the same macros work in a consumer's own variadic functions and in libc16's `__cdecl` ones, and a `va_list` can be passed from either kind to either kind. `char` and `short` arguments arrive as `int`; a structure is passed by value in its rounded size (a 3-byte structure takes 4 bytes). As C89 7.8.1.2 requires, `va_arg`'s type must become a pointer type when `*` is appended, so a function-pointer type needs a `typedef`. (*tested*: `tests/stdarg/varargs`, which reads `int`, `unsigned`, `long`, `unsigned long`, `long long`, promoted `char` and `short`, data pointers, default-convention and `__cdecl` function pointers (far in the large model), and 3- and 6-byte structures, in every model; and `va_start` after a final named `int`, `long` and 3-byte structure, whose slot is rounded to a word like any other.) A final named parameter whose type the default argument promotions change (`char`, `short`, `float`) is undefined in C89 7.8.1.1 and not supported.

### setjmp and longjmp

`jmp_buf` is 8 words in every model (`docs/spec/setjmp.md`): the return address's offset and segment (the segment is `CS` in the small and compact models), `SP` after `setjmp` returns, `BP`, `SI`, `DI`, `DS`, and a reserved word that `setjmp` sets to 0. `SS` is `DGROUP` and is not saved. `longjmp` returns through `setjmp` with those registers restored, `AX` = the value, and the direction flag clear.

The experiments (`wcc` with the consumer flags, `wdis -a` of our own objects), for `if (setjmp(env) != 0) ...` inside a loop and for `longjmp(env, v)`:

- **The call.** `setjmp` is called like any `__cdecl` function: `push` of `env` (offset, or segment then offset with far data), `call near ptr _setjmp` (`call far ptr` in the large model), then `add sp,2` (4 with far data), and `test ax,ax`. The caller removes the argument after the return, so `longjmp` must come back with `SP` as `setjmp`'s own return would leave it, not as it was before the push.
- **Registers kept live.** The loop keeps its counter and sum in `SI` and `DI` across the call, and its frame in `BP`; `AX`, `BX`, `CX`, `DX` and `ES` are not kept. These are what `longjmp` restores.
- **`DS`.** With far data the caller does `push ss` / `pop ds` before the call, as before every `__cdecl` call, and reloads `DS` before it next dereferences a far pointer. So the `DS` `setjmp` saves is `DGROUP`.

### Variables

Global variables are `_name` whether or not they are declared `__cdecl` (*tested*). libc16 headers declare them `__cdecl` anyway, for uniformity.

### Application entry

- `main` is `main_`, with the register convention: `argc` in `AX`, `argv` in `DX` (small) or `CX:BX` (compact and large), result in `AX` (*tested* through `tests/run-dos`). The startup calls it near in the small and compact models and far in the large model.
- The module that defines `main` references `_cstart_`, which links the core startup (*tested*).
- If `main` takes parameters, the module also references `__argc`, which links the argv members (*tested*; decision 8).
- A program may instead have its own entry point and no `main`; it then sets up `DS`, `SS`, BSS and the direction flag itself and may use only the members that do not link `cstart` (`docs/spec/startup.md`, "Programs without the startup"; *tested*: `tests/startup/ownent`). GR-DOS's ATTRIB is such a program.

### Compiler support routines

Calls the compiler emits for operations it does not inline use Open Watcom's own symbols and register conventions (`docs/spec/arith.md`). They are private to libc16. The symbols are *tested* (`tests/check-abi`), and so is each register contract (`tests/arith`: results, and `regs`, which calls each helper with marker values in the preserved registers).

All are near calls (`call near ptr`) in the small and compact models and far calls (`call far ptr`, returning with `retf`) in the large model (*tested*). In the table, `a` is the left operand and `b` the right; a 32-bit pair `DX:AX` has the high word first, and a 64-bit quadruple `AX:BX:CX:DX` has `AX` as bits 63–48 and `DX` as bits 15–0. `[SI]` is an 8-byte operand at `DS:SI` in the small model and at `SS:SI` in the compact and large models (where `DS` need not be `DGROUP`), low word first, which the helper must leave unchanged.

| Symbol | Operation | In | Out | Changes |
|---|---|---|---|---|
| `__I4M`, `__U4M` | `long`, `unsigned long` `*` | `a` = `DX:AX`, `b` = `CX:BX` | `DX:AX` | `AX`, `BX`, `CX`, `DX` |
| `__I4D`, `__U4D` | `long`, `unsigned long` `/` and `%` | `a` = `DX:AX`, `b` = `CX:BX` | quotient `DX:AX`, remainder `CX:BX` | `AX`, `BX`, `CX`, `DX` |
| `__I8M`, `__U8M` | `long long`, `unsigned long long` `*` | `a` = `AX:BX:CX:DX`, `b` = `[SI]` | `AX:BX:CX:DX` | `AX`, `BX`, `CX`, `DX` |
| `__I8DQ`, `__U8DQ` | `long long`, `unsigned long long` `/` | `a` = `AX:BX:CX:DX`, `b` = `[SI]` | `AX:BX:CX:DX` | `AX`, `BX`, `CX`, `DX` |
| `__I8DR`, `__U8DR` | `long long`, `unsigned long long` `%` | `a` = `AX:BX:CX:DX`, `b` = `[SI]` | `AX:BX:CX:DX` | `AX`, `BX`, `CX`, `DX` |
| `__I8LS`, `__U8LS` | `long long`, `unsigned long long` `<<` | `a` = `AX:BX:CX:DX`, `n` = `SI` | `AX:BX:CX:DX` | `AX`, `BX`, `CX`, `DX` |
| `__I8RS`, `__U8RS` | `long long` `>>` (arithmetic), `unsigned long long` `>>` (logical) | `a` = `AX:BX:CX:DX`, `n` = `SI` | `AX:BX:CX:DX` | `AX`, `BX`, `CX`, `DX` |

Every helper preserves `SI`, `DI`, `BP`, `DS`, `ES` and `SS` in every model, and leaves the direction flag as it found it. Other flags are not preserved. A shift count is the low word of the right operand whatever its type (`int`, `long`, `long long`), and the compiler calls the shift helpers for constant counts too.

The experiments (`wcc` with the consumer flags above, then `wdis -a` of our own objects; also `-od` and `-ox`, which call the helpers the same way):

- **Arguments and results.** `long f(long a, long b) { return a * b; }` compiles to `jmp __I4M`, and likewise for `/` with `__I4D`/`__U4D`: the default convention already has `a` in `DX:AX` and `b` in `CX:BX`, and the result in `DX:AX`. `a % b` is `call __I4D` (or `__U4D`) then `mov ax,bx` / `mov dx,cx`, so the remainder is in `CX:BX`; one helper gives both. For `long long`, `f(a, b)` loads `a` into `AX:BX:CX:DX` (storing `a` through a far pointer shows `AX` is the high word), points `SI` at `b` (`lea si,6[bp]` for a parameter, `mov si,offset _gb` for a global, `mov si,offset L$4` for a constant in `CONST`), calls, and reads the result from `AX:BX:CX:DX`. A shift loads the count into `SI` (`mov si,6[bp]`; `mov si,5` for `a << 5`); for a `long` or `long long` count, only its low word.
- **Registers kept live.** With a far pointer parameter, `p[0] = a; p[1] = a * b; p[2] = b;` keeps `ES:SI` (32-bit) or `ES:DI` (64-bit) live across the call. Loops over arrays (`s += *a++ * *b++`) keep their pointers in `SI` and `DI` across `__I4M` and `__U4D`, and in `DI` across `__I8M` and `__I8RS`. So `SI`, `DI` and `ES` are preserved for the 32-bit helpers, and `DI` and `ES` for the 64-bit ones.
- **Registers not kept.** `a * b + b * c` copies `b` from `CX:BX` to `SI:DI` before `__I4M` rather than reuse `CX:BX`, and a loop reloads the divisor into `CX:BX` before each `__U4D`, so `BX` and `CX` are not relied on after the 32-bit helpers. The 64-bit callers reload `SI` before every call (`a * gb * gb` sets `mov si,offset _gb` twice) and never read it after; `SI` is preserved anyway, since no experiment shows it may change.
- **With far data.** With `-mc` and `-ml` the 64-bit callers set `SI` the same way (`lea si,6[bp]`, `8[bp]` in the large model; `mov si,offset _gb` for a global) and call without loading `DS`, which may hold any segment at that point (see "Memory models"); the operand is in `DGROUP`, at `SS:SI`. The 32-bit helpers are called exactly as in the small model, but far in the large model (`jmp far ptr __I4M`).
- **The 8-byte operand.** After `p[1] = a * b;`, `p[2] = b;` copies `b` from the same stack slot `SI` pointed at, so the helper must not write `[SI]`.

The implementations (`crt/i4m.asm`, `u4d.asm`, `i4d.asm`, `i8m.asm`, `u8d.asm`, `i8d.asm`, `u8div.asm`, `i8ls.asm`, `i8rs.asm`, `u8rs.asm`) give C's result for every defined operand. For undefined ones: a zero divisor raises the divide-error trap (INT 0) in `__I4D` and `__U4D`, and gives a quotient of all ones and the dividend as remainder in the 64-bit divides; `LONG_MIN / -1` and `LLONG_MIN / -1` give the dividend; out-of-range shift counts shift by that many bits one at a time (a count of 64 or more gives 0, or all sign bits).

## Startup

The core startup (`crt/cstart.asm`) needs DOS 2.0. Before `main` it:

- sets `DS` and `SS` to `DGROUP`, keeping the stack size the linker chose (`option stack=n`, default 2048 bytes) (*tested*);
- shrinks the program's memory block to the top of the stack (*tested*);
- zeroes BSS (*tested*) and sets `_psp` to the PSP segment (*tested*);
- runs the init table (below).

When `main` returns, or the program calls `exit`, the termination table runs (below).

In the compact and large models `DS` is `DGROUP` when `main` is called. When `main` returns, its value is the exit status, through INT 21h function 4Ch (*tested*).

### Init table

Optional members run code before `main` by adding a function pointer to segment `LIBC16_INIT` (class `DATA`, in `DGROUP`), declaring `LIBC16_INIT_BEGIN`, `LIBC16_INIT` and `LIBC16_INIT_END` in that order. The pointer is near (2 bytes) in the small and compact models and far (4 bytes, offset first) in the large model, like the routine. Init routines take no arguments and must preserve `SI`, `DI`, `BP` and `SS`, and `DS` in the small model; a default-convention C function does. Entries run in link order.

### Termination table

Optional members run code at termination, before INT 21h function 4Ch, the same way: a pointer in segment `LIBC16_EXIT` (class `DATA`, in `DGROUP`), declaring the three init segments and then `LIBC16_EXIT_BEGIN`, `LIBC16_EXIT` and `LIBC16_EXIT_END`, in that order, so that the segments follow the init table whatever the link order. Entries have the init table's size and contract, and run in link order, both when `main` returns (its value is kept as the exit status) and in `exit`, which walks the table without referencing any member that adds to it. `atexit` is one such member (`docs/spec/startup.md`). A routine may be called again if it, or something it calls, calls `exit`.

### argv

Linked only when `main` takes parameters. The command tail is split the way Microsoft C splits it (`crt/args.c`) (*tested*). `argv[0]` is `""`.

### DOS 2.0

No DOS 2.0 system is available to run the tests on: Microsoft's MIT release of MS-DOS 2.0 (github.com/microsoft/MS-DOS, `v2.0/bin`) has `MSDOS.SYS` and `COMMAND.COM` but no PC BIOS module to boot them with. DOS 2.0 compatibility is therefore checked against that release's own system-call documentation, `v2.0/bin/SYSCALL.DOC`:

| Startup needs | DOS 2.0 (`SYSCALL.DOC`) |
|---|---|
| Resize the memory block, INT 21h AH = 4Ah, `ES` = block, `BX` = paragraphs | SetBlock, function 4Ah |
| Terminate with a return code, INT 21h AH = 4Ch, `AL` = code | Exit, function 4Ch |
| Command tail at PSP offset 80h | Exec's parameter block: "command line at 80h" |
| `.EXE` programs loaded with a PSP ("program header") | Exec, function 4Bh |

Running programs (`docs/spec/process.md`) needs Exec (function 4Bh, `AL` = 0), Wait (function 4Dh, the child's return code), Alloc and Dealloc (functions 48h and 49h, for an environment block) and CHMOD (function 43h, `system(NULL)`), all in `SYSCALL.DOC`. Under DOS 2.x, Exec returns with every register changed, `SS:SP` included, so `dosexec` keeps `SP` in `DGROUP` and finds `SS` again as `DGROUP`, which it is in every model.

`SYSCALL.DOC` does not describe the registers on entry to an `.EXE` (`DS` = `ES` = PSP, `SS:SP` and `CS:IP` from the header); that is from Ralf Brown's Interrupt List, which gives it for every DOS version. The tests also call INT 21h function 62h (get PSP), which is DOS 3.0; libc16 itself does not. The tests run under DOSBox-X, whose DOS reports version 5.

## Segments

The startup declares `dosseg` ordering. `DGROUP` holds the startup's 2-byte, paragraph-aligned `LIBC16_NULL`, `CONST`, `CONST2`, `_DATA`, the init table, the termination table, `_BSS`, `STACK` and the empty `LIBC16_STACK_END`, in that order. `LIBC16_NULL` has class `BEGDATA`, which `dosseg` puts first in `DGROUP` even when the linker sees the program's own objects, and their `DATA` segments, before the startup; so no object of the program is at offset 0, where a pointer to it would be a null pointer (*tested*: `tests/startup/check-null` on every test program's map, and `tests/startup/nullstr.c`, whose code ends at a paragraph). Being paragraph aligned, `LIBC16_NULL` starts `DGROUP`'s frame, so its bytes are at `DS:0000` rather than code or far data that precedes `DGROUP` (*tested*: `check-null`, and `tests/startup/nullodd.c`, whose code ends one byte past a paragraph). That changes what a near null-pointer write damages, not whether such a write is defined (`docs/spec/startup.md`, "Null pointer"). Without it, a program whose code ended at a paragraph had its first `CONST` object, or its first `_BSS` object if it had no constant data, at offset 0. In the small and compact models the startup's `LIBC16_CODE0` (class `BEGCODE`, paragraph aligned, 2 bytes) likewise comes first in the code segment, so no function is at offset 0 or 1 and no function pointer compares equal to a null pointer, `SIG_DFL` or `SIG_IGN` (*tested*: `check-null`, and `tests/startup/code0.c`, whose first function is the first code linked; `docs/spec/startup.md`, "Null function pointer"). The large model needs no reserve. A program with its own entry point gets no reserve (`docs/spec/startup.md`, "Programs without the startup"). wlink defines `_edata` (start of BSS) and `_end` (end of BSS); the startup's `___libc16_stack_top` labels the top of the stack, where the heap starts (*tested*).

## Cross-library ABI (libkitchen16)

gr-dos/libkitchen16 adds the formatted I/O, `strtod`, `difftime`, `<math.h>` and the `-fpc` helpers to programs that link libc16 (`docs/C90-COVERAGE.md` §8.4). It has no startup, allocator, streams or `errno` of its own: it is compiled against libc16's headers and calls libc16's members. libc16 never references a libkitchen16 symbol. What libkitchen16 relies on is therefore part of libc16's ABI:

- **Conventions:** everything in this document: the consumer flags, the three models, `__cdecl` for public functions, symbol names, the registers a function may change, and `SS` = `DGROUP`.
- **Headers:** `<_libc16.h>`, which every libkitchen16 header includes for its model check; and the guard macros `_LIBC16_SIZE_T` and `_LIBC16_TIME_T`, which libkitchen16's headers use to declare `size_t` and `time_t` exactly once, whichever header comes first.
- **Types:** `size_t` (`unsigned`), `time_t` (`long`), `va_list` and its macros (above, "Variadic functions"; libkitchen16's `v` functions take a consumer's `va_list`), and `FILE`.
- **`FILE`:** libkitchen16 uses `FILE *` only through libc16's functions (`fwrite`, `fgetc`, `ungetc`) and the `stdin` and `stdout` macros, which name `__libc16_stdin` and `__libc16_stdout`. It does not read the members itself. The layout in `<stdio.h>` is still ABI, because the `feof`, `ferror`, `clearerr` and `fileno` macros compile it into every program; and libkitchen16 must not start depending on it.
- **`errno`:** an `int` variable, `_errno`, which libkitchen16 sets (`EDOM`, `ERANGE`) with the values in `<errno.h>`.
- **Functions:** every public libc16 function, with the behaviour its spec gives; today libkitchen16 calls `fwrite`, `fgetc` and `ungetc`.
- **Init and termination tables** (above, "Startup"): available to libkitchen16 members as to libc16's; libkitchen16 uses neither today.
- **Symbols:** libc16 defines none of the compiler's floating-point helper names (`__FD*`, `__FS*`, `__I4FD`, `__U4FD` and so on), which are libkitchen16's, and none with libkitchen16's own prefixes.

**The `LIBC16_KITCHEN16` opt-in.** libkitchen16 declares its functions in one part for each standard header it adds to: `<kitchen16/stdio.h>` (the `printf` and `scanf` families), `<kitchen16/stdlib.h>` (`strtod`, `atof`) and `<kitchen16/time.h>` (`difftime`). With the macro `LIBC16_KITCHEN16` defined, by `-DLIBC16_KITCHEN16` or a `#define` before the first libc16 header, libc16's `<stdio.h>`, `<stdlib.h>` and `<time.h>` each include their part at their end, inside their include guard and after their own types, so a C90 program that calls `printf`, `atof` or `difftime` needs only the standard headers. The part's own `#include <stdio.h>` is then a no-op under libc16's guard; a part included first includes the standard header, which finds the part's guard already defined, so either order gives the same declarations. Without the macro the headers are unchanged. The opt-in is header-level only: libc16's library references nothing of libkitchen16's, and a program still links libkitchen16's library itself. With the macro but without libkitchen16's `include` directory on the path, a program fails to compile (the part is not found), rather than compiling with the functions undeclared.

**Which libkitchen16.** The parts first appear in libkitchen16 **0.04**, the minimum release for the opt-in; 0.04 itself is built against libc16 0.07, and every later libc16 release, 1.00 included, stays compatible with it under the policy below (`make check-k16` links 0.04 with the libc16 being built). Earlier libkitchen16 releases have only the umbrella `<kitchen16.h>`. The opt-in is optional: a program that includes `<kitchen16.h>` beside the standard headers, as consumers of earlier libc16 releases do, compiles and works the same with or without the macro, with any libkitchen16 release that has the functions it calls. Both fail with `E1055: Unable to open 'kitchen16/stdio.h'` (or `stdlib.h`, `time.h`) under the macro, for different reasons: if `#include <kitchen16.h>` is found in the same build, the libkitchen16 release is older than 0.04; if it is not, libkitchen16's `include` directory is not on the path (`-I`). **Order:** libkitchen16's `include` directory may come before or after libc16's (they have no header in common; `docs/CONSUMERS.md` puts it after), and libkitchen16's library comes before libc16's on the link line, since it calls libc16 (#83, PR #82 F5). Without the macro, even with libkitchen16's `include` directory on the path, a call of `printf`, `atof` or `difftime` through the standard headers alone does not compile with the consumer flags (`-wx -we`): the compiler's only complaint is that the function has no prototype (W131), so the program is not silently built with an implicit declaration that would pass a `double` wrongly (`tests/abi/k16neg.c`, each function with the macro as a control; #83, PR #82 F3). Each standard header includes its own part and nothing else, of libkitchen16 or of the other two headers; including any of them again is harmless; and the standard headers and the parts, in any order and repeated, declare each function with one type, with plain `char` unsigned or signed (`-j`). `tests/check-abi` checks all of this with stub parts in `tests/abi/k16` (`k16iso.c`, `k16mix.c`; #83, PR #82 F4), and the optional `make check-k16` with the real libkitchen16 0.04 (`docs/CONSUMERS.md`). **The opt-in costs nothing unused**: a program that includes `<stdio.h>`, `<stdlib.h>` and `<time.h>` but calls none of libkitchen16's functions is the same program, byte for byte, with and without the macro (the same members, size and `DGROUP`, and no floating-point helper; it links with libc16 alone), in every model: `tests/check-abi` builds `tests/abi/k16none.c` both ways with the stub parts, and `make check-k16` `tests/k16/k16hdr.c` with the real ones (#83, PR #82 F2).

**Policy.** Before 1.00, any of these may change only together with a libkitchen16 change, and the release notes of both say so. From 1.00, within a major version, libc16 distinguishes three things:

- **The binary ABI** does not change: the conventions, types, layouts, symbols, guard macros and tables above. An object or library built against 1.*x* links and runs with every later 1.*y*.
- **The public source interfaces** change only backward-compatibly: new functions, types and macros may be added, but a declaration a 1.*x* program compiles against is not removed or changed incompatibly.
- **Documented behaviour** may receive documented corrections: a bug fix, or a correction toward the C standard or the spec where the documented behaviour of an edge case, or the spec itself, was wrong. The release notes name each such correction. A correction does not by itself need a new major version; one that a consumer could reasonably depend on is still made only with the release notes saying so, and never by changing the binary ABI.

The guarantee is directional. An older consumer (a program, or a libkitchen16 release, built against 1.*x*) keeps working with every later 1.*y*. A newer consumer may need a minimum minor version, for example when it calls a function first added in 1.*y*; linking it with an older library then fails with an undefined symbol rather than misbehaving, and the consumer documents its minimum. Either way, the consumer and the library must use the same memory model (a mismatch is not detected; "Consumer build") and the compiler ABI of this document: Open Watcom's default register convention for the consumer's own code and `__cdecl` for libc16's functions, with a compiler whose conventions match the pinned toolchain's.

An incompatible change to the binary ABI or the source interfaces needs a new major version of libc16 and a matching libkitchen16 release.

## Known issues

- With a `long long` right operand reached through a far pointer (any pointer in the compact and large models, or a `__far` one in the small model), the compiler calls `__I8ME`, `__U8ME`, `__I8DQE`, `__I8DRE`, `__U8DQE` and `__U8DRE` for `*`, `/` and `%`: the same registers, but the 8-byte operand at `ES:SI` (`*p * *q` loads `ES` from `q`'s segment; `a * *q` does `les si,...`). libc16 does not provide them yet, since no consumer needs them, so such a program fails to link rather than misbehave. Shifts are unaffected.

- On the 8086 itself, `wcc`'s `int` division is a plain `idiv`, which cannot give the quotient -32768: `INT_MIN / 1` raises the divide error (INT 0), or under DOSBox-X's 8086 gives a wrong quotient and remainder. The 80186 and later give -32768. This is the compiler's and the processor's, not libc16's; `div` avoids it (`docs/spec/stdlib.md`), and `long` division (`__I4D`) is not affected. `INT_MIN % 1` is a plain `idiv` too and fails the same way. (`INT_MIN / -1` and `INT_MIN % -1` are undefined in C anyway.) A program that must run on an original 8086 or 8088 and may divide `INT_MIN` by 1 can, instead of `n / d` and `n % d`:
  - special-case the divisor: `d == 1 ? n : n / d`, and `d == 1 || d == -1 ? 0 : n % d`, which adds a compare and keeps the plain `idiv` for every other divisor; or
  - promote to `long`: `(int)((long)n / d)` and `(int)((long)n % d)`, which calls `__I4D` (and links its members, `i4d` and `u4d`: 117 bytes in the small model, 119 in the large) and is slower; or
  - call `div(n, d)`, which gives both and links the `div` member.

  All three give C's result for every operand whose quotient is representable (*tested*: `tests/arith/idivmin`, on DOSBox-X's 8086, every model). The compiler is not changed to do this for every `/`.

- wcc writes the absolute path of the source file into each object's module name, so `LIBC16.LIB` depends on the checkout directory and is not yet reproducible across paths. Its translator comment also names the Sybase Open Watcom Public License. Neither reaches a linked program.
