; ****************************************************************************
; t_args - long argument lists, run as init with t_argc: lists of 2 bytes to ARGS_LONG, by SPAWN and by EXEC (the list
; moved up, down, or left where it is), each read whole by the program they're for, in memory of its own (its break past
; them), TASKREAD's copy cut to fit; one longer than ARGS_LONG, or than the program has room for, refused: E_TOOBIG,
; the caller going on.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "testlib.inc"

            HYX2_PROGRAM "t_args", main

.zeropage
p:          .res        2
n:          .res        2
left:       .res        1
len:        .res        1
code:       .res        1

.bss
msg:        .res        32
want:       .res        9
big:        .res        ARGS_LONG + 2

.include "../argsum.inc"

.code

; A list of total bytes whose first letter's mode, given to t_argc: what it says of it is so
.macro CASE     total, mode, text
            lda         #<(total)
            ldx         #>(total)
            ldy         #mode
            jsr         build
            jsr         run
            EXPECT_A    0, text
.endmacro

main:
            stz         T_FAILS
            CASE        3, 'e', "SPAWN: 3 bytes"
            CASE        175, 'e', "SPAWN: 175 bytes"
            CASE        176, 'e', "SPAWN: 176 bytes"
            CASE        177, 'e', "SPAWN: 177 bytes"
            CASE        255, 'e', "SPAWN: 255 bytes"
            CASE        256, 'e', "SPAWN: 256 bytes"
            CASE        257, 'e', "SPAWN: 257 bytes"
            CASE        1000, 'e', "SPAWN: 1000 bytes"
            CASE        4095, 'e', "SPAWN: 4095 bytes"
            CASE        4096, 'e', "SPAWN: 4096 bytes"
            CASE        176, 'x', "EXEC, the list where it is: 176 bytes"
            CASE        177, 'x', "EXEC, the list where it is: 177 bytes"
            CASE        600, 'x', "EXEC, the list where it is: 600 bytes"
            CASE        4096, 'x', "EXEC, the list where it is: 4096 bytes"
            CASE        300, 'u', "EXEC, the list moved down: 300 bytes"
            CASE        512, 'u', "EXEC, the list moved down: 512 bytes"
            CASE        3001, 'u', "EXEC, the list moved down: 3001 bytes"
            CASE        177, 'd', "EXEC, the list moved up: 177 bytes"
            CASE        512, 'd', "EXEC, the list moved up: 512 bytes"
            CASE        2817, 'd', "EXEC, the list moved up: 2817 bytes"
            CASE        4096, 'd', "EXEC, the list moved up: 4096 bytes"

; ---- Too long
            lda         #<(ARGS_LONG + 1)
            ldx         #>(ARGS_LONG + 1)
            ldy         #'e'
            jsr         build
            LDR         r0, s_child
            LDR         r1, big
            lda         #0
            jsr         SPAWN
            EXPECT_ERR  E_TOOBIG, "SPAWN: 4097 bytes, E_TOOBIG"
            LDR         r0, s_child
            LDR         r1, big
            jsr         EXEC
            EXPECT_ERR  E_TOOBIG, "EXEC: 4097 bytes, E_TOOBIG, and the caller goes on"
            lda         #<4000                              ; (t_args itself has some 4K over its RAM's start)
            ldx         #>4000
            ldy         #'e'
            jsr         build
            LDR         r0, s_full
            LDR         r1, big
            lda         #0
            jsr         SPAWN
            EXPECT_ERR  E_TOOBIG, "SPAWN of a program whose RAM is full: E_TOOBIG"
            LDR         r0, s_full
            LDR         r1, big
            jsr         EXEC
            EXPECT_ERR  E_TOOBIG, "EXEC of one: E_TOOBIG, and the caller goes on"
            LDR         r0, msg                             ; (No task left behind)
            lda         #$FF
            jsr         WAIT
            EXPECT_ERR  E_CHILD, "no child left"
            DONE        "t_args"

; big: a list of .A/.X bytes, its first letter .Y: words of 1 letter, 2 and so on to 40, over again, the last cut
build:
            sta         n
            stx         n + 1
            sty         big
            LDR         p, big + 1
            sec                                             ; (Less the first letter, the last word's 0 and the end's)
            lda         n
            sbc         #2
            sta         n
            bcs         :+
            dec         n + 1
:
            lda         n
            ora         n + 1
            bne         :+
            stz         big                                 ; (2 bytes: the smallest is "e", 0, 0, so 3)
            lda         #'e'
            sta         big
            stz         big + 1
            stz         big + 2
            rts
:
            lda         n                                   ; (Letters and 0s still to go, before the last 0)
            bne         :+
            dec         n + 1
:
            dec         n
            lda         #1
            sta         len
            sta         left
@byte:
            lda         n
            ora         n + 1
            beq         @end
            lda         left
            beq         @zero
            dec         left
            lda         n
            and         #$0F
            clc
            adc         #'A'
            bra         @put
@zero:
            lda         n                                   ; (No 0 as the last: a word must follow it)
            cmp         #1
            bne         :+
            lda         n + 1
            bne         :+
            lda         #'z'
            bra         @put
:
            inc         len
            lda         len
            cmp         #41
            bne         :+
            lda         #1
            sta         len
:
            sta         left
            lda         #0
@put:
            sta         (p)
            inc         p
            bne         :+
            inc         p + 1
:
            lda         n
            bne         :+
            dec         n + 1
:
            dec         n
            bra         @byte
@end:
            lda         #0
            sta         (p)
            ldy         #1
            sta         (p),Y
            rts

; t_argc given big, and waited for.  OUT: .A = 0 if its message is the list's length and sum, and its code 0; else its
; code, or $FF (the message isn't), or $E0 + SPAWN's error
run:
            LDR         asum_p, big
            jsr         argsum
            LDR         r0, s_child
            LDR         r1, big
            lda         #0
            jsr         SPAWN
            bcc         :+
            ora         #$E0
            rts
:
            pha
            LDR         r0, msg
            pla
            jsr         WAIT
            stx         code
            ldx         #0
            lda         asum_n + 1
            jsr         @same
            lda         asum_n
            jsr         @same
            lda         asum_a
            jsr         @same
            lda         asum_b
            jsr         @same
            lda         code
            rts

@same:                                                      ; msg's next two digits are .A's?  No: code $FF, if it was 0
            pha
            lsr
            lsr
            lsr
            lsr
            jsr         @digit
            pla
            and         #$0F
@digit:
            cmp         #10
            bcc         :+
            adc         #6
:
            adc         #'0'
            cmp         msg,X
            beq         :+
            lda         code
            bne         :+
            lda         #$FF
            sta         code
:
            inx
            rts

.rodata
s_child:    .byte       "#m/t_argc", 0
s_full:     .byte       "#m/t_argf", 0
