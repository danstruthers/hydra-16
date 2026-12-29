; argsum.inc - t_args's and t_argc's: an argument list's length and sum
; The list at asum_p (moved): asum_n its bytes, with the empty one's 0; asum_a, asum_b a sum of them all but the first,
; which tells their order too
.zeropage
asum_p:     .res        2
asum_n:     .res        2
asum_a:     .res        1
asum_b:     .res        1
asum_z:     .res        1                                   ; (<> 0: the last byte was a 0)

.code
argsum:
            stz         asum_n
            stz         asum_n + 1
            stz         asum_a
            stz         asum_b
            stz         asum_z
@byte:
            lda         asum_n
            ora         asum_n + 1
            beq         @count                              ; (The first: t_argc's to change)
            clc
            lda         (asum_p)
            adc         asum_a
            sta         asum_a
            clc
            adc         asum_b
            sta         asum_b
@count:
            inc         asum_n
            bne         :+
            inc         asum_n + 1
:
            lda         (asum_p)
            inc         asum_p
            bne         :+
            inc         asum_p + 1
:
            cmp         #0
            bne         @char
            lda         asum_z                              ; (Two 0s: the end)
            bne         @done
            inc         asum_z
            bra         @byte
@char:
            stz         asum_z
            bra         @byte
@done:
            rts
