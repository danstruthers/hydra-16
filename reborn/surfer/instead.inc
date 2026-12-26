; ****************************************************************************
; instead.inc - the attributes a terminal hasn't got: something in their place (IDML's specification, part 5).  In glyphs.inc's bank
;
; The serial port's console has bold, dim, underline, blink, reverse and struck out (which not every PC's terminal shows: it's dim
; as well).  The Vera X's screen has bold and reverse, and a colour of another's place if the text has none of its own; and blinking,
; struck-out and underlined letters, in the font (glyphs.inc: glyph), while there's room for them.  An edge has none of those; and what
; can be chosen, a link, isn't underlined: its colour says it's one, and the letters last longer
instead:
            stz         at_own
            lda         vera
            beq         @for
.if DRAWN
            lda         at_edge
            bne         @edge
.endif
            lda         gl_full
            bne         @for
            lda         at
            and         #AT_BLINK | AT_STRIKE | AT_UNDER
            ldx         IDML_ACT + 1
            beq         :+
            and         #<~AT_UNDER
:
            sta         at_own
            trb         at
.if DRAWN
            bra         @for
@edge:
            lda         #AT_BLINK | AT_STRIKE
            trb         at
.endif
@for:
            lda         at
            and         #AT_STRIKE
            beq         :+
            lda         #AT_DIM
            tsb         at
:
            lda         at
            and         #AT_ITALIC
            beq         :+
            lda         #AT_UNDER
            tsb         at
:
            lda         vera
            beq         @rts
            lda         at
            and         #AT_BLINK
            beq         :+
            lda         #AT_REV
            tsb         at
:
            lda         ink + 1                             ; (Its own colour?  The name ink's, or none)
            beq         @drop
            bpl         :+
            lda         IDML_LOOKS
            sta         $00
            MOVR        p, ink
            ldy         #3
@ink:
            lda         (p),y
            cmp         s_ink - 1,y
            bne         @drop
            dey
            bne         @ink
            lda         (p)
            cmp         #3
            bne         @drop
:
            lda         at
            and         #AT_UNDER
            beq         :+
            lda         #11                                 ; (accent)
            bra         @set
:
            lda         at
            and         #AT_DIM
            beq         @drop
            lda         #8                                  ; (quiet)
@set:
            sta         ink
            stz         ink + 1
@drop:
            lda         #AT_UNDER | AT_DIM | AT_BLINK | AT_STRIKE
            trb         at
@rts:
            rts
