; down.s - count down to 0 from the number in X (the low byte) and Y (the high
; byte): as many steps as counting up to it.  as -b down.s makes down
down:   cpx #0          ; Is the low byte 0?
        bne low
        cpy #0          ; ... and the high byte too? Then the count is done
        beq done
        dey             ; The low byte is about to go round from 0 to $FF: take 1 from the high byte
low:    dex
        bra down
done:   rts
