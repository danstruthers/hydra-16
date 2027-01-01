; ****************************************************************************
; bank.s - sheet's quick parts: a cell found by its column and row, its value, a sum with a number in another bank, and
; ordinary numbers read and written; and what sheet's bank programs (../../bank/sheetscr ...) call in it.
; Where things are in a bank is sheet.h's.

            .export     _setbank, _at, _look, _value, _farop
            .export     _plain, _quick, _nointr, _o_ch, _o_str
            .import     _buf, _on, _wrote
            .export     _banks, _lcol, _lblk, _lchg, _vt, _vl, _vb, _vp, _acc
            .importzp   ptr1, ptr2, ptr3, tmp1, tmp2, tmp3, tmp4
            .import     _typed, _altered, _shown, _fetch, _store, _take, _give, _sweep, _block, _move, _put, _work
            .import     _code, _clen, _dot
            .import     __num_xcall, __num_entry

            ; What a bank program calls as b_NAME: NAME, its own bank back at $8000 after it
            .macro      lend        name
            .export     .ident (.concat ("_b_", name))
.ident (.concat ("_b_", name)):
            ldy         BANKREG
            phy
            jsr         .ident (.concat ("_", name))
            bra         lent
            .endmacro

            .include    "hydra.inc"
            .include    "numbers.inc"

BANKREG     = $00               ; The task's RAM bank register

; A piece of a bank (sheet.h's struct cell)
P_TLEN      = 7
P_VLEN      = 8
P_VTYPE     = 9
P_VAL       = 24
HEAD        = 10
K_NUM       = 3
K_TEXT      = 4
V_NUM       = 1
V_TEXT      = 2
SHORT       = 8                 ; A formula's value of up to this is in the cell
STAMPS      = $0D00             ; The first bank: a ref for each 32 rows of each column, and from here when each changed

            .bss
_banks:     .res        64
_lcol:      .res        1
_lblk:      .res        2
_lchg:      .res        2
_vt:        .res        1
_vl:        .res        1
_vb:        .res        1
_vp:        .res        2
_acc:       .res        2

            .code

; void nointr (void): the interrupt note passed over from now on (the others: their defaults)
_nointr:
            lda         #<@note
            sta         r0
            lda         #>@note
            sta         r0 + 1
            jmp         NOTIFY
@note:
            cmp         #NOTE_INTERRUPT
            bne         :+
            clc
            rts
:
            sec
            rts

            lend        "look"
            lend        "typed"
            lend        "altered"
            lend        "shown"
            lend        "fetch"
            lend        "store"
            lend        "take"
            lend        "give"
            lend        "sweep"
            lend        "block"
            lend        "move"
            lend        "put"
            lend        "work"
lent:
            ply
            sty         BANKREG
            rts

; void __fastcall__ setbank (unsigned char b)
_setbank:
            sta         BANKREG
            rts

; void __fastcall__ o_ch (char c): to buf, which is written when it's full (256: a file's blocks are two of them)
_o_ch:
            ldx         _on
            sta         _buf,x
            inc         _on
            beq         wrote256
            rts
wrote256:
            lda         #0
            ldx         #1
            jmp         _wrote

; void __fastcall__ o_str (const char* s)
_o_str:
            sta         ptr1
            stx         ptr1 + 1
            ldy         #0
@next:
            lda         (ptr1),y
            beq         @end
            ldx         _on
            sta         _buf,x
            iny
            bne         :+
            inc         ptr1 + 1
:
            inc         _on
            bne         @next
            phy
            lda         ptr1
            pha
            lda         ptr1 + 1
            pha
            jsr         wrote256
            pla
            sta         ptr1 + 1
            pla
            sta         ptr1
            ply
            bra         @next
@end:
            rts

; unsigned char* __fastcall__ at (ref r): .A/.X (and ptr1) its place, its bank selected.  Keeps tmp1, tmp2, ptr2
_at:
            sta         ptr1
            txa
            lsr
            lsr
            tay
            lda         _banks,Y
            sta         BANKREG
            txa
            and         #3
            asl         ptr1
            rol
            asl         ptr1
            rol
            asl         ptr1
            rol
            ora         #$80
            sta         ptr1 + 1
            tax
            lda         ptr1
            rts

; ref __fastcall__ look (unsigned row): the cell at lcol and row
_look:
            sta         tmp1
            txa                                             ; The 32 rows' entry: the column by 64, and row / 32 by 2
            asl
            asl
            asl
            asl
            sta         tmp2
            lda         tmp1
            lsr
            lsr
            lsr
            lsr
            ora         tmp2
            and         #$3E
            sta         tmp2
            lda         _lcol
            and         #3
            tax
            lda         by64,X
            ora         tmp2
            sta         ptr1
            sta         ptr2
            lda         _lcol
            lsr
            lsr
            ora         #$80
            sta         ptr1 + 1
            clc
            adc         #>STAMPS
            sta         ptr2 + 1
            lda         _banks
            sta         BANKREG
            ldy         #1
            lda         (ptr2),Y
            sta         _lchg + 1
            lda         (ptr1),Y
            sta         _lblk + 1
            tax
            lda         (ptr2)
            sta         _lchg
            lda         (ptr1)
            sta         _lblk
            bne         :+
            cpx         #0
            beq         @none
