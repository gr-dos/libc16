; clockini - libc16 (docs/spec/time.md, "clock"; docs/ABI.md, "Init table")
;
; clock's state, and an init-table entry that records the BIOS tick count
; before main. Only clock references the state, so only a program that
; calls clock links this member and runs the entry.
;
;   long          ___libc16_clock_start   the count at the start
;   unsigned long ___libc16_clock_last    the count clock last read
;   unsigned      ___libc16_clock_days    midnight wraps clock has seen
;
; The count is the two words at 0040:006Ch, read with interrupts off so
; that INT 08h cannot change it between them. INT 1Ah function 00h is not
; used: it clears the midnight flag DOS needs.

        .8086
        include model.inc

_TEXT   segment byte public 'CODE'
_TEXT   ends
LIBC16_INIT_BEGIN segment word public 'DATA'
LIBC16_INIT_BEGIN ends
LIBC16_INIT segment word public 'DATA'
LIBC16_INIT ends
LIBC16_INIT_END segment word public 'DATA'
LIBC16_INIT_END ends
_BSS    segment word public 'BSS'
_BSS    ends

DGROUP  group   LIBC16_INIT_BEGIN, LIBC16_INIT, LIBC16_INIT_END, _BSS

_BSS    segment
        public  ___libc16_clock_start, ___libc16_clock_last, ___libc16_clock_days
___libc16_clock_start   dd      ?
___libc16_clock_last    dd      ?
___libc16_clock_days    dw      ?
_BSS    ends

LIBC16_INIT segment
ifdef FARCODE
        dd      clockini
else
        dw      clockini
endif
LIBC16_INIT ends

_TEXT   segment
        assume  cs:_TEXT, ds:nothing, ss:DGROUP

; Called with SS = DGROUP; preserves SI, DI, BP and DS.
clockini proc   CDIST
        mov     ax, 40h
        mov     es, ax
        pushf
        cli
        mov     ax, es:[6Ch]
        mov     dx, es:[6Eh]
        popf
        mov     word ptr ss:___libc16_clock_start, ax
        mov     word ptr ss:___libc16_clock_start+2, dx
        mov     word ptr ss:___libc16_clock_last, ax
        mov     word ptr ss:___libc16_clock_last+2, dx
        mov     ss:___libc16_clock_days, 0
        ret
clockini endp

_TEXT   ends

        end
