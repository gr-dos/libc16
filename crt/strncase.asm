; strncase - libc16
;
; Written from docs/spec/string.md ("POSIX functions") and docs/ABI.md.
;
; int strncasecmp(const char *s1, const char *s2, size_t n), __cdecl
; (symbol _strncasecmp): POSIX's name for strnicmp, which compares the
; same way. A jump to _strnicmp with the caller's arguments and return
; address untouched, so this member is the jump alone and strnicmp's
; member does the work; a program that calls only strnicmp links neither
; this member nor its bytes.

        .8086
        include model.inc

_TEXT   segment byte public 'CODE'
        assume  cs:_TEXT

        extrn   _strnicmp:CDIST

        public  _strncasecmp
_strncasecmp proc CDIST
        jmp     _strnicmp
_strncasecmp endp

_TEXT   ends
        end
