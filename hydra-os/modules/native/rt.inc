; ****************************************************************************
; rt.inc - what the code it makes uses, to be copied: a bank's head (in every bank, at the same place), and the routines a bank has
; only if they're wanted.  nativegen.js's HEAD and RT, the same bytes.  native.s has it

.rodata
; A bank's head, as natives.inc finds it ("NV", the form, which bank it is, the banks' numbers), and the code every bank has: a call
; into another bank (its address in H, its bank's number .X), a byte of another bank's (at P, its bank .X), and the ways out in the
; middle: Ctrl-C (128), and a check that fails (129: the value .A, .X in M; where its message is, in N)
headcode:
            .byte       "NV", FORM, 0, 0, 0, 0, 0, 0, 0, 0, 0
.assert     * - headcode = HEADCODE - BUF0, error, "headcode: where it goes"
.org HEADCODE
h_in:
            jmp         (Z_H)
h_stop:
            lda         #128
h_out:
            ldx         A_NSP
            txs
            rts
h_hop:
            lda         $00
            pha
            lda         T_BANKS,x
            sta         $00
            jsr         h_in
            sta         Z_T
            pla
            sta         $00
            lda         Z_T
            rts
h_get:
            ldy         $00
            lda         T_BANKS,x
            sta         $00
            lda         (Z_P)
            sty         $00
            rts
h_put:
            ldy         $00
            pha
            lda         T_BANKS,x
            sta         $00
            pla
            sta         (Z_P)
            sty         $00
            rts
h_fail:
            sta         Z_M
            stx         Z_M + 1
            pla
            sta         Z_N
            pla
            sta         Z_N + 1
            lda         #129
            bra         h_out
HEADSIZE        = * - HEADCODE
.reloc

.rodata
; The routines: a product (M by N, to .A and .X: 16 bits by 16, by 8); a quotient and what's left (M by N, to M and R: 16 bits by 16, by 8, 8
; by 8; either below 0); a number's opposite; a shift by .Y (.A and .X); and the checks' (C = 1: past 16 bits)
rr_mul:
            stz         Z_R
            stz         Z_R + 1
            ldy         #16
@1:
            asl         Z_R
            rol         Z_R + 1
            asl         Z_N
            rol         Z_N + 1
            bcc         @2
            clc
            lda         Z_R
            adc         Z_M
            sta         Z_R
            lda         Z_R + 1
            adc         Z_M + 1
            sta         Z_R + 1
@2:
            dey
            bne         @1
            lda         Z_R
            ldx         Z_R + 1
            rts
rr_mul8:
            stz         Z_R
            lda         #0
            ldy         #8
@1:
            asl
            rol         Z_R
            asl         Z_N
            bcc         @2
            clc
            adc         Z_M
            tax
            lda         Z_R
            adc         Z_M + 1
            sta         Z_R
            txa
@2:
            dey
            bne         @1
            ldx         Z_R
            rts
rr_div:
            stz         Z_R
            stz         Z_R + 1
            ldy         #16
@1:
            asl         Z_M
            rol         Z_M + 1
            rol         Z_R
            rol         Z_R + 1
            sec
            lda         Z_R
            sbc         Z_N
            tax
            lda         Z_R + 1
            sbc         Z_N + 1
            bcc         @2
            stx         Z_R
            sta         Z_R + 1
            inc         Z_M
@2:
            dey
            bne         @1
            rts
rr_div8:
            lda         #0
            stz         Z_R + 1
            ldy         #16
@1:
            asl         Z_M
            rol         Z_M + 1
            rol
            bcs         @2
            cmp         Z_N
            bcc         @3
@2:
            sbc         Z_N
            inc         Z_M
@3:
            dey
            bne         @1
            sta         Z_R
            rts
rr_div88:
            lda         #0
            stz         Z_R + 1
            stz         Z_M + 1
            ldy         #8
@1:
            asl         Z_M
            rol
            bcs         @2
            cmp         Z_N
            bcc         @3
@2:
            sbc         Z_N
            inc         Z_M
@3:
            dey
            bne         @1
            sta         Z_R
            rts
rr_sdiv:
            lda         Z_M + 1
            pha
            eor         Z_N + 1
            pha
            ldx         #0
            bit         Z_M + 1
            bpl         sd_1
f_sdiv1:
            jsr         $FFFF
sd_1:
            ldx         #2
            bit         Z_N + 1
            bpl         sd_2
f_sdiv2:
            jsr         $FFFF
