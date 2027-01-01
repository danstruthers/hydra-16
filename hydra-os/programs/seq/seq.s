; ****************************************************************************
; seq [-w] [first [step]] last - the whole numbers from first (1) to last, step (1) apart, a line each: for(i in
; `{seq 10}) ...  A step below 0 counts down.  -w: each as wide as the widest, with 0s before it.  They're of 32 bits,
; with a sign; none if last is behind first.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"

            HYX2_PROGRAM "seq", main

F_W             = $01           ; -w

.bss
n:          .res        4                                   ; The number: first ...
step:       .res        4                                   ;   what's added to it ...
last:       .res        4                                   ;   and the end
width:      .res        1                                   ; -w's (0: none)
neg:        .res        1                                   ; (number, show: <> 0: below 0)

.code
main:
            jsr         begin
            jsr         tl_count
            cmp         #0
            beq         @bad
            cmp         #4
            bcc         :+
@bad:
            jmp         tl_badusage

:
            pha
            ldx         #n - n                              ; first, and step: 1 unless they're given
            jsr         one
            ldx         #step - n
            jsr         one
            pla
            cmp         #1
            beq         @last
            pha
            ldx         #n - n
            jsr         number
            pla
            cmp         #2
            beq         @last
            ldx         #step - n
            jsr         number
@last:
            ldx         #last - n
            jsr         number
            lda         step
            ora         step + 1
            ora         step + 2
            ora         step + 3
            beq         @bad                                ; (By 0: no end to it)
            stz         width
            lda         tl_flags
            and         #F_W
            beq         @loop
            ldx         #n - n                              ; -w: the wider of first and last
            jsr         wide
            sta         width
            ldx         #last - n
            jsr         wide
            cmp         width
            bcc         @loop
            sta         width
@loop:
            ldx         #last - n                           ; Past the end (last - n, or n - last counting down,
            ldy         #n - n                              ;   below 0)?
            bit         step + 3
            bpl         :+
            ldx         #n - n
            ldy         #last - n
:
            jsr         below
            bcs         @done
            jsr         show
            clc                                             ; The next (past 2^31: no more)
            lda         n
            adc         step
            sta         n
            lda         n + 1
            adc         step + 1
            sta         n + 1
            lda         n + 2
            adc         step + 2
            sta         n + 2
            lda         n + 3
            adc         step + 3
            sta         n + 3
            bvc         @loop
@done:
            jmp         tl_end

; The options, but for a number below 0: tl_start's, and tl_arg at the first number
begin:
            TL_OPEN
            MOVR        tl_arg, r0                          ; (-5: a number, not options)
            stz         tl_flags
            stz         tl_code
            stz         tl_olen
            jsr         isnum
            bcs         :+
            rts

:
            MOVR        r0, tl_arg
            jmp         tl_start

; C = 0 if the argument is a number's start: a digit, or - and one
isnum:
            lda         (tl_arg)
            cmp         #'-'
            bne         :+
            ldy         #1
            lda         (tl_arg),Y
:
            sec
            sbc         #'0'
            cmp         #10
            rts

; n + .X = 1
one:
            lda         #1
            sta         n,X
            stz         n + 1,X
            stz         n + 2,X
            stz         n + 3,X
            rts

; n + .X = the argument, a number with a sign or without; and on to the next.  Not one: the usage, and the end
number:
            stz         neg
            MOVR        r0, tl_arg
            lda         (r0)
            cmp         #'-'
            bne         :+
            sta         neg
            inc         r0
            bne         :+
            inc         r0 + 1
:
            phx
            jsr         tl_atoi
            bcs         @bad
            lda         tl_num + 3
            bmi         @bad                                ; (Past 2^31 - 1)
            lda         neg
            beq         :+
            jsr         negate
:
            plx
            ldy         #0
:
            lda         tl_num,Y
            sta         n,X
            inx
            iny
            cpy         #4
            bne         :-
            jmp         tl_next

@bad:
            jmp         tl_badusage

; tl_num = -tl_num
negate:
            ldx         #0
            ldy         #4
            sec
:
            lda         #0
            sbc         tl_num,X
            sta         tl_num,X
            inx
            dey
            bne         :-
            rts

; C = 1 if the number n + .X is below the one n + .Y
below:
            lda         n,X
            cmp         n,Y
            lda         n + 1,X
            sbc         n + 1,Y
            lda         n + 2,X
            sbc         n + 2,Y
            lda         n + 3,X
            sbc         n + 3,Y
            bvc         :+
            eor         #$80
:
            asl         a                                   ; (Its sign: C)
            rts

; tl_num = the number n + .X without its sign: neg <> 0 if it had one
load:
            ldy         #0
:
            lda         n,X
            sta         tl_num,Y
            inx
            iny
            cpy         #4
            bne         :-
            stz         neg
            lda         tl_num + 3
            bpl         :+
            inc         neg
            jsr         negate
:
            rts

; .A = the characters of the number n + .X, its sign too
wide:
            jsr         load
digits:
            ldx         #9                                  ; (The powers of 10, 1 first: how many are no more)
            ldy         #1
:
            dex
            bmi         :+
            lda         tl_num
            cmp         tl_p10_0,X
            lda         tl_num + 1
            sbc         tl_p10_1,X
            lda         tl_num + 2
            sbc         tl_p10_2,X
            lda         tl_num + 3
            sbc         tl_p10_3,X
            bcc         :+
            iny
            bra         :-
:
            tya
            clc
            adc         neg
            rts

; n's line
show:
            ldx         #n - n
            jsr         load
            lda         neg
            beq         :+
            lda         #'-'
            jsr         tl_putc
:
            lda         width
            beq         @num
            jsr         digits                              ; -w: 0s for what it's short of the width
            sta         tl_t
@zero:
            lda         tl_t
            cmp         width
            bcs         @num
            inc         tl_t
            lda         #'0'
            jsr         tl_putc
            bra         @zero

@num:
            lda         #1
            jsr         tl_dec
            jmp         tl_nl

.rodata
tl_name:    .byte       "seq", 0
tl_flagset: .byte       "w", 0
tl_usage:   .byte       "seq [-w] [first [step]] last", 0

.include "toollib.s"
