; ****************************************************************************
; apart.s - (dq0d) apart (): how far apart two squares are, the more of the two ways' (dq0d.c's, in assembly: the
; denizens' minds ask it of every square they weigh, a hundred thousand times a dig, cc65's ints slow at it); toward
; (), the two ways' together; and leash (), a walk's leash never short of where the walker stands (leash's, 2026-12-14:
; in assembly for dq0d's main RAM, its one headroom line at layout 91).
;
;   unsigned __fastcall__ apart (int dx, int dy);        |dx| or |dy|, the more
;   unsigned __fastcall__ toward (int dx, int dy);       |dx| and |dy| together
;   unsigned __fastcall__ leash (unsigned char k, unsigned lim);    lim, or how far actor k (the copy a) stands from its
;                                                        home (md.ahx[k], md.ahy[k]) by apart, the more

            .export     _apart, _toward, _leash
            .import     incsp1, incsp2, pushax, _a, _md
            .importzp   sp, ptr1, ptr2, tmp1
            .include    "dq0hub_hz.inc"         ; (The hub's actor: A_X, A_Y, the build's, ../dq0/hubgen.js)

MD_AHX      = 8                                 ; (dq0d.c's struct mind's ahx and ahy: its typedef leash_md checks them)
MD_AHY      = 24

            .code

_apart:
            cpx         #$80                ; |dy| (in .A .X), kept in ptr1
            bcc         @dy
            jsr         neg
@dy:        sta         ptr1
            stx         ptr1 + 1
            ldy         #1                  ; |dx| (on the C stack)
            lda         (sp),y
            tax
            dey
            lda         (sp),y
            cpx         #$80
            bcc         @dx
            jsr         neg
@dx:        cpx         ptr1 + 1            ; The more (the same: dy, as the C had it)
            bne         @more
            cmp         ptr1
            beq         @dy2
@more:      bcs         @done
@dy2:       lda         ptr1
            ldx         ptr1 + 1
@done:      jmp         incsp2

_toward:
            cpx         #$80                ; |dy| (in .A .X), kept in ptr1
            bcc         @dy
            jsr         neg
@dy:        sta         ptr1
            stx         ptr1 + 1
            ldy         #1                  ; |dx| (on the C stack)
            lda         (sp),y
            tax
            dey
            lda         (sp),y
            cpx         #$80
            bcc         @dx
            jsr         neg
@dx:        clc                             ; Together
            adc         ptr1
            pha
            txa
            adc         ptr1 + 1
            tax
            pla
            jmp         incsp2

_leash:
            sta         ptr2                ; lim
            stx         ptr2 + 1
            lda         (sp)                ; k (on the C stack)
            asl         a
            sta         tmp1
            tay
            lda         _a + A_X            ; apart (a.x - md.ahx[k], a.y - md.ahy[k])
            sec
            sbc         _md + MD_AHX,y
            pha
            lda         _a + A_X + 1
            sbc         _md + MD_AHX + 1,y
            tax
            pla
            jsr         pushax
            ldy         tmp1
            lda         _a + A_Y
            sec
            sbc         _md + MD_AHY,y
            pha
            lda         _a + A_Y + 1
            sbc         _md + MD_AHY + 1,y
            tax
            pla
            jsr         _apart
            cpx         ptr2 + 1            ; The more of it and lim
            bne         @more
            cmp         ptr2
@more:      bcs         @done
            lda         ptr2
            ldx         ptr2 + 1
@done:      jmp         incsp1

; .A .X negated
neg:
            clc
            eor         #$FF
            adc         #1
            pha
            txa
            eor         #$FF
            adc         #0
            tax
            pla
            rts
