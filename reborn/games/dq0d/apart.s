; ****************************************************************************
; apart.s - (dq0d) apart (): how far apart two squares are, the more of the two ways' (dq0d.c's, in assembly: the
; denizens' minds ask it of every square they weigh, a hundred thousand times a dig, cc65's ints slow at it); toward
; (), the two ways' together; and leash (), a walk's leash never short of where the walker stands (leash's, 2026-12-14:
; in assembly for dq0d's main RAM, its one headroom line at layout 91).
;
;   unsigned __fastcall__ apart (int dx, int dy);        |dx| or |dy|, the more
;   unsigned __fastcall__ toward (int dx, int dy);       |dx| and |dy| together
;   unsigned __fastcall__ fromhome (unsigned char k, unsigned x, unsigned y);    how far square x, y is from actor k's
;                                                        home (md.ahx[k], md.ahy[k]) by apart; with wbias, a lair
;                                                        keeper's (its lair's room md.ahr[k], about its home, the
;                                                        room's middle: s_place's) square out of its room past wlim
;                                                        (wlim + 1 at least: its idle walk's and one drawn on's leash
;                                                        its room, s_idle's, s_draw_on's)
;   unsigned __fastcall__ leash (unsigned char k, unsigned lim);    lim, or how far actor k (the copy a) stands from its
;                                                        home by fromhome, the more; lim kept in wlim (the walk's
;                                                        own: way's, its mark within it or not)
;   unsigned __fastcall__ wayleash (unsigned char k);   its way's step's leash (way's): its mark (refx, refy) within
;                                                        wlim of its home, none (0xFFFF); else leash (k, wlim).  Part
;                                                        ways's (its segment's: s_way its only caller)
;   void __fastcall__ homeref (unsigned char k);         refx, refy: actor k's home (md.ahx[k], md.ahy[k]).  Part
;                                                        bodies_rare's (its segment's: s_rests, s_homes its callers)
;   unsigned char __fastcall__ homeward (unsigned char k);   refx, refy: actor k's home, as homeref; its high bit set
;                                                        while its look for a thing it wants isn't due (NOW_T before
;                                                        md.aloot[k], take_way's) and its way isn't held (md.aroute[k],
;                                                        way's WAY_HOLD: none found lately).  Part idle's (s_idle's)
; (fromhome, wayleash, homeref and homeward leash's round 2's: in assembly, the parts' room, the main RAM's to spare)

            .export     _apart, _toward, _fromhome, _leash, _wayleash, _homeref, _homeward
            .import     incsp1, incsp2, pusha, pushax, _a, _md, _wlim, _wbias, _refx, _refy, _now
            .importzp   sp, ptr1, ptr2, ptr3, tmp1
            .include    "dq0hub_hz.inc"         ; (The hub's actor: A_X, A_Y, the build's, ../dq0/hubgen.js)

MD_AHX      = 8                                 ; (dq0d.c's struct mind's ahx and ahy: its typedef leash_md checks them)
MD_AHY      = 24
MD_AHR      = 40                                ; (Its lair's room, across and down: leash_md checks it too)
MD_ALOOT    = 328                               ; (Its next look for a thing it wants, NOW_T's: leash_md checks it too)
MD_AROUTE   = 336                               ; (Its way's: 1 following one, 0 none, else held till NOW_T: leash_md too)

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

_fromhome:
            sta         ptr2                ; y
            stx         ptr2 + 1
            ldy         #2
            lda         (sp),y              ; k (on the C stack, under x)
            asl         a
            tax
            stx         tmp1                ; (2k: md's words)
            lda         ptr2                ; dy = y - md.ahy[k], in ptr2
            sec
            sbc         _md + MD_AHY,x
            sta         ptr2
            lda         ptr2 + 1
            sbc         _md + MD_AHY + 1,x
            sta         ptr2 + 1
            lda         (sp)                ; dx = x - md.ahx[k]: on the C stack in x's place (apart's), and in ptr3
            sec
            sbc         _md + MD_AHX,x
            sta         (sp)
            sta         ptr3
            ldy         #1
            lda         (sp),y
            sbc         _md + MD_AHX + 1,x
            sta         (sp),y
            sta         ptr3 + 1
            lda         ptr2
            ldx         ptr2 + 1
            jsr         _apart              ; (dx off the C stack: k left)
            ldy         _wbias              ; A lair keeper's room (wbias): a square out of it past wlim
            beq         @done
            pha
            phx
            ldx         tmp1
            lda         _md + MD_AHR,x      ; Its squares across (none: no room)
            beq         @in
            lsr         a                   ; In it across: dx and half its squares across, under them
            clc
            adc         ptr3
            tay
            lda         ptr3 + 1
            adc         #0
            bne         @out
            tya
            cmp         _md + MD_AHR,x
            bcs         @out
            lda         _md + MD_AHR + 1,x  ; In it down: dy and half its squares down, under them
            lsr         a
            clc
            adc         ptr2
            tay
            lda         ptr2 + 1
            adc         #0
            bne         @out
            tya
            cmp         _md + MD_AHR + 1,x
            bcc         @in
@out:       plx                             ; Out: the more of it and wlim + 1
            pla
            cpx         _wlim + 1
            bne         @more
            cmp         _wlim
@more:      beq         @lift
            bcs         @done
@lift:      lda         _wlim
            ldx         _wlim + 1
            ina
            bne         @done
            inx
            bra         @done
@in:        plx
            pla
@done:      jmp         incsp1

_leash:
            sta         _wlim               ; lim
            stx         _wlim + 1
            lda         (sp)                ; fromhome (k, a.x, a.y): k on the C stack
            jsr         pusha
            lda         _a + A_X
            ldx         _a + A_X + 1
            jsr         pushax
            lda         _a + A_Y
            ldx         _a + A_Y + 1
            jsr         _fromhome
            cpx         _wlim + 1           ; The more of it and lim
            bne         @more
            cmp         _wlim
@more:      bcs         @done
            lda         _wlim
            ldx         _wlim + 1
@done:      jmp         incsp1

            .segment    "SW_ways_CODE"      ; (Part ways's: s_way its only caller; the main RAM's room)
_wayleash:
            jsr         pusha               ; k (leash's)
            jsr         pusha               ; k (fromhome's)
            lda         _refx               ; fromhome (k, refx, refy)
            ldx         _refx + 1
            jsr         pushax
            lda         _refy
            ldx         _refy + 1
            jsr         _fromhome
            cpx         _wlim + 1           ; Within wlim: none
            bne         @c
            cmp         _wlim
@c:         beq         @none
            bcc         @none
            lda         _wlim               ; Past it: leash (k, wlim)
            ldx         _wlim + 1
            jmp         _leash
@none:      lda         #$FF
            tax
            jmp         incsp1
            .code

            .segment    "SW_idle_CODE"      ; (Part idle's: s_idle its only caller; the main RAM's room)
_homeward:
            tay                             ; (k, the bytes' index; 2k the words')
            asl         a
            tax
            lda         _md + MD_AHX,x      ; refx, refy: its home (homeref's)
            sta         _refx
            lda         _md + MD_AHX + 1,x
            sta         _refx + 1
            lda         _md + MD_AHY,x
            sta         _refy
            lda         _md + MD_AHY + 1,x
            sta         _refy + 1
            lda         _md + MD_AROUTE,y   ; Its way held (2 or more, NOW_T not come to it: way's WAY_HOLD, none found
            cmp         #2                  ;   lately): 0, its walk home not asked till then
            bcc         @free
            lda         _now + 1
            sec
            sbc         _md + MD_AROUTE,y
            bpl         @free
            lda         #0
            rts
@free:      lda         _now + 1            ; NOW_T - md.aloot[k] (take_way's next look): its high bit, not due
            sec
            sbc         _md + MD_ALOOT,y
            rts                             ; (A alone: the C reads a char's)
            .code

            .segment    "SW_bodies_rare_CODE"   ; (Part bodies_rare's: s_rests's, s_homes's; the main RAM's room)
_homeref:
            asl         a
            tay
            lda         _md + MD_AHX,y
            sta         _refx
            lda         _md + MD_AHX + 1,y
            sta         _refx + 1
            lda         _md + MD_AHY,y
            sta         _refy
            lda         _md + MD_AHY + 1,y
            sta         _refy + 1
            rts
            .code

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
