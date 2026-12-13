# Spec: command-line options

**Header:** `<unistd.h>`  
**Members:** `getopt` (the function and its four variables)  
**Tests:** `tests/getopt` (run by `tests/run-dos`, in every model)

This is the behavioural spec an implementation is written from (decision 6). It does not describe any existing implementation.

## Sources

- POSIX.1-2008 (IEEE Std 1003.1-2008), `getopt`, and the Utility Syntax Guidelines (XBD 12.2). `getopt` is a post-C90 addition (`docs/C90-COVERAGE.md` §6, ticket P1, #63).
- `docs/spec/startup.md` for how the core startup splits the command line into `argv`, and `docs/spec/stdio.md` for the `stderr` stream.

## Declarations

`<unistd.h>` declares exactly these:

    extern char *optarg;
    extern int optind, opterr, optopt;
    int getopt(int argc, char *const argv[], const char *optstring);

all `__cdecl` (`_getopt`, `_optarg`, `_optind`, `_opterr`, `_optopt`). libc16 has no other POSIX header, and declares the other POSIX functions it has where Microsoft C does (`<io.h>`, `<direct.h>`, `<process.h>`, `docs/C90-COVERAGE.md` §6); `<unistd.h>` does not include those headers. `optind` starts at 1 and `opterr` at 1; `optarg` is a null pointer and `optopt` 0 before the first call.

## `int getopt(int argc, char *const argv[], const char *optstring)`

`optstring` lists the option characters; a character followed by `:` takes an argument. Its bytes are compared with the option characters as `unsigned char`, so a byte from 80h matches whatever plain `char`'s signedness, in the consumer or in the library (#88 F2). Each call returns the next option character from `argv`, starting at `argv[optind]`, and keeps its place between calls.

- **Where options end.** If `argv[optind]` is a null pointer, does not begin with `-`, or is `-` alone, or if `optind` is not less than `argc`, `getopt` returns -1 and leaves `optind` as it is. If it is `--`, `getopt` increments `optind` and returns -1. Options are not permuted: the first operand ends the scan, and the operands are `argv[optind]` to `argv[argc - 1]`.
- **Clusters.** An argument may hold several options (`-abc`); each call returns one, and `optind` is incremented after the last character of the argument has been returned.
- **Arguments.** For an option followed by `:` in `optstring`, `optarg` points at the rest of the same argument if there is any (`-ofile`: `"file"`, inside `argv`'s own string), and otherwise at the whole next argument, whatever it is (`-o -x` gives `"-x"`; `-o --` gives `"--"`), and `optind` then points past it. If there is no next argument (`optind + 1` is not less than `argc`), the argument is missing.
- **Return values.** The option character, as an `unsigned char` converted to `int` (so a byte from 80h is positive, and 0xFF is 255, not -1); -1 at the end; `'?'` for a character not in `optstring` (`:` is never an option character) or, unless `optstring` begins with `:`, a missing argument; `':'` for a missing argument when `optstring` begins with `:`.
- **`optopt`** is set by every call that reads an option character, to that character, so after `'?'` or `':'` it is the offending option.
- **`optarg`** is set to a null pointer at the start of every call, so it is null after any return but that of an option that takes an argument.
- **`optind`** after a missing argument is `argc`.
- **Edge cases.** An empty `optstring` makes every option unknown. A required argument may be an empty string: `-b ""` gives `optarg` pointing at the empty argument, not a null pointer. An unknown option inside a cluster (`-azb`) gives `'?'` and the scan goes on with the rest of the cluster (`b`). `opterr` affects only the messages, never the results.
- **After -1.** The normal loop stops at the first -1, and a new scan starts with a restart (below). A call after -1 without a restart is defined as follows, with no state beyond `optind`: if the scan ended at an operand, at `-` alone, at a null entry or at `argc`, it returns -1 again with `optind` unchanged; if it ended at `--`, `optind` points past it, so the call reads `argv[optind]` as it stands, and an operand there that begins with `-` (such as `-b` in `-a -- -b file`) is parsed as options. A program that wants the operands after `--` must stop at the first -1 (#88 F5).
- **Messages.** When `getopt` returns `'?'`, `opterr` is nonzero and `optstring` does not begin with `:`, it writes one line to the `stderr` stream with `fputs`:

      PROG: invalid option -- c
      PROG: option requires an argument -- c

  where PROG is `argv[0]` as given (under DOS, usually the program's full path, such as `C:\TOOLS\PROG.EXE`) and `c` the option character, as a byte. POSIX requires a message naming the program and the option, in an unspecified format; these are the messages of most implementations. No message is written for `':'`, nor when `opterr` is 0. The message goes through the stream, not handle 2, so `freopen` and `setvbuf` on `stderr` apply to it, as they do to `perror`'s (#73 F3).
- **Restarting.** Setting `optind` to 0 restarts the scan at `argv[1]` with nothing pending, even in the middle of a cluster (a GNU and BSD convention; POSIX leaves restarting unspecified). Setting it to 1 also restarts, but only when no cluster is pending: after the previous scan returned -1, or after a call that finished an argument. Changing `optind` in the middle of a cluster to anything but 0 is not supported (the rest of the cluster would be returned first). A new `argv` must be scanned from a restart.

**Not provided:** GNU extensions: permuting operands after options, `::` for an optional argument, a leading `+` or `-` in `optstring`, and `getopt_long`. A leading `+` is an ordinary option character here.

**State.** One static pointer, into the current cluster, and the two message strings (in which the option character is stored before writing) are the function's own; `getopt` is not reentrant, as POSIX allows.

## Footprint

`getopt` is one member: 309, 460 and 464 bytes of code (small, compact, large), 63 bytes of data for the messages and the initial `optind` and `opterr`, and 6, 10 and 10 bytes of BSS (`optopt`, `optarg` and the cluster pointer). It links `fputs` and `stderr` with what they need (`bufhook`, `write`, `strlen`, `fdtab`, `errno`, `doserr`), no formatted output, and nothing else. A program that calls only `getopt` is 786, 998 and 1014 bytes larger than one that only reads `argc` and `argv`; most of that is the output path, which a program that writes to `stderr` has anyway.

## Tests

`tests/getopt/goopts` scans vectors built in the test, restarting with `optind = 0`: options alone and clustered, arguments attached (`optarg` inside the argument) and separate, arguments that begin with `-` or are `--`, the end at `--` (skipped), `-` alone, an operand, a null entry and `argc` 0 and 1; unknown options, `:` as an option, and a missing argument at the end of the vector and of a cluster, checking the return value, `optopt`, `optind` and `optarg`; with `opterr` 0 and with a leading `:`, which give no message (and `':'` for a missing argument); a byte from 80h as an option; a restart in the middle of a cluster and after a completed scan. Since #88 F5 it also checks an empty `optstring`, an empty required argument (`optarg` is `""`), an unknown option inside a cluster followed by valid ones, 0xFF returned as 255, valid options with `opterr` 0, and calls after -1 without a restart, at an operand and after `--`. It puts a file on handle 2 and checks that exactly the six expected messages were written to it. `tests/getopt/goargs` runs the usual `while ((c = getopt(...)) != -1)` loop over its own command line, `-v -o OUT.TXT -qn5 -- -x FILE`, and checks the options, their arguments and the two operands left after `--`. `tests/getopt/gojay` links `crt/getopt.c` compiled with `-j` (`tests/getopt/half/getoptj.c`) before the library, and checks that bytes 0xE9, 0xFF, 0x80 and 0xA0 in `optstring` match, alone, clustered and with an argument, are returned positive, and that an unknown 0xFE gives `'?'` with a positive `optopt`; compiled without the cast it fails. `tests/getopt/gostream` (#88 F4) shows that the messages follow the `stderr` `FILE`, not handle 2: with `stderr` closed, handle 2 taken by another file and `stderr` reopened on a file and so on another handle, valid options write nothing and an unknown option's message goes to `stderr`'s file and not to the file on handle 2; with a read-only file under `stderr`'s handle, the write fails, `getopt` still returns `'?'` (or `':'` with a leading `:`) with `optopt`, and the stream's error indicator is set; and with `stderr` fully buffered by `setvbuf`, the message is buffered in order between two other lines, nothing reaches the file before `fflush`, and the three lines come out in order. `goopts`, `goargs` and `gojay` check their exact members, and `getopt` adds no formatted output to them: `getopt` links `fputs` and `stderr`, and no formatted output.