:
            jsr         _at
            lda         tmp1
            and         #31
            asl
            adc         #6                                  ; (C = 0: 62 at most)
            tay
            lda         (ptr1),Y
            pha
            iny
            lda         (ptr1),Y
            tax
            pla
@none:
            rts

by64:       .byte       $00, $40, $80, $C0

; void __fastcall__ value (ref r): vt, vl, vb and vp, its bank selected
_value:
            jsr         _at
            ldy         #P_VLEN
            lda         (ptr1),Y
            sta         _vl
            ldy         #0
            lda         (ptr1),Y
            cmp         #K_TEXT
            beq         @text
            bcs         @form
            lda         #V_NUM                              ; A number: after its text
            sta         _vt
            ldy         #P_TLEN
            lda         (ptr1),Y
            clc
            adc         #HEAD
            bra         @place
@text:                                                      ; Text: its own, after a ' if there's one
            lda         #V_TEXT
            sta         _vt
            ldy         #P_TLEN
            lda         (ptr1),Y
            sec
            sbc         _vl
            tay
            lda         _vl
            sty         _vl
            clc
            adc         #HEAD
            bra         @place
@form:                                                      ; A formula's: in the cell, or in a piece of its own
            ldy         #P_VTYPE
            lda         (ptr1),Y
            sta         _vt
            lda         _vl
            cmp         #SHORT + 1
            lda         #P_VAL
            bcc         @place
            tay
            lda         (ptr1),Y
            pha
            iny
            lda         (ptr1),Y
            tax
            pla
            jsr         _at
            lda         #2
@place:                                                     ; (.A: how far on from ptr1)
            clc
            adc         ptr1
            sta         _vp
            lda         ptr1 + 1
            adc         #0
            sta         _vp + 1
            lda         BANKREG
            sta         _vb
            rts

