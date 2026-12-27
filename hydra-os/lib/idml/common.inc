; ****************************************************************************
; common.inc - the routines both IDML libraries have, each its own copy: small letters, the names' numbers, the walk through a
; document's tokens, and the looks' records and strings found.

.pushseg
.code
; A RAM bank of the task's, not the bank 0, which is "none yet" where this one's kept: .A, C = 0; or C = 1, .A = E_NOMEM
ib_onebank:
            lda         #1
            jsr         BANKS_ALLOC
            bcs         @rts
            cmp         #0
            bne         @have
            lda         #1                                  ; (Another, and that given back)
            jsr         BANKS_ALLOC
            php
            pha
            lda         #0
            ldx         #1
            jsr         BANKS_FREE
            pla
            plp
            rts
@have:
            clc
@rts:
            rts

; .A's small letter
rd_lower:
            cmp         #'A'
            bcc         :+
            cmp         #'Z' + 1
            bcs         :+
            ora         #$20
:
            rts

; rd_name's number, rd_tag, and what it is, rd_flags
rd_findtag:
            LDR         rd_t, rd_tags
            ldx         #1
@tag:
            lda         (rd_t)
            bmi         @other
            sta         rd_flags
            ldy         #1
:
            lda         (rd_t),y
            cmp         rd_name - 1,y
            bne         @no
            iny
            cmp         #0
            bne         :-
            stx         rd_tag
            rts
@no:
            lda         (rd_t),y                            ; (To its end, and past it)
            beq         :+
            iny
            bra         @no
:
            iny
            tya
            clc
            adc         rd_t
            sta         rd_t
            bcc         :+
            inc         rd_t + 1
:
            inx
            bra         @tag
@other:
            stz         rd_flags
            lda         #TAG_NAME
            sta         rd_tag
            rts

