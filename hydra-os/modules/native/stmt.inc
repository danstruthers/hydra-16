; ****************************************************************************
; stmt.inc - code for tests, calls and the system's files; for what's done for what it does; and what a function gives.  nativegen.js's Gen.
; native.s has it

CMP_             = $C5           ; Branches, and cmp's zero page form
BPL_            = $10
BMI_            = $30
BVC_            = $50
BCC_            = $90
BCS_            = $B0
BNE_            = $D0
BEQ_            = $F0

.bss
c_h:        .res        1                                   ; cmp16's: which test ...
c_s:        .res        1                                   ;   <> 0: neither's so big that their difference is past 16 bits ...
c_l:        .res        1                                   ;   and a label
r_g:        .res        1                                   ; reaches's function

.segment "CODE2"
; The first of l_e's parts: l_x
first_x:
            ldy         #N_KID
            lda         (l_e),y
            sta         l_x
            iny
            lda         (l_e),y
            sta         l_x + 1
            rts
; l_e's buffer, variable or function: .A, and l_b
b_of_e:
            ldy         #N_V
            lda         (l_e),y
            sta         l_b
            rts
; What's known of a byte of l_b, if it isn't one: w_m ...; .A: what's said, of l_b
say_byte:
            sta         w_m
            lda         l_b
            sta         w_1
            stz         w_2
            rts

; ---- A test: on to the label t_yes if it's so, to t_no if it isn't; the one that's 0, on past it
;   (Here l_1 is t_yes, l_2 t_no, l_k the test)
test:
            ENTER       P_KEEPS
            lda         t_yes
            sta         l_1
            lda         t_no
            sta         l_2
            jsr         kids
            lda         (l_e)
            cmp         #OP_LT
            bcc         @few
            cmp         #OP_DO + 1
            bcs         test_no
            sta         l_k
            asl
            tax
            jmp         (test_by - 2 * OP_LT,x)
