; ****************************************************************************
; zone.s - (dq0w) engagement by mover (wbody.c's zones, every actor's step: one16b's, the one-path rewrite's step 8,
; stage (b)): square zx, zy beside square x, y, not round a corner (a diagonal with solid squares on both sides: the
; character's zone's rule, dq0w.c's part engage's beside), in part den_bodies (wbody.c's: some 280 bytes of cc65's)
;
;   unsigned char __fastcall__ zby (unsigned x, unsigned y);   1 beside, else 0 (zx, zy, bd's stratum: wbody.c's)
;   unsigned char __fastcall__ zone_by (unsigned char s);   body bd's step to sx, sy by an enemy at zx, zy (side s, 0 the
;                               character, else an actor's entry plus 1): out of its zone, s | 0x80 (a disengage's square);
;                               come into it, zeng (bk + 1 | s times 16, the engage test's) if it's none yet; else 0; the
;                               hub's header in the window after

            .export     _zby, _zone_by, _rouse
            .import     _at, _bd, _bk, _zx, _zy, _sx, _sy, _zeng, _hub_map, _dim, popax, pusha, pushax
            .importzp   ptr1
            .include    "dq0hub_hz.inc"         ; (hub.h's actor: A_SN)

            .segment    "SW_den_bodies_CODE"

_zby:       sta         yl
            stx         yh
            jsr         popax
            sta         xl
            stx         xh
            lda         _zx                     ; (dx: zx - x + 1, 0 to 2)
            ldx         _zx + 1
            ldy         #0
            jsr         diff
            bcs         no
            sta         dx
            lda         _zy                     ; (dy: zy - y + 1)
            ldx         _zy + 1
            ldy         #2
            jsr         diff
            bcs         no
            sta         dy
            lda         dx
            cmp         #1
            bne         @d1
            lda         dy                      ; (Above or below it, or its own square)
            cmp         #1
            beq         no
            bne         yes
@d1:        lda         dy
            cmp         #1
            beq         yes                     ; (Beside it, a row)
            lda         _bd + A_SN              ; (A diagonal: at (sn, x + dx - 1, y) clear, or at (sn, x, y + dy - 1))
            jsr         pusha
            lda         dx
            ldy         #0
            jsr         plus
            jsr         pushax
            lda         yl
            ldx         yh
            jsr         _at
            jsr         clear
            bne         yes
            lda         _bd + A_SN
            jsr         pusha
            lda         xl
            ldx         xh
            jsr         pushax
            lda         dy
            ldy         #2
            jsr         plus
            jsr         _at
            jsr         clear
            bne         yes
no:         lda         #0
            tax
            rts
yes:        ldx         #0
            lda         #1
            rts

; .A .X less (xl, xh) or (yl, yh) (.Y 0 or 2), plus 1: .A, carry clear if it's 0 to 2
diff:       sec
            sbc         xl, y
            sta         ptr1
            txa
            sbc         xh, y
            tax
            inc         ptr1
            bne         :+
            inx
:           cpx         #0
            bne         @far
            lda         ptr1
            cmp         #3
            rts
@far:       sec
            rts

; (xl, xh) or (yl, yh) (.Y 0 or 2) plus .A less 1: .A, .X
plus:       clc
            adc         xl, y
            sta         ptr1
            lda         xh, y
            adc         #0
            tax
            lda         ptr1
            bne         :+
            dex
:           sec
            sbc         #1
            rts

; .A .X a square's tile's pointer (0: none): not zero (Z clear) if it's clear (not rock, not a wall: world.h's T_CLEAR)
clear:      sta         ptr1
            stx         ptr1 + 1
            ora         ptr1 + 1
            beq         @n
            ldy         #0
            lda         (ptr1), y
            and         #$0F
            beq         @n                      ; (T_ROCK)
            cmp         #2                      ; (T_WALL)
            beq         @n
            lda         #1
            rts
@n:         lda         #0
            rts

_zone_by:   sta         side
            lda         _bd + A_X
            ldx         _bd + A_X + 1
            jsr         pushax
            lda         _bd + A_Y
            ldx         _bd + A_Y + 1
            jsr         _zby
            sta         was                     ; (Beside it before)
            lda         _sx
            ldx         _sx + 1
            jsr         pushax
            lda         _sy
            ldx         _sy + 1
            jsr         _zby
            pha                                 ; (Beside it after)
            lda         #0
            jsr         _hub_map
            pla
            beq         @out
            lda         was
            bne         @none                   ; (In it still)
            lda         _zeng
            bne         @none
            lda         side                    ; (Come into it: the first)
            asl         a
            asl         a
            asl         a
            asl         a
            sec
            adc         _bk
            sta         _zeng
@none:      lda         #0
            tax
            rts
@out:       lda         was
            beq         @none
            lda         side
            ora         #$80
            ldx         #0
            rts

; void rouse (void): body bd roused by intent dim (I_ROUSE, wbody.c's den_intents): its ready no later than the clock and
; its tenths, w1 (w2 1, whenever it was free: that at once).  Here, part den_bodies's, not part zones's: a rouse is every
; working actor's each bout of its work, and part zones copied in for it put this part out (dq0mine's six hours, 733
; copies more: one16c's); cc65's some 110 bytes
_rouse:     lda         #0
            jsr         _hub_map
            clc                                 ; (xl..yh: now + w1)
            lda         HUB_WINDOW + HUBO_NOW
            adc         _dim + M_W1
            sta         xl
            lda         HUB_WINDOW + HUBO_NOW + 1
            adc         _dim + M_W1 + 1
            sta         xh
            lda         HUB_WINDOW + HUBO_NOW + 2
            adc         #0
            sta         yl
            lda         HUB_WINDOW + HUBO_NOW + 3
            adc         #0
            sta         yh
            lda         _dim + M_W2
            ora         _dim + M_W2 + 1
            bne         @set
            lda         xl                      ; (Its ready past it: set; else as it is)
            cmp         _bd + A_READY
            lda         xh
            sbc         _bd + A_READY + 1
            lda         yl
            sbc         _bd + A_READY + 2
            lda         yh
            sbc         _bd + A_READY + 3
            bcs         @done
@set:       ldx         #3
@cp:        lda         xl,x
            sta         _bd + A_READY,x
            dex
            bpl         @cp
@done:      rts

side:       .res        1
was:        .res        1
xl:         .res        1                       ; (Its arguments and its deltas: the part's own, no part called meanwhile;
xh:         .res        1                       ;   x, y kept one after the other, diff's and plus's .Y)
yl:         .res        1
yh:         .res        1
dx:         .res        1
dy:         .res        1