.segment "RODATA"
; Each property's: its value's place, its length, and what makes it, into lk_t (C = 1: it isn't one)
lk_places:  .byte       LV_TEXT, LV_INK, LV_PAPER, LV_KIND, LV_SPACE, LV_PAD, LV_EDGE, LV_RULE, LV_WIDTH, LV_ALIGN, LV_LINES, LV_MARKS
            .byte       LV_FLOW, LV_SHARE, LV_COLUMNS, LV_GAP, LV_COUNT

.code

; ---- The walk
; To the document's start; to a place, .A the bank's index, .X/.Y the address
lw_begin:
            lda         #0
            tax
            ldy         #$80
lw_go:
            sta         lw_bank
            stx         lw_p
            sty         lw_p + 1
            tax
            lda         id_bank,x
            sta         lw_real
            rts

; The next byte, .A.  Keeps .X, .Y
lw_get:
            lda         lw_real
            sta         $00
            lda         (lw_p)
            inc         lw_p
            bne         :+
            inc         lw_p + 1
            pha
            lda         lw_p + 1
            cmp         #$A0
            beq         @bank
            pla
:
            rts
@bank:
            lda         lw_rom
            bne         :+
            phx
            phy
            ldy         #$80
            ldx         #0
            lda         lw_bank
            inc
            jsr         lw_go
            ply
            plx
:
            pla
            rts

; The next token that isn't text: .A (Z = 1: T_DONE); a T_OPEN's lw_tag and lw_end
lw_token:
            lda         lw_real
            sta         $00
@text:
            lda         (lw_p)                              ; (Text, passed over quickly)
            cmp         #8
            bcc         @token
            inc         lw_p
            bne         @text
            dec         lw_p
            jsr         lw_get
            bra         lw_token
@token:
            jsr         lw_get
            cmp         #T_LIT
            beq         @lit
            cmp         #T_BANK
            beq         @next
            cmp         #T_OPEN
            bne         @done
            jsr         lw_get
            sta         lw_tag
            ldx         #0
:
            jsr         lw_get
            sta         lw_end,x
            inx
            cpx         #3
            bne         :-
            lda         #T_OPEN
@done:
            cmp         #0
            rts
@lit:
            jsr         lw_get
            bra         lw_token
@next:
            lda         lw_p                                ; (The bank's last byte: it's gone on already)
            bne         :+
            lda         lw_p + 1
            cmp         #$80
            beq         lw_token
:
            lda         lw_bank
            inc
            ldx         #0
            ldy         #$80
            jsr         lw_go
            bra         lw_token

; ---- The looks' records, at lk_p
; The look of the name .X/.Y: C = 0; or C = 1
lk_find:
            tya
            bne         @other
            txa
            asl
            tax
            lda         LK_TAGS,x
            sta         lk_p
            lda         LK_TAGS + 1,x
            sta         lk_p + 1
            cmp         #1                                  ; (C = 0: none; the other way about)
            rol
            eor         #1
            lsr
            rts
@other:
            stx         lk_c
            sty         lk_c + 1
            ldx         LK_OTHERS
            lda         LK_OTHERS + 1
lk_find_in:                                                 ; (lk_c's, in the list .X/.A)
@next:
            stx         lk_p
            sta         lk_p + 1
            cmp         #0
            beq         @none
            ldy         #LR_NAME
            lda         (lk_p),y
            cmp         lk_c
            bne         @no
            iny
            lda         (lk_p),y
            cmp         lk_c + 1
            beq         @have
@no:
            lda         (lk_p)
            tax
            ldy         #1
            lda         (lk_p),y
            bra         @next
@have:
            clc
            rts
@none:
            sec
            rts

; The when: for lk_when of the look at lk_s: lk_p, C = 0; or C = 1
lk_when_find:
            ldy         #LR_WHENS
            lda         (lk_s),y
            tax
            iny
            lda         (lk_s),y
@next:
            stx         lk_p
            sta         lk_p + 1
            tay
            beq         @none
            ldy         #LR_STATE
            lda         (lk_p),y
            cmp         lk_when
            beq         @have
            lda         (lk_p)
            tax
            ldy         #1
            lda         (lk_p),y
            bra         @next
@have:
            clc
            rts
@none:
            sec
            rts

; lk_set and lk_v from the record at lk_p, whole; and into it
lk_take:
            ldy         #LR_SIZE - 1
            .assert     (LR_SIZE - LR_SET) .mod 3 = 0, error, "looks.inc: a look isn't copied by threes"
:
.repeat 3
            lda         (lk_p),y
            sta         lk_set - LR_SET,y
            dey
.endrepeat
            cpy         #LR_SET
            bcs         :-
            rts

; ---- Strings
; .A characters at lk_s, as a string in the bank: .X/.Y, C = 0; or C = 1, no room
lk_string:
            jsr         lk_known_at
            bcc         lk_rts
            sec                                             ; (Room for it, and its length?)
            lda         LK_HIGH
            sbc         lk_c
            tax
            lda         LK_HIGH + 1
            sbc         #0
            tay
            txa
            bne         :+
            dey
:
            dex
            cpy         LK_LOW + 1
            bcc         lk_full
            bne         :+
            cpx         LK_LOW
            bcc         lk_full
:
            stx         LK_HIGH
            sty         LK_HIGH + 1
            stx         lk_q
            sty         lk_q + 1
            lda         lk_c
            sta         (lk_q)
            inc         lk_q                                ; (Its characters)
            bne         :+
            inc         lk_q + 1
:
            tay
@copy:
            dey
            lda         (lk_s),y
            sta         (lk_q),y
            tya
            bne         @copy
            ldx         LK_HIGH
            ldy         LK_HIGH + 1
            clc
lk_rts:
            rts
lk_full:
            sec
            rts

; rd_name (rd_nlen) if it's one there is: .X/.Y, C = 0; or C = 1
lk_known:
            LDR         lk_s, rd_name
            lda         rd_nlen
lk_known_at:
            sta         lk_c
            ldx         lk_bank
            stx         $00
            ldx         LK_HIGH
            ldy         LK_HIGH + 1
@next:
            stx         lk_q
            sty         lk_q + 1
            cpy         #$A0
            bcs         lk_rts
            lda         (lk_q)
            cmp         lk_c
            bne         @no
            tay
@same:
            lda         (lk_q),y                            ; (Its characters are from 1)
            dey
            cmp         (lk_s),y
            bne         @no
            tya
            bne         @same
            ldx         lk_q
            ldy         lk_q + 1
            clc
            rts
@no:
            lda         (lk_q)
            ldy         lk_q + 1
            sec
            adc         lk_q
            tax
            bcc         @next
            iny
            bra         @next

; .A a hex digit (a small letter)'s number, C = 0; or C = 1
lk_hexit:
            sec
            sbc         #'0'
            bcc         @no
            cmp         #10
            bcc         @rts
            sbc         #'a' - '0'
            bcc         @no
            cmp         #6
            bcs         @rts
            adc         #10
@rts:
            rts
@no:
            sec
            rts

; The palette's of the name .X/.Y: lk_p, C = 0
lk_ink:
            stx         lk_c
            sty         lk_c + 1
            ldx         LK_PALETTE
            lda         LK_PALETTE + 1
            jmp         lk_find_in
.popseg