sd_2:
f_sdiv3:
            jsr         $FFFF
            ldx         #0
            pla
            bpl         sd_3
f_sdiv4:
            jsr         $FFFF
sd_3:
            ldx         #4
            pla
            bpl         sd_4
f_sdiv5:
            jmp         $FFFF
sd_4:
            rts
rr_neg:
            sec
            lda         #0
            sbc         Z_M,x
            sta         Z_M,x
            lda         #0
            sbc         Z_M + 1,x
            sta         Z_M + 1,x
            rts
rr_shl:
            stx         Z_T
            cpy         #0
            beq         @2
@1:
            asl
            rol         Z_T
            dey
            bne         @1
@2:
            ldx         Z_T
            rts
rr_shr:
            stx         Z_T
            cpy         #0
            beq         @2
@1:
            cpx         #128
            ror         Z_T
            ror
            ldx         Z_T
            dey
            bne         @1
@2:
            ldx         Z_T
            rts
rr_cshl:
            stx         Z_T
            cpy         #0
            beq         @2
@1:
            asl
            rol         Z_T
            bcs         @3
            bmi         @4
@5:
            dey
            bne         @1
@2:
            ldx         Z_T
            clc
            rts
@3:
            bmi         @5
@4:
            sec
            rts
rr_cmul:
            lda         Z_M + 1
            eor         Z_N + 1
            pha
            ldx         #0
            bit         Z_M + 1
            bpl         cm_1
f_cmul1:
            jsr         $FFFF
cm_1:
            ldx         #2
            bit         Z_N + 1
            bpl         cm_2
f_cmul2:
            jsr         $FFFF
cm_2:
            stz         Z_R
            stz         Z_R + 1
            ldy         #16
cm_3:
            asl         Z_R
            rol         Z_R + 1
            bcs         cm_7
            asl         Z_N
            rol         Z_N + 1
            bcc         cm_4
            clc
            lda         Z_R
            adc         Z_M
            sta         Z_R
            lda         Z_R + 1
            adc         Z_M + 1
            sta         Z_R + 1
            bcs         cm_7
cm_4:
            dey
            bne         cm_3
            ldx         #4
            pla
            bpl         cm_5
f_cmul3:
            jsr         $FFFF
            lda         Z_R + 1
            beq         cm_6
            bpl         cm_8
            bra         cm_6
cm_5:
            lda         Z_R + 1
            bmi         cm_8
cm_6:
            lda         Z_R
            ldx         Z_R + 1
            clc
            rts
cm_7:
            pla
cm_8:
            sec
            rts
