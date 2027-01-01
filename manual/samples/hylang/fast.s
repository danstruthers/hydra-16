; fast.s - count to 10,000 in machine code, ten times, and send the answer back
.include "hydra.inc"
.include "hyx2.inc"

        HYX2_PROGRAM "fast", main

LAPS = 10

.code
main:   lda #LAPS
        sta laps
lap:    jsr count       ; Count to 10,000 ...
        dec laps
        bne lap         ; ... again, until there are no laps left
        phy             ; Put Y aside, because PUTC can change it
        txa
        jsr PUTC        ; Send the low byte of the answer ...
        pla
        jsr PUTC        ; ... and then the high byte
        rts

count:  ldx #0          ; X and Y together: a 16-bit count
        ldy #0
again:  inx             ; Add 1 to the low byte ...
        bne skip
        iny             ; ... and when it goes round to 0, to the high byte
skip:   cpx #$10        ; 10,000 is $2710: stop when X is $10 and Y is $27
        bne again
        cpy #$27
        bne again
        rts

.bss
laps:   .res 1          ; How many laps are left
