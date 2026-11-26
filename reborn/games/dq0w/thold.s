; ****************************************************************************
; thold.s - (dq0w) tprim.c's t_holder and on_pc, in assembly for the main RAM's room (the one-path plan's envelope,
; step 0, 2026-11-26; tprim.h's their comments): who holds thing i at the last, however deep (up the IW_ITEM's), by its
; key: T_PC the character (IW_ACTOR, x 0; or the pack off for a handling at its feet, things.c's rs_pack), a denizen's
; did (IW_DEN: owner, and hide its high byte), else T_NONE.  Item i's bank in the window after, ip its holder's record
; (items.s's item_at's)
;
;   unsigned __fastcall__ t_holder (unsigned i);
;   unsigned char __fastcall__ on_pc (unsigned i);       t_holder's T_PC: 1, else 0
; ****************************************************************************

            .setcpu     "65C02"
            .export     _t_holder, _on_pc
            .import     _item_at, _rs_pack
            .importzp   ptr1, ptr2

IW_ACTOR    = 1                             ; (items.h's IW_*)
IW_ITEM     = 2
IW_DEN      = 4
I_WHERE     = 2                             ; (struct item's: where, x, owner, hide)
I_X         = 4
I_OWNER     = 9
I_HIDE      = 11

cur         = ptr2                          ; (The record now: i, then what holds it; item_at's find keeps it)

            .code

_t_holder:
@up:        sta         cur
            stx         cur + 1
            jsr         _item_at
            sta         ptr1
            stx         ptr1 + 1
            ldy         #I_WHERE
            lda         (ptr1),y
            cmp         #IW_ITEM
            bne         @at
            ldy         #I_X + 1            ; (In a thing: up to it)
            lda         (ptr1),y
            tax
            dey
            lda         (ptr1),y
            bra         @up
@at:        ldx         cur                 ; (The pack off for a handling: its still)
            cpx         _rs_pack
            bne         @own
            ldx         cur + 1
            cpx         _rs_pack + 1
            beq         @pc
@own:       cmp         #IW_DEN
            beq         @den
            cmp         #IW_ACTOR
            bne         @none
            ldy         #I_X
            lda         (ptr1),y
            iny
            ora         (ptr1),y
            bne         @none
@pc:        lda         #$FE                ; (T_PC)
            .byte       $2C                 ; (BIT abs: T_NONE's lda skipped)
@none:      lda         #$FF                ; (T_NONE)
            ldx         #$FF
            rts
@den:       ldy         #I_HIDE
            lda         (ptr1),y
            tax
            ldy         #I_OWNER
            lda         (ptr1),y
            rts

_on_pc:     jsr         _t_holder
            inx                             ; (X $FF, T_PC's and T_NONE's: 0)
            bne         @no
            eor         #$FE
            bne         @no
            lda         #1
            rts
@no:        lda         #0
            tax
            rts
