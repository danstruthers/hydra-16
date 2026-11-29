; count.s - count to 10,000 in X (the low byte) and Y (the high byte).
; as -b count.s makes count: the routine's bytes alone, for HyForth to load
count:  ldx #0
        ldy #0
again:  inx             ; Add 1 to the low byte ...
        bne skip
        iny             ; ... and when it goes round to 0, to the high byte
skip:   cpx #$10        ; 10,000 is $2710: stop when X is $10 and Y is $27
        bne again
        cpy #$27
        bne again
        rts
