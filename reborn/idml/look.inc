; ****************************************************************************
; look.inc - an element's look, and colours: by the looks there are (looks.inc).
;   looks_of            .A = an element's tag (TAG_NAME: rd_name, rd_nlen its name, in small letters), .X = what's so (LS_*).
;                       OUT: lk_set, a bit for each property it has (LP_*: bit 0 of the first byte is LP_TEXT), and their
;                       values, lk_v + LV_*
;   looks_colour        .A/.X = a colour, as in a value.  OUT: .A = LC_NONE (the reader's own), LC_NUMBER (lc_rgb: 0-255) or
;                       LC_RGB (lc_rgb, 3 bytes).  By the palette there is now
;   looks_near          .A = LC_* and lc_rgb, .X = 16 or 0 (256): OUT: C = 0: .A = the terminal's nearest; C = 1: LC_NONE
; Keep $00 as it was: looks_of, looks_colour.

.pushseg
.code
; ---- An element's look
looks_of:
            stx         lk_so
            ldx         $00
            stx         lk_was
            ldx         lk_bank
            stx         $00
            stz         lk_set
            stz         lk_set + 1
            tax
            ldy         #0
            cpx         #TAG_NAME
            bne         :+
            jsr         lk_known                            ; (A string there is, or it has none)
            bcs         @done
:
            jsr         lk_find
            bcs         @done
            jsr         lk_take
            lda         lk_so
            beq         @done
            MOVR        lk_s, lk_p
            ldy         #LR_WHENS + 1
            lda         (lk_s),y
            beq         @done
            lda         #1
@state:
            sta         lk_when
            bit         lk_so
            beq         :+
            jsr         lk_when_find
            bcs         :+
            jsr         lk_lay
:
            lda         lk_when
            asl
            cmp         #1 << LS_COUNT
            bne         @state
@done:
            lda         lk_was
            sta         $00
            rts

; The properties the record at lk_p has, over lk_v's
lk_lay:
            ldx         #0
            ldy         #LR_SET
            lda         (lk_p),y
            tsb         lk_set
            sta         lk_c
            iny
            lda         (lk_p),y
            tsb         lk_set + 1
            sta         lk_c + 1
@property:
            lsr         lk_c + 1
            ror         lk_c
            bcc         @no
            phx
            lda         lk_places + 1,x
            sta         lk_t
            lda         lk_places,x
            tax
            clc
            adc         #LR_SET + 2
            tay
:
            lda         (lk_p),y
            sta         lk_v,x
            iny
            inx
            cpx         lk_t
            bne         :-
            plx
@no:
            inx
            lda         lk_c
            ora         lk_c + 1
            bne         @property
            rts

; ---- Colours
looks_colour:
            ldy         $00
            sty         lk_was
            ldy         lk_bank
            sty         $00
            ldy         #8                                  ; (The names it goes through, at most, itself one)
            sty         lk_turns
@turn:
            cpx         #>CO_DEFAULT
            bcc         @number
            cpx         #$80
            bcc         @none
            sta         lk_q
            stx         lk_q + 1
            ldy         #1
            lda         (lk_q),y
            cmp         #'#'
            beq         @rgb
            ldx         lk_q
            ldy         lk_q + 1
            jsr         lk_ink
            bcs         @none
            dec         lk_turns
            beq         @none
            ldy         #LR_COLOUR + 1
            lda         (lk_p),y
            tax
            dey
            lda         (lk_p),y
            bra         @turn
@number:
            sta         lc_rgb
            lda         #LC_NUMBER
            bra         @done
@rgb:
            ldx         #0
            iny
@two:
            lda         (lk_q),y
            iny
            jsr         lk_hexit
            asl
            asl
            asl
            asl
            sta         lc_rgb,x
            lda         (lk_q),y
            iny
            jsr         lk_hexit
            ora         lc_rgb,x
            sta         lc_rgb,x
            inx
            cpx         #3
            bne         @two
            lda         #LC_RGB
            bra         @done
@none:
            lda         #LC_NONE
@done:
            ldx         lk_was
            stx         $00
            rts

.segment "RODATA"
; The first 16's red, green and blue; the cube's steps; and squares
lc_16:      .byte       0, 0, 0, 205, 0, 0, 0, 205, 0, 205, 205, 0, 0, 0, 238, 205, 0, 205, 0, 205, 205, 229, 229, 229
            .byte       127, 127, 127, 255, 0, 0, 0, 255, 0, 255, 255, 0, 92, 92, 255, 255, 0, 255, 0, 255, 255, 255, 255, 255
lc_steps:   .byte       0, 95, 135, 175, 215, 255
lc_half:    .byte       48, 116, 156, 196, 236              ; (From where the next is nearer)
lc_sql:
.repeat 256, i
            .byte       <(i * i)
.endrepeat
lc_sqh:
.repeat 256, i
            .byte       >(i * i)
.endrepeat

.code
looks_near:
            cmp         #LC_NUMBER
            bcc         @none
            bne         @rgb
            lda         lc_rgb
            cpx         #0                                  ; (Of 256, or one of the 16: itself)
            bne         * + 5
            jmp         @itself
            cmp         #16
            bcs         * + 5
            jmp         @itself
            pha
            jsr         lc_parts
            pla
@rgb:
            lda         #$FF
            sta         lc_best + 2
            cpx         #0
            beq         @256
            stz         lc_n
            ldx         #0
@one:
            ldy         #0
:
            lda         lc_16,x
            sta         lc_to,y
            inx
            iny
            cpy         #3
            bne         :-
            phx
            jsr         lc_try
            plx
            inc         lc_n
            cpx         #48
            bne         @one
            bra         @at
@none:
            sec
            rts
@256:                                                       ; Its cube's each part by itself ...
            lda         #0
            sta         lc_n
            tax
@part:
            ldy         #0
:
            lda         lc_rgb,x
            cmp         lc_half,y
            bcc         :+
            iny
            cpy         #5
            bne         :-
:
            lda         lc_steps,y
            sta         lc_to,x
            lda         lc_n                                ; (Times 6, and it)
            asl
            adc         lc_n
            asl
            sta         lc_n
            tya
            adc         lc_n
            sta         lc_n
            inx
            cpx         #3
            bne         @part
            adc         #15                                 ; (C = 1)
            sta         lc_n
            jsr         lc_try
            lda         #232                                ; ... or a grey
            sta         lc_n
            lda         #8
@grey:
            sta         lc_to
            sta         lc_to + 1
            sta         lc_to + 2
            jsr         lc_try
            inc         lc_n
            beq         @at
            clc
            lda         lc_to
            adc         #10
            bcc         @grey
@at:
            lda         lc_at
@itself:
            clc
            rts

; lc_n's, of lc_to's parts: the nearest so far?
lc_try:
            stz         lc_sum
            stz         lc_sum + 1
            stz         lc_sum + 2
            ldx         #2
@part:
            sec
            lda         lc_rgb,x
            sbc         lc_to,x
            bcs         :+
            eor         #$FF
            inc
:
            tay
            clc
            lda         lc_sql,y
            adc         lc_sum
            sta         lc_sum
            lda         lc_sqh,y
            adc         lc_sum + 1
            sta         lc_sum + 1
            bcc         :+
            inc         lc_sum + 2
:
            dex
            bpl         @part
            lda         lc_sum
            cmp         lc_best
            lda         lc_sum + 1
            sbc         lc_best + 1
            lda         lc_sum + 2
            sbc         lc_best + 2
            bcs         @rts
            ldx         #2
:
            lda         lc_sum,x
            sta         lc_best,x
            dex
            bpl         :-
            lda         lc_n
            sta         lc_at
@rts:
            rts

; The parts of the terminal's .A, 16 to 255, into lc_rgb.  Keeps .X
lc_parts:
            phx
            sec
            sbc         #232
            bcs         @grey
            adc         #216                                ; (Less 16)
            ldx         #2
@digit:
            ldy         #0                                  ; (By 6)
            sec
:
            sbc         #6
            bcc         :+
            iny
            bra         :-
:
            adc         #6
            phy
            tay
            lda         lc_steps,y
            sta         lc_rgb,x
            pla
            dex
            bpl         @digit
            plx
            rts
@grey:
            sta         lc_rgb                              ; (8, and 10 for each)
            asl
            asl
            adc         lc_rgb
            asl
            adc         #8
            sta         lc_rgb
            sta         lc_rgb + 1
            sta         lc_rgb + 2
            plx
            rts
.popseg
