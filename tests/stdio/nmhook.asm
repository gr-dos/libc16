; A hook on INT 21h for tests/stdio/tmpfail: makes "get attributes"
; (function 4300h), which tmpnam and tmpfile use to find a free name, fail
; with a chosen DOS error, and can make "open" (function 3Dh) open the
; file NMHOOK.DAT whatever name it is given, so that every name tmpfile
; tries exists by the time it opens it.
;
;   void __cdecl nmhook_install(void);   hook INT 21h
;   void __cdecl nmhook_remove(void);    unhook it; call before exiting
;   void __cdecl nmhook_attr(unsigned err);
;       fail every 4300h with DOS error err from now on (0: let them
;       through), and count them from 0
;   void __cdecl nmhook_taken(unsigned n);
;       let the next n 4300h calls succeed (the name taken: an archive
;       file), whatever nmhook_attr chose, which applies after them;
;       0FFFFh takes more than TMP_MAX names, so every name is taken
;   unsigned __cdecl nmhook_count(void);
;       the 4300h calls since nmhook_attr
;   void __cdecl nmhook_open(int on);
;       nonzero: every 3Dh opens NMHOOK.DAT; 0: let them through
;
; The state is in the code segment, so the handler needs only CS.

        .8086
        include model.inc

_TEXT   segment word public 'CODE'
        assume  cs:_TEXT

old21   dd      0
attr    dw      0
count   dw      0
taken   dw      0
redir   db      0
target  db      'NMHOOK.DAT', 0

handler:
        cmp     ax, 4300h
        je      getattr
        cmp     ah, 3Dh
        jne     chain
        cmp     cs:redir, 0
        jne     reopen
chain:
        jmp     dword ptr cs:old21
getattr:
        inc     cs:count
        cmp     cs:taken, 0
        jne     istaken
        cmp     cs:attr, 0
        je      chain
        mov     ax, cs:attr
        push    bp
        mov     bp, sp
        or      word ptr [bp + 6], 1    ; CF set in the flags IRET restores
        pop     bp
        iret
istaken:
        dec     cs:taken
        mov     cx, 20h                 ; an archive file
        push    bp
        mov     bp, sp
        and     word ptr [bp + 6], 0FFFEh       ; CF clear
        pop     bp
        iret
reopen:
        push    ds
        push    dx
        push    cs
        pop     ds
        mov     dx, offset target
        pushf
        call    dword ptr cs:old21
        pop     dx
        pop     ds
        retf    2                       ; with the flags DOS returned

        public  _nmhook_install
_nmhook_install proc CDIST
        push    es
        push    bx
        mov     ax, 3521h
        int     21h
        mov     word ptr cs:old21, bx
        mov     word ptr cs:old21 + 2, es
        push    ds
        push    cs
        pop     ds
        mov     dx, offset handler
        mov     ax, 2521h
        int     21h
        pop     ds
        pop     bx
        pop     es
        ret
_nmhook_install endp

        public  _nmhook_remove
_nmhook_remove proc CDIST
        push    ds
        lds     dx, cs:old21
        mov     ax, 2521h
        int     21h
        pop     ds
        ret
_nmhook_remove endp

        public  _nmhook_attr
_nmhook_attr proc CDIST
        push    bp
        mov     bp, sp
        mov     ax, [bp + ARG0]
        mov     cs:attr, ax
        mov     cs:count, 0
        pop     bp
        ret
_nmhook_attr endp

        public  _nmhook_taken
_nmhook_taken proc CDIST
        push    bp
        mov     bp, sp
        mov     ax, [bp + ARG0]
        mov     cs:taken, ax
        pop     bp
        ret
_nmhook_taken endp

        public  _nmhook_count
_nmhook_count proc CDIST
        mov     ax, cs:count
        ret
_nmhook_count endp

        public  _nmhook_open
_nmhook_open proc CDIST
        push    bp
        mov     bp, sp
        mov     ax, [bp + ARG0]
        mov     cs:redir, al
        pop     bp
        ret
_nmhook_open endp

_TEXT   ends
        end
