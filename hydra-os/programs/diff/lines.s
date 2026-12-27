; ****************************************************************************
; lines.s - diff's reading, diff.c's fast part: a line's number (a CRC of 16 bits), and two lines compared, both a
; buffer's worth at a time.  What they go through is at ln_p (and ln_q), ln_n bytes of it: both past what was taken as
; they return.

            .export     _ln_table, _ln_num, _ln_cmp
            .exportzp   _ln_p, _ln_q, _ln_n, _ln_h, _ln_b, _ln_binary

NL              = $0A
TAB             = $09
POLY            = $A001         ; The CRC's (CRC-16, a bit at a time from the low one)

            .zeropage
_ln_p:      .res        2
_ln_q:      .res        2
_ln_n:      .res        2
_ln_h:      .res        2                                   ; The number so far (0 at a line's start)
_ln_b:      .res        1                                   ; <> 0: spaces and tabs are one space, none at a line's end
_ln_binary: .res        1                                   ; Set <> 0 at a 0 byte: it isn't text
blank:      .res        1                                   ; <> 0: there's a space, if the line goes on

            .bss
crcl:       .res        256
crch:       .res        256

            .code

; void ln_table (void): the CRC's table made
_ln_table:
            ldx         #0
@byte:      stx         _ln_h
            stz         _ln_h + 1
            ldy         #8
@bit:       lsr         _ln_h + 1
            ror         _ln_h
            bcc         @next
            lda         _ln_h
            eor         #<POLY
            sta         _ln_h
            lda         _ln_h + 1
            eor         #>POLY
            sta         _ln_h + 1
@next:      dey
            bne         @bit
            lda         _ln_h
            sta         crcl,X
            lda         _ln_h + 1
            sta         crch,X
            inx
            bne         @byte
            stz         _ln_h
            stz         _ln_h + 1
            stz         blank
            rts

; unsigned char ln_num (void): the ln_n bytes at ln_p (one at least) added to ln_h's number, to the line's end.
; OUT: 1: it was there (its new line taken); 0: they're used up
_ln_num:
            jsr         counts
@loop:      lda         (_ln_p),Y
            iny
            bne         :+
            inc         _ln_p + 1
:           cmp         #NL
            beq         @line
            cmp         #0
            bne         :+
            sta         blank                               ; (0)
            inc         _ln_binary
:           bit         _ln_b
            bmi         @blanks
@add:       phx
            eor         _ln_h
            tax
            lda         _ln_h + 1
            eor         crcl,X
            sta         _ln_h
            lda         crch,X
            sta         _ln_h + 1
            plx
@next:      dex
            bne         @loop
            dec         _ln_n + 1
            bne         @loop
            lda         #0
            bra         took
@blanks:    cmp         #' '
            beq         @blank
            cmp         #TAB
            beq         @blank
            bit         blank                               ; (A character: the space before it first)
            bpl         @add
            stz         blank
            pha
            phx
            lda         #' '
            eor         _ln_h
            tax
            lda         _ln_h + 1
            eor         crcl,X
            sta         _ln_h
            lda         crch,X
            sta         _ln_h + 1
            plx
            pla
            bra         @add
@blank:     lda         #$80
            sta         blank
            bra         @next
@line:      stz         blank
            lda         #1
            dex
            bne         took
            dec         _ln_n + 1

; .X and ln_n + 1's count made a count again, .Y's bytes passed.  OUT: .A as it was, .X 0
took:
            pha
            txa                                             ; (0: a whole page more, or none: ln_n + 1 says)
            sta         _ln_n
            beq         :+
            dec         _ln_n + 1
:           tya
            clc
            adc         _ln_p
            sta         _ln_p
            bcc         :+
            inc         _ln_p + 1
:           ldx         #0
            pla
            rts

; ln_n made two counts, .X (bytes to a page's end; 0: 256) and ln_n + 1 (those pages), and .Y 0
counts:
            ldy         #0
            ldx         _ln_n
            beq         :+
            inc         _ln_n + 1
:           rts

; unsigned char ln_cmp (void): the ln_n bytes at ln_p (one at least) and at ln_q compared, to the line's end.
; OUT: 1: it was there, and all's the same (both new lines taken); 0: they're used up, all the same; 2: not the same
_ln_cmp:
            jsr         counts
@loop:      lda         (_ln_p),Y
            cmp         (_ln_q),Y
            bne         @differ
            iny
            bne         :+
            inc         _ln_p + 1
            inc         _ln_q + 1
:           cmp         #NL
            beq         @line
            dex
            bne         @loop
            dec         _ln_n + 1
            bne         @loop
            lda         #0
            bra         @took
@line:      lda         #1
            dex
            bne         @took
            dec         _ln_n + 1
@took:      pha
            tya
            clc
            adc         _ln_q
            sta         _ln_q
            bcc         :+
            inc         _ln_q + 1
:           pla
            bra         took
@differ:    lda         #2
            ldx         #0
            rts
