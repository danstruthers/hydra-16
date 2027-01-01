; ****************************************************************************
; kind.inc - what each part of a function's tree is: a number from this to that, T or NIL, or nothing.  A number is the word its range
; allows, so its range says whether a byte will do.  nativegen.js's kind.  native.s has it

.bss
k_xlo:      .res        2                                   ; Two parts' ranges, in this order
k_xhi:      .res        2
k_ylo:      .res        2
k_yhi:      .res        2
k_lo:       .res        2                                   ; The node's ...
k_hi:       .res        2
k_kt:       .res        1                                   ;   and its kind
k_m:        .res        2                                   ; A product's
k_p:        .res        2
k_s:        .res        1
K_XLO           = 0
K_XHI           = 2
K_YLO           = 4
K_YHI           = 6

.segment "CODE2"
; The first three parts of l_e: l_x, l_y, l_z (a high byte of 0: none)
kids:
            ldy         #N_KID
            lda         (l_e),y
            sta         l_x
            iny
            lda         (l_e),y
            sta         l_x + 1
            stz         l_y + 1
            stz         l_z + 1
            beq         @rts
            ldy         #N_NEXT
            lda         (l_x),y
            sta         l_y
            iny
            lda         (l_x),y
            sta         l_y + 1
            beq         @rts
            lda         (l_y),y
            sta         l_z + 1
            dey
            lda         (l_y),y
            sta         l_z
@rts:
            rts

; l_x on to the last of the parts
last_x:
            ldy         #N_NEXT + 1
            lda         (l_x),y
            beq         :+
            tax
            dey
            lda         (l_x),y
            sta         l_x
            stx         l_x + 1
            bra         last_x
:
            rts

; np's line what's said is of
at_np:
            ldy         #N_LINE
            lda         (np),y
            sta         mline
            iny
            lda         (np),y
            sta         mline + 1
            rts
at_e:
            MOVR        np, l_e
            bra         at_np
; The symbol of np's buffer, or its variable, for what's said; and the buffer's size
np_buf:
            ldy         #N_V
            lda         (np),y
            jmp         say_buf
np_var:
            ldy         #N_V
            lda         (np),y
say_var:
            jsr         v_at2
            lda         (p1)
            sta         mn
            ldy         #1
            lda         (p1),y
            sta         mn + 1
            rts
; .A: a variable.  OUT: p1 it.  Keeps .X
v_at2:
            stz         p1 + 1
            asl
            asl
            asl
            rol         p1 + 1
            adc         #<vars
            sta         p1
            lda         p1 + 1
            adc         #>vars
            sta         p1 + 1
            rts

; The node .A, .X a number, or it's said.  OUT: np it.  num_x, num_y: l_x, l_y
num_x:
            LDAX        l_x
            bra         num
num_y:
            LDAX        l_y
            bra         num
num_e:
            LDAX        l_e
num:
            jsr         kind
            cmp         #KT_NUM
            bne         :+
            rts
:
            cmp         #KT_BOOL
            php
            jsr         at_np
            plp
            bne         :+
            NO          M_ISBOOL
:
            NO          M_ISNONE

; The same, and is it a byte?  OUT: C = 1 if so
byte_x:
            LDAX        l_x
            bra         byte
byte_y:
            LDAX        l_y
            bra         byte
byte_e:
            LDAX        l_e
byte:
            jsr         num
byte_np:
            ldy         #N_LO + 1
            lda         (np),y
            ldy         #N_HI + 1
            ora         (np),y
            cmp         #1                                  ; (C = 1 if it isn't 0)
            bcs         :+
            sec
            rts
:
            clc
            rts

; The kind of the node .A, .X, worked out the first time.  OUT: .A KT_*, np it
kind:
            STAX        np
            ldy         #N_KT
            lda         (np),y
            and         #KT_MASK
            beq         :+
            rts
