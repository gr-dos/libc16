; tmpexit - libc16 (docs/spec/stdio.md, "Temporary files"; docs/spec/startup.md,
; "Termination table")
;
; tmpfile's table, the absolute path of each temporary stream's file by its
; slot in the stream table (empty for none), and a termination routine that calls
; __libc16_tmpdone (crt/tmpfile.c), which closes each temporary stream
; still open, so that fclose removes its file. Only tmpfile references the
; table, so only a program that calls tmpfile links this member. Its
; routine first runs the atexit functions, if any (crt/aerun.c).

        .8086
        include model.inc

STREAMS equ     5               ; FOPEN_MAX - 3, as in crt/stdio16.h
PATHMAX equ     80              ; FILENAME_MAX, <stdio.h>

_TEXT   segment byte public 'CODE'
_TEXT   ends
; The init segments first, as in crt/atexit.asm, so that the termination
; table follows the init table whichever module the linker sees first.
LIBC16_INIT_BEGIN segment word public 'DATA'
LIBC16_INIT_BEGIN ends
LIBC16_INIT segment word public 'DATA'
LIBC16_INIT ends
LIBC16_INIT_END segment word public 'DATA'
LIBC16_INIT_END ends
LIBC16_EXIT_BEGIN segment word public 'DATA'
LIBC16_EXIT_BEGIN ends
LIBC16_EXIT segment word public 'DATA'
LIBC16_EXIT ends
LIBC16_EXIT_END segment word public 'DATA'
LIBC16_EXIT_END ends
_BSS    segment word public 'BSS'
_BSS    ends

DGROUP  group   LIBC16_INIT_BEGIN, LIBC16_INIT, LIBC16_INIT_END, \
                LIBC16_EXIT_BEGIN, LIBC16_EXIT, LIBC16_EXIT_END, _BSS

        extrn   __libc16_tmpdone_:CDIST

_BSS    segment
ifdef FARCODE
        extrn   ___libc16_aerun:dword   ; crt/aerun.c, set by atexit
else
        extrn   ___libc16_aerun:word
endif
        public  ___libc16_tmps
___libc16_tmps  db      STREAMS * PATHMAX dup (?)
_BSS    ends

LIBC16_EXIT segment
ifdef FARCODE
        dd      tmpexit
else
        dw      tmpexit
endif
LIBC16_EXIT ends

_TEXT   segment
        assume  cs:_TEXT, ds:nothing, ss:DGROUP

; Called with SS = DGROUP, the direction flag clear and, in the small
; model, DS = DGROUP. C code expects DS = DGROUP in every model, and
; preserves SI, DI, BP and SS (and DS in the small model).
;
; C89 7.10.4.3 runs the atexit functions before the temporary files are
; removed, and one may use a temporary stream or call tmpfile, but the
; termination table's order is the link order. So if atexit is linked
; and has a function registered, its routine is called here first (it
; calls each function once, so the table's own call to it then does
; nothing more), with the same contract; it returns with DS = DGROUP.
tmpexit proc    CDIST
ifdef FARCODE
        mov     ax, word ptr ss:___libc16_aerun
        or      ax, word ptr ss:___libc16_aerun + 2
        jz      noae
        call    dword ptr ss:___libc16_aerun
else
        mov     ax, ss:___libc16_aerun
        test    ax, ax
        jz      noae
        call    ax
endif
noae:
ifdef FARDATA
        push    ss
        pop     ds
endif
        call    __libc16_tmpdone_
        ret
tmpexit endp

_TEXT   ends

        end
