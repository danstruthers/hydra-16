; ****************************************************************************
; emit.inc - a function's code, a byte after another in the work bank; what the registers hold as it goes, so nothing's loaded twice; and
; its branches, whose lengths are settled once it's all there.  nativegen.js's Gen.  native.s has it
;   An operand is 3 bytes (O_*): none; a byte known now; a byte at an address.  A routine that takes one has its place in the zero page
; in .X (slo, shi, qlo, qhi, rlo, rhi)

CODE            = $8000         ; The work bank: the code ...
FIXES           = $9000         ;   its branches and labels, 4 bytes each: where, the branch (0: a label) and bit 0 (it's too far), the
                                ;     label ...
PENDS           = $9800         ;   and what the registers hold at each branch to a label not placed yet, G_SIZE bytes each
LOOPED          = $FF           ; (l_pend: a loop's: branches back to it change nothing)

.bss
g_n:        .res        1                                   ; What .A is the same as: 3 bytes for each (4 at most) ...
g_a:        .res        12
g_y:        .res        3                                   ;   what .Y is ...
g_p:        .res        1                                   ;   whether P is known: a place in a buffer ...
g_pat:      .res        2                                   ;     its address ...
g_px:       .res        3                                   ;     and what's added to it ...
g_nz:       .res        1                                   ;   and whether N and Z are .A's
G_SIZE          = * - g_n
G_N             = 0
G_A             = g_a - g_n
G_Y             = g_y - g_n
G_P             = g_p - g_n
G_PAT           = g_pat - g_n
G_PX            = g_px - g_n
G_NZ            = g_nz - g_n
g_dead:     .res        1                                   ; Bit 7: nothing gets here
nfix:       .res        2
fixend:     .res        2
nl:         .res        1                                   ; The labels
l_pend:     .res        256                                 ; Each one's place among PENDS, from 1; 0: none; or LOOPED
npend:      .res        1                                   ; The places that are free: how many, and which
pendfree:   .res        MAXPEND
nt:         .res        1                                   ; The code's own words in use, and there are, and where
ntmps:      .res        1
tmps:       .res        2 * MAXTMP
nsaid:      .res        1                                   ; The checks' messages: what each is ...
said:       .res        3 * MAXSAID
said_at:    .res        2 * MAXSAID                         ;   and where
f_more:     .res        2                                   ; (settle's)
f_grew:     .res        1
f_to:       .res        2
f_m:        .res        1
f_l:        .res        1
f_end:      .res        2

.segment "CODE2"
g_start:
            LDR         cp, CODE
            LDR         fixend, FIXES
            stz         nfix
            stz         nfix + 1
            stz         nl
            stz         nt
            stz         ntmps
            stz         nsaid
            stz         g_dead
            ldx         #MAXPEND
            stx         npend
:
            txa
            sta         pendfree - 1,x
            dex
            bne         :-
; The registers hold nothing that's known
g_fresh:
            stz         g_n
            stz         g_y
            stz         g_p
            stz         g_nz
            rts
; .A's something else
g_lost:
            stz         g_n
            stz         g_nz
            rts

; ---- An instruction.  e_1: .A alone.  e_2: .A and the byte .X.  e_m: one of the address ov, .A its zero page form (the other, if it's past
; 255); e_abs: .A and ov, whatever it is; e_ay: ov and .Y, .A the zero page form.  e_o: of the operand at .X, .A the zero page form
e_1:
            bit         g_dead
            bmi         e_rts
            sta         (cp)
            inc         cp
            bne         e_len
            inc         cp + 1
            bra         e_len
e_2:
            bit         g_dead
            bmi         e_rts
            sta         (cp)
            ldy         #1
            txa
            sta         (cp),y
            lda         #2
e_on:
            clc
            adc         cp
            sta         cp
            bcc         e_len
            inc         cp + 1
e_len:                                                      ; (Not past MAXCODE)
            lda         #<(CODE + MAXCODE)
            cmp         cp
            lda         #>(CODE + MAXCODE)
            sbc         cp + 1
            bcc         long
e_rts:
            rts
long:
            jmp         too_long
e_ay:
            clc
            adc         #$14
            bra         e_abs
e_m:
            ldx         ov + 1
            bne         :+
            ldx         ov
            bra         e_2
:
            clc
            adc         #8
            cmp         #$6C                                ; (stz: $64, and $9C)
            bne         e_abs
            lda         #$9C
e_abs:
            bit         g_dead
            bmi         e_rts
            sta         (cp)
            ldy         #1
            lda         ov
            sta         (cp),y
            iny
            lda         ov + 1
            sta         (cp),y
            lda         #3
            bra         e_on
e_o:
            ldy         0,x
            cpy         #O_IMM
            beq         @imm
            ldy         1,x
            sty         ov
            ldy         2,x
            sty         ov + 1
            bra         e_m
@imm:
            ldy         1,x
            bit         #1                                  ; (lda, adc ... 4 on; ldx, ldy, cpx, cpy 4 back)
            bne         :+
            sec
            sbc         #8
:
            clc
            adc         #4
            phy
            plx
            bra         e_2
; The bytes after the jsr, the first how many
e_bytes:
            pla
            sta         p1
            pla
            sta         p1 + 1
            inc         p1
            bne         :+
            inc         p1 + 1
:
            lda         (p1)
            tax
            tay
            bit         g_dead
            bmi         @on
            lda         cp                                  ; (They're from 1 on)
            bne         :+
            dec         cp + 1
:
            dec         cp
:
            lda         (p1),y
            sta         (cp),y
            dey
            bne         :-
            inc         cp
            bne         :+
            inc         cp + 1
:
            phx
            txa
            jsr         e_on
            plx
@on:
            txa
            sec                                             ; (Past the count too)
            adc         p1
            sta         p1
            bcc         :+
            inc         p1 + 1
:
            jmp         (p1)

; ---- An instruction, and what's known after it.  g_lda: .A the operand at .X, if it isn't already; g_alu: .A (its zero page form) of the
; operand at .X; g_alu0: .A alone
g_lda:
            jsr         g_has
            bcs         @rts
            lda         #$A5
            phx
            jsr         e_o
            plx
            stz         g_n
            jsr         g_add
            lda         #1
            sta         g_nz
@rts:
            rts
g_alu:
            jsr         e_o
            bra         g_new
g_alu0:
            jsr         e_1
g_new:                                                      ; (.A a new number, N and Z its)
            stz         g_n
            lda         #1
            sta         g_nz
            rts
; Is .A the same as the operand at .X?  OUT: C = 1 if so.  Keeps .X
g_has:
            ldy         g_n
            beq         @no
@next:
            lda         g_a - 3,y
            cmp         0,x
            bne         @not
            lda         g_a - 2,y
            cmp         1,x
            bne         @not
            lda         g_a - 1,y
            cmp         2,x
            beq         @yes
@not:
            dey
            dey
            dey
            bne         @next
@no:
            clc
            rts
@yes:
            sec
            rts
; .A is the same as the operand at .X too; 4 at most, the first gone
g_add:
            ldy         g_n
            cpy         #12
            bcc         @room
            ldy         #0
:
            lda         g_a + 3,y
            sta         g_a,y
            iny
            cpy         #9
            bne         :-
@room:
            lda         0,x
            sta         g_a,y
            lda         1,x
            sta         g_a + 1,y
            lda         2,x
            sta         g_a + 2,y
            iny
            iny
            iny
            sty         g_n
            rts
; The byte at ov has changed: nothing's the same as it
g_kill:
            ldy         #0                                  ; (From)
            ldx         #0                                  ; (To)
@next:
            cpy         g_n
            beq         @end
            lda         g_a,y
            cmp         #O_MEM
            bne         @keep
            lda         g_a + 1,y
            cmp         ov
            bne         @keep
            lda         g_a + 2,y
            cmp         ov + 1
            beq         @drop
@keep:
            lda         g_a,y
            sta         g_a,x
            lda         g_a + 1,y
            sta         g_a + 1,x
            lda         g_a + 2,y
            sta         g_a + 2,x
            inx
            inx
            inx
@drop:
            iny
            iny
            iny
            bra         @next
@end:
            stx         g_n
            lda         g_y
            cmp         #O_MEM
            bne         @p
            lda         g_y + 1
            cmp         ov
            bne         @p
            lda         g_y + 2
            cmp         ov + 1
            bne         @p
            stz         g_y
@p:
            lda         g_p
            beq         @rts
            lda         g_px
            cmp         #O_MEM
            bne         @rts
            lda         g_px + 1                            ; (Its high byte, next to it, too)
            ldx         g_px + 2
            cmp         ov
            bne         :+
            cpx         ov + 1
            beq         @gone
:
            inc
            bne         :+
            inx
:
            cmp         ov
            bne         @rts
            cpx         ov + 1
            bne         @rts
@gone:
            stz         g_p
@rts:
            rts
; .A stored at ov; at .A, .X.  And 0
g_sta_at:
            STAX        ov
g_sta:
            lda         #$85
            jsr         e_m
            jsr         g_kill
            lda         #O_MEM
            sta         g_op
            MOVR        g_op + 1, ov
            ldy         g_n
            cpy         #12
            bcc         @room
            ldy         #0
:
            lda         g_a + 3,y
            sta         g_a,y
            iny
            cpy         #9
            bne         :-
@room:
            ldx         #0
:
            lda         g_op,x
            sta         g_a,y
            iny
            inx
            cpx         #3
            bne         :-
            sty         g_n
            rts
g_stz_at:
            STAX        ov
g_stz:
            lda         #$64
            jsr         e_m
            jmp         g_kill
.bss
g_op:       .res        3
.segment "CODE2"
; .Y the operand at .X, if it isn't already
g_ldy:
            lda         g_y
            cmp         0,x
            bne         @not
            lda         g_y + 1
            cmp         1,x
            bne         @not
            lda         g_y + 2
            cmp         2,x
            beq         @rts
@not:
            phx
            jsr         g_has
            bcc         :+
            lda         #$A8                                ; tay
            jsr         e_1
            bra         :++
:
            lda         #$A4                                ; ldy
            jsr         e_o
:
            plx
            lda         0,x
            sta         g_y
            lda         1,x
            sta         g_y + 1
            lda         2,x
            sta         g_y + 2
            stz         g_nz
@rts:
            rts
; N and Z .A's
g_flags:
            lda         g_nz
            bne         :+
            EMIT        $09, 0                              ; ora #0
            lda         #1
            sta         g_nz
:
            rts

; ---- Labels and branches: what the registers hold at each branch to a label is kept, and at the label, only what all of them agree on.
; A label.  OUT: .A
new_l:
            inc         nl
            beq         @long
            ldx         nl
            stz         l_pend,x
            txa
            rts
@long:
            jmp         too_long
; A branch or a label noted, at the code's end: .A the branch (0: a label), .X the label.  Keeps .X
fixed:
            pha
            lda         nfix + 1
            cmp         #>MAXFIX
            bcs         long2
            inc         nfix
            bne         :+
            inc         nfix + 1
:
            MOVR        p1, fixend
            lda         cp
            sta         (p1)
            ldy         #1
            lda         cp + 1
            sta         (p1),y
            iny
            pla
            sta         (p1),y
            iny
            txa
            sta         (p1),y
            clc
            lda         p1
            adc         #4
            sta         fixend
            bcc         :+
            inc         fixend + 1
:
            rts
.assert     <MAXFIX = 0, error, "fixed: MAXFIX is pages"
long2:
            jmp         too_long
; The branch .A to the label .X
BRA_             = $80
br:
            bit         g_dead
            bpl         :+
            rts
:
            pha
            jsr         fixed
            lda         #0                                  ; (Its two bytes)
            sta         (cp)
            ldy         #1
            sta         (cp),y
            clc
            lda         cp
            adc         #2
            sta         cp
            bcc         :+
            inc         cp + 1
:
            lda         l_pend,x
            bmi         @done                               ; (LOOPED)
            bne         @join
            ldy         npend                               ; The first to it: as it is here
            beq         long2
            dey
            sty         npend
            lda         pendfree,y
            sta         l_pend,x
            jsr         pend_at
            ldy         #G_SIZE - 1
:
            lda         g_n,y
            sta         (p1),y
            dey
            bpl         :-
            bra         @done
@join:
            jsr         pend_at
            ldx         #0                                  ; What's kept, as it is here
            jsr         g_join
@done:
            pla
            cmp         #BRA_
            bne         :+
            dec         g_dead
:
            rts
; .A: a place among PENDS.  OUT: p1 it.  Keeps .X
pend_at:
            dec
            stz         p1 + 1
            asl                                             ; 24 each
            asl
            asl
            rol         p1 + 1
            sta         p1
            ldy         p1 + 1
            asl
            rol         p1 + 1
            clc
            adc         p1
            sta         p1
            tya
            adc         p1 + 1
            adc         #>PENDS
            sta         p1 + 1
            rts
.assert     G_SIZE <= 24, error, "pend_at: 24 bytes each"
.assert     <PENDS = 0, error, "pend_at: PENDS begins a page"
; What's known only if it's so in both: here, and at p1.  .X: 0, p1's the one changed; 1, here's.  (The same for each but the order of what .A is the
; same as, which is the first's)
g_join:
            ldy         #G_SIZE - 1                         ; Both here: j_s the one that's kept to, j_t the other
:
            lda         (p1),y
            sta         j_t,y
            dey
            bpl         :-
            cpx         #0
            bne         :++
            ldy         #G_SIZE - 1
:
            lda         j_t,y
            pha
            lda         g_n,y
            sta         j_t,y
            pla
            sta         j_s,y
            dey
            bpl         :-
            bra         @both
:
            ldy         #G_SIZE - 1
:
            lda         g_n,y
            sta         j_s,y
            dey
            bpl         :-
@both:
            phx
            ldy         #0                                  ; .A's: those of j_s that are in j_t
            ldx         #0
@next:
            cpy         j_s + G_N
            beq         @end
            phx
            ldx         j_t + G_N
            beq         @not
@look:
            lda         j_t + G_A - 3,x
            cmp         j_s + G_A,y
            bne         :+
            lda         j_t + G_A - 2,x
            cmp         j_s + G_A + 1,y
            bne         :+
            lda         j_t + G_A - 1,x
            cmp         j_s + G_A + 2,y
            beq         @in
:
            dex
            dex
            dex
            bne         @look
@not:
            plx
            bra         @on
@in:
            plx
            lda         j_s + G_A,y
            sta         j_s + G_A,x
            lda         j_s + G_A + 1,y
            sta         j_s + G_A + 1,x
            lda         j_s + G_A + 2,y
            sta         j_s + G_A + 2,x
            inx
            inx
            inx
@on:
            iny
            iny
            iny
            bra         @next
@end:
            stx         j_s + G_N
            ldx         #2                                  ; .Y's
:
            lda         j_s + G_Y,x
            cmp         j_t + G_Y,x
            bne         :+
            dex
            bpl         :-
            bra         :++
:
            stz         j_s + G_Y
:
            lda         j_s + G_P                           ; P's
            beq         @nz
            lda         j_t + G_P
            beq         @nop
            ldx         #2
            lda         j_s + G_PX                          ; (None and none, or the same)
            ora         j_t + G_PX
            bne         :+
            ldx         #0
:
            lda         j_s + G_PX,x
            cmp         j_t + G_PX,x
            bne         @nop
            dex
            bpl         :-
            lda         j_s + G_PAT
            cmp         j_t + G_PAT
            bne         @nop
            lda         j_s + G_PAT + 1
            cmp         j_t + G_PAT + 1
            beq         @nz
@nop:
            stz         j_s + G_P
@nz:
            lda         j_t + G_NZ
            bne         :+
            stz         j_s + G_NZ
:
            plx
            beq         @there
            ldy         #G_SIZE - 1
:
            lda         j_s,y
            sta         g_n,y
            dey
            bpl         :-
            rts
@there:
            ldy         #G_SIZE - 1
:
            lda         j_s,y
            sta         (p1),y
            dey
            bpl         :-
            rts
.bss
j_s:        .res        G_SIZE
j_t:        .res        G_SIZE
.segment "CODE2"
; The label .A is here
at:
            tax
            ldy         l_pend,x                            ; (Nothing branches to it: nothing changes)
            bne         :+
            rts
:
            stz         l_pend,x
            tya                                             ; Its place is free
            ldy         npend
            sta         pendfree,y
            inc         npend
            phx
            jsr         pend_at
            bit         g_dead
            bmi         @as
            ldx         #1
            jsr         g_join
            bra         @on
@as:
            ldy         #G_SIZE - 1
:
            lda         (p1),y
            sta         g_n,y
            dey
            bpl         :-
@on:
            stz         g_dead
            plx
            lda         #0
            jmp         fixed
; The label .A is here, and what's after it is done again and again: nothing's known
loop_l:
            pha
            jsr         g_fresh
            plx
            lda         #LOOPED
            sta         l_pend,x
            lda         #0
            jmp         fixed
; The branch .A if it's so, to the label .X; its opposite if it isn't, to .Y; the one that's 0, on past it
go:
            cpx         #0
            beq         :+
            phy
            jsr         br
            plx
            beq         :++
            lda         #BRA_
            jmp         br
:
            eor         #$20
            phy
            plx
            jmp         br
:
            rts
; The end: .A (rts); or .A (jmp) to ov
e_end:
            jsr         e_1
            bra         :+
e_endjmp:
            jsr         e_abs
:
            lda         #$80
            sta         g_dead
            rts

; ---- The branches' lengths settled, and the code put at its bank's end.  A branch is two bytes, or, when its label's too far, its opposite over a
; jmp (five; a bra, the jmp alone: three), till none is too far.  (In the first bank, which has the room)
.code
PLACES          = nodes         ; (The tree's done with.)  Each label's place in the code, 2 bytes
settle:
            jsr         f_first                             ; Where each label is, with the branches that are long so far
@place:
            jsr         f_step
            bcs         @far
            bne         @place
            jsr         f_place
            lda         f_to
            sta         (p2)
            ldy         #1
            lda         f_to + 1
            sta         (p2),y
            bra         @place
@far:
            stz         f_grew                              ; Those that are too far now
            jsr         f_first
@each:
            jsr         f_step
            bcs         @end
            beq         @each
            lsr
            bcs         @each
            jsr         f_dist
            clc                                             ; (-128 to 127?)
            adc         #$80
            txa
            adc         #0
            beq         @each
            lda         f_m
            ora         #1
            ldy         #2
            sta         (p1),y
            dec         f_grew
            bra         @each
@end:
            lda         f_grew
            bne         settle
            sec                                             ; How long it all is
            lda         cp
            sbc         #<CODE
            sta         f_end
            lda         cp + 1
            sbc         #>CODE
            sta         f_end + 1
            clc
            lda         f_end
            adc         f_more
            sta         t4
            tay
            lda         f_end + 1
            adc         f_more + 1
            tax
            bne         :+
            cpy         #3                                  ; (3 at least: room for a jmp, if it's defined again)
            bcs         :+
            ldy         #3
:
            stz         t5
            cpx         #0
            beq         :+
            dec         t5
:
            lda         cf + F_BANK
            sta         lbank
            tya
            jsr         lay
            MOVR        f_end, cp
            LDR         cp, CODE
            jsr         f_first
@rec:
            jsr         f_step
            bcs         @tail
            pha
            jsr         f_copyto                            ; The code up to it
            pla
            beq         @rec
            clc                                             ; (Past its two bytes)
            lda         cp
            adc         #2
            sta         cp
            bcc         :+
            inc         cp + 1
:
            lda         f_m
            lsr
            bcs         @long
            asl
            jsr         lay1
            jsr         f_dist
            jsr         lay1
            bra         @rec
@long:
            asl
            cmp         #BRA_
            beq         :+
            eor         #$20
            jsr         lay1
            lda         #3
            jsr         lay1
:
            lda         #$4C
            jsr         lay1
            jsr         f_place
            clc
            lda         (p2)
            adc         lay_at
            jsr         lay1
            ldy         #1
            lda         (p2),y
            adc         lay_at + 1
            jsr         lay1
            bra         @rec
@tail:
            LDR         p1, f_end
            jsr         f_copyto
            lda         t5
            bne         @rts
:
            lda         t4
            cmp         #3
            bcs         @rts
            lda         #$EA
            jsr         lay1
            inc         t4
            bra         :-
@rts:
            rts
; The first of FIXES next; and the next: f_to where it is now, f_m and f_l it, p1 where it's kept.  OUT: C = 1: there's none; .A f_m
f_first:
            LDR         np, FIXES
            stz         f_more
            stz         f_more + 1
            rts
f_step:
            lda         np
            cmp         fixend
            bne         :+
            lda         np + 1
            cmp         fixend + 1
            beq         @rts                                ; (C = 1)
:
            MOVR        p1, np
            clc
            lda         (np)
            adc         f_more
            sta         f_to
            ldy         #1
            lda         (np),y
            and         #$7F                                ; (From the code's start)
            adc         f_more + 1
            sta         f_to + 1
            ldy         #3
            lda         (np),y
            sta         f_l
            dey
            lda         (np),y
            sta         f_m
            lsr
            bcc         @short
            ldx         #1                                  ; A long one: what's after it is further on
            cmp         #BRA_ / 2
            beq         :+
            ldx         #3
:
            clc
            txa
            adc         f_more
            sta         f_more
            bcc         @short
            inc         f_more + 1
@short:
            clc
            lda         np
            adc         #4
            sta         np
            bcc         :+
            inc         np + 1
:
            clc
            lda         f_m
@rts:
            rts
; f_l's place: p2
f_place:
            stz         p2 + 1
            lda         f_l
            asl
            rol         p2 + 1
            adc         #<PLACES
            sta         p2
            lda         p2 + 1
            adc         #>PLACES
            sta         p2 + 1
            rts
; How far f_l's place is from after the branch at f_to: .A, .X
f_dist:
            jsr         f_place
            clc                                             ; (2 more)
            lda         (p2)
            sbc         f_to
            php
            tax
            ldy         #1
            lda         (p2),y
            plp
            sbc         f_to + 1
            tay
            txa
            sec
            sbc         #1
            pha
            tya
            sbc         #0
            tax
            pla
            rts
; The code from cp to the word at p1, put in the bank
f_copyto:
            lda         (p1)
            sta         t2
            ldy         #1
            lda         (p1),y
            sta         t3
@next:
            lda         cp
            cmp         t2
            bne         :+
            lda         cp + 1
            cmp         t3
            beq         @rts
:
            lda         (cp)
            jsr         lay1
            inc         cp
            bne         @next
            inc         cp + 1
            bra         @next
@rts:
            rts

.segment "CODE2"
; ---- A word of its own for a while: the same one each time it's so many in use.  OUT: .A, .X
tmp:
            lda         nt
            cmp         ntmps
            bcc         @have
            cmp         #MAXTMP
            bcc         :+
            jsr         at_e
            NO          M_TEMPS
:
            lda         #2
            jsr         space
            pha
            lda         ntmps
            asl
            tay
            pla
            sta         tmps,y
            txa
            sta         tmps + 1,y
            inc         ntmps
@have:
            lda         nt
            inc         nt
            asl
            tay
            ldx         tmps + 1,y
            lda         tmps,y
            rts
