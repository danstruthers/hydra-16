; ****************************************************************************
; run.inc - the interpreter (the first bank): the compiled code's ops, each a byte and its operands, run from the code
; region by ip (the code's bank at $8000, cbank), on the value stack (vsp: 5-byte values, in the task's RAM) and the
; frame of the procedure running (frp: its parameters, its frame's mark, its locals: slots 0, 1 ... from frp).  An op
; never crosses a bank's end: the compiler puts BNK there, and the code goes on at the next bank's start.
;   A slot operand (v16) is a frame's slot below 256 (a by-reference parameter's VT_REF followed to its slot), else a
; global's address in the RAM.  A code address (a16) is a logical bank's 3 bits and 13.


; ip on past n bytes, then the next op (nx3's, inline)
.macro NEXT_N n
            clc
            lda         ip
            adc         #n
            sta         ip
            bcc         :+
            inc         ip + 1
:
            lda         (ip)
            asl         a
            tax
            jmp         (op_tab,x)
.endmacro

; p (a zero page pointer) = the slot of the v16 at ip + n (its low byte): a global's place, or a frame's slot (its own,
; followed if it holds a reference).  Keeps nothing
.macro SLOT p, n
.local frame, have
            ldy         #(n) + 1
            lda         (ip),y
            beq         frame
            sta         p + 1
            dey
            lda         (ip),y
            sta         p
            bra         have
frame:
            dey
            lda         (ip),y
            tax
            clc
            lda         frp
            adc         mul5_lo,x
            sta         p
            lda         frp + 1
            adc         mul5_hi,x
            sta         p + 1
            lda         (p)
            cmp         #VT_REF
            bne         have
            ldy         #1
            lda         (p),y
            tax
            iny
            lda         (p),y
            sta         p + 1
            stx         p
have:
.endmacro

; p = the value in the code at ip + n (a constant's, 5 bytes as a slot's)
.macro CONST_AT p, n
            clc
            lda         ip
            adc         #n
            sta         p
            lda         ip + 1
            adc         #0
            sta         p + 1
.endmacro

; The value at (from) copied to (to)
.macro COPY5 to, from
.repeat 4, I
            ldy         #4 - I
            lda         (from),y
            sta         (to),y
.endrep
            lda         (from)
            sta         (to)
.endmacro

; vsp on past a value (vsp_up, inline)
.macro VSP_UP
            clc
            lda         vsp
            adc         #VAL_SIZE
            sta         vsp
            bcc         :+
            inc         vsp + 1
:
.endmacro

; ip = the a16 at ip + n (its low byte), Ctrl-C or an event looked for there, then the next op: within the code's bank
; here, else ip_a16's
.macro JUMP_AT n
.local far, there
            ldy         #(n) + 1
            lda         (ip),y
            eor         ipl5
            cmp         #$20
            bcs         far
            ora         #WIN
            tax
            dey
            lda         (ip),y
            sta         ip
            stx         ip + 1
            bit         look
            bmi         there
            jmp         next
far:
            ldy         #n
            jmp         jump_y
there:
            jmp         ev_here
.endmacro


.bss
fr_sign:    .res        1                                   ; (FOR's: the step's sign, the variable's slot)
fr_v:       .res        2
ar_n:       .res        1                                   ; (The arrays': indices, the slot, the element's index and
ar_slot:    .res        2                                   ;   offset, the values an element has, a dimension's lowest
ar_idx:     .res        2                                   ;   and count, the value stored)
ar_off:     .res        2
ar_esize:   .res        1
ar_lo:      .res        2
ar_cnt:     .res        2
ar_val:     .res        2
ar_k:       .res        1                                   ; (AGETF's, APUTF's field)
rf_ret:     .res        2                                   ; (RET's: the return)
sw_v:       .res        2 * VAL_SIZE                        ; (SWAP's: the two values)
sw_dir:     .res        1
id_d:       .res        4                                   ; (idiv32's: the divisor's magnitude, the dividend's sign,
id_sa:      .res        1                                   ;   the quotient's, its bits to go)
id_sq:      .res        1
id_n:       .res        1
mq_s:       .res        1                                   ; (imul32's: the product's sign,
m3a:        .res        4                                   ;   the magnitudes, their bytes, the product (5
m3b:        .res        4                                   ;   bytes), a row's byte of x, a carry, a column's
m3p:        .res        5                                   ;   product's bytes)
m3la:       .res        1
m3lb:       .res        1
m3i:        .res        1
m3j:        .res        1
m3ai:       .res        1
m3c:        .res        1
m3l:        .res        1
m3h:        .res        1
fx_m:       .res        12                                  ; (The decimals': x's digits, y's, the result's (4 bytes
fx_q:       .res        4                                   ;   each, signed), a quotient, a temporary, their places,
fx_t:       .res        4                                   ;   the result's, the op, a count, a sign)
fx_pa:      .res        1
fx_pb:      .res        1
fx_pr:      .res        1
fx_op:      .res        1
fx_k:       .res        1
fx_s:       .res        1
fx_r        = fx_m + 8

.enum
OP_END                                                      ; The end (the program's, a line's at the prompt)
OP_BNK                                                      ; On at the next bank's start
OP_JMP                                                      ; a16
OP_JMPB                                                     ; (As JMP: not made any more)
OP_JF                                                       ; a16: a value taken; to a16 if it's 0
OP_JT                                                       ; a16: if it isn't
OP_GOSUB                                                    ; a16
OP_RETURN
OP_RETL                                                     ; a16 (RETURN label)
OP_ONGO                                                     ; n, a16 * n: a value taken, to its a16 (1 to n)
OP_ONSUB
OP_STOP
OP_CALL                                                     ; p (a procedure's number): its arguments on the stack
OP_RET                                                      ; A SUB's end: its frame dropped, its arguments left
OP_RETF                                                     ; A FUNCTION's end: its value put after its arguments
OP_POPN                                                     ; n: n values dropped
OP_SLIDE                                                    ; n: the top value down over the n below it
OP_WBK                                                      ; d, l: the value d below the top put at the place
                                                            ;   (VT_LOC) l below it
OP_FORT                                                     ; v16 l16 s16 a16: FOR's first test (to a16 if done)
OP_FORN                                                     ; v16 l16 s16 a16: NEXT (v + s, to a16 if not done)
OP_PUSHI8                                                   ; b: an integer -128 to 127
OP_PUSHI32                                                  ; b4
OP_PUSHN                                                    ; n16, bytes: a number in the stored format, in the code
OP_PUSHS                                                    ; n16, bytes: a string in the code
OP_PUSHE                                                    ; ""
OP_PUSHNH                                                   ; As PUSHN and PUSHS, the value a copy in the heap (the
OP_PUSHSH                                                   ;   prompt's line: its code goes)
OP_LDV                                                      ; v16: a slot's value pushed
OP_STV                                                      ; v16: a value taken, put in a slot
OP_REFV                                                     ; v16: the slot's reference pushed (VT_REF)
OP_DUP
OP_DROP
OP_AGET                                                     ; n: n indices and an array's VT_REF taken, its element
OP_APUT                                                     ; n: a value, n indices and the VT_REF: stored
OP_AREF                                                     ; n: an element's place (VT_LOC)
OP_LDLOC                                                    ; The value at the place on top, pushed after it
OP_FGET                                                     ; k: a record's VT_REF taken, its field k pushed
OP_FPUT                                                     ; k: a value and the VT_REF: stored
OP_AGETF                                                    ; n, k: an element's field
OP_APUTF                                                    ; n, k
OP_FREF                                                     ; k: a record's VT_REF (or an element's place) taken, its
                                                            ;   field k's place (VT_LOC) pushed
OP_ADD                                                      ; The numbers' operators: two values taken, one given
OP_SUB
OP_MUL
OP_DIV
OP_IDIV
OP_MOD
OP_POW
OP_NEG                                                      ; (One)
OP_EQ                                                       ; Comparisons: -1 or 0
OP_NE
OP_LT
OP_GT
OP_LE
OP_GE
OP_SEQ                                                      ; The strings'
OP_SNE
OP_SLT
OP_SGT
OP_SLE
OP_SGE
OP_NOT                                                      ; The bits'
OP_AND
OP_OR
OP_XOR
OP_EQV
OP_IMP
OP_CAT                                                      ; Two strings joined
OP_FIXLEN                                                   ; n16: a string padded or cut to n
OP_FN                                                       ; f: a function, its arguments on the stack
OP_ST                                                       ; s: a statement's routine
OP_SWAP                                                     ; The values at two places (VT_REF, VT_LOC) exchanged
OP_ONERR                                                    ; a16: ON ERROR GOTO's handler ($FFFF: none)
OP_RESUME                                                   ; n [a16]: 0 the statement again, 1 the next, 2 a16
OP_PUSHF                                                    ; t, b4: a VT_FIX (its type, its digits)
OP_LOOK                                                     ; SLEEP's end: an event looked for (events.inc)
OP_EVON                                                     ; k, a16: ON's event k's handler ($FFFF: none)
OP_EVST                                                     ; k, s: event k OFF, STOP, ON
OP_SIGNAL                                                   ; n: SIGNAL's name, and its data if n is 2
; The compiler's joined ops (comp.inc's emit_op): an operator b (BIN_*) with its right value, or both, in the op: a
; slot (V), or a constant (I: a value's 5 bytes, in the code)
OP_BSV                                                      ; b v16: the stack's top b v
OP_BSI                                                      ; b c5
OP_BVV                                                      ; b v16 w16: v b w
OP_BVI                                                      ; b v16 c5
OP_MVV                                                      ; v16 w16: v's value into w
OP_MVI                                                      ; c5 w16: the constant into w
OP_FORN1                                                    ; FORN's, for a step of 1
OP_AGETV                                                    ; a16 v16 n: AGET of the array a, v its one index (n = 1)
OP_COUNT
.endenum

.code

; The interpreter's start: the code at .A/.X (a code address) run, the value stack as it is, till END (C = 0) or
; STOP (C = 1).  An error that no handler takes doesn't come back here (err_entry)
run_code:
            jsr         ip_set
            tsx
            stx         run_s
            lda         #1
            sta         running
            jmp         next

; ip = the code address .A/.X (its bank selected)
ip_set:
            sta         ip
            txa
            and         #$E0
            sta         ipl5
            txa
            lsr         a
            lsr         a
            lsr         a
            lsr         a
            lsr         a
            sta         ipl
            txa
            and         #$1F
            ora         #WIN
            sta         ip + 1
            ldx         ipl
            lda         ltab,x
            sta         cbank
            sta         RAM_BANK
            rts

; ip_set while the code's bank is selected: within it, ip alone
ip_go:
            tay
            txa
            eor         ipl5
            cmp         #$20
            bcs         :+
            ora         #WIN
            sta         ip + 1
            sty         ip
            rts
:
            tya
            bra         ip_set

; .A/.X = ip's code address (as ip_set takes it)
ip_get:
            lda         ip + 1
            and         #$1F
            ora         ipl5
            tax
            lda         ip
            rts

; ---- The loop

; ip on past n bytes (the op's), then the next op
nx1:
            inc         ip
            bne         next
            inc         ip + 1
            bra         next
nx3:
            lda         #3
            bra         nxa
nx2:
            lda         #2
nxa:
            clc
            adc         ip
            sta         ip
            bcc         next
            inc         ip + 1
            bra         next
; Past the op's oplen bytes (an operator's: its form says)
next_l:
            clc
            lda         ip
            adc         oplen
            sta         ip
            bcc         next
            inc         ip + 1
next:
            lda         (ip)
            asl         a
            tax
            jmp         (op_tab,x)

op_tab:
            .word       op_end, op_bnk, op_jmp, op_jmpb, op_jf, op_jt, op_gosub, op_return, op_retl, op_ongo, op_onsub
            .word       op_stop, op_call, op_ret, op_retf, op_popn, op_slide, op_wbk, op_fort, op_forn
            .word       op_pushi8, op_pushi32, op_pushn, op_pushs, op_pushe, op_pushnh, op_pushsh
            .word       op_ldv, op_stv, op_refv, op_dup, op_drop
            .word       op_aget, op_aput, op_aref, op_ldloc, op_fget, op_fput, op_agetf, op_aputf, op_fref
            .word       op_add, op_sub, op_mul, op_div, op_idiv, op_mod, op_pow, op_neg
            .word       op_eq, op_ne, op_lt, op_gt, op_le, op_ge
            .word       op_seq, op_sne, op_slt, op_sgt, op_sle, op_sge
            .word       op_not, op_and, op_or, op_xor, op_eqv, op_imp
            .word       op_cat, op_fixlen, op_fn, op_st, op_swap, op_onerr, op_resume, op_pushf
            .word       op_look, op_evon, op_evst, op_signal
            .word       op_bsv, op_bsi, op_bvv, op_bvi, op_mvv, op_mvi, op_forn1, op_agetv
.assert     * - op_tab = OP_COUNT * 2, error, "op_tab and the ops' enum differ"

; ---- The end, STOP, the banks

op_end:
            clc
            bra         :+
op_stop:
            inc         ip                                  ; (Past it: CONT's place)
            bne         @past
            inc         ip + 1
@past:
            jsr         ip_get
            sta         cont_ip
            stx         cont_ip + 1
            sec                                             ; ("Break in" its place, the program's: STOP's own)
            sbc         #1
            sta         t0
            txa
            sbc         #0
            sta         t0 + 1
            MOVW        cont_vsp, vsp
            MOVW        cont_frp, frp
            lda         in_prog
            sta         cont_ok
            lda         #ER_BREAK
            sta         err_code
            stz         err_code + 1
            FARN        5, lt_find
            FARN        5, err_say
            sec
:
            stz         running
            ldx         run_s
            txs
            rts

op_bnk:
            inc         ipl
            ldx         ipl
            lda         ltab,x
            sta         cbank
            sta         RAM_BANK
            stz         ip
            lda         #WIN
            sta         ip + 1
            clc
            lda         ipl5
            adc         #$20
            sta         ipl5
            jmp         next

; ---- Jumps

; ip = the a16 after the op
jump:
            ldy         #1
            jsr         ip_a16
            bit         look                                ; (Ctrl-C, or an event: at the target, CONT's place)
            bmi         look_here
            jmp         next
look_here:
            jmp         ev_here

; ip = the a16 at ip + .Y (its low byte): within the code's bank (as ip is), ip alone; else ip_set's
ip_a16:
            iny
            lda         (ip),y
            tax
            dey
            lda         (ip),y
            jmp         ip_go

op_jmp:
op_jmpb:
            bra         jump

; Ctrl-C (looked for after a jump): the program stopped there, the next op CONT's
brk_here:
            lda         #$80
            trb         intr
            lda         #ER_BREAK
            ldx         #0
            jmp         err_entry

; A value taken: is it 0?  OUT: Z = 1 yes
pop_zero:
            sec                                             ; (pop_vt's, inline)
            lda         vsp
            sbc         #VAL_SIZE
            sta         vsp
            sta         vt
            lda         vsp + 1
            sbc         #0
            sta         vsp + 1
            sta         vt + 1
            lda         (vt)
            beq         :+
            cmp         #VT_FIX                             ; (A VT_FIX: its digits; not an integer: the numbers')
            bcc         @slow
:
            ldy         #1
            lda         (vt),y
            bne         @rts
            iny
            ora         (vt),y
            iny
            ora         (vt),y
            iny
            ora         (vt),y
@rts:
            rts
@slow:
            FARN        4, num_is_zero
            rts

op_jf:
            jsr         pop_zero
            bne         :+
            jmp         jump
:
            NEXT_N      3
op_jt:
            jsr         pop_zero
            beq         :+
            jmp         jump
:
            jmp         nx3

; ---- GOSUB, RETURN, ON

op_gosub:
            jsr         stack_room
            jsr         ip_get                              ; (Its return: past its a16)
            clc
            adc         #3
            bcc         :+
            inx
:
            sta         t0
            stx         t0 + 1
            ldy         #0
            lda         #VT_GOS
            sta         (vsp),y
            iny
            lda         t0
            sta         (vsp),y
            iny
            lda         t0 + 1
            sta         (vsp),y
            jsr         vsp_up
            jmp         jump

; The return GOSUB left, taken from the stack (Return without GOSUB if it isn't there): .A/.X.  An event's handler's: its
; end instead (ev_return)
pop_gos:
            jsr         pop_vt
            lda         (vt)
            cmp         #VT_GOS
            beq         :++
            cmp         #VT_EVT
            bne         :+
            pla
            pla
            jmp         ev_return
:
            jsr         vsp_up                              ; (Left as it was)
            lda         #ER_RETURN
            ldx         #0
            jmp         err_entry
:
            ldy         #2
            lda         (vt),y
            tax
            dey
            lda         (vt),y
            rts

op_return:
            jsr         pop_gos
            jsr         ip_set
            jmp         look_next

op_retl:
            jsr         pop_gos
            jmp         jump

; ON n GOTO / GOSUB: n taken; its a16 (1 to the count), else on past them
op_onsub:
            sec
            bra         :+
op_ongo:
            clc
:
            php
            jsr         pop_int16                           ; (t0: n)
            ldy         #1
            lda         (ip),y                              ; (The count)
            sta         t4
            plp
            php
            lda         t0 + 1
            bne         @past
            lda         t0
            beq         @past
            cmp         t4
            beq         :+
            bcs         @past
:
            asl         a                                   ; (Its a16: at 2 + 2(n - 1) = 2n)
            tay
            lda         (ip),y
            sta         t4 + 1
            iny
            lda         (ip),y
            sta         t4 + 2
            plp
            bcc         @go
            lda         t4                                  ; (GOSUB's return: past the list)
            asl         a
            sec
            adc         #1
            jsr         ip_plus
            jsr         stack_room
            jsr         ip_get
            sta         t0
            stx         t0 + 1
            ldy         #0
            lda         #VT_GOS
            sta         (vsp),y
            iny
            lda         t0
            sta         (vsp),y
            iny
            lda         t0 + 1
            sta         (vsp),y
            jsr         vsp_up
@go:
            lda         t4 + 1
            ldx         t4 + 2
            jsr         ip_set
            jmp         look_next
@past:
            plp
            lda         t4
            asl         a
            sec
            adc         #1
            jsr         ip_plus
            jmp         next

; ip += .A
ip_plus:
            clc
            adc         ip
            sta         ip
            bcc         :+
            inc         ip + 1
:
            rts

; ---- The value stack

; Room on the value stack for a frame's or a GOSUB's (a value and STACK_SPARE's more), else Out of stack space
stack_room:
            lda         vsp + 1
            cmp         stk_lim + 1
            bcc         :+
            bne         @out
            lda         vsp
            cmp         stk_lim
            bcs         @out
:
            rts
@out:
            lda         #ER_STACK
            ldx         #0
            jmp         err_entry

; ---- Pushes

; The value at (vu) pushed (5 bytes).  Keeps .X
push_vu:
            ldy         #4
:
            lda         (vu),y
            sta         (vsp),y
            dey
            bpl         :-
            jmp         vsp_up

op_pushi8:
            ldy         #1
            lda         (ip),y
            sta         (vsp),y
            asl         a                                   ; (Its sign, in the rest)
            lda         #0
            bcc         :+
            dec         a
:
            iny
            sta         (vsp),y
            iny
            sta         (vsp),y
            iny
            sta         (vsp),y
            lda         #VT_INT
            sta         (vsp)
            VSP_UP
            NEXT_N      2

op_pushi32:
.repeat 4, I
            ldy         #4 - I
            lda         (ip),y
            sta         (vsp),y
.endrep
            lda         #VT_INT
            sta         (vsp)
            VSP_UP
            NEXT_N      5

op_pushf:
            ldy         #5
:
            lda         (ip),y
            dey
            sta         (vsp),y
            bne         :-
            jsr         vsp_up
            lda         #6
            jsr         ip_plus
            jmp         next

; A value of tag .A whose far address is ip's + t0 (its length's two bytes, then its bytes): the code's own
push_code:
            sta         (vsp)
            ldy         #1
            lda         ip
            clc
            adc         t0
            sta         (vsp),y
            iny
            lda         ip + 1
            adc         #0
            sta         (vsp),y
            iny
            lda         ipl
            sta         (vsp),y
            jmp         vsp_up

op_pushn:
            lda         #VT_NUM
            bra         push_lenb
op_pushs:
            lda         #VT_STR
push_lenb:
            ldx         #1
            stx         t0
            jsr         push_code
            ldy         #1                                  ; (Past it: 3 + n16)
            lda         (ip),y
            clc
            adc         #3
            sta         t0
            iny
            lda         (ip),y
            adc         #0
            sta         t0 + 1
            lda         t0
            clc
            adc         ip
            sta         ip
            lda         t0 + 1
            adc         ip + 1
            sta         ip + 1
            jmp         next

op_pushe:
            lda         #VT_STR
            sta         (vsp)
            ldy         #3
            lda         #NOBANK
            sta         (vsp),y
            jsr         vsp_up
            jmp         nx1

op_pushnh:
            FARN        5, push_num_heap
            jmp         next
op_pushsh:
            FARN        5, push_str_heap
            jmp         next

; ---- Slots

op_ldv:
            SLOT        vt, 1
            COPY5       vsp, vt
            VSP_UP
            NEXT_N      3

op_stv:
            SLOT        vt, 1
            sec                                             ; (The value, taken off)
            lda         vsp
            sbc         #VAL_SIZE
            sta         vsp
            bcs         :+
            dec         vsp + 1
:
            COPY5       vt, vsp
            NEXT_N      3

; A slot's value, or a constant, into a slot
op_mvv:
            SLOT        vu, 1
            SLOT        vt, 3
            COPY5       vt, vu
            NEXT_N      5
op_mvi:
            CONST_AT    vu, 1
            SLOT        vt, 6
            COPY5       vt, vu
            NEXT_N      8

op_refv:
            SLOT        vt, 1
            jsr         push_ref
            NEXT_N      3

; A reference to the slot vt pushed
push_ref:
            ldy         #1
            lda         vt
            sta         (vsp),y
            iny
            lda         vt + 1
            sta         (vsp),y
            lda         #VT_REF
            sta         (vsp)
            VSP_UP
            rts

op_dup:
            jsr         top_vt
            ldy         #4
:
            lda         (vt),y
            sta         (vsp),y
            dey
            bpl         :-
            jsr         vsp_up
            jmp         nx1

op_drop:
            jsr         pop_vt
            jmp         nx1

op_popn:
            ldy         #1
            lda         (ip),y
            tax
            lda         vsp
            sec
            sbc         mul5_lo,x
            sta         vsp
            lda         vsp + 1
            sbc         mul5_hi,x
            sta         vsp + 1
            jmp         nx2

; SLIDE n: the top value put n below it, those between dropped
op_slide:
            jsr         pop_vu
            ldy         #1
            lda         (ip),y
            tax
            lda         vsp
            sec
            sbc         mul5_lo,x
            sta         vsp
            sta         vt
            lda         vsp + 1
            sbc         mul5_hi,x
            sta         vsp + 1
            sta         vt + 1
            ldy         #4
:
            lda         (vu),y
            sta         (vt),y
            dey
            bpl         :-
            jsr         vsp_up
            jmp         nx2

; ---- Numbers: integers here, the rest the numbers' (num.inc, the fourth bank)

; The numbers' way for the op at ip: its two values (or one) worked by the numbers library, the result in their place
num_slow:
            lda         (ip)
            FARN        4, num_op
            jmp         nx1

; The operators of two values.  Each comes in five forms: its own op (both on the stack), and the joined ones (BSV,
; BSI: the right one a slot's or a constant; BVV, BVI: the left one a slot's too).  Each form gives vt and vu, the
; values' places (vt's on the stack or a slot, vu's anywhere), vsp with those on the stack taken off (they're still
; there), and oplen, the op's bytes.  Then the operator's own code (b_*), one for all of them; its result goes to
; res_int, res_fix, or is_true and is_false, which go on to the next op (or do it: an STV, a JF or JT)
bin_tab:
BIN_ADD         = * - bin_tab
            .word       b_add
BIN_SUB         = * - bin_tab
            .word       b_sub
BIN_MUL         = * - bin_tab
            .word       b_mul
BIN_IDIV        = * - bin_tab
            .word       b_idiv
BIN_MOD         = * - bin_tab
            .word       b_mod
BIN_AND         = * - bin_tab
            .word       b_and
BIN_OR          = * - bin_tab
            .word       b_or
BIN_XOR         = * - bin_tab
            .word       b_xor
BIN_EQ          = * - bin_tab
            .word       b_eq
BIN_NE          = * - bin_tab
            .word       b_ne
BIN_LT          = * - bin_tab
            .word       b_lt
BIN_GT          = * - bin_tab
            .word       b_gt
BIN_LE          = * - bin_tab
            .word       b_le
BIN_GE          = * - bin_tab
            .word       b_ge

op_bvv:
            SLOT        vt, 2
            SLOT        vu, 4
            lda         #6
            jmp         bin_go
op_bvi:
            SLOT        vt, 2
            CONST_AT    vu, 4
            lda         #9
            bra         bin_go
op_bsv:
            SLOT        vu, 2
            ldx         #4
            bra         bin_top
op_bsi:
            CONST_AT    vu, 2
            ldx         #7
bin_top:
            sec
            lda         vsp
            sbc         #VAL_SIZE
            sta         vsp
            sta         vt
            bcs         :+
            dec         vsp + 1
:
            lda         vsp + 1
            sta         vt + 1
            txa
bin_go:
            sta         oplen
            ldy         #1
            lda         (ip),y
            tax
            jmp         (bin_tab,x)

; Both on the stack
ss_vals:
            lda         #1
            sta         oplen
            sec
            lda         vsp
            sbc         #VAL_SIZE
            sta         vu
            lda         vsp + 1
            sbc         #0
            sta         vu + 1
            tax
            sec
            lda         vu
            sbc         #VAL_SIZE
            sta         vt
            sta         vsp
            bcs         :+
            dex
:
            stx         vt + 1
            stx         vsp + 1
            rts

op_add:
            jsr         ss_vals
            jmp         b_add
op_sub:
            jsr         ss_vals
            jmp         b_sub
op_mul:
            jsr         ss_vals
            jmp         b_mul
op_idiv:
            jsr         ss_vals
            jmp         b_idiv
op_mod:
            jsr         ss_vals
            jmp         b_mod
op_and:
            jsr         ss_vals
            jmp         b_and
op_or:
            jsr         ss_vals
            jmp         b_or
op_xor:
            jsr         ss_vals
            jmp         b_xor
op_eq:
            jsr         ss_vals
            jmp         b_eq
op_ne:
            jsr         ss_vals
            jmp         b_ne
op_lt:
            jsr         ss_vals
            jmp         b_lt
op_gt:
            jsr         ss_vals
            jmp         b_gt
op_le:
            jsr         ss_vals
            jmp         b_le
op_ge:
            jsr         ss_vals
            jmp         b_ge

op_pow:
            jmp         num_slow

; DIV of two integers: a whole quotient here (as the numbers library gives it: an integer); else, when FIX or INT
; follows at once (FIX(a / b), INT(a / b)), the quotient toward 0 or below here and that FN passed by; else (a
; fraction kept, a divisor of 0, -2^31 / -1, a value not an integer) the numbers'
op_div:
            jsr         ss_vals
            lda         (vt)
            ora         (vu)
            bne         @lib
            jsr         idiv32
            bcs         @lib
            lda         t4                                  ; (No remainder: the quotient)
            ora         t4 + 1
            ora         t4 + 2
            ora         t4 + 3
            beq         @int
            ldy         #1                                  ; (FN FIX or FN INT next?)
            lda         (ip),y
            cmp         #OP_FN
            bne         @lib
            iny
            lda         (ip),y
            cmp         #F_FIX
            beq         @whole
            cmp         #F_INT
            bne         @lib
            bit         id_sq                               ; (INT: below 0, a remainder: 1 less)
            bpl         @whole
            lda         t0
            bne         :+
            lda         t0 + 1
            bne         @dec1
            lda         t0 + 2
            bne         @dec2
            dec         t0 + 3
@dec2:
            dec         t0 + 2
@dec1:
            dec         t0 + 1
:
            dec         t0
@whole:
            lda         #3                                  ; (On past DIV and its FN)
            sta         oplen
@int:
            jmp         res_int
@lib:
            lda         #OP_DIV
            jmp         b_lib

b_add:
            lda         (vt)
            ora         (vu)
            bne         @fix
            clc
            ldy         #1
            lda         (vt),y
            adc         (vu),y
            sta         t0
            iny
            lda         (vt),y
            adc         (vu),y
            sta         t0 + 1
            iny
            lda         (vt),y
            adc         (vu),y
            sta         t0 + 2
            iny
            lda         (vt),y
            adc         (vu),y
            sta         t0 + 3
            bvc         res_int
@lib:
            lda         #OP_ADD
            jmp         b_lib
@fix:
            lda         #0
            jsr         fx_addsub
            bcs         @lib
            ; (fall through)

; ---- An operator's result, and on

; fx_r (of fx_pr places): a VT_FIX
res_fix:
            ldx         #3
:
            lda         fx_r,x
            sta         t0,x
            dex
            bpl         :-
            lda         fx_pr
            ora         #VT_FIX
            bra         res_tag

; t0, an integer.  An STV after the op is done here: the value straight into its slot
res_int:
            lda         #VT_INT
res_tag:
            sta         res_t
            clc
            lda         ip
            adc         oplen
            sta         ip
            bcc         :+
            inc         ip + 1
:
            lda         (ip)
            cmp         #OP_STV
            beq         @store
            ldy         #4
            lda         t0 + 3
            sta         (vsp),y
            dey
            lda         t0 + 2
            sta         (vsp),y
            dey
            lda         t0 + 1
            sta         (vsp),y
            dey
            lda         t0
            sta         (vsp),y
            lda         res_t
            sta         (vsp)
            VSP_UP
            jmp         next
@store:
            SLOT        vt, 1
            ldy         #4
            lda         t0 + 3
            sta         (vt),y
            dey
            lda         t0 + 2
            sta         (vt),y
            dey
            lda         t0 + 1
            sta         (vt),y
            dey
            lda         t0
            sta         (vt),y
            lda         res_t
            sta         (vt)
            NEXT_N      3

; A comparison's: true (-1) or false (0).  A JF or a JT after the op is done here, no value pushed
is_true:
            clc
            lda         ip
            adc         oplen
            sta         ip
            bcc         :+
            inc         ip + 1
:
            lda         (ip)
            cmp         #OP_JF
            beq         res_past
            cmp         #OP_JT
            beq         res_jump
            lda         #$FF
            bra         res_bool
is_false:
            clc
            lda         ip
            adc         oplen
            sta         ip
            bcc         :+
            inc         ip + 1
:
            lda         (ip)
            cmp         #OP_JF
            beq         res_jump
            cmp         #OP_JT
            beq         res_past
            lda         #0
res_bool:
            ldy         #4
            sta         (vsp),y
            dey
            sta         (vsp),y
            dey
            sta         (vsp),y
            dey
            sta         (vsp),y
            lda         #VT_INT
            sta         (vsp)
            VSP_UP
            jmp         next
res_past:
            NEXT_N      3
res_jump:
            jmp         jump

; ---- The operators' slow ways: the values put on the stack, as the op's own form has them

; The value at (vt), then (vu), on the stack (either may be there already, in its place); vt, vu their places
bin_push:
            lda         vt
            cmp         vsp
            bne         @vt
            lda         vt + 1
            cmp         vsp + 1
            beq         :+
@vt:
            COPY5       vsp, vt
:
            VSP_UP
            lda         vu
            cmp         vsp
            bne         @vu
            lda         vu + 1
            cmp         vsp + 1
            beq         :+
@vu:
            COPY5       vsp, vu
:
            VSP_UP
            jmp         two_vals

; The numbers' way for the operator .A (its op): the library's result the stack's top
b_lib:
            sta         res_t
            jsr         bin_push
            lda         res_t
            FARN        4, num_op
            jmp         next_l

; The order of the two values, not both integers (t4: $FF, 0, 1), then the comparison's test (.X, BIN_* - BIN_EQ)
b_order:
            stx         res_t
            jsr         fx_cmp                              ; (VT_FIX's here)
            bcc         b_test
            jsr         bin_push
            FARN        4, num_cmp2
            sec                                             ; (The two taken off)
            lda         vsp
            sbc         #2 * VAL_SIZE
            sta         vsp
            bcs         b_test
            dec         vsp + 1
b_test:
            ldx         res_t
            jmp         (test_tab,x)
test_tab:
            .word       t_eq, t_ne, t_lt, t_gt, t_le, t_ge
t_eq:
            lda         t4
            bne         t_no
t_yes:
            jmp         is_true
t_ne:
            lda         t4
            bne         t_yes
t_no:
            jmp         is_false
t_lt:
            lda         t4
            bmi         t_yes
            bra         t_no
t_ge:
            lda         t4
            bpl         t_yes
            bra         t_no
t_gt:
            lda         t4
            cmp         #1
            beq         t_yes
            bra         t_no
t_le:
            lda         t4
            cmp         #1
            bne         t_yes
            bra         t_no

; The strings' comparisons (heap.inc: t4 the order), then as the numbers'
.macro STR_CMP n
            ldx         #n
            bra         str_cmp
.endmacro
op_seq:
            STR_CMP     0
op_sne:
            STR_CMP     2
op_slt:
            STR_CMP     4
op_sgt:
            STR_CMP     6
op_sle:
            STR_CMP     8
op_sge:
            ldx         #10
str_cmp:
            stx         res_t
            jsr         two_vals
            FARN        5, str_order
            jsr         ss_vals                             ; (The two taken off)
            bra         b_test

; ---- The operators

b_sub:
            lda         (vt)
            ora         (vu)
            bne         @fix
            sec
            ldy         #1
            lda         (vt),y
            sbc         (vu),y
            sta         t0
            iny
            lda         (vt),y
            sbc         (vu),y
            sta         t0 + 1
            iny
            lda         (vt),y
            sbc         (vu),y
            sta         t0 + 2
            iny
            lda         (vt),y
            sbc         (vu),y
            sta         t0 + 3
            bvs         @lib
            jmp         res_int
@lib:
            lda         #OP_SUB
            jmp         b_lib
@fix:
            lda         #1
            jsr         fx_addsub
            bcs         @lib
            jmp         res_fix

; MUL: two integers whose product fits 32 bits (signed), here (each of 16 bits past its sign, and the product within
; 31: umul16's; else imul32's); else the numbers'
b_mul:
            lda         (vt)
            ora         (vu)
            bne         @fix
            ldy         #3
            lda         (vt),y
            ora         (vu),y
            iny
            ora         (vt),y
            ora         (vu),y
            bne         @signed
            ldy         #1
            lda         (vt),y
            sta         t4
            lda         (vu),y
            sta         t4 + 2
            iny
            lda         (vt),y
            sta         t4 + 1
            lda         (vu),y
            sta         t4 + 3
            jsr         umul16
            lda         t0 + 3
            bmi         @wide
            jmp         res_int
@wide:
            jsr         imul32
            bcs         @lib
            jmp         res_int
@lib:
            lda         #OP_MUL
            jmp         b_lib
@fix:
            jsr         fx_mul
            bcs         @lib
            jmp         res_fix
@signed:
            ldy         #4                                  ; (Their magnitudes, and the product's sign)
            lda         (vt),y
            eor         (vu),y
            sta         id_sq
            jsr         mag16
            bne         @wide
            lda         t0
            sta         t4
            lda         t0 + 1
            sta         t4 + 1
            MOVW        id_d, vt
            MOVW        vt, vu
            ldy         #4
            jsr         mag16
            php
            MOVW        vt, id_d
            plp
            bne         @wide
            lda         t0
            sta         t4 + 2
            lda         t0 + 1
            sta         t4 + 3
            jsr         umul16
            lda         t0 + 3
            bmi         @wide
            lda         id_sq
            bpl         @pos
            sec
            ldx         #0
            ldy         #4
:
            lda         #0
            sbc         t0,x
            sta         t0,x
            inx
            dey
            bne         :-
@pos:
            jmp         res_int

; t0/t0+1 = the magnitude of the integer at (vt) (.Y = 4): Z = 1; Z = 0 if it's past 16 bits
mag16:
            lda         (vt),y
            bmi         @neg
            dey
            ora         (vt),y
            pha
            dey
            lda         (vt),y
            sta         t0 + 1
            dey
            lda         (vt),y
            sta         t0
            pla
            rts
@neg:
            sec
            ldy         #1
            lda         #0
            sbc         (vt),y
            sta         t0
            iny
            lda         #0
            sbc         (vt),y
            sta         t0 + 1
            iny
            lda         #0
            sbc         (vt),y
            sta         t0 + 2
            iny
            lda         #0
            sbc         (vt),y
            ora         t0 + 2
            rts

; t0 (32 bits) = t4/t4+1 * t4+2/t4+3, unsigned
umul16:
            lda         t4
            ldx         t4 + 2
            jsr         umul8
            stx         t0
            sta         t0 + 1
            lda         t4 + 1
            ora         t4 + 3
            bne         :+
            stz         t0 + 2
            stz         t0 + 3
            rts
:
            lda         t4 + 1
            ldx         t4 + 3
            jsr         umul8
            stx         t0 + 2
            sta         t0 + 3
            lda         t4 + 1
            beq         :+
            ldx         t4 + 2
            jsr         umul8
            jsr         @add
:
            lda         t4 + 3
            beq         @rts
            ldx         t4
            jsr         umul8
@add:
            tay
            txa
            clc
            adc         t0 + 1
            sta         t0 + 1
            tya
            adc         t0 + 2
            sta         t0 + 2
            bcc         @rts
            inc         t0 + 3
@rts:
            rts

; t0 = (vt) * (vu), two integers (b_mul has their 16-bit case), if the product fits 32 bits (signed): C = 0; else C = 1.
; Their magnitudes' bytes but their top 0s (5 of them at most in all: else it can't fit), a row of y's bytes for
; each of x's by quarter squares (umul8), added in at its place
imul32:
            ldy         #4
:
            lda         (vt),y
            sta         m3a - 1,y
            lda         (vu),y
            sta         m3b - 1,y
            dey
            bne         :-
            lda         m3a + 3
            eor         m3b + 3
            sta         mq_s
            ldx         #m3a - m3a
            jsr         @mag
            ldx         #m3b - m3a
            jsr         @mag
            ldx         #3                                  ; (Their bytes: m3la, m3lb)
:
            lda         m3a,x
            bne         :+
            dex
            bpl         :-
:
            inx
            stx         m3la
            ldx         #3
:
            lda         m3b,x
            bne         :+
            dex
            bpl         :-
:
            inx
            stx         m3lb
            txa
            clc
            adc         m3la
            cmp         #6
            bcc         :+
            jmp         @no
:
            ldx         #4
:
            stz         m3p,x
            dex
            bpl         :-
            stz         m3i
            lda         m3lb                                ; (y 0: 0)
            beq         @made
@row:
            ldx         m3i
            cpx         m3la
            beq         @made
            lda         m3a,x
            beq         @next
            sta         m3ai
            stz         m3c
            stz         m3j
@col:
            ldy         m3j
            lda         m3b,y
            tax
            lda         m3ai
            jsr         umul8                               ; (.X its low byte, .A its high)
            sta         m3h
            txa
            clc
            adc         m3c
            bcc         :+
            inc         m3h
:
            sta         m3l
            lda         m3i
            clc
            adc         m3j
            tax
            lda         m3l
            clc
            adc         m3p,x
            sta         m3p,x
            bcc         :+
            inc         m3h
:
            lda         m3h
            sta         m3c
            inc         m3j
            lda         m3j
            cmp         m3lb
            bne         @col
            inx
            lda         m3c
            sta         m3p,x
@next:
            inc         m3i
            bra         @row
@made:
            lda         m3p + 4                             ; (Past 31 bits: only -2^31 fits)
            bne         @no
            lda         m3p + 3
            bpl         @fits
            cmp         #$80
            bne         @no
            lda         m3p
            ora         m3p + 1
            ora         m3p + 2
            bne         @no
            bit         mq_s
            bpl         @no
@fits:
            ldx         #3
:
            lda         m3p,x
            sta         t0,x
            dex
            bpl         :-
            bit         mq_s
            bpl         @done
            sec
.repeat 4, I
            lda         #0
            sbc         t0 + I
            sta         t0 + I
.endrep
@done:
            clc
            rts
@no:
            sec
            rts
@mag:                                                       ; (m3a + .X made its magnitude)
            lda         m3a + 3,x
            bpl         @pos
            sec
.repeat 4, I
            lda         #0
            sbc         m3a + I,x
            sta         m3a + I,x
.endrep
@pos:
            rts

; .A/.X (high, low) = .A * .X, unsigned: the quarter of (a + b)^2 less the quarter of (a - b)^2
umul8:
            sta         ma
            stx         mb
            sec
            sbc         mb
            bcs         :+
            eor         #$FF
            inc         a
:
            tay                                             ; (|a - b|)
            lda         ma
            clc
            adc         mb
            tax
            bcs         @big
            sec
            lda         sq_lo,x
            sbc         sq_lo,y
            sta         ma
            lda         sq_hi,x
            sbc         sq_hi,y
            ldx         ma
            rts
@big:
            lda         sq_lo + 256,x                       ; (C = 1)
            sbc         sq_lo,y
            sta         ma
            lda         sq_hi + 256,x
            sbc         sq_hi,y
            ldx         ma
            rts
sq_lo:
.repeat 511, I
            .byte       <((I * I) / 4)
.endrep
sq_hi:
.repeat 511, I
            .byte       >((I * I) / 4)
.endrep

; \ and MOD of two integers here (32 bits: the quotient toward 0, the remainder the dividend's sign); 0 for a
; divisor, or -2^31 \ -1 (2^31: past 32 bits), the numbers' way
b_idiv:
            lda         (vt)
            ora         (vu)
            bne         @lib
            jsr         idiv32
            bcs         @lib
            jmp         res_int
@lib:
            lda         #OP_IDIV
            jmp         b_lib
b_mod:
            lda         (vt)
            ora         (vu)
            bne         @lib
            jsr         idiv32
            bcs         @lib
            ldx         #3
:
            lda         t4,x
            sta         t0,x
            dex
            bpl         :-
            jmp         res_int
@lib:
            lda         #OP_MOD
            jmp         b_lib

; t0 = (vt) \ (vu), t4 = (vt) MOD (vu), two integers of 32 bits: C = 0; C = 1 if not here (a divisor of 0, a
; quotient of 2^31)
idiv32:
            ldy         #4                                  ; (The signs: the remainder's the dividend's, the
            lda         (vt),y                              ;   quotient's the two's)
            sta         id_sa
            eor         (vu),y
            sta         id_sq
            lda         (vu),y                              ; (The divisor's magnitude: id_d)
            bmi         @dneg
            ldy         #1
            ldx         #0
:
            lda         (vu),y
            sta         id_d,x
            iny
            inx
            cpx         #4
            bne         :-
            bra         @dmag
@dneg:
            ldy         #1
            ldx         #0
            sec
:
            lda         #0
            sbc         (vu),y
            sta         id_d,x
            iny
            inx
            tya                                             ; (Not cpx: the borrow kept)
            eor         #5
            bne         :-
@dmag:
            lda         id_d
            ora         id_d + 1
            ora         id_d + 2
            ora         id_d + 3
            bne         :+
            sec                                             ; (0: the numbers' way, its error)
            rts
:
            lda         id_sa                               ; (The dividend's magnitude: t0)
            bmi         @aneg
            ldy         #4
:
            lda         (vt),y
            sta         t0 - 1,y
            dey
            bne         :-
            bra         @amag
@aneg:
            ldy         #1
            ldx         #0
            sec
:
            lda         #0
            sbc         (vt),y
            sta         t0,x
            iny
            inx
            tya                                             ; (Not cpx: the borrow kept)
            eor         #5
            bne         :-
@amag:
            lda         id_d + 1                            ; (A divisor below 256: a byte at a time, the
            ora         id_d + 2                            ;   remainder in .A)
            ora         id_d + 3
            beq         :+
            jmp         @wide
:
            lda         id_d                                ; (2: a shift)
            cmp         #2
            bne         :+
            stz         t4
            lsr         t0 + 3
            ror         t0 + 2
            ror         t0 + 1
            ror         t0
            rol         t4
            lda         t4
            jmp         @rest
:
            lda         id_d                                ; (Below 128: each byte's 8 steps unrolled, the quotient's
            bmi         @byte0                              ;   bits rolled in as the dividend's go out; the divisor
            sta         t4                                  ;   in t4)
            lda         #0
            ldx         #3
@fbyte:
            ldy         t0,x                                ; (A 0 with no remainder: a 0)
            bne         :+
            cmp         #0
            beq         @fnext
:
            asl         t0,x
.repeat 8
            rol         a
            cmp         t4
            bcc         :+
            sbc         t4
:
            rol         t0,x
.endrep
@fnext:
            dex
            bpl         @fbyte
            jmp         @rest
@byte0:
            lda         #0
            ldx         #3
@byte:
            ldy         t0,x                                ; (A 0 with no remainder: a 0)
            bne         :+
            cmp         #0
            beq         @nextb
:
            ldy         #8
@bit:
            asl         t0,x
            rol         a
            bcs         @take
            cmp         id_d
            bcc         @keep
@take:
            sbc         id_d
            inc         t0,x
@keep:
            dey
            bne         @bit
@nextb:
            dex
            bpl         @byte
@rest:
            sta         t4
            stz         t4 + 1
            stz         t4 + 2
            stz         t4 + 3
            jmp         @signs
@wide:
            stz         t4                                  ; (Wider: a bit at a time, 32 of them)
            stz         t4 + 1
            stz         t4 + 2
            stz         t4 + 3
            lda         #32
            sta         id_n
@skip:                                                      ; (The dividend's top bytes of 0: 8 steps each, a shift)
            lda         t0 + 3
            bne         @wgo
            lda         id_n
            cmp         #9
            bcc         @wgo
            sbc         #8
            sta         id_n
            lda         t0 + 2
            sta         t0 + 3
            lda         t0 + 1
            sta         t0 + 2
            lda         t0
            sta         t0 + 1
            stz         t0
            bra         @skip
@wgo:
            lda         id_d + 2                            ; (A divisor of 16 bits: the remainder's 16 (and the carry
            ora         id_d + 3                            ;   past them), the quotient's bits rolled in as the
            bne         @wbit                               ;   dividend's go out)
            asl         t0
            rol         t0 + 1
            rol         t0 + 2
            rol         t0 + 3
@n16:
            rol         t4
            rol         t4 + 1
            bcs         @n16s                               ; (17 bits: past the divisor)
            lda         t4
            cmp         id_d
            lda         t4 + 1
            sbc         id_d + 1
            bcc         @n16q                               ; (Below it: a 0)
@n16s:
            lda         t4
            sbc         id_d
            sta         t4
            lda         t4 + 1
            sbc         id_d + 1
            sta         t4 + 1
            sec                                             ; (A 1)
@n16q:
            rol         t0
            rol         t0 + 1
            rol         t0 + 2
            rol         t0 + 3
            dec         id_n
            bne         @n16
            jmp         @signs
@wbit:
            asl         t0
            rol         t0 + 1
            rol         t0 + 2
            rol         t0 + 3
            rol         t4
            rol         t4 + 1
            rol         t4 + 2
            rol         t4 + 3
            sec
            lda         t4
            sbc         id_d
            pha
            lda         t4 + 1
            sbc         id_d + 1
            pha
            lda         t4 + 2
            sbc         id_d + 2
            tax
            lda         t4 + 3
            sbc         id_d + 3
            bcc         @wno
            sta         t4 + 3
            stx         t4 + 2
            pla
            sta         t4 + 1
            pla
            sta         t4
            inc         t0
            bra         @wnext
@wno:
            pla
            pla
@wnext:
            dec         id_n
            bne         @wbit
@signs:
            lda         id_sq                               ; (The quotient's sign; 2^31 positive, past 32 bits)
            bmi         @qneg
            lda         t0 + 3
            bpl         @rem
            sec
            rts
@qneg:
            sec
            ldx         #0
            ldy         #4
:
            lda         #0
            sbc         t0,x
            sta         t0,x
            inx
            dey
            bne         :-
@rem:
            lda         id_sa                               ; (The remainder's)
            bpl         @done
            sec
            ldx         #0
            ldy         #4
:
            lda         #0
            sbc         t4,x
            sta         t4,x
            inx
            dey
            bne         :-
@done:
            clc
            rts

op_neg:
            jsr         top_vt
            lda         (vt)
            bne         @slow
            sec
            ldy         #1
            lda         #0
            sbc         (vt),y
            sta         t0
            iny
            lda         #0
            sbc         (vt),y
            sta         t0 + 1
            iny
            lda         #0
            sbc         (vt),y
            sta         t0 + 2
            iny
            lda         #0
            sbc         (vt),y
            bvs         @slow
            sta         (vt),y
            dey
            lda         t0 + 2
            sta         (vt),y
            dey
            lda         t0 + 1
            sta         (vt),y
            dey
            lda         t0
            sta         (vt),y
            jmp         nx1
@slow:
            jmp         num_slow

; Comparisons: two integers here; else fx_cmp's or the numbers' order (b_order), n its test
.macro CMP_LT p, q, n, below, not_below
.local slow
            lda         (vt)
            ora         (vu)
            bne         slow
            ldy         #1                                  ; (p - q, signed)
            lda         (p),y
            cmp         (q),y
            iny
            lda         (p),y
            sbc         (q),y
            iny
            lda         (p),y
            sbc         (q),y
            iny
            lda         (p),y
            sbc         (q),y
            bvc         :+
            eor         #$80
:
            bpl         :+
            jmp         below
:
            jmp         not_below
slow:
            ldx         #n
            jmp         b_order
.endmacro

b_eq:
            lda         (vt)
            ora         (vu)
            bne         b_eq_slow
            jsr         same4
            bne         :+
            jmp         is_true
:
            jmp         is_false
b_eq_slow:
            ldx         #0
            jmp         b_order
b_ne:
            lda         (vt)
            ora         (vu)
            bne         b_ne_slow
            jsr         same4
            beq         :+
            jmp         is_true
:
            jmp         is_false
b_ne_slow:
            ldx         #2
            jmp         b_order
; Z = 1 if the integers at (vt) and (vu) are the same
same4:
            ldy         #1
            lda         (vt),y
            cmp         (vu),y
            bne         :+
            iny
            lda         (vt),y
            cmp         (vu),y
            bne         :+
            iny
            lda         (vt),y
            cmp         (vu),y
            bne         :+
            iny
            lda         (vt),y
            cmp         (vu),y
:
            rts
b_lt:
            CMP_LT      vt, vu, 4, is_true, is_false
b_gt:
            CMP_LT      vu, vt, 6, is_true, is_false
b_le:
            CMP_LT      vu, vt, 8, is_false, is_true
b_ge:
            CMP_LT      vt, vu, 10, is_false, is_true

; The bits' operators: integers here, and the rest the numbers'
op_not:
            jsr         top_vt
            lda         (vt)
            bne         :+
            ldy         #4
@l:
            lda         (vt),y
            eor         #$FF
            sta         (vt),y
            dey
            bne         @l
            jmp         nx1
:
            jmp         num_slow

b_and:
            lda         (vt)
            ora         (vu)
            bne         @slow
.repeat 4, I
            ldy         #I + 1
            lda         (vt),y
            and         (vu),y
            sta         t0 + I
.endrep
            jmp         res_int
@slow:
            lda         #OP_AND
            jmp         b_lib
b_or:
            lda         (vt)
            ora         (vu)
            bne         @slow
.repeat 4, I
            ldy         #I + 1
            lda         (vt),y
            ora         (vu),y
            sta         t0 + I
.endrep
            jmp         res_int
@slow:
            lda         #OP_OR
            jmp         b_lib
b_xor:
            lda         (vt)
            ora         (vu)
            bne         @slow
.repeat 4, I
            ldy         #I + 1
            lda         (vt),y
            eor         (vu),y
            sta         t0 + I
.endrep
            jmp         res_int
@slow:
            lda         #OP_XOR
            jmp         b_lib

op_eqv:
            jsr         ss_vals
            lda         (vt)
            ora         (vu)
            bne         :+
            ldy         #4
@l:
            lda         (vt),y
            eor         (vu),y
            eor         #$FF
            sta         t0 - 1,y
            dey
            bne         @l
            jmp         res_int
:
            lda         #OP_EQV
            jmp         b_lib

op_imp:
            jsr         ss_vals
            lda         (vt)
            ora         (vu)
            bne         :+
            ldy         #4
@l:
            lda         (vt),y
            eor         #$FF
            ora         (vu),y
            sta         t0 - 1,y
            dey
            bne         @l
            jmp         res_int
:
            lda         #OP_IMP
            jmp         b_lib

; ---- Strings (str.inc, the fifth bank)

op_cat:
            FARN        5, str_cat
            jmp         nx1

op_fixlen:
            FARN        5, str_fixlen
            jmp         nx3

; ---- Functions and statements: fn.inc's dispatch to their banks (each routine leaves ip as it was)
op_fn:
            ldy         #1
            lda         (ip),y
            jsr         fn_call
            jmp         nx2

op_st:
            ldy         #1
            lda         (ip),y
            jsr         st_call
            jmp         nx2

; ---- FOR and NEXT: FORT v l s a16 (its first test), FORN v l s a16 (v + s, then the test), each slot a v16

; C = 1 if the loop is done: v past l, as the step's sign says (above it for a step of 0 or more, below it for one
; below 0)
for_test:
            SLOT        vt, 5                               ; (The step's sign: an integer's or a VT_FIX's top byte)
            lda         (vt)
            beq         :+
            cmp         #VT_FIX
            bcc         @ssign
:
            ldy         #4
            lda         (vt),y
            bra         :+
@ssign:
            FARN        4, num_sign_vt                      ; (.A: $FF, 0, 1)
:
            sta         fr_sign
            SLOT        vu, 3                               ; (vu: the limit, vt: the variable)
            SLOT        vt, 1
            lda         (vt)
            ora         (vu)
            bne         @slow
            jsr         cmp_vv
            bra         :+
@slow:
            jsr         fx_cmp
            bcc         :+
            FARN        4, num_cmp2
:
            lda         fr_sign
            bmi         @down
            lda         t4                                  ; (Up: done if v > l)
            cmp         #1
            beq         @done
            clc
            rts
@down:
            lda         t4                                  ; (Down: done if v < l)
            cmp         #$FF
            beq         @done
            clc
            rts
@done:
            sec
            rts

op_fort:
            jsr         for_test
            bcc         :+
            ldy         #7
            jmp         jump_y
:
            NEXT_N      9

; NEXT.  Ctrl-C is looked for before v's step, so CONT runs the op again whole
op_forn1:
            SLOT        vt, 1                               ; (v + 1, in place)
            lda         (vt)
            beq         :+
            jmp         forn_any
:
            ldy         #1
            lda         (vt),y
            inc         a
            sta         (vt),y
            bne         forn1_limit
            jmp         forn1_carry
forn1_limit:
            SLOT        vu, 3
            lda         (vu)
            bne         forn1_test
            ldy         #1                                  ; (Done if l - v is below 0)
            lda         (vu),y
            cmp         (vt),y
            iny
            lda         (vu),y
            sbc         (vt),y
            iny
            lda         (vu),y
            sbc         (vt),y
            iny
            lda         (vu),y
            sbc         (vt),y
            bvc         :+
            eor         #$80
:
            bmi         forn1_done
            JUMP_AT     7
forn1_done:
            NEXT_N      9
forn1_test:
            jmp         forn_test
forn1_back:
            jmp         forn1_limit
forn1_carry:
            iny
            lda         (vt),y
            inc         a
            sta         (vt),y
            bne         forn1_back
            iny
            lda         (vt),y
            inc         a
            sta         (vt),y
            bne         forn1_back
            iny
            lda         (vt),y
            inc         a
            sta         (vt),y
            cmp         #$80
            bne         forn1_back
            dec         a                                   ; (Past 32 bits: as it was, the numbers' way)
            sta         (vt),y
            lda         #$FF
            dey
            sta         (vt),y
            dey
            sta         (vt),y
            dey
            sta         (vt),y
            jmp         forn_any

op_forn:
forn_any:
            SLOT        vt, 1                               ; v + s, into v (v: vt; s: vu)
            SLOT        vu, 5
            lda         (vt)
            ora         (vu)
            beq         :+
            jmp         forn_slow
:
            clc                                             ; (In place: past 32 bits, its low bytes taken back)
            ldy         #1
            lda         (vt),y
            adc         (vu),y
            sta         (vt),y
            iny
            lda         (vt),y
            adc         (vu),y
            sta         (vt),y
            iny
            lda         (vt),y
            adc         (vu),y
            sta         (vt),y
            iny
            lda         (vt),y
            adc         (vu),y
            bvc         :+
            jmp         forn_undo
:
            sta         (vt),y
            lda         (vu),y                              ; (Integers: the step's sign, l (vu), the test here)
            sta         fr_sign
            SLOT        vu, 3
            lda         (vu)
            beq         :+
            jmp         forn_test
:
            ldy         #1                                  ; (Up: done if l - v is below 0; down: if v - l is)
            bit         fr_sign
            bmi         forn_down
            lda         (vu),y
            cmp         (vt),y
            iny
            lda         (vu),y
            sbc         (vt),y
            iny
            lda         (vu),y
            sbc         (vt),y
            iny
            lda         (vu),y
            sbc         (vt),y
            bra         forn_sign
forn_down:
            lda         (vt),y
            cmp         (vu),y
            iny
            lda         (vt),y
            sbc         (vu),y
            iny
            lda         (vt),y
            sbc         (vu),y
            iny
            lda         (vt),y
            sbc         (vu),y
forn_sign:
            bvc         :+
            eor         #$80
:
            bmi         forn_done
            JUMP_AT     7
forn_done:
            NEXT_N      9
forn_undo:
            sec                                             ; (v's low bytes back: v + s - s)
            ldy         #1
            lda         (vt),y
            sbc         (vu),y
            sta         (vt),y
            iny
            lda         (vt),y
            sbc         (vu),y
            sta         (vt),y
            iny
            lda         (vt),y
            sbc         (vu),y
            sta         (vt),y
forn_slow:
            MOVW        fr_v, vt
            lda         #0                                  ; (VT_FIX's: here)
            jsr         fx_addsub
            bcs         @lib
            jsr         fx_store
            bra         forn_test
@lib:
            jsr         push_vt                             ; (v and s pushed, added, the sum taken back to v)
            MOVW        vt, vu
            jsr         push_vt
            lda         #OP_ADD
            FARN        4, num_op
            jsr         pop_vu
            MOVW        vt, fr_v
            ldy         #4
:
            lda         (vu),y
            sta         (vt),y
            dey
            bpl         :-
forn_test:
            jsr         for_test
            bcs         @done
            ldy         #7
            jmp         jump_y
@done:
            NEXT_N      9

; The value at (vt) pushed
push_vt:
            ldy         #4
:
            lda         (vt),y
            sta         (vsp),y
            dey
            bpl         :-
            jmp         vsp_up

; ip = the a16 at ip + .Y (its low byte), then the next op (Ctrl-C, or an event, looked for first)
jump_y:
            jsr         ip_a16
            bit         look
            bmi         :+
            jmp         next
:
            jmp         ev_here

; t4 = the order of the integers at (vt) and (vu): $FF, 0, 1
cmp_vv:
            sec
            ldy         #1
            lda         (vt),y
            sbc         (vu),y
            sta         t0
            iny
            lda         (vt),y
            sbc         (vu),y
            ora         t0
            sta         t0
            iny
            lda         (vt),y
            sbc         (vu),y
            ora         t0
            sta         t0
            iny
            lda         (vt),y
            sbc         (vu),y
            bvc         :+
            eor         #$80                                ; (Past 32 bits: its sign the other way, and not 0)
            ora         #1
:
            bmi         @below
            ora         t0
            beq         @equal
            lda         #1
            bra         @have
@below:
            lda         #$FF
            bra         @have
@equal:
            lda         #0
@have:
            sta         t4
            rts

; ---- Small fixed decimals here (VT_FIX), as the numbers library works them: + - * and the order of two values, each a
; VT_FIX or an integer (a fixed decimal of no places); a sum's places the more of the two's, a product's both's (16
; or more: the library's), the 0s at the result's digits' end dropped while it has places.  Past 31 bits on the way,
; or a product's factor past 16 bits: C = 1, the library's way (its results the same)

; vt's and vu's values as decimals: fx_m (x's digits, then y's), fx_pa, fx_pb (their places).  C = 1 if either isn't
; an integer or a VT_FIX
fx_load:
            lda         (vt)
            jsr         fx_places
            bcs         @rts
            sta         fx_pa
            lda         (vu)
            jsr         fx_places
            bcs         @rts
            sta         fx_pb
            ldy         #4
:
            lda         (vt),y
            sta         fx_m - 1,y
            lda         (vu),y
            sta         fx_m + 3,y
            dey
            bne         :-
            clc
@rts:
            rts

; .A = the places of a value of type .A (an integer's: 0): C = 0; C = 1 if it's neither
fx_places:
            cmp         #VT_FIX
            bcs         @fix
            cmp         #VT_INT                             ; (C = 1)
            bne         @rts
            clc
@rts:
            rts
@fix:
            and         #$0F
            clc
            rts

; x and y at the same places (the more of the two's: fx_pr), the other's digits times 10s: C = 1 if past 31 bits
fx_align:
            lda         fx_pa
            sec
            sbc         fx_pb
            beq         @same
            bcc         @x
            sta         fx_k                                ; (y has fewer)
            lda         fx_pa
            sta         fx_pr
            ldx         #4
            bra         @ten
@x:
            eor         #$FF
            inc         a
            sta         fx_k
            lda         fx_pb
            sta         fx_pr
            ldx         #0
@ten:
            jsr         fx_x10
            bcs         @rts
            dec         fx_k
            bne         @ten
            rts
@same:
            lda         fx_pa
            sta         fx_pr
            clc
@rts:
            rts

; fx_m,x (4 bytes, signed) times 10 (.X kept): C = 1 if it might pass 31 bits (its top byte past $0B, or below $F4)
fx_x10:
            lda         fx_m + 3,x
            clc
            adc         #$0C
            cmp         #$18
            bcs         @rts
            asl         fx_m,x                              ; (* 2, kept)
            rol         fx_m + 1,x
            rol         fx_m + 2,x
            rol         fx_m + 3,x
            lda         fx_m,x
            sta         fx_t
            lda         fx_m + 1,x
            sta         fx_t + 1
            lda         fx_m + 2,x
            sta         fx_t + 2
            lda         fx_m + 3,x
            sta         fx_t + 3
            asl         fx_m,x                              ; (* 8, the * 2 added)
            rol         fx_m + 1,x
            rol         fx_m + 2,x
            rol         fx_m + 3,x
            asl         fx_m,x
            rol         fx_m + 1,x
            rol         fx_m + 2,x
            rol         fx_m + 3,x
            clc
            lda         fx_m,x
            adc         fx_t
            sta         fx_m,x
            lda         fx_m + 1,x
            adc         fx_t + 1
            sta         fx_m + 1,x
            lda         fx_m + 2,x
            adc         fx_t + 2
            sta         fx_m + 2,x
            lda         fx_m + 3,x
            adc         fx_t + 3
            sta         fx_m + 3,x
            clc
@rts:
            rts

; fx_m,x (4 bytes) = -it
fx_neg:
            sec
            ldy         #4
:
            lda         #0
            sbc         fx_m,x
            sta         fx_m,x
            inx
            dey
            bne         :-
            rts

; fx_r = vt's + vu's (.A = 0) or vt's - vu's (.A = 1) as decimals: C = 0; C = 1 not here
fx_addsub:
            sta         fx_op
            jsr         fx_load
            bcs         @rts
            jsr         fx_align
            bcs         @rts
            lda         fx_op
            bne         @sub
            clc
            lda         fx_m
            adc         fx_m + 4
            sta         fx_r
            lda         fx_m + 1
            adc         fx_m + 5
            sta         fx_r + 1
            lda         fx_m + 2
            adc         fx_m + 6
            sta         fx_r + 2
            lda         fx_m + 3
            adc         fx_m + 7
            sta         fx_r + 3
            bvc         fx_trim
            sec
            rts
@sub:
            sec
            lda         fx_m
            sbc         fx_m + 4
            sta         fx_r
            lda         fx_m + 1
            sbc         fx_m + 5
            sta         fx_r + 1
            lda         fx_m + 2
            sbc         fx_m + 6
            sta         fx_r + 2
            lda         fx_m + 3
            sbc         fx_m + 7
            sta         fx_r + 3
            bvc         fx_trim
            sec
@rts:
            rts

; fx_r's 0s at its end dropped while it has places (fx_pr): C = 0
fx_trim:
            lda         fx_pr
            beq         @done
            lda         fx_r                                ; (Odd: none)
            lsr         a
            bcs         @done
            lda         fx_r + 3                            ; (Its magnitude's, its sign kept)
            sta         fx_s
            bpl         @try
            ldx         #8
            jsr         fx_neg
@try:
            jsr         fx_div10
            bne         @end
            ldx         #3
:
            lda         fx_q,x
            sta         fx_r,x
            dex
            bpl         :-
            dec         fx_pr
            beq         @end
            lda         fx_r
            lsr         a
            bcc         @try
@end:
            lda         fx_s
            bpl         @done
            ldx         #8
            jsr         fx_neg
@done:
            clc
            rts

; fx_q = fx_r / 10 (its magnitude): .A the remainder (Z = 1: 0).  A byte at a time from the top: with r the
; remainder so far and b the byte, 256 r + b = 10 (25 r) + (6 r + b), (6 r + b) / 10 from the tables (6 r + b to 309)
fx_div10:
            stz         fx_k
            ldy         #3
@byte:
            ldx         fx_k
            lda         fx_25,x
            sta         fx_t
            lda         fx_6,x
            clc
            adc         fx_r,y
            tax
            bcs         @hi
            lda         fx_d10r,x
            sta         fx_k
            lda         fx_d10q,x
            bra         @q
@hi:
            lda         fx_d10r + 256,x
            sta         fx_k
            lda         fx_d10q + 256,x
@q:
            clc
            adc         fx_t
            sta         fx_q,y
            dey
            bpl         @byte
            lda         fx_k
            rts
fx_25:      .byte       0, 25, 50, 75, 100, 125, 150, 175, 200, 225
fx_6:       .byte       0, 6, 12, 18, 24, 30, 36, 42, 48, 54
fx_d10q:
.repeat 310, I
            .byte       I / 10
.endrep
fx_d10r:
.repeat 310, I
            .byte       I .mod 10
.endrep

; fx_r = vt's * vu's as decimals: C = 0; C = 1 not here
fx_mul:
            jsr         fx_load
            bcs         @rts
            lda         fx_pa
            clc
            adc         fx_pb
            cmp         #16
            bcs         @rts
            sta         fx_pr
            lda         fx_m + 3                            ; (Its sign: the two's; their magnitudes)
            eor         fx_m + 7
            sta         fx_s
            lda         fx_m + 3
            bpl         :+
            ldx         #0
            jsr         fx_neg
:
            lda         fx_m + 7
            bpl         :+
            ldx         #4
            jsr         fx_neg
:
            lda         fx_m + 2                            ; (Each 16 bits at most)
            ora         fx_m + 3
            ora         fx_m + 6
            ora         fx_m + 7
            bne         @no
            MOVW        t4, fx_m
            MOVW        t4 + 2, fx_m + 4
            jsr         umul16
            ldx         #3
:
            lda         t0,x
            sta         fx_r,x
            dex
            bpl         :-
            lda         fx_r + 3                            ; (Past 31 bits: the library's)
            bmi         @no
            lda         fx_s
            bpl         :+
            ldx         #8
            jsr         fx_neg
:
            jmp         fx_trim
@no:
            sec
@rts:
            rts

; t4 = the order of vt's and vu's values as decimals ($FF, 0, 1): C = 0; C = 1 not here
fx_cmp:
            jsr         fx_load
            bcs         @rts
            jsr         fx_align
            bcs         @rts
            sec                                             ; (x - y, signed)
            lda         fx_m
            sbc         fx_m + 4
            sta         t0
            lda         fx_m + 1
            sbc         fx_m + 5
            ora         t0
            sta         t0
            lda         fx_m + 2
            sbc         fx_m + 6
            ora         t0
            sta         t0
            lda         fx_m + 3
            sbc         fx_m + 7
            bvc         :+
            eor         #$80                                ; (Past 32 bits: its sign the other way, and not 0)
            ora         #1
:
            bmi         @below
            ora         t0
            beq         @equal
            lda         #1
            bra         @have
@below:
            lda         #$FF
            bra         @have
@equal:
            lda         #0
@have:
            sta         t4
            clc
@rts:
            rts

; vt's value = fx_r, a VT_FIX of fx_pr places
fx_store:
            lda         fx_pr
            ora         #VT_FIX
            sta         (vt)
            ldy         #4
:
            lda         fx_r - 1,y
            sta         (vt),y
            dey
            bne         :-
            rts

; ---- Arrays: AGET n (n indices and an array's VT_REF: its element), APUT n (and a value: stored), AREF n (its place)

; Cursor A at the element (its bank selected); vt the reference's place on the stack (the result's).  n (ip + 1) its
; indices, each from the array's lowest in its dimension (else Subscript out of range); an array not made yet made
; now (0 to 10 in each dimension: OPTION BASE's lowest)
arr_elem:
            ldy         #1
            lda         (ip),y
            sta         ar_n
arr_elem_n:
            jsr         arr_index_n
            lda         ar_slot                             ; (The array's far address)
            sta         vu
            lda         ar_slot + 1
            sta         vu + 1
            ldy         #1
            lda         (vu),y
            sta         ca
            iny
            lda         (vu),y
            sta         ca + 1
            iny
            lda         (vu),y
            sta         cal
            lda         ar_off                              ; (Past its header and to the element: ar_off bytes)
            ldx         ar_off + 1
            jsr         ca_plus
            jmp         ca_sel

; ar_slot = the array's slot, ar_idx its element's index, ar_off the element's offset in its block (its dimensions
; read past, at 5 * esize * index); vt the reference's place on the stack
arr_index:
            ldy         #1
            lda         (ip),y
            sta         ar_n
arr_index_n:
            lda         ar_n
            inc         a                                   ; (vt = vsp - 5 (n + 1): the reference)
            tax
            sec
            lda         vsp
            sbc         mul5_lo,x
            sta         vt
            lda         vsp + 1
            sbc         mul5_hi,x
            sta         vt + 1
            ldy         #1                                  ; (Its slot)
            lda         (vt),y
            sta         ar_slot
            sta         vu
            iny
            lda         (vt),y
            sta         ar_slot + 1
            sta         vu + 1
            ldy         #3                                  ; (Not made yet: made now)
            lda         (vu),y
            cmp         #NOBANK
            bne         :+
            lda         ar_n
            FARN        5, arr_auto
:
            ldy         #1                                  ; (Cursor A at its dimensions)
            lda         (vu),y
            sta         ca
            iny
            lda         (vu),y
            sta         ca + 1
            iny
            lda         (vu),y
            sta         cal
            jsr         ca_sel
            jsr         ca_rd                               ; (Its dimensions: as many as the indices)
            cmp         ar_n
            beq         :+
            jmp         subscript
:
            jsr         ca_rd                               ; (Each element's values)
            sta         ar_esize
            stz         ar_idx
            stz         ar_idx + 1
            ldx         #1                                  ; (Each dimension: its index, from the stack)
@dim:
            phx
            jsr         ca_rd                               ; (Its lowest, its count)
            sta         ar_lo
            jsr         ca_rd
            sta         ar_lo + 1
            jsr         ca_rd
            sta         ar_cnt
            jsr         ca_rd
            sta         ar_cnt + 1
            plx
            phx
            jsr         arr_sub                             ; (Index x's: t0 = it less the lowest, checked)
            lda         ar_idx                              ; (ar_idx = ar_idx * count + t0: none to make of 0)
            ldx         ar_idx + 1
            bne         :+
            cmp         #0
            beq         :++
:
            jsr         mul_cnt
:
            clc
            adc         t0
            sta         ar_idx
            txa
            adc         t0 + 1
            sta         ar_idx + 1
            plx
            inx
            cpx         ar_n
            bcc         @dim
            beq         @dim
            lda         ar_idx                              ; (Its offset: 2 + 4n + 5 * esize * index)
            ldx         ar_idx + 1
            ldy         ar_esize
            cpy         #1
            beq         :+
            jsr         mul_esize
:
            sta         t0
            stx         t0 + 1
            asl         t0                                  ; (* 5: * 4 + itself)
            rol         t0 + 1
            asl         t0
            rol         t0 + 1
            clc
            adc         t0
            sta         ar_off
            txa
            adc         t0 + 1
            sta         ar_off + 1
            lda         ar_n
            asl         a
            asl         a
            clc
            adc         #2
            adc         ar_off
            sta         ar_off
            bcc         :+
            inc         ar_off + 1
:
            jmp         code_sel

; t0 = index .X's value (the stack: vt + 5x), less ar_lo; past the count: Subscript out of range
arr_sub:
            txa
            tay                                             ; (vu = vt + 5x)
            clc
            lda         vt
            adc         mul5_lo,y
            sta         vu
            lda         vt + 1
            adc         mul5_hi,y
            sta         vu + 1
            lda         (vu)                                ; (Not an integer: rounded, the numbers')
            beq         :+
            lda         vt
            pha
            lda         vt + 1
            pha
            lda         ca                                  ; (Cursor A kept: it's reading the dimensions)
            pha
            lda         ca + 1
            pha
            lda         cal
            pha
            MOVW        vt, vu
            FARN        4, num_to_int
            pla
            sta         cal
            pla
            sta         ca + 1
            pla
            sta         ca
            jsr         ca_sel
            pla
            sta         vt + 1
            pla
            sta         vt
:
            ldy         #4                                  ; (16 bits: the top two bytes its sign's)
            lda         (vu),y
            dey
            cmp         (vu),y
            bne         subscript
            ldy         #1
            sec
            lda         (vu),y
            sbc         ar_lo
            sta         t0
            iny
            lda         (vu),y
            sbc         ar_lo + 1
            sta         t0 + 1
            ldy         #3                                  ; (Its sign less the lowest's, and the borrow: below
            lda         (vu),y                              ;   the lowest?)
            bit         ar_lo + 1
            bpl         :+
            sbc         #$FF
            bra         :++
:
            sbc         #0
:
            bmi         subscript
            lda         t0                                  ; (Below the count)
            cmp         ar_cnt
            lda         t0 + 1
            sbc         ar_cnt + 1
            bcs         subscript
            rts
subscript:
            jsr         code_sel
            lda         #ER_SUBSCRIPT
            ldx         #0
            jmp         err_entry

; .A/.X = .A/.X * ar_cnt (16 bits)
mul_cnt:
            sta         t4
            stx         t4 + 1
            lda         ar_cnt
            sta         t4 + 2
            lda         ar_cnt + 1
            sta         t4 + 3
            bra         mul16_t4
; .A/.X = .A/.X * .Y
mul_esize:
            sta         t4
            stx         t4 + 1
            sty         t4 + 2
            stz         t4 + 3
mul16_t4:
            lda         t4                                  ; (t4 * t4 + 2, the low 16 bits)
            ldx         t4 + 2
            jsr         umul8
            stx         t0 + 2
            sta         t0 + 3
            lda         t4 + 1
            beq         :+
            ldx         t4 + 2
            jsr         umul8
            txa
            clc
            adc         t0 + 3
            sta         t0 + 3
:
            lda         t4 + 3
            beq         :+
            ldx         t4
            jsr         umul8
            txa
            clc
            adc         t0 + 3
            sta         t0 + 3
:
            lda         t0 + 2
            ldx         t0 + 3
            rts

; The plain element, in one dimension: cursor A at the element of the array of the slot t4 whose index is at (vu), its
; bank selected: C = 0.  C = 1 (the code's bank selected) if it's not plain: the array not made yet, of records or of
; more dimensions, an index that isn't an integer in it (arr_elem's way, its error too)
arr1_no:
            sec
            rts
arr1:
            lda         (vu)                                ; (An integer, 0 to 65535)
            bne         arr1_no
            ldy         #3
            lda         (vu),y
            iny
            ora         (vu),y
            bne         arr1_no
            dey
            lda         (t4),y                              ; (Its block)
            cmp         #NOBANK
            beq         arr1_no
            sta         cal
            tax
            dey
            lda         (t4),y
            cmp         #WIN_END - 1                        ; (Its dimension, all in this bank)
            bcs         arr1_no
            sta         ca + 1
            dey
            lda         (t4),y
            sta         ca
            lda         ltab,x
            sta         RAM_BANK
            lda         (ca)                                ; (One dimension, one value each)
            cmp         #1
            bne         arr_back
            cmp         (ca),y
            bne         arr_back
            sec                                             ; (t0: the index less the lowest, below the count)
            lda         (vu),y
            iny
            sbc         (ca),y
            sta         t0
            lda         (vu),y
            iny
            sbc         (ca),y
            sta         t0 + 1
            bcc         arr_back
            iny
            lda         t0
            cmp         (ca),y
            iny
            lda         t0 + 1
            sbc         (ca),y
            bcs         arr_back
            lda         #6                                  ; (Its header)
            sta         ma
; Cursor A on by the header (ma bytes) and element t0 (5 bytes each), its bank selected: C = 0
arr_at:
            lda         t0 + 1
            sta         t0 + 3
            lda         t0
            asl         a
            rol         t0 + 1
            asl         a
            rol         t0 + 1
            adc         t0                                  ; (C = 0: 4 * 13 bits' worth)
            tay
            lda         t0 + 1
            adc         t0 + 3
            tax
            tya
            clc
            adc         ma
            bcc         :+
            inx
            clc
:
            adc         ca
            sta         ca
            txa
            adc         ca + 1
            cmp         #WIN_END
            bcs         @wrap
            sta         ca + 1
            rts
@wrap:
            sbc         #WIN_END - WIN
            inc         cal
            cmp         #WIN_END
            bcs         @wrap
            sta         ca + 1
            ldx         cal
            lda         ltab,x
            sta         RAM_BANK
            clc
            rts
arr_back:
            lda         cbank
            sta         RAM_BANK
            sec
            rts

; As arr1, in two dimensions, the indices one after the other from (vu) (the first below 256, the second's count too)
arr2:
            lda         (vu)
            ldy         #3
            ora         (vu),y
            iny
            ora         (vu),y
            iny
            ora         (vu),y
            ldy         #8
            ora         (vu),y
            iny
            ora         (vu),y
            bne         arr2_no
            ldy         #3
            lda         (t4),y
            cmp         #NOBANK
            beq         arr2_no
            sta         cal
            tax
            dey
            lda         (t4),y
            cmp         #WIN_END - 1
            bcs         arr2_no
            sta         ca + 1
            dey
            lda         (t4),y
            sta         ca
            lda         ltab,x
            sta         RAM_BANK
            lda         (ca)
            cmp         #2
            bne         arr_back
            lda         (ca),y
            cmp         #1
            bne         arr_back
            sec                                             ; (t0: the first index less its lowest, below its count)
            lda         (vu),y
            iny
            sbc         (ca),y
            sta         t0
            lda         (vu),y
            iny
            sbc         (ca),y
            bne         arr_back                            ; (Past 255, or below the lowest)
            iny
            lda         t0
            cmp         (ca),y
            iny
            lda         #0
            sbc         (ca),y
            bcs         arr_back
            iny                                             ; (t0 + 1: the second's)
            lda         (vu),y
            sec
            sbc         (ca),y
            sta         t0 + 1
            iny
            lda         (vu),y
            sbc         (ca),y
            bne         arr_back
            iny
            lda         t0 + 1
            cmp         (ca),y
            bcs         arr_back
            iny
            lda         (ca),y
            bne         arr_back
            dey
            lda         (ca),y
            tax
            lda         t0
            jsr         umul8
            tay
            txa
            clc
            adc         t0 + 1
            sta         t0
            tya
            adc         #0
            sta         t0 + 1
            lda         #10
            sta         ma
            jmp         arr_at
arr2_no:
            sec
            rts

; Cursor A on by .A/.X bytes (into the banks after, past the window's end)
ca_plus:
            clc
            adc         ca
            sta         ca
            txa
            adc         ca + 1
@wrap:
            cmp         #WIN_END
            bcc         :+
            sbc         #WIN_END - WIN
            inc         cal
            bra         @wrap
:
            sta         ca + 1
            rts

; AGETV a v n: the element of a that v says
op_agetv:
            SLOT        t4, 1
            SLOT        vu, 3
            lda         #6
            sta         oplen
            jsr         arr1
            bcs         :+
            MOVW        vt, vsp
            bra         aget_copy
:
            MOVW        vt, t4                              ; (As AGET has them)
            jsr         push_ref
            jsr         push_vu
            lda         #1
            sta         ar_n
            bra         aget_any
op_aget:
            lda         #2
            sta         oplen
            ldy         #1
            lda         (ip),y
            sta         ar_n
            cmp         #1
            bne         @two
            jsr         arr_two
            jsr         arr1
            bcc         aget_copy
            bra         aget_any
@two:
            cmp         #2
            bne         aget_any
            jsr         arr_two
            jsr         arr_under
            jsr         arr2
            bcc         aget_copy
aget_any:
            jsr         arr_elem_n
aget_copy:
            lda         ca + 1                              ; (All in this bank?)
            cmp         #WIN_END - 1
            bcc         :+
            lda         ca
            cmp         #$FC
            bcs         @bytes
:
            COPY5       vt, ca
            bra         @done
@bytes:
            ldy         #0
:
            jsr         ca_rd
            sta         (vt),y
            iny
            cpy         #VAL_SIZE
            bne         :-
@done:
            lda         cbank
            sta         RAM_BANK
            clc
            lda         vt
            adc         #VAL_SIZE
            sta         vsp
            lda         vt + 1
            adc         #0
            sta         vsp + 1
            jmp         next_l

; vt = the second value from the top (a reference), t4 its slot, vu the top's place
arr_two:
            sec
            lda         vsp
            sbc         #VAL_SIZE
            sta         vu
            lda         vsp + 1
            sbc         #0
            sta         vu + 1
            bra         arr_ref
; (A value further under)
arr_under:
            MOVW        vu, vt
arr_ref:
            sec
            lda         vu
            sbc         #VAL_SIZE
            sta         vt
            lda         vu + 1
            sbc         #0
            sta         vt + 1
            ldy         #1
            lda         (vt),y
            sta         t4
            iny
            lda         (vt),y
            sta         t4 + 1
            rts

op_aput:
            ldy         #1
            lda         (ip),y
            cmp         #1
            bne         @two
            sec                                             ; (The index, under the value; the reference, under it)
            lda         vsp
            sbc         #2 * VAL_SIZE
            sta         vu
            lda         vsp + 1
            sbc         #0
            sta         vu + 1
            jsr         arr_ref
            jsr         arr1
            bcs         @any
            lda         #VAL_SIZE
@have:
            clc                                             ; (The value: past the indices)
            adc         vu
            sta         vu
            bcc         :+
            inc         vu + 1
:
            lda         ca + 1
            cmp         #WIN_END - 1
            bcc         :+
            lda         ca
            cmp         #$FC
            bcs         @bytes
:
            COPY5       ca, vu
            jmp         @done
@two:
            cmp         #2
            bne         @any
            sec
            lda         vsp
            sbc         #3 * VAL_SIZE
            sta         vu
            lda         vsp + 1
            sbc         #0
            sta         vu + 1
            jsr         arr_ref
            jsr         arr2
            bcs         @any
            lda         #2 * VAL_SIZE
            jmp         @have
@any:
            jsr         pop_vu
            MOVW        ar_val, vu
            jsr         arr_elem
            MOVW        vu, ar_val
@bytes:
            ldy         #0
:
            lda         (vu),y
            jsr         ca_wr
            iny
            cpy         #VAL_SIZE
            bne         :-
@done:
            lda         cbank
            sta         RAM_BANK
            MOVW        vsp, vt
            NEXT_N      2

; AREF n: the element's place, a VT_LOC (its array's slot, its first value's index: which of the block's values it is)
op_aref:
            jsr         arr_index
            lda         ar_idx                              ; (An array of records: its values an element, times)
            ldx         ar_idx + 1
            ldy         ar_esize
            cpy         #1
            beq         :+
            jsr         mul_esize
:
            ldy         #3
            sta         (vt),y
            iny
            txa
            sta         (vt),y
            lda         #VT_LOC
            sta         (vt)
            ldy         #1
            lda         ar_slot
            sta         (vt),y
            iny
            lda         ar_slot + 1
            sta         (vt),y
            clc
            lda         vt
            adc         #VAL_SIZE
            sta         vsp
            lda         vt + 1
            adc         #0
            sta         vsp + 1
            jmp         nx2

; ---- Procedures: CALL p, RET np, RETF np res; an element's place's value (LDLOC d), its writing back (WBK dp dl)

; CALL p: its arguments pushed (its parameters); the frame's mark (its return, the caller's frp), its locals' defaults
; (by their kinds, after its code), then its code
op_call:
            ldy         #1
            lda         (ip),y
            jsr         pe_of
            ldy         #6                                  ; (Never compiled: a DECLARE alone)
            lda         (pe),y
            bne         :+
            lda         #ER_NOSUB
            ldx         #0
            jmp         err_entry
:
            ldy         #3                                  ; (Room: the mark and its locals, and the spare)
            lda         (pe),y
            inc         a
            tax
            clc
            lda         vsp
            adc         mul5_lo,x
            sta         t0
            lda         vsp + 1
            adc         mul5_hi,x
            cmp         stk_lim + 1
            bcc         :+
            bne         @deep
            lda         t0
            cmp         stk_lim
            bcc         :+
@deep:
            lda         #ER_STACK
            ldx         #0
            jmp         err_entry
:
            ldy         #1                                  ; (Its return: past the op; the caller's frame)
            clc
            lda         ip
            adc         #2
            sta         (vsp),y
            iny
            lda         ip + 1
            adc         #0
            and         #$1F
            ora         ipl5
            sta         (vsp),y
            iny
            lda         frp
            sta         (vsp),y
            iny
            lda         frp + 1
            sta         (vsp),y
            lda         #VT_FRM
            sta         (vsp)
            ldy         #2                                  ; (frp: its first parameter, np below the mark)
            lda         (pe),y
            tax
            sec
            lda         vsp
            sbc         mul5_lo,x
            sta         frp
            lda         vsp + 1
            sbc         mul5_hi,x
            sta         frp + 1
            VSP_UP
            ldy         #3
            lda         (pe),y
            beq         @code
            sta         t4
            iny                                             ; (Its locals' kinds: in the code, after its RET)
            lda         (pe),y
            pha
            iny
            lda         (pe),y
            tax
            pla
            jsr         ip_go
            ldy         #0
@local:
            lda         (ip),y
            bne         @other
            phy                                             ; (A number: 0)
            sta         (vsp)
            ldy         #4
            sta         (vsp),y
            dey
            sta         (vsp),y
            dey
            sta         (vsp),y
            dey
            sta         (vsp),y
            ply
            VSP_UP
            iny
            cpy         t4
            bne         @local
            bra         @code
@other:
            jsr         push_default
            iny
            cpy         t4
            bne         @local
@code:
            ldy         #1                                  ; (Its code)
            lda         (pe),y
            tax
            lda         (pe)
            jsr         ip_go
            bit         look                                ; (Ctrl-C, or an event: at its first op)
            bmi         :+
            jmp         next
:
            jmp         ev_here

; The default value of kind .A (LK_*) pushed.  Keeps .Y
push_default:
            phy
            pha
            and         #7
            tax
            lda         dk_tag,x
            sta         (vsp)
            ldy         #1
            lda         dk_b1,x
            sta         (vsp),y
            iny
            lda         #0
            sta         (vsp),y
            iny
            lda         dk_bank,x
            sta         (vsp),y
            iny
            pla                                             ; (A record's type, an array of them's: byte 4)
            lsr         a
            lsr         a
            lsr         a
            sta         (vsp),y
            jsr         vsp_up
            ply
            rts
dk_tag:     .byte       VT_INT, VT_STR, VT_ARR, VT_REC, VT_ARR, VT_ARR
dk_bank:    .byte       0, NOBANK, NOBANK, NOBANK, NOBANK, NOBANK
dk_b1:      .byte       0, 0, 0, 0, 1, 3

; RET np: the frame dropped but its parameters (the caller's WBK reads them), back to the caller
op_ret:
            jsr         ret_frame
            jmp         ret_go

; RETF np res: as RET, the result (slot res) pushed after the parameters; straight into the first one's place, if a
; SLIDE that drops them all is next (a call's, its arguments with no places under them)
op_retf:
            ldy         #2                                  ; (vt: the result)
            lda         (ip),y
            tax
            clc
            lda         frp
            adc         mul5_lo,x
            sta         vt
            lda         frp + 1
            adc         mul5_hi,x
            sta         vt + 1
            dey                                             ; (vsp: the mark, past the parameters)
            lda         (ip),y
            sta         t4
            tax
            clc
            lda         frp
            sta         t0
            adc         mul5_lo,x
            sta         vsp
            lda         frp + 1
            sta         t0 + 1
            adc         mul5_hi,x
            sta         vsp + 1
            ldy         #3
            lda         (vsp),y
            sta         frp
            iny
            lda         (vsp),y
            sta         frp + 1
            ldy         #2
            lda         (vsp),y
            tax
            dey
            lda         (vsp),y
            jsr         ip_go
            lda         (ip)
            cmp         #OP_SLIDE
            bne         :+
            ldy         #1
            lda         (ip),y
            cmp         t4
            bne         :+
            MOVW        vsp, t0
            lda         #2
            jsr         ip_plus
:
            COPY5       vsp, vt
            VSP_UP
            bit         look
            bmi         :+
            jmp         next
:
            jmp         ev_here

ret_go:
            lda         rf_ret
            ldx         rf_ret + 1
            jsr         ip_set
            bit         look
            bmi         :+
            jmp         next
:
            jmp         ev_here

; The frame (np at ip + 1) dropped: vsp past its parameters, frp the caller's; rf_ret its return
ret_frame:
            ldy         #1
            lda         (ip),y
            tax
            clc
            lda         frp
            adc         mul5_lo,x
            sta         vt
            sta         vsp
            lda         frp + 1
            adc         mul5_hi,x
            sta         vt + 1
            sta         vsp + 1
            ldy         #1
            lda         (vt),y
            sta         rf_ret
            iny
            lda         (vt),y
            sta         rf_ret + 1
            iny
            lda         (vt),y
            sta         frp
            iny
            lda         (vt),y
            sta         frp + 1
            rts

; Cursor A at the place (a VT_LOC) at (vu): the value its index says of its variable's array or record, as they are now (an
; array made again since, REDIM's, may have another size, or more dimensions before its values).  C = 1 there's none (the
; variable holds none now, or not so many)
loc_none:
            sec
            rts
loc_ca:
            ldy         #1
            lda         (vu),y
            sta         t0
            iny
            lda         (vu),y
            sta         t0 + 1
            ldy         #3
            lda         (t0),y
            cmp         #NOBANK
            beq         loc_none
            sta         cal
            dey
            lda         (t0),y
            sta         ca + 1
            dey
            lda         (t0),y
            sta         ca
            jsr         ca_sel
            ldy         #3                                  ; (t4: where it is in the contents, 5 * its index ...
            lda         (vu),y
            sta         t4
            iny
            lda         (vu),y
            sta         t4 + 1
            tax
            lda         t4
            asl         t4
            rol         t4 + 1
            asl         t4
            rol         t4 + 1
            clc
            adc         t4
            sta         t4
            txa
            adc         t4 + 1
            sta         t4 + 1
            lda         (ca)                                ;   past the dimensions: 2 + 4n)
            asl         a
            asl         a
            adc         #2                                  ; (C = 0: 8 dimensions at most)
            adc         t4
            sta         t4
            bcc         :+
            inc         t4 + 1
            beq         @past
:
            sec                                             ; (The block's size: 5 bytes before its contents)
            lda         ca
            sbc         #HDR - 1
            sta         ca
            lda         ca + 1
            sbc         #0
            cmp         #WIN
            bcs         :+
            adc         #WIN_END - WIN                      ; (In the bank before)
            dec         cal
:
            sta         ca + 1
            jsr         ca_sel
            jsr         ca_rd
            sta         t0
            jsr         ca_rd
            sta         t0 + 1
            clc                                             ; (It's in the block?)
            lda         t4
            adc         #HDR
            tax
            lda         t4 + 1
            adc         #0
            bcs         @past
            cpx         t0
            sbc         t0 + 1
            bcs         @past
            lda         t4                                  ; (There: from the size's end, the header's last 3 bytes on)
            ldx         t4 + 1
            adc         #HDR - 3
            bcc         :+
            inx
:
            jsr         ca_plus
            jsr         ca_sel
            clc
            rts
@past:
            jsr         code_sel
            sec
            rts

; vu = the value .A values below the top (1: the top)
vu_depth:
            tax
            sec
            lda         vsp
            sbc         mul5_lo,x
            sta         vu
            lda         vsp + 1
            sbc         mul5_hi,x
            sta         vu + 1
            rts

; LDLOC d: the value at the place d below the top, pushed
op_ldloc:
            ldy         #1
            lda         (ip),y
            jsr         vu_depth
            jsr         loc_ca
            bcs         @none
            ldy         #0
:
            jsr         ca_rd
            sta         (vsp),y
            iny
            cpy         #VAL_SIZE
            bne         :-
            jsr         code_sel
            jsr         vsp_up
            jmp         nx2
@none:
            lda         #ER_SUBSCRIPT
            ldx         #0
            jmp         err_entry

; WBK dp dl: the value dp below the top put at the place dl below it
op_wbk:
            ldy         #1
            lda         (ip),y
            jsr         vu_depth
            MOVW        vt, vu
            ldy         #2
            lda         (ip),y
            jsr         vu_depth
            jsr         loc_ca
            bcs         :++
            ldy         #0
:
            lda         (vt),y
            jsr         ca_wr
            iny
            cpy         #VAL_SIZE
            bne         :-
            jsr         code_sel
:
            jmp         nx3

; SWAP: the values at the two places on top (VT_REF, VT_LOC) exchanged, the places taken off (records': ST_RSWAP; fixed-
; length strings': ST_FSWAP)
op_swap:
            lda         #2
            jsr         vu_depth
            ldx         #0
            jsr         place_in
            lda         #1
            jsr         vu_depth
            ldx         #VAL_SIZE
            jsr         place_in
            ldx         #0                                  ; (The first's value to the second's place ...
            jsr         place_out
            lda         #2                                  ;   and the second's to the first's)
            jsr         vu_depth
            ldx         #VAL_SIZE
            jsr         place_out
            jsr         pop_vt
            jsr         pop_vt
            jmp         nx1

; The value at the place at (vu) (a VT_REF or a VT_LOC) copied to sw_v + .X (place_in), or from there (place_out)
place_in:
            stz         sw_dir
            bra         place_io
place_out:
            lda         #1
            sta         sw_dir
place_io:
            lda         (vu)
            cmp         #VT_LOC
            beq         @loc
            ldy         #1                                  ; (A slot: its address)
            lda         (vu),y
            sta         t0
            iny
            lda         (vu),y
            sta         t0 + 1
            ldy         #0
@ram:
            lda         sw_dir
            bne         :+
            lda         (t0),y
            sta         sw_v,x
            bra         :++
:
            lda         sw_v,x
            sta         (t0),y
:
            inx
            iny
            cpy         #VAL_SIZE
            bne         @ram
            rts
@loc:
            phx
            jsr         loc_ca
            plx
            bcs         @none
            ldy         #VAL_SIZE
@far:
            lda         sw_dir
            bne         :+
            jsr         ca_rd
            sta         sw_v,x
            bra         :++
:
            lda         sw_v,x
            jsr         ca_wr
:
            inx
            dey
            bne         @far
            jmp         code_sel
@none:
            lda         #ER_SUBSCRIPT
            ldx         #0
            jmp         err_entry

; pe = procs' entry of the procedure .A
pe_of:
            stz         pe + 1
            asl         a
            rol         pe + 1
            asl         a
            rol         pe + 1
            asl         a
            rol         pe + 1
            clc
            adc         #<procs
            sta         pe
            lda         pe + 1
            adc         #>procs
            sta         pe + 1
            rts

; ---- Errors' handlers

; ON ERROR GOTO a16 (or 0: $FFFF).  ON ERROR GOTO 0 in the handler: the error stops the program, as if there were none
op_onerr:
            ldy         #1
            lda         (ip),y
            sta         eh_addr
            iny
            lda         (ip),y
            sta         eh_addr + 1
            cmp         #$FF
            bne         :+
            lda         eh_in
            beq         :+
            stz         eh_in
            jmp         err_said
:
            jmp         nx3

; RESUME (n 0): the failing statement again; RESUME NEXT (1): the one after it; RESUME label (2, a16).  The value stack
; as the failing statement began.  Not in a handler: RESUME without error
op_resume:
            lda         eh_in
            bne         :+
            lda         #ER_RESUME
            ldx         #0
            jmp         err_entry
:
            stz         eh_in
            MOVW        vsp, err_vsp
            ldy         #1
            lda         (ip),y
            beq         @stmt
            cmp         #1
            beq         @next
            ldy         #2
            lda         (ip),y
            pha
            iny
            lda         (ip),y
            tax
            pla
            bra         @go
@next:
            lda         err_next
            ldx         err_next + 1
            bra         @go
@stmt:
            lda         err_ip
            ldx         err_ip + 1
@go:
            jsr         ip_set
            jmp         look_next

; An error to ON ERROR's handler (err_entry's): the 6502's stack the interpreter's, the value stack as the failing
; statement began (err_vsp), the handler run
err_trap:
            ldx         run_s
            txs
            jsr         err_base
            MOVW        vsp, err_vsp
            jsr         out_console                         ; (In the middle of a PRINT #: the rest isn't the file's)
            lda         #1
            sta         eh_in
            lda         eh_addr
            ldx         eh_addr + 1
            jsr         ip_set
            jmp         next

; err_vsp = the failing statement's value stack's start: past its frame's slots (a procedure's: its mark's return
; follows its CALL, which names it: its parameters, mark and locals) and past the GOSUBs' returns over them
err_base:
            MOVW        vt, frp
@find:
            lda         vt                                  ; (A frame's mark from frp up: a procedure's)
            cmp         vsp
            lda         vt + 1
            sbc         vsp + 1
            bcs         @main
            lda         (vt)
            cmp         #VT_FRM
            beq         @frame
            jsr         vt_next
            bra         @find
@main:
            MOVW        vt, frp
            bra         @gos
@frame:
            ldy         #1                                  ; (Its CALL's p: the byte before its return)
            lda         (vt),y
            sec
            sbc         #1
            sta         t0
            iny
            lda         (vt),y
            sbc         #0
            sta         t0 + 1
            lsr         a
            lsr         a
            lsr         a
            lsr         a
            lsr         a
            sta         cal
            lda         t0 + 1
            and         #$1F
            ora         #WIN
            sta         ca + 1
            lda         t0
            sta         ca
            jsr         ca_sel
            jsr         ca_rd
            jsr         code_sel
            jsr         pe_of
            ldy         #3                                  ; (Past the mark and its locals)
            lda         (pe),y
            inc         a
            tax
            clc
            lda         vt
            adc         mul5_lo,x
            sta         vt
            lda         vt + 1
            adc         mul5_hi,x
            sta         vt + 1
@gos:
            lda         vt                                  ; (Past GOSUBs' returns)
            cmp         vsp
            lda         vt + 1
            sbc         vsp + 1
            bcs         :+
            lda         (vt)
            cmp         #VT_GOS
            bne         :+
            jsr         vt_next
            bra         @gos
:
            MOVW        err_vsp, vt
            rts

; CONT's state at an error's stop (the program's): Ctrl-C's op again; else the failing statement from its start
cont_set:
            lda         in_prog
            beq         @done
            lda         #1
            sta         cont_ok
            lda         err_code + 1
            bne         @stmt
            lda         err_code
            cmp         #ER_BREAK
            bne         @stmt
            jsr         ip_get
            sta         cont_ip
            stx         cont_ip + 1
            MOVW        cont_vsp, vsp
            bra         @frp
@stmt:
            jsr         err_base
            MOVW        cont_vsp, err_vsp
            MOVW        cont_ip, err_ip
@frp:
            MOVW        cont_frp, frp
@done:
            rts

; vt on past a value
vt_next:
            clc
            lda         vt
            adc         #VAL_SIZE
            sta         vt
            bcc         :+
            inc         vt + 1
:
            rts

; ---- Records' fields: FGET k, FPUT k (a record variable's: its VT_REF on the stack), AGETF n k, APUTF n k (an
; element's of an array of records: its n indices, the array's VT_REF under them); k the field's first value

op_fget:
            jsr         top_vt
            jsr         rec_ca
            ldy         #0
:
            jsr         ca_rd
            sta         (vt),y
            iny
            cpy         #VAL_SIZE
            bne         :-
            jsr         code_sel
            jmp         nx2
op_fput:
            jsr         pop_vu
            MOVW        ar_val, vu
            jsr         top_vt
            jsr         rec_ca
            MOVW        vu, ar_val
            ldy         #0
:
            lda         (vu),y
            jsr         ca_wr
            iny
            cpy         #VAL_SIZE
            bne         :-
            jsr         code_sel
            jsr         pop_vt
            jmp         nx2
op_agetf:
            jsr         fld_k
            jsr         arr_elem
            jsr         fld_plus
            ldy         #0
:
            jsr         ca_rd
            sta         (vt),y
            iny
            cpy         #VAL_SIZE
            bne         :-
            jsr         code_sel
            clc
            lda         vt
            adc         #VAL_SIZE
            sta         vsp
            lda         vt + 1
            adc         #0
            sta         vsp + 1
            jmp         nx3
op_aputf:
            jsr         fld_k
            jsr         pop_vu
            MOVW        ar_val, vu
            jsr         arr_elem
            jsr         fld_plus
            MOVW        vu, ar_val
            ldy         #0
:
            lda         (vu),y
            jsr         ca_wr
            iny
            cpy         #VAL_SIZE
            bne         :-
            jsr         code_sel
            MOVW        vsp, vt
            jmp         nx3

; Cursor A at the field ((ip),1: its first value) of the record whose VT_REF is at (vt): its block made first if it
; isn't yet (rec_make)
rec_ca:
            ldy         #1                                  ; (Its field: read while the code's bank is in)
            lda         (ip),y
            sta         ar_k
            lda         (vt),y
            sta         vu
            iny
            lda         (vt),y
            sta         vu + 1
            lda         (vu)                                ; (An element's place, a parameter's: there)
            cmp         #VT_LOC
            bne         :+
            jsr         loc_ca
            bcc         @at
            lda         #ER_SUBSCRIPT
            ldx         #0
            jmp         err_entry
@at:
            lda         ar_k
            jsr         k5
            jsr         ca_plus
            jmp         ca_sel
:
            ldy         #3
            lda         (vu),y
            cmp         #NOBANK
            bne         :+
            lda         vt
            pha
            lda         vt + 1
            pha
            FARN        5, rec_make
            pla
            sta         vt + 1
            pla
            sta         vt
            ldy         #1
            lda         (vt),y
            sta         vu
            iny
            lda         (vt),y
            sta         vu + 1
:
            ldy         #1
            lda         (vu),y
            sta         ca
            iny
            lda         (vu),y
            sta         ca + 1
            iny
            lda         (vu),y
            sta         cal
            lda         ar_k                                ; (Past its header, 2 bytes, to 5k)
            jsr         k5
            clc
            adc         #2
            bcc         :+
            inx
:
            jsr         ca_plus
            jmp         ca_sel

; FREF k: the record on top (its variable's VT_REF; an element's place, VT_LOC) made its field k's place: VT_LOC (the
; record's slot, k: a record's values are its fields'), or the element's on by k
op_fref:
            ldy         #1
            lda         (ip),y
            sta         ar_k
            jsr         top_vt
            lda         (vt)
            cmp         #VT_LOC
            beq         @loc
            ldy         #1                                  ; (Its slot)
            lda         (vt),y
            sta         vu
            iny
            lda         (vt),y
            sta         vu + 1
            lda         (vu)                                ; (A parameter that's an element: its place)
            cmp         #VT_LOC
            bne         @rec
            ldy         #VAL_SIZE - 1
:
            lda         (vu),y
            sta         (vt),y
            dey
            bpl         :-
            bra         @loc
@rec:
            ldy         #3                                  ; (Not made yet: made now)
            lda         (vu),y
            cmp         #NOBANK
            bne         :+
            lda         vt
            pha
            lda         vt + 1
            pha
            FARN        5, rec_make
            pla
            sta         vt + 1
            pla
            sta         vt
:
            lda         #VT_LOC
            sta         (vt)
            lda         ar_k
            ldy         #3
            sta         (vt),y
            iny
            lda         #0
            sta         (vt),y
            jsr         code_sel
            jmp         nx2
@loc:
            lda         ar_k                                ; (On by k)
            clc
            ldy         #3
            adc         (vt),y
            sta         (vt),y
            iny
            lda         #0
            adc         (vt),y
            sta         (vt),y
            jsr         code_sel
            jmp         nx2

; ar_k = the field ((ip),2: its first value), read while the code's bank is at $8000
fld_k:
            ldy         #2
            lda         (ip),y
            sta         ar_k
            rts

; Cursor A (at an element) on to its field (ar_k)
fld_plus:
            lda         ar_k
            jsr         k5
            jsr         ca_plus
            jmp         ca_sel

; .A/.X = 5 * .A
k5:
            sta         t4
            stz         t4 + 1
            asl         a
            rol         t4 + 1
            asl         a
            rol         t4 + 1
            clc
            adc         t4
            pha
            lda         t4 + 1
            adc         #0
            tax
            pla
            rts

; ---- 5 * n, for a frame's slots
mul5_lo:
.repeat 256, n
            .byte       <(n * 5)
.endrepeat
mul5_hi:
.repeat 256, n
            .byte       >(n * 5)
.endrepeat
