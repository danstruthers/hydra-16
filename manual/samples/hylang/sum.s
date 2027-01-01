; sum.s - add up the numbers 1 to X in A. X comes in as a byte, and A goes back
.include "hydra.inc"
.include "hyx2.inc"

        HYX2_PROGRAM "sum", main

.code
main:   jsr GETC        ; X, from the program that ran this one
        tax
        jsr sum
        jsr PUTC        ; The answer
        rts

sum:    stx n           ; The count, kept in n
        lda #0
again:  clc
        adc n           ; Add the count to A ...
        bcs over        ; ... and stop, with C set, if A went past 255
        dec n           ; One less
        bne again
over:   rts

.bss
n:      .res 1
