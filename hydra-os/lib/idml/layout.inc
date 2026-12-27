; ****************************************************************************
; layout.inc - a document laid out in rows, by its looks, for a program to draw; after common.inc and look.inc.  It gives what
; danlang's lib/layout.dl does (tests/idml), but for what's past the width, which isn't there.
;   layout_new          For a document just read: its ids forgotten
;   layout_do           The document read last (id_bank) laid out by the looks there are, ly_width columns wide (1-255).
;                       OUT: C = 0: ly_rows, its rows (ly_short <> 0: not all of it, for want of room); or C = 1, .A = E_NOMEM.
;                       First: ly_numbers <> 0: numbers after what can be acted on; ly_plain <> 0: no colours; ly_chosen, an id's
;                       record, or 0; ly_visited, a routine of the program's, or 0: C = 0 if the link whose surf: is at id_buf
;                       (id_len, IDS_LONG at most) has been followed (ib_ask asks it); ly_room <> 0: the room in a block that can
;                       be acted on (its edge, its paper, what's inside its edge) is runs that act too
;   layout_row          .A/.X = a row.  OUT: C = 0: its first run: rr_x its column, rr_len, rr_style, rr_act (what it acts on, a
;                       record, or 0), rr_id (the innermost element with an id that it's in, a record, or 0), its text at (ly_p) with $00 its bank; C = 1: it has none
;   layout_next         ... the row's next
;   layout_id           .X/.Y = an id's text (to a 0).  OUT: C = 0: .A/.X its record; C = 1: the page has none laid out
;   layout_act          .A/.X = n, from 1.  OUT: C = 0: .A/.X the nth thing's record (ly_seen: how many there are)
;   layout_attr         .A/.X = a record (.X = 0: layout_form's or layout_field's element), r0 = an attribute's name.  OUT: C = 0: its
;                       value at r0 (lw_val), .A its length; C = 1: none
;   layout_more         OUT: C = 0: what's after what layout_attr, or this, gave last, as layout_attr's; C = 1: no more
;   layout_title        OUT: C = 0: the first ~title's text, as layout_attr's value; C = 1: there's none
;   layout_form         .A/.X = a record.  OUT: C = 0: it's in a form (layout_attr's record 0 now); C = 1: it isn't
;   layout_field        OUT: C = 0: the form's next input: .A/.X its record, or 0 (layout_attr's record 0 now); C = 1: no more
; An id's record, in the bank ly_ibank, stays the same till layout_new: IR_*.  A style, by its number: ss_at (its attributes,
; bits as LV_TEXT's), ss_line (an edge's: 1 a line, 2 a double one, 3 a bar; else 0), ss_ink and ss_paper (colours, for looks_colour).
;
; How: each block's put straight onto the rows, from the top (ly_y), at its own column: a row's a list of runs, and those a block
; has made are after the place its first one was (they're made in one heap, never moved), so its paper and its edge go round
; them.  What's laid beside another starts again at the same row.  A block's in a frame (fr), saved on a stack (the reader's) with
; where it goes on, so nothing's as deep as the processor's.  A table's cells are laid out once only to see how wide they'd
; be (ly_meas): nothing's put then.  An element in more blocks than there's stack for isn't shown.

.macro PLACE to, from
            lda         from
            sta         to
            lda         from + 1
            sta         to + 1
            lda         from + 2
            sta         to + 2
.endmacro
.macro GO   from
            lda         from
            ldx         from + 1
            ldy         from + 2
            jsr         lw_go
.endmacro
.macro HERE to
            lda         lw_bank
            sta         to
            lda         lw_p
            sta         to + 1
            lda         lw_p + 1
            sta         to + 2
.endmacro
.macro DOCBANK
            lda         lw_real
            sta         $00
.endmacro

.pushseg
.segment "RODATA"
; What a character is, in text: 0 itself, 2 a space, 4 a new line, 6 nothing, 8 the first of UTF-8's
ly_class:
.repeat 256, i
.if i = 32
            .byte       2
.elseif i = 10
            .byte       4
.elseif i < 32 || (i >= 127 && i < 160)
            .byte       6
.elseif i >= 194 && i < 245
            .byte       8
.else
            .byte       0
.endif
.endrepeat
; UTF-8 past Latin-1 that has something like it
uc_like:    .word       8208
            .byte       "-", 0, 0
            .word       8209
            .byte       "-", 0, 0
            .word       8211
            .byte       "-", 0, 0
            .word       8212
            .byte       "-", 0, 0
            .word       8216
            .byte       "'", 0, 0
            .word       8217
            .byte       "'", 0, 0
            .word       8220
            .byte       $22, 0, 0
            .word       8221
            .byte       $22, 0, 0
            .word       8226
            .byte       "*", 0, 0
            .word       8230
            .byte       "..."
            .word       8242
            .byte       "'", 0, 0
            .word       8243
            .byte       $22, 0, 0
            .word       8364
            .byte       "EUR"
            .word       8592
            .byte       "<-", 0
            .word       8594
            .byte       "->", 0
            .word       8722
            .byte       "-", 0, 0
            .word       65279
            .byte       0, 0, 0
            .word       0
s_id:       .byte       "id", 0
s_name:     .byte       "name", 0
s_type:     .byte       "type", 0
s_value:    .byte       "value", 0
s_surf:     .byte       "surf", 0
s_ink:      .byte       "ink"
s_paper:    .byte       "paper"
in_words:   .byte       "hidden", 0, 0, "check", 0, 0, 0, "button", 0, 0

.code
; ---- The whole
layout_do:
            jsr         ly_start
            bcc         :+
            rts
:
            jsr         lw_begin
            HERE        f_pos
            lda         #EF_INPUTS
            sta         f_flags
            lda         ly_width
            sta         f_w
            jsr         ct_root
            lda         ly_y                                ; (No more than there's room for)
            ldx         ly_y + 1
            cpx         #>LY_ROWS
            bcc         :+
            lda         #1
            sta         ly_short
            lda         #<LY_ROWS
            ldx         #>LY_ROWS
:
            sta         ly_rows
            stx         ly_rows + 1
            clc
            rts

ct_root:
            pla                                             ; (Back to layout_do)
            sta         f_ret
            pla
            sta         f_ret + 1
            jmp         ct_down

; Everything as it is at first.  OUT: C = 1, .A: no room
ly_start:
            lda         ly_ibank
            bne         :+
            jsr         ib_onebank
            bcs         @rts
            sta         ly_ibank
            jsr         layout_new
:
            lda         rn_banks
            bne         :+
            lda         #1
            jsr         BANKS_ALLOC
            bcs         @rts
            sta         rn_bank
            inc         rn_banks
:
            lda         ly_ready
            bne         @ready
            inc         ly_ready
            LDR         ly_t, rd_tags                       ; What each tag is
            ldx         #1
@tag:
            lda         (ly_t)
            bmi         @ready
            sta         ly_tagf,x
            inx
            ldy         #1
:
            lda         (ly_t),y
            beq         :+
            iny
            bra         :-
:
            tya
            sec
            adc         ly_t
            sta         ly_t
            bcc         @tag
            inc         ly_t + 1
            bra         @tag
@rts:
            rts
@ready:
            lda         #' '
            sta         wb0
            ldx         #FR_FULL - 1
:
            stz         fr,x
            dex
            bpl         :-
            stz         rn_top
            stz         rn_top + 1
            stz         rw_high
            stz         rw_high + 1
            stz         ly_y
            stz         ly_y + 1
            stz         ly_short
            stz         ly_meas
            stz         ly_seen
            stz         ly_seen + 1
            stz         cr_on
            stz         ss_n
            stz         ly_sp
            stz         f_base
            stz         lw_rom
            lda         #$80
            sta         rn_top + 2
            sta         ly_sp + 1
            sta         f_base + 1
            ldx         #0                                  ; What's so
            lda         ly_width
            cmp         #60
            bcs         :+
            ldx         #LS_NARROW
:
            lda         ly_plain
            beq         :+
            inx
            inx
:
            stx         ly_states
            stz         st_new                              ; The first style
            stz         st_new + 1
            LDR         lk_s, s_ink
            lda         #3
            jsr         ly_colour
            stx         st_new + 2
            sty         st_new + 3
            LDR         lk_s, s_paper
            lda         #5
            jsr         ly_colour
            stx         st_new + 4
            sty         st_new + 5
            jsr         st_make
            lda         ly_chosen                           ; The ids: none's been met with yet
            ora         ly_chosen + 1
            sta         ly_live
            lda         ly_ibank
            sta         $00
            MOVR        nx, id_n
            LDR         ly_p, IB_RECORDS
@id:
            lda         nx
            ora         nx + 1
            beq         @ids
            ldy         #IR_KIND
            lda         #0
            sta         (ly_p),y
            iny
            sta         (ly_p),y
            iny
            sta         (ly_p),y
            iny
            lda         #$FF
            sta         (ly_p),y
            iny
            sta         (ly_p),y
            ldy         #IR_PRESSED
            lda         (ly_p),y
            tsb         ly_live
            clc
            lda         ly_p
            adc         #IR_SIZE
            sta         ly_p
            bcc         :+
            inc         ly_p + 1
:
            lda         nx
            bne         :+
            dec         nx + 1
:
            dec         nx
            bra         @id
@ids:
            clc
            rts
; (.A characters at lk_s, a palette's name, as a colour: .X/.Y)
ly_colour:
            jsr         lk_string
            bcc         :+
            ldx         #<CO_DEFAULT
            ldy         #>CO_DEFAULT
:
            rts

layout_new:
            stz         id_n
            stz         id_n + 1
            stz         ly_chosen
            stz         ly_chosen + 1
            lda         ly_ibank
            beq         @rts
            sta         $00
            ldx         #0
:
            stz         $8000,x
            inx
            bpl         :-
@rts:
            rts

; ---- What a program asks of it
layout_row:
            sta         rw_y
            stx         rw_y + 1
            cpx         rw_high + 1
            bcc         :+
            bne         @none
            cmp         rw_high
            bcs         @none
:
            jsr         row_at
            bcs         @none
            jsr         row_head
            PLACE       rr_at, cu
            bra         layout_next
@none:
            sec
            rts
layout_next:
            lda         rr_at + 2
            sec
            beq         @rts
            PLACE       cu, rr_at
            jsr         run_at
            ldy         #0
:
            lda         (ly_p),y
            sta         rr_at,y                             ; (Its next, column, length, style, act and id)
            iny
            cpy         #RN_TEXT
            bne         :-
            clc
            lda         ly_p
            adc         #RN_TEXT
            sta         ly_p
            bcc         :+
            inc         ly_p + 1
:
            clc
@rts:
            rts
layout_id:
            stx         ly_t
            sty         ly_t + 1
            jsr         id_none
            ldy         #0
:
            lda         (ly_t),y
            beq         :+
            jsr         id_char
            iny
            bra         :-
:
            cpy         #IDS_LONG + 1
            bcc         :+
            ldy         #IDS_LONG
:
            sty         id_len
            stz         id_anon
            jsr         id_find
            lda         id_rec
            ldx         id_rec + 1
            rts
layout_act:
            sta         ly_p
            stx         ly_p + 1
            ora         ly_p + 1
            beq         @no
            lda         ly_seen
            cmp         ly_p
            lda         ly_seen + 1
            sbc         ly_p + 1
            bcc         @no
            jsr         id_order
            lda         (ly_p)
            pha
            ldy         #1
            lda         (ly_p),y
            tax
            pla
            clc
            rts
@no:
            sec
            rts
; The attribute r0 names of the record .A/.X's element
layout_attr:
            stz         at_more + 2
            cpx         #0
            bne         :+
            lda         fm_el
            ldx         fm_el + 1
            ldy         fm_el + 2
            bra         @go
:
            sta         ly_p
            stx         ly_p + 1
            lda         ly_ibank
            sta         $00
            ldy         #IR_ELEMENT
            lda         (ly_p),y
            pha
            iny
            lda         (ly_p),y
            tax
            iny
            lda         (ly_p),y
            tay
            pla
@go:
            jsr         lw_go
            jsr         lw_get                              ; (Its T_OPEN)
            jsr         el_read
            ldx         r0
            ldy         r0 + 1
            jsr         at_find
            bcc         at_value
            rts
; The rest of its value, as much as there's room for
layout_more:
            lda         at_more + 2
            beq         @none
            GO          at_more
            jsr         at_value
            tax                                             ; (There was no more)
            bne         @rts
@none:
            sec
@rts:
            rts
at_value:
            stz         at_more + 2
            ldx         #0
@char:
            jsr         lw_get
            cmp         #T_END
            beq         @end
            cmp         #T_LIT
            bne         :+
            jsr         lw_get
            sec
            sbc         #$40
:
            sta         lw_val,x
            inx
            cpx         #255
            bne         @char
            HERE        at_more
@end:
            stz         lw_val,x
            LDR         r0, lw_val
            txa
            clc
            rts

; Is the place a before b?  C = 0: yes
.macro BEFORE one, two
            lda         one + 1
            cmp         two + 1
            lda         one + 2
            sbc         two + 2
            lda         one
            sbc         two
.endmacro
; The next element's T_OPEN, at fm_pos (lw_tag, lw_end; the walk past them); C = 1: there are no more
fm_open:
            jsr         lw_token
            beq         @none
            cmp         #T_OPEN
            bne         fm_open
            HERE        fm_pos
            lda         lw_p                                ; (The last in its bank: gone on to the next)
            bne         :+
            lda         lw_p + 1
            cmp         #$80
            bne         :+
            dec         fm_pos
            lda         #$A0
            sta         fm_pos + 2
:
            sec
            lda         fm_pos + 1
            sbc         #OPEN_SIZE
            sta         fm_pos + 1
            bcs         :+
            dec         fm_pos + 2
:
            clc
            rts
@none:
            sec
            rts
layout_form:
            cpx         #0
            bne         @thing
            GO          fm_el                               ; (FIND's, a ~form itself)
            jsr         fm_open
            PLACE       fm_form, fm_pos
            PLACE       fm_end, lw_end
            HERE        fm_at
            clc
            rts
@thing:
            sta         ly_p
            stx         ly_p + 1
            lda         ly_ibank
            sta         $00
            ldy         #IR_ELEMENT + 2
            ldx         #2
:
            lda         (ly_p),y
            sta         fm_el,x
            dey
            dex
            bpl         :-
            stz         fm_have
            jsr         lw_begin
@next:
            jsr         fm_open
            bcs         @end
            BEFORE      fm_pos, fm_el
            bcs         @end                                ; (It, or past it)
            lda         lw_tag
            cmp         #TAG_FORM
            bne         @next
            BEFORE      fm_el, lw_end
            bcs         @next                               ; (It ends before)
            inc         fm_have
            PLACE       fm_form, fm_pos
            PLACE       fm_end, lw_end
            HERE        fm_at
            bra         @next
@end:
            lda         fm_have
            beq         :+
            PLACE       fm_el, fm_form
            clc
            rts
:
            sec
            rts
layout_field:
            GO          fm_at
@next:
            jsr         fm_open
            bcs         @rts
            BEFORE      fm_pos, fm_end
            bcs         @rts
            lda         lw_tag
            cmp         #TAG_INPUT
            bne         @next
            HERE        fm_at
            PLACE       fm_el, fm_pos
            PLACE       el_pos, fm_pos
            GO          fm_el
            jsr         lw_get
            jsr         el_read
            jsr         el_id
            bcs         @none
            jsr         id_find
            bcs         @none
            lda         id_rec
            ldx         id_rec + 1
            rts                                             ; (C = 0)
@none:
            lda         #0
            tax
            clc
@rts:
            rts
layout_title:
            jsr         lw_begin
@next:
            jsr         fm_open
            bcs         @rts
            lda         lw_tag
            cmp         #TAG_TITLE
            bne         @next
            PLACE       el_end, lw_end
            HERE        el_at
            jsr         el_body
            ldy         #0
@char:
            lda         lw_p                                ; (Its end?)
            cmp         el_end + 1
            lda         lw_p + 1
            sbc         el_end + 2
            lda         lw_bank
            sbc         el_end
            bcs         @have
            DOCBANK
            lda         (lw_p)
            cmp         #8
            bcs         @plain
            cmp         #T_LIT
            beq         @lit
            phy                                             ; (An element in it: its text alone, not its attributes)
            jsr         lw_token_text
            ply
            bra         @char
@lit:                                                       ; (One under 8: left out)
            jsr         lw_get
            jsr         lw_get
            bra         @char
@plain:
            jsr         lw_get
            cpy         #255
            bcs         @char
            sta         lw_val,y
            iny
            bra         @char
@have:
            lda         #0
            sta         lw_val,y
            LDR         r0, lw_val
            tya
            clc
@rts:
            rts

; The nth's place in the actions' order: ly_p = n, from 1
id_order:
            lda         ly_ibank
            sta         $00
            asl         ly_p
            rol         ly_p + 1
            clc
            lda         ly_p
            adc         #<(IB_ORDER - 2)
            sta         ly_p
            lda         ly_p + 1
            adc         #>(IB_ORDER - 2)
            sta         ly_p + 1
            rts

; ---- Styles
; st_new as a style: .A its number, one there is or a new one (or the first, if there are STYLES)
st_make:
            ldx         ss_n
@next:
            dex
            bmi         @new
            lda         ss_at,x
            cmp         st_new
            bne         @next
            lda         ss_line,x
            cmp         st_new + 1
            bne         @next
            txa
            asl
            tay
            lda         ss_ink,y
            cmp         st_new + 2
            bne         @next
            lda         ss_ink + 1,y
            cmp         st_new + 3
            bne         @next
            lda         ss_paper,y
            cmp         st_new + 4
            bne         @next
            lda         ss_paper + 1,y
            cmp         st_new + 5
            bne         @next
            txa
            rts
@new:
            ldx         ss_n
            cpx         #STYLES
            lda         #0
            bcs         @rts
            inc         ss_n
            lda         st_new
            sta         ss_at,x
            lda         st_new + 1
            sta         ss_line,x
            txa
            asl
            tay
            lda         st_new + 2
            sta         ss_ink,y
            lda         st_new + 3
            sta         ss_ink + 1,y
            lda         st_new + 4
            sta         ss_paper,y
            lda         st_new + 5
            sta         ss_paper + 1,y
            txa
@rts:
            rts
; The style .A into st_new.  Keeps .X
st_get:
            tay
            lda         ss_at,y
            sta         st_new
            lda         ss_line,y
            sta         st_new + 1
            tya
            asl
            tay
            lda         ss_ink,y
            sta         st_new + 2
            lda         ss_ink + 1,y
            sta         st_new + 3
            lda         ss_paper,y
            sta         st_new + 4
            lda         ss_paper + 1,y
            sta         st_new + 5
            rts
; The style .A with the look lk_set laid over it: .A
st_within:
            pha
            lda         lk_set
            and         #1 << LP_TEXT | 1 << LP_INK | 1 << LP_PAPER
            bne         :+
            pla
            rts
:
            pla
            jsr         st_get
            lda         lk_set
            lsr
            bcc         @ink
            pha
            lda         lk_v + LV_TEXT + 1                  ; (plain: those from outside end)
            beq         :+
            stz         st_new
:
            lda         lk_v + LV_TEXT
            tsb         st_new
            pla
@ink:
            lsr
            bcc         @paper
            ldx         lk_v + LV_INK
            stx         st_new + 2
            ldx         lk_v + LV_INK + 1
            stx         st_new + 3
@paper:
            lsr
            bcc         @make
            ldx         lk_v + LV_PAPER
            stx         st_new + 4
            ldx         lk_v + LV_PAPER + 1
            stx         st_new + 5
@make:
            jmp         st_make

; ---- An element
; After a T_OPEN (el_pos set): its tag, its end and its name
el_read:
            stz         el_virtual
            jsr         lw_get
            sta         el_tag
            ldx         #0
:
            jsr         lw_get
            sta         el_end,x
            inx
            cpx         #3
            bne         :-
            ldx         el_tag
            cpx         #TAG_NAME
            beq         @name
            lda         ly_tagf,x
            bra         @flags
@name:
            ldx         #0
:
            jsr         lw_get
            cmp         #T_END
            beq         :+
            sta         rd_name,x
            inx
            bra         :-
:
            stz         rd_name,x
            stx         rd_nlen
            lda         #0
@flags:
            sta         el_flags
            HERE        el_at
            rts
; On to its content
el_body:
            GO          el_at
@next:
            DOCBANK
            lda         (lw_p)
            cmp         #T_ATTR
            bne         @rts
            ldx         #2
            jsr         lw_get
@skip:
            jsr         lw_get
            cmp         #T_END
            bne         @skip
            dex
            bne         @skip
            bra         @next
@rts:
            rts

; Its attribute of the name at .X/.Y: C = 0, at its value; or C = 1
at_find:
            stx         ly_t
            sty         ly_t + 1
            lda         el_virtual
            bne         @no
            GO          el_at
@attr:
            DOCBANK
            lda         (lw_p)
            cmp         #T_ATTR
            bne         @no
            jsr         lw_get
            ldy         #0
@char:
            jsr         lw_get
            cmp         #T_END
            beq         @end
            cmp         (ly_t),y
            bne         @other
            iny
            bra         @char
@end:
            lda         (ly_t),y
            beq         @have
            bra         @value
@other:
            jsr         lw_get
            cmp         #T_END
            bne         @other
@value:
            jsr         lw_get
            cmp         #T_END
            bne         @value
            bra         @attr
@have:
            clc
            rts
@no:
            sec
            rts
.macro AT_FIND name
            ldx         #<name
            ldy         #>name
            jsr         at_find
.endmacro

; Its look's record, lk_p ($00 its bank): C = 1: it has none; Z = 0: it has when:s
el_record:
            lda         lk_bank
            sta         $00
            ldx         el_tag
            ldy         #0
            cpx         #TAG_NAME
            bne         :+
            jsr         lk_known
            bcs         @rts
:
            jsr         lk_find
            bcs         @rts
            ldy         #LR_WHENS + 1
            lda         (lk_p),y
@rts:
            rts
; C = 0: its look has a when: pressed
el_presses:
            jsr         el_record
            bcs         @rts
            beq         @no
            MOVR        lk_s, lk_p
            lda         #LS_PRESSED
            sta         lk_when
            jmp         lk_when_find
@no:
            sec
@rts:
            rts
; Its look as it is now: lk_set, lk_v
el_look:
            jsr         el_so_now
            ldx         el_so
            lda         el_tag
            jmp         looks_of
el_so_now:
            lda         ly_states
            sta         el_so
            jsr         el_record
            bcs         @rts
            beq         @rts
            lda         ly_live
            beq         @visited
            jsr         el_id
            bcs         @visited
            jsr         id_find
            bcs         @visited
            ldy         #IR_PRESSED
            lda         (ly_p),y
            beq         :+
            lda         #LS_PRESSED
            tsb         el_so
:
            lda         id_rec
            cmp         ly_chosen
            bne         @visited
            lda         id_rec + 1
            cmp         ly_chosen + 1
            bne         @visited
            lda         #LS_CHOSEN
            tsb         el_so
@visited:
            lda         el_tag
            cmp         #TAG_LINK
            bne         @rts
            lda         ly_visited + 1
            beq         @rts
            AT_FIND     s_surf
            bcs         @rts
            jsr         id_read
            jsr         ib_ask
            bcs         @rts
            lda         #LS_VISITED
            tsb         el_so
@rts:
            rts

; What it's shown as: .A = 0 a block, 1 part of the text, 2 not at all.  IN: .A <> 0: an ~input's a block
el_kind:
            ldx         el_tag
            cpx         #TAG_HR
            beq         @block
            cpx         #TAG_BR
            beq         @inline
            cpx         #TAG_INPUT
            bne         :+
            cmp         #0
            bne         @block
:
            jsr         el_record
            bcs         @inline
            bne         @look
            ldy         #LR_SET
            lda         (lk_p),y
            and         #1 << LP_KIND
            beq         @inline
            ldy         #LR_SET + 2 + LV_KIND
            lda         (lk_p),y
            rts
@look:
            jsr         el_look
            lda         lk_set
            and         #1 << LP_KIND
            beq         @inline
            lda         lk_v + LV_KIND
            rts
@inline:
            lda         #1
            rts
@block:
            lda         #0
            rts

; An ~input's kind: .A = 1 hidden, 2 check, 3 button, 4 any other: text
el_input:
            AT_FIND     s_type
            bcs         @text
            ldx         #0
:
            jsr         lw_get
            cmp         #T_END
            beq         :+
            cpx         #8
            bcs         @text
            jsr         rd_lower
            sta         el_word,x
            inx
            bra         :-
:
            cpx         #8
            bcs         @text
            stz         el_word,x
            ldy         #0                                  ; (Each of in_words is 8 long)
@word:
            ldx         #0
:
            lda         in_words,y
            cmp         el_word,x
            bne         @no
            iny
            inx
            cmp         #0
            bne         :-
            dey
            tya
            lsr
            lsr
            lsr
            inc
            rts
@no:
            tya
            and         #$F8
            clc
            adc         #8
            tay
            cpy         #24
            bne         @word
@text:
            lda         #4
            rts

; ---- Ids
; The value at lw_p into id_buf, id_len, id_hash
id_read:
            jsr         id_none
            ldy         #0
@next:
            jsr         lw_get
            cmp         #T_END
            beq         @end
            cpy         #IDS_LONG
            bcs         @next
            jsr         id_char
            iny
            bra         @next
@end:
            sty         id_len
            cpy         #1
            rts
id_none:
            stz         id_hash
            stz         id_pos
            stz         id_pos + 1
            stz         id_pos + 2
            rts
; (A name's id_pos is a sum of it: its record's the same one in the document read again, as a page's code has changed it)
id_char:
            cpy         #IDS_LONG
            bcs         @rts
            jsr         rd_lower                            ; (Capitals are the same)
            sta         id_buf,y
            pha
            clc
            adc         id_pos
            sta         id_pos
            adc         id_pos + 1
            sta         id_pos + 1
            adc         id_pos + 2
            sta         id_pos + 2
            asl         id_pos
            rol         id_pos + 1
            bcc         :+
            inc         id_pos
:
            pla
            asl         id_hash
            bcc         :+
            inc         id_hash
:
            eor         id_hash
            sta         id_hash
@rts:
            rts
; The element's: id_pos, id_anon; C = 1: it hasn't one
el_id:
            lda         el_virtual
            bne         @no
            AT_FIND     s_id
            bcc         @named
            lda         el_tag
            cmp         #TAG_LINK
            beq         @anon
            cmp         #TAG_FORM
            beq         @anon
            jsr         el_pictured
            bcc         @anon
            cmp         #TAG_INPUT
            beq         @input
            jsr         el_presses
            bcs         @no
@anon:
            PLACE       id_pos, el_pos
            eor         el_pos + 1
            eor         el_pos
            sta         id_hash
            lda         #1
            sta         id_anon
            clc
            rts
@input:
            AT_FIND     s_name
            bcs         @anon
@named:
            stz         id_anon
            jsr         id_read
            bcc         @no                                 ; (An empty one)
            clc
            rts
@no:
            sec
            rts
; The record it has: id_rec, and at ly_p, $00 its bank; C = 1: none
id_find:
            lda         ly_ibank
            sta         $00
            lda         id_hash
            and         #$3F
            asl
            tax
            lda         $8000,x
            ldy         $8001,x
@next:
            sta         ly_p
            sty         ly_p + 1
            sta         id_rec
            sty         id_rec + 1
            tya
            beq         @none
            ldy         #IR_HASH
            lda         (ly_p),y
            cmp         id_hash
            bne         @no
            ldy         #IR_ANON
            lda         (ly_p),y
            cmp         id_anon
            bne         @no
            ldx         #2
            ldy         #IR_NAME + 2
:
            lda         (ly_p),y
            cmp         id_pos,x
            bne         @no
            dey
            dex
            bpl         :-
@have:
            clc
            rts
@none:
            sec
            rts
@no:
            ldy         #1
            lda         (ly_p),y
            tay
            lda         (ly_p)
            bra         @next
; ... or a new one; C = 1: no room
id_get:
            jsr         id_find
            bcc         @rts
            lda         id_n
            cmp         #<IDS
            lda         id_n + 1
            sbc         #>IDS
            bcs         @full
            lda         id_n                                ; (16 each)
            sta         ly_p
            lda         id_n + 1
            ldx         #4
:
            asl         ly_p
            rol
            dex
            bne         :-
            clc
            adc         #>IB_RECORDS
            sta         ly_p + 1
            inc         id_n
            bne         :+
            inc         id_n + 1
:
            ldy         #IR_SIZE - 1
            lda         #0
:
            sta         (ly_p),y
            dey
            bpl         :-
            ldy         #IR_ROW
            lda         #$FF
            sta         (ly_p),y
            iny
            sta         (ly_p),y
            ldy         #IR_HASH
            lda         id_hash
            sta         (ly_p),y
            ldx         #2
:
            lda         id_pos,x
            dey
            sta         (ly_p),y
            dex
            bpl         :-
            dey
            lda         id_anon
            sta         (ly_p),y
            lda         id_hash
            and         #$3F
            asl
            tax
            lda         $8000,x
            sta         (ly_p)
            ldy         #1
            lda         $8001,x
            sta         (ly_p),y
            lda         ly_p
            sta         $8000,x
            sta         id_rec
            lda         ly_p + 1
            sta         $8001,x
            sta         id_rec + 1
            clc
@rts:
            rts
@full:
            lda         #1
            sta         ly_short
            rts

; ... and where the element is, in it (ATTR's)
id_mine:
            jsr         id_get
            bcs         @rts
            ldy         #IR_ELEMENT + 2
            ldx         #2
:
            lda         el_pos,x
            sta         (ly_p),y
            dey
            dex
            bpl         :-
@rts:
            rts

; What the element can do: mk_k and mk_rec; what can be acted on has a number, the first time it's met with
el_mark:
            stz         mk_k
            stz         pc_on
            lda         el_virtual
            bne         @rts
            lda         el_tag
            cmp         #TAG_LINK
            beq         @yes
            cmp         #TAG_INPUT
            beq         @yes
            jsr         el_pictured
            bcc         @yes
            GO          el_at
            DOCBANK
            lda         (lw_p)
            cmp         #T_ATTR
            beq         @yes
            jsr         el_presses
            bcs         @rts
@yes:
            jsr         el_id
            bcs         @rts
            lda         el_tag
            cmp         #TAG_LINK
            beq         @link
            cmp         #TAG_INPUT
            beq         @input
            jsr         el_pictured
            bcc         @img
            jsr         el_presses
            lda         #IK_PRESS
            bcc         @kind
@place:
            lda         id_anon                             ; (No one could ask for it)
            bne         @rts
            jsr         id_mine
            bcs         @rts
            lda         #2
            jmp         @mark
@rts:
            rts
@link:
            lda         #IK_LINK
            bra         @kind
; An ~img: its program's asked how large it's to be, or if its content's to be shown.  That can be acted on by itself, if it's in
; nothing else that can be and the program says so (a picture larger than there's room for)
@img:
            jsr         id_mine
            bcs         @rts
            lda         id_rec
            ldx         id_rec + 1
            ldy         wr_w
            sty         r1
            ldy         #0
            jsr         ib_picture
            php
            bcs         :+
            inc         pc_on
:
            MOVR        pc_cols, r0
            jsr         el_presses
            pla
            tax
            lda         #IK_PRESS
            bcc         @kind
            txa
            lsr
            bcc         @shown
            lda         wk_act + 1
            bne         @shown
            lda         pc_cols
            beq         @shown
            lda         #IK_PICTURE
            bra         @kind
@shown:
            lda         #2
            bra         @mark
@input:
            jsr         el_input
            tax
            dex
            beq         @place
            lda         @kinds - 1,x
@kind:
            sta         mk_kind
            jsr         id_mine
            bcs         @rts
            ldy         #IR_NUMBER
            lda         (ly_p),y
            iny
            ora         (ly_p),y
            bne         @known
            inc         ly_seen
            bne         :+
            inc         ly_seen + 1
:
            lda         ly_seen + 1
            sta         (ly_p),y
            dey
            lda         ly_seen
            sta         (ly_p),y
            dey
            lda         mk_kind
            sta         (ly_p),y
            MOVR        ly_p, ly_seen
            jsr         id_order
            lda         id_rec
            sta         (ly_p)
            ldy         #1
            lda         id_rec + 1
            sta         (ly_p),y
@known:
            lda         #1
@mark:
            sta         mk_k
            MOVR        mk_rec, id_rec
            stz         mk_own
            lda         id_anon
            bne         :+
            inc         mk_own
:
            rts
@kinds:     .byte       IK_CHECK, IK_BUTTON, IK_TEXT

; C = 0: it's an ~img, and its program shows pictures.  Keeps .A (its tag)
el_pictured:
            lda         el_tag
            cmp         #TAG_IMG
            bne         @no
            lda         ly_pictures + 1
            beq         @no
            lda         el_tag
            clc
            rts
@no:
            lda         el_tag
            sec
            rts

; The record .A/.X is in the row ly_y (its first, if that's before the one it has)
id_row:
            sta         ly_p
            stx         ly_p + 1
            lda         ly_ibank
            sta         $00
            ldy         #IR_ROW
            lda         ly_y
            cmp         (ly_p),y
            iny
            lda         ly_y + 1
            sbc         (ly_p),y
            bcs         @rts
            lda         ly_y + 1
            sta         (ly_p),y
            dey
            lda         ly_y
            sta         (ly_p),y
@rts:
            rts

; ---- Rows and runs
; The row rw_y's record: ly_q, $00 its bank; C = 1: there's no room for so many
row_at:
            lda         rw_y + 1
            cmp         #>LY_ROWS
            bcs         @rts
            cmp         rw_high + 1
            bcc         @there
            bne         @new
            lda         rw_y
            cmp         rw_high
            bcc         @there
@new:
            lda         rw_high                             ; (The next that isn't ready)
            ldx         rw_high + 1
            jsr         @place
            bcs         @rts
            ldy         #7
            lda         #0
:
            sta         (ly_q),y
            dey
            bpl         :-
            inc         rw_high
            bne         row_at
            inc         rw_high + 1
            bra         row_at
@there:
            lda         rw_y
            ldx         rw_y + 1
@place:
            sta         ly_q
            txa
            and         #3
            sta         ly_q + 1
            txa
            lsr
            lsr
            tax
            cpx         rw_banks
            bcc         :+
            phx
            lda         #1
            jsr         BANKS_ALLOC
            plx
            bcs         @none
            sta         rw_bank,x
            inc         rw_banks
:
            lda         rw_bank,x
            sta         $00
            asl         ly_q
            rol         ly_q + 1
            asl         ly_q
            rol         ly_q + 1
            asl         ly_q
            lda         ly_q + 1
            rol
            ora         #$80
            sta         ly_q + 1
            clc
@rts:
            rts
@none:
            lda         #1
            sta         ly_short
            rts
; Its first run: cu (cu + 2 = 0: it has none)
row_head:
            lda         (ly_q)
            sta         cu
            ldy         #1
            lda         (ly_q),y
            sta         cu + 1
            iny
            lda         (ly_q),y
            sta         cu + 2
            rts
; The run at cu: ly_p, $00 its bank
run_at:
            ldx         cu
            lda         rn_bank,x
            sta         $00
            lda         cu + 1
            sta         ly_p
            lda         cu + 2
            sta         ly_p + 1
            rts
; ... and the one after it: nx
run_next:
            lda         (ly_p)
            sta         nx
            ldy         #1
            lda         (ly_p),y
            sta         nx + 1
            iny
            lda         (ly_p),y
            sta         nx + 2
            rts
; C = 1: cu was made at fl_mark or after it
run_since:
            lda         cu + 1
            cmp         fl_mark + 1
            lda         cu + 2
            sbc         fl_mark + 2
            lda         cu
            sbc         fl_mark
            rts

; A new run of r_len, r_x, r_style, r_act, r_id: nw, and at ly_p, $00 its bank; its text to be put.  C = 1: no room, or it's past
; the width (it's cut there).  Keeps r_*
run_new:
            stz         cr_on
            lda         r_x
            cmp         ly_width
            bcc         * + 5
            jmp         @rts
            lda         r_len
            beq         @no
            clc
            adc         r_x
            bcs         @cut
            cmp         ly_width
            bcc         @fits
@cut:
            lda         ly_width
            sec
            sbc         r_x
            sta         r_len
@fits:
            clc                                             ; (Room in the bank?)
            lda         rn_top + 1
            adc         #RN_TEXT
            tax
            lda         rn_top + 2
            adc         #0
            tay
            txa
            clc
            adc         r_len
            bcc         :+
            iny
:
            cpy         #$A0
            bcc         @here
            jsr         @bank
            bcs         @rts
@here:
            PLACE       nw, rn_top
            sta         ly_p + 1
            lda         nw + 1
            sta         ly_p
            clc
            adc         r_len
            tax
            lda         ly_p + 1
            adc         #0
            tay
            txa
            clc
            adc         #RN_TEXT
            sta         rn_top + 1
            bcc         :+
            iny
:
            sty         rn_top + 2
            ldx         nw
            lda         rn_bank,x
            sta         $00
            ldy         #2
            lda         #0
            sta         (ly_p),y
            iny
:
            lda         r_x - RN_X,y
            sta         (ly_p),y
            iny
            cpy         #RN_TEXT
            bne         :-
            clc
@rts:
            rts
@no:
            sec
            rts
@bank:
            ldx         rn_top
            inx
            cpx         rn_banks
            bcc         @have
            cpx         #LY_BANKS
            bcs         @full
            phx
            lda         #1
            jsr         BANKS_ALLOC
            plx
            bcs         @full
            sta         rn_bank,x
            inc         rn_banks
@have:
            stx         rn_top
            stz         rn_top + 1
            lda         #$80
            sta         rn_top + 2
            clc
            rts
@full:
            lda         #1
            sta         ly_short
            sec
            rts
; What the next run is of: nothing that's acted on (ly_room: what the block does), and the block's.  Keeps .X, .Y
r_blank:
            stz         r_act
            stz         r_act + 1
            lda         ly_room
            beq         :+
            MOVR        r_act, f_act
:
            MOVR        r_id, f_id
            rts
; The run at ly_p's text: r_len of .A
run_filled:
            pha
            clc
            lda         ly_p
            adc         #RN_TEXT
            sta         ly_p
            bcc         :+
            inc         ly_p + 1
:
            pla
            ldy         r_len
:
            dey
            sta         (ly_p),y
            cpy         #0
            bne         :-
            rts

; nw at the end of the row rw_y; or after the run pv, before cu
run_last:
            jsr         row_at
            bcs         rl_rts
            ldy         #5
            lda         (ly_q),y
            beq         rl_first
            tax
            lda         nw + 2
            sta         (ly_q),y
            dey
            lda         (ly_q),y
            sta         ly_p
            stx         ly_p + 1
            lda         nw + 1
            sta         (ly_q),y
            dey
            lda         (ly_q),y
            tax
            lda         nw
            sta         (ly_q),y
            lda         rn_bank,x
            sta         $00
run_link:
            ldy         #2
:
            lda         nw,y
            sta         (ly_p),y
            dey
            bpl         :-
rl_rts:
            rts
rl_first:
            ldx         #2
:
            lda         nw,x
            sta         (ly_q),y
            dey
            dex
            bpl         :-
            ldy         #2
:
            lda         nw,y
            sta         (ly_q),y
            dey
            bpl         :-
            rts
run_between:
            ldx         nw                                  ; Its next: cu
            lda         rn_bank,x
            sta         $00
            lda         nw + 1
            sta         ly_p
            lda         nw + 2
            sta         ly_p + 1
            ldy         #2
:
            lda         cu,y
            sta         (ly_p),y
            dey
            bpl         :-
            ldx         pv + 2
            beq         @head
            stx         ly_p + 1
            lda         pv + 1
            sta         ly_p
            ldx         pv
            lda         rn_bank,x
            sta         $00
            bra         run_link
@head:
            jsr         row_at
            ldy         #2
:
            lda         nw,y
            sta         (ly_q),y
            dey
            bpl         :-
            rts
; nw in the row rw_y before the first made since fl_mark
run_before:
            jsr         row_at
            bcs         @rts
            jsr         row_head
            stz         pv + 2
@next:
            lda         cu + 2
            beq         @last
            jsr         run_since
            bcs         run_between
            jsr         run_at
            jsr         run_next
            PLACE       pv, cu
            PLACE       cu, nx
            bra         @next
@last:
            jmp         run_last
@rts:
            rts

; Text on the row ly_y: r_len characters at r_p, at r_x, in r_style, for r_act: on the last run, if it goes on from it
run_put:
            lda         r_len
            bne         * + 5
            jmp         @rts
            lda         r_act + 1
            beq         :+
            tax
            lda         r_act
            jsr         id_row
:
            lda         cr_on
            beq         @new
            lda         r_x
            cmp         cr_end
            bne         @new
            ldx         cr_at
            lda         rn_bank,x
            sta         $00
            lda         cr_at + 1
            sta         ly_p
            lda         cr_at + 2
            sta         ly_p + 1
            ldy         #RN_STYLE
            lda         (ly_p),y
            cmp         r_style
            bne         @new
            iny
            lda         (ly_p),y
            cmp         r_act
            bne         @new
            iny
            lda         (ly_p),y
            cmp         r_act + 1
            bne         @new
            iny
            lda         (ly_p),y
            cmp         r_id
            bne         @new
            iny
            lda         (ly_p),y
            cmp         r_id + 1
            bne         @new
            clc                                             ; (Room for it, in the row and the bank?)
            lda         r_x
            adc         r_len
            bcs         @new
            cmp         ly_width
            beq         :+
            bcs         @new
:
            tax
            clc
            lda         rn_top + 1
            sta         ly_q
            adc         r_len
            tay
            lda         rn_top + 2
            sta         ly_q + 1
            adc         #0
            cmp         #$A0
            bcs         @new
            sta         rn_top + 2
            sty         rn_top + 1
            stx         cr_end
            clc
            ldy         #RN_LEN
            lda         (ly_p),y
            adc         r_len
            sta         (ly_p),y
            bra         @copy
@new:
            jsr         run_new
            bcs         @rts
            clc
            lda         ly_p
            adc         #RN_TEXT
            sta         ly_q
            lda         ly_p + 1
            adc         #0
            sta         ly_q + 1
            jsr         @copy
            MOVR        rw_y, ly_y
            jsr         run_last
            PLACE       cr_at, nw
            inc         cr_on
            lda         r_x
            clc
            adc         r_len
            sta         cr_end
@rts:
            rts
@copy:
            ldy         r_len
            dey
            beq         :++
:
            lda         (r_p),y
            sta         (ly_q),y
            dey
            bne         :-
:
            lda         (r_p)
            sta         (ly_q)
            rts

; ---- Text made rows: a word at a time (wb), its parts each with their style (sg_*)
; After an adc: 255, if it's more
.macro SAT
            bcc         * + 4
            lda         #255
.endmacro

; A word with nothing in it yet
wr_fresh:
            stz         wb_n
            stz         sg_at
            lda         #1
            sta         sg_n
            lda         wk_sty
            sta         sg_sty
            lda         wk_act
            sta         sg_lo
            lda         wk_act + 1
            sta         sg_hi
            lda         wk_id
            sta         sg_ilo
            lda         wk_id + 1
            sta         sg_ihi
            rts
; The style's another from here (wk_sty, wk_act); or there's a place, mk_rec
sg_set:
            ldx         sg_n
            dex
            lda         sg_sty,x
            cmp         #$FF
            beq         @new
            lda         sg_at,x
            cmp         wb_n
            beq         sg_here
@new:
            inx
            cpx         #SEGS
            bcs         sg_rts
            inc         sg_n
sg_here:
            lda         wb_n
            sta         sg_at,x
            lda         wk_sty
            sta         sg_sty,x
            lda         wk_act
            sta         sg_lo,x
            lda         wk_act + 1
            sta         sg_hi,x
            lda         wk_id
            sta         sg_ilo,x
            lda         wk_id + 1
            sta         sg_ihi,x
sg_rts:
            rts
sg_place:
            ldx         sg_n
            cpx         #SEGS - 1
            bcs         sg_rts
            inc         sg_n
            lda         wb_n
            sta         sg_at,x
            lda         #$FF
            sta         sg_sty,x
            lda         mk_rec
            sta         sg_lo,x
            lda         mk_rec + 1
            sta         sg_hi,x
            bra         sg_set

; .A onto the word, whatever it is
wb_add:
            ldx         wb_n
            cpx         wr_w
            beq         @full
            sta         wb,x
            inc         wb_n
            rts
@full:
            sta         wr_c
            jsr         wr_full
            bcs         :+
            lda         wr_c
            sta         wb
            inc         wb_n
:
            rts
; The word's as wide as a row, and there's more of it: it's cut.  C = 1: (measuring) the rest doesn't count
wr_full:
            lda         ly_meas
            sec
            bne         @rts
            lda         wr_at
            beq         :+
            jsr         wr_row
:
            jsr         wr_segs
            jsr         wr_row
            jsr         wr_fresh
            clc
@rts:
            rts

; The word's over: onto the row, after a space, or onto the next
wr_word:
            lda         wb_n
            bne         * + 5
            jmp         wr_rts
            stz         wr_size
            lda         wr_at
            bne         * + 5
            jmp         @put
            sec
            adc         wb_n
            bcs         @next
            cmp         wr_w
            beq         @space
            bcc         @space
@next:
            lda         ly_meas
            bne         @space
            jsr         wr_row
            bra         @put
@space:
            lda         ly_meas
            bne         @one
            lda         sg_sty                              ; (In one with the word, if they're alike)
            cmp         wr_gsty
            bne         @apart
            lda         sg_lo
            cmp         wr_gact
            bne         @apart
            lda         sg_hi
            cmp         wr_gact + 1
            bne         @apart
            lda         sg_ilo
            cmp         wr_gid
            bne         @apart
            lda         sg_ihi
            cmp         wr_gid + 1
            bne         @apart
            lda         sg_n
            dec
            beq         @joined
            lda         sg_at + 1
            beq         @apart
@joined:
            inc         wr_size
            bra         @put
@apart:
            LDR         r_p, wb0
            lda         #1
            sta         r_len
            lda         wr_gsty
            sta         r_style
            MOVR        r_act, wr_gact
            MOVR        r_id, wr_gid
            jsr         wr_put
            bra         @put
@one:
            inc         wr_at
            bne         @put
            dec         wr_at
@put:
            jsr         wr_segs
            jmp         wr_fresh
wr_rts:
            rts
; r_len characters at r_p, and that much on
wr_put:
            clc
            lda         wr_x
            adc         wr_at
            SAT
            sta         r_x
            clc
            lda         wr_at
            adc         r_len
            SAT
            sta         wr_at
            jmp         run_put
; The word's parts put
wr_segs:
            lda         ly_meas
            beq         @draw
            clc
            lda         wr_at
            adc         wb_n
            SAT
            sta         wr_at
            rts
@draw:
            ldx         sg_n
            lda         wb_n
            sta         sg_at,x
            ldx         #0
@part:
            stx         sg_i
            lda         sg_lo,x
            sta         r_act
            lda         sg_hi,x
            sta         r_act + 1
            lda         sg_ilo,x
            sta         r_id
            lda         sg_ihi,x
            sta         r_id + 1
            lda         sg_sty,x
            cmp         #$FF
            beq         @place
            sta         r_style
            sec
            lda         sg_at + 1,x
            sbc         sg_at,x
            beq         @next
            sta         r_len
            clc
            lda         #<wb
            adc         sg_at,x
            sta         r_p
            lda         #>wb
            adc         #0
            sta         r_p + 1
            lda         wr_size
            beq         :+
            stz         wr_size                             ; (And the space before it)
            LDR         r_p, wb0
            inc         r_len
:
            jsr         wr_put
@next:
            ldx         sg_i
            inx
            cpx         sg_n
            bcc         @part
            rts
@place:
            lda         r_act
            ldx         r_act + 1
            jsr         id_row
            bra         @next

; The row's over
wr_row:
            stz         cr_on
            lda         ly_meas
            beq         @draw
            lda         wr_at
            beq         :+
            clc
            adc         wr_x
            SAT
:
            sta         ms_last
            cmp         ms_max
            bcs         * + 5
            jmp         @next
            sta         ms_max
            jmp         @next
@draw:
            lda         wr_align
            bne         * + 5
            jmp         @next
            lda         wr_at
            bne         * + 5
            jmp         @next
            sec
            lda         wr_w
            sbc         wr_at
            beq         @next
            bcc         @next
            ldx         wr_align
            cpx         #2
            beq         :+
            lsr
            beq         @next
:
            sta         wr_by
            MOVR        rw_y, ly_y
            jsr         row_at
            bcs         @next
            PLACE       fl_mark, wr_mark
            jsr         row_head
@run:
            lda         cu + 2
            beq         @next
            jsr         run_at
            jsr         run_since
            bcc         @on
            ldy         #RN_X
            clc
            lda         (ly_p),y
            adc         wr_by
            SAT
            sta         (ly_p),y
            tax                                             ; (Nothing past the width)
            sec
            lda         ly_width
            stx         r_x
            sbc         r_x
            bcs         :+
            lda         #0
:
            iny
            cmp         (ly_p),y
            bcs         @on
            sta         (ly_p),y
@on:
            jsr         run_next
            PLACE       cu, nx
            bra         @run
@next:
            stz         wr_at
            inc         ly_y
            bne         :+
            inc         ly_y + 1
:
            rts

; ---- The walk through text, and what's in it
; The run from lw_p on, by wk_flags (EF_*), in rows at wr_x, of wr_w, wr_align, wr_kept, in wk_sty for wk_act.  OUT: wk_end:
; where it's over
wk_run:
            lda         ly_meas
            beq         :+
            lda         #255
            sta         wr_w
:
            stz         wk_depth
            stz         wr_at
            stz         wr_size
            stz         cr_on
            PLACE       wr_mark, rn_top
            jsr         wr_fresh
            jsr         wk_between
wk_loop:
            DOCBANK
wk_char:
            lda         (lw_p)
            cmp         #8
            bcs         * + 5
            jmp         wk_token
            inc         lw_p
            beq         @page
@have:
            tax
            ldy         ly_class,x
            bne         @special
            ldx         wb_n
            cpx         wr_w
            beq         @full
            sta         wb,x
            inc         wb_n
            bra         wk_char
@full:
            jsr         wb_add
            bra         wk_loop
@page:
            dec         lw_p
            jsr         lw_get
            pha
            DOCBANK
            pla
            bra         @have
@special:
            tya
            tay
            txa
            jsr         @do
            bra         wk_loop
@do:
            cpy         #8
            bne         :+
            jmp         uc_char
:
            cpy         #6
            beq         wk_rts
            sta         wr_c
            lda         wk_flags
            and         #EF_PARA
            beq         @space
            lda         wk_depth
            bne         @space
            lda         wr_c
            ldx         wr_kept
            bne         :+
            cmp         #LF
            bne         @space
:
            phy
            jsr         pa_ends
            ply
            bcc         @space
            pla                                             ; (Its paragraph's over)
            pla
            HERE        wk_end
            jmp         wk_finish
@space:
            cpy         #4
            bne         wk_space
            lda         wr_kept
            bne         wk_line
wk_space:
            lda         wr_kept
            beq         :+
            lda         #' '
            jmp         wb_add
:
            jsr         wr_word
            lda         wk_sty
            sta         wr_gsty
            MOVR        wr_gact, wk_act
            MOVR        wr_gid, wk_id
wk_rts:
            rts
wk_line:                                                    ; (A new row, whatever's on this)
            lda         wr_kept
            bne         :+
            jsr         wr_word
            jmp         wr_row
:
            jsr         wr_segs
            jsr         wr_row
            jmp         wr_fresh

wk_token:
            HERE        el_pos
            jsr         lw_get
            cmp         #T_OPEN
            beq         wk_open
            cmp         #T_BANK
            beq         @bank
            cmp         #T_LIT
            beq         @lit
            lda         wk_depth
            bne         :+
            PLACE       wk_end, el_pos
            jmp         wk_finish
:
            jmp         wk_close
@bank:
            jsr         wk_bank
            jmp         wk_loop
@lit:
            jsr         lw_get
            jmp         wk_loop
; After a T_BANK: on in the next (it may have been the bank's last byte)
wk_bank:
            lda         lw_p
            bne         :+
            lda         lw_p + 1
            cmp         #$80
            beq         @rts
:
            lda         lw_bank
            inc
            ldx         #0
            ldy         #$80
            jmp         lw_go
@rts:
            rts

wk_open:
            jsr         el_read
            lda         wk_depth
            bne         @inside
            lda         wk_flags
            and         #EF_ALL
            bne         @inside
            lda         wk_flags
            jsr         el_stops
            bcc         :+
            PLACE       wk_end, el_pos
            jmp         wk_finish
:
            cmp         #2
            bne         * + 5
            jmp         @skip
@inside:
            lda         el_tag
            cmp         #TAG_BR
            bne         :+
            jsr         wk_line
            jmp         @skip
:
            jsr         el_look
            lda         lk_set
            and         #1 << LP_KIND
            beq         :+
            lda         lk_v + LV_KIND
            cmp         #2
            bne         * + 5
            jmp         @skip
:
            lda         ly_sp + 1
            cmp         #$9F
            bcc         * + 5
            jmp         @skip
            jsr         el_mark
            lda         rd_sbank
            sta         $00
            ldy         #WL_SIZE - 1
:
            lda         wl,y
            sta         (ly_sp),y
            dey
            bpl         :-
            clc
            lda         ly_sp
            adc         #WL_SIZE
            sta         ly_sp
            bcc         :+
            inc         ly_sp + 1
:
            inc         wk_depth
            lda         wk_sty
            sta         wl_sty
            MOVR        wl_act, wk_act
            MOVR        wl_id, wk_id
            stz         wl_num
            stz         wl_num + 1
            stz         wl_in
            PLACE       wl_at, el_at
            lda         mk_k
            dec
            bne         :+
            MOVR        wk_act, mk_rec
            lda         ly_numbers
            beq         :+
            MOVR        wl_num, mk_rec
:
            lda         mk_k
            beq         :+
            lda         mk_own
            beq         :+
            MOVR        wk_id, mk_rec
:
            lda         wk_sty
            jsr         st_within
            sta         wk_sty
            jsr         sg_set
            lda         mk_k
            cmp         #2
            bne         :+
            jsr         sg_place
:
            lda         el_tag
            cmp         #TAG_INPUT
            bne         :+
            jsr         in_open
            bcc         :+
            GO          el_end
            jmp         wk_close
:
            lda         pc_on
            beq         :+
            jsr         pc_put
            GO          el_end
            jmp         wk_close
:
            jsr         el_body
            jmp         wk_loop
@skip:
            GO          el_end
            jsr         wk_between
            jmp         wk_loop

; A picture, mk_rec's: on rows of its own, pc_rows of them, empty, and its program told where they are
pc_put:
            stz         pc_on
            lda         wr_kept
            beq         :+
            jsr         wr_segs
            bra         :++
:
            jsr         wr_word
:
            lda         wr_at
            beq         :+
            jsr         wr_row
:
            jsr         wr_fresh
            lda         ly_meas
            beq         :+
            lda         pc_cols
            sta         wr_at
            jmp         wr_row
:
            sec                                             ; (Its column, by the align)
            lda         wr_w
            sbc         pc_cols
            ldx         wr_align
            beq         @left
            cpx         #2
            beq         :+
            lsr
            bra         :+
@left:
            lda         #0
:
            clc
            adc         wr_x
            sta         r1
            MOVR        r2, ly_y
            MOVR        r3, wk_act
            lda         mk_rec
            ldx         mk_rec + 1
            ldy         #1
            jsr         ib_picture
            lda         mk_rec
            ldx         mk_rec + 1
            jsr         id_row
            ldx         wk_act + 1
            beq         :+
            lda         wk_act
            jsr         id_row
:
            stz         cr_on
            clc
            lda         ly_y
            adc         pc_rows
            sta         ly_y
            bcc         :+
            inc         ly_y + 1
:
            rts

wk_close:
            HERE        wk_ret
            lda         wl_in
            beq         :+
            jsr         in_close
:
            lda         wl_num + 1
            beq         :++
            lda         wl_sty
            sta         wk_sty
            MOVR        wk_act, wl_num
            jsr         sg_set
            jsr         nb_number
            ldy         #0
:
            lda         nb,y
            phy
            jsr         wb_add
            ply
            iny
            cpy         nb_n
            bne         :-
:
            lda         wl_sty
            sta         wk_sty
            MOVR        wk_act, wl_act
            MOVR        wk_id, wl_id
            jsr         sg_set
            lda         rd_sbank
            sta         $00
            sec
            lda         ly_sp
            sbc         #WL_SIZE
            sta         ly_sp
            bcs         :+
            dec         ly_sp + 1
:
            ldy         #WL_SIZE - 1
:
            lda         (ly_sp),y
            sta         wl,y
            dey
            bpl         :-
            dec         wk_depth
            GO          wk_ret
            jsr         wk_between
            jmp         wk_loop

; Between elements that aren't in any other: is that all?
wk_between:
            lda         wk_depth
            bne         @rts
            lda         wk_flags
            and         #EF_ONE
            beq         :+
            lda         lw_bank                             ; (One, and it's gone by)
            cmp         e_pos
            bne         @over
            lda         lw_p
            cmp         e_pos + 1
            bne         @over
            lda         lw_p + 1
            cmp         e_pos + 2
            bne         @over
            rts
:
            lda         wk_flags
            and         #EF_BLOCKS
            beq         @rts
@next:
            DOCBANK
            lda         (lw_p)
            cmp         #8
            bcc         @rts
            jsr         is_blank
            bcs         @over
            jsr         lw_get
            bra         @next
@rts:
            rts
@over:
            pla
            pla
            HERE        wk_end
wk_finish:
            lda         wr_kept
            bne         @kept
            jsr         wr_word
            lda         wr_at
            beq         @done
            jsr         wr_segs                             ; (Places alone)
            jmp         wr_row
@kept:
            jsr         wr_segs
            jmp         wr_row
@done:
            rts

; C = 0: the character .A's a space, or a tab, a new line ...
is_blank:
            cmp         #' '
            beq         @yes
            cmp         #9
            bcc         @no
            cmp         #14
            rts
@yes:
            clc
            rts
@no:
            sec
            rts
; The element just read, for a run by .A (EF_*): C = 1: the run's over before it; else .A = 1 part of it, 2 nothing
el_stops:
            tay
            and         #EF_PARA
            beq         @kind
            lda         el_flags
            and         #TG_BLOCK
            beq         :+
            tya
            and         #EF_BLOCKS
            bne         @kind
            bra         @stops
:
            tya
            and         #EF_BLOCKS
            bne         @stops
@kind:
            tya
            and         #EF_INPUTS
            jsr         el_kind
            cmp         #0
            beq         @stops
            clc
            rts
@stops:
            sec
            rts
; In a paragraph the reader didn't make, at a space or a new line (wr_c): C = 1: there's no more of it but spaces.  Keeps lw_p
pa_ends:
            HERE        wk_at
            stz         wk_nl
            lda         wr_c
            cmp         #LF
            bne         @next
            inc         wk_nl
@next:
            DOCBANK
            lda         (lw_p)
            cmp         #8
            bcc         @token
            cmp         #LF
            beq         @line
            jsr         is_blank
            bcs         @no
@on:
            jsr         lw_get
            bra         @next
@line:
            lda         wk_nl
            bne         @yes
            inc         wk_nl
            bra         @on
@token:
            cmp         #T_LIT
            beq         @no
            HERE        el_pos
            jsr         lw_get
            cmp         #T_BANK
            beq         @bank
            cmp         #T_OPEN
            bne         @yes
            jsr         el_read
            lda         wk_flags
            jsr         el_stops
            bcs         @yes
@no:
            GO          wk_at
            clc
            rts
@bank:
            jsr         wk_bank
            bra         @next
@yes:
            GO          wk_at
            sec
            rts

; The number of the record at wl_num: "[12]" in nb
nb_number:
            lda         wl_num
            sta         ly_p
            lda         wl_num + 1
            sta         ly_p + 1
            lda         ly_ibank
            sta         $00
            ldy         #IR_NUMBER + 1
            lda         (ly_p),y
            tax
            dey
            lda         (ly_p),y
            ldy         #1
            jsr         nb_digits
            lda         #'['
            sta         nb
            lda         #']'
            sta         nb,y
            iny
            sty         nb_n
            rts
; .A/.X in nb from .Y on: .Y past it
nb_digits:
            sta         ly_t
            stx         ly_t + 1
            phy
            ldy         #0
@digit:
            lda         #0                                  ; (By 10; its digits last first)
            ldx         #16
:
            asl         ly_t
            rol         ly_t + 1
            rol
            cmp         #10
            bcc         :+
            sbc         #10
            inc         ly_t
:
            dex
            bne         :--
            ora         #'0'
            pha
            iny
            lda         ly_t
            ora         ly_t + 1
            bne         @digit
            sty         nb_n
            tsx                                             ; (Under them: where they go)
            txa
            clc
            adc         nb_n
            tax
            lda         $0101,x
            tay
            ldx         nb_n
:
            pla
            sta         nb,y
            iny
            dex
            bne         :-
            pla
            rts

; UTF-8's character with the first byte .A, as one of Latin-1's, or something like it; if it isn't UTF-8, .A itself
uc_char:
            sta         wr_c
            HERE        uc_at
            stz         uc_hi
            stz         uc_big
            lda         wr_c
            ldx         #1
            ldy         #$1F
            cmp         #224
            bcc         :+
            inx
            ldy         #$0F
            cmp         #240
            bcc         :+
            inx
            ldy         #$07
:
            stx         uc_more
            sty         uc_lo
            and         uc_lo
            sta         uc_lo
@more:
            jsr         lw_get
            tay
            and         #$C0
            cmp         #$80
            bne         @bad
            ldx         #6
:
            asl         uc_lo
            rol         uc_hi
            rol         uc_big
            dex
            bne         :-
            tya
            and         #$3F
            tsb         uc_lo
            dec         uc_more
            bne         @more
            lda         uc_big
            bne         @other
            lda         uc_hi
            bne         @like
            lda         uc_lo
            cmp         #160
            bcc         @rts
            jmp         wb_add
@bad:
            GO          uc_at
            lda         wr_c
            jmp         wb_add
@like:
            ldy         #0
@try:
            lda         uc_like,y
            ora         uc_like + 1,y
            beq         @other
            lda         uc_like,y
            cmp         uc_lo
            bne         @no
            lda         uc_like + 1,y
            cmp         uc_hi
            beq         @found
@no:
            tya
            clc
            adc         #5
            tay
            bra         @try
@found:
            ldx         #3
:
            lda         uc_like + 2,y
            beq         @rts
            phx
            phy
            jsr         wb_add
            ply
            plx
            iny
            dex
            bne         :-
@rts:
            rts
@other:
            lda         #'?'
            jmp         wb_add

; ---- ~input, in text.  C = 1: what's in it isn't wanted
in_open:
            jsr         el_input
            sta         wl_in
            cmp         #1                                  ; Hidden
            beq         @no
            cmp         #3
            bne         @label
            lda         #'<'
            jsr         wb_add
            clc
            rts
@label:
            jsr         el_body                             ; Is there anything in it?
@next:
            lda         lw_p
            cmp         el_end + 1
            bne         :+
            lda         lw_p + 1
            cmp         el_end + 2
            bne         :+
            lda         lw_bank
            cmp         el_end
            beq         @blank
:
            jsr         lw_token_text
            bcc         @next
            clc
            rts
@blank:
            lda         #$80
            tsb         wl_in
@no:
            sec
            rts
; Past a token, or a blank: C = 1: text there is (or a character)
lw_token_text:
            DOCBANK
            lda         (lw_p)
            cmp         #8
            bcc         :+
            jsr         is_blank
            bcs         @rts
            jsr         lw_get
            clc
@rts:
            rts
:
            cmp         #T_LIT
            beq         @text
            jsr         lw_token
            cmp         #T_OPEN
            bne         @no
            lda         lw_tag                              ; (Its name, and its attributes)
            cmp         #TAG_NAME
            bne         @attr
:
            jsr         lw_get
            cmp         #T_END
            bne         :-
@attr:
            DOCBANK
            lda         (lw_p)
            cmp         #T_ATTR
            bne         @no
            ldx         #2
:
            jsr         lw_get
            cmp         #T_END
            bne         :-
            dex
            bne         :-
            bra         @attr
@no:
            clc
            rts
@text:
            sec
            rts

in_close:
            lda         wl_in
            and         #7
            cmp         #1
            bne         :+
            rts
:
            cmp         #3
            bne         :+
            lda         #'>'
            jmp         wb_add
:
            bit         wl_in
            bmi         :+
            lda         #':'
            jsr         wb_add
            jsr         wk_space
:
            lda         #'['
            jsr         wb_add
            jsr         in_now
            bcs         :+
            rts
:
            stz         el_virtual
            PLACE       el_at, wl_at
            AT_FIND     s_value
            bcs         @none
            lda         wl_in
            and         #7
            cmp         #2
            beq         @check
@char:
            jsr         lw_get
            cmp         #T_END
            beq         @end
            cmp         #T_LIT
            bne         :+
            jsr         lw_get
            bra         @char
:
            tax
            ldy         ly_class,x
            beq         @add
            cpy         #6
            beq         @char
            cpy         #8
            bne         :+
            jsr         uc_char
            bra         @char
:
            lda         #' '
@add:
            jsr         wb_add
            bra         @char
@none:
            lda         wl_in
            and         #7
            cmp         #2
            bne         @end
            lda         #' '
            bra         @mark
@end:
            lda         #']'
            jmp         wb_add
@rts:
            rts
@check:
            jsr         id_read                             ; (NIL, or nothing: it isn't)
            lda         #' '
            ldy         id_len
            beq         @mark
            cpy         #3
            bne         @on
            ldy         id_buf
            cpy         #'n'
            bne         @on
            ldy         id_buf + 1
            cpy         #'i'
            bne         @on
            ldy         id_buf + 2
            cpy         #'l'
            beq         @mark
@on:
            lda         #'x'
@mark:
            jsr         wb_add
            bra         @end

; What the program has in the input wk_act, if it has: C = 0: it's in, and the ]; C = 1: it hasn't
in_now:
            lda         ly_values + 1
            beq         @no
            lda         wk_act
            ldx         wk_act + 1
            beq         @no
            jsr         ib_value
            bcs         @no
            MOVR        in_val, r0
            lda         wl_in
            and         #7
            cmp         #2
            bne         @char
            lda         (r0)
            cmp         #1                                  ; (C = 1: there's something)
            lda         #' '
            bcc         :+
            lda         #'x'
:
            jsr         wb_add
            bra         @end
@char:
            MOVR        r0, in_val
            lda         (r0)
            beq         @end
            inc         in_val
            bne         :+
            inc         in_val + 1
:
            jsr         wb_add
            bra         @char
@end:
            lda         #']'
            jsr         wb_add
            clc
            rts
@no:
            sec
            rts

; ---- What's in a block: its runs of text and its blocks
; The next: C = 1: no more.  e_type: 0 a run, from e_pos on, by e_flags; 1 a block, el_*; 2 a run that's a paragraph: the
; element at e_p's, or (e_virtual) one of no element's.  f_pos is past a block; after a run it's to be set
ent_next:
            GO          f_pos
@level:
            stz         en_para
            lda         f_nlev
            bne         @start
            lda         f_flags
            and         #EF_PARA
            sta         en_para
@start:
            HERE        e_pos
@next:
            DOCBANK
            lda         (lw_p)
            cmp         #8
            bcc         @token
            jsr         is_blank
            bcs         @run
            jsr         lw_get
            lda         en_para                             ; (A paragraph starts with what isn't a space)
            bne         @start
            bra         @next
@run:
            ldx         #0
            lda         en_para
            bne         :+
            lda         f_nlev
            beq         @have
:
            ldx         #2
@have:
            stx         e_type
            stz         e_virtual
            lda         en_para
            sta         e_flags
            lda         f_nlev
            bne         @paragraph
            inc         e_virtual
            lda         f_flags
            and         #EF_INPUTS
            tsb         e_flags
            bra         @from
@paragraph:
            jsr         lev_at
            lda         f_lev,x
            sta         e_p
            lda         f_lev + 1,x
            sta         e_p + 1
            lda         f_lev + 2,x
            sta         e_p + 2
@from:
            PLACE       f_pos, e_pos
            clc
            rts
@token:
            cmp         #T_LIT
            beq         @run
            HERE        el_pos
            jsr         lw_get
            cmp         #T_OPEN
            beq         @open
            cmp         #T_BANK
            bne         @close
            jsr         wk_bank
            jmp         @next
@close:
            lda         f_nlev
            beq         @none
            dec         f_nlev
            jmp         @level
@none:
            PLACE       f_pos, el_pos
            sec
            rts
@open:
            jsr         el_read
            lda         en_para
            beq         @plain
            lda         el_flags
            and         #TG_BLOCK
            beq         @plain
            lda         #1
            jsr         el_kind
            cmp         #0
            beq         @block
            cmp         #2
            beq         @skip
            PLACE       e_pos, el_pos
            PLACE       f_pos, el_pos
            stz         e_type
            lda         #EF_PARA | EF_BLOCKS | EF_INPUTS
            sta         e_flags
            clc
            rts
@plain:
            lda         f_nlev
            bne         :+
            lda         f_flags
            and         #EF_INPUTS
            bra         :++
:
            lda         #0
:
            jsr         el_kind
            cmp         #0
            beq         @block
            cmp         #2
            beq         @skip
            jmp         @run
@skip:
            GO          el_end
            lda         en_para
            beq         :+
            jmp         @start
:
            jmp         @next
@block:
            lda         el_tag
            cmp         #TAG_P
            bne         @one
            lda         f_nlev
            cmp         #4
            bcs         @one
            jsr         p_blocks
            bcc         @one
            inc         f_nlev
            jsr         lev_at
            lda         el_pos
            sta         f_lev,x
            lda         el_pos + 1
            sta         f_lev + 1,x
            lda         el_pos + 2
            sta         f_lev + 2,x
            jsr         el_body
            jmp         @level
@one:
            PLACE       f_pos, el_end
            lda         #1
            sta         e_type
            clc
            rts
lev_at:
            lda         f_nlev
            asl
            adc         f_nlev
            tax
            dex
            dex
            dex
            rts

; The paragraph el_*'s: C = 1: it has a block in it.  Keeps el_*
p_blocks:
            jsr         el_body
            PLACE       ph_at, el_pos
@next:
            DOCBANK
@text:
            lda         (lw_p)
            cmp         #8
            bcc         @token
            inc         lw_p
            bne         @text
            dec         lw_p
            jsr         lw_get
            bra         @next
@token:
            HERE        el_pos
            jsr         lw_get
            cmp         #T_LIT
            beq         @lit
            cmp         #T_BANK
            beq         @bank
            cmp         #T_OPEN
            bne         @none
            jsr         el_read
            lda         #0
            jsr         el_kind
            cmp         #1
            bcc         @have
            GO          el_end
            bra         @next
@lit:
            jsr         lw_get
            bra         @next
@bank:
            jsr         wk_bank
            bra         @next
@none:
            clc
            bra         :+
@have:
            sec
:
            php
            PLACE       el_pos, ph_at
            jsr         el_again
            plp
            rts
; The element at el_pos, read again
el_again:
            GO          el_pos
            jsr         lw_get
            jmp         el_read

; f_pos past the run at e_pos, by e_flags
run_skip:
            GO          e_pos
            lda         e_flags
            sta         wk_flags
@next:
            DOCBANK
            lda         (lw_p)
            cmp         #8
            bcc         @token
            sta         wr_c
            pha
            lda         wk_flags
            and         #EF_BLOCKS
            beq         :+
            pla
            jsr         is_blank
            bcs         @over
            pha
:
            jsr         lw_get
            pla
            cmp         #LF
            bne         @next
            lda         wk_flags
            and         #EF_PARA
            beq         @next
            jsr         pa_ends
            bcc         @next
@over:
            HERE        f_pos
            rts
@token:
            HERE        el_pos
            jsr         lw_get
            cmp         #T_LIT
            beq         @lit
            cmp         #T_BANK
            beq         @bank
            cmp         #T_OPEN
            bne         @here
            jsr         el_read
            lda         wk_flags
            jsr         el_stops
            bcs         @here
            GO          el_end
            bra         @next
@lit:
            jsr         lw_get
            bra         @next
@bank:
            jsr         wk_bank
            jmp         @next
@here:
            PLACE       f_pos, el_pos
            rts

; Where the block is in what's in it, kept, and back there
it_keep:
            ldx         #4
:
            lda         f_pos,x
            sta         sv_it,x
            dex
            bpl         :-
            ldx         #11
:
            lda         f_lev,x
            sta         sv_lev,x
            dex
            bpl         :-
            rts
it_back:
            ldx         #4
:
            lda         sv_it,x
            sta         f_pos,x
            dex
            bpl         :-
            ldx         #11
:
            lda         sv_lev,x
            sta         f_lev,x
            dex
            bpl         :-
            rts

; What ent_next gave, as an element: a run's paragraph
ent_element:
            lda         e_type
            dec
            beq         @rts
            lda         e_virtual
            bne         @none
            PLACE       el_pos, e_p
            jmp         el_again
@none:
            PLACE       el_pos, e_pos
            lda         #TAG_P
            sta         el_tag
            lda         ly_tagf + TAG_P
            sta         el_flags
            lda         #1
            sta         el_virtual
@rts:
            rts

; ---- Frames
fr_push:
            lda         rd_sbank
            sta         $00
            ldx         #FR_SIZE
            lda         f_msize
            ora         f_nlev
            beq         :+
            ldx         #FR_FULL
:
            txa
            tay
            sta         (ly_sp),y
:
.repeat 4
            dey
            lda         fr,y
            sta         (ly_sp),y
.endrepeat
            cpy         #0
            bne         :-
            txa
            sec
            adc         ly_sp
            sta         ly_sp
            bcc         :+
            inc         ly_sp + 1
:
            rts
; (From ly_sp)
fr_pop:
            lda         rd_sbank
            sta         $00
            lda         ly_sp
            bne         :+
            dec         ly_sp + 1
:
            dec         ly_sp
            lda         (ly_sp)
            tay
            eor         #$FF
            sec
            adc         ly_sp
            sta         ly_sp
            bcs         :+
            dec         ly_sp + 1
:
.repeat 4
            dey
            lda         (ly_sp),y
            sta         fr,y
.endrepeat
            cpy         #0
            bne         :-
            rts

; ---- A block's next, at n_x, n_w wide (n_cells: it's a table's row), on the rows from ly_y.  jsr'd with nothing on the
; processor's stack but where the layout goes back to.  OUT: C = 0: ret_top its first row, ly_y past its last; C = 1: it has
; none, and ly_y's as it was
ly_entry:
            lda         e_type
            beq         :+
            jmp         ly_block
:
            MOVR        f_y0, ly_y
            lda         #0
            jsr         st_room
            MOVR        ret_top, ly_y
            GO          e_pos
            lda         n_x
            sta         wr_x
            lda         n_w
            sta         wr_w
            lda         f_sty
            sta         wk_sty
            MOVR        wk_act, f_act
            MOVR        wk_id, f_id
            lda         f_align
            sta         wr_align
            stz         wr_kept
            lda         e_flags
            sta         wk_flags
            jsr         wk_run
            PLACE       f_pos, wk_end
            stz         ret_space
            stz         b_out
            lda         ly_y
            cmp         ret_top
            bne         en_done
            lda         ly_y + 1
            cmp         ret_top + 1
            bne         en_done
            inc         b_out
en_done:
            lda         b_out
            bne         @none
            lda         f_stack
            beq         :+
            sta         f_any
            lda         ret_space
            sta         f_room
:
            clc
            rts
@none:
            MOVR        ly_y, f_y0
            sec
            rts
; Room for what's to be put: .A lines, or what the last one has, if that's more
st_room:
            ldx         f_stack
            beq         st_rts
            ldx         f_any
            beq         st_rts
            cmp         f_room
            bcs         :+
            lda         f_room
:
ly_down:
            clc
            adc         ly_y
            sta         ly_y
            bcc         :+
            inc         ly_y + 1
:
st_rts:
            rts

ly_block:
            lda         ly_sp + 1
            cmp         #$9E
            bcc         @room
            lda         #1                                  ; (Too deep)
            sta         ly_short
            lda         e_type
            dec
            beq         :+
            jsr         run_skip
:
            sec
            rts
@room:
            pla
            sta         n_ret
            pla
            sta         n_ret + 1
            jsr         ent_element
            MOVR        f_y0, ly_y
            jsr         el_look
            jsr         el_mark
            stz         n_has                               ; What its look says
            stz         n_edge
            stz         n_ec
            stz         n_padl
            stz         n_padc
            stz         n_spl
            stz         n_spc
            lda         lk_set
            and         #1 << LP_PAPER
            beq         :+
            inc         n_has
:
            lda         lk_set
            and         #1 << LP_SPACE
            beq         :+
            lda         lk_v + LV_SPACE
            sta         n_spl
            lda         lk_v + LV_SPACE + 1
            sta         n_spc
            bra         :++
:
            lda         el_tag
            cmp         #TAG_HR
            bne         :+
            inc         n_spl
:
            jsr         el_list
            bcs         :+
            stz         n_spl
:
            lda         lk_set
            and         #1 << LP_PAD
            beq         :+
            lda         lk_v + LV_PAD
            sta         n_padl
            lda         lk_v + LV_PAD + 1
            sta         n_padc
:
            bit         lk_set
            bvc         :+                                  ; (LP_EDGE is bit 6)
            lda         #2
            tsb         n_has
            lda         lk_v + LV_EDGE
            sta         n_edge
            beq         :+
            lda         #2
            sta         n_ec
:
            lda         ly_meas
            bne         @wide
            clc                                             ; Is there room for them?
            lda         n_spc
            adc         n_padc
            asl
            adc         n_ec
            adc         #LY_FEW
            cmp         n_w
            beq         @wide
            bcc         @wide
            stz         n_spc
            stz         n_padl
            stz         n_padc
            stz         n_edge
            stz         n_ec
            lda         #2
            trb         n_has
            lda         #1 << (LP_WIDTH - 8)
            trb         lk_set + 1
            lda         lk_set
            and         #1 << LP_SPACE
            bne         @wide
            stz         n_spl
@wide:
            lda         n_w                                 ; Its width
            sec
            sbc         n_spc
            bcc         @one
            sbc         n_spc
            bcc         @one
            bne         :+
@one:
            lda         #1
:
            sta         n_room
            lda         ly_meas
            bne         @inner
            lda         lk_set + 1
            and         #1 << (LP_WIDTH - 8)
            beq         @inner
            lda         lk_v + LV_WIDTH + 2
            ora         lk_v + LV_WIDTH + 3
            bne         @share
            lda         lk_v + LV_WIDTH + 1
            bne         @inner
            lda         lk_v + LV_WIDTH
            cmp         n_room
            bcs         @inner
            sta         n_room
            bra         @inner
@share:
            MOVR        dv_m, lk_v + LV_WIDTH
            MOVR        dv_den, lk_v + LV_WIDTH + 2
            stz         dv_den + 2
            lda         n_room
            jsr         dv_share
            bne         :+
            inc
:
            sta         n_room
@inner:
            lda         n_room
            sec
            sbc         n_ec
            bcc         @least
            sbc         n_padc
            bcc         @least
            sbc         n_padc
            bcc         @least
            bne         :+
@least:
            lda         #1
:
            ldx         ly_meas
            beq         :+
            lda         #255
:
            sta         n_room
            lda         n_spl
            jsr         st_room
            lda         f_sty                               ; (The block round it, and what of it's wanted here)
            sta         n_osty
            MOVR        n_oact, f_act
            lda         f_align
            sta         n_parent
            jsr         fr_push

            MOVR        f_ret, n_ret
            MOVR        f_base, ly_sp
            MOVR        f_top, ly_y
            lda         e_type
            sta         f_type
            lda         n_spl
            sta         f_space
            jsr         lk_marked
            beq         :+
            sta         f_marked
:
            lda         el_tag
            sta         f_tag
            lda         n_has
            sta         f_has
            lda         n_edge
            sta         f_edge
            lda         n_padl
            sta         f_padl
            lda         n_padc
            sta         f_padc
            lda         n_osty
            sta         f_osty
            lda         mk_k
            sta         f_mk
            MOVR        f_mrec, mk_rec
            PLACE       f_mark, rn_top
            lda         ms_max
            sta         f_omax
            stz         ms_max
            stz         ms_last
            stz         f_nlev
            stz         f_msize
            stz         f_any
            stz         f_room
            stz         f_tab
            lda         #1
            sta         f_stack
            stz         f_rule
            lda         lk_set                              ; (LP_RULE is bit 7)
            bpl         :+
            lda         lk_v + LV_RULE
            sta         f_rule
:
            lda         n_room
            sta         f_w
            sta         f_in
            clc
            lda         n_x
            adc         n_spc
            SAT
            sta         f_bx
            ldx         n_edge
            clc
            adc         ly_ecols,x
            SAT
            clc
            adc         n_padc
            SAT
            sta         f_x
            stz         f_align                             ; (A paragraph's is the block's round it, if it has none)
            lda         el_tag
            cmp         #TAG_P
            bne         :+
            lda         n_parent
            sta         f_align
:
            lda         lk_set + 1
            and         #1 << (LP_ALIGN - 8)
            beq         :+
            lda         lk_v + LV_ALIGN
            sta         f_align
:
            MOVR        f_act, n_oact                       ; Its style, and those round it
            lda         mk_k
            dec
            bne         :+
            MOVR        f_act, mk_rec
:
            lda         mk_k
            beq         :+
            lda         mk_own
            beq         :+
            MOVR        f_id, mk_rec                        ; (Else it's the block's round it)
:
            lda         n_osty
            jsr         st_within
            sta         f_sty
            lda         f_edge
            beq         :++
            lda         f_sty
            jsr         st_get
            stz         st_new
            lda         f_edge
            sta         st_new + 1
            lda         lk_v + LV_EDGE + 2
            cmp         #>CO_NONE
            beq         :+
            sta         st_new + 3
            lda         lk_v + LV_EDGE + 1
            sta         st_new + 2
:
            jsr         st_make
            sta         f_esty
:
            lda         f_padl
            ldx         f_edge
            beq         :+
            cpx         #3
            beq         :+
            inc
:
            jsr         ly_down
            MOVR        f_cy, ly_y

            lda         f_tag                               ; What's in it
            cmp         #TAG_HR
            bne         :+
            jmp         bl_rule_all
:
            stz         wr_kept
            MOVR        wk_id, f_id
            lda         f_x
            sta         wr_x
            lda         f_w
            sta         wr_w
            lda         f_tag
            cmp         #TAG_INPUT
            bne         @other
            GO          el_pos
            PLACE       e_pos, el_pos
            lda         n_osty
            sta         wk_sty
            MOVR        wk_act, n_oact
            stz         wr_align
            lda         #EF_ALL | EF_ONE
            bra         @walk
@other:
            lda         f_sty
            sta         wk_sty
            MOVR        wk_act, f_act
            lda         f_align
            sta         wr_align
            lda         lk_set + 1
            and         #1 << (LP_LINES - 8)
            beq         :+
            lda         lk_v + LV_LINES
            sta         wr_kept
:
            lda         f_type
            cmp         #2
            bne         @content
            lda         n_cells
            beq         :+
            lda         wr_kept
            bne         :+
            lda         rd_sbank                            ; (A table's row: its first column)
            sta         $00
            MOVR        ly_p, f_wp
            lda         (ly_p)
            sta         wr_w
:
            GO          e_pos
            lda         e_flags
@walk:
            sta         wk_flags
            jsr         wk_run
            jmp         bl_end
@content:
            jsr         el_body
            lda         #EF_ALL
            ldx         wr_kept
            bne         @walk
            HERE        f_pos
            jsr         el_inside
            sta         f_flags
            lda         n_cells
            sta         f_cells
            beq         :+
            jmp         ct_cells
:
            stz         f_flow
            lda         lk_set + 1
            and         #1 << (LP_FLOW - 8)
            beq         :+
            lda         lk_v + LV_FLOW
            sta         f_flow
:
            lda         #1
            sta         f_gap
            lda         lk_set + 1                          ; (LP_GAP is bit 15)
            bpl         :+
            lda         lk_v + LV_GAP
            ldx         lk_v + LV_GAP + 1
            jsr         least_255
            sta         f_gap
:
            lda         lk_set + 1
            and         #1 << (LP_MARKS - 8)
            beq         :++
            ldx         #8
:
            lda         lk_v + LV_MARKS,x
            sta         f_marks,x
            dex
            bpl         :-
            lda         f_marks
            sta         f_msize
:
            lda         f_flow
            beq         @marks
            cmp         #3
            bne         :+
            stz         f_msize
            jmp         ct_table
:
            ldx         ly_meas
            bne         @marks
            stz         f_msize
            stz         f_n                                 ; Its columns, and its share:
            stz         f_wp
            stz         f_wp + 1
            lda         lk_set + 1
            and         #1 << (LP_COLUMNS - 8)
            beq         :+
            lda         lk_v + LV_COLUMNS
            ldx         lk_v + LV_COLUMNS + 1
            jsr         least_255
            sta         f_n
:
            lda         lk_set + 1
            and         #1 << (LP_SHARE - 8)
            beq         :+
            MOVR        f_wp, lk_v + LV_SHARE
:
            jmp         ct_grid
@marks:
            lda         f_msize
            beq         :+
            jmp         ct_marked
:
            jmp         ct_down
; C = 0: the element whose look is lk_* is a list in a list (or in what's in one): no lines are left above and below it
el_list:
            lda         f_marked
            beq         @no
            jsr         lk_marked
            beq         @no
            clc
            rts
@no:
            sec
            rts
; <> 0 (.A, Z): the look lk_* has marks
lk_marked:
            lda         lk_set + 1
            and         #1 << (LP_MARKS - 8)
            beq         :+
            lda         lk_v + LV_MARKS
:
            rts
; What an element's content is like, for f_flags: .A
el_inside:
            ldx         #0
            lda         el_flags
            and         #TG_HOLDER
            beq         :+
            inx
:
            lda         el_flags
            and         #TG_BLOCK
            bne         :+
            ldx         #EF_INPUTS | EF_PARA
:
            txa
            rts
; .A/.X, 255 at most
least_255:
            cpx         #0
            beq         :+
            lda         #255
:
            rts
; .A of dv_den, dv_m of them: .A (Z)
dv_share:
            stz         dv_num
            stz         dv_num + 1
            stz         dv_num + 2
            ldx         #8
:
            asl         dv_num
            rol         dv_num + 1
            rol         dv_num + 2
            asl
            bcc         :+
            tay
            clc
            lda         dv_num
            adc         dv_m
            sta         dv_num
            lda         dv_num + 1
            adc         dv_m + 1
            sta         dv_num + 1
            bcc         * + 5
            inc         dv_num + 2
            tya
:
            dex
            bne         :--
            ldx         #0                                  ; (255 at most, and seldom)
@next:
            sec
            lda         dv_num
            sbc         dv_den
            tay
            lda         dv_num + 1
            sbc         dv_den + 1
            pha
            lda         dv_num + 2
            sbc         dv_den + 2
            bcc         @done
            sta         dv_num + 2
            pla
            sta         dv_num + 1
            sty         dv_num
            inx
            bra         @next
@done:
            pla
            txa
            rts

; ~hr: a line across
bl_rule_all:
            lda         ly_meas
            beq         :+
            clc
            lda         f_x
            adc         #1
            SAT
            sta         ms_last
            sta         ms_max
            bra         :++
:
            lda         f_x
            sta         r_x
            lda         f_w
            ldx         #'-'
            ldy         f_sty
            jsr         ln_put
:
            lda         #1
            jsr         ly_down
            jmp         bl_end
; .A of the character .X in the style .Y at r_x, last in the row ly_y
ln_put:
            sta         r_len
            sty         r_style
            jsr         r_blank
            phx
            jsr         run_new
            pla
            bcs         :+
            jsr         run_filled
            MOVR        rw_y, ly_y
            jmp         run_last
:
            rts

; ---- What's in it has been put, on the rows from f_cy to ly_y: what goes round it, and back to the block it's in
bl_end:
            stz         b_rows
            stz         b_out
            lda         ly_y
            cmp         f_cy
            bne         :+
            lda         ly_y + 1
            cmp         f_cy + 1
            beq         @empty
:
            inc         b_rows
            lda         f_rule
            beq         :+
            jsr         bl_rule
:
            lda         f_tag
            cmp         #TAG_INPUT
            beq         @round
            lda         f_mk
            beq         @round
            dec
            beq         @number
            lda         ly_meas                             ; Its place
            bne         @round
            lda         f_cy
            ldx         f_cy + 1
            jsr         bl_place
            bra         @round
@number:
            lda         ly_numbers
            beq         @round
            jsr         bl_number
            bra         @round
@empty:
            lda         f_has
            bne         @round
            jmp         @none
@round:
            lda         f_padl
            jsr         ly_down
            lda         ly_meas
            beq         :+
            jsr         bl_measure
            bra         @rows
:
            jsr         bl_dress
@rows:
            lda         ly_y
            cmp         f_top
            bne         @out
            lda         ly_y + 1
            cmp         f_top + 1
            bne         @out
@none:
            inc         b_out
            lda         f_omax
            sta         ms_max
@out:
            MOVR        ret_top, f_top
            lda         f_space
            sta         ret_space
            lda         f_type
            sta         b_rows
            MOVR        n_ret, f_ret
            MOVR        ly_sp, f_base
            jsr         fr_pop
            lda         n_ret + 1
            pha
            lda         n_ret
            pha
            lda         b_rows
            cmp         #2
            bne         :+
            PLACE       f_pos, wk_end
:
            jmp         en_done

; Its place is the row .A/.X
bl_place:
            ldy         ly_y
            phy
            ldy         ly_y + 1
            phy
            sta         ly_y
            stx         ly_y + 1
            lda         f_mrec
            ldx         f_mrec + 1
            jsr         id_row
            pla
            sta         ly_y + 1
            pla
            sta         ly_y
            rts
; Its last row: C = 0: t_most the first column of what's on it, t_room past the last's; C = 1: nothing
bl_last:
            PLACE       fl_mark, f_mark
            sec
            lda         ly_y
            sbc         #1
            sta         rw_y
            lda         ly_y + 1
            sbc         #0
            sta         rw_y + 1
            jsr         row_at
            bcs         @rts
            jsr         row_head
            stz         t_n
@next:
            lda         cu + 2
            beq         @end
            jsr         run_at
            jsr         run_since
            bcc         @on
            ldy         #RN_X
            lda         (ly_p),y
            ldx         t_n
            bne         :+
            sta         t_most
            inc         t_n
:
            iny
            clc
            adc         (ly_p),y
            SAT
            sta         t_room
@on:
            jsr         run_next
            PLACE       cu, nx
            bra         @next
@end:
            lda         t_n
            cmp         #1
            rol
            eor         #1
            lsr
@rts:
            rts
; A line under its last row, as wide as what's on it
bl_rule:
            lda         ly_meas
            beq         :+
            lda         ms_last
            beq         @rts
            bra         @down
:
            jsr         bl_last
            bcs         @rts
            lda         t_most
            sta         r_x
            sec
            lda         t_room
            sbc         t_most
            ldx         f_rule
            ldy         f_sty
            jsr         ln_put
@down:
            lda         #1
            jmp         ly_down
@rts:
            rts
; Its number after its last row
bl_number:
            MOVR        wl_num, f_mrec
            jsr         nb_number
            lda         ly_meas
            beq         @draw
            lda         ms_last
            cmp         f_x
            bcs         :+
            lda         f_x
:
            clc
            adc         nb_n
            SAT
            sta         ms_last
            cmp         ms_max
            bcc         @rts
            sta         ms_max
@rts:
            rts
@draw:
            jsr         bl_last
            lda         t_room
            bcc         :+
            lda         f_x
:
            sta         r_x
            lda         nb_n
            sta         r_len
            LDR         r_p, nb
            lda         f_osty
            sta         r_style
            MOVR        r_act, f_mrec
            MOVR        r_id, f_id
            stz         cr_on
            lda         ly_y
            bne         :+
            dec         ly_y + 1
:
            dec         ly_y
            jsr         run_put
            stz         cr_on
            lda         #1
            jmp         ly_down

; How far to the right it goes, and its last row
bl_measure:
            lda         ms_max                              ; (Its content's width)
            sec
            sbc         f_x
            bcs         :+
            lda         #0
:
            clc
            adc         f_padc
            SAT
            clc
            adc         f_padc
            SAT
            ldx         f_edge
            clc
            adc         ly_ecolumns,x
            SAT
            clc
            adc         f_bx
            SAT
            tay                                             ; (With an edge, or a paper)
            ldx         f_edge
            beq         @none
            cpx         #3
            beq         @bar
            lda         #1
            phy
            jsr         ly_down
            ply
@all:
            sty         ms_last
            sty         ms_max
            bra         @most
@none:
            lda         f_has
            lsr
            bcs         @all
            lda         f_padl
            beq         @most
            stz         ms_last
            bra         @most
@bar:
            lda         f_has
            lsr
            bcs         @all
            clc
            lda         f_bx
            adc         #1
            SAT
            cmp         ms_max
            bcc         :+
            sta         ms_max
:
            ldx         f_padl
            bne         :+
            cmp         ms_last
            bcc         @most
:
            sta         ms_last
@most:
            lda         f_omax
            cmp         ms_max
            bcc         :+
            sta         ms_max
:
            rts

; Its paper and its edge
bl_dress:
            lda         f_has
            lsr
            bcs         :+
            lda         f_edge
            bne         :+
            rts
:
            PLACE       fl_mark, f_mark
            clc                                             ; (What's in the edge: from fl_x on, t_sum wide)
            lda         f_in
            adc         f_padc
            SAT
            clc
            adc         f_padc
            SAT
            sta         t_sum
            clc
            lda         f_bx
            ldx         f_edge
            beq         :+
            adc         #1
            SAT
:
            sta         fl_x
            cpx         #3
            bne         :+
            clc
            adc         #1
            SAT
            sta         fl_x
:
            clc
            adc         t_sum
            SAT
            sta         fl_to
            lda         f_has                               ; Its gaps filled: it has a paper, or they act
            and         #1
            bne         :+
            lda         ly_room
            beq         :+
            lda         f_act + 1
:
            sta         fl_fill
            beq         :+
            lda         f_sty
            jsr         st_get
            stz         st_new
            stz         st_new + 1
            jsr         st_make
            sta         fl_style
:
            MOVR        t_y, f_top
            lda         f_edge
            beq         @rows
            cmp         #3
            beq         @rows
            jsr         bl_across
            inc         t_y
            bne         @rows
            inc         t_y + 1
@rows:
            lda         t_y
            cmp         ly_y
            bne         @row
            lda         t_y + 1
            cmp         ly_y + 1
            beq         @end
@row:
            MOVR        rw_y, t_y
            cmp         #>LY_ROWS
            bcs         @end
            lda         fl_fill
            beq         :+
            jsr         fill_row
:
            ldx         f_edge
            beq         @next
            cpx         #3
            bne         @sides
            lda         fl_fill
            beq         :+
            clc
            lda         f_bx
            adc         #1
            SAT
            ldx         #' '
            ldy         fl_style
            jsr         ch_before
:
            jsr         @left
            bra         @next
@sides:
            jsr         @left
            lda         fl_to
            sta         r_x
            lda         #1
            sta         r_len
            lda         f_esty
            sta         r_style
            jsr         run_new
            bcs         @next
            lda         #'|'
            jsr         run_filled
            MOVR        rw_y, t_y
            jsr         run_last
@next:
            inc         t_y
            beq         * + 5
            jmp         @rows
            inc         t_y + 1
            jmp         @rows
@end:
            lda         f_edge
            beq         @rts
            cmp         #3
            beq         @rts
            jsr         bl_across
            lda         #1
            jmp         ly_down
@rts:
            rts
@left:
            lda         f_bx
            ldx         #'|'
            ldy         f_esty
; The character .X at .A in the style .Y, before what the block has on the row t_y
ch_before:
            sta         r_x
            sty         r_style
            lda         #1
            sta         r_len
            jsr         r_blank
            phx
            jsr         run_new
            pla
            bcs         :+
            jsr         run_filled
            MOVR        rw_y, t_y
            jmp         run_before
:
            rts
; The line across the top, or the bottom, on the row t_y
bl_across:
            jsr         r_blank
            lda         f_bx
            sta         r_x
            clc
            lda         t_sum
            adc         #2
            SAT
            sta         r_len
            sta         t_n
            lda         f_esty
            sta         r_style
            jsr         run_new
            bcs         @rts
            lda         #'-'
            ldx         f_edge
            cpx         #2
            bne         :+
            lda         #'='
:
            jsr         run_filled
            lda         #'+'
            sta         (ly_p)
            ldy         t_n                                 ; (Its other corner, if it's all there)
            dey
            cpy         r_len
            bcs         :+
            sta         (ly_p),y
:
            MOVR        rw_y, t_y
            jmp         run_last
@rts:
            rts
; The gaps in what the block has on the row rw_y, from fl_x to fl_to, filled with spaces in fl_style
fill_row:
            jsr         row_at
            bcc         * + 5
            jmp         @rts
            jsr         row_head
            stz         pv + 2
            jsr         r_blank
            lda         fl_style
            sta         r_style
            lda         fl_x
            sta         fl_at
@next:
            lda         cu + 2
            beq         @tail
            jsr         run_at
            jsr         run_since
            bcc         @on
            ldy         #RN_X
            lda         (ly_p),y
            cmp         fl_at
            beq         @from
            bcc         @from
            sbc         fl_at
            sta         r_len
            lda         fl_at
            sta         r_x
            jsr         run_new
            bcs         :+
            lda         #' '
            jsr         run_filled
            jsr         run_between
:
            jsr         run_at
@from:
            ldy         #RN_X
            clc
            lda         (ly_p),y
            iny
            adc         (ly_p),y
            SAT
            sta         fl_at
@on:
            jsr         run_next
            PLACE       pv, cu
            PLACE       cu, nx
            bra         @next
@tail:
            sec
            lda         fl_to
            sbc         fl_at
            beq         @rts
            bcc         @rts
            sta         r_len
            lda         fl_at
            sta         r_x
            jsr         run_new
            bcs         @rts
            lda         #' '
            jsr         run_filled
            jmp         run_last
@rts:
            rts

.segment "RODATA"
ly_ecols:   .byte       0, 1, 1, 2                          ; An edge's columns, on the left, and in all
ly_ecolumns: .byte      0, 2, 2, 2
.code

; ---- What's in a block, by its flow
ct_done:
            lda         f_base + 1
            cmp         #$80
            bne         @block
            lda         f_base
            bne         @block
            lda         f_ret + 1
            pha
            lda         f_ret
            pha
            rts
@block:
            jmp         bl_end

; One under another, with their marks, if it has them
ct_marked:
            cmp         #$FF
            bne         @size
            jsr         it_keep                             ; (Numbers: as wide as the last one's)
            stz         f_num
            stz         f_num + 1
@count:
            jsr         ent_next
            bcs         @counted
            lda         e_type
            beq         :+
            inc         f_num
            bne         :+
            inc         f_num + 1
:
            lda         e_type
            dec
            beq         @count
            jsr         run_skip
            bra         @count
@counted:
            jsr         it_back
            lda         f_num
            ldx         f_num + 1
            ldy         #2
            jsr         nb_digits
            sty         f_msize
            stz         f_num
            stz         f_num + 1
@size:
            lda         ly_meas
            bne         ct_down
            sec
            lda         f_w
            sbc         f_msize
            bcc         @no
            cmp         #LY_FEW
            bcs         ct_down
@no:
            stz         f_msize
ct_down:
            lda         #1
            sta         f_stack
@next:
            jsr         ent_next
            bcc         :+
            jmp         ct_done
:
            clc
            lda         f_x
            adc         f_msize
            SAT
            sta         n_x
            sec
            lda         f_w
            sbc         f_msize
            sta         n_w
            stz         n_cells
            lda         e_type
            sta         f_pc
            ldx         f_tab
            beq         @put
            dec
            bmi         @put                                ; (Not a row: a run, or a line across)
            bne         :+
            lda         el_tag
            cmp         #TAG_HR
            beq         @put
:
            inc         n_cells
@put:
            lda         f_msize
            beq         :+
            PLACE       f_emark, rn_top
:
            jsr         ly_entry
            bcs         @next
            lda         f_msize
            beq         @next
            lda         f_pc
            beq         @next
            jsr         ct_mark
            bra         @next
ct_mark:
            lda         ly_meas
            beq         @draw
            clc
            lda         f_x
            adc         f_msize
            SAT
            cmp         ms_max
            bcc         @rts
            sta         ms_max
@rts:
            rts
@draw:
            lda         f_x
            sta         r_x
            lda         f_msize
            sta         r_len
            lda         f_sty
            sta         r_style
            jsr         r_blank
            jsr         run_new
            bcs         @rts
            clc
            lda         ly_p
            adc         #RN_TEXT
            sta         ly_p
            bcc         :+
            inc         ly_p + 1
:
            lda         f_marks
            cmp         #$FF
            beq         @number
            ldy         r_len
:
            lda         f_marks,y
            dey
            sta         (ly_p),y
            bne         :-
            bra         @put
@number:
            inc         f_num
            bne         :+
            inc         f_num + 1
:
            lda         f_num
            ldx         f_num + 1
            ldy         #0
            jsr         nb_digits
            lda         #'.'
            sta         nb,y
            iny
            lda         #' '
            sta         nb,y
            iny
            sty         nb_n
            ldy         #0
            sec
            lda         f_msize
            sbc         nb_n
            tax
            beq         @digits
:
            lda         #' '
            cpy         r_len
            bcs         @put
            sta         (ly_p),y
            iny
            dex
            bne         :-
@digits:
            cpy         r_len
            bcs         @put
            lda         nb,x
            sta         (ly_p),y
            iny
            inx
            cpx         nb_n
            bne         @digits
@put:
            MOVR        rw_y, ret_top
            PLACE       fl_mark, f_emark
            jmp         run_before

; Side by side: a table's row, in its columns' widths
ct_cells:
            stz         f_stack
            stz         f_i
            MOVR        f_ty, ly_y
            MOVR        f_ym, ly_y
            lda         f_x
            sta         f_cx
@next:
            lda         f_i
            cmp         #LY_COLS
            bcs         @end
            jsr         ent_next
            bcs         @end
            jsr         ct_column
            jsr         ly_entry
            jsr         ct_after
            bra         @next
@end:
            MOVR        ly_y, f_ym
            jmp         ct_done
; The next column's: n_x, n_w, from the first row on
ct_column:
            lda         rd_sbank
            sta         $00
            MOVR        ly_p, f_wp
            ldy         f_i
            lda         (ly_p),y
            sta         n_w
            lda         f_cx
            sta         n_x
            stz         n_cells
            MOVR        ly_y, f_ty
            rts
; ... after it (C = 1: nothing was put): the lowest row, and on to the next
ct_after:
            bcs         :+
            lda         f_ym
            cmp         ly_y
            lda         f_ym + 1
            sbc         ly_y + 1
            bcs         :+
            MOVR        f_ym, ly_y
:
            lda         rd_sbank
            sta         $00
            MOVR        ly_p, f_wp
            ldy         f_i
            clc
            lda         (ly_p),y
            adc         f_cx
            SAT
            clc
            adc         f_gap
            SAT
            sta         f_cx
            inc         f_i
            rts

; Across, or a grid
ct_plain:
            stz         f_any
            jmp         ct_down
ct_grid:
            MOVR        t_share, f_wp
            lda         f_flow
            cmp         #2
            bne         @across
            lda         f_n
            bne         @columns
            lda         #2
            bra         @columns
@across:
            jsr         it_keep
            stz         f_n
@count:
            jsr         ent_next
            bcs         @counted
            inc         f_n
            lda         f_n
            cmp         #16
            bcs         @counted
            lda         e_type
            dec
            beq         @count
            jsr         run_skip
            bra         @count
@counted:
            jsr         it_back
            lda         f_n
            bne         @columns
            jmp         ct_done
@columns:
            sta         f_n
            cmp         #16
            bcs         ct_plain
            lda         f_w
            cmp         #LY_LEAST
            bcc         ct_plain
            sta         t_room
            ldx         f_n                                 ; What there's to share
@gap:
            dex
            beq         :+
            sec
            lda         t_room
            sbc         f_gap
            bcc         ct_plain
            sta         t_room
            bra         @gap
:
            stz         dv_den                              ; All the shares
            stz         dv_den + 1
            stz         dv_den + 2
            stz         t_n
@all:
            jsr         gr_share
            clc
            lda         dv_den
            adc         dv_m
            sta         dv_den
            lda         dv_den + 1
            adc         dv_m + 1
            sta         dv_den + 1
            bcc         :+
            inc         dv_den + 2
:
            inc         t_n
            lda         t_n
            cmp         f_n
            bne         @all
            MOVR        f_wp, ly_sp
            clc
            lda         ly_sp
            adc         #16
            sta         ly_sp
            bcc         :+
            inc         ly_sp + 1
:
            stz         t_n
            lda         t_room
            sta         t_sum                               ; (What's left over)
@width:
            jsr         gr_share
            lda         t_room
            jsr         dv_share
            sta         dv_q
            jsr         tb_at
            ldy         t_n
            lda         dv_q
            sta         (ly_p),y
            sec
            lda         t_sum
            sbc         dv_q
            sta         t_sum
            inc         t_n
            lda         t_n
            cmp         f_n
            bne         @width
            ldy         #0
@over:
            lda         (ly_p),y
            cpy         t_sum
            bcs         :+
            inc
            sta         (ly_p),y
:
            cmp         #LY_LEAST
            bcs         :+
            jmp         ct_plain
:
            iny
            cpy         f_n
            bne         @over
            stz         f_stack
            stz         f_any
@line:
            jsr         it_keep                             ; The room it's to have
            stz         f_groom
            stz         f_i
@room:
            jsr         ent_next
            bcs         @roomed
            jsr         ent_space
            cmp         f_groom
            bcc         :+
            sta         f_groom
:
            inc         f_i
            lda         f_i
            cmp         f_n
            bne         @room
@roomed:
            lda         f_i
            bne         :+
            jmp         ct_done
:
            jsr         it_back
            MOVR        f_start, ly_y
            lda         f_any
            beq         :++
            lda         f_groom
            cmp         f_room
            bcs         :+
            lda         f_room
:
            jsr         ly_down
:
            MOVR        f_ty, ly_y
            MOVR        f_ym, ly_y
            lda         f_x
            sta         f_cx
            stz         f_i
@next:
            jsr         ent_next
            bcs         @end
            jsr         ct_column
            jsr         ly_entry
            jsr         ct_after
            lda         f_i
            cmp         f_n
            bne         @next
@end:
            lda         f_ym
            cmp         f_ty
            bne         :+
            lda         f_ym + 1
            cmp         f_ty + 1
            bne         :+
            MOVR        ly_y, f_start
            jmp         @line
:
            MOVR        ly_y, f_ym
            lda         #1
            sta         f_any
            lda         f_groom
            sta         f_room
            jmp         @line
; The share of the column t_n: dv_m
gr_share:
            lda         #1
            sta         dv_m
            stz         dv_m + 1
            lda         t_share + 1
            beq         @rts
            sta         ly_p + 1
            lda         t_share
            sta         ly_p
            lda         lk_bank
            sta         $00
            lda         t_n
            asl
            cmp         (ly_p)
            bcs         @rts
            tay
            iny
            lda         (ly_p),y
            sta         dv_m
            iny
            lda         (ly_p),y
            sta         dv_m + 1
@rts:
            rts
; The room that what ent_next gave is to have: .A lines; and past it
ent_space:
            lda         e_type
            beq         @run
            jsr         ent_element
            jsr         el_look
            ldx         #0
            lda         el_tag
            cmp         #TAG_HR
            bne         :+
            inx
:
            lda         lk_set
            and         #1 << LP_SPACE
            beq         :+
            ldx         lk_v + LV_SPACE
:
            jsr         el_list
            bcs         :+
            ldx         #0
:
            txa
            ldx         e_type
            dex
            beq         @rts
            pha
            jsr         run_skip
            pla
@rts:
            rts
@run:
            jsr         run_skip
            lda         #0
            rts

; A table: each column as wide as what's in it, if there's room; if not, the widest are cut down till there is
ct_table:
            MOVR        f_wp, ly_sp
            lda         rd_sbank
            sta         $00
            ldy         #LY_COLS - 1
            lda         #0
:
            sta         (ly_sp),y
            dey
            bpl         :-
            clc
            lda         ly_sp
            adc         #LY_COLS
            sta         ly_sp
            bcc         :+
            inc         ly_sp + 1
:
            PLACE       f_start, f_pos
            lda         ly_meas
            sta         f_was
            lda         ms_max
            sta         f_tmax
            MOVR        f_ty, ly_y
            stz         f_n
            lda         #1
            sta         ly_meas
@row:
            jsr         ent_next
            bcc         :+
            jmp         @measured
:
            inc         f_any
            bne         :+
            inc         f_any
:
            lda         e_type
            bne         :+
            jsr         run_skip
            bra         @row
:
            dec
            bne         @one
            lda         el_tag
            cmp         #TAG_HR
            beq         @row
            jsr         el_body
            HERE        n_pos
            jsr         el_inside
            sta         n_flags
            jsr         fr_push
            PLACE       f_pos, n_pos
            lda         n_flags
            sta         f_flags
            lda         #0
            bra         @cells
@one:
            jsr         fr_push                             ; (Text alone is its one cell)
            lda         #1
@cells:
            sta         f_groom
            stz         f_nlev
            stz         f_i
            stz         f_stack
            stz         f_msize
            stz         f_pc
            bne         @run
@cell:
            jsr         ent_next
            bcs         @ended
            stz         f_pc
            lda         e_type
            beq         @measure
            jsr         ent_element
            jsr         el_look
            lda         lk_set
            and         #1 << LP_PAD
            beq         @measure
            lda         lk_v + LV_PAD + 1
            sta         f_pc
            bra         @measure
@run:
            stz         e_type
@measure:
            stz         n_x
            lda         #255
            sta         n_w
            stz         n_cells
            stz         ms_max
            stz         ms_last
            jsr         ly_entry
            clc
            lda         ms_max
            adc         f_pc
            SAT
            bne         :+
            inc
:
            ldy         f_i
            cpy         #LY_COLS
            bcs         :++
            pha
            lda         rd_sbank
            sta         $00
            MOVR        ly_p, f_wp
            pla
            cmp         (ly_p),y
            bcc         :+
            sta         (ly_p),y
:
            inc         f_i
:
            lda         f_groom
            beq         @cell
@ended:
            lda         f_i
            sta         t_n
            PLACE       n_pos, f_pos
            lda         f_groom
            sta         n_flags
            jsr         fr_pop
            lda         n_flags                             ; (On after a run's)
            beq         :+
            PLACE       f_pos, n_pos
:
            lda         t_n
            cmp         f_n
            bcc         :+
            sta         f_n
:
            jmp         @row
@measured:
            lda         f_was
            sta         ly_meas
            lda         f_tmax
            sta         ms_max
            stz         ms_last
            MOVR        ly_y, f_ty
            lda         f_any
            bne         :+
            jmp         ct_done
:
            jsr         tb_gaps
            lda         ly_meas
            beq         @fit
            lda         #255                                ; (For a table round this one, its width is all that's wanted)
            sta         t_most
            jsr         tb_sum
            clc
            lda         t_sum
            adc         t_gaps
            tay
            lda         t_sum + 1
            adc         t_gaps + 1
            beq         :+
            ldy         #255
:
            tya
            clc
            adc         f_x
            SAT
            sta         ms_last
            cmp         ms_max
            bcc         :+
            sta         ms_max
:
            lda         #1
            jsr         ly_down
            jmp         ct_done
@fit:
            sec                                             ; The room there is for the columns: one each, at least
            lda         f_w
            sbc         t_gaps
            tax
            lda         #0
            sbc         t_gaps + 1
            bcs         :+
            ldx         #0
:
            cpx         f_n
            bcs         :+
            ldx         f_n
:
            stx         t_room
            lda         #1                                  ; The widest
            sta         t_most
            ldy         f_n
            beq         @cut
            jsr         tb_at
:
            dey
            lda         (ly_p),y
            cmp         t_most
            bcc         :+
            sta         t_most
:
            cpy         #0
            bne         :--
@most:
            jsr         tb_sum
            lda         t_sum + 1
            bne         :+
            lda         t_room
            cmp         t_sum
            bcs         @cut
:
            lda         t_most
            cmp         #2
            bcc         @cut
            dec         t_most
            bra         @most
@cut:
            jsr         tb_at
            ldy         #LY_COLS - 1
:
            lda         (ly_p),y
            cmp         t_most
            bcc         :+
            lda         t_most
            sta         (ly_p),y
:
            dey
            bpl         :--
            PLACE       f_pos, f_start
            stz         f_nlev
            stz         f_any
            stz         f_room
            inc         f_tab
            jmp         ct_down
tb_at:
            lda         rd_sbank
            sta         $00
            MOVR        ly_p, f_wp
            rts
; The gaps between the columns, all of them
tb_gaps:
            stz         t_gaps
            stz         t_gaps + 1
            ldx         f_n
            beq         @rts
@next:
            dex
            beq         @rts
            clc
            lda         t_gaps
            adc         f_gap
            sta         t_gaps
            bcc         @next
            inc         t_gaps + 1
            bra         @next
@rts:
            rts
; The columns' widths, each t_most at most: t_sum
tb_sum:
            jsr         tb_at
            stz         t_sum
            stz         t_sum + 1
            ldy         f_n
            beq         @rts
@next:
            dey
            lda         (ly_p),y
            cmp         t_most
            bcc         :+
            lda         t_most
:
            clc
            adc         t_sum
            sta         t_sum
            bcc         :+
            inc         t_sum + 1
:
            cpy         #0
            bne         @next
@rts:
            rts
.popseg