:
            lda         np
            ENTER       8
            jsr         kids
            lda         (l_e)
            cmp         #OP_ADD
            bcc         :+
            cmp         #OP_SHR + 1
            bcs         :+
            WITH        l_x, kind                           ; (Its parts' first, from here: deeper, they'd fill the processor's stack)
            jsr         num_x
            WITH        l_y, kind
:
            lda         (l_e)
            asl
            tax
            jmp         (k_by,x)
k_by:       .word       k_num, k_var, k_word, k_byte, k_bool, k_bool, k_none, k_byte, k_call       ; num var tmp get t nil nop peek call
            .word       k_word, k_word, k_seek                                                     ; fdread fdwrite fdseek
            .word       k_add, k_sub, k_mul, k_and, k_or, k_or, k_min, k_max, k_quot, k_rem, k_shl, k_shr
            .word       k_bool, k_bool, k_bool, k_bool, k_bool, k_bool, k_bool, k_bool             ; lt gt le ge eq not land lor
            .word       k_if, k_do, k_none, k_none, k_none, k_none, k_none, k_none, k_none         ; if do while dotimes set put poke fill copy
.assert     * - k_by = 2 * OP_COUNT, error, "k_by: one for each op"
k_num:
            ldy         #N_V
            lda         (l_e),y
            sta         k_lo
            iny
            lda         (l_e),y
            sta         k_lo + 1
            bpl         @same
            iny
            lda         (l_e),y
            bmi         @same
            sta         md + 2
            MOVR        md, k_lo
            jsr         at_e
            NO          M_PASTNUM
@same:
            MOVR        k_hi, k_lo
            bra         k_number
k_var:
            ldy         #N_V
            lda         (l_e),y
            jsr         v_at2
            ldy         #V_FLAGS
            lda         (p1),y
            lsr                                             ; (VF_BYTE)
            bcc         k_word
k_byte:
            LDR         k_hi, 255
k_from0:
            stz         k_lo
            stz         k_lo + 1
k_number:
            lda         #KT_NUM
            bra         k_done
k_over:                                                     ; (It may have gone past 16 bits)
            lda         #KT_NUM | KT_OVER
            .byte       $2C                                 ; (bit: the lda skipped)
k_word:
            lda         #KT_NUM
            tax
            LDR         k_lo, $8000
            LDR         k_hi, $7FFF
            txa
            bra         k_done
k_seek:
            LDR         k_lo, $FFFF
            stz         k_hi
            stz         k_hi + 1
            bra         k_number
k_bool:
            lda         #KT_BOOL
            bra         k_done
k_none:
            lda         #KT_NONE
k_done:                                                     ; .A: the kind, and KT_OVER; k_lo and k_hi
            sta         k_kt
            ldy         #N_KT
            ora         (l_e),y
            sta         (l_e),y
            ldy         #N_LO
            ldx         #0
:
            lda         k_lo,x
            sta         (l_e),y
            iny
            inx
            cpx         #4
            bne         :-
            MOVR        np, l_e
            lda         k_kt
            and         #KT_MASK
            jmp         leave
k_call:
            ldy         #N_V
            lda         (l_e),y
            jsr         fget
            lda         cg + F_RET
            beq         k_none
            cmp         #R_BOOL
            beq         k_bool
            ldx         #3
:
            lda         cg + F_LO,x
            sta         k_lo,x
            dex
            bpl         :-
            bra         k_number
k_do:
            jsr         last_x                              ; The last of them's
            WITH        l_x, kind
            ldy         #N_LO + 3
            ldx         #3
:
            lda         (np),y
            sta         k_lo,x
            dey
            dex
            bpl         :-
            ldy         #N_KT
            lda         (np),y
            and         #KT_MASK | KT_OVER
            bra         k_done
k_if:
            lda         l_z + 1
            beq         k_none
            WITH        l_y, kind
            pha
            WITH        l_z, kind
            tax
            pla
            cmp         #KT_NONE
            beq         k_none
            cpx         #KT_NONE
            jeq         k_none
            stx         t0
            cmp         t0
            beq         :+
            jsr         at_e
            NO          M_BOTH
:
            cmp         #KT_BOOL
            jeq         k_bool
            MOVR        l_x, l_y                            ; A number from the less to the more
            MOVR        l_y, l_z
            jsr         k_load
            jsr         k_lows
            ldx         #K_XHI
            ldy         #K_YHI
            jsr         k_most
k_sethi:                                                    ; (k_hi the range .X)
            lda         k_xlo,x
            sta         k_hi
            lda         k_xlo + 1,x
            sta         k_hi + 1
            jmp         k_number
; l_x and l_y numbers, and their ranges
k_both:
            jsr         num_x
            jsr         num_y
k_load:
            ldy         #N_LO
            ldx         #0
:
            lda         (l_x),y
            sta         k_xlo,x
            lda         (l_y),y
            sta         k_ylo,x
            iny
            inx
            cpx         #4
            bne         :-
            rts
; The less, and the more, of the ranges' .X and .Y: .X
k_least:
            jsr         k_less
            bcs         :+
            bra         k_y
k_most:
            jsr         k_less
            bcc         :+
k_y:
            tya
            tax
:
            rts
; .X below .Y?  OUT: C = 1 if so.  Keeps .X, .Y
k_less:
            lda         k_xlo,x
            cmp         k_xlo,y
            lda         k_xlo + 1,x
            sbc         k_xlo + 1,y
            bvc         :+
            eor         #$80
:
            asl
            rts
; k_lo the less of the two's least
k_lows:
            ldx         #K_XLO
            ldy         #K_YLO
            jsr         k_least
k_setlo:
            lda         k_xlo,x
            sta         k_lo
            lda         k_xlo + 1,x
            sta         k_lo + 1
            rts
k_add:
            jsr         k_both
            ldx         #0
            ldy         #0
:
            clc
            lda         k_xlo,x
            adc         k_ylo,x
            sta         k_lo,x
            lda         k_xlo + 1,x
            adc         k_ylo + 1,x
            sta         k_lo + 1,x
            bvc         :+
            iny
:
            inx
            inx
            cpx         #4
            bne         :--
            tya
            beq         k_ok
k_far:
            jmp         k_over
k_ok:
            jmp         k_number
k_sub:
            jsr         k_both
            ldy         #0
            sec
            lda         k_xlo
            sbc         k_yhi
            sta         k_lo
            lda         k_xlo + 1
            sbc         k_yhi + 1
            sta         k_lo + 1
            bvc         :+
            iny
:
            sec
            lda         k_xhi
            sbc         k_ylo
            sta         k_hi
            lda         k_xhi + 1
            sbc         k_ylo + 1
            sta         k_hi + 1
            bvs         k_far
            tya
            bne         k_far
            bra         k_ok
k_mul:
            jsr         k_both
            ldx         #K_XLO
            ldy         #K_YLO
            jsr         k_times
            bcs         k_far
            MOVR        k_lo, k_p
            MOVR        k_hi, k_p
            ldx         #K_XLO
            ldy         #K_YHI
            jsr         @more
            ldx         #K_XHI
            ldy         #K_YLO
            jsr         @more
            ldx         #K_XHI
            ldy         #K_YHI
            jsr         @more
            bra         k_ok
@more:
            jsr         k_times
            bcs         @far
            ldx         #k_p - k_xlo
            ldy         #k_lo - k_xlo
            jsr         k_less
            bcc         :+
            MOVR        k_lo, k_p
:
            ldx         #k_hi - k_xlo
            ldy         #k_p - k_xlo
            jsr         k_less
            bcc         :+
            MOVR        k_hi, k_p
:
            rts
@far:
            pla
            pla
            jmp         k_far
; k_p the product of the ranges' .X and .Y.  OUT: C = 1 if it's past 16 bits
k_times:
            lda         k_xlo + 1,x
            eor         k_xlo + 1,y
            sta         k_s
            jsr         k_size
            STAX        t0
            tya
            tax
            jsr         k_size
            STAX        k_m
            stz         k_p
            stz         k_p + 1
            ldx         #16
@bit:
            asl         k_p
            rol         k_p + 1
            bcs         @rts
            asl         t0
            rol         t1
            bcc         :+
            clc
            lda         k_p
            adc         k_m
            sta         k_p
            lda         k_p + 1
            adc         k_m + 1
            sta         k_p + 1
            bcs         @rts
:
            dex
            bne         @bit
            lda         k_p + 1
            bit         k_s
            bmi         @minus
            asl                                             ; (Past 32767)
@rts:
            rts
@minus:
            sec
            lda         #0
            sbc         k_p
            sta         k_p
            lda         #0
            sbc         k_p + 1
            sta         k_p + 1
            bmi         @good
            ora         k_p                                 ; (0, or it's past -32768)
            cmp         #1
            rts
@good:
            clc
            rts
; The range .X's size, its sign off: .A, .X.  Keeps .Y
k_size:
            lda         k_xlo + 1,x
            bmi         :+
            pha
            lda         k_xlo,x
            plx
            rts
:
            sec
            lda         #0
            sbc         k_xlo,x
            pha
            lda         #0
            sbc         k_xlo + 1,x
            tax
            pla
            rts
k_and:
            jsr         k_both                              ; Nothing below 0 in one: it's from 0 to that one's most
            ldx         #K_XHI
            lda         k_xlo + 1
            bpl         :+
            ldx         #K_YHI
            lda         k_ylo + 1
            bmi         k_wide
            bra         @to
:
            lda         k_ylo + 1
            bmi         @to
            ldy         #K_YHI
            jsr         k_least
@to:
            stz         k_lo
            stz         k_lo + 1
            jmp         k_sethi
k_wide:
            jmp         k_word
k_or:
            jsr         k_both
            lda         k_xlo + 1
            ora         k_ylo + 1
            bmi         k_wide
            lda         k_xhi                               ; All the bits up to the highest
            ora         k_yhi
            sta         k_hi
            lda         k_xhi + 1
            ora         k_yhi + 1
            sta         k_hi + 1
            beq         @low
            ldy         #$FF
            sty         k_hi
            jsr         @fill
            sta         k_hi + 1
            jmp         k_from0
@low:
            lda         k_hi
            jsr         @fill
            sta         k_hi
            jmp         k_from0
@fill:
            sta         t0
            ldx         #7
:
            lsr
            tsb         t0
            dex
            bne         :-
            lda         t0
            rts
k_min:
            jsr         k_both
            jsr         k_lows
            ldx         #K_XHI
            ldy         #K_YHI
            jsr         k_least
            jmp         k_sethi
k_max:
            jsr         k_both
            ldx         #K_XLO
            ldy         #K_YLO
            jsr         k_most
            jsr         k_setlo
            ldx         #K_XHI
            ldy         #K_YHI
            jsr         k_most
            jmp         k_sethi
k_quot:
            jsr         k_both
            lda         k_xlo + 1
            ora         k_ylo + 1
            bmi         k_wide
k_tox:
            stz         k_lo
            stz         k_lo + 1
            ldx         #K_XHI
            jmp         k_sethi
k_rem:
            jsr         k_both
            lda         k_xlo + 1
            ora         k_ylo + 1
            jmi         k_wide
            lda         k_yhi                               ; Less than what it's divided by
            ora         k_yhi + 1
            beq         :++
            lda         k_yhi
            bne         :+
            dec         k_yhi + 1
:
            dec         k_yhi
:
            stz         k_lo
            stz         k_lo + 1
            ldx         #K_XHI
            ldy         #K_YHI
            jsr         k_least
            jmp         k_sethi
k_shl:
            jsr         k_shift
            bcs         @asked
            beq         @same
@bit:
            ldy         #0
:
            lda         k_xlo + 1,y
            asl
            eor         k_xlo + 1,y
            bmi         @past
            lda         k_xlo,y
            asl
            sta         k_xlo,y
            lda         k_xlo + 1,y
            rol
            sta         k_xlo + 1,y
            iny
            iny
            cpy         #4
            bne         :-
            dex
            bne         @bit
@same:
            ldx         #K_XLO
            jsr         k_setlo
            ldx         #K_XHI
            jmp         k_sethi
@asked:
@past:
            jmp         k_over
k_shr:
            jsr         k_shift
            bcs         @asked
            beq         @same
@bit:
            lda         k_xlo + 1
            asl
            ror         k_xlo + 1
            ror         k_xlo
            lda         k_xhi + 1
            asl
            ror         k_xhi + 1
            ror         k_xhi
            dex
            bne         @bit
@same:
            ldx         #K_XLO
            jsr         k_setlo
            ldx         #K_XHI
            jmp         k_sethi
@asked:
            lda         k_xlo + 1
            bpl         :+
            jmp         k_word
:
            jmp         k_tox
; A shift's two.  OUT: C = 0, .X how far (Z: 0), if it's known; else C = 1: it has to be a byte
k_shift:
            jsr         k_both
            lda         (l_y)
            bne         :+
            ldx         k_ylo
            clc
            rts
:
            lda         k_ylo + 1
            ora         k_yhi + 1
            bne         :+
            sec
            rts
:
            MOVR        np, l_y
            jsr         at_np
            NO          M_HOWFAR

; What the function gives, its tree .A, .X: ends_r R_*, ends_lo and ends_hi
ends:
            jsr         kind
            ldx         #3
:
            stz         ends_lo,x
            dex
            bpl         :-
            ldx         #R_NONE
            cmp         #KT_NONE
            beq         @done
            ldx         #R_BOOL
            cmp         #KT_BOOL
            beq         @done
            ldy         #N_LO
            ldx         #0
:
            lda         (np),y
            sta         ends_lo,x
            iny
            inx
            cpx         #4
            bne         :-
            jsr         byte_np
            ldx         #R_WORD
            bcc         @done
            ldx         #R_BYTE
@done:
            stx         ends_r
            rts
