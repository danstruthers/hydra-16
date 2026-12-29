; ****************************************************************************
; hyfflags.s - unsigned char __fastcall__ _hy_fflags (FILE* f): an open FILE's flags; 0 if it's closed, or if f is 0,
; as fopen gives for a file it can't open.  stdio asks here (hyfile.h), so that a program that goes on with that 0 gets
; an error from each call: at address 1, where the flags of a FILE at 0 would be, is $01, the task's paged ROM bank,
; whose number can look like an open file's flags, and which a flag written there would change.

            .export     __hy_fflags
            .importzp   ptr1

            .include    "_file.inc"

            .code

__hy_fflags:
            cpx         #0                                  ; (No FILE is in page 0)
            beq         @none
            sta         ptr1
            stx         ptr1 + 1
            ldx         #0
            ldy         #_FILE::f_flags
            lda         (ptr1),Y
            bit         #_FOPEN
            bne         @done
@none:
            txa
@done:
            rts
