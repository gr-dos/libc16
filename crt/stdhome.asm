; stdhome - libc16
;
; Written from docs/spec/stdio.md ("freopen") and docs/ABI.md.
;
; int __libc16_stdhome(FILE *fp), __cdecl (symbol ___libc16_stdhome):
; 0, 1 or 2 if fp is stdin, stdout or stderr, the handle that stream
; belongs on, and -1 for any other stream. freopen uses it so that a
; standard stream goes back to its handle once that is free, even after
; it was reopened on another (#87 F3): the identity is the FILE object,
; not the handle it has now, and needs no storage in FILE.
;
; The three streams are weak externals (OMF WKEXT), so this member does
; not make the linker pull in a stream the program does not use: one not
; linked resolves to nostd, a byte of this member that no FILE can share
; an address with. The streams are in DGROUP in every model
; (crt/stdin.c, stdout.c, stderr.c); in the compact and large models a
; pointer whose segment is not DGROUP is none of them.

        .8086
        include model.inc

_TEXT   segment byte public 'CODE'
_TEXT   ends
_DATA   segment word public 'DATA'
_DATA   ends
DGROUP  group   _DATA

_DATA   segment
        public  ___libc16_nostd
___libc16_nostd db      0
_DATA   ends

        extern  ___libc16_stdin (___libc16_nostd) : byte
        extern  ___libc16_stdout (___libc16_nostd) : byte
        extern  ___libc16_stderr (___libc16_nostd) : byte

_TEXT   segment
        assume  cs:_TEXT

        public  ___libc16_stdhome
___libc16_stdhome proc CDIST
        push    bp
        mov     bp, sp
        mov     dx, [bp + ARG0]
        mov     ax, -1
ifdef FARDATA
        mov     cx, DGROUP
        cmp     cx, [bp + ARG0 + 2]
        jne     done
endif
        inc     ax                      ; 0
        cmp     dx, offset DGROUP:___libc16_stdin
        je      done
        inc     ax                      ; 1
        cmp     dx, offset DGROUP:___libc16_stdout
        je      done
        inc     ax                      ; 2
        cmp     dx, offset DGROUP:___libc16_stderr
        je      done
        mov     ax, -1
done:
        pop     bp
        ret
___libc16_stdhome endp

_TEXT   ends
        end
