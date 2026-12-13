; Linked with tests/sret/sret.c (docs/ABI.md, "Structure return values").
;
; struct sN __cdecl asm_mkN(int k), N = 1, 2, 3, 4, 8: a callee as wcc
; compiles one: fills a static object in DGROUP with the bytes k, k + 1,
; ..., and returns its offset in AX; it changes DX and ES, and DS too
; with far data, where a __cdecl callee may.
;
; int __cdecl asm_get(int n, int k): a caller as wcc compiles one: calls
; c_mkN(k) for N = n, and checks the N bytes at DGROUP:AX (SS:AX) are k,
; k + 1, .... Returns 0 if so, the number of the first wrong byte (from
; 1) if not, and -1 for another n.

        .8086
        include model.inc

_TEXT   segment byte public 'CODE'
_TEXT   ends
_BSS    segment word public 'BSS'
abuf    db      8 dup (?)
_BSS    ends

DGROUP  group   _BSS

        extrn   _c_mk1:CDIST
        extrn   _c_mk2:CDIST
        extrn   _c_mk3:CDIST
        extrn   _c_mk4:CDIST
        extrn   _c_mk8:CDIST

_TEXT   segment
        assume  cs:_TEXT, ds:nothing, ss:DGROUP

MK      macro   n
        local   fill
        public  _asm_mk&n
_asm_mk&n proc  CDIST
        push    bp
        mov     bp, sp
        mov     ax, [bp + ARG0]
        mov     cx, n
        mov     bx, offset DGROUP:abuf
fill:   mov     ss:[bx], al
        inc     al
        inc     bx
        loop    fill
        mov     dx, -1
        xor     bx, bx
        mov     es, bx
ifdef FARDATA
        mov     ds, bx
endif
        pop     bp
        mov     ax, offset DGROUP:abuf
        ret
_asm_mk&n endp
        endm

        MK      1
        MK      2
        MK      3
        MK      4
        MK      8

        public  _asm_get
_asm_get proc   CDIST
        push    bp
        mov     bp, sp
        push    ds
        push    ss
        pop     ds                      ; DGROUP, as for any __cdecl call
        push    word ptr [bp + ARG0 + 2]        ; k
        mov     ax, [bp + ARG0]
        cmp     ax, 1
        je      c1
        cmp     ax, 2
        je      c2
        cmp     ax, 3
        je      c3
        cmp     ax, 4
        je      c4
        cmp     ax, 8
        je      c8
        add     sp, 2
        mov     ax, -1
        jmp     short done
c1:     call    _c_mk1
        jmp     short called
c2:     call    _c_mk2
        jmp     short called
c3:     call    _c_mk3
        jmp     short called
c4:     call    _c_mk4
        jmp     short called
c8:     call    _c_mk8
called: add     sp, 2
        mov     bx, ax
        mov     cx, [bp + ARG0]
        mov     dx, [bp + ARG0 + 2]
        xor     ax, ax
check:  inc     ax
        cmp     ss:[bx], dl
        jne     done
        inc     bx
        inc     dl
        loop    check
        xor     ax, ax
done:   pop     ds
        pop     bp
        ret
_asm_get endp

_TEXT   ends

        end
