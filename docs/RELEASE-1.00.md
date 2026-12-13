# libc16 1.00 — release report

**Issue:** gr-dos/libc16#89, for the 1.00 tracking issue #47. **Criteria:** `docs/C90-COVERAGE.md` §9.1.
**Candidate:** `main` at `13804ee1e73d4e7c667f59ab2900918905b7d228` (PR #88 merged), with this release's documentation, test and packaging changes on top (the release PR). No library source changed after `13804ee`: every member's code is the candidate's.
**Baseline:** libc16 0.22 (`v0.22`, `fd6384aef7676d5366d66d2006a17c2268a6a12f`), the latest release, built from its tag here with the same toolchain (its published `libc16-0.22.zip` has SHA-256 `d2611e95ebf7a3f4f781fc9f324bf7de077edd24f62b8f34f45972ade74852ae`; a local build differs from it only in the source paths `wcc` records, which reach no linked program).

This report is the evidence for the release. It claims what was run, where, and with what result; what was not run is said so.

## 1. What 1.00 is

A C89/ISO C90-oriented C runtime for 16-bit DOS programs built with Open Watcom C, for the small, compact and large models, 8086 instructions and DOS 2.0 or later. It is not a complete hosted C90 implementation (`docs/C90-COVERAGE.md`):

- **libc16:** every C90 header but `<math.h>`, and 111 of C90's 146 library functions and function-like macros, each specified, tested in all three models, and sized per model.
- **gr-dos/libkitchen16 (optional, 0.04 or later for the opt-in):** the `printf` and `scanf` families, `atof`, `strtod`, `difftime` and `<math.h>`: the other 34. Linked before libc16, same model. `-DLIBC16_KITCHEN16` makes the standard headers declare them; without it nothing changes.
- **Unsupported:** `gets` (Q5). Locales other than `"C"`; wide characters beyond single bytes.
- **Selected later interfaces:** `<stdint.h>`, `<stdbool.h>`, `strnlen`, `strcasecmp`/`strncasecmp` in `<strings.h>`, `getopt` in `<unistd.h>` (#63). `<inttypes.h>`, `environ` and `opendir` are deferred.

## 2. Changes since 0.22

From the C90 audit (#48, PR #49) and the tickets it set out:

| Ticket | PR | Change |
|---|---|---|
| #50 | #68 | `<limits.h>`: `CHAR_MIN` and `CHAR_MAX` follow `-j` (they were the signed values whatever the flags: a behaviour correction) |
| #51 | #70 | `<float.h>`; `<assert.h>` and `assert` |
| #52 | #72 | `<stdarg.h>` consumer-convention test; `FILE`, `va_list`, `errno` named as cross-library ABI |
| #53 | #73 | `puts`, `getchar`, `rewind`, `perror` |
| #54 | #74 | `abs`, `labs`, `div`, `ldiv`, `div_t`, `ldiv_t`, `atol`, `bsearch`; structure returns recorded in `docs/ABI.md` |
| #55 | #75 | `strspn`, `strtok`, `strcoll`, `strxfrm` |
| #56 | #76 | `mktime`, `asctime`, `ctime` |
| #57 | #77 | `fgetpos`, `fsetpos`, `fpos_t`; `gets` documented as unsupported |
| #58 | #78 | `<locale.h>` (C locale: `setlocale`, `localeconv` for either `char` signedness); `wchar_t`, `MB_CUR_MAX` and the five multibyte functions |
| #59 | #79 | `clock`, `clock_t`, `CLOCKS_PER_SEC` (1000) |
| #60 | #80 | `freopen` (`fopen`'s mode parsing moves to a member of its own, `fmode`) |
| #61 | #81 | `tmpnam`, `tmpfile`, `L_tmpnam`, `TMP_MAX`; removal at `fclose` and `exit` through a hook (`tmphook`, `tmpexit`) |
| #62 | #82 | the `LIBC16_KITCHEN16` opt-in in `<stdio.h>`, `<stdlib.h>` and `<time.h>`; `make check-k16` |
| #83 | #87 | review fixes of #72 to #82 (among them: `atexit` functions run before `tmpfile` cleanup whatever the table order, via `aerun`; string lengths past `PTRDIFF_MAX` in `strlen`, `strspn`, `strcspn`, `strxfrm`; `freopen` of a standard stream keeps its handle, via `stdhome`) |
| #63 | #88 | `<stdint.h>`, `<stdbool.h>`, `strnlen`, `<strings.h>` with `strcasecmp`/`strncasecmp`, `<unistd.h>` with `getopt` |
| | #71 | the release workflow's check for an existing source archive, without a `SIGPIPE` race |

**Behaviour corrections** a consumer could notice (`docs/ABI.md`, "Policy"): `CHAR_MIN`/`CHAR_MAX` (#50) are now 0 and 255 without `-j`; `atexit` functions now run before `tmpfile`'s files are removed (#83); the string functions handle strings longer than 32767 bytes with far data (#83). No existing interface was removed or changed incompatibly, and no structure layout changed.

**Existing members whose code changed** (every other existing member disassembles identically to 0.22's, in every model; sizes in bytes of code, small / compact / large):

| Member | 0.22 | 1.00 | Why |
|---|---|---|---|
| `fopen` | 155 / 181 / 185 | 69 / 97 / 103, plus `fmode` 112 / 122 / 122 | mode parsing shared with `freopen` (#60): +26 / +38 / +40 for a program that calls `fopen` |
| `fclose` | 69 / 83 / 85 | 82 / 100 / 111 | calls the `tmpfile` hook when set (#61): +13 / +17 / +26, and `tmphook`'s pointer, 2 / 2 / 4 bytes of BSS |
| `atexit` | 49 / 51 / 59 | 55 / 57 / 71 | runs through `aerun` (#83): +6 / +6 / +12, and `aerun`'s 2 / 2 / 4 bytes of BSS |
| `strcspn` | 39 / 43 / 43 | 39 / 44 / 44 | no pointer subtraction past `PTRDIFF_MAX` (#83) |

## 3. Pins

| What | Pin |
|---|---|
| Open Watcom | open-watcom-v2 `2026-10-01-Build`, `ow-snapshot.tar.xz`, SHA-256 `e6aa1b1e40ac8bbf97658d2c70fff8a4242d6ca4a1c60806f2baa5317083d4fe` |
| JWasm | v2.20, commit `ac54827ff40b77ecd6e77ed0866a43fc60cd5fe1`, patches `patches/jwasm` (set `3f4b8545907b`) |
| Library flags | `wcc -q -zq -zl -zld -x -0 -os -s -bt=dos -wx -we -Iinclude -m{s,c,l}`; `jwasm -q -Icrt -D__{SMALL,COMPACT,LARGE}__` |
| DOSBox-X | 2026.01.02 (SDL2, Ubuntu package), `tests/run-dos`'s configuration: `machine=cga`, `core=normal`, `cputype=8086`; its DOS reports version 5 |
| libkitchen16 | 0.04, `libkitchen16-0.04.zip`, SHA-256 `5b8f197516599d65d807dad4d82ebb5e852682fb0a6857d834950449c94c51af` (`tests/k16/fetch`) |
| Host | Linux x86-64, Perl 5.42 |

## 4. libc16's own checks

Run from a clean checkout of the release branch at `6ca0107` (a new `git worktree`, so no earlier build output), with the pinned toolchain; the commits after it change only documents (this report, `docs/CONSUMERS.md`), so the libraries and tests are the same:

```text
make all && make test && make check-k16 && make dist
```

| Check | Result |
|---|---|
| `make all` | the three libraries and `build/stage` |
| `make test`: `check-gen` | 2 ok (`tests/time/mktime.c`, `clkconv.c` match their generators) |
| `make test`, each model (s, c, l) | 594 ok, 0 not ok, 0 skipped, in each: `scripts/check-8086` on every member and test object; `tests/check-abi` (70 checks, among them every public header in each language mode, `<stdint.h>`, `<stdbool.h>`, `<strings.h>`, the `LIBC16_KITCHEN16` stubs); `tests/check-members` (the exact members each test program links); `tests/check-selective`; `tests/startup/check-null`; and every suite of `tests/run-dos` under DOSBox-X |
| `make check-k16`, each model | 7 ok in each: `K16FMT`, `K16FMTJ` (`-j`), `K16MATH`, `K16UMB`, `K16UMBO`, `K16HDR`, and `k16hdr` (the opt-in changes nothing unused), with the real libkitchen16 0.04, fetched and checksum-verified |
| `make audit` (by `make dist`) | each library: `control` passes, 0 members over 0.50 (`docs/LICENSE-PROVENANCE.md`, "Results for 1.00") |
| `make dist` | `libc16-1.00.zip`, 65 files (66 at the final commit, with this report; `make dist` there passes too): `scripts/check-dist` ok (checksum file, single top directory, `VERSION` 1.00, libraries, every header and every document byte for byte, a passing audit, the source revision in `BUILD.txt`); `libc16-1.00-src.tar.gz`: `scripts/check-src` ok against `HEAD` |

Total 1,806 ok, 0 not ok.

**The packages, from a fresh extraction.** The ZIP holds `VERSION`, `LICENSE`, `README.md`, `BUILD.txt`, `lib/LIBC16.LIB`, `LIBC16C.LIB` and `LIBC16L.LIB`, all 29 public headers (8.3 names, as DOS needs), every document and spec with `docs/AUDIT.txt`, and `tools/fetch-watcom`; nothing else (no build output or diagnostics). Unpacked in a new directory, it built hello16 (small), tico16 (compact) and tar16 (large) with `LIBC16_ROOT` set to it: each program byte-identical to its candidate build, and each consumer's tests passed (12, 248 and 72). The source archive, unpacked and built with `make all` with no `.git`, gives the same members in every model, and every small and large member disassembles the same as the candidate's (the libraries differ only in the source paths `wcc` records, as README.md says); its `BUILD.txt` names the revision `unknown`, as documented.

The published release's own ZIP and source archive are made by the release workflow from the merge commit, so their checksums will differ from these local ones (the recorded paths and revision); the workflow runs the same `make`, `make test` and `make dist`.

## 5. Consumers

### 5.1 Method

Each consumer was cloned fresh at the head of its default branch and built three times from clean: against its own pinned release (`make`, as its CI does), against 0.22 and against the candidate (`make LIBC16_ROOT=...`, the documented override), with the same revision, flags, model, libkitchen16 release and toolchain each time. Each build's test target was run each time. Sizes are from the `.EXE` and the linker map: code is the sum of the `CODE`-class segments, and the members are the libc16 modules in the map. Revisions:

| Consumer | Revision (default branch) | Model | Pins libc16 | Programs measured | Tests run (each variant) |
|---|---|---|---|---|---|
| `gr-dos/hello16` | `1c42f4cbb6c7` | small | 0.01 | `hello.exe` | `make test`: 12 |
| `gr-dos/truncate16` | `0da8037cf051` | small | 0.01 | `truncate.exe` | `make test`: 132 |
| `gr-dos/crcsum16` | `ef2ba14b42db` | small | 0.01 | `crcsum.exe` | `make test` (unit and DOS): 72 |
| `gr-dos/df16` | `2e216c9a1a98` | small | 0.01 | `df.exe` | `make test` (unit and DOS): 103 |
| `gr-dos/md5sum16` | `bf1cb20a4c24` | small | 0.01 | `md5sum.exe` | `make test`: 68 |
| `gr-dos/which16` | `76c1ad10bc4e` | small | 0.01 | `which.exe` | `make test`: 102 |
| `gr-dos/cat16` | `1752f2c749fd` | small | 0.21 | `cat.exe` | `make test`: 146 |
| `gr-dos/ls16` | `995c4385eec1` | small | 0.18 | `ls.exe` | `make test`: 271 |
| `gr-dos/du16` (newer) | `bac79605f3ad` | small | 0.21 | `du.exe` | `make test` (unit and DOS): 150 |
| `gr-dos/fdimg16` (newer) | `0bc88e085a13` | small | 0.21 | `fdimg.exe` | `make test` (unit, mtools and DOS): 381 |
| `tico-edit/tico16` | `99307f387328` | compact | 0.03 | `tico.exe`, `tico_t.exe` | `make test` (unit, link check and DOS): 248 |
| `gr-dos/tar16` | `674ad72e06ed` | large | 0.03 | `tar.exe` | `make test`: 72 |
| `gr-dos/agi16` (newer) | `09a0e3947d2c` | large | 0.21 | `agi16.exe` | `make test`: 990 |
| `gr-dos/tcl16` | `37712918354f` | large (tools small) | 0.17; libkitchen16 0.02 | `TCL.EXE`; `CHILD`, `CAT`, `WC`, `PWD` | `make test`: 66; `make test-suite` (Tcl 6.7's own): 34 failures, every one in its baseline (`file-11.2`, which depends on timing, passes now and then in every variant) |
| `gr-dos/perl16` | `d9c6b9dae591` | large | 0.22; libkitchen16 0.03 | `PERL.EXE` and six test programs | `make test`: link and provenance 18, smoke 29, smoke-rt 11, install 36; `make test-t` (Perl 3's `t/`): 53 of 72, its baseline exactly |
| `plicease/sprocket` DOS client | `afa05f5eadb5` | small (`-ox`) | 0.19 | `SPROCKET.EXE`, `BENCH.EXE`, `FMTTEST.EXE` | `make test` (host), `check-version`, `check-map`, `check-map-negative`, `check-rebuild`, `dosbox-fmt`, `dosbox-hello`, `dosbox-tree`, `dosbox-client`; and with 0.22 and 1.00 `dosbox-image` and `FAULT=1 dosbox-hello` |
| `gr-dos/gr-dos` | `08226d791ac9` | small (`-j -zp1`), ATTRIB its own entry | 0.15 | ATTRIB, MEM, FDISK, FC, JOIN, SUBST, BACKUP, RESTORE, FILESYS, REPLACE, GRVER, MOVE, HELP | the 37 targets of its `make test`, most booting GR-DOS in QEMU (FDISK, MEM `/CLASSIFY`, install, JOIN/SUBST, BACKUP/RESTORE, FILESYS, REPLACE, MOVE, FC, HELP, ATTRIB in `test-utils`) |

The two libkitchen16 users keep their own libkitchen16 pins (0.02, 0.03) in all three variants; neither defines `LIBC16_KITCHEN16`, so they exercise the umbrella-header path. The opt-in path, with libkitchen16 0.04, is `make check-k16` (§4). Every pinned revision of `docs/CONSUMERS.md` is covered; du16, fdimg16 and agi16 are added as newer consumers.

The inventory at the top of `docs/CONSUMERS.md` was taken on 2026-10-26, before the migrations, at revisions that linked Open Watcom's runtime; those revisions cannot measure libc16. Each consumer is measured here at its current default branch, which is migrated (the migration PRs in "Migration status", and the later pins in the per-consumer sections).

### 5.2 Results

Bytes; "Δ" is the candidate against 0.22. Every program builds and passes its tests in all three variants.

| Program | Model | Own pin | 0.22 | 1.00 | Δ | Δ % | Code Δ | DGROUP / BSS Δ | Members, 0.22 → 1.00 |
|---|---|---|---|---|---|---|---|---|---|
| hello16 `hello.exe` | s | 1,386 | 1,436 | 1,436 | 0 | 0 | 0 | 0 / 0 | none (identical) |
| truncate16 `truncate.exe` | s | 5,728 | 5,802 | 5,802 | 0 | 0 | 0 | 0 / 0 | none (identical) |
| crcsum16 `crcsum.exe` | s | 5,948 | 6,106 | 6,154 | +48 | +0.79% | +39 | +16 / +2 | +`fmode`, +`tmphook` |
| df16 `df.exe` | s | 5,052 | 5,122 | 5,122 | 0 | 0 | 0 | 0 / 0 | none (identical) |
| md5sum16 `md5sum.exe` | s | 14,302 | 14,500 | 14,532 | +32 | +0.22% | +39 | 0 / +2 | +`fmode`, +`tmphook` |
| which16 `which.exe` | s | 4,270 | 4,760 | 4,760 | 0 | 0 | 0 | 0 / 0 | none (identical) |
| cat16 `cat.exe` | s | 5,678 | 5,678 | 5,678 | 0 | 0 | 0 | 0 / 0 | none (identical) |
| ls16 `ls.exe` | s | 10,588 | 10,588 | 10,588 | 0 | 0 | 0 | 0 / 0 | none (identical) |
| du16 `du.exe` | s | 9,422 | 9,422 | 9,422 | 0 | 0 | 0 | 0 / 0 | none (identical) |
| fdimg16 `fdimg.exe` | s | 40,490 | 40,490 | 40,490 | 0 | 0 | 0 | 0 / 0 | none (identical) |
| sprocket `SPROCKET.EXE` | s | 34,268 | 34,268 | 34,300 | +32 | +0.09% | +39 | 0 / +2 | +`fmode`, +`tmphook` |
| sprocket `BENCH.EXE`, `FMTTEST.EXE` | s | 6,510; 2,682 | same | same | 0 | 0 | 0 | 0 / 0 | none (identical) |
| tcl16 `CHILD`, `CAT`, `WC`, `PWD` | s | 3,886; 1,960; 1,161; 777 | 3,902; 1,976; 1,161; 777 | same | 0 | 0 | 0 | 0 / 0 | none (identical) |
| GR-DOS `FC.EXE` | s | 8,862 | 8,958 | 8,990 | +32 | +0.36% | +26 | 0 / 0 | +`fmode` |
| GR-DOS `HELP.EXE` | s | 5,862 | 6,086 | 6,118 | +32 | +0.53% | +39 | 0 / +2 | +`fmode`, +`tmphook` |
| GR-DOS `ATTRIB.EXE` (own entry) | s | 19,369 | 19,372 | 19,372 | 0 | 0 | 0 | 0 / 0 | none; no `cstart` in any variant |
| GR-DOS `MEM`, `FDISK`, `JOIN`, `SUBST`, `BACKUP`, `RESTORE`, `FILESYS`, `REPLACE`, `GRVER`, `MOVE` | s | 17,030; 37,640; 10,344; 11,558; 25,118; 26,876; 8,774; 14,802; 1,770; 8,380 | 17,030; 37,640; 10,376; 11,590; 25,150; 26,892; 8,774; 14,802; 1,802; 8,412 | same | 0 | 0 | 0 | 0 / 0 | none |
| tico16 `tico.exe` | c | 19,702 | 20,420 | 20,420 | 0 | 0 | 0 | 0 / 0 | none (identical) |
| tico16 `tico_t.exe` | c | 23,660 | 24,650 | 24,698 | +48 | +0.19% | +55 | 0 / +2 | +`fmode`, +`tmphook` |
| tar16 `tar.exe` | l | 20,758 | 21,614 | 21,662 | +48 | +0.22% | +40 | 0 / 0 | +`fmode` |
| agi16 `agi16.exe` | l | 50,802 | 50,802 | 50,834 | +32 | +0.06% | +12 | 0 / +4 | +`aerun` |
| tcl16 `TCL.EXE` | l | 124,096 | 124,128 | 124,192 | +64 | +0.05% | +67 | 0 / +4 | +`fmode`, +`tmphook` |
| perl16 `PERL.EXE` | l | 269,060 | 269,060 | 269,156 | +96 | +0.04% | +78 | 0 / +8 | +`aerun`, +`fmode`, +`tmphook` |
| perl16 `ETEMPTST.EXE` | l | 11,370 | 11,370 | 11,434 | +64 | +0.56% | +66 | 0 / +4 | +`fmode`, +`tmphook` |
| perl16 `EXECLTST`, `CTYPETST`, `HARDTST`, `FPCTST`, `EXETEST` | l | 12,312; 8,000; 9,938; 8,220; 11,764 | same | same | 0 | 0 | 0 | 0 / 0 | none |

**Every delta is explained by the four changed members (§2), and only programs that call them grow.**

- Code: `fopen` with `fmode` is +26 small, +38 compact, +40 large; `fclose` +13 / +17 / +26; `atexit` +6 / +6 / +12; `strcspn` +1 in compact and large. crcsum16, md5sum16, SPROCKET and HELP: 26 + 13 = 39. FC calls `fopen` and not `fclose`: 26. `tico_t.exe`: 38 + 17 = 55. tar16 calls `fopen` only: 40. agi16 calls `atexit` only: 12. TCL.EXE: 40 + 26 + 1 = 67. PERL.EXE: 40 + 26 + 12 = 78. ETEMPTST: 40 + 26 = 66.
- BSS: `tmphook`'s pointer (2 small and compact, 4 large) whenever `fclose` is linked, `aerun`'s (2 / 2 / 4) whenever `atexit` is. `DGROUP` grows only in crcsum16 (+16), where those 2 bytes cross a paragraph; elsewhere they fit the padding before the paragraph-aligned stack.
- `.EXE` bytes: the code delta rounded to the image's 16-byte alignment (the code segment ends at a paragraph before `DGROUP`, or each large-model code segment is aligned).
- No program links a new member it does not call: `tmphook` and `aerun` are pointers that `fclose` and `atexit` test; the `tmpfile` cleanup, `freopen`, `clock`'s initialisation, the locale structures and every other new member are linked only by their callers. 29 of the 40 programs measured are unchanged in size; the other 11 are exactly the ones that call `fopen`, `fclose` or `atexit` (`tests/check-selective` asserts the general rule in `make test`). Heap and stack use are unchanged: no changed member allocates, and the stack sizes in the maps are the same in every variant.
- **Same size, different bytes.** ATTRIB, MEM, JOIN, BACKUP, RESTORE, FILESYS and REPLACE (GR-DOS), EXECLTST and HARDTST (perl16) are the same size with the same members, but not byte-identical: `wcc` orders a program's own uninitialised statics differently when the headers declare more names, so their offsets move. Their disassembly differs only in that order; no instruction changed (§5.3).
- **Own pin → 0.22** is the history of earlier releases (for example `bufhook`, 0.16, in every stdio user); not part of this release's delta.

No regression needs approval under criterion 5: the largest growth is 96 bytes (PERL.EXE, 0.04%), the largest relative one 0.79% (crcsum16, 48 bytes).

### 5.3 Objects built against 0.22

ABI compatibility without recompiling: the objects of hello16, truncate16 and md5sum16 (small), tico16 (compact) and tar16 (large), compiled against 0.22's headers, were linked with the candidate's library using each consumer's own link command.

- hello16, truncate16 and md5sum16: the objects compiled against the two sets of headers are byte-identical, and so are the relinked programs and the candidate's.
- tico16 (`editor.obj`) and tar16 (`tar.obj`): the objects differ, only in the order `wcc` lays out the program's own uninitialised statics (the headers now declare more names, which changes the compiler's ordering; the disassembly differs in `ORG` and label lines only, no instruction). The relinked programs are the same size as the candidate's and pass the consumers' full DOS tests: tico16 248 of 248 (`tico.exe` and `tico_t.exe`), tar16 72 of 72.

perl16's run found the same layout-only effect in five of its objects (two test programs differ by 4 bytes with the same size and members).

## 6. Environments and limitations

- **Emulated only.** libc16's own DOS runs, and the consumers' but GR-DOS's, are DOSBox-X with an 8086 CPU (`cputype=8086`), whose DOS reports version 5. 17 of GR-DOS's 37 test targets boot GR-DOS itself (MS-DOS 4.00 sources) in QEMU; the rest run on the host. No real 8086/8088 hardware and no DOS 2.x system was used; `docs/ABI.md`, "DOS 2.0", checks DOS 2.0 compatibility against Microsoft's MS-DOS 2.0 `SYSCALL.DOC` instead, as before.
- **8086 instructions** are checked statically for every library member and test object (`scripts/check-8086`) and by running under DOSBox-X's 8086 core.
- **Known issues** are those in `docs/ABI.md`, "Known issues": the far `long long` `*`, `/`, `%` helpers (`__I8ME` and the like) are not provided; the 8086's `INT_MIN / 1`; library paths not reproducible across checkouts.
- **Provenance review.** 25 of the 56 module rows of `docs/LICENSE-PROVENANCE.md` are written, specified, tested and audited but await a maintainer's provenance review, every C90 addition since 0.22 among them (the paragraph after its table). This needs the maintainer's disposition before tagging: release with them pending, as earlier releases shipped the rows that predate 1.00, or review them first.

## 7. Criteria (§9.1)

| # | Criterion | Status | Evidence |
|---|---|---|---|
| 1 | Every C90 header but `<math.h>`; with `LIBC16_KITCHEN16`, libkitchen16's functions declared | met | `include/`; `tests/check-abi`; `make check-k16` (§4) |
| 2 | Every core interface Done or Unsupported with a reason; none Missing; K functions in a released libkitchen16 | met | `docs/C90-COVERAGE.md` §2 and §3, reconciled with the candidate (111 Done, 34 K in libkitchen16 0.04, `gets` Unsupported) |
| 3 | Spec, test in every model and sizes per model for every core interface; `check-selective` and `check-8086` pass | met | the reconciliation (every Done function named in a spec and called by a test); sizes in the specs, `docs/CONSUMERS.md` and §2 of the matrix; §4 |
| 4 | The `<limits.h>` defect fixed and checked by `make test` | met | #50; `tests/abi/limits.c` with and without `-j` (§4) |
| 5 | Every pinned consumer builds against 1.00, unchanged or with documented changes; unused members cost nothing; used members' changes measured and explained | met, no source change needed | §5: every consumer unchanged, all tests pass; 29 of 40 programs unchanged in size, the other 11 explained to the byte; no significant regression |
| 6 | `docs/ABI.md` names libkitchen16's dependencies and the 1.00 policy | met | `docs/ABI.md`, "Cross-library ABI" and "Policy" (#52) |
| 7 | The matrix updated to 1.00 and shipped | met | matrix version 1.00; in the ZIP, checked by `scripts/check-dist` |

**For the maintainer, before tagging:** approval of this report and the release PR; the disposition of the provenance rows still awaiting review (§6). Merging the PR publishes v1.00 through the release workflow (README.md, "Releasing"); its assets and checksums are then to be checked and the release recorded in #47.