@few:
            cmp         #OP_T
            beq         @t
            cmp         #OP_NIL
            beq         @nil
            cmp         #OP_CALL
            bne         test_no
            WITH        l_e, kind
            cmp         #KT_BOOL
            bne         test_no
            WITH        l_e, call
            inc         g_nz                                ; (It was 0: N and Z are .A's)
            lda         #BNE_
            jmp         t_go
@t:
            ldx         l_1
            bra         :+
@nil:
            ldx         l_2
:
            beq         :+
            lda         #BRA_
            jsr         br
:
            jmp         leave
test_no:
            WITH        l_e, kind
            pha
            jsr         at_e
            pla
            cmp         #KT_NUM
            bne         :+
            NO          M_TESTNUM
:
            NO          M_TESTNONE
test_by:    .word       t_cmp, t_cmp, t_cmp, t_cmp, t_cmp, t_not, t_land, t_lor, t_if, t_do      ; lt gt le ge eq not land lor if do
.assert     * - test_by = 2 * (OP_DO + 1 - OP_LT), error, "test_by: one for each"
t_do:
            jsr         do_st
            bra         :+
t_not:
            ldx         l_1                                 ; (The other way about)
            lda         l_2
            sta         l_1
            stx         l_2
:
            lda         l_1
            sta         t_yes
            lda         l_2
            sta         t_no
            WITH        l_x, test
            jmp         leave
t_land:                                                     ; l_h: where one that isn't so goes; the last, to t_yes too
            lda         l_2
            bne         :+
            jsr         new_l
:
            sta         l_h
@next:
            stz         t_yes
            ldy         #N_NEXT + 1
            lda         (l_x),y
            bne         :+
            lda         l_1
            sta         t_yes
:
            lda         l_h
            sta         t_no
            WITH        l_x, test
            jsr         next_x
            lda         l_x + 1
            bne         @next
            lda         l_2
            bra         t_past
t_lor:
            lda         l_1
            bne         :+
            jsr         new_l
:
            sta         l_h
@next:
            stz         t_no
            ldy         #N_NEXT + 1
            lda         (l_x),y
            bne         :+
            lda         l_2
            sta         t_no
:
            lda         l_h
            sta         t_yes
            WITH        l_x, test
            jsr         next_x
            lda         l_x + 1
            bne         @next
            lda         l_1
t_past:                                                     ; (Its own label is here, if it's one of its own)
            bne         :+
            lda         l_h
            jsr         at
:
            jmp         leave
t_if:
            WITH        l_e, kind
            cmp         #KT_BOOL
            jne         test_no
            jsr         new_l
            sta         l_k
            jsr         new_l
            sta         l_h
            stz         t_yes
            lda         l_k
            sta         t_no
            WITH        l_x, test
            jsr         @ways
            WITH        l_y, test
            lda         l_k
            jsr         at
            jsr         @ways
            WITH        l_z, test
            lda         l_h
            jsr         at
            jmp         leave
@ways:
            lda         l_1
            bne         :+
            lda         l_h
:
            sta         t_yes
            lda         l_2
            bne         :+
            lda         l_h
:
            sta         t_no
            rts
; .A's branch, if it's so; and it's done
t_go:
            ldx         l_1
            ldy         l_2
            jsr         go
            jmp         leave
; A test with the two the other way about; and what each is then
flip:       .byte       OP_GT, OP_LT, OP_GE, OP_LE, OP_EQ
turned:     .byte       OP_LT, OP_LT, OP_GE, OP_GE, OP_EQ
; With 0 (1, for lt and ge) it's whether it's 0 or not: that number
nought:     .byte       1, 0, $FF, 1, 0
; Two numbers.  (l_h: l_y is known, and is l_t; l_z: a word of its own for l_y, l_u its place ...)
t_cmp:
            lda         (l_x)
            bne         t_cmp2
            lda         (l_y)
            beq         t_cmp2
            jsr         swap_xy
            ldx         l_k
            lda         flip - OP_LT,x
            sta         l_k
t_cmp2:
            lda         nt
            sta         l_n
            jsr         num_x
            jsr         num_y
            stz         l_h
            lda         (l_y)
            bne         :+
            inc         l_h
            ldy         #N_V
            lda         (l_y),y
            sta         l_t
            iny
            lda         (l_y),y
            sta         l_t + 1
:
            jsr         byte_x
            bcs         :+
@words:
            jmp         t_words
:
            jsr         byte_y
            bcc         @words
            lda         l_h
            bne         :+
            jmp         t_bytes
:
            ldx         l_k                                 ; Two bytes, l_y known.  0, or not?
            lda         nought - OP_LT,x
            bmi         @cmp
            cmp         l_t
            bne         @cmp
            WITH        l_x, g8
            jsr         g_flags
            lda         #BEQ_
            ldx         l_k
            cpx         #OP_EQ
            beq         :+
            cpx         #OP_LT
            beq         :+
            lda         #BNE_
:
            jmp         t_go
@cmp:
            lda         l_k
            cmp         #OP_EQ
            bne         @order
            jsr         one_bit                             ; (A bit asked for: there, or 0)
            bcs         :+
            WITH        l_x, g8
            jsr         g_flags
            lda         #BNE_
            jmp         t_go
:
            WITH        l_x, g8
            bra         @with
@order:
            jsr         up_one
            WITH        l_x, g8
            lda         l_t + 1
            beq         @with
            lda         l_k                                 ; (255 and all below it: it's always so)
            cmp         #OP_LT
            bne         :+
            ldx         l_1
            bra         :++
:
            ldx         l_2
:
            beq         :+
            lda         #BRA_
            jsr         br
:
            jmp         leave
@with:
            lda         #$C9                                ; cmp #
            ldx         l_t
            jsr         e_2
t_by:                                                       ; (N and Z the cmp's)
            stz         g_nz
            lda         l_n
            sta         nt
            lda         #BEQ_
            ldx         l_k
            cpx         #OP_EQ
            beq         :+
            lda         #BCC_
            cpx         #OP_LT
            beq         :+
            lda         #BCS_
:
            jmp         t_go
; gt l_t is ge one more; le, lt
up_one:
            ldx         l_k
            cpx         #OP_GT
            bne         :+
            lda         #OP_GE
            bra         @up
:
            cpx         #OP_LE
            bne         @rts
            lda         #OP_LT
@up:
            sta         l_k
            inc         l_t
            bne         @rts
            inc         l_t + 1
@rts:
            rts
; Is it one bit (l_t) of l_x?  OUT: C = 0 if so
one_bit:
            lda         (l_x)
            cmp         #OP_AND
            bne         @no
            lda         l_t
            dec
            and         l_t
            bne         @no
            ldy         #N_KID
            lda         (l_x),y
            sta         p1
            iny
            lda         (l_x),y
            sta         p1 + 1
            ldy         #N_NEXT
            lda         (p1),y
            sta         p2
            iny
            lda         (p1),y
            sta         p2 + 1
            lda         (p2)
            bne         @no
            ldy         #N_V
            lda         (p2),y
            cmp         l_t
            bne         @no
            iny
            lda         (p2),y
            iny
            ora         (p2),y
            bne         @no
            clc
            rts
@no:
            sec
            rts
; Two bytes, neither known
t_bytes:
            ldx         l_k
            cpx         #OP_GT
            beq         @turn
            cpx         #OP_LE
            beq         @turn
            cpx         #OP_EQ
            bne         @pair
            jsr         opnd_y                              ; (Turned round if that's less work)
            bcc         @pair
            jsr         opnd_x
            bcs         @pair
            ldx         l_k
            bra         @turn
@pair:
            jsr         pair
@cmp:
            lda         #CMP_
            ldx         #slo
            jsr         e_o
            jmp         t_by
@turn:
            lda         turned - OP_LT,x
            sta         l_k
            jsr         clash_xy
            bcs         :+
            jsr         swap_xy
            bra         @pair
:
            jsr         tmp                                 ; l_x first, as it has to be
            STAX        l_t
            WITH        l_x, g8
            WITH        l_t, g_sta_at
            WITH        l_y, g8
            WITH        l_t, mem_ax
            bra         @cmp
; Two words
t_words:
            lda         l_h
            beq         @turn2
            lda         l_t
            ora         l_t + 1
            bne         @known
            lda         (l_x)                               ; Two bytes' difference and 0: the two
            cmp         #OP_SUB
            bne         @known
            ldy         #N_KID
            lda         (l_x),y
            sta         l_u
            iny
            lda         (l_x),y
            sta         l_u + 1
            WITH        l_u, byte
            bcc         @known
            ldy         #N_NEXT
            lda         (l_u),y
            sta         l_z
            iny
            lda         (l_u),y
            sta         l_z + 1
            WITH        l_z, byte
            bcc         @known
            MOVR        l_x, l_u
            MOVR        l_y, l_z
            jmp         t_cmp
@known:
            lda         l_t                                 ; (One more than 32767 isn't a number)
            cmp         #$FF
            bne         :+
            lda         l_t + 1
            cmp         #$7F
            beq         @turn2
:
            jsr         up_one
            bra         @kept
@turn2:
            ldx         l_k
            cpx         #OP_GT
            beq         :+
            cpx         #OP_LE
            bne         @kept
:
            lda         turned - OP_LT,x
            sta         l_k
            jsr         swap_xy
            lda         #$80                                ; (l_z: turned round)
            sta         l_z
            stz         l_h
            bra         @sizes
@kept:
            stz         l_z
            lda         l_h
            beq         @sizes
            lda         l_t
            ora         l_t + 1
            bne         @sizes
            lda         l_k
            cmp         #OP_EQ
            beq         @sizes
            jsr         opnd_x                              ; Below 0, or not: its high byte's sign
            bcs         :+
            ldx         #shi
            jsr         g_lda
            bra         :++
:
            WITH        l_x, g16
            EMIT        $8A                                 ; txa
            jsr         g_new
:
            jsr         g_flags
            lda         #BMI_
            ldx         l_k
            cpx         #OP_LT
            beq         :+
            lda         #BPL_
:
            jmp         t_go
@sizes:
            jsr         small
            lda         #0
            rol
            sta         l_z + 1                             ; (Both small)
            lda         l_h
            bne         @easy
            jsr         clash_xy
            bcc         :+
            bit         l_z
            bmi         @work
            jsr         opnd_y
            bcs         @order
            bra         @easy
:
            jsr         opnd_y
            bcs         @work
@easy:                                                      ; l_y as it is, l_x there or as it is
            jsr         opnd_x
            bcc         :+
            WITH        l_x, g16
:
            jsr         @y_r
            bra         @x_q
@y_r:
            lda         l_h
            beq         :+
            WITH        l_t, imm_ax
            jmp         to_r
:
            jsr         opnd_y
            jmp         to_r
@work:                                                      ; l_y in a word of its own
            jsr         tmp
            STAX        l_u
            jsr         @put_y
            jsr         opnd_x
            bcc         :+
            WITH        l_x, g16
:
            WITH        l_u, mem_ax
            jsr         to_r
@x_q:
            jsr         opnd_x
            jsr         to_q
            bcc         @cmp
            stz         qlo                                 ; (It's in .A and .X)
            bra         @cmp
@order:                                                     ; Both, l_x first
            jsr         tmp
            STAX        l_t
            jsr         tmp
            STAX        l_u
            MOVR        put_t, l_t
            stz         put_b
            stz         w_m
            WITH        l_x, put16
            jsr         @put_y
            WITH        l_t, mem_ax
            jsr         to_q
            WITH        l_u, mem_ax
            jsr         to_r
@cmp:
            lda         l_1
            sta         t_yes
            lda         l_2
            sta         t_no
            lda         l_z + 1
            lsr
            lda         l_k
            jsr         cmp16
            lda         l_n
            sta         nt
            jmp         leave
@put_y:
            MOVR        put_t, l_u
            stz         put_b
            stz         w_m
            LDAX        l_y
            jmp         put16
; Are l_x and l_y from -16384 to 16383?  OUT: C = 1 if so
small:
            LDAX        l_x
            jsr         @one
            bcc         @rts
            LDAX        l_y
@one:
            STAX        np
            ldy         #N_LO + 1
            lda         (np),y
            clc
            adc         #$40
            bmi         @no
            ldy         #N_HI + 1
            lda         (np),y
            clc
            adc         #$40
            bmi         @no
            sec
@rts:
            rts
@no:
            clc
            rts
; Two words: qlo and qhi (qlo none: .A and .X) with rlo and rhi.  .A: OP_LT, OP_GE or OP_EQ; C = 1: both are small; on to t_yes or t_no
cmp16:
            sta         c_h
            lda         #0
            rol
            sta         c_s
            lda         qlo
            beq         :+
            ldx         #qlo
            jsr         g_lda
:
            lda         c_h
            cmp         #OP_EQ
            bne         @order
            lda         t_no
            bne         :+
            jsr         new_l
:
            sta         c_l
            lda         #CMP_
            ldx         #rlo
            jsr         e_o
            stz         g_nz
            lda         #BNE_
            ldx         c_l
            jsr         br
            lda         qlo
            beq         :+
            ldx         #qhi
            jsr         g_lda
            lda         #CMP_
            bra         :++
:
            lda         #$E4                                ; cpx
:
            ldx         #rhi
            jsr         e_o
            stz         g_nz
            lda         #BEQ_
            jsr         @go
            lda         t_no
            bne         @rts
            lda         c_l
            jmp         at
@rts:
            rts
@order:
            lda         #CMP_
            ldx         #rlo
            jsr         e_o
            lda         qlo
            beq         :+
            lda         #$A5                                ; lda
            ldx         #qhi
            jsr         e_o
            bra         :++
:
            EMIT        $8A                                 ; txa
:
            jsr         g_lost
            lda         #$E5                                ; sbc
            ldx         #rhi
            jsr         e_o
            lda         c_s
            bne         :+
            jsr         new_l
            sta         c_l
            tax
            lda         #BVC_
            jsr         br
            EMIT        $49, 128                            ; eor #128
            lda         c_l
            jsr         at
:
            lda         #BMI_
            ldx         c_h
            cpx         #OP_LT
            beq         @go
            lda         #BPL_
@go:
            ldx         t_yes
            ldy         t_no
            jmp         go

; ---- A call: each argument to its place; those before the last that calls the same function to be worked out, kept aside till then
;   (l_b the function, l_h the last of those, from 1, l_k which, l_at its place, l_u which are bytes)
args:
            ENTER       P_KEEPS + 1
            lda         nt
            sta         l_n
            stz         l_h
            stz         l_k
            jsr         b_of_e
            jsr         first_x
@look:
            lda         l_x + 1
            beq         @all
            inc         l_k
            lda         l_b
            sta         r_g
            WITH        l_x, reaches
            bcc         :+
            lda         l_k
            sta         l_h
:
            jsr         next_x
            bra         @look
@all:
            jsr         @start
            jsr         first_x
@arg:
            lda         l_x + 1
            beq         @aside
            MOVR        put_t, l_at
            jsr         @on
            lda         #0
            rol
            sta         put_b
            inc         l_k
            lda         l_k
            cmp         l_h
            bcs         :+
            jsr         tmp
            STAX        put_t
:
            lda         #M_ARGBYTE
            jsr         say_byte
            lda         l_k
            dec
            sta         w_2
            WITH        l_x, put16
            jsr         next_x
            bra         @arg
@aside:
            jsr         @start
@back:
            inc         l_k
            lda         l_k
            cmp         l_h
            bcs         @done
            clc
            adc         l_n                                 ; (Its word's the next after those in use before)
            dec
            asl
            tay
            ldx         tmps + 1,y
            lda         tmps,y
            jsr         mem_ax
            ldx         #slo
            jsr         g_lda
            WITH        l_at, g_sta_at
            MOVR        l_t, l_at
            jsr         @on
            bcs         @back
            ldx         #shi
            jsr         g_lda
            jsr         t_up
            jsr         g_sta_at
            bra         @back
@done:
            lda         l_n
            sta         nt
            lda         l_b
            jsr         fget
            lda         cg + F_BANK
            cmp         cf + F_BANK
            beq         :+
            lda         l_b
            ldx         cf + F_BANK
            FAR1        far
            jmp         leave
:
            LDAX        cg + F_ADDR
            jmp         leave
@start:
            lda         l_b
            jsr         fget
            MOVR        l_at, cg + F_FRAME
            MOVR        l_u, cg + F_BITS
            stz         l_k
            rts
@on:                                                        ; The next one's place.  OUT: C = 1: this one's a byte
            lsr         l_u + 1
            ror         l_u
            php
            lda         #1
            bcs         :+
            inc
:
            clc
            adc         l_at
            sta         l_at
            bcc         :+
            inc         l_at + 1
:
            plp
            rts
; Does the node .A, .X call the function r_g, or one that does?  OUT: C = 1 if so
reaches:
            ENTER       4
            lda         (l_e)
            cmp         #OP_CALL
            bne         @parts
            ldy         #N_V
            lda         (l_e),y
            cmp         r_g
            beq         @yes
            jsr         f_at                                ; (Those it calls: the next bank, the same place)
            lda         fbank
            inc
            sta         $00
            lda         r_g
            and         #7
            tax
            lda         r_g
            lsr
            lsr
            lsr
            tay
            lda         (p1),y
            ldy         wbank
            sty         $00
:
            lsr
            dex
            bpl         :-
            bcs         @yes
@parts:
            ldy         #N_KT                               ; (A part that calls writes)
            lda         (l_e),y
            and         #FX_WM
            beq         @no
            jsr         first_x
@next:
            lda         l_x + 1
            beq         @no
            WITH        l_x, reaches
            bcs         @yes
            jsr         next_x
            bra         @next
@yes:
            sec
            jmp         leave
@no:
            clc
            jmp         leave
call:
            ENTER       2
            jsr         args
            jsr         e_jsr
            jsr         g_fresh
            jmp         leave

; ---- The system's READ, WRITE and SEEK: a file's number, and bytes of a buffer in this bank.  How many were read or written (SEEK: 0), or -1
fd:
            ENTER       L_SIZE
            jsr         mark
            jsr         kids
            jsr         tmp
            STAX        l_t
            STAX        put_t
            lda         #1
            sta         put_b
            lda         #M_FDNUM
            sta         w_m
            stz         w_1
            stz         w_2
            WITH        l_x, put16
            lda         (l_e)
            cmp         #OP_FDSEEK
            bne         @bytes
            WITH        l_y, g16
            EMIT        $85, r0, $86, r0 + 1, $64, r1, $64, r1 + 1    ; sta r0, stx r0 + 1, stz r1, stz r1 + 1
            EMIT        $A2, 0                              ; ldx #0
            jmp         @system
@bytes:
            jsr         b_of_e
            lda         #M_FDBANK
            jsr         same_bank
            lda         (l_y)
            bne         :+
            lda         (l_z)
            jeq         @place
:
            jsr         checks
            beq         @one
            lda         (l_y)                               ; Looked at: where it begins, how many, and where it ends
            beq         :+
            WITH        l_y, @look
            STAX        l_y
:
            lda         (l_z)
            beq         :+
            WITH        l_z, @look
            STAX        l_z
:
            jsr         at_e
            LDAX        l_z                                 ; (Nodes of their own: each is one thing's part only)
            jsr         copy_node
            STAX        l_u
            LDAX        l_y
            jsr         copy_node
            ldy         #N_NEXT
            lda         l_u
            sta         (np),y
            iny
            lda         l_u + 1
            sta         (np),y
            lda         np
            pha
            lda         np + 1
            pha
            stz         tv
            stz         tv + 1
            stz         t0
            lda         #OP_ADD
            jsr         node
            plx
            pla
            jsr         with_kids
            jsr         @look
            bra         @place
@one:
            lda         (l_y)                               ; (A place that the other changes, or that has to be worked out: in a word of its own)
            beq         @place
            jsr         opnd_y
            bcs         :+
            LDAX        l_z
            jsr         clash
            bcc         @place
:
            jsr         tmp
            STAX        l_u
            STAX        put_t
            stz         put_b
            stz         w_m
            WITH        l_y, put16
            WITH        l_y, num
            LDAX        l_u
            stz         put_b
            jsr         tmp_node
            STAX        l_y
@place:
            WITH        l_z, g16
            EMIT        $85, r1, $86, r1 + 1                ; sta r1, stx r1 + 1
            jsr         g_lost
            lda         l_b
            jsr         buf_at
            ldy         #B_AT
            lda         (p1),y
            sta         l_at
            iny
            lda         (p1),y
            sta         l_at + 1
            lda         (l_y)
            bne         @sum
            ldy         #N_V                                ; (Known)
            clc
            lda         (l_y),y
            adc         l_at
            pha
            iny
            lda         (l_y),y
            adc         l_at + 1
            sta         l_at + 1
            plx
            lda         #$A9                                ; lda #
            jsr         e_2
            EMIT        $85, r0
            lda         #$A9
            ldx         l_at + 1
            jsr         e_2
            EMIT        $85, r0 + 1
            bra         @system
@sum:
            WITH        l_y, g16
            EMIT        $18                                 ; clc
            lda         #$69                                ; adc #
            ldx         l_at
            jsr         e_2
            EMIT        $85, r0, $8A                        ; sta r0, txa
            lda         #$69
            ldx         l_at + 1
            jsr         e_2
            EMIT        $85, r0 + 1
@system:
            WITH        l_t, mem_ax
            lda         #$A5                                ; lda
            ldx         #slo
            jsr         e_o
            lda         (l_e)
            ldx         #<READ
            cmp         #OP_FDREAD
            beq         :+
            ldx         #<WRITE
            cmp         #OP_FDWRITE
            beq         :+
            ldx         #<SEEK
:
            txa
            ldx         #>READ
.assert     >READ = >WRITE .and >READ = >SEEK, error, "fd: the calls are in one page"
            jsr         e_jsr
            jsr         g_fresh
            jsr         unmark
            jsr         two_l
            lda         #BCS_
            ldx         l_1
            jsr         br
            lda         (l_e)
            cmp         #OP_FDSEEK
            bne         :+
            EMIT        $A9, 0, $A2, 0                      ; lda #0, ldx #0
:
            jsr         else
            EMIT        $A9, $FF, $A2, $FF
            lda         l_2
            jsr         at
            jsr         g_fresh
            jmp         leave
@look:                                                      ; The number .A, .X: 0 to the buffer's size
            STAX        l_px
            lda         l_b
            jsr         buf_at
            ldy         #B_N
            clc
            lda         (p1),y
            adc         #1
            sta         in_n
            iny
            lda         (p1),y
            adc         #0
            sta         in_n + 1
            jmp         look_in
; The buffer l_b has to be in the function's bank: else .A is said
same_bank:
            pha
            lda         l_b
            jsr         buf_at
            ldy         #B_BANK
            lda         (p1),y
            cmp         cf + F_BANK
            bne         :+
            pla
            rts
:
            lda         l_b
            jsr         say_buf
            jsr         at_e
            pla
            jmp         no_f

; ---- What's done for what it does
; Is the node .A, .X nothing at all?  OUT: C = 1 if so (none; T, NIL, or nop)
idle:
            cpx         #0
            beq         :+
            STAX        np
            lda         (np)
            cmp         #OP_T
            bcc         @no
            cmp         #OP_NOP + 1
            bcs         @no
:
            sec
            rts
@no:
            clc
            rts
st:
            ENTER       L_SIZE
            bit         g_dead
            bmi         s_done
            jsr         kids
            lda         (l_e)
            asl
            tax
            jmp         (st_by,x)
st_by:      .word       s_no, s_no, s_no, s_no, s_done, s_done, s_done, s_no, s_call                                  ; num var tmp get t nil nop peek call
            .word       s_fd, s_fd, s_fd                                                                              ; fdread fdwrite fdseek
            .word       s_no, s_no, s_no, s_no, s_no, s_no, s_no, s_no, s_no, s_no, s_no, s_no                        ; (numbers)
            .word       s_no, s_no, s_no, s_no, s_no, s_no, s_no, s_no                                                ; (tests)
            .word       s_if, s_do, s_while, s_dotimes, s_set, s_put, s_poke, s_fill, s_copy
.assert     * - st_by = 2 * OP_COUNT, error, "st_by: one for each op"
s_no:
            jsr         at_e
            NO          M_NOTHING
s_call:
            WITH        l_e, call
s_done:
            jmp         leave
s_fd:
            WITH        l_e, fd
            jmp         leave
s_put:
            WITH        l_e, put
            jmp         leave
s_do:
            jsr         do_st
            WITH        l_x, st
            jmp         leave
s_if:
            jsr         two_l
            WITH        l_z, idle
            lda         #0
            rol
            sta         l_h
            WITH        l_y, idle
            bcs         @noy
            jsr         if_else
            WITH        l_y, st
            lda         l_h
            bne         :+
            jsr         else
            WITH        l_z, st
            lda         l_2
            bra         :++
:
            lda         l_1
:
            jsr         at
            jmp         leave
@noy:
            lda         l_h
            beq         :+
            jsr         at_e
            NO          M_IFNOTHING
:
            lda         l_1                                 ; Only what's done if it isn't so
            sta         t_yes
            stz         t_no
            WITH        l_x, test
            WITH        l_z, st
            lda         l_1
            jsr         at
            jmp         leave
s_while:
            jsr         two_l
            stz         t_yes
            lda         l_2
            sta         t_no
            WITH        l_x, test
            bit         g_dead
            bmi         @past
            lda         l_1
            jsr         loop_l
            MOVR        l_u, l_x
            jsr         next_x
            jsr         body
            jsr         stop
            lda         l_1
            sta         t_yes
            stz         t_no
            WITH        l_u, test
@past:
            lda         l_2
            jsr         at
            jmp         leave
; From l_x on, each done for what it does
body:
            ENTER       0
@next:
            WITH        l_x, st
            jsr         next_x
            lda         l_x + 1
            bne         @next
            jmp         leave
; A loop's end: Ctrl-C looked for
stop:
            EMIT        $2C, <A_INTR, >A_INTR, $10, 3, $4C, <h_stop, >h_stop    ; bit intr, bpl past it, jmp stop
            stz         g_nz
            rts
s_poke:
            lda         #M_MEMBYTE
            jsr         say_byte
            stz         w_1
            lda         (l_x)
            bne         @asked
            lda         (l_y)
            bne         :+
            ldy         #N_V
            lda         (l_y),y
            iny
            ora         (l_y),y
            iny
            ora         (l_y),y
            bne         :+
            lda         #$64                                ; stz
            bra         :++
:
            WITH        l_y, b8
            lda         #$85                                ; sta
:
            pha
            jsr         ov_x
            pla
            jsr         e_m
            jmp         leave
@asked:
            lda         nt
            sta         l_n
            jsr         tmp
            STAX        l_t
            jsr         clash_xy
            bcs         @order
            WITH        l_y, b8
            WITH        l_t, g_sta_at
            WITH        l_x, g16
            EMIT        $85, Z_P, $86, Z_P + 1
            stz         g_p
            WITH        l_t, mem_ax
            ldx         #slo
            jsr         g_lda
            bra         @sta
@order:
            MOVR        put_t, l_t
            stz         put_b
            stz         w_m
            WITH        l_x, put16
            lda         #M_MEMBYTE
            jsr         say_byte
            stz         w_1
            WITH        l_y, b8
            WITH        l_t, mem_ax
            lda         #$A6                                ; ldx
            ldx         #slo
            jsr         e_o
            EMIT        $86, Z_P
            lda         #$A6
            ldx         #shi
            jsr         e_o
            EMIT        $86, Z_P + 1
            stz         g_p
            stz         g_nz
@sta:
            EMIT        $92, Z_P                            ; sta (P)
            lda         l_n
            sta         nt
            jmp         leave

; A variable: l_b it, l_t its address, l_h <> 0 if it's a byte
var_b:
            jsr         b_of_e
            jsr         v_at2
            ldy         #V_ADDR
            lda         (p1),y
            sta         l_t
            iny
            lda         (p1),y
            sta         l_t + 1
            ldy         #V_FLAGS
            lda         (p1),y
            and         #VF_BYTE
            sta         l_h
            rts
; l_t and the byte after it: nothing's the same as either
kill_t:
            MOVR        ov, l_t
            jsr         g_kill
            jsr         t_up
            STAX        ov
            jmp         g_kill
; The instruction .A (its zero page form) of l_t; of the byte after it
t_op:
            ldx         l_t
            stx         ov
            ldx         l_t + 1
            stx         ov + 1
            jmp         e_m
t1_op:
            pha
            jsr         t_up
            STAX        ov
            pla
            jmp         e_m
s_set:
            jsr         var_b
            WITH        l_x, num
            jsr         checks                              ; l_k: it's to be looked at
            sta         l_k
            beq         @unasked
            ldy         #N_KT
            lda         (l_x),y
            and         #KT_OVER
            bne         @unasked
            lda         l_h
            beq         :+
            jsr         byte_x
            bcc         @unasked
:
            stz         l_k
@unasked:
            lda         l_k
            jne         @plain
            lda         (l_x)
            cmp         #OP_ADD
            beq         :+
            cmp         #OP_SUB
            bne         @plain
:
            sta         l_md                                ; (Which)
            MOVR        l_px, l_x
            MOVR        l_u, l_e
            MOVR        l_e, l_x                            ; (l_x and l_y its two)
            jsr         kids
            MOVR        l_e, l_u
            lda         l_md
            cmp         #OP_ADD
            bne         @sum
            lda         (l_x)                               ; 1 more or less than itself?
            cmp         #OP_VAR
            bne         @sum
            ldy         #N_V
            lda         (l_x),y
            cmp         l_b
            bne         @sum
            jsr         one_y
            bcs         @sum
            tax
            lda         l_h
            bne         @byte
            txa
            bmi         @sum
            jsr         inc_t
            jmp         leave
@byte:
            lda         #$E6                                ; inc
            cpx         #1
            beq         :+
            lda         #$C6                                ; dec
:
            jsr         t_op
            jsr         g_kill
            stz         g_nz
            jmp         leave
@sum:
            lda         l_h
            bne         @whole
            jsr         opnd_y
            bcs         @whole
            jsr         opnd_x
            bcs         @whole
            jmp         set_sum
@whole:
            MOVR        l_x, l_px
@plain:
            MOVR        put_t, l_t
            lda         l_h
            sta         put_b
            lda         #M_VARBYTE
            jsr         say_byte
            WITH        l_x, put16
            jmp         leave
; The word l_t one more
inc_t:
            jsr         new_l
            sta         l_1
            lda         #$E6                                ; inc
            jsr         t_op
            jsr         kill_t
            stz         g_nz
            lda         #BNE_
            ldx         l_1
            jsr         br
            lda         #$E6
            jsr         t1_op
            lda         l_1
            jmp         at
; A word that's two that need no work, added or taken away
set_sum:
            lda         #1
            ldx         l_md
            cpx         #OP_ADD
            beq         :+
            dec
:
            sta         l_k                                 ; (1: added)
            lda         (l_y)
            bne         :+
            ldy         #N_W
            lda         (l_y),y
            bpl         :+
            lda         l_k
            eor         #1
            sta         l_k
:
            jsr         opnd_x
            ldx         #slo
            jsr         g_lda
            jsr         @y
            jsr         pre_op
            ldx         #slo
            jsr         g_alu
            jsr         hi_is0
            bne         @both
            jsr         opnd_x
            lda         slo
            cmp         #O_MEM
            bne         @both
            lda         slo + 1
            cmp         l_t
            bne         @both
            lda         slo + 2
            cmp         l_t + 1
            bne         @both
            jsr         new_l                               ; To itself, and a byte: its high one only if there's a carry
            sta         l_1
            WITH        l_t, g_sta_at
            jsr         t_up
            STAX        ov
            jsr         g_kill
            jsr         carry_br
            ldx         l_1
            jsr         br
            lda         #$C6                                ; dec
            ldx         l_k
            beq         :+
            lda         #$E6                                ; inc
:
            jsr         t1_op
            lda         l_1
            jsr         at
            stz         g_nz
            jmp         leave
@both:
            lda         #$85                                ; sta
            jsr         t_op
            jsr         opnd_x
            lda         #$A5                                ; lda
            ldx         #shi
            jsr         e_o
            jsr         @y
            jsr         add_op
            ldx         #shi
            jsr         e_o
            lda         #$85
            jsr         t1_op
            jsr         g_lost
            jsr         kill_t
            jmp         leave
@y:                                                         ; (One below 0: its opposite)
            lda         (l_y)
            bne         :+
            ldy         #N_W
            lda         (l_y),y
            bpl         :+
            jmp         minus_s
:
            jmp         opnd_y

; A loop that counts: l_b its variable; its limit l_x as it is, or (l_k) the word l_u
s_dotimes:
            jsr         var_b
            WITH        l_x, num
            jsr         two_l
            lda         nt
            sta         l_n
            lda         (l_x)
            bne         @asked
            lda         l_h
            beq         @asis
            jsr         byte_x                              ; (A number below 0's no mistake: it's 0 times)
            bcs         @asis
            ldy         #N_W
            lda         (l_x),y
            bmi         @asis
            lda         l_b
            jsr         say_var
            jsr         at_e
            NO          M_COUNTS
@asked:
            cmp         #OP_VAR
            bne         @kept
            MOVR        l_z, l_x                            ; A variable: if nothing in the loop changes one
@each:
            ldy         #N_NEXT
            lda         (l_z),y
            tax
            iny
            lda         (l_z),y
            beq         @asis
            sta         l_z + 1
            stx         l_z
            ldy         #N_KT
            lda         (l_z),y
            and         #FX_WV
            beq         @each
            bra         @kept
@asis:
            stz         l_k
            lda         l_h
            beq         @begin
            jsr         checks
            beq         @begin
            jsr         byte_x
            bcs         @begin
@kept:
            jsr         tmp
            STAX        l_u
            STAX        put_t
            lda         l_h
            sta         put_b
            lda         #M_VARCOUNT
            jsr         say_byte
            WITH        l_x, put16
            lda         #1
            sta         l_k
@begin:
            WITH        l_t, g_stz_at
            lda         l_h
            bne         :+
            jsr         t_up
            jsr         g_stz_at
:
            ldy         #N_LO + 1                           ; None at all, perhaps?
            lda         (l_x),y
            bmi         :+
            dey
            ora         (l_x),y
            bne         :++
:
            stz         t_yes
            lda         l_2
            sta         t_no
            jsr         @more
:
            lda         l_1
            jsr         loop_l
            MOVR        l_z, l_x
            jsr         next_x
            jsr         body
            MOVR        l_x, l_z
            jsr         stop
            bit         g_dead
            bmi         @past
            lda         l_1                                 ; (inc_t's label is its own)
            pha
            lda         l_h
            bne         :+
            jsr         inc_t
            bra         :++
:
            jsr         new_l                               ; (Made, and not used)
            lda         #$E6                                ; inc
            jsr         t_op
            jsr         kill_t
            stz         g_nz
:
            pla
            sta         t_yes
            stz         t_no
            jsr         @more
@past:
            lda         l_2
            jsr         at
            lda         l_n
            sta         nt
            jmp         leave
@more:                                                      ; Is there more to do?
            lda         l_k
            beq         :+
            WITH        l_u, mem_ax
            bra         :++
:
            jsr         opnd_x
:
            jsr         to_r
            WITH        l_t, mem_ax
            lda         l_h
            bne         :+
            jsr         to_q
            lda         #OP_LT
            clc
            jmp         cmp16
:
            ldx         #slo
            jsr         g_lda
            lda         #CMP_
            ldx         #rlo
            jsr         e_o
            stz         g_nz
            lda         #BCC_
            ldx         t_yes
            ldy         t_no
            jmp         go

; A buffer filled: all of it, or l_z's number of bytes from l_y.  (l_1 the loop)
s_fill:
            jsr         new_l
            sta         l_1
            jsr         b_of_e
            lda         #M_OTHERBANK
            jsr         same_bank
            jsr         mark
            lda         l_y + 1
            beq         @all
            jsr         tmp
            STAX        l_t
            jsr         @byte
            WITH        l_t, g_sta_at
            jsr         many_z
            LDAX        l_y
            jsr         spot
            jsr         point
            lda         #$A0                                ; ldy #
            ldx         l_z
            jsr         e_2
            stz         g_y
            WITH        l_t, mem_ax
            ldx         #slo
            jsr         g_lda
            lda         l_1
            jsr         loop_l
            EMIT        $88, $91, Z_P                       ; dey, sta (P),y
            lda         l_z
            cmp         #1
            beq         :+
            EMIT        $C0, 0                              ; cpy #0
            jsr         @again
:
            jsr         g_fresh
            jsr         unmark
            jmp         leave
@again:
            lda         #BNE_
            ldx         l_1
            jmp         br
@byte:
            lda         #M_BYTEOF
            jsr         say_byte
            LDAX        l_x
            jmp         b8
@all:
            jsr         @byte
            EMIT        $A0, 0                              ; ldy #0
            lda         l_1
            jsr         loop_l
            lda         l_b
            jsr         buf_at
            ldy         #B_AT
            lda         (p1),y
            sta         ov
            iny
            lda         (p1),y
            sta         ov + 1
            iny
            lda         (p1),y
            sta         l_z
            iny
            lda         (p1),y
            sta         l_z + 1
            beq         @less
            cmp         #1
            bne         @pages
            lda         l_z
            beq         @page                               ; (256)
@pages:
            jsr         @sta                                ; A page at a time ...
            inc         ov + 1
            dec         l_z + 1
            bne         @pages
            lda         l_z                                 ;   and the 256 to its end
            beq         @iny
            dec         ov + 1
            clc
            adc         ov
            sta         ov
            bcc         @page
            inc         ov + 1
@page:
            jsr         @sta
@iny:
            EMIT        $C8                                 ; iny
            bra         @end
@less:
            jsr         @sta
            EMIT        $C8
            lda         #$C0                                ; cpy #
            ldx         l_z
            jsr         e_2
@end:
            jsr         @again
            jsr         g_fresh
            jmp         leave
@sta:
            lda         #$85
            jmp         e_ay
; l_z, how many (1 to 256): its low byte
many_z:
            ldy         #N_V
            lda         (l_z),y
            sta         l_z
            rts
; l_z bytes of the buffer N_W from the third's ... copied: l_x's place in l_b (to), l_y's in the other (from).  (l_1 the loop)
s_copy:
            jsr         new_l
            sta         l_1
            jsr         b_of_e
            lda         #M_OTHERBANK
            jsr         same_bank
            ldy         #N_W
            lda         (l_e),y
            sta         l_k
            sta         l_b
            lda         #M_OTHERBANK
            jsr         same_bank
            jsr         mark
            stz         l_h                                 ; (Inside one buffer, down: the first byte first)
            jsr         b_of_e
            cmp         l_k
            bne         :+
            ldy         #N_V
            lda         (l_x),y
            cmp         (l_y),y
            iny
            lda         (l_x),y
            sbc         (l_y),y
            bcs         :+
            inc         l_h
:
            jsr         many_z
            LDAX        l_x
            jsr         spot
            lda         l_px + 1
            beq         :+
            WITH        l_px, opnd
            bcc         :+
            jsr         keep                                ; (Before the other: and a call in it would use H)
:
            lda         l_at                                ; (l_x to: its address; l_u: the rest)
            pha
            lda         l_at + 1
            pha
            MOVR        l_u, l_px
            ldy         #N_W
            lda         (l_e),y
            sta         l_b
            LDAX        l_y
            jsr         spot
            pla
            sta         l_y + 1
            pla
            sta         l_y
            jsr         point
            EMIT        $A5, Z_P, $85, Z_H                  ; lda P, sta H, lda P + 1, sta H + 1
            EMIT        $A5, Z_P + 1, $85, Z_H + 1
            jsr         g_lost
            MOVR        l_at, l_y
            MOVR        l_px, l_u
            jsr         point
            ldx         #0
            lda         l_h
            bne         :+
            ldx         l_z
            dex
:
            lda         #$A0                                ; ldy #
            jsr         e_2
            lda         l_1
            jsr         loop_l
            EMIT        $B1, Z_H, $91, Z_P                  ; lda (H),y, sta (P),y
            lda         l_h
            beq         @down
            EMIT        $C8                                 ; iny
            ldx         l_z
            beq         @bne
            bra         @cpy
@down:
            EMIT        $88                                 ; dey
            lda         l_z
            dec
            bpl         @bpl
            ldx         #$FF
@cpy:
            lda         #$C0                                ; cpy #
            jsr         e_2
@bne:
            lda         #BNE_
            bra         :+
@bpl:
            lda         #BPL_
:
            ldx         l_1
            jsr         br
            jsr         g_fresh
            jsr         unmark
            jmp         leave

; ---- What the function gives (ends_r): nothing; T or NIL (.A 1 or 0, and Z so); or a number, in .A, and .X if it's a word
g_ret:
            ENTER       L_SIZE
            bit         g_dead
            bmi         @rts
            jsr         kids
            lda         (l_e)
            cmp         #OP_DO
            beq         @do
            cmp         #OP_IF
            beq         @if
            cmp         #OP_CALL
            beq         @call
@plain:
            lda         ends_r
            beq         @none
            cmp         #R_BOOL
            jeq         @bool
            cmp         #R_WORD
            beq         @word
            WITH        l_e, g8
            bra         @end
@word:
            WITH        l_e, g16
            bra         @end
@none:
            WITH        l_e, st
@end:
            jsr         g_leave
@rts:
            jmp         leave
@do:
            jsr         do_st
            WITH        l_x, g_ret
            bra         @rts
@if:
            lda         ends_r
            bne         :+
            WITH        l_y, idle
            bcc         :+
            WITH        l_z, idle
            bcs         @plain                              ; (Nothing either way: a mistake)
:
            jsr         new_l
            sta         l_1
            jsr         if_else
            WITH        l_y, g_ret
            lda         l_1
            jsr         at
            lda         l_z + 1
            beq         @end
            WITH        l_z, g_ret
            bra         @rts
@call:                                                      ; One that gives the same: gone to, not called
            jsr         b_of_e
            jsr         fget
            lda         ends_r
            beq         :+
            cmp         cg + F_RET
            jne         @plain
:
            WITH        l_e, args
            STAX        ov
            lda         #$4C                                ; jmp
            jsr         e_endjmp
            bra         @rts
@bool:
            lda         (l_e)
            cmp         #OP_T
            beq         @t
            cmp         #OP_NIL
            beq         @nil
            jsr         new_l
            sta         l_1
            stz         t_yes
            sta         t_no
            WITH        l_e, test
            EMIT        $A9, 1                              ; lda #1
            jsr         g_leave
            lda         l_1
            jsr         at
@nil:
            EMIT        $A9, 0
            jmp         @end
@t:
            EMIT        $A9, 1
            jmp         @end
g_leave:
            bit         g_dead
            bmi         :+
            lda         #$60                                ; rts
            jmp         e_end
:
            rts

; ---- The function's code, its tree .A, .X: put at its bank's end (lay_at)
gen:
            STAX        l_e
            jsr         g_start
            WITH        l_e, g_ret
            jsr         g_leave
            FAR1        settle
            rts
