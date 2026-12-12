# Spec: stdio streams

**Header:** `<stdio.h>`  
**Members:** one per stream object (`stdin`, `stdout`, `stderr`) and one per function; private members `streams` (the stream table), `bufhook` (the pointers to the buffering engine), `bufio` (the engine) and `bufexit` (its termination routine, in assembly)  
**Tests:** `tests/stdio`, `tests/stdbuf`, `tests/bufperf`, `tests/process/bufkid`

This is the behavioural spec an implementation is written from (decision 6). It does not describe any existing implementation.

## Sources

- C89 7.9 (input/output), for every function listed here; 7.9.7.10 (`puts`), 7.9.7.6 (`getchar`), 7.9.9.5 (`rewind`), 7.9.10.4 (`perror`), 7.9.9.1 and 7.9.9.3 (`fgetpos`, `fsetpos`) and 7.9.7.7 (`gets`, which libc16 does not provide); for `fseek` and `ftell`, 7.9.9.2 and 7.9.9.4, with 7.9.7.11 (`ungetc`'s effect on the file position); for buffering, 7.9.3 (files), 7.9.5.2 (`fflush`), 7.9.5.5 (`setbuf`), 7.9.5.6 (`setvbuf`) and 7.10.4.3 (`exit` flushes the streams); C99 7.19.3 for when line-buffered output is written before input.
- The interface of Microsoft C 5.1's `fseek` and `ftell`: the Microsoft C 5.1 run-time library reference.
- `fdopen`: POSIX.1-2008 and the Microsoft C 5.1 run-time library reference; INT 21h function 4400h (IOCTL, get device information), to tell whether a handle is open: Ralf Brown's Interrupt List.
- `docs/spec/io.md`, which streams are built on; INT 21h function 40h (write), whose count says how many bytes DOS wrote: Ralf Brown's Interrupt List.
- gr-dos/libc16#34, which measured unbuffered output in `gr-dos/perl16` and set the requirements of "Buffering".

## Scope

libc16 implements the stream functions its consumers use (`docs/CONSUMERS.md`) with their C89 semantics, and no others: `fopen`, `freopen`, `fdopen`, `fclose`, `fflush`, `setvbuf`, `setbuf`, `fgetc`, `getc`, `fgets`, `fread`, `fputc`, `putc`, `putchar`, `fputs`, `puts`, `fwrite`, `getchar`, `ungetc`, `fseek`, `ftell`, `fgetpos`, `fsetpos`, `rewind`, `feof`, `ferror`, `clearerr`, `perror`, `tmpnam`, `tmpfile`, and Microsoft's `fileno`. The formatted functions (`printf` and the rest) are not provided (DESIGN.md §7; decision 3).

**`gets` is not provided, deliberately** (C90 coverage decision Q5). Its interface cannot say how large the destination is, so no call of it is safe; C11 removed it. `<stdio.h>` does not declare it, and a program that calls it fails to compile with the consumer flags (`-we` makes the implicit declaration an error) or to link. `fgets(s, n, stdin)` is the replacement; it keeps the `\n`.

## Streams

- `stdin`, `stdout` and `stderr` are handles 0, 1 and 2, in the handle's mode (text unless changed with `setmode`). Each is its own member, so a program that uses only `stderr` links only `stderr`.
- **Output is unbuffered unless the program asks for a buffer** with `setvbuf` or `setbuf` ("Buffering"). An unbuffered output call reaches DOS (`write`) before it returns: nothing is lost when a program ends without closing or flushing, and output to `stdout` and `stderr` appears in the order it was written. Every stream starts unbuffered, the standard ones included, so a program that never calls `setvbuf` or `setbuf` behaves, and links, as before 0.16.
- **Input is buffered**, from `read`, so text-mode translation is `read`'s. `stdin`'s buffer is 128 bytes; a stream from `fopen` has its own.
- `freopen` reopens a stream in place, whichever it is, so it does not use the table, nor link it.
- `fopen` and `fdopen` streams use one fixed table, so that neither needs the heap: with the standard streams, `FOPEN_MAX` (8) streams can be open at once. A further `fopen` or `fdopen` fails with `EMFILE`. The table and its buffers are a member of their own, so `fopen` does not link `fdopen` and `fdopen` does not link `fopen` or `open`.

## Functions

- **`FILE *fopen(const char *path, const char *mode)`:** `mode` is `r`, `w` or `a`, optionally followed by `+` (update), `b` (binary; otherwise text), or both in either order (`r+b` or `rb+`). `r` opens an existing file, `w` creates or truncates, `a` creates and appends (`O_APPEND`). Without `+` the stream is for reading (`r`) or writing (`w`, `a`); with `+` it is for both ("Update streams"): `r+` opens an existing file without truncating it, `w+` creates or truncates, and `a+` creates, reads from anywhere and writes at the end. The position starts at the start of the file in every mode, `a` and `a+` included (their writes still go to the end). On failure returns a null pointer with `errno` from `open` (`ENOENT` for `r` or `r+` and a file that does not exist); any other mode, a second `+` or `b` among them, fails with `EINVAL`.
- **`FILE *fdopen(int fd, const char *mode)`:** a stream, in the table `fopen` uses, over the handle `fd`, which is already open (POSIX; Microsoft's `fdopen`). `mode` is `r`, `w` or `a`, optionally followed by `+`, by `b` or `t`, or by `+` and one of `b` and `t` in either order:
  - `r` makes a read stream and `w` and `a` a write stream; with `+` after the letter (`r+`, `w+`, `a+`), the stream is for both reading and writing ("Update streams"). None changes the file: `w` does not truncate it, and nothing is created.
  - `a` also sets the handle's append mode, as `O_APPEND` does (`docs/spec/io.md`), so each write goes to the end of the file, as for `fopen`'s `a`.
  - `b` sets the handle to binary mode and `t` to text mode, as `setmode` does. With neither, the handle keeps its mode. (Microsoft's sets text mode then, from its default `_fmode`; libc16 keeps the mode, so that a stream over a handle from `dup` reads and writes as the original handle does.)
  
  The stream reads from, and writes at, the handle's position; its indicators are clear and it has nothing pushed back. `fileno` gives `fd`, and `fclose` closes `fd`. On failure `fdopen` returns a null pointer, leaving the handle open and its mode unchanged: `EINVAL` for any other `mode`; `EBADF` if `fd` is not an open handle (checked with INT 21h 4400h), or is negative or 20 or more; `EMFILE` if the table is full. `fdopen` does not check that the handle was opened for reading or writing as `mode` says; a read or write that DOS refuses sets the stream's error indicator, as for any stream.
- **`FILE *freopen(const char *path, const char *mode, FILE *fp)`** (C89 7.9.5.4): opens the file `path` as `fopen` does, with `fopen`'s modes, on the stream `fp` itself, and returns `fp`; mostly used to redirect `stdin`, `stdout` and `stderr`. `fp` is `stdin`, `stdout`, `stderr` or a stream from `fopen` or `fdopen`, open or not; a standard stream that has been closed may be reopened, but a stream from the table that has been closed may not, since another `fopen` may have taken its slot. In order:
  1. **Checks, which change nothing if they fail:** returns a null pointer with `errno` `EINVAL`, leaving the stream open and unchanged, if `path` is a null pointer (C99 lets `freopen` change a stream's mode that way; libc16 does not), if `mode` is not one of `fopen`'s, or if `mode` reads (`r`, or any mode with `+`) and the stream has no input buffer. `stdout` and `stderr` have none, nor has a write stream that `setvbuf` or `setbuf` has given an output buffer (its own 128 bytes were replaced, and finding them again would link the stream table); `stdin` and the other streams have theirs, so they can be reopened for reading.
  2. **Closes the stream** if it is open, as `fclose` does but ignoring any failure (C89 7.9.5.4): writes its pending output, gives up a buffer from `setvbuf` or `setbuf` (freeing one `setvbuf` allocated), and closes its handle. The stream is then unbuffered, its indicators clear and nothing pushed back.
  3. **Opens `path`** with `open`. If that fails, returns a null pointer with `errno` from `open`: the old file is closed, its output written, and the stream is closed (a stream from the table leaves its slot free). Otherwise the stream reads from or writes to the new handle, from the start of the file (`a` and `a+` write at its end), in text mode unless `mode` has `b`.

  The stream takes the handle `open` returns. DOS gives the lowest free handle, and the stream's old handle was closed first, so reopening `stdin`, `stdout` or `stderr` while the lower handles are open gives it handle 0, 1 or 2 again: `fileno` is unchanged, and a child run by `system` or the spawn functions inherits the redirection. To undo a redirection, a program saves the handle with `dup` before `freopen`, then flushes the stream and moves the saved handle back with `dup2`.
- **`int fclose(FILE *fp)`:** writes the stream's pending output, gives up its buffer (freeing one `setvbuf` allocated), and closes the stream and its handle; 0, or `EOF` if the write or `close` fails. The stream and its handle are closed either way, and output DOS did not take is then lost (C89 7.9.5.1 disassociates the stream whatever happens). The standard streams may be closed too.
- **`int fflush(FILE *fp)`:** writes `fp`'s pending output ("Buffering") and returns 0, or `EOF` with the error indicator set and `errno` from the write if DOS does not take all of it; what it did not take stays pending. `fflush(NULL)` does so for every stream with a buffer, and returns `EOF` if any write failed. An unbuffered stream has nothing pending: 0. On an input stream it does nothing and returns 0 (C leaves that undefined).
- **`int setvbuf(FILE *fp, char *buf, int mode, size_t size)`, `void setbuf(FILE *fp, char *buf)`:** "Buffering".
- **`int fgetc(FILE *fp)`:** the next byte as an `unsigned char` converted to `int`, or `EOF` with the end-of-file indicator set at end of file, or with the error indicator set on a read error.
- **`char *fgets(char *s, int n, FILE *fp)`:** reads at most `n - 1` bytes, stopping after a `\n`, and stores a terminating null. Returns `s`, or a null pointer if end of file came before any byte was read (leaving `s` unchanged) or a read error occurred.
- **`size_t fread(void *ptr, size_t size, size_t nmemb, FILE *fp)`:** reads up to `nmemb` elements of `size` bytes into `ptr`, as if by `fgetc` for each byte (a pushed-back byte first), and returns the number of complete elements read: fewer than `nmemb` only at end of file, with the end-of-file indicator set, or on a read error, with the error indicator set. A partly read element's bytes are stored but not counted. If `size` or `nmemb` is 0, returns 0 and reads nothing.
- **`size_t fwrite(const void *ptr, size_t size, size_t nmemb, FILE *fp)`:** writes `nmemb` elements of `size` bytes from `ptr`, as if by `fputc` for each byte, and returns the number of complete elements written; fewer than `nmemb` only on a write error (including a full disk), with the error indicator set. On a buffered stream an element is written when its bytes are in the buffer or the file; after a failed write, the count is of the elements DOS wrote whole ("Errors"). If `size` or `nmemb` is 0, returns 0 and writes nothing.
- **`int fputc(int c, FILE *fp)`:** writes `c` as an `unsigned char`; returns it, or `EOF` with the error indicator set.
- **`int fputs(const char *s, FILE *fp)`:** writes `s` without its terminator; returns 0, or `EOF` with the error indicator set.
- **`int ungetc(int c, FILE *fp)`:** pushes back one byte, which the next read returns; clears the end-of-file indicator. Pushing `EOF`, or a second byte before the first is read, fails with `EOF`.
- **`int feof(FILE *fp)`, `int ferror(FILE *fp)`:** the indicators; also macros.
- **`void clearerr(FILE *fp)`:** clears the end-of-file and error indicators (C89 7.9.10.1), and nothing else: the buffer, a pushed-back byte and the position are unchanged. Also a macro, which evaluates `fp` once.
- **`int fileno(FILE *fp)`:** the stream's DOS handle: 0, 1 and 2 for `stdin`, `stdout` and `stderr`. A macro only, as in Microsoft C 5.1's `<stdio.h>` (it is not C89), so it links nothing.
- **`int getc(FILE *fp)`, `int putc(int c, FILE *fp)`, `int putchar(int c)`:** `fgetc`, `fputc`, and `fputc` to `stdout`; also macros, which evaluate their arguments once.
- **`int getchar(void)`:** `fgetc(stdin)`; also a macro.
- **`int puts(const char *s)`:** writes `s` without its terminator, then `\n`, to `stdout`, as `fputs` and `fputc` do (so through `stdout`'s buffer if it has one, and as CR LF in text mode). Returns 0, or `EOF` with the error indicator set if either write fails; after a failed write of `s` the `\n` is not written.
- **`void rewind(FILE *fp)`:** `(void)fseek(fp, 0L, SEEK_SET)`, then clears the error indicator (C89 7.9.9.5). So, as for `fseek`, pending output is written first, a pushed-back byte and the input buffer are dropped, and the end-of-file indicator is cleared if the seek succeeds. If the seek fails, the end-of-file indicator is unchanged and `errno` is as `fseek` leaves it, but the error indicator is still cleared. Not a macro.
- **`void perror(const char *s)`:** writes to `stderr`, as `fputs` does, `s`, `": "` and then the message `strerror` gives for the value `errno` had on entry, and `\n`. If `s` is a null pointer or the empty string, only the message and `\n`. The message is `strerror`'s (`docs/spec/string.md`), so its text is the same as `strerror`'s for every value. It goes through the stream, not straight to handle 2, so it follows any pending output in `stderr`'s buffer (if the program gave it one), and goes wherever `stderr` refers to. Write errors set `stderr`'s error indicator and are otherwise ignored. `errno` is unchanged unless a write fails.

Reading from a stream opened for writing, or writing to one opened for reading, fails with the error indicator set.

## Temporary files

C89 7.9.4.3 and 7.9.4.4. DOS has no file that removes itself, so libc16 removes `tmpfile`'s files itself, on `fclose` and at termination.

- **Names.** A temporary name is `TMP` followed by five decimal digits and `.$$$`, such as `TMP00001.$$$`: a name relative to the current directory, of 12 characters. `<stdio.h>` defines **`L_tmpnam` as 13** and **`TMP_MAX` as 32767**, as Microsoft C does. The environment variables `TMP` and `TEMP` are not used, so names have a fixed length and `getenv` is not linked; a program that wants its temporary files elsewhere changes directory first, or builds its own names.
- **`char *tmpnam(char *s)`:** generates the next name of the sequence 00001, 00002, ... 32767, then 00001 again, that does not name an existing file or directory (INT 21h 4300h, which fails for it), skipping those that do. So each call gives a different name, up to `TMP_MAX` calls (C89 7.9.4.4), and no name of an existing file. Stores it in `s`, which must have room for `L_tmpnam` characters, and returns `s`; with a null `s`, stores it in a static array, which the next such call overwrites, and returns that. Returns a null pointer, with `errno` `EEXIST`, if all `TMP_MAX` names exist. A DOS failure other than the name's absence also counts as absent: the name is returned, and a program's attempt to create it reports the error. Another program, or the same one, may create the file between `tmpnam` and its use; under DOS, without multitasking, only the program itself can.
- **`FILE *tmpfile(void)`:** creates a file with the next name `tmpnam` would give and opens it as a binary update stream (`"wb+"`), in the table `fopen` uses. It is created with `O_CREAT | O_EXCL` (`docs/spec/io.md`), so it never opens a file that already exists, on any DOS version: if another file of the name appears between the check and the creation, it takes the next name. DOS 3.0's INT 21h 5Ah, which makes up a unique name, is not used, so that DOS 2.0 needs no other code. Returns a null pointer with `errno`: `EMFILE` if the table is full, `EEXIST` if every name exists, or as `open` sets it (a full directory, a read-only disk).
- **Removal.** The file is removed:
  - by **`fclose`**, after the stream and its handle are closed, whether or not the close succeeded; and by **`freopen`**, which closes it the same way;
  - at **termination** (`exit` or returning from `main`), by a routine in the termination table that closes each temporary stream still open with `fclose`, so its file goes too. Pending output to it is dropped with the file.
  
  It is removed by its name, in the directory that is current when it is removed. **A program must not change its current drive or directory while a temporary file is open**: if it does, the file is left behind, and a file of the same name in the new directory, if any, is removed in its place. Like pending output (`"Termination"`), a temporary file is left behind when the program ends any other way: `abort`, a signal's default action, Ctrl-C, and the rest.
- **Linking (F3).** `fclose` and `freopen` call the removal through a pointer, in a member of its own (`tmphook`), that only `tmpfile` sets; null, it is not called. So a program that calls `fclose` or `exit` but not `tmpfile` links no name generation, no table of temporary files and no termination routine, only the pointer, which costs every program that calls `fclose` or `freopen` its data (2 bytes, 4 in the large model) and the code to test it. `tmpfile` keeps its own table, of each temporary stream's name number by its slot (`FILE`'s `_flag` has no bit to spare, and `FILE`'s layout does not change); that table and the termination routine are a member, `tmpexit`, that only `tmpfile` links. `tmpnam` links neither the stream table nor `tmpexit`.

## Update streams

A stream opened with `+` reads and writes the same file through one handle and one position (C89 7.9.5.3).

- **Output is unbuffered.** `setvbuf` and `setbuf` treat an update stream as a read stream ("Buffering"): its one buffer is its input buffer, so `setvbuf` with `_IOFBF` returns 0 and changes nothing, and `_IOLBF` and `_IONBF` fail with `EINVAL`.
- **Writing, then reading.** C89 requires `fflush`, `fseek` or `rewind` between them. An update stream's output is unbuffered, so nothing needs writing first: a read straight after a write is also correct, and reads from the position the write left (after the bytes written; at the end of the file for `a+`).
- **Reading, then writing.** C89 requires `fseek` or `rewind` between them, unless the read found the end of the file; so does libc16. `fseek(fp, 0L, SEEK_CUR)` empties the buffer and moves the handle to the stream's position, so the write goes where the reading stopped. `fflush` does not (it does nothing on input, above). Without the `fseek`, a write after a read that did not reach the end of the file goes to the handle's position, which is past the bytes still in the buffer (C leaves the result undefined). After a read that found the end of the file the handle is at the end, or, in text mode, at the `^Z` that ended it, and a write there overwrites the `^Z`.
- A write does not clear the end-of-file indicator, nor does it discard a buffer or a pushed-back byte left by reading (there is none if the rules above are kept).
- **Positions** are as for any stream ("File positions"): `ftell` and `fseek` work in either direction.
- **`a+`** writes at the end of the file whatever the position, as `a` does; after a write the position is the end. A text file that ends in `^Z` keeps it, and what is appended after it is past the end a text-mode read finds (as with `a`).

## File positions

A stream's **position** is the offset in the file, in bytes, of the next byte a read would take from the file, or a write would write. Bytes the stream has read into its buffer and not yet returned are not yet read: the position is before them.

- **Binary mode:** the buffer's bytes are the file's bytes, so the position is the handle's position less the bytes left in the buffer.
- **Text mode:** the position counts the file's bytes, not the translated ones. A `\n` that `read` made from `\r\n` stands for two bytes of the file, and the position before it is that of the `\r`; every other byte stands for one. A byte that `read` keeps after a `\r` (`docs/spec/io.md`) is in the file before the handle's position, and is not yet read. At the `^Z` that ends a text file the position is the `^Z`'s offset.
- **A byte pushed back by `ungetc`** moves the position back by one byte, in either mode, until it is read again or discarded. (In text mode C89 leaves the position unspecified here; one byte back is where a `\n` from `\r\n`, or any other byte, would be read again.) At position 0 there is no position before it.
- **A write stream's position** is its handle's, plus the bytes pending in its buffer, if it has one: the buffer holds the file's bytes ("Buffering"), so in text mode a pending `\n` counts 2.

- **`long ftell(FILE *fp)`:** the stream's position. With a byte pushed back at position 0 it returns -1L with `errno` `EINVAL`; if a DOS call it makes fails, -1L with `errno` as `docs/spec/io.md` maps the error. `ftell` changes nothing in the stream: its buffer, pushed-back byte, indicators, the handle's position and a byte kept by `read` are as they were when it returns, unless a DOS error leaves the position indeterminate ("Seek errors").
- **`int fseek(FILE *fp, long offset, int origin)`:** sets the position to `offset` bytes from the start (`SEEK_SET`), from the position `ftell` would return (`SEEK_CUR`), or from the end of the file (`SEEK_END`), and returns 0. Offsets count the file's bytes in text mode too, so any position `ftell` returned may be passed back with `SEEK_SET`, and `SEEK_CUR` and `SEEK_END` work as in binary mode. A position past the end of the file is allowed: reads there find the end of the file, and a write extends the file.
  - The target is worked out before the stream is changed. An `origin` other than the three, or a target before the start of the file, returns -1 with `errno` `EINVAL` and leaves the stream exactly as it was, pushed-back byte included. So does a failed `SEEK_CUR` from a pushed-back byte at position 0.
  - A stream with pending output writes it first, after checking `origin` (so an invalid `origin` writes nothing) and before working out the target, so that it goes where it was written. If that write fails, `fseek` returns -1 with `errno` from the write and the error indicator set, and moves nothing; the output DOS did not take stays pending ("Errors").
  - On success the buffer is emptied, a pushed-back byte and any byte kept by `read` are discarded, and the end-of-file indicator is cleared. The error indicator is not changed (C89 clears it only in `clearerr` and `rewind`).
  - If a DOS call fails, `fseek` returns -1 with `errno` as `docs/spec/io.md` maps the error, and the stream is as it was ("Seek errors").
  - A stream opened with `a` still writes at the end of the file (`O_APPEND`); `fseek` changes only where `ftell` and the next write start counting from.

- **`fpos_t`** is `long`: a position as `ftell` gives it. `<stdio.h>` defines it.
- **`int fgetpos(FILE *fp, fpos_t *pos)`:** stores `ftell(fp)` in `*pos` and returns 0; if `ftell` fails, returns -1 with `errno` as `ftell` set it, and leaves `*pos` unchanged.
- **`int fsetpos(FILE *fp, const fpos_t *pos)`:** `fseek(fp, *pos, SEEK_SET)`, returning 0, or -1 with `errno` as `fseek` sets it. So on success it writes pending output first, clears the end-of-file indicator and discards a pushed-back byte (C89 7.9.9.3), and leaves the error indicator alone; on failure the stream is as `fseek` leaves it.

### Seek errors

A DOS seek (INT 21h 42h) that fails does not move the handle, but an earlier one in the same call may have: `fseek` with `SEEK_END` moves the handle to the end to find its offset, and `ftell` in text mode may move it to look at the file. When a DOS call fails, `fseek` and `ftell` move the handle back to where it was before the call, if they had moved it, and then:

- **If the handle is where it was** (it never moved, or moving it back worked), the stream is exactly as before the call: its buffer, pushed-back byte, a byte kept by `read`, the indicators and its position. The call returns -1 (`fseek`) or -1L (`ftell`) with `errno` from the first DOS error.
- **If moving the handle back fails too,** the stream's position is indeterminate. The buffer, the pushed-back byte and a byte kept by `read` are discarded, so that the stream reads from wherever the handle is, the indicators are unchanged, and the call still returns -1 or -1L with `errno` from the first DOS error. A later successful `fseek` makes the stream's position definite again.

Neither function reports success after any DOS call in it has failed.

## Buffering

A write stream is **unbuffered**, **fully buffered** or **line-buffered** (C89 7.9.3). Every stream starts unbuffered; only `setvbuf` and `setbuf` change that, so libc16 has no buffering policy of its own and a program chooses one. A program that writes many small items to a file, as an interpreter does, should buffer it fully; one that writes to the console line-buffered, or leave it unbuffered:

    setvbuf(stdout, NULL, isatty(fileno(stdout)) ? _IOLBF : _IOFBF, BUFSIZ);

and, for each stream it opens for writing, `setvbuf(fp, NULL, _IOFBF, BUFSIZ)`. `stderr` is best left unbuffered, as C89 7.9.3 has it. The trade-offs: a buffer makes one DOS write of many output calls (`tests/bufperf`), but costs its memory, links the heap when `setvbuf` allocates it, and leaves output pending, so that it can be lost on an abnormal end and is overtaken by anything written to the handle directly ("Mixing streams and handles"). Line buffering on a device writes each line as it is finished, which is what a person at a console expects; full buffering on a device makes no output appear until the buffer fills.

### `setvbuf` and `setbuf`

- **`int setvbuf(FILE *fp, char *buf, int mode, size_t size)`** (C89 7.9.5.6): `mode` is `_IOFBF` (full), `_IOLBF` (line) or `_IONBF` (none), from `<stdio.h>`. Returns 0 on success, or a nonzero value with `errno` set and the stream as it was.
  - On a **write stream**, `setvbuf` first writes the stream's pending output, if it has a buffer already; if DOS does not take it all, `setvbuf` fails with `errno` from the write and changes nothing else. (C89 allows `setvbuf` only before any other operation on the stream; libc16 allows it at any time.) Then: `_IONBF` makes the stream unbuffered, ignoring `buf` and `size`. `_IOFBF` and `_IOLBF` give it `size` bytes at `buf` as its buffer, which must stay valid until the stream is closed or given another buffer; with a null `buf` it gets `size` bytes from `malloc` (`BUFSIZ`, 512, if `size` is 0), freed when the stream gives the buffer up. The buffer it had is given up (and freed, if `setvbuf` allocated it).
  - Fails with **`EINVAL`** for any other `mode`, or a buffer (`buf` not null, or a `size` other than 0 with a null `buf`) of fewer than 2 bytes, which cannot hold a text-mode `\r\n`; with **`ENOMEM`** if `malloc` fails, in which case the stream keeps the buffering it had (unbuffered, or its old buffer): a program that asks for a buffer it cannot have still writes correctly, only more slowly. Fails with `EBADF` for a closed stream, and with `EINVAL` for `_IOFBF` or `_IOLBF` once termination has begun ("Termination").
  - On a **read stream**, and an update stream (`+`; "Update streams"), input is already buffered, by the stream's own buffer (128 bytes): `_IOFBF` returns 0 and changes nothing (`buf` is not used, as C89 allows), and `_IOLBF` and `_IONBF` cannot be honoured and fail with `EINVAL`.
- **`void setbuf(FILE *fp, char *buf)`** (C89 7.9.5.5): `setvbuf(fp, buf, _IOFBF, BUFSIZ)`, or with a null `buf`, `setvbuf(fp, NULL, _IONBF, 0)`; it returns nothing. It never allocates, so it links no heap.

### What a buffer holds, and when it is written

- The buffer holds the stream's **pending output as the bytes are to be in the file**: in text mode each `\n` is stored as `\r\n` when it is written to the stream, as `write` would translate it, using the handle's mode at that time. So a flush is one DOS write (INT 21h 40h) of the pending bytes, for an append stream after a seek to the end of the file, as `write` does for `O_APPEND`, and its count says exactly which bytes reached the file. A `\r\n` is never split between two flushes for want of room.
- Pending output is written:
  - when the next byte does not fit in the buffer (for a text-mode `\n`, when its 2 bytes do not);
  - on a line-buffered stream, at the end of each output call that wrote a `\n`: everything pending, including the bytes after the `\n`, in one write;
  - by `fflush` on the stream, or `fflush(NULL)`; by `fclose`; by `setvbuf` or `setbuf` on the stream;
  - by `fseek` on the stream (`ftell` writes nothing, and counts pending bytes in the position, "File positions");
  - for a **line-buffered** stream, whenever any stream reads from its handle to refill its buffer (`fgetc`, `getc`, `fgets`, and `fread` beyond the buffer), as C99 7.19.3 has it, so that a prompt appears before input is read; fully buffered streams are not written then. Input taken from a stream's buffer reads nothing and writes nothing;
  - by `system`, `libc16_systeme` and the spawn functions, for every stream, before the child runs (`docs/spec/process.md`), so that a child writing to an inherited handle writes after the parent's earlier output; if that write fails, the function runs no child and returns -1 with `errno` from the write;
  - at termination ("Termination").
- **Binary mode keeps the writes whole buffers** (gr-dos/libc16#45). An output call to a binary-mode stream with a buffer of `size` bytes:
  1. if output is pending, completes the buffer from the call's bytes and writes it, `size` bytes in one DOS write (a call too small to complete it is only copied);
  2. writes the largest multiple of `size` of the call's bytes left, if any, straight from the call, in one DOS write, without copying them;
  3. copies the rest, fewer than `size` bytes, into the buffer.

  So every write is a multiple of `size` bytes except one that writes a partly filled buffer (`fflush`, `fclose`, a `\n` on a line-buffered stream, `fseek`, and the others listed above): a stream written from the start of a file, or from any multiple of `size`, whose `size` is a multiple of 512, gives DOS only whole, sector-aligned writes until it is flushed, and DOS need not merge a partial sector through its buffers. With `setbuf`, whose buffer is `BUFSIZ` (512) bytes, that needs no heap. A call of at least `size` bytes to an empty buffer is still not copied, but for its last `n % size` bytes (*tested*: `tests/stdbuf/wcount` checks the size of every write, for 1,016-byte calls through 512 and 4,096 bytes among others). Text-mode output always goes through the buffer, which is how it is translated, so its writes are not aligned: a `\r\n` is not split, and a flush may be a byte short.
- **Input is not aligned.** `fread` takes what is in the stream's 128-byte buffer and reads the rest of a large request straight from the file, as before; only the write rule above changed.
- `fputc`, `fputs` and `fwrite` buffer the same way, so `putc`, `putchar` and the formatted functions of `gr-dos/libkitchen16`, which write through `fwrite`, are buffered too.

### Errors

- A flush that DOS does not complete sets the stream's error indicator and `errno`: as `docs/spec/io.md` maps the DOS error, or `ENOSPC` when DOS writes fewer bytes than asked (a full disk). The bytes it wrote are in the file; the rest of the pending output stays pending, at the start of the buffer, to be written by a later flush.
- An output call that flushes and fails, fails: `fputc` returns `EOF`, `fputs` `EOF`, and `fwrite` the number of its elements that DOS wrote whole (a text-mode `\n` is written when both bytes of its `\r\n` are). None of the failing call's own bytes is left pending; bytes of earlier calls, which succeeded, are. So output is never dropped without a failure being reported for it: either the call that wrote it failed, or it stays pending, and `ferror` and `fflush`'s result report that it has not reached the file. A program can `clearerr` and `fflush` again, for example once there is room on the disk.
- `fclose` reports a failed flush with `EOF`; the output DOS did not take is then lost. Termination ignores a failed flush; the exit status is not changed.
- `ferror`, `clearerr` and `feof` work on buffered streams as on unbuffered ones; `clearerr` does not discard pending output.

### Termination

- **`exit` and returning from `main`** write every stream's pending output (C89 7.10.4.3), through a routine in the termination table (`docs/spec/startup.md`) that is linked with `setvbuf` and `setbuf`. The routine then makes every stream unbuffered, and from then on `setvbuf` and `setbuf` give no stream a buffer. So output written after it, by an `atexit` function or another termination routine, goes straight to DOS, after what was pending: the output is in the order it was written whichever of the termination table's routines runs first. Streams are not closed; DOS closes the handles.
- **Not written:** pending output is lost when the program ends any other way: `abort` (`docs/spec/stdlib.md`), the default action of a signal (`docs/spec/signal.md`), Ctrl-C ending the program through DOS, INT 21h function 4Ch or 00h called directly, and a program with its own entry point (`docs/spec/startup.md`) that does not end through `exit`. libc16 has no `_exit`. A program that must not lose output in these cases flushes first.

### Mixing streams and handles

A stream's pending output is in the program's memory, not yet in the file, and nothing outside the stream functions knows of it. The program must flush a buffered stream before:

- writing to its handle (`fileno(fp)`) with `write`, or to another handle for the same file or device, such as one from `dup`; otherwise those bytes overtake the pending output (`tests/stdbuf/bufline`);
- `dup2` onto its handle, closing its handle with `close`, `lseek` or `chsize` on it, or `setmode` (pending bytes were translated with the old mode, and stay so);
- handing the handle to a child some other way than `system`, `libc16_systeme` and the spawn functions, which flush.

Output to `stdout` and `stderr` is in order only while both are unbuffered, or after a flush. Reading a file through another stream or handle sees only the output that has been flushed; `filelength` on the stream's own handle gives the length without the pending bytes.

### Memory

- A buffer is the caller's (`setbuf`, or `setvbuf` with a `buf`), or from `malloc`: in the small model from `DGROUP`, and in the compact and large models from the far heap, outside `DGROUP`. No stream has a buffer of its own in static storage. (The stream table's input buffers, 128 bytes for each of its 5 streams, are unchanged.)
- `DGROUP` is otherwise unchanged in a program that does not call `setvbuf` or `setbuf`, but for 2 code pointers (4 bytes, 8 in the large model) of BSS that the output functions share. One that does adds a list of the buffered streams (`FOPEN_MAX` data pointers), one code pointer, one byte and a termination-table entry: 21 bytes in the small model, 37 in the compact and 41 in the large.

### Performance

`tests/bufperf/perf` measures each model under DOSBox-X (an 8086, `cputype=8086`, at DOSBox-X's default speed). An interpreter's print of four items a line, 2,000 lines to a file in text mode, makes 8,000 DOS writes unbuffered and 59 with a 512-byte buffer; 20,000 single bytes make 20,000 and 40. 64 text-mode blocks of 4,096 bytes make 2,112 writes unbuffered (`write` translates through 128 bytes of stack) and 519 buffered, and take no longer. The test fails if a buffered run makes more than a twentieth of the writes or takes as long, or if the blocks are slower buffered. `tests/stdbuf/wcount` checks the counts exactly: one write per buffer for full buffering, at most `BUFSIZ` - 1 bytes short of full; one per line for line buffering; and in binary mode the size of each write, whole buffers but for the last.

### Linking

- `setvbuf` links the buffering engine and `malloc` and `free`; `setbuf` the engine alone. The engine (`bufio`, with the termination routine `bufexit`) links the DOS write and `memcpy`, and not the stream table, `fopen`, `fdopen` or the standard streams.
- The stream functions reach the engine through two pointers, in a member of their own (`bufhook`), which `setvbuf` and `setbuf` set. `fputc`, `fputs`, `fwrite`, `fflush`, `fclose`, `fseek`, `fgetc` and `fread`, and `system`, `libc16_systeme` and the spawn functions, link `bufhook` and nothing else on account of buffering: a program that never calls `setvbuf` or `setbuf` links no buffering code, no heap and no termination routine, and its streams are unbuffered as before. `ftell` and the other stream members link nothing new. `freopen` links `fmode` (`fopen`'s mode parsing, which `fopen` links too), `open`, `close`, `bufhook` and `tmphook`, and not the stream table or `fopen`. `fclose` links `tmphook` too ("Temporary files"). `tmpnam` links nothing but `errno`; `tmpfile` links `tmpnam`, `tmpexit`, `tmphook`, the stream table, `open`, `fclose` and `unlink`. `puts`, `getchar`, `rewind` and `perror` link only the stream members they call: `puts` links `fputs`, `fputc` and `stdout`; `getchar` links `fgetc` and `stdin`; `rewind` links `fseek` (and so `ftell`); `perror` links `fputs`, `stderr` and `strerror`.
- `FILE` keeps its size and layout, and the bits of `_flag` that `feof`, `ferror` and `clearerr` test; three bits that were unused mark a buffered stream (`<stdio.h>`). A program or library compiled with the headers of an earlier release works with this one, and `gr-dos/libkitchen16`'s formatted output needs no change.

## Constraints

All are `__cdecl`. 8086 instructions only. Moving the stream table out of `fopen` for `fdopen` may change `fopen`'s size, but not what a program that calls it links besides the table. `fseek` and `ftell` cost nothing in a program that calls neither: the other members, `fgetc` and `fopen` among them, and `FILE` do not change for them, so such a program links the same members as before, of the same size. Buffering costs a program that does not ask for it only `bufhook` and the few bytes each stream function needs to test for a buffer ("Buffering", "Linking").

## Tests

`tests/stdbuf` covers buffering in every model, with `tests/stdbuf/wrhook.asm`, a hook on INT 21h that counts the DOS writes to a handle and can make them write fewer bytes than asked, or fail with a DOS error:

- `setvbuf`: invalid modes and sizes; full buffering in the caller's buffer and from `malloc` (`BUFSIZ` for a size of 0); text mode's `\r\n` in the buffer, unsplit; line buffering; changing the buffer and `_IONBF` writing what is pending; `setbuf`; read streams; line-buffered output written before input that reads, and not before input from the buffer; `fflush(NULL)`; `fseek` and `ftell` with pending output, an invalid `origin` writing nothing; append streams; `fdopen` and a handle's own write after `fflush`; `malloc` failing; a closed stream.
- `wfail`: short writes and a full disk, DOS errors, and what each leaves pending, written and counted, for `fputc`, `fputs`, `fwrite` (whole elements, and a text-mode `\n` half written), `fflush`, `fflush(NULL)`, `fseek`, `setvbuf`, `fclose` (which still closes the handle), line buffering, and large binary calls (the buffer completed and written, then DOS taking part of the direct write).
- `wcount`: the number of DOS writes for 2,000 lines of four items through `fputs`, `fwrite` and `putc`, fully and line-buffered, with 512 and 4,096 bytes, in text and binary mode, each file the same as unbuffered output makes it; the size of each binary write, for large and unaligned calls (1,016 bytes through `setbuf` and 4,096 bytes), a buffer whose size is not a power of 2, and line buffering; text through the buffer.
- `bufout`, `bufexit`, `bufabrt` and `bufchk`: termination writes pending output, for standard output and a file, returning from `main` and through `exit`, with an `atexit` function writing and calling `setvbuf` after; `abort` loses it.
- `bufline`: line-buffered standard output, and `write` to its handle overtaking a partial line.
- `setbuf`: standard output in the program's own buffer, linking no heap (`tests/stdbuf/members`).

`tests/process/bufkid` checks that `spawnl`, `system` and `libc16_systeme` write the pending output, a partial line included, before the child's, and `tests/process/buffail` that a failed write stops the child. `tests/bufperf/perf` measures the time and writes ("Performance"). The members files of every suite check that a program that does not call `setvbuf` or `setbuf` links no more than `bufhook` for it.

`tests/stdio/putsget` covers `puts` (strings and the empty string, then through a full buffer on `stdout`, interleaved with `fputs` and `putchar`, in text mode) and `getchar`, function and macro, from redirected input to `EOF` and the end-of-file indicator. `tests/stdio/rewind` covers `rewind` after reading to the end (both indicators set), with a byte pushed back, with pending buffered output, on an update stream switching from reading to writing, and on a stream whose handle has been closed under it (the seek fails, the error indicator is still cleared). `tests/stdio/perror` covers `perror` with a prefix, a null pointer and the empty string, for `ENOENT`, `EBADF`, 0 and an unknown value, `errno` unchanged after it, and its order with `stderr`'s pending buffered output; handle 2 is a file, which `perrchk` then checks.

`tests/stdio/freopen` covers `freopen`: a file stream reopened with another file and mode, its indicators and pushed-back byte cleared and its pending buffered output written to the old file; a null `path`, an invalid mode, and a read mode on a stream that has an output buffer, each failing with `EINVAL` and the stream still usable; a file that does not exist (`ENOENT`, the old file written and closed, its slot free for `fopen`); `stdout` and `stderr` redirected to files, keeping handles 1 and 2, then restored with `dup2`, and refusing `r`; `stdin` from a file in text and binary mode, keeping handle 0; and a closed `stderr` reopened.

`tests/stdio/tmpnam` covers `tmpnam`: `L_tmpnam` and `TMP_MAX`, the names of the sequence and their form, an existing file's name skipped, the static array with a null argument, and 40 names all different. `tests/stdio/tmpfile` covers `tmpfile`: writing, seeking and reading back in binary; the file present while open and removed by `fclose` and by `freopen`; an existing file of the next name left alone and skipped; a stream from `fopen` closed after `tmpfile` not removed; the table full (`EMFILE`). `tests/stdio/tmpexit` ends with temporary files open, one with pending buffered output, through `exit`, and `tmpchk` checks that they are gone. The members files show that the programs that call `fclose` and not `tmpfile` link `tmphook` and none of `tmpfile`, `tmpnam` and `tmpexit`.

`tests/stdio/fpos` covers `fgetpos` and `fsetpos` in binary and text mode (a `\r\n` counting two bytes), with a byte pushed back (and the failure at position 0, `*pos` unchanged), at the end of the file (the end-of-file indicator cleared), with pending buffered output, and with a negative position (`EINVAL`, the stream unchanged). `tests/check-abi` checks that `gets` is not declared.

`tests/stdio/fdopen` covers `fdopen` with `r`, `w`, `a`, `rb`, `wt` and `ab` over handles from `open` and from `dup`, reading and writing through the stream and the handle's position before and after; `b`, `t` and neither, each against `setmode`'s report of the handle's mode; `w` leaving the file's length alone; `a` appending after a seek to the start; `fileno`; `fclose` closing the handle; invalid modes (`r+`, `x`, the empty string); a closed handle, -1 and 20; and a full table, with five streams already open, leaving the handle usable. It also writes a line to standard output through `fdopen(dup(1), "w")`, which must appear in its output.
