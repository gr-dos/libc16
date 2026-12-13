; strcasec - libc16
;
; Written from docs/spec/string.md ("POSIX functions") and docs/ABI.md.
;
; int strcasecmp(const char *s1, const char *s2), __cdecl (symbol
; _strcasecmp): POSIX's name for stricmp, which compares the same way. A
; jump to _stricmp with the caller's arguments and return address
; untouched, so this member is the jump alone and stricmp's member does
; the work; a program that calls only stricmp links neither this member
; nor its bytes.

        .8086
        include model.inc

_TEXT   segment byte public 'CODE'
        assume  cs:_TEXT

        extrn   _stricmp:CDIST

        public  _strcasecmp
_strcasecmp proc CDIST
        jmp     _stricmp
_strcasecmp endp

_TEXT   ends
        end
