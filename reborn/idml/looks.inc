; ****************************************************************************
; looks.inc - a document's looks (docs/design/idml.md, part 3), after common.inc: the ~look and ~palette elements read once, each
; value worked out, for look.inc to look up.  It does what danlang's lib/looks.dl does (tests/idml).
;   looks_new           The first looks, and no others.  OUT: C = 0; or C = 1, .A = E_NOMEM: no bank
;   looks_add           Those of the document read last (id_bank) taken into them: in its metadata, or anywhere if it has none
;   looks_wanted        .A = n (0, 1 ...).  OUT: C = 0: lw_val, lw_vlen: the SURF of its nth ~looks; C = 1: no more
; They're in one bank of the task's (lk_bank; the first looks, ready made, in another, lk_base): its head, records of LR_SIZE bytes
; from low up, and strings (names, colours, shares), each once, from $A000 down.  What there's no more room for is passed over, like a value that isn't one; so are a
; value past 255 characters, a share of more than 32 and a name of more than NAME_MAX.
; A name's an element's tag, or a string's address.  A colour's its number (0-255), CO_DEFAULT, or the address of its text
; (a palette's name, or #rrggbb).

.pushseg
; ---- The first looks, as the reader's tokens
.segment "RODATA"
.macro LOOK_A key, value
.ifnblank key
            .byte       T_ATTR, key, T_END, value, T_END
.endif
.endmacro
.macro LOOK_1 tag, a1, v1, a2, v2, a3, v3, a4, v4, a5, v5, a6, v6
            .byte       T_OPEN, tag, 0, 0, 0
            LOOK_A      a1, v1
            LOOK_A      a2, v2
            LOOK_A      a3, v3
            LOOK_A      a4, v4
            LOOK_A      a5, v5
            LOOK_A      a6, v6
            .byte       T_CLOSE
.endmacro
.macro LOOK name, a1, v1, a2, v2, a3, v3, a4, v4, a5, v5
            LOOK_1      TAG_LOOK, "name", name, a1, v1, a2, v2, a3, v3, a4, v4, a5, v5
.endmacro
lk_first:
            LOOK        "idml", "kind", "block"
            LOOK        "document", "kind", "block"
            LOOK        "p", "kind", "block", "space", "1"
            LOOK        "h1", "kind", "block", "space", "1", "text", "bold", "ink", "accent", "rule", "="
            LOOK        "h2", "kind", "block", "space", "1", "text", "bold", "ink", "accent", "rule", "-"
            LOOK        "h3", "kind", "block", "space", "1", "text", "bold", "ink", "accent"
            LOOK        "h4", "kind", "block", "space", "1", "text", "bold"
            LOOK        "h5", "kind", "block", "space", "1", "text", "underline"
            LOOK        "h6", "kind", "block", "space", "1", "text", "dim"
            LOOK        "pre", "kind", "block", "space", "1", "lines", "kept"
            LOOK        "code", "like", "pre"
            LOOK        "quote", "kind", "block", "space", "1", "edge", "bar quiet"
            LOOK        "list", "kind", "block", "space", "1", "marks", "* "
            LOOK        "steps", "like", "list", "marks", "number"
            LOOK        "item", "kind", "block"
            LOOK        "form", "kind", "block", "space", "1"
            LOOK        "table", "kind", "block", "space", "1", "flow", "table", "gap", "2"
            LOOK        "row", "kind", "block"
            LOOK        "cell", "kind", "block"
            LOOK        "head", "like", "cell", "text", "bold"
            LOOK        "metadata", "kind", "none"
            LOOK        "title", "like", "metadata"
            LOOK        "palette", "like", "metadata"
            LOOK        "look", "like", "metadata"
            LOOK        "looks", "like", "metadata"
            LOOK        "b", "text", "bold"
            LOOK        "dim", "text", "dim"
            LOOK        "i", "text", "italic"
            LOOK        "u", "text", "underline"
            LOOK        "blink", "text", "blink"
            LOOK        "rev", "text", "reverse"
            LOOK        "hide", "text", "hidden"
            LOOK        "s", "text", "strike"
            LOOK        "link", "text", "underline", "ink", "link"
            LOOK        "link", "when", "visited", "ink", "quiet"
            LOOK        "link", "when", "chosen", "text", "reverse"
            LOOK        "input", "when", "chosen", "text", "reverse"
            LOOK_1      TAG_PALETTE, "ink", "default", "paper", "default", "link", "bright-cyan", "accent", "bright-yellow", "quiet", "bright-black", "alarm", "bright-red"
            .byte       T_DONE

; Words, each list to an empty one
lk_props:   .byte       "text", 0, "ink", 0, "paper", 0, "kind", 0, "space", 0, "pad", 0, "edge", 0, "rule", 0, "width", 0, "align", 0
            .byte       "lines", 0, "marks", 0, "flow", 0, "share", 0, "columns", 0, "gap", 0, "name", 0, "like", 0, "when", 0, 0
LK_NAMED    = LP_COUNT                                      ; (name's)
lk_states:  .byte       "narrow", 0, "plain", 0, "visited", 0, "chosen", 0, "pressed", 0, 0
lk_texts:   .byte       "bold", 0, "dim", 0, "italic", 0, "underline", 0, "blink", 0, "reverse", 0, "hidden", 0, "strike", 0, "plain", 0, 0
lk_kinds:   .byte       "block", 0, "inline", 0, "none", 0, 0
lk_edges:   .byte       "none", 0, "line", 0, "double", 0, "bar", 0, 0
lk_aligns:  .byte       "left", 0, "centre", 0, "right", 0, 0
lk_lines:   .byte       "wrap", 0, "kept", 0, 0
lk_marks:   .byte       "none", 0, "number", 0, 0
lk_flows:   .byte       "down", 0, "across", 0, "grid", 0, "table", 0, 0
lk_ansi:    .byte       "black", 0, "red", 0, "green", 0, "yellow", 0, "blue", 0, "magenta", 0, "cyan", 0, "white", 0, "bright-black", 0
            .byte       "bright-red", 0, "bright-green", 0, "bright-yellow", 0, "bright-blue", 0, "bright-magenta", 0, "bright-cyan", 0
            .byte       "bright-white", 0, "default", 0, 0
lk_do:      .addr       lp_text, lp_colour, lp_colour, lp_kind, lp_space, lp_pad, lp_edge, lp_rule, lp_width, lp_align, lp_lines, lp_marks
            .addr       lp_flow, lp_share, lp_columns, lp_gap
lk_bits:    .byte       1, 2, 4, 8, 16, 32, 64, 128

.code
; ---- The set
looks_new:
            lda         lk_base
            beq         @first
            ldy         lk_bank
            jsr         lk_copy
            clc
@rts:
            rts
@first:                                                     ; Made once ...
            lda         lk_bank
            bne         :+
            jsr         ib_onebank
            bcs         @rts
            sta         lk_bank
:
            sta         $00
            ldx         #0
:
            stz         $8000,x
            inx
            cpx         #<LK_FIRST
            bne         :-
            lda         #<LK_FIRST
            sta         LK_LOW
            lda         #>LK_FIRST
            sta         LK_LOW + 1
            lda         #$A0
            sta         LK_HIGH + 1
            LDR         lw_p, lk_first
            lda         #1
            sta         lw_rom
            lda         #$FF
            sta         lw_want
            jsr         lw_inside
            jsr         ib_onebank                          ; ... and kept (without a bank for that, made each time)
            bcs         @made
            sta         lk_base
            tay
            lda         lk_bank
            jsr         lk_copy
@made:
            clc
            rts

; The bank .A's looks into the bank .Y: the pages they use, through lw_val
lk_copy:
            sta         lk_from
            sty         lk_to
            sta         $00
            ldx         LK_LOW + 1
            stx         lk_c
            ldx         LK_HIGH + 1
            stx         lk_c + 1
            stz         lk_p
            lda         #$80
@page:
            sta         lk_p + 1
            ldy         lk_from
            sty         $00
            ldy         #0
:
            lda         (lk_p),y
            sta         lw_val,y
            iny
            bne         :-
            lda         lk_to
            sta         $00
:
            lda         lw_val,y
            sta         (lk_p),y
            iny
            bne         :-
            lda         lk_p + 1                            ; (From the records' last page on to the strings' first)
            cmp         lk_c
            bne         :+
            cmp         lk_c + 1
            bcs         :+
            lda         lk_c + 1
            bra         @next
:
            inc
@next:
            cmp         #$A0
            bne         @page
            rts

looks_wanted:
            sta         lw_want
            bra         lw_document
looks_add:
            lda         #$FF
            sta         lw_want
; In each metadata; or in it all, if there's none.  OUT: C = 0: the ~looks counted to is found
lw_document:
            stz         lw_rom
            stz         lw_any
            jsr         lw_begin
@next:
            jsr         lw_token
            beq         @done
            cmp         #T_OPEN
            bne         @next
            lda         lw_tag
            cmp         #TAG_METADATA
            bne         @next
            inc         lw_any
            bne         :+
            inc         lw_any
:
            ldx         #2                                  ; (Any in it are looked for too, after it)
:
            lda         lw_p - 1,x
            sta         lw_save,x
            dex
            bne         :-
            lda         lw_bank
            sta         lw_save
            jsr         lw_inside
            bcc         @rts
            lda         lw_save
            ldx         lw_save + 1
            ldy         lw_save + 2
            jsr         lw_go
            bra         @next
@done:
            lda         lw_any
            bne         @no
            jsr         lw_begin
            bra         lw_inside
@no:
            sec
@rts:
            rts

; What's in an element, from after its T_OPEN to its end, or to the document's.  OUT: C = 0: the ~looks counted to is found
lw_inside:
            lda         #1
            sta         lw_depth
@next:
            jsr         lw_token
            beq         @end
            cmp         #T_CLOSE
            beq         @close
            cmp         #T_OPEN
            bne         @next
            inc         lw_depth
            lda         lw_tag
            bit         lw_want
            bpl         @want
            cmp         #TAG_LOOK
            beq         @look
            cmp         #TAG_PALETTE
            bne         @next
            jsr         lk_colours
            bra         @over
@look:
            jsr         lk_define
@over:
            lda         lw_rom                              ; (What else is in it isn't looked at)
            bne         @next
            dec         lw_depth
            lda         lw_end
            ldx         lw_end + 1
            ldy         lw_end + 2
            jsr         lw_go
            bra         @next
@close:
            dec         lw_depth
            bne         @next
@end:
            sec
            rts
@want:
            cmp         #TAG_LOOKS
            bne         @next
@attr:
            jsr         lw_attr
            bcs         @next
            ldx         #4                                  ; (Its first surf:)
:
            lda         rd_name,x
            cmp         @surf,x
            bne         @attr
            dex
            bpl         :-
            lda         lw_long
            bne         @next
            lda         lw_vlen
            beq         @next
            lda         lw_want
            beq         @found
            dec         lw_want
            bra         @next
@found:
            clc
            rts
@surf:      .byte       "surf", 0

; The element's next attribute: its name in rd_name (rd_nlen), its value in lw_val (lw_vlen; lw_long).  OUT: C = 1: no more
lw_attr:
            lda         lw_real
            sta         $00
            lda         (lw_p)
            cmp         #T_ATTR
            sec
            bne         @rts
            jsr         lw_get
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
            stz         lw_long
            ldx         #0
@value:
            jsr         lw_get
            cmp         #T_END
            beq         @end
            cmp         #T_LIT
            bne         :+
            jsr         lw_get
            sec
            sbc         #$40
:
            cpx         #255
            bcs         @long
            sta         lw_val,x
            inx
            bra         @value
@long:
            sta         lw_long
            bra         @value
@end:
            stx         lw_vlen
            clc
@rts:
            rts

; ---- A ~look
lk_define:
            ldx         #2                                  ; (Its attributes are gone through twice)
:
            lda         lw_p - 1,x
            sta         lw_here,x
            dex
            bne         :-
            lda         lw_bank
            sta         lw_here
            stz         lk_has
            stz         lk_when
@attr:                                                      ; Which it is: the first name:, like: and when:
            jsr         lw_attr
            bcs         @named
            jsr         lk_property
            bcs         @attr
            sbc         #LK_NAMED - 1                       ; (C = 0)
            bcc         @attr
            beq         @name
            lsr
            bne         @when
            bit         lk_has
            bvs         @attr
            lda         #$40
            tsb         lk_has
            jsr         lk_named
            stx         lk_like
            sty         lk_like + 1
            bra         @attr
@name:
            lda         lk_has
            lsr
            bcs         @attr
            inc         lk_has
            jsr         lk_named
            stx         lk_name
            sty         lk_name + 1
            bra         @attr
@when:
            bit         lk_has
            bmi         @attr
            lda         #$80
            tsb         lk_has
            jsr         lk_small
            jsr         lk_whole_word
            LDR         lk_q, lk_states
            jsr         lk_word_in
            bcs         @attr
            tax
            lda         lk_bits,x
            sta         lk_when
            bra         @attr
@named:
            lda         lk_has
            lsr
            bcc         @rts
            lda         lk_name
            ora         lk_name + 1
            beq         @rts
            lda         lk_bank
            sta         $00
            bit         lk_has
            bpl         @look
            lda         lk_when                             ; A when: ... (one there isn't: nothing)
            beq         @rts
            jsr         lk_make
            bcs         @rts
            jsr         lk_when_of
            bcs         @rts
            jsr         lk_take
            jsr         lk_attrs
            jmp         lk_store
@look:
            jsr         lk_make
            bcs         @rts
            stz         lk_liked + 1                        ; ... or a look: from another, or nothing
            stz         lk_set
            stz         lk_set + 1
            bit         lk_has
            bvc         @from
            ldx         lk_like
            ldy         lk_like + 1
            jsr         lk_find
            bcs         @from
            MOVR        lk_liked, lk_p
            jsr         lk_take
@from:
            jsr         lk_attrs
            jsr         lk_make                             ; (It's there)
            jsr         lk_store
            lda         lk_liked                            ; Its when:s: that one's, unless it's itself
            cmp         lk_p
            bne         @whens
            lda         lk_liked + 1
            cmp         lk_p + 1
            beq         @rts
@whens:
            jmp         lk_like_whens
@rts:
            rts

; The value's name, .X/.Y (0: it isn't one, or there's no room for it)
lk_named:
            lda         lw_long
            bne         @no
            ldx         lw_vlen
            beq         @no
            cpx         #NAME_MAX + 1
            bcs         @no
            stx         rd_nlen
            stz         rd_name,x
:
            lda         lw_val - 1,x
            jsr         rd_namec
            bcs         @no
            jsr         rd_lower
            sta         rd_name - 1,x
            dex
            bne         :-
            jsr         lk_name_of
            bcc         @rts
@no:
            ldx         #0
            ldy         #0
@rts:
            rts
; rd_name's, .X/.Y; C = 1: there's no room
lk_name_of:
            jsr         rd_findtag
            ldx         rd_tag
            ldy         #0
            clc
            inx
            beq         :+
            dex
            rts
:
            LDR         lk_s, rd_name
            lda         rd_nlen
            jmp         lk_string

; Its attributes' values, over those in lk_v
lk_attrs:
            lda         lw_here
            ldx         lw_here + 1
            ldy         lw_here + 2
            jsr         lw_go
@attr:
            jsr         lw_attr
            bcs         @done
            jsr         lk_property
            bcs         @attr
            cmp         #LK_NAMED
            bcs         @attr
            jsr         lk_value
            bra         @attr
@done:
            lda         lk_bank
            sta         $00
            rts

; The attribute's property, .A, by its name; or C = 1
lk_property:
            LDR         lk_q, lk_props
            LDR         lk_s, rd_name
            ldy         #0
            lda         rd_nlen
            bra         lk_in

; The word (lk_w0, lk_w1) in the list at lk_q: .A its number, C = 0; or C = 1
lk_word_in:
            clc
            lda         #<lw_val
            adc         lk_w0
            sta         lk_s
            lda         #>lw_val
            adc         #0
            sta         lk_s + 1
            sec
            lda         lk_w1
            sbc         lk_w0
; .A characters at lk_s
lk_in:
            sta         lk_c
            cmp         #0
            sec
            beq         @rts
            ldx         #0
@word:
            lda         (lk_q)
            sec
            beq         @rts
            ldy         #0
:
            lda         (lk_q),y
            beq         @end
            cpy         lk_c
            beq         @no
            cmp         (lk_s),y
            bne         @no
            iny
            bra         :-
@end:
            cpy         lk_c
            bne         @no
            txa
            clc
@rts:
            rts
@no:
            lda         (lk_q),y
            beq         :+
            iny
            bra         @no
:
            tya                                             ; (And its 0)
            sec
            adc         lk_q
            sta         lk_q
            bcc         :+
            inc         lk_q + 1
:
            inx
            bra         @word

; ---- Records, at lk_p
; lk_name's look, made if there's none: C = 1: no room
lk_make:
            ldx         lk_name
            ldy         lk_name + 1
            jsr         lk_find
            bcc         @rts
            jsr         lk_new
            bcs         @rts
            ldy         #LR_NAME
            lda         lk_name
            sta         (lk_p),y
            iny
            lda         lk_name + 1
            sta         (lk_p),y
            beq         @tag
            ldy         #1
            lda         LK_OTHERS
            sta         (lk_p)
            lda         LK_OTHERS + 1
            sta         (lk_p),y
            lda         lk_p
            sta         LK_OTHERS
            lda         lk_p + 1
            sta         LK_OTHERS + 1
@have:
            clc
@rts:
            rts
@tag:
            lda         lk_name
            asl
            tax
            lda         lk_p
            sta         LK_TAGS,x
            lda         lk_p + 1
            sta         LK_TAGS + 1,x
            bra         @have

; A record, all 0: C = 1: no room
lk_new:
            lda         LK_FREE
            sta         lk_p
            lda         LK_FREE + 1
            sta         lk_p + 1
            beq         @more
            lda         (lk_p)
            sta         LK_FREE
            ldy         #1
            lda         (lk_p),y
            sta         LK_FREE + 1
            bra         @clear
@more:
            clc
            lda         LK_LOW
            sta         lk_p
            adc         #LR_SIZE
            tax
            lda         LK_LOW + 1
            sta         lk_p + 1
            adc         #0
            tay
            cpx         LK_HIGH
            sbc         LK_HIGH + 1
            bcs         @rts
            stx         LK_LOW
            sty         LK_LOW + 1
@clear:
            ldy         #LR_SIZE - 1
            lda         #0
:
            sta         (lk_p),y
            dey
            bpl         :-
            clc
@rts:
            rts

; lk_p's when: for the state lk_when, made if there's none, the look's in lk_s
lk_when_of:
            MOVR        lk_s, lk_p
            jsr         lk_when_find
            bcc         lk_linked
            jsr         lk_new
            bcs         lk_linked
lk_when_link:
            ldy         #LR_STATE
            lda         lk_when
            sta         (lk_p),y
            ldy         #LR_WHENS
            lda         (lk_s),y
            sta         (lk_p)
            lda         lk_p
            sta         (lk_s),y
            iny
            lda         (lk_s),y
            pha
            lda         lk_p + 1
            sta         (lk_s),y
            ldy         #1
            pla
            sta         (lk_p),y
            clc
lk_linked:
            rts

; The look at lk_p has the when:s of the one at lk_liked (its high byte 0: none), and no others
lk_like_whens:
            MOVR        lk_s, lk_p
            ldy         #LR_WHENS                           ; (Its own given back)
            lda         (lk_s),y
            tax
            iny
            lda         (lk_s),y
@free:
            beq         @freed
            stx         lk_p
            sta         lk_p + 1
            ldy         #1
            lda         (lk_p)
            tax
            lda         (lk_p),y
            pha
            lda         LK_FREE
            sta         (lk_p)
            lda         LK_FREE + 1
            sta         (lk_p),y
            lda         lk_p
            sta         LK_FREE
            lda         lk_p + 1
            sta         LK_FREE + 1
            pla
            bra         @free
@freed:
            ldy         #LR_WHENS
            lda         #0
            sta         (lk_s),y
            iny
            sta         (lk_s),y
            lda         lk_liked + 1
            beq         @rts
            sta         lk_q + 1
            lda         lk_liked
            sta         lk_q
            lda         (lk_q),y
            tax
            dey
            lda         (lk_q),y
@copy:                                                      ; (.X the high byte)
            cpx         #0
            beq         @rts
            sta         lk_q
            stx         lk_q + 1
            jsr         lk_new
            bcs         @rts
            ldy         #LR_SIZE - 1
:
            lda         (lk_q),y
            sta         (lk_p),y
            dey
            cpy         #LR_STATE
            bcs         :-
            lda         (lk_q),y                            ; (LR_STATE - 1: nothing's)
            iny
            lda         (lk_q),y
            sta         lk_when
            jsr         lk_when_link
            ldy         #1
            lda         (lk_q),y
            tax
            lda         (lk_q)
            bra         @copy
@rts:
            rts

; lk_set and lk_v into the record at lk_p
lk_store:
            ldy         #LR_SIZE - 1
:
            lda         lk_set - LR_SET,y
            sta         (lk_p),y
            dey
            cpy         #LR_SET
            bcs         :-
            rts

; ---- Values
; The property .A's, from lw_val, into lk_v if it's one
lk_value:
            sta         lk_prop
            ldx         lw_long
            bne         @rts
            cmp         #LP_RULE                            ; (These two as written; the others in small letters)
            beq         :+
            cmp         #LP_MARKS
            beq         :+
            jsr         lk_small
:
            ldx         #8
:
            stz         lk_t,x
            dex
            bpl         :-
            jsr         lk_whole_word
            lda         lk_prop
            asl
            tax
            jsr         @do
            bcs         @rts
            lda         lk_prop
            tax
            lsr
            lsr
            lsr
            tay                                             ; (Which byte of lk_set)
            txa
            and         #7
            tax
            lda         lk_bits,x
            ora         lk_set,y
            sta         lk_set,y
            ldx         lk_prop
            lda         lk_places + 1,x
            sta         lk_c
            ldy         lk_places,x
            ldx         #0
:
            lda         lk_t,x
            sta         lk_v,y
            inx
            iny
            cpy         lk_c
            bne         :-
@rts:
            rts
@do:
            jmp         (lk_do,x)

lk_small:
            ldx         lw_vlen
            beq         @rts
:
            lda         lw_val - 1,x
            jsr         rd_lower
            sta         lw_val - 1,x
            dex
            bne         :-
@rts:
            rts

; The value as one word
lk_whole_word:
            stz         lk_w0
            lda         lw_vlen
            sta         lk_w1
            rts
; The first word (lk_w1 = 0), or the next: C = 1: no more.  Words are parted by spaces
lk_word_first:
            stz         lk_w1
lk_word:
            ldx         lk_w1
@space:
            cpx         lw_vlen
            bcs         @rts
            lda         lw_val,x
            cmp         #' '
            bne         @start
            inx
            bra         @space
@start:
            stx         lk_w0
:
            inx
            cpx         lw_vlen
            bcs         :+
            lda         lw_val,x
            cmp         #' '
            bne         :-
:
            stx         lk_w1
            clc
@rts:
            rts

; The word as a number of 1 to 4 digits: lk_n, C = 0 (Z = 1: it's 0); or C = 1
lk_number:
            stz         lk_n
            stz         lk_n + 1
            sec
            lda         lk_w1
            sbc         lk_w0
            beq         @no
            cmp         #5
            bcs         @no
            ldx         lk_w0
@digit:
            lda         lk_n                                ; (Times 10)
            ldy         lk_n + 1
            asl
            rol         lk_n + 1
            asl
            rol         lk_n + 1
            clc
            adc         lk_n
            sta         lk_n
            tya
            adc         lk_n + 1
            asl         lk_n
            rol
            sta         lk_n + 1
            sec
            lda         lw_val,x
            sbc         #'0'
            bcc         @no
            cmp         #10
            bcs         @no
            adc         lk_n
            sta         lk_n
            bcc         :+
            inc         lk_n + 1
:
            inx
            cpx         lk_w1
            bne         @digit
            lda         lk_n
            ora         lk_n + 1
            clc
            rts
@no:
            sec
            rts

lp_text:
            jsr         lk_word_first
            bcs         @rts
@word:
            LDR         lk_q, lk_texts
            jsr         lk_word_in
            bcs         @rts
            cmp         #8
            beq         @plain
            tax
            lda         lk_bits,x
            tsb         lk_t
            bra         @next
@plain:
            lda         #1
            sta         lk_t + 1
@next:
            jsr         lk_word
            bcc         @word
            clc
@rts:
            rts

.macro LP_ONE list
            LDR         lk_q, list
            bra         lp_one
.endmacro
lp_kind:
            LP_ONE      lk_kinds
lp_align:
            LP_ONE      lk_aligns
lp_lines:
            LP_ONE      lk_lines
lp_flow:
            LDR         lk_q, lk_flows
lp_one:
            jsr         lk_word_in
            sta         lk_t
            rts

lp_space:
            jsr         lp_pad
            bcs         @rts
            lda         lk_t + 2                            ; (One number: the lines alone)
            bne         @rts
            stz         lk_t + 1
@rts:
            rts
lp_pad:
            jsr         lk_word_first
            bcs         @rts
            jsr         @room
            bcs         @rts
            sta         lk_t
            sta         lk_t + 1
            jsr         lk_word
            bcs         @one
            jsr         @room
            bcs         @rts
            sta         lk_t + 1
            inc         lk_t + 2
            jsr         lk_word                             ; (No third)
            bcs         @one
            sec
            rts
@one:
            clc
@rts:
            rts
@room:
            jsr         lk_number
            bcs         @rts
            lda         lk_n + 1
            cmp         #1
            bcs         @rts
            lda         lk_n
            cmp         #21
            rts

lp_edge:
            LDR         lk_t + 1, CO_NONE
            jsr         lk_word_first
            bcs         @rts
            LDR         lk_q, lk_edges
            jsr         lp_one
            bcs         @rts
            jsr         lk_word
            bcs         @one
            jsr         lk_colour
            bcs         @rts
            stx         lk_t + 1
            sty         lk_t + 2
            jsr         lk_word
            bcs         @one
            sec
            rts
@one:
            clc
@rts:
            rts

lp_rule:
            lda         lw_vlen
            cmp         #1
            bne         @no
            lda         lw_val
            sta         lk_t
            cmp         #' ' + 1
            bcc         @no
            clc
            rts
@no:
            sec
            rts

lp_width:
            ldx         #0                                  ; (To its /)
:
            cpx         lw_vlen
            beq         @first
            lda         lw_val,x
            cmp         #'/'
            beq         @first
            inx
            bra         :-
@first:
            stx         lk_w1
            jsr         lk_least1
            bcs         @rts
            sta         lk_t
            stx         lk_t + 1
            lda         lk_w1
            cmp         lw_vlen
            clc
            beq         @rts
            inc
            sta         lk_w0
            lda         lw_vlen
            sta         lk_w1
            jsr         lk_least1
            bcs         @rts
            sta         lk_t + 2
            stx         lk_t + 3
            cmp         lk_t                                ; (No more than all of it)
            txa
            sbc         lk_t + 1
            bcc         @no
            clc
            rts
@no:
            sec
@rts:
            rts
; The word as a number from 1: .A/.X, C = 0
lk_least1:
            jsr         lk_number
            bcs         @rts
            beq         @no
            lda         lk_n
            ldx         lk_n + 1
            rts
@no:
            sec
@rts:
            rts

lp_columns:
            jsr         lk_least1
            bcs         lp_rts
            bra         lp_word
lp_gap:
            jsr         lk_number
            bcs         lp_rts
            lda         lk_n
            ldx         lk_n + 1
lp_word:
            sta         lk_t
            stx         lk_t + 1
lp_rts:
            rts

lp_marks:
            ldx         lw_vlen
            beq         @no
            cpx         #9
            bcs         @no
            stx         lk_t
:
            lda         lw_val - 1,x
            cmp         #LF
            beq         @no
            sta         lk_t,x
            dex
            bne         :-
            jsr         lk_small                            ; (none, or number)
            LDR         lk_q, lk_marks
            jsr         lk_word_in
            bcs         @have
            ldx         #8
:
            stz         lk_t,x
            dex
            bpl         :-
            cmp         #0
            beq         @have
            dec         lk_t
@have:
            clc
            rts
@no:
            sec
            rts

lp_share:
            stz         lk_list
            jsr         lk_word_first
            bcs         @rts
@word:
            jsr         lk_least1
            bcs         @rts
            ldy         lk_list
            cpy         #2 * SHARES
            bcs         @rts
            sta         lk_list + 1,y
            txa
            sta         lk_list + 2,y
            iny
            iny
            sty         lk_list
            jsr         lk_word
            bcc         @word
            LDR         lk_s, lk_list + 1
            lda         lk_list
            jsr         lk_string
            bcs         @rts
            stx         lk_t
            sty         lk_t + 1
@rts:
            rts

lp_colour:
            jsr         lk_colour
            stx         lk_t
            sty         lk_t + 1
            rts

; The word as a colour, .X/.Y, C = 0; or C = 1
lk_colour:
            ldx         lk_w0
            cpx         lk_w1
            bcs         @rts
            lda         lw_val,x
            cmp         #'#'
            beq         @hex
            cmp         #'0'
            bcc         @no
            cmp         #'9' + 1
            bcs         @name
            jsr         lk_number
            bcs         @rts
            ldy         #0
            ldx         lk_n + 1
            bne         @no
            ldx         lk_n
            clc
            rts
@name:
            cmp         #'a'
            bcc         @no
:
            lda         lw_val,x
            jsr         rd_namec
            bcs         @rts
            inx
            cpx         lk_w1
            bne         :-
            LDR         lk_q, lk_ansi
            jsr         lk_word_in
            bcs         @string
            tax
            ldy         #0
            cmp         #16
            bcc         @rts
            ldx         #<CO_DEFAULT
            ldy         #>CO_DEFAULT
            clc
@rts:
            rts
@no:
            sec
            rts
@hex:
            sec
            lda         lk_w1
            sbc         lk_w0
            cmp         #7
            bne         @no
:
            inx
            cpx         lk_w1
            beq         :+
            lda         lw_val,x
            jsr         lk_hexit
            bcc         :-
            rts
:
            LDR         lk_q, lk_ansi                       ; (For lk_s, and its length)
            jsr         lk_word_in
@string:
            lda         lk_c
            jmp         lk_string

; ---- A ~palette
lk_colours:
            jsr         lw_attr
            bcc         * + 5
            jmp         @rts
            LDR         lk_q, lk_ansi                       ; (A terminal's own names stay as they are)
            LDR         lk_s, rd_name
            lda         rd_nlen
            jsr         lk_in
            bcc         lk_colours
            lda         lw_long
            bne         lk_colours
            jsr         lk_small
            jsr         lk_whole_word
            jsr         lk_colour
            bcs         lk_colours
            stx         lk_n
            sty         lk_n + 1
            LDR         lk_s, rd_name
            lda         rd_nlen
            jsr         lk_string
            bcs         lk_colours
            stx         lk_name
            sty         lk_name + 1
            jsr         lk_ink
            bcc         @have
            jsr         lk_new
            bcs         lk_colours
            ldy         #1
            lda         LK_PALETTE
            sta         (lk_p)
            lda         LK_PALETTE + 1
            sta         (lk_p),y
            lda         lk_p
            sta         LK_PALETTE
            lda         lk_p + 1
            sta         LK_PALETTE + 1
            iny
            lda         lk_name
            sta         (lk_p),y
            iny
            lda         lk_name + 1
            sta         (lk_p),y
@have:
            ldy         #LR_COLOUR
            lda         lk_n
            sta         (lk_p),y
            iny
            lda         lk_n + 1
            sta         (lk_p),y
            jmp         lk_colours
@rts:
            rts

.popseg
