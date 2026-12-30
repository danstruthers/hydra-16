; ****************************************************************************
; sleep seconds - nothing for that many seconds (0.5, or .25: a part of one, to a hundredth; SLEEP, 100 seconds at a time at most); a note (Ctrl-C) ends it
; sooner.  Not a number: the usage said, and sleep ends ("usage").

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"

            HYX2_PROGRAM "sleep", main

STEP            = 100           ; Seconds a SLEEP at most (its ticks under 32768)

.bss
part:       .res        1                                   ; The hundredths

.code
main:
            jsr         tl_start
            stz         part
            ldy         #$FF                                ; Its point, if there's one: what's after it, two digits
:
            iny
            lda         (tl_arg),Y
            beq         @whole
            cmp         #'.'
            bne         :-
            lda         #0                                  ; (The seconds end here)
            sta         (tl_arg),Y
            phy
            iny
            jsr         digit
            bcs         @usage
            sta         part
            asl         a                                   ; (* 10)
            asl         a
            adc         part
            asl         a
            sta         part
            lda         (tl_arg),Y
            beq         @point
            jsr         digit
            bcs         @usage
            adc         part
            sta         part
:
            lda         (tl_arg),Y                          ; (Any more: digits, not used)
            beq         @point
            jsr         digit
            bcc         :-
@usage:
            jmp         tl_badusage

@point:
            ply
            bne         @whole
            stz         tl_num                              ; (None before it: 0)
            stz         tl_num + 1
            bra         @part
@whole:
            MOVR        r0, tl_arg
            jsr         tl_atoi
            bcs         @usage
@part:
            lda         part                                ; The part first: its ticks
            beq         @seconds
            jsr         ticks
            jsr         SLEEP
            bcs         @end
@seconds:
            lda         tl_num + 2                          ; (65535 at most)
            ora         tl_num + 3
            beq         @left
            lda         #$FF
            sta         tl_num
            sta         tl_num + 1
            stz         tl_num + 2
            stz         tl_num + 3
@left:
            lda         tl_num + 1                          ; The seconds left: tl_num (16 bits: 65535 at most)
            ora         tl_num + 2
            ora         tl_num + 3
            bne         @step
            lda         tl_num
            beq         @end
            cmp         #STEP
            bcc         @some
@step:
            lda         #STEP
@some:
            pha                                             ; Those seconds' ticks: .A * TICK_HZ
            sta         r0
            stz         r0 + 1
            stz         r1
            stz         r1 + 1
            ldx         #8                                  ; (r1 = r0 * TICK_HZ, shift and add)
            lda         #TICK_HZ
            sta         r2
@bit:
            lsr         r2
            bcc         :+
            clc
            lda         r1
            adc         r0
            sta         r1
            lda         r1 + 1
            adc         r0 + 1
            sta         r1 + 1
:
            asl         r0
            rol         r0 + 1
            dex
            bne         @bit
            lda         r1
            ldx         r1 + 1
            jsr         SLEEP
            pla
            bcs         @end                                ; (A note)
            eor         #$FF                                ; The seconds left: less those
            sec
            adc         tl_num
            sta         tl_num
            lda         tl_num + 1
            sbc         #0
            sta         tl_num + 1
            bra         @left

@end:
            jmp         tl_end

; .A = the digit at .Y of the argument, .Y past it.  OUT: C = 1: it isn't one
digit:
            lda         (tl_arg),Y
            iny
            sec
            sbc         #'0'
            cmp         #10
            rts

; .X.A = the ticks of .A hundredths of a second (TICK_HZ / 100 each)
ticks:
            ldx         #0
            ldy         #TICK_HZ / 100
            sta         part
            lda         #0
:
            clc
            adc         part
            bcc         :+
            inx
:
            dey
            bne         :--
            rts

.rodata
tl_name:    .byte       "sleep", 0
tl_flagset: .byte       0
tl_usage:   .byte       "sleep seconds", 0

.include "toollib.s"
