; ****************************************************************************
; packer.inc - the packer, for pack.s (a stream's: a record of the ring, matches anywhere in it) and pieces.s (a file's: a
; piece, matches in it only, with a smaller table, and no more bytes than there's room for): what they are, pack.s's head.
; The ring's bytes from ip to end.  OUT: C = 0: op past them; or (a file's) C = 1: too many.  A match's bytes aren't put in
; the table: quicker, and little lost

ip              = r2                                        ; The packer's and the unpacker's: in ...
op              = r3                                        ;   out ...
mp              = r4                                        ;   a match ...
hl              = r5                                        ;   the table's low bytes, a page of them ...
hh              = r6                                        ;   and its high ...
fp              = r7                                        ;   the flags' place ...
end             = r8                                        ;   the end ...
lim             = r9                                        ;   the last place three bytes start, + 1 ...
flags           = r10                                       ;   the flags ...
len             = r10 + 1                                   ;   a length ...
max             = r11                                       ;   the most it can be ...
tmp             = r11 + 1


.macro PACKER   file
.if file
            lda         #<ZP_BUF
            sta         op
            lda         #>ZP_BUF
            sta         op + 1
            lda         #<ZP_LOWS
            sta         hl
            lda         #<ZP_HIGHS
            sta         hh
            ldx         #0                                  ; An empty table
:
            stz         ZP_HIGHS,X
            stz         ZP_HIGHS + ZP_HASHES - 256,X
            inx
            bne         :-
.else
            lda         #<Z_OUTP
            sta         op
            lda         #>Z_OUTP
            sta         op + 1
            stz         hl
            stz         hh
.endif
            sec
            lda         end
            sbc         #2
            sta         lim
            lda         end + 1
            sbc         #0
            sta         lim + 1
@group:                                                     ; Eight items: their flags' place
            lda         op
            sta         fp
            lda         op + 1
            sta         fp + 1
.if file
            cmp         #>(ZP_BUF + ZP_MOST)                ; (Past what there's room for: ZP_SPARE has these eight's)
            bcc         :+
            lda         op
            cmp         #<(ZP_BUF + ZP_MOST) + 1
            bcc         :+
            rts
:
.endif
            inc         op
            bne         :+
            inc         op + 1
:
            lda         #1                                  ; (Falls out after eight)
            sta         flags
@item:
            lda         ip
            cmp         lim
            lda         ip + 1
            sbc         lim + 1
            bcc         :+
            jmp         @tail
:
            ldy         #1                                  ; A hash of the next three bytes: 8 bits in .Y, 2 the page
            lda         (ip),Y
            asl
            asl
            asl
            eor         (ip)
            sta         tmp
            iny
            lda         (ip),Y
            tax
            lda         z_scramble,X
            eor         tmp
            tay
            lda         (ip)
            lsr
            lsr
            eor         tmp
.if file
            and         #1                                  ; (ZP_HASHES of them: those past it, 64 before)
            tax
            beq         :+
            cpy         #<ZP_HASHES
            bcc         :+
            tya
            sbc         #<-ZP_HASHES
            tay
:
            txa
            clc
            adc         #>ZP_LOWS
            sta         hl + 1
            adc         #>ZP_HIGHS - >ZP_LOWS
            sta         hh + 1
.else
            and         #3
            ora         #>Z_LOWS
            sta         hl + 1
            eor         #>Z_LOWS ^ >Z_HIGHS
            sta         hh + 1
.endif
            lda         (hl),Y                              ; The last place like it, and this one there
            sta         mp
            lda         ip
            sta         (hl),Y
            lda         (hh),Y
            sta         mp + 1
            lda         ip + 1
            sta         (hh),Y
            lda         mp + 1
            beq         @plain
            lda         (mp)                                ; The same three?
            cmp         (ip)
            bne         @plain
            ldy         #1
            lda         (mp),Y
            cmp         (ip),Y
            bne         @plain
            iny
            lda         (mp),Y
            cmp         (ip),Y
            beq         @match
@plain:
            lda         (ip)
            sta         (op)
            inc         op
            bne         :+
            inc         op + 1
:
            inc         ip
            bne         :+
            inc         ip + 1
:
            sec
            rol         flags
            bcs         @full
            jmp         @item

@full:
            lda         flags
            sta         (fp)
            jmp         @group

@match:                                                     ; As long as what's left, 255 at most
            sec
            lda         end
            sbc         ip
            tax
            lda         end + 1
            sbc         ip + 1
            beq         :+
            ldx         #255
:
            stx         max
.if .not file
            lda         mp                                  ; Before here: good.  After it, it's from the last time
            cmp         ip                                  ;   round: not in the bytes still to come (the other end
            lda         mp + 1                              ;   hasn't them), nor past the ring's end
            sbc         ip + 1
            bcc         @before
            lda         mp
            cmp         end
            lda         mp + 1
            sbc         end + 1
            bcc         @plain
            lda         mp + 1
            cmp         #>RING_END - 1
            bne         @before
            lda         mp                                  ; (In its last page: 256 - it, at most)
            beq         @before
            eor         #$FF
            inc         a
            cmp         #3
            bcc         @plain
            cmp         max
            bcs         @before
            sta         max
.endif
@before:
            ldy         #3
@more:
            cpy         max
            beq         @end
            lda         (mp),Y
            cmp         (ip),Y
            bne         @end
            iny
            cpy         max
            beq         @end
            lda         (mp),Y
            cmp         (ip),Y
            bne         @end
            iny
            bra         @more

@end:
            sty         len
            lda         mp
            sta         (op)
            lda         mp + 1
            and         #$0F
            sta         tmp
            tya
            ldy         #1
            cmp         #18
            bcs         @long
            sbc         #2                                  ; (C = 0: less 3)
            asl
            asl
            asl
            asl
            ora         tmp
            sta         (op),Y
            lda         #2
            bra         @out

@long:
            sbc         #18
            iny
            sta         (op),Y
            dey
            lda         tmp
            ora         #$F0
            sta         (op),Y
            lda         #3
@out:
            clc
            adc         op
            sta         op
            bcc         :+
            inc         op + 1
:
            clc
            lda         ip
            adc         len
            sta         ip
            bcc         :+
            inc         ip + 1
:
            asl         flags
            bcs         :+
            jmp         @item
:
            jmp         @full

@tail:                                                      ; The last two at most: plain
            lda         ip
            cmp         end
            lda         ip + 1
            sbc         end + 1
            bcs         :+
            jmp         @plain
:
            lda         flags                               ; The last flags, at the top of their byte
            cmp         #1
            beq         @none
:
            asl
            bcc         :-
            sta         (fp)
            clc
            rts

@none:                                                      ; (No item: no flags)
            lda         fp
            sta         op
            lda         fp + 1
            sta         op + 1
            clc
            rts
.endmacro

.macro SCRAMBLE
z_scramble:
.repeat     256, i
            .byte       <((i * 157) ^ (i / 4))
.endrepeat
.endmacro
