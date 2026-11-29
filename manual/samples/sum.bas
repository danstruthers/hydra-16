' sum.bas - add up the numbers 1 to X in A
N = 0
ASM
sum:    stx n + 1       ; The count, kept in N's low byte
        lda #0
again:  clc
        adc n + 1       ; Add the count to A ...
        bcs over        ; ... and stop, with C set, if A went past 255
        dec n + 1       ; One less
        bne again
over:   rts
END ASM
FOR X = 20 TO 24
  CALL ASM sum, 0, X
  RREG A, R, Y, P
  PRINT X; A; X * (X + 1) / 2; P AND 1
NEXT
