; ****************************************************************************
; head [-N | -n N] [file ...] - each file's first N lines (10; none: fd 0's).  A file that can't be read is said ("head:
; name: why"), and head ends with code 1.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"

            HYX2_PROGRAM "head", main

.bss
left:       .res        2                                   ; The lines (nl_lines) still to show of a file

.include "../../lib/nlines.s"

.code
main:
            jsr         nl_args
            LDR         tl_ivec, file
            jsr         tl_eachin
            jmp         tl_end

; The input's first lines
file:
            MOVR        left, nl_lines
@line:
            lda         left
            ora         left + 1
            beq         @done
@byte:
            jsr         tl_getc
            bcs         @done
            jsr         tl_putc
            cmp         #LF
            bne         @byte
            lda         left
            bne         :+
            dec         left + 1
:
            dec         left
            bra         @line

@done:
            rts

.rodata
tl_name:    .byte       "head", 0
tl_flagset: .byte       0
tl_usage:   .byte       "head [-N | -n N] [file ...]", 0

.include "toollib.s"