rr_end:
; Which is which, in the order the state has them; where each begins; and the calls of neg and div in them
.enum
RT_MUL
RT_MUL8
RT_DIV
RT_DIV8
RT_DIV88
RT_SDIV
RT_NEG
RT_SHL
RT_SHR
RT_CSHL
RT_CMUL
RTS_N
.endenum
rt_from:    .word       rr_mul, rr_mul8, rr_div, rr_div8, rr_div88, rr_sdiv, rr_neg, rr_shl, rr_shr, rr_cshl, rr_cmul, rr_end
RT_MAX          = rr_end - rr_cmul
sdiv_fix:   .byte       f_sdiv1 + 1 - rr_sdiv, f_sdiv2 + 1 - rr_sdiv, f_sdiv4 + 1 - rr_sdiv, f_sdiv5 + 1 - rr_sdiv
SDIV_DIV        = f_sdiv3 + 1 - rr_sdiv
cmul_fix:   .byte       f_cmul1 + 1 - rr_cmul, f_cmul2 + 1 - rr_cmul, f_cmul3 + 1 - rr_cmul
THUNK           = 13            ; (far's)

.bss
rt_n:       .res        1
rt_neg:     .res        2
rt_div:     .res        2
rt_buf:     .res        128
.assert     RT_MAX <= 128, error, "rt_buf: the longest routine"
.code
; The routine .A (RT_*) in the function's bank: put there, if it isn't yet, with what it needs.  OUT: .A, .X its address
rt:
            pha
            jsr         rt_there
            jcs         @have
            cmp         #RT_SDIV
            beq         @sdiv
            cmp         #RT_CMUL
            bne         @plain
            lda         #RT_NEG
            jsr         rt
            STAX        rt_neg
            bra         @plain
@sdiv:
            lda         #RT_NEG
            jsr         rt
            STAX        rt_neg
            lda         #RT_DIV
            jsr         rt
            STAX        rt_div
@plain:
            pla
            pha
            asl
            tay
            sec
            lda         rt_from,y
            sta         np
            lda         rt_from + 2,y
            sbc         np
            sta         rt_n
            lda         rt_from + 1,y
            sta         np + 1
            ldy         #0
:
            lda         (np),y
            sta         rt_buf,y
            iny
            cpy         rt_n
            bne         :-
            pla
            pha
            ldx         #3
            cmp         #RT_SDIV
            beq         @fix4
            ldx         #2
            cmp         #RT_CMUL
            bne         @lay
:
            ldy         cmul_fix,x
            jsr         @neg
            dex
            bpl         :-
            bra         @lay
@fix4:
            ldy         sdiv_fix,x
            jsr         @neg
            dex
            bpl         @fix4
            MOVR        rt_buf + SDIV_DIV, rt_div
@lay:
            lda         rt_n
            ldx         #0
            jsr         lay
            ldx         #0
:
            lda         rt_buf,x
            jsr         lay1
            inx
            cpx         rt_n
            bne         :-
            pla
            pha
            jsr         rt_there
            iny
            lda         lay_at + 1
            sta         (p1),y
            tax
            dey
            lda         lay_at
            sta         (p1),y
@have:
            ply
            rts
@neg:
            lda         rt_neg
            sta         rt_buf,y
            lda         rt_neg + 1
            sta         rt_buf + 1,y
            rts
; Is the routine .A in the function's bank?  OUT: C = 1, .A and .X its address; or C = 0, .A kept; (p1),.Y where that goes, and lbank
rt_there:
            pha
            lda         cf + F_BANK
            sta         lbank
            jsr         rts_at
            pla
            pha
            asl
            tay
            iny
            lda         (p1),y
            beq         @no
            tax
            dey
            lda         (p1),y
            ply
            sec
            rts
@no:
            dey
            pla
            clc
            rts

; A way from the bank .X to the function .A, in another: a piece of code there that goes to it, put there the first time.  OUT: .A, .X its
; address.  (A way, 4 bytes in the tables' bank: the bank, the function, the address)
far:
            stx         lbank
            sta         far_g
            MOVR        t0, nfar
            LDR         p1, $8000
            lda         mbank
            sta         $00
@way:
            lda         t0
            ora         t1
            beq         @new
            lda         (p1)
            cmp         lbank
            bne         @not
            ldy         #1
            lda         (p1),y
            cmp         far_g
            bne         @not
            ldy         #3
            lda         (p1),y
            tax
            dey
            lda         (p1),y
            ldy         wbank
            sty         $00
            rts
@not:
            clc
            lda         p1
            adc         #4
            sta         p1
            bcc         :+
            inc         p1 + 1
:
            lda         t0
            bne         :+
            dec         t1
:
            dec         t0
            bra         @way
@new:
            lda         wbank
            sta         $00
            lda         nfar + 1
            cmp         #>MAXFAR
            bcc         :+
            NO0         M_PIECES
:
            lda         p1
            pha
            lda         p1 + 1
            pha
            lda         far_g
            jsr         fget
            lda         #THUNK
            ldx         #0
            jsr         lay
            ldx         #0
:
            ldy         thunk_what,x
            lda         thunk,x
            cpy         #0
            beq         :+
            lda         cg - 1,y
:
            jsr         lay1
            inx
            cpx         #THUNK
            bne         :--
            pla
            sta         p1 + 1
            pla
            sta         p1
            lda         mbank
            sta         $00
            lda         lbank
            sta         (p1)
            ldy         #1
            lda         far_g
            sta         (p1),y
            iny
            lda         lay_at
            sta         (p1),y
            iny
            lda         lay_at + 1
            sta         (p1),y
            lda         wbank
            sta         $00
            inc         nfar
            bne         :+
            inc         nfar + 1
:
            LDAX        lay_at
            rts
.assert     <MAXFAR = 0, error, "far: MAXFAR is pages"
thunk:      .byte       $A9, 0, $85, Z_H, $A9, 0, $85, Z_H + 1, $A2, 0, $4C, <h_hop, >h_hop   ; lda #, sta H, lda #, sta H + 1, ldx #, jmp hop
thunk_what: .byte       0, F_ADDR + 1, 0, 0, 0, F_ADDR + 2, 0, 0, 0, F_BANK + 1, 0, 0, 0
.assert     * - thunk_what = THUNK, error, "far: THUNK"
.bss
far_g:      .res        1
.code
