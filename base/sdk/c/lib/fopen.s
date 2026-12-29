; ****************************************************************************
; fopen.s - FILE* __fastcall__ fopen (const char* name, const char* mode).  cc65's, but for one thing: with no FILE free
; (FOPEN_MAX) it takes its two arguments off the C stack, where cc65's leaves them, so its caller's own variables were
; other bytes from then on.  (It takes the place of cc65's.)

            .export     _fopen
            .import     __fopen, __fdesc, pushax, incsp4

            .include    "errno.inc"

            .code

_fopen:
            jsr         pushax                              ; (The name and the mode on the C stack, for _fopen)
            jsr         __fdesc                             ; A free FILE (.A/.X; 0: none)
            cpx         #0
            bne         @open
            cmp         #0
            bne         @open
            lda         #EMFILE
            jsr         ___seterrno                         ; (.A = 0)
            tax
            jmp         incsp4

@open:
            jmp         __fopen
