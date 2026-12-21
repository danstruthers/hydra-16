; ****************************************************************************
; items.s - (dq0p) the item store's records reached quickly: the world's file (games/dq0w/items.s), every reader of
; the store assembles the same.

ITEMS_ALL   = 1                     ; (The world's high-water mark isn't the senses': every record looked at)
            .include    "../dq0w/items.s"

; ---- The senses' one pass of the store a look (farlook's, 2026-12-17: W17's; things.c's things_lamps went through it
; for the lamps, things_seen again for those seen, and again for each surface seen): lit_next, from the record after i,
; each one in use on a square, in a thing or a portal's part, as items () with IN_SQUARE, IN_ITEM and IN_PORTAL gave
; them; one on a square of stratum near_sn within near_r of near_x and near_y each way listed in nearv (NNEAR at
; most: more, near_ok 0), as things_lamps did; one in a thing listed in onv, its thing in onx (NON at most: more, on_ok
; 0), things_seen's for what's on a surface; the next lit one (I_LIT) given back, ip its record (0: none).  NNEAR and
; NON things.c's
;
;   unsigned __fastcall__ lit_next (unsigned i);

            .export     _lit_next
            .import     _nearv, _nnear, _near_ok, _near_sn, _near_x, _near_y, _near_r, _near_w, _onv, _onx, _non, _on_ok
NNEAR       = 48
NON         = 64

            .bss
lnh:        .res        1                   ; (A square's distance's high byte)

            .code
_lit_next:
            sta         at
            stx         at + 1
            inc         at                  ; From the one after i
            bne         @c
            inc         at + 1
@c:         lda         at
            cmp         #<NITEMS
            lda         at + 1
            sbc         #>NITEMS
            bcc         @f
            jmp         @none
@f:         jsr         find
            lda         _ip
            sta         ptr1
            lda         _ip + 1
            sta         ptr1 + 1
@look:      ldy         #I_KIND             ; In use,
            lda         (ptr1),y
            beq         @next
            ldy         #I_WHERE            ;   where it's looked at
            lda         (ptr1),y
            bne         @w
            jmp         @sq                 ;   (IW_SQUARE: near?)
@w:         and         #7
            beq         @lit
            cmp         #IW_ITEM
            beq         @it
            cmp         #IW_PORTAL
            bne         @next
@lit:       ldy         #I_FLAGS            ;   and lit: given back
            lda         (ptr1),y
            and         #I_LIT
            bne         @give
@next:      inc         at                  ; The next record,
            bne         @more
            inc         at + 1
@more:      lda         ptr1
            clc
            adc         #REC
            sta         ptr1
            bcc         @left
            inc         ptr1 + 1
@left:      lda         ptr1 + 1            ;   to the bank's end
            cmp         #>END
            bne         @look
            lda         ptr1
            cmp         #<END
            bcc         @look
            lda         bank                ;   or the next bank's first
            cmp         #LAST_BANK
            bcs         @none
            inc         bank
            lda         bank
            jsr         _hub_map
            lda         #$00
            sta         ptr1
            lda         #$80
            sta         ptr1 + 1
            jmp         @look
@none:      lda         #0
            tax
            rts
@give:      lda         ptr1
            sta         _ip
            lda         ptr1 + 1
            sta         _ip + 1
            lda         at
            ldx         at + 1
            rts
@it:        lda         _non                ; (In a thing: listed, with it)
            cmp         #NON
            bcs         @ofull
            asl         a
            tax
            lda         at
            sta         _onv,x
            lda         at + 1
            sta         _onv + 1,x
            ldy         #I_X
            lda         (ptr1),y
            sta         _onx,x
            iny
            lda         (ptr1),y
            sta         _onx + 1,x
            inc         _non
            jmp         @lit
@ofull:     stz         _on_ok
            jmp         @lit
@sq:        ldy         #I_SN               ; (On a square of near_sn, x - near_x + near_r at most near_w, y
            lda         (ptr1),y            ;   the same: near, listed)
            cmp         _near_sn
            bne         @nf
            ldy         #I_X
            jsr         @far
            bcs         @nf
            ldy         #I_Y
            jsr         @far
            bcs         @nf
            lda         _nnear
            cmp         #NNEAR
            bcs         @nfull
            asl         a
            tax
            lda         at
            sta         _nearv,x
            lda         at + 1
            sta         _nearv + 1,x
            inc         _nnear
@nf:        jmp         @lit
@nfull:     stz         _near_ok
            jmp         @lit
@far:       lda         (ptr1),y            ; (The record's x or y at .Y, less near_x or near_y, and near_r: past
            sec                             ;   near_w, carry set)
            sbc         _near_x - I_X,y
            tax
            iny
            lda         (ptr1),y
            sbc         _near_x - I_X,y
            sta         lnh
            txa
            clc
            adc         _near_r
            tax
            lda         lnh
            adc         #0
            bne         @past
            cpx         _near_w
            beq         @in
            bcs         @past
@in:        clc
            rts
@past:      sec
            rts
