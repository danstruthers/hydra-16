; lower - its input, in small letters: a filter, by the system calls alone
.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"

            HYX2_PROGRAM "lower", main

.zeropage
count:      .res 2              ; The bytes in buf

.bss
buf:        .res 256            ; A piece of the input

.code
main:
@read:      LDR r0, buf         ; 256 bytes of fd 0 at most
            LDR r1, 256
            lda #0
            jsr READ
            bcs @fail
            sta count           ; The count read: .A (low), .X (high)
            stx count + 1
            ora count + 1
            beq @done           ; (0: the input's end)
            ldy #0              ; Each byte: A to Z made a to z
@byte:      lda buf,y
            cmp #'A'
            bcc @next
            cmp #'Z' + 1
            bcs @next
            ora #$20
            sta buf,y
@next:      iny
            cpy count           ; (A count is 256 at most: 0 here is 256)
            bne @byte
            LDR r0, buf         ; The piece, to fd 1
            lda count
            sta r1
            lda count + 1
            sta r1 + 1
            lda #1
            jsr WRITE
            bcs @fail
            bra @read
@done:      rts
@fail:      lda #1              ; The end, with code 1
            stz r0
            stz r0 + 1
            jmp EXITS
