; ****************************************************************************
; expr.inc - code for numbers: to .A (g8), to .A and .X (g16), to a word or a byte of memory (put16); and a buffer's bytes, read and written.
; nativegen.js's Gen.  native.s has it
;   Each routine here is given its node in .A and .X, which enter makes l_e; l_x, l_y and l_z are its parts then (kids)

G_KEEPS         = l_b - l       ; What g8 and g16 keep: l_e to l_h
PM_ABS          = 0             ; How a byte of a buffer is got at (l_md): at an address known now ...
PM_Y            = 1             ;   at one and .Y ...
PM_P            = 2             ;   through P ...
PM_FAR          = 3             ;   in another bank

.bss
t_yes:      .res        1                                   ; test's labels
t_no:       .res        1
put_t:      .res        2                                   ; put16's: where ...
put_b:      .res        1                                   ;   and whether it's a byte
w_m:        .res        1                                   ; What's said of a byte that isn't one: M_* (0: nothing) ...
w_1:        .res        1                                   ;   and of which buffer, variable, or function ...
w_2:        .res        1                                   ;   and its argument
in_n:       .res        2                                   ; within's size
pl_i:       .res        2                                   ; place's index ...
pl_less:    .res        1                                   ;   and how many bytes more than one are wanted there

.segment "CODE2"
; Checks wanted?  OUT: Z = 0 if so.  Keeps .X, .Y
checks:
            lda         opts
            and         #O_CHECK
            rts

; The operands of the node .A, .X, if it needs no work: slo its low byte, shi its high one.  OUT: C = 1 if it does; np it
opnd_x:
            LDAX        l_x
            bra         opnd
opnd_y:
            LDAX        l_y
            bra         opnd
opnd_e:
            LDAX        l_e
opnd:
            STAX        np
            lda         (np)
            beq         op_num
            cmp         #OP_VAR
            beq         op_var
            cmp         #OP_TMP
            beq         op_tmp
            cmp         #OP_GET
            beq         op_get
op_no:
            sec
            rts
op_num:
            ldy         #N_V + 1
            lda         (np),y
            tax
            dey
            lda         (np),y
; The number .A, .X: as operands
imm_ax:
            sta         slo + 1
            stx         shi + 1
            lda         #O_IMM
            sta         slo
            sta         shi
            stz         slo + 2
            stz         shi + 2
            clc
            rts
op_tmp:
            ldy         #N_W
            lda         (np),y
            pha
            dey
            lda         (np),y
            tax
            dey
            lda         (np),y
            jsr         mem_ax
            pla
            bne         op_byte
            rts