; int __fastcall__ farop (unsigned char op): acc = acc op vp's; op 4: they're compared
_farop:
            pha
            lda         _acc
            sta         r0
            sta         r2
            lda         _acc + 1
            sta         r0 + 1
            sta         r2 + 1
            lda         _vp
            sta         r1
            lda         _vp + 1
            sta         r1 + 1
            lda         #255
            sta         r3
            stz         r3 + 1
            stz         r4                                  ; (acc: in the bank that's selected)
            lda         _vb
            sta         r4 + 1
            lda         #<(NUM_ARITH - NUM_INIT)
            sta         __num_entry
            ply
            lda         #0
            tax
            jsr         __num_xcall
            bcc         :+
            lda         #$FF
            tax
:
            rts

; ---- Ordinary numbers: of 9 digits or so, read and written here.  (The library's take 2 ms each)

v           = ptr3                                          ; (4 bytes: ptr3 and ptr4)
places      = tmp1
point       = tmp2
neg         = tmp3
zeros       = tmp4
CODE        = ptr2

            .bss
digs:       .res        1
bcd:        .res        5

            .code

; unsigned char __fastcall__ plain (const char* s): the number s ("12.50", all of it) at code + clen in the stored
; format: its length; 0: it isn't one, or has more than 9 digits
_plain:
            sta         ptr1
            stx         ptr1 + 1
            jsr         clear
            stz         zeros
            stz         digs
            ldy         #0
            lda         (ptr1),Y
            cmp         #'-'
            bne         :+
            inc         neg
            iny
            bra         @next
:
            cmp         #'+'
            bne         @next
            iny
@next:
            lda         (ptr1),Y
            beq         @end
            iny
            cmp         #'.'
            beq         @point
            sec
            sbc         #'0'
            cmp         #10
            bcs         @no
            tax
            inc         digs
            lda         digs
            cmp         #10
            beq         @no
            lda         point
            beq         @digit
            txa                                             ; After the point: 0s are left till another digit comes (the
            bne         :+                                  ;   format has none at its end)
            inc         zeros
            bra         @next
:
            inc         places
            lda         zeros
            beq         @digit
            dec         zeros
            jsr         by10
            bra         :-
@digit:
            jsr         by10
            txa
            clc
            adc         v
            sta         v
            bcc         @next
            inc         v + 1
            bne         @next
            inc         v + 2
            bne         @next
            inc         v + 3
            bra         @next
@point:
            lda         point
            bne         @no
            inc         point
            lda         (ptr1),Y                            ; (A digit has to follow)
            bne         @next
@no:
            lda         #0
            tax
            rts
@end:
            lda         digs
            beq         @no
            clc
            lda         #<_code
            adc         _clen
            sta         CODE
            lda         #>_code
            adc         _clen + 1
            sta         CODE + 1
            ldy         #0
            lda         point
            beq         :+
            lda         #$B0                                ; (A fixed decimal: its places)
            ora         places
            sta         (CODE),Y
            iny
:
            ldx         #3                                  ; Its bytes
:
            lda         v,X
            bne         :+
            dex
            bne         :-
            lda         v
            bne         @some
            stz         neg                                 ; (-0: 0)
@some:
            sec
            sbc         neg
            cmp         #64
            bcs         :+
            lda         neg                                 ; -64 to 63: the tag itself
            beq         @plus
            lda         #0
            sec
            sbc         v
            and         #$7F
            bra         @one
@plus:
            lda         v
@one:
            sta         (CODE),Y
            iny
            tya
            ldx         #0
            rts
:
            txa                                             ; The tag, then the bytes
            ora         #$80
            ldx         neg
            beq         :+
            ora         #$10
:
            sta         (CODE),Y
            and         #$0F
            sta         zeros
            ldx         #0
:
            iny
            lda         v,X
            sta         (CODE),Y
            inx
            dec         zeros
            bpl         :-
            iny
            tya
            ldx         #0
            rts

clear:
            stz         places
            stz         point
            stz         neg
            stz         v
            stz         v + 1
            stz         v + 2
            stz         v + 3
            rts

; v = v by 10.  Keeps .X, .Y
by10:
            phx
            phy
            lda         v
            asl
            sta         v
            rol         v + 1
            rol         v + 2
            rol         v + 3
            ldx         v + 1
            ldy         v + 2
            lda         v + 3
            pha
            lda         v
            pha                                             ; (By 2 ...
            asl
            rol         v + 1
            rol         v + 2
            rol         v + 3
            asl
            rol         v + 1
            rol         v + 2
            rol         v + 3
            sta         v                                   ;   by 8 ...
            pla
            clc
            adc         v
            sta         v
            txa
            adc         v + 1
            sta         v + 1
            tya
            adc         v + 2
            sta         v + 2
            pla
            adc         v + 3
            sta         v + 3                               ;   and the two)
            ply
            plx
            rts

; unsigned char __fastcall__ quick (char* to): the number at vp as text at to, all its digits, and a 0 after them: how long
; it is, and dot how much of it is before the point; 0: it's one for the library
_quick:
            sta         ptr2
            stx         ptr2 + 1
            lda         _vp
            sta         ptr1
            lda         _vp + 1
            sta         ptr1 + 1
            jsr         clear
            ldy         #0
            lda         (ptr1),Y
            cmp         #$C0
            bcs         @no
            cmp         #$B0
            bcc         :+
            and         #$0F
            sta         places
            iny
            lda         (ptr1),Y
:
            cmp         #$80
            bcs         @long
            cmp         #$40                                ; -64 to 63
            bcc         :+
            inc         neg
            eor         #$7F
            inc
:
            sta         v
            bra         @dec
@no:
            lda         #0
            tax
            rts
@long:
            cmp         #$A0
            bcs         @no
            bit         #$10
            beq         :+
            inc         neg
:
            and         #$0F
            cmp         #4
            bcs         @no
            sta         zeros
            ldx         #0
:
            iny
            lda         (ptr1),Y
            sta         v,X
            inx
            dec         zeros
            bpl         :-
@dec:                                                       ; bcd = v
            stz         bcd
            stz         bcd + 1
            stz         bcd + 2
            stz         bcd + 3
            stz         bcd + 4
            ldx         #32
@top:                                                       ; (Bytes of 0 at its top passed over)
            lda         v + 3
            bne         @bit
            cpx         #8
            beq         @bit
            lda         v + 2
            sta         v + 3
            lda         v + 1
            sta         v + 2
            lda         v
            sta         v + 1
            stz         v
            txa
            sec
            sbc         #8
            tax
            bra         @top
@bit:
            sed
:
            asl         v
            rol         v + 1
            rol         v + 2
            rol         v + 3
            lda         bcd
            adc         bcd
            sta         bcd
            lda         bcd + 1
            adc         bcd + 1
            sta         bcd + 1
            lda         bcd + 2
            adc         bcd + 2
            sta         bcd + 2
            lda         bcd + 3
            adc         bcd + 3
            sta         bcd + 3
            lda         bcd + 4
            adc         bcd + 4
            sta         bcd + 4
            dex
            bne         :-
            cld
            ldx         #9                                  ; .X: its first digit's place (0 the last), at least its places
:
            jsr         digit
            bne         :+
            dex
            bne         :-
:
            cpx         places
            bcs         :+
            ldx         places
:
            ldy         #0
            lda         neg
            beq         @put
            lda         #'-'
            sta         (ptr2),Y
            iny
@put:
            jsr         digit
            ora         #'0'
            sta         (ptr2),Y
            iny
            cpx         places
            bne         :+
            sty         _dot
            txa
            beq         :+
            lda         #'.'
            sta         (ptr2),Y
            iny
:
            dex
            bpl         @put
            lda         #0
            sta         (ptr2),Y
            stz         _dot + 1
            tya
            ldx         #0
            rts

; .A = bcd's digit .X (0 the last; past the tenth, 0).  Keeps .X, .Y
digit:
            cpx         #10
            bcs         @zero
            phx
            txa
            lsr
            tax
            lda         bcd,X
            plx
            bcc         :+
            lsr
            lsr
            lsr
            lsr
:
            and         #$0F
            rts
@zero:
            lda         #0
            rts
