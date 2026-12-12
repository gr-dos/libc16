/* stdio.h - libc16 (C89 7.9, the parts docs/spec/stdio.md implements) */

#ifndef _LIBC16_STDIO_H
#define _LIBC16_STDIO_H

#include <_libc16.h>

#ifndef _LIBC16_SIZE_T
#define _LIBC16_SIZE_T
typedef unsigned size_t;
#endif

#ifndef NULL
#define NULL ((void *)0)
#endif

#define EOF          (-1)
#define BUFSIZ       512
#define FOPEN_MAX    8
#define FILENAME_MAX 80

/* tmpnam's names, TMPnnnnn.$$$ in the current directory */
#define L_tmpnam     13
#define TMP_MAX      32767

#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

/* A file position, as ftell gives it (fgetpos, fsetpos) */
typedef long fpos_t;

/* The members are private to libc16. A write stream with a buffer
 * (setvbuf) keeps its pending output from _base to _ptr. */
typedef struct __libc16_file {
    unsigned char *_ptr;    /* next byte to read from the buffer, or to fill */
    int _cnt;               /* bytes left in the buffer to read */
    unsigned char *_base;   /* the buffer */
    unsigned _bufsiz;
    int _fd;
    unsigned char _flag;
    unsigned char _hold;    /* character pushed back by ungetc */
} FILE;

#define _IOREAD  0x01
#define _IOWRT   0x02
#define _IOUNGET 0x04
#define _IOMYBUF 0x08    /* the buffer is from malloc */
#define _IOEOF   0x10
#define _IOERR   0x20
#define _IOWBUF  0x40    /* output is buffered */
#define _IOLBUF  0x80    /* ... and flushed after each \n */

/* setvbuf's modes */
#define _IOFBF 0
#define _IOLBF 1
#define _IONBF 2

extern FILE __cdecl __libc16_stdin;
extern FILE __cdecl __libc16_stdout;
extern FILE __cdecl __libc16_stderr;

#define stdin  (&__libc16_stdin)
#define stdout (&__libc16_stdout)
#define stderr (&__libc16_stderr)

void   __cdecl clearerr(FILE *fp);
int    __cdecl fclose(FILE *fp);
FILE * __cdecl fdopen(int fd, const char *mode);
int    __cdecl feof(FILE *fp);
int    __cdecl ferror(FILE *fp);
int    __cdecl fflush(FILE *fp);
int    __cdecl fgetc(FILE *fp);
int    __cdecl fgetpos(FILE *fp, fpos_t *pos);
char * __cdecl fgets(char *s, int n, FILE *fp);
FILE * __cdecl fopen(const char *path, const char *mode);
FILE * __cdecl freopen(const char *path, const char *mode, FILE *fp);
FILE * __cdecl tmpfile(void);
char * __cdecl tmpnam(char *s);
int    __cdecl fputc(int c, FILE *fp);
int    __cdecl fputs(const char *s, FILE *fp);
size_t __cdecl fread(void *ptr, size_t size, size_t nmemb, FILE *fp);
int    __cdecl fseek(FILE *fp, long offset, int origin);
int    __cdecl fsetpos(FILE *fp, const fpos_t *pos);
long   __cdecl ftell(FILE *fp);
size_t __cdecl fwrite(const void *ptr, size_t size, size_t nmemb, FILE *fp);
int    __cdecl getc(FILE *fp);
int    __cdecl getchar(void);
void   __cdecl perror(const char *s);
int    __cdecl putc(int c, FILE *fp);
int    __cdecl putchar(int c);
int    __cdecl puts(const char *s);
int    __cdecl remove(const char *path);
int    __cdecl rename(const char *oldname, const char *newname);
void   __cdecl rewind(FILE *fp);
void   __cdecl setbuf(FILE *fp, char *buf);
int    __cdecl setvbuf(FILE *fp, char *buf, int mode, size_t size);
int    __cdecl ungetc(int c, FILE *fp);

#define feof(fp)   (((fp)->_flag & _IOEOF) != 0)
#define ferror(fp) (((fp)->_flag & _IOERR) != 0)
#define clearerr(fp) ((void)((fp)->_flag &= ~(_IOEOF | _IOERR)))
/* Microsoft's, not C89's; a macro only */
#define fileno(fp) ((fp)->_fd)
#define getc(fp)    fgetc(fp)
#define getchar()   fgetc(stdin)
#define putc(c, fp) fputc(c, fp)
#define putchar(c)  fputc(c, stdout)

/* With LIBC16_KITCHEN16 defined, libkitchen16's part of this header
 * (docs/ABI.md): its #include of this header is then a no-op. */
#ifdef LIBC16_KITCHEN16
#include <kitchen16/stdio.h>
#endif

#endif