op_byte:                                                      ; (A byte's high one is 0)
            lda         #O_IMM
            sta         shi
            stz         shi + 1
            stz         shi + 2
            clc
            rts
op_var:
            ldy         #N_V
            lda         (np),y
            jsr         v_at2
            ldy         #V_ADDR + 1
            lda         (p1),y
            tax
            dey
            lda         (p1),y
            jsr         mem_ax
            ldy         #V_FLAGS
            lda         (p1),y
            lsr                                             ; (VF_BYTE)
            bcs         op_byte
            rts
op_get:
            ldy         #N_KID                              ; A byte of a buffer in this bank, its place known
            lda         (np),y
            sta         p2
            iny
            lda         (np),y
            sta         p2 + 1
            lda         (p2)
            bne         op_no
            ldy         #N_V
            lda         (np),y
            jsr         buf_at
            ldy         #B_BANK
            lda         (p1),y
            cmp         cf + F_BANK
            bne         op_no
            iny
            clc
            lda         (p1),y
            ldy         #N_V
            adc         (p2),y
            pha
            ldy         #B_AT + 1
            lda         (p1),y
            ldy         #N_V + 1
            adc         (p2),y
            tax
            pla
            jsr         mem_ax
            bra         op_byte
; The word at .A, .X: as operands
mem_ax:
            sta         slo + 1
            stx         slo + 2
            clc
            adc         #1
            sta         shi + 1
            txa
            adc         #0
            sta         shi + 2
            lda         #O_MEM
            sta         slo
            sta         shi
            clc
            rts
; slo and shi to rlo and rhi; to qlo and qhi
to_r:
            ldx         #5
:
            lda         slo,x
            sta         rlo,x
            dex
            bpl         :-
            rts
to_q:
            ldx         #5
:
            lda         slo,x
            sta         qlo,x
            dex
            bpl         :-
            rts
.assert     shi = slo + 3 .and qhi = qlo + 3 .and rhi = rlo + 3, lderror, "to_r, to_q: a pair together"

; Does l_x write what l_y reads or writes, or l_y what l_x does?  OUT: C = 1 if so.  clash: the nodes .A, .X and l_y
clash_xy:
            LDAX        l_x
clash:
            STAX        np
            ldy         #N_KT
            lda         (np),y
            and         #FX_MASK
            sta         t0
            lsr
            lsr
            ora         t0
            and         (l_y),y
            and         #FX_WM | FX_WV
            bne         @yes
            lda         (l_y),y
            and         #FX_MASK
            sta         t1
            lsr
            lsr
            ora         t1
            and         t0
            and         #FX_WM | FX_WV
            bne         @yes
            clc
            rts
@yes:
            sec
            rts
; l_y the one that needs no work, if only one of them does and either may go first: l_x and l_y changed about
turn:
            jsr         opnd_y
            bcc         swap_rts
            jsr         opnd_x
            bcs         swap_rts
            jsr         clash_xy
            bcs         swap_rts
swap_xy:
            ldx         #1
:
            lda         l_x,x
            ldy         l_y,x
            sta         l_y,x
            sty         l_x,x
            dex
            bpl         :-
swap_rts:
            rts
; l_y's number, if it's known and a byte or -1: .A, and C = 0; C = 1 if not
one_y:
            lda         (l_y)
            bne         @no
            ldy         #N_V + 1
            lda         (l_y),y
            iny
            ora         (l_y),y
            bne         @minus
            ldy         #N_V
            lda         (l_y),y
            cmp         #1
            bne         @no
            clc
            rts
@minus:
            lda         (l_y),y
            dey
            and         (l_y),y
            dey
            and         (l_y),y
            cmp         #$FF
            bne         @no
            clc
            rts
@no:
            sec
            rts

; The parts of a do, from l_x on, done for what they do, but the last, which l_x is then
do_st:
            ENTER       0
@next:
            ldy         #N_NEXT + 1
            lda         (l_x),y
            beq         @done
            WITH        l_x, st
            jsr         next_x
            bra         @next
@done:
            jmp         leave
; l_x on to the next
next_x:
            ldy         #N_NEXT
            lda         (l_x),y
            tax
            iny
            lda         (l_x),y
            sta         l_x + 1
            stx         l_x
            rts
; The labels l_1 and l_2, for an if: past it, if it isn't so
if_else:
            stz         t_yes
            lda         l_1
            sta         t_no
            LDAX        l_x
            jmp         test
two_l:
            jsr         new_l
            sta         l_1
            jsr         new_l
            sta         l_2
            rts
; On to l_2, and l_1 is here
else:
            lda         #BRA_
            ldx         l_2
            jsr         br
            lda         l_1
            jmp         at

; ---- A number to .A: its low byte
g8:
            ENTER       G_KEEPS
            jsr         kids
            jsr         opnd_e
            bcs         @work
            jsr         num_e
            ldx         #slo
            jsr         g_lda
            jmp         leave
@work:
            jsr         num_e
            lda         (l_e)
            asl
            tax
            jmp         (g8_by,x)
g8_by:      .word       g8_16, g8_16, g8_16, g8_get, g8_16, g8_16, g8_16, g8_peek, g8_call       ; num var tmp get t nil nop peek call
            .word       g8_16, g8_16, g8_16                                                      ; fdread fdwrite fdseek
            .word       g8_add, g8_sub, g8_16, g8_and, g8_or, g8_xor, g8_least, g8_least, g8_16, g8_16, g8_shl, g8_shr
            .word       g8_16, g8_16, g8_16, g8_16, g8_16, g8_16, g8_16, g8_16                   ; (tests: none is a number)
            .word       g8_if, g8_do
.assert     * - g8_by = 2 * (OP_DO + 1), error, "g8_by: one for each op"
g8_16:
            WITH        l_e, g16
            stz         g_nz
            jmp         leave
g8_get:
            WITH        l_e, get
            jmp         leave
g8_call:
            WITH        l_e, call
            jmp         leave
g8_add:
            jsr         one_y
            bcs         @two
            pha
            WITH        l_x, g8
            pla
            bmi         :+
            lda         #$1A                                ; inc
            bra         :++
:
            lda         #$3A                                ; dec
:
            jsr         g_alu0
            jmp         leave
@two:
            lda         #$65                                ; adc, clc before it
            ldx         #$18
            bra         g8_either
g8_sub:
            lda         #$E5                                ; sbc, sec
            sta         l_k
            lda         #$38
            sta         l_h
            bra         g8_two
g8_and:
            lda         (l_y)
            bne         :+
            ldy         #N_V
            lda         (l_y),y
            inc
            bne         :+
            WITH        l_x, g8                             ; (Its low byte as it is)
            jmp         leave
:
            lda         #$25
            bra         g8_bits
g8_or:
            lda         #$05
            bra         g8_bits
g8_xor:
            lda         #$45
g8_bits:
            ldx         #0
g8_either:
            sta         l_k
            stx         l_h
            jsr         turn
g8_two:                                                     ; l_x and l_y, by l_k (its zero page form), l_h before it
            lda         nt
            sta         l_n
            jsr         pair
            lda         l_h
            beq         :+
            jsr         e_1
:
            lda         l_k
            ldx         #slo
            jsr         g_alu
g8_done:
            lda         l_n
            sta         nt
            jmp         leave
g8_shl:
            lda         #$0A
            bra         :+
g8_shr:
            jsr         byte_x
            bcc         g8_wide
            lda         #$4A
:
            sta         l_k
            lda         (l_y)
            bne         g8_wide
            WITH        l_x, g8
            ldy         #N_V
            lda         (l_y),y
            cmp         #8
            bcs         @none
            tax
            beq         @done
:
            phx
            lda         l_k
            jsr         g_alu0
            plx
            dex
            bne         :-
@done:
            jmp         leave
@none:
            lda         #0
            tax
            jsr         imm_ax
            ldx         #slo
            jsr         g_lda
            jmp         leave
g8_wide:
            jmp         g8_16
g8_least:
            jsr         byte_x
            bcc         g8_wide
            jsr         byte_y
            bcc         g8_wide
            jsr         new_l
            sta         l_1
            lda         nt
            sta         l_n
            jsr         pair
            lda         #$C5                                ; cmp
            ldx         #slo
            jsr         e_o
            jsr         g_lost
            lda         (l_e)
            cmp         #OP_MIN
            beq         :+
            lda         #$B0                                ; bcs
            bra         :++
:
            lda         #$90                                ; bcc
:
            ldx         l_1
            jsr         br
            ldx         #slo
            jsr         g_lda
            stz         g_n
            lda         l_1
            jsr         at
            stz         g_nz
            jmp         g8_done
g8_peek:
            lda         (l_x)
            bne         :+
            jsr         ov_x
            lda         #$AD                                ; lda
            jsr         e_abs
            jsr         g_new
            jmp         leave
:
            WITH        l_x, g16
            EMIT        $85, Z_P, $86, Z_P + 1, $B2, Z_P    ; sta P, stx P + 1, lda (P)
            stz         g_p
            jsr         g_new
            jmp         leave
g8_if:
            jsr         two_l
            jsr         if_else
            WITH        l_y, g8
            jsr         else
            WITH        l_z, g8
            lda         l_2
            jsr         at
            jmp         leave
g8_do:
            jsr         do_st
            WITH        l_x, g8
            jmp         leave
; l_x's number to ov
ov_x:
            ldy         #N_V
            lda         (l_x),y
            sta         ov
            iny
            lda         (l_x),y
            sta         ov + 1
            rts

; l_x in .A, and l_y's low byte slo: worked out into a word of its own, if it has to be (the caller puts nt back)
pair:
            ENTER       0
            jsr         opnd_y
            bcs         @work
            WITH        l_x, g8
            jsr         opnd_y
            jmp         leave
@work:
            jsr         tmp
            STAX        l_t
            jsr         clash_xy
            bcs         @order
            WITH        l_y, g8
            WITH        l_t, g_sta_at
            WITH        l_x, g8
            bra         @done
@order:
            jsr         tmp
            STAX        l_u
            WITH        l_x, g8
            WITH        l_u, g_sta_at
            WITH        l_y, g8
            WITH        l_t, g_sta_at
            WITH        l_u, mem_ax
            ldx         #slo
            jsr         g_lda
@done:
            WITH        l_t, mem_ax
            jmp         leave

; ---- A number to .A and .X
g16:
            ENTER       G_KEEPS
            jsr         kids
            jsr         opnd_e
            bcs         @work
            jsr         num_e
            lda         #$A6                                ; ldx
            ldx         #shi
            jsr         e_o
            stz         g_nz
            ldx         #slo
            jsr         g_lda
            jmp         leave
@work:
            jsr         num_e                               ; l_h: it has to be looked at
            stz         l_h
            ldy         #N_KT
            lda         (np),y
            and         #KT_OVER
            beq         :+
            jsr         checks
            sta         l_h
:
            lda         (l_e)
            tax
            lda         g16_bytes - OP_GET,x
            beq         :+
            jsr         byte_np
            bcs         g16_byte
:
            lda         (l_e)
            asl
            tax
            jmp         (g16_by - 2 * OP_CALL,x)
g16_byte:                                                   ; (A byte: .X is 0)
            WITH        l_e, g8
g16_ldx0:
            EMIT        $A2, 0
            stz         g_nz
            jmp         leave
; Those that are a byte if their kind is: from OP_GET
g16_bytes:  .byte       1, 0, 0, 0, 1, 1, 0, 0, 0                                                ; get t nil nop peek call fdread fdwrite fdseek
            .byte       1, 1, 0, 1, 1, 1, 0, 0, 0, 0, 1, 0                                       ; add sub mul and or xor min max quot rem shl shr
            .byte       0, 0, 0, 0, 0, 0, 0, 0, 1, 1                                             ; (tests) if do
.assert     * - g16_bytes = OP_DO + 1 - OP_GET, error, "g16_bytes: one for each op"
g16_by:     .word       g16_call, g16_fd, g16_fd, g16_fd
            .word       g16_add, g16_sub, g16_sum, g16_and, g16_or, g16_xor, g16_least, g16_least, g16_sum, g16_sum, g16_shl, g16_shr
            .word       0, 0, 0, 0, 0, 0, 0, 0
            .word       g16_if, g16_do
.assert     * - g16_by = 2 * (OP_DO + 1 - OP_CALL), error, "g16_by: one for each op"
g16_call:
            WITH        l_e, call
            jmp         leave
g16_fd:
            WITH        l_e, fd
            jmp         leave
; l_y into a word of its own (l_t; a byte, if .A is $FF and it's one: l_z <> 0), and l_x to .A and .X; or l_x there and l_y as it is
pair16:
            ENTER       0
            sta         l_z
            stz         l_z + 1
            jsr         opnd_y
            bcs         @work
            WITH        l_x, g16
            jmp         leave
@work:
            inc         l_z + 1
            jsr         tmp
            STAX        l_t
            lda         l_z
            beq         :+
            stz         l_z
            jsr         byte_y
            bcc         :+
            dec         l_z
:
            jsr         clash_xy
            bcs         @order
            jsr         y_to_t
            WITH        l_x, g16
            jmp         leave
@order:
            jsr         tmp
            STAX        l_u
            STAX        put_t
            stz         put_b
            stz         w_m
            WITH        l_x, put16
            jsr         y_to_t
            WITH        l_u, mem_ax
            lda         #$A6                                ; ldx
            ldx         #shi
            jsr         e_o
            stz         g_nz
            ldx         #slo
            jsr         g_lda
            jmp         leave
y_to_t:
            MOVR        put_t, l_t
            lda         l_z
            sta         put_b
            stz         w_m
            LDAX        l_y
            jmp         put16
; l_y's operands after it
pair16_y:
            lda         l_z + 1
            bne         :+
            jmp         opnd_y
:
            WITH        l_t, mem_ax
            lda         l_z
            beq         :+
            lda         #O_IMM
            sta         shi
            stz         shi + 1
            stz         shi + 2
:
            rts
g16_add:
            jsr         turn
            lda         #1
            bra         :+
g16_sub:
            lda         #0
:
            sta         l_k                                 ; (1: added)
            lda         nt
            sta         l_n
            lda         #$FF
            jsr         pair16
            jsr         pair16_y
            lda         (l_y)                               ; One below 0: its opposite the other way
            bne         :+
            ldy         #N_W
            lda         (l_y),y
            bpl         :+
            jsr         minus_s
            lda         l_k
            eor         #1
            sta         l_k
:
            jsr         pre_op
            ldx         #slo
            jsr         g_alu
            lda         l_h
            bne         @whole
            jsr         hi_is0
            bne         @whole
            jsr         new_l                               ; (Its high byte 0: only the carry)
            sta         l_1
            jsr         g_lost
            jsr         carry_br
            ldx         l_1
            jsr         br
            lda         #$CA                                ; dex
            ldx         l_k
            beq         :+
            lda         #$E8                                ; inx
:
            jsr         e_1
            lda         l_1
            jsr         at
            bra         @done
@whole:
            EMIT        $85, Z_T, $8A                       ; sta T, txa
            jsr         add_op
            ldx         #shi
            jsr         e_o
            EMIT        $AA                                 ; tax
            jsr         g_lost
            lda         l_h
            beq         :+
            lda         #$50                                ; bvc
            jsr         past
:
            EMIT        $A5, Z_T                            ; lda T
@done:
            jsr         g_lost
g16_done:
            lda         l_n
            sta         nt
            jmp         leave
; slo, shi the opposite of l_y's number
minus_s:
            sec
            ldy         #N_V
            lda         #0
            sbc         (l_y),y
            pha
            iny
            lda         #0
            sbc         (l_y),y
            tax
            pla
            jmp         imm_ax
; l_k 1: clc, and .A adc; 0: sec, sbc.  add_op: .A alone.  carry_br: the branch if there's nothing to carry
pre_op:
            lda         #$18
            ldx         l_k
            bne         :+
            lda         #$38
:
            jsr         e_1
add_op:
            lda         #$65
            ldx         l_k
            bne         :+
            lda         #$E5
:
            rts
carry_br:
            lda         #$90
            ldx         l_k
            bne         :+
            lda         #$B0
:
            rts
; Is shi the byte 0?  OUT: Z = 1 if so
hi_is0:
            lda         shi
            cmp         #O_IMM
            bne         :+
            lda         shi + 1
:
            rts
g16_and:
            lda         #$25
            bra         g16_bits
g16_or:
            lda         #$05
            bra         g16_bits
g16_xor:
            lda         #$45
g16_bits:
            sta         l_k
            lda         nt
            sta         l_n
            jsr         turn
            lda         #0
            jsr         pair16
            jsr         pair16_y
            lda         l_k
            ldx         #slo
            jsr         e_o
            EMIT        $85, Z_T, $8A                       ; sta T, txa
            lda         l_k
            ldx         #shi
            jsr         e_o
            EMIT        $AA, $A5, Z_T                       ; tax, lda T
            jsr         g_lost
            jmp         g16_done
; .X times the instruction .A (none, if it's 0)
e_times:
            cpx         #0
            beq         :++
:
            phx
            pha
            jsr         e_1
            pla
            plx
            dex
            bne         :-
:
            rts
g16_shl:
            lda         #RT_SHL
            bra         :+
g16_shr:
            lda         #RT_SHR
:
            sta         l_k
            lda         (l_y)
            bne         @asked
            lda         l_h
            beq         @known
@asked:                                                     ; By a number that isn't known, or to be looked at: a routine
            lda         nt
            sta         l_n
            jsr         opnd_y
            bcs         @work
            WITH        l_x, g16
            jsr         opnd_y
            lda         #$A4                                ; ldy
            ldx         #slo
            jsr         e_o
            bra         @call
@work:
            jsr         tmp
            STAX        l_t
            STAX        put_t
            jsr         tmp                                 ; (A second is made, and not used)
            stz         put_b
            stz         w_m
            WITH        l_x, put16
            WITH        l_y, g8
            EMIT        $A8                                 ; tay
            jsr         ldx_lda_t
@call:
            lda         l_k
            ldx         l_h
            beq         :+
            lda         #RT_CSHL
:
            FAR1        rt
            jsr         e_jsr
            jsr         g_lost
            stz         g_y
            lda         l_h
            beq         :+
            lda         #$90                                ; bcc
            jsr         past
:
            jmp         g16_done
@known:
            ldy         #N_V
            lda         (l_y),y
            sta         l_z                                 ; (How far)
            lda         l_k
            cmp         #RT_SHL
            bne         @right
            lda         l_z
            cmp         #8
            bcc         :+
            WITH        l_x, g8                             ; 8 or more up: the low byte is 0
            jmp         @up8
:
            cmp         #4
            bcc         @wide
            jsr         byte_x
            bcc         @wide
            WITH        l_x, g8                             ; A byte 4 to 7 up: its two halves
            EMIT        $85, Z_T                            ; sta T
            sec
            lda         #8
            sbc         l_z
            tax
            lda         #$4A                                ; lsr
            jsr         e_times
            EMIT        $AA, $A5, Z_T                       ; tax, lda T
            ldx         l_z
            lda         #$0A                                ; asl
            jsr         e_times
            jmp         @lost
@up8:
            sec
            lda         l_z
            sbc         #8
            tax
            lda         #$0A                                ; asl
            jsr         e_times
            EMIT        $AA                                 ; tax
            jsr         g_lost
            lda         #0
            tax
            jsr         imm_ax
            ldx         #slo
            jsr         g_lda
            stz         g_nz
            jmp         leave
@right:
            jsr         byte_x
            bcc         @wide
            jmp         g16_byte
@wide:
            WITH        l_x, g16
            jsr         below0
            sta         l_u                                 ; (<> 0: it may be below 0)
            lda         l_k
            cmp         #RT_SHL
            beq         @bits
            lda         l_z
            cmp         #8
            bcc         @bits
            EMIT        $8A, $A2, 0                         ; 8 or more down: txa, ldx #0 (or $FF)
            lda         l_u
            beq         :+
            jsr         new_l
            sta         l_1
            jsr         g_lost
            EMIT        $C9, 128                            ; cmp #128
            lda         #$90                                ; bcc
            ldx         l_1
            jsr         br
            EMIT        $CA                                 ; dex
            lda         l_1
            jsr         at
:
            lda         l_z
            cmp         #8
            beq         @lost
            dec         l_z
            lda         l_u
            beq         :+
            EMIT        $E0, 128, $6A                       ; cpx #128, ror
            bra         :-
:
            EMIT        $4A                                 ; lsr
            bra         :--
@lost:
            jsr         g_lost
            jmp         leave
@bits:
            EMIT        $86, Z_T                            ; stx T
@bit:
            dec         l_z
            bmi         @end
            lda         l_k
            cmp         #RT_SHL
            bne         :+
            EMIT        $0A, $26, Z_T                       ; asl, rol T
            bra         @bit
:
            lda         l_u
            beq         :+
            EMIT        $E0, 128, $66, Z_T, $6A             ; cpx #128, ror T, ror
            bra         @bit
:
            EMIT        $46, Z_T, $6A                       ; lsr T, ror
            bra         @bit
@end:
            EMIT        $A6, Z_T                            ; ldx T
            bra         @lost
; May l_x be below 0?  OUT: .A <> 0 if so
below0:
            ldy         #N_LO + 1
            lda         (l_x),y
            and         #$80
            rts
; ldx and lda of the word l_t
ldx_lda_t:
            WITH        l_t, mem_ax
            lda         #$A6
            ldx         #shi
            jsr         e_o
            lda         #$A5
            ldx         #slo
            jmp         e_o
; jsr .A, .X
e_jsr:
            STAX        ov
            lda         #$20
            jmp         e_abs
g16_least:
            jsr         byte_x
            bcc         @words
            jsr         byte_y
            bcc         @words
            jmp         g16_byte
@words:
            lda         nt
            sta         l_n
            jsr         tmp
            STAX        l_t
            jsr         tmp
            STAX        l_u
            jsr         two_l
            stz         put_b
            stz         w_m
            MOVR        put_t, l_t
            WITH        l_x, put16
            stz         put_b
            stz         w_m
            MOVR        put_t, l_u
            WITH        l_y, put16
            WITH        l_u, mem_ax
            jsr         to_r
            WITH        l_t, mem_ax
            jsr         to_q
            stz         t_yes
            lda         l_1
            sta         t_no
            lda         (l_e)
            ldx         #OP_LT
            cmp         #OP_MIN
            beq         :+
            ldx         #OP_GE
:
            txa
            clc                                             ; (Their difference may be past 16 bits)
            jsr         cmp16
            jsr         ldx_lda_t
            jsr         g_lost
            jsr         else
            MOVR        l_t, l_u
            jsr         ldx_lda_t
            jsr         g_lost
            lda         l_2
            jsr         at
            jsr         g_lost
            jmp         g16_done
g16_if:
            jsr         two_l
            jsr         if_else
            WITH        l_y, g16
            jsr         g_lost
            jsr         else
            WITH        l_z, g16
            jsr         g_lost
            lda         l_2
            jsr         at
            jsr         g_lost
            jmp         leave
g16_do:
            jsr         do_st
            WITH        l_x, g16
            jmp         leave
; A product, a quotient or what's left: l_x and l_y in M and N, by the shortest routine that will do (l_k)
g16_sum:
            lda         nt
            sta         l_n
            lda         (l_e)
            cmp         #OP_MUL
            bne         @div
            jsr         byte_x
            bcc         :+
            jsr         byte_y
            bcs         :+
            jsr         clash_xy
            bcs         :+
            jsr         swap_xy
:
            lda         #RT_CMUL
            ldx         l_h
            bne         @have
            jsr         byte_y
            lda         #RT_MUL8
            bcs         @have
            lda         #RT_MUL
            bra         @have
@div:
            jsr         below0
            bne         @signs
            lda         (l_y),y
            bmi         @signs
            jsr         byte_y
            lda         #RT_DIV
            bcc         @have
            jsr         byte_x
            lda         #RT_DIV8
            bcc         @have
            lda         #RT_DIV88
            bra         @have
@signs:
            lda         #RT_SDIV
@have:
            sta         l_k
            jsr         opnd_y
            bcs         @work
            WITH        l_x, g16
            EMIT        $85, Z_M, $86, Z_M + 1              ; sta M, stx M + 1
            jsr         opnd_y
            lda         #$A5
            ldx         #slo
            jsr         e_o
            EMIT        $85, Z_N                            ; sta N
            lda         #$A5
            ldx         #shi
            jsr         e_o
            EMIT        $85, Z_N + 1                        ; sta N + 1
            bra         @in
@work:
            jsr         tmp
            STAX        l_t
            STAX        put_t
            stz         put_b
            stz         w_m
            WITH        l_x, put16
            WITH        l_y, g16
            EMIT        $85, Z_N, $86, Z_N + 1
            WITH        l_t, mem_ax
            lda         #$A5
            ldx         #slo
            jsr         e_o
            EMIT        $85, Z_M
            lda         #$A5
            ldx         #shi
            jsr         e_o
            EMIT        $85, Z_M + 1
@in:
            jsr         g_fresh
            lda         (l_e)
            cmp         #OP_MUL
            beq         @go
            jsr         checks
            beq         @go
            lda         (l_y)
            beq         @go
            jsr         new_l
            sta         l_1
            EMIT        $A5, Z_N, $05, Z_N + 1              ; lda N, ora N + 1
            lda         #$D0                                ; bne
            ldx         l_1
            jsr         br
            lda         #M_DIV0
            jsr         fail_m
            lda         l_1
            jsr         at
            jsr         g_fresh
@go:
            lda         l_k
            FAR1        rt
            jsr         e_jsr
            lda         l_h
            beq         :+
            lda         #$90                                ; bcc
            jsr         past
:
            lda         (l_e)
            cmp         #OP_MUL
            beq         @done
            cmp         #OP_QUOT
            beq         :+
            EMIT        $A5, Z_R, $A6, Z_R + 1              ; lda R, ldx R + 1
            bra         @done
:
            EMIT        $A5, Z_M, $A6, Z_M + 1
@done:
            jmp         g16_done

; ---- A number stored at put_t: in a byte (put_b), looked at if it's to be (w_m ...); or in a word
put16:
            ENTER       P_KEEPS
            MOVR        l_t, put_t
            lda         put_b
            sta         l_k
            jsr         keep_w
            jsr         kids
            jsr         opnd_e
            php
            jsr         two_l
            jsr         num_e
            lda         (l_e)
            beq         @num
            plp
            jcs         @work
            lda         l_k                                 ; One that needs no work
            bne         @byte
            lda         slo
            cmp         #O_MEM
            bne         :+
            lda         slo + 1
            cmp         l_t
            bne         :+
            lda         slo + 2
            cmp         l_t + 1
            bne         :+
            jmp         leave                               ; (It's there)
:
            ldx         #slo
            jsr         g_lda
            WITH        l_t, g_sta_at
            lda         shi
            cmp         #O_IMM
            beq         @high0
            ldx         #shi
            jsr         g_lda
            jsr         t_up
            jsr         g_sta_at
            jmp         leave
@high0:
            jsr         t_up
            jsr         g_stz_at
            jmp         leave
@num:
            plp
            ldx         #slo
            jsr         @one
            lda         l_k
            bne         :+
            inc         l_t
            bne         @high
            inc         l_t + 1
@high:
            ldx         #shi
            jsr         @one
:
            jmp         leave
@one:                                                       ; (A 0 is stz)
            lda         1,x
            beq         :+
            jsr         g_lda
            LDAX        l_t
            jmp         g_sta_at
:
            LDAX        l_t
            jmp         g_stz_at
@byte:
            jsr         back_w
            WITH        l_e, b8
            WITH        l_t, g_sta_at
            jmp         leave
@work:
            lda         (l_e)
            cmp         #OP_IF
            beq         @if
            cmp         #OP_DO
            beq         @do
            lda         l_k
            bne         @byte
            jsr         byte_e
            bcc         @word
            WITH        l_e, g8
            WITH        l_t, g_sta_at
            bra         @high0
@word:
            WITH        l_e, g16
            WITH        l_t, mem_ax
            lda         #$85                                ; sta
            ldx         #slo
            jsr         e_o
            lda         #$86                                ; stx
            ldx         #shi
            jsr         e_o
            jsr         t_up
            STAX        ov
            jsr         g_kill
            MOVR        ov, l_t
            jsr         g_kill
            ldx         #slo
            jsr         g_add
            jmp         leave
@if:
            jsr         if_else
            jsr         @same
            WITH        l_y, put16
            jsr         else
            jsr         @same
            WITH        l_z, put16
            lda         l_2
            jsr         at
            jmp         leave
@do:
            jsr         do_st
            jsr         @same
            WITH        l_x, put16
            jmp         leave
@same:                                                      ; (Where this one's to go, one of its parts is)
            MOVR        put_t, l_t
            lda         l_k
            sta         put_b
            jmp         back_w
; The byte after l_t: .A, .X
t_up:
            LDAX        l_t
            inc
            bne         :+
            inx
:
            rts
; What's said of a byte that isn't one kept in l, and back.  P_KEEPS: as far as that
P_KEEPS         = l_at + 1 - l
keep_w:
            lda         w_m
            sta         l_h
            lda         w_1
            sta         l_b
            lda         w_2
            sta         l_at
            rts
back_w:
            lda         l_h
            sta         w_m
            lda         l_b
            sta         w_1
            lda         l_at
            sta         w_2
            rts

; A byte to .A: looked at, if it may not be one, and it's to be (w_m: what's said)
b8:
            ENTER       P_KEEPS
            lda         w_m
            beq         @plain
            jsr         checks
            beq         @plain
            jsr         keep_w
            jsr         byte_e
            bcs         @plain
            lda         (l_e)
            bne         :+
            jsr         back_w                              ; (Known now)
            jmp         bad_byte
:
            jsr         new_l
            sta         l_1
            WITH        l_e, g16
            jsr         g_lost
            EMIT        $E0, 0                              ; cpx #0
            lda         #$F0                                ; beq
            ldx         l_1
            jsr         br
            jsr         back_w
            jsr         fail
            lda         l_1
            jsr         at
            jsr         g_lost
            jmp         leave
@plain:
            WITH        l_e, g8
            jmp         leave
; l_e, a number known now, isn't a byte
bad_byte:
            jsr         say_w
            ldy         #N_V
            lda         (l_e),y
            sta         md
            iny
            lda         (l_e),y
            sta         md + 1
            iny
            lda         (l_e),y
            sta         md + 2
            jsr         at_e
            lda         w_m
            ora         #M_MD
            jmp         no_f
; w_m, w_1 and w_2: what they name to mn and me
say_w:
            lda         w_1
            ldx         w_m
            cpx         #M_BYTEOF
            beq         @buf
            cpx         #M_OUTSIDE
            beq         @buf
            cpx         #M_VARBYTE
            beq         @var
            cpx         #M_VARCOUNT
            beq         @var
            cpx         #M_ARGBYTE
            bne         @rts
            jsr         fget
            MOVR        mn, cg + F_NAME
            lda         w_2
            inc
            sta         me
            stz         me + 1
@rts:
            rts
@buf:
            jmp         say_buf
@var:
            jmp         say_var

; A sum looked at: the branch .A if it's good, or it's said
past:
            pha
            jsr         new_l
            sta         l_1
            tax
            pla
            jsr         br
            lda         #M_PAST16
            jsr         fail_m
            lda         l_1
            jsr         at
            jmp         g_lost
; It fails here: w_m ... said, with the number in .A and .X.  The words are in its bank once; the address of them after the jsr
fail_m:
            sta         w_m
            stz         w_1
            stz         w_2
fail:
            ldx         #0
            ldy         #0
@next:
            cpx         nsaid
            beq         @new
            lda         said,y
            cmp         w_m
            bne         :+
            lda         said + 1,y
            cmp         w_1
            bne         :+
            lda         said + 2,y
            cmp         w_2
            beq         @have
:
            iny
            iny
            iny
            inx
            bra         @next
@new:
            cpx         #MAXSAID
            bcc         :+
            jmp         too_long
:
            lda         w_m
            sta         said,y
            lda         w_1
            sta         said + 1,y
            lda         w_2
            sta         said + 2,y
            phx
            jsr         say_w
            FAR1        say_text
            plx
            txa
            asl
            tay
            lda         lay_at
            sta         said_at,y
            lda         lay_at + 1
            sta         said_at + 1,y
            inc         nsaid
@have:
            txa
            asl
            tay
            phy
            lda         #<h_fail
            ldx         #>h_fail
            jsr         e_jsr
            ply
            bit         g_dead
            bmi         :+
            lda         said_at,y
            sta         (cp)
            lda         said_at + 1,y
            ldy         #1
            sta         (cp),y
            clc
            lda         cp
            adc         #2
            sta         cp
            bcc         :+
            inc         cp + 1
:
            lda         #$80
            sta         g_dead
            rts

; ---- A buffer's byte (l_b): its place is at (an address, l_at) and the rest of its index, if that isn't known (l_px).  .A, .X: its index.  OUT:
; those, l_far, and l_md: how it's got at.  spot: one with l_z bytes from it (0: 256)
spot:
            ldy         l_z
            dey
            bra         :+
place:
            ldy         #0
:
            sty         pl_less
            STAX        pl_i
            STAX        l_px
            ENTER       0
            jsr         place_at
            lda         (l_px)
            beq         @sums
            jsr         checks
            beq         @sums
            lda         l_b                                 ; Looked at, if it may be outside
            jsr         buf_at
            sec
            ldy         #B_N
            lda         (p1),y
            sbc         pl_less
            sta         in_n
            iny
            lda         (p1),y
            sbc         #0
            sta         in_n + 1
            WITH        l_px, num
            ldy         #N_LO + 1
            lda         (np),y
            bmi         @look
            ldy         #N_HI                               ; (Its most below the size?)
            lda         (np),y
            cmp         in_n
            iny
            lda         (np),y
            sbc         in_n + 1
            bcc         @sums
@look:
            jsr         look_in
            bra         place_by
@sums:
            MOVR        pl_i, l_px
            stz         l_px + 1
            WITH        pl_i, lin
place_by:
            lda         l_far
            bne         @far
            lda         l_px + 1
            beq         @abs
            WITH        l_px, byte
            bcs         @y
            lda         #PM_P
            bra         @done
@y:
            lda         #PM_Y
            bra         @done
@abs:
            lda         #PM_ABS
            bra         @done
@far:
            lda         #PM_FAR
@done:
            sta         l_md
            jmp         leave
; l_b's address to l_at, and whether it's in another bank to l_far
place_at:
            lda         l_b
            jsr         buf_at
            ldy         #B_AT
            lda         (p1),y
            sta         l_at
            iny
            lda         (p1),y
            sta         l_at + 1
            stz         l_far
            ldy         #B_BANK
            lda         (p1),y
            cmp         cf + F_BANK
            beq         :+
            dec         l_far
:
            rts
; l_px looked at as the code runs: in_n bytes from 0; into a word of its own, a node of which l_px is then
look_in:
            jsr         tmp
            STAX        put_t
            lda         l_b
            sta         w_1
            LDAX        l_px
            jsr         within_l
            STAX        l_px
            rts
; The index's sum taken apart: what's known to l_at, the rest a sum of its own, l_px
lin:
            ENTER       4
            lda         (l_e)
            beq         @num
            cmp         #OP_ADD
            beq         @add
            lda         l_px + 1
            bne         @more
            MOVR        l_px, l_e                           ; The first: as it is
            jmp         leave
@num:
            ldy         #N_V
            clc
            lda         (l_e),y
            adc         l_at
            sta         l_at
            iny
            lda         (l_e),y
            adc         l_at + 1
            sta         l_at + 1
            jmp         leave
@add:
            ldy         #N_KID
            lda         (l_e),y
            sta         l_x
            iny
            lda         (l_e),y
            sta         l_x + 1
            WITH        l_x, lin
            jsr         next_x
            WITH        l_x, lin
            jmp         leave
@more:                                                      ; (Copies: a node is one thing's part only)
            ldx         l_px + 1
            lda         (l_px)
            cmp         #OP_ADD
            bne         :+                                  ; (An add here is one made here)
            lda         l_px
            bra         :++
:
            lda         l_px
            jsr         copy_node
:
            STAX        l_px
            LDAX        l_e
            jsr         copy_node
            STAX        l_x
            ldy         #N_NEXT                             ; l_px + l_x
            lda         l_x
            sta         (l_px),y
            iny
            lda         l_x + 1
            sta         (l_px),y
            lda         #0
            sta         (l_x),y
            MOVR        np, pl_i
            jsr         at_np
            stz         tv
            stz         tv + 1
            stz         t0
            lda         #OP_ADD
            jsr         node
            LDAX        l_px
            jsr         with_kids
            STAX        l_px
            jmp         leave
; A node like the one at .A, .X.  OUT: .A, .X, np it
copy_node:
            STAX        p2
            lda         #OP_NUM
            jsr         node
            ldy         #N_SIZE - 1
:
            lda         (p2),y
            sta         (np),y
            dey
            bpl         :-
            LDAX        np
            rts
; A node for the word .A, .X of the code's own (put_b: a byte), of the kind of the node np
tmp_node:
            pha
            phx
            MOVR        p2, np
            plx
            pla
            STAX        tv
            lda         put_b
            sta         t0
            lda         #OP_TMP
            jsr         node
            ldy         #N_KT
            lda         (p2),y
            and         #KT_MASK | KT_OVER
            sta         (np),y
            ldy         #N_LO
:
            lda         (p2),y
            sta         (np),y
            iny
            cpy         #N_SIZE
            bne         :-
            lda         put_b
            beq         @done
            jsr         byte_np
            bcs         @done
            lda         #0                                  ; (A byte of it: 0 to 255)
            ldy         #N_LO
            sta         (np),y
            iny
            sta         (np),y
            iny
            iny
            sta         (np),y
            dey
            dec
            sta         (np),y
            ldy         #N_KT
            lda         #KT_NUM
            sta         (np),y
@done:
            LDAX        np
            rts

; P is l_b's place already?  OUT: C = 1 if so; slo l_px's
held:
            lda         g_p
            beq         @no
            lda         g_pat
            cmp         l_at
            bne         @no
            lda         g_pat + 1
            cmp         l_at + 1
            bne         @no
            lda         l_px + 1
            bne         :+
            lda         g_px
            bne         @no
            sec
            rts
:
            WITH        l_px, opnd
            bcs         @no
            ldx         #2
:
            lda         slo,x
            cmp         g_px,x
            bne         @no
            dex
            bpl         :-
            sec
            rts
@no:
            clc
            rts
; l_px worked out now, into a word of its own
keep:
            ENTER       0
            jsr         tmp
            STAX        l_u
            WITH        l_px, byte
            lda         #0
            rol
            sta         l_k
            jsr         @where
            WITH        l_px, put16
            MOVR        np, l_px
            jsr         @where
            LDAX        l_u
            jsr         tmp_node
            STAX        l_px
            jmp         leave
@where:
            MOVR        put_t, l_u
            lda         l_k
            sta         put_b
            stz         w_m
            rts
; P made l_b's place
point:
            ENTER       0
            jsr         held
            bcc         :+
            jmp         leave
:
            lda         l_px + 1
            bne         @some
            LDAX        l_at                                ; It's known
            jsr         imm_ax
            ldx         #slo
            jsr         g_lda
            LDAX        #Z_P
            ldx         #0
            jsr         g_sta_at
            ldx         #shi
            jsr         g_lda
            lda         #Z_P + 1
            ldx         #0
            jsr         g_sta_at
            stz         g_px
            bra         @known
@some:
            WITH        l_px, opnd
            bcs         @work
            ldx         #slo                                ; One that needs no work, and the address
            jsr         g_lda
            EMIT        $18                                 ; clc
            jsr         add_lo
            lda         shi + 2
            pha
            lda         shi + 1
            pha
            lda         shi
            pha
            ldx         #shi
            jsr         g_lda
            pla
            pla
            pla
            jsr         add_hi
            WITH        l_px, opnd
            ldx         #2
:
            lda         slo,x
            sta         g_px,x
            dex
            bpl         :-
@known:
            MOVR        g_pat, l_at
            lda         #1
            sta         g_p
            jmp         leave
@work:
            WITH        l_px, g16
            EMIT        $18
            jsr         add_lo
            EMIT        $8A                                 ; txa
            jsr         add_hi
            stz         g_p
            jmp         leave
; .A and l_at's low byte to P; its high one (the carry) to P + 1.  Keep slo and shi
add_lo:
            lda         #$69                                ; adc #
            ldx         l_at
            jsr         e_2
            jsr         g_new
            lda         #$85
            ldx         #Z_P
            jmp         e_2
add_hi:
            lda         #$69
            ldx         l_at + 1
            jsr         e_2
            lda         #$85
            ldx         #Z_P + 1
            jsr         e_2
            jmp         g_lost
; .Y l_px
yreg:
            ENTER       0
            WITH        l_px, opnd
            bcs         :+
            ldx         #slo
            jsr         g_ldy
            jmp         leave
:
            WITH        l_px, g8
            EMIT        $A8                                 ; tay
            stz         g_y
            jmp         leave

; Where the nodes and the words in use end, kept and put back
mark:
            MOVR        l_mk, free
            lda         nt
            sta         l_n
            rts
unmark:
            MOVR        free, l_mk
            lda         l_n
            sta         nt
            rts
; ---- A byte of a buffer to .A
get:
            ENTER       L_SIZE
            jsr         mark
            jsr         kids
            ldy         #N_V
            lda         (l_e),y
            sta         l_b
            WITH        l_x, place
            lda         l_md
            beq         @abs
            cmp         #PM_Y
            bne         @p
            jsr         yreg
            jsr         ov_at
            lda         #$A5
            jsr         e_ay
            bra         @new
@abs:
            WITH        l_at, mem_ax
            ldx         #slo
            jsr         g_lda
            bra         @done
@p:
            jsr         point
            lda         l_md
            cmp         #PM_P
            bne         @far
            EMIT        $B2, Z_P                            ; lda (P)
            bra         @new
@far:
            jsr         ldx_bank
            lda         #<h_get
            ldx         #>h_get
            jsr         e_jsr
            stz         g_y
@new:
            jsr         g_new
@done:
            jsr         unmark
            jmp         leave
ov_at:
            MOVR        ov, l_at
            rts
; ldx # l_b's bank
ldx_bank:
            lda         l_b
            jsr         buf_at
            ldy         #B_BANK
            lda         (p1),y
            tax
            lda         #$A2
            jmp         e_2

; ---- A byte put in a buffer
put:
            ENTER       L_SIZE
            jsr         mark
            jsr         kids
            ldy         #N_V
            lda         (l_e),y
            sta         l_b
            WITH        l_x, place
            stz         l_h                                 ; l_h: 1: the place and the number, either first; $80: the number may be as it is
            lda         l_px + 1
            beq         :+
            LDAX        l_px
            jsr         clash
            bcs         :++
:
            inc         l_h
:
            jsr         byte_y
            bcs         :+
            jsr         checks
            bne         :++
:
            lda         #$80
            tsb         l_h
:
            lda         l_md
            beq         @abs
            cmp         #PM_Y
            beq         @y
            jmp         @p
@abs:
            lda         (l_y)
            bne         @some
            ldy         #N_V
            lda         (l_y),y
            iny
            ora         (l_y),y
            iny
            ora         (l_y),y
            bne         @plain
            WITH        l_at, g_stz_at
            jmp         @done
@some:
            bit         l_h
            bpl         @plain
            jsr         one_more                            ; (b i) + 1 or - 1 at i itself: inc or dec
            bcs         @plain
            jsr         ov_at2
            jsr         e_m
            jsr         g_kill
            stz         g_nz
            jmp         @done
@plain:
            jsr         @value
            WITH        l_at, g_sta_at
            jmp         @done
@y:
            WITH        l_px, opnd
            bcs         :+
            lda         l_h
            lsr
            bcc         :+
            jsr         @value
            jsr         yreg
            bra         @ysta
:
            jsr         @easy
            bcs         :+
            jsr         yreg
            jsr         opnd_y
            ldx         #slo
            jsr         g_lda
            bra         @ysta
:
            jsr         tmp
            STAX        l_t
            WITH        l_px, g8
            WITH        l_t, g_sta_at
            jsr         @value
            WITH        l_t, mem_ax
            ldx         #slo
            jsr         g_ldy
            dec         nt
            stz         g_y
@ysta:
            jsr         ov_at
            lda         #$85
            jsr         e_ay
            bra         @wipe
@p:
            lda         l_h
            lsr
            bcs         :+
            jsr         keep
:
            jsr         @easy
            bcs         :+
            jsr         point
            jsr         opnd_y
            ldx         #slo
            jsr         g_lda
            bra         @psta
:
            jsr         @value
            jsr         held
            bcs         @psta
            lda         l_px + 1                            ; (.A kept in T, if the place needs no work; or on the stack)
            beq         @near
            WITH        l_px, opnd
            bcc         @near
            EMIT        $48                                 ; pha
            jsr         g_lost
            jsr         point
            EMIT        $68                                 ; pla
            bra         :+
@near:
            EMIT        $85, Z_T
            jsr         g_lost
            jsr         point
            EMIT        $A5, Z_T
:
            jsr         g_new
@psta:
            lda         l_md
            cmp         #PM_P
            bne         :+
            EMIT        $92, Z_P                            ; sta (P)
            bra         @wipe
:
            jsr         ldx_bank
            lda         #<h_put
            ldx         #>h_put
            jsr         e_jsr
            jsr         g_lost
            stz         g_y
@wipe:
            jsr         wipe
@done:
            jsr         unmark
            jmp         leave
@value:                                                     ; (The number, a byte of l_b)
            lda         #M_BYTEOF
            sta         w_m
            lda         l_b
            sta         w_1
            stz         w_2
            LDAX        l_y
            jmp         b8
@easy:                                                      ; C = 0: the number needs no work, nor looking at
            bit         l_h
            bmi         :+
            sec
            rts
:
            jmp         opnd_y
; Is l_y, l_b's byte at l_x and 1 more, or 1 less?  OUT: C = 0 if so, .A inc's or dec's zero page form
one_more:
            lda         (l_y)
            cmp         #OP_ADD
            bne         @no
            ldy         #N_KID
            lda         (l_y),y
            sta         p1
            iny
            lda         (l_y),y
            sta         p1 + 1
            lda         (p1)
            cmp         #OP_GET
            bne         @no
            ldy         #N_V
            lda         (p1),y
            cmp         l_b
            bne         @no
            ldy         #N_KID
            lda         (p1),y
            sta         p2
            iny
            lda         (p1),y
            sta         p2 + 1
            lda         (p2)
            bne         @no
            ldy         #N_V
            lda         (p2),y
            cmp         (l_x),y
            bne         @no
            iny
            lda         (p2),y
            cmp         (l_x),y
            bne         @no
            LDAX        l_y                                 ; (Its second part, 1 or -1?)
            pha
            phx
            ldy         #N_NEXT
            lda         (p1),y
            tax
            iny
            lda         (p1),y
            stx         l_y
            sta         l_y + 1
            jsr         one_y
            plx
            ply
            sty         l_y
            stx         l_y + 1
            bcs         @no
            cmp         #1
            beq         :+
            lda         #$C6                                ; dec
            clc
            rts
:
            lda         #$E6                                ; inc
            clc
            rts
@no:
            sec
            rts
ov_at2:                                                     ; (.A kept)
            pha
            jsr         ov_at
            pla
            rts
; l_b has changed: .A and .Y aren't the same as a byte of it any more
wipe:
            lda         l_b
            jsr         buf_at
            clc                                             ; (t0, t1: its first; t2, t3: past its last)
            ldy         #B_AT
            lda         (p1),y
            sta         t0
            ldy         #B_N
            adc         (p1),y
            sta         t2
            ldy         #B_AT + 1
            lda         (p1),y
            sta         t1
            ldy         #B_N + 1
            adc         (p1),y
            sta         t3
            ldy         #0
            ldx         #0
@next:
            cpy         g_n
            beq         @end
            jsr         @in
            bcs         @drop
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
            ldy         #g_y - g_a
            jsr         @in
            bcc         :+
            stz         g_y
:
            rts
@in:                                                        ; Is g_a's .Y in it?  C = 1 if so
            lda         g_a,y
            cmp         #O_MEM
            bne         @no
            lda         g_a + 1,y
            cmp         t0
            lda         g_a + 2,y
            sbc         t1
            bcc         @no
            lda         g_a + 1,y
            cmp         t2
            lda         g_a + 2,y
            sbc         t3
            bcs         @no
            sec
            rts
@no:
            clc
            rts
; l_e (a place) in in_n bytes, looked at as it runs: first put in the word put_t, then an error (of the buffer w_1) if it's outside.  OUT: .A, .X
; a node for it, 0 to in_n - 1
within_l:
            ENTER       G_KEEPS
            MOVR        l_t, put_t
            MOVR        l_z, in_n
            lda         w_1
            sta         l_k
            jsr         two_l
            stz         put_b
            stz         w_m
            WITH        l_e, put16
            WITH        l_t, mem_ax
            lda         #$A5                                ; lda
            ldx         #shi
            jsr         e_o
            jsr         g_lost
            lda         #$C9                                ; cmp #
            ldx         l_z + 1
            jsr         e_2
            lda         #$90                                ; bcc
            ldx         l_1
            jsr         br
            lda         l_z
            beq         :+
            lda         #$D0                                ; bne
            ldx         l_2
            jsr         br
            lda         #$A5
            ldx         #slo
            jsr         e_o
            lda         #$C9
            ldx         l_z
            jsr         e_2
            lda         #$90
            ldx         l_1
            jsr         br
            lda         l_2
            jsr         at
:
            lda         #$A5
            ldx         #slo
            jsr         e_o
            lda         #$A6
            ldx         #shi
            jsr         e_o
            lda         #M_OUTSIDE
            sta         w_m
            lda         l_k
            sta         w_1
            stz         w_2
            jsr         fail
            lda         l_1
            jsr         at
            jsr         g_lost
            MOVR        np, l_e
            stz         put_b
            LDAX        l_t
            jsr         tmp_node
            lda         #KT_NUM
            ldy         #N_KT
            sta         (np),y
            ldy         #N_LO
            lda         #0
            sta         (np),y
            iny
            sta         (np),y
            iny
            sec
            lda         l_z
            sbc         #1
            sta         (np),y
            iny
            lda         l_z + 1
            sbc         #0
            sta         (np),y
            LDAX        np
            jmp         leave
