; ****************************************************************************
; ungetc.s - int __fastcall__ ungetc (int c, FILE* f): c put back, the next one read (one at a time; the end's flag
; cleared).  (It takes the place of cc65's, which took a FILE* of 0 for a file: hyfflags.s.)

            .export     _ungetc
            .import     __hy_fflags, popax, ___directerrno
            .importzp   ptr1

            .include    "_file.inc"
            .include    "stdio.inc"
            .include    "errno.inc"

            .code

_ungetc:
            jsr         __hy_fflags                         ; (f in ptr1, if it's open)
            pha
            jsr         popax                               ; (ptr1 is kept)
            ply
            beq         @invalid
            cpx         #0                                  ; (EOF can't be)
            bne         @invalid
            pha
            tya
            and         #<~_FEOF
            ora         #_FPUSHBACK
            ldy         #_FILE::f_flags
            sta         (ptr1),Y
            .assert     _FILE::f_pushback = _FILE::f_flags + 1, error, "ungetc.s: f_pushback after f_flags"
            iny
            pla
            sta         (ptr1),Y
            rts                                             ; (.X = 0)

@invalid:
            lda         #<EINVAL                            ; errno; -1 (EOF)
            jmp         ___directerrno
