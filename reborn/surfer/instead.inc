; ****************************************************************************
; instead.inc - the attributes a terminal hasn't got: something in their place (IDML's specification, part 5).  In textsurf's first
; bank, in surf's second
;
; The serial port's console has bold, dim, underline, blink and reverse; the Vera X's screen bold and reverse, and a colour of
; another's place if the text has none of its own.  surf has blinking and struck-out letters there too, in the font (vera.inc:
; glyph), while there's room for them; an edge has neither
instead:
.if DRAWN
            stz         at_own
            lda         at_edge
            bne         :+
            lda         gl_full
            bne         :++
            lda         at
            and         #AT_BLINK | AT_STRIKE
            sta         at_own
:
            lda         #AT_BLINK | AT_STRIKE
            trb         at
:
.endif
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
            lda         #AT_UNDER | AT_DIM | AT_BLINK
            trb         at
@rts:
            rts
