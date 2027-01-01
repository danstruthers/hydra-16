; ****************************************************************************
; tree.inc - a function's tokens made a tree (native.inc's N_*), every name found and every mistake but the numbers' said; what's
; known already worked out.  nativegen.js's PARSER.  native.s has it

; What form keeps in l while its parts are read
f_o             = l             ; Its bracket's line ...
f_h             = l + 2         ;   its word's symbol ...
f_list          = l + 4         ;   its parts' nodes, the first ...
f_last          = l + 6         ;     and the last ...
f_n             = l + 8         ;     how many (2) ...
f_w             = l + 10        ;   its word ...
f_b             = l + 11        ;   a buffer ...
f_c             = l + 12        ;   another ...
f_x             = l + 13        ;   a node, or a symbol ...
f_v             = l + 15        ;   a variable ...
f_d             = l + 16        ;   and how deep what it's in is
F_KEEPS         = 17
; two's
w_a             = qlo           ; Its parts ...
w_b             = qlo + 2
w_op            = qlo + 4       ;   and what's done with them
w_x             = rlo           ; Their numbers, 3 bytes each
w_y             = rhi

.code
; What's said is said of the last token's line, or the form's
at_t:
            MOVR        mline, tl
            rts
at_o:
            MOVR        mline, f_o
            rts

; A node of the tree: as node, if there aren't MAXNODES yet
pnode:
            pha
            lda         free
            cmp         #<(nodes + N_SIZE * MAXNODES)
            lda         free + 1
            sbc         #>(nodes + N_SIZE * MAXNODES)
            pla
            bcs         :+
            jmp         node
:
            NO          M_LONG

; A whole expression that's known now: a number for the unit.  .A: what's said if it isn't one (M_*).  OUT: np its node, its
; number in tv and t0
number_now:
            sta         konst
            jsr         t_begin
            jsr         look
            lda         tl
            pha
            lda         tl + 1
            pha
            jsr         expr
            STAX        np
            pla
            sta         mline + 1
            pla
            sta         mline
            lda         (np)
            bne         @no
            stz         konst
            bra         n_value
@no:
            lda         konst
            jmp         no_0
; np's number to tv and t0
n_value:
            ldy         #N_V
            lda         (np),y
            sta         tv
            iny
            lda         (np),y
            sta         tv + 1
            iny
            lda         (np),y
            sta         t0
            rts
t_begin:
            LDR         free, nodes
            stz         deep
            rts

; The function's body: { a form }, or one thing alone.  OUT: .A, .X its tree
tree:
            jsr         next
            jsr         at_t
            jsr         look
            cmp         #TK_MARK
            bne         @not
            lda         tv
            cmp         #')'
            bne         @alone
            NO          M_EMPTY
@not:
            cmp         #TK_NAME
            bne         @alone
            MOVR        p1, tv                              ; (A name alone: a variable, or a function to call)
            ldy         #S_IS
            lda         (p1),y
            cmp         #IS_FN
            beq         @form
            LDR         p1, t_here
            jsr         tell
            jsr         next
            jsr         look
            LDR         p1, t_here
            jsr         seek
            lda         tk
            bne         @form
            lda         tv
            cmp         #')'
            beq         @alone
@form:
            jmp         form
@alone:
            jsr         expr
            STAX        f_x
            jsr         next
            cmp         #TK_MARK
            bne         @more
            lda         tv
            cmp         #')'
            bne         @more
            LDAX        f_x
            rts
@more:
            jsr         at_t
            NO          M_ONE
.bss
t_here:     .res        3
.code

; An item: a number, a name's value, or a form.  OUT: .A, .X its node
expr:
            jsr         next
            cmp         #TK_NAME
            beq         value
            bcs         @number
            lda         tv
            cmp         #'('
            bne         :+
            jmp         subform
:
            ldx         #M_MISSING
            cmp         #')'
            beq         @no
            ldx         #M_STRINGHERE
            cmp         #'"'
            beq         @no
            ldx         #M_CHARHERE
            cmp         #'\'
            beq         @no
            ldx         #M_LISTHERE
@no:
            phx
            jsr         at_t
            pla
            jmp         no_f
@number:
            jsr         at_t
            stz         t0
            lda         tk
            cmp         #TK_NEG
            bne         :+
            dec         t0
:
            lda         #OP_NUM
            jmp         pnode

; A name alone: a variable, T, NIL, or a number's
value:
            jsr         at_t
            MOVR        p2, tv
            MOVR        mn, tv
            ldy         #S_WORD
            lda         (p2),y
            ldx         #OP_T
            cmp         #W_T
            beq         @word
            ldx         #OP_NIL
            cmp         #W_NIL
            beq         @word
            ldy         #S_VAR
            lda         (p2),y
            bmi         @known
            sta         tv
            jsr         var_at
            ldy         #V_FLAGS
            lda         (p1),y
            bpl         @known
            jsr         on
            bcs         :+
            NO          M_OUTLOOP
:
            stz         tv + 1
            stz         t0
            lda         #OP_VAR
            jmp         pnode
@word:
            stz         tv
            stz         tv + 1
            stz         t0
            txa
            jmp         pnode
@known:
            ldy         #S_IS
            lda         (p2),y
            ldx         #M_NOTKNOWN
            cmp         #IS_CONST
            beq         @const
            cmp         #0
            beq         @no
            ldx         #M_ISFN
            cmp         #IS_FN
            beq         @no
            ldx         #M_ISBUF
@no:
            txa
            jmp         no_f
@const:
            iny                                             ; S_VAL
            lda         (p2),y
            sta         tv
            iny
            lda         (p2),y
            sta         tv + 1
            iny
            lda         (p2),y
            sta         t0
            lda         #OP_NUM
            jmp         pnode

; .A: a variable.  OUT: p1 it
var_at:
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
; Is the variable p1's loop still going, or is it in none?  OUT: C = 1 if so.  Modifies: .X, .Y
on:
            ldy         #V_BLOCK
            lda         (p1),y
            ldx         inblocks
:
            cmp         blocks - 1,x
            beq         @rts
            dex
            bne         :-
            clc
@rts:
            rts

; A form in another: its bracket the last token
subform:
            jsr         at_t
            lda         deep
            cmp         #MAXDEEP
            bcc         :+
            NO          M_DEEP
:
            ENTER       F_KEEPS
            lda         deep
            sta         f_d
            inc         deep
            bra         form_go
; A form, its bracket read and its line in mline.  OUT: .A, .X its node
form:
            ENTER       F_KEEPS
            lda         deep
            sta         f_d
form_go:
            MOVR        f_o, mline
            jsr         next
            cmp         #TK_NAME
            beq         :+
            jsr         at_o
            NO          M_FNNAME
:
            MOVR        f_h, tv
            ldy         #S_WORD
            lda         (f_h),y
            beq         @name
            cmp         #W_T
            bcs         @name
            sta         f_w
            tax
            lda         w_how,x
            bpl         @plain
            asl
            tax
            lda         konst                               ; (No variables in a number for the unit)
            beq         :+
            cpx         #2 * WF_VARS
            bcs         :+
            jsr         at_o
            lda         konst
            jmp         no_0
:
            jmp         (w_forms,x)
@plain:
            jmp         plain
@name:
            ldy         #S_IS
            lda         (f_h),y
            cmp         #IS_FN
            beq         @call
            cmp         #IS_BUF
            bne         @no
            iny
            lda         (f_h),y
            sta         f_b
            jmp         byte_of
@no:
            MOVR        mn, f_h
            jsr         at_o
            NO          M_CANTUSE
@call:
            iny
            lda         (f_h),y
            sta         f_b
            jsr         rest
            lda         f_b
            jsr         fget
            lda         f_n + 1
            bne         :+
            lda         f_n
            cmp         cg + F_NARGS
            beq         @good
:
            MOVR        mn, f_h
            lda         cg + F_NARGS
            sta         me
            stz         me + 1
            jsr         at_o
            NO          M_TAKES
@good:
            lda         f_b
            sta         tv
            lda         #OP_CALL
            bra         of_list
; A node of the form's parts: .A its op, tv its number's first byte
of_list0:
            stz         tv
of_list:
            stz         tv + 1
            stz         t0
            tax
            jsr         at_o
            txa
            jsr         pnode
            LDAX        f_list
            jsr         with_kids
form_out:                                                   ; .A, .X what the form is
            ldy         f_d
            sty         deep
            jmp         leave

; The things up to the form's end: a list from f_list, f_n of them
rest:
            stz         f_list
            stz         f_list + 1
            stz         f_n
            stz         f_n + 1
rest_on:                                                    ; (More of them)
            jsr         look
            bne         @more
            lda         tv
            cmp         #')'
            bne         @more
            jmp         next
@more:
            jsr         expr
            jsr         list_add
            bra         rest_on
; The node .A, .X at the list's end
list_add:
            STAX        np
            ldy         #N_NEXT
            lda         #0
            sta         (np),y
            iny
            sta         (np),y
            inc         f_n
            bne         :+
            inc         f_n + 1
:
            lda         f_list + 1
            bne         :+
            MOVR        f_list, np
            bra         @last
:
            lda         np + 1
            sta         (f_last),y
            dey
            lda         np
            sta         (f_last),y
@last:
            MOVR        f_last, np
            rts
; f_n from .A to .Y, or it's said
count:
            sty         t1
            sta         t2
            lda         f_n + 1
            bne         @many
            lda         f_n
            cmp         t2
            bcc         @few
            cmp         t1
            beq         :+
            bcs         @many
:
            rts
@few:
            ldx         #M_FEW
            bra         @no
@many:
            ldx         #M_MANY
@no:
            jsr         at_o
            MOVR        mn, f_h
            txa
            jmp         no_f

; ---- The words made of their parts and no more
plain:
            jsr         rest
            ldx         f_w
            lda         w_max,x
            tay
            lda         w_min,x
            jsr         count
            jsr         at_o
            MOVR        w_a, f_list
            ldy         #N_NEXT                             ; (The second, if there is one)
            lda         (w_a),y
            sta         w_b
            iny
            lda         (w_a),y
            sta         w_b + 1
            ldx         f_w
            lda         w_how,x
            sta         w_op
            cmp         #PL_ONES
            bcs         @special
            cmp         #OP_DO
            beq         @do
            cmp         #OP_LT
            bcs         @node
            cmp         #OP_ADD
            bcc         @node
            cmp         #OP_QUOT
            bcc         @chain
            jsr         two
            jmp         form_out
@node:
            jmp         of_list0
@do:                                                        ; (do x): x
            lda         w_b + 1
            beq         @one
            lda         #OP_DO
            bra         @node
@chain:                                                     ; + and so on: two at a time from the first
            cmp         #OP_SUB
            bne         :+
            lda         w_b + 1
            bne         :+
            MOVR        w_b, w_a                            ; (- x): 0 - x
            lda         #0
            jsr         k_node
            STAX        w_a
            jsr         two
            jmp         form_out
:
            lda         w_b + 1
            beq         @one
@each:
            ldy         #N_NEXT
            lda         (w_b),y
            sta         f_x
            iny
            lda         (w_b),y
            sta         f_x + 1
            ldx         f_w
            lda         w_how,x
            sta         w_op
            jsr         two
            STAX        w_a
            MOVR        w_b, f_x
            lda         w_b + 1
            bne         @each
@one:
            LDAX        w_a
            jmp         form_out
@special:
            sec
            sbc         #PL_ONES
            asl
            tax
            jmp         (@to,x)
@to:        .word       @inc, @dec, @lo, @hi, @ne, @zero, @one1, @pos, @neg
@inc:
            lda         #OP_ADD
            bra         :+
@dec:
            lda         #OP_SUB
:
            sta         w_op
            lda         #1
            bra         @with
@lo:
            lda         #OP_AND
            sta         w_op
            lda         #255
@with:
            jsr         k_node
            STAX        w_b
            jsr         two
            jmp         form_out
@hi:
            lda         #OP_SHR
            sta         w_op
            lda         #8
            jsr         k_node
            STAX        w_b
            jsr         two
            STAX        w_a
            bra         @lo
@ne:
            lda         #OP_EQ
            jsr         pair_node
            STAX        w_a
            stz         w_b + 1
            lda         #OP_NOT
            bra         @pair
@zero:
            lda         #0
            ldx         #OP_EQ
            bra         @test
@one1:
            lda         #1
            ldx         #OP_EQ
            bra         @test
@pos:
            lda         #0
            ldx         #OP_GT
            bra         @test
@neg:
            lda         #0
            ldx         #OP_LT
@test:
            stx         w_op
            jsr         k_node
            STAX        w_b
            lda         w_op
@pair:
            jsr         pair_node
            jmp         form_out

; A number's node: .A (0 to 255), at mline
k_node:
            sta         tv
            stz         tv + 1
            stz         t0
k_node3:
            lda         #OP_NUM
            jmp         pnode
; A node .A of w_a and w_b (none, if its high byte is 0)
pair_node:
            stz         tv
            stz         tv + 1
            stz         t0
            jsr         pnode
            ldy         #N_NEXT
            lda         w_b
            sta         (w_a),y
            iny
            lda         w_b + 1
            sta         (w_a),y
            beq         :+
            lda         #0
            sta         (w_b),y
            dey
            sta         (w_b),y
:
            LDAX        w_a
            jmp         with_kids

; Two numbers' sum and so on (w_op, of w_a and w_b): worked out now if both are known; else, where either way is the same, the one
; known second; a known one taken away added, a product by 2, 4 ... a shift.  OUT: .A, .X the node
two:
            lda         (w_b)
            bne         @asked
            jsr         w_yval
            lda         w_op                                ; A known second: one that can't be?
            cmp         #OP_QUOT
            beq         :+
            cmp         #OP_REM
            bne         :++
:
            lda         w_y
            ora         w_y + 1
            ora         w_y + 2
            bne         @second
            NO          M_DIV0
:
            cmp         #OP_SHL
            beq         :+
            cmp         #OP_SHR
            bne         @second
:
            lda         w_y + 1
            ora         w_y + 2
            bne         @shift
            lda         w_y
            cmp         #16
            bcc         @second
@shift:
            NO          M_SHIFT
@second:
            lda         (w_a)
            bne         @some
            jmp         fold
@asked:
            lda         (w_a)                               ; Only the first known: the second, if it may be
            bne         @plain
            ldx         w_op
            cpx         #OP_SUB
            beq         @plain
            cpx         #OP_QUOT
            bcs         @plain
            LDAX        w_a
            ldy         w_b
            sty         w_a
            ldy         w_b + 1
            sty         w_a + 1
            STAX        w_b
            jsr         w_yval
@some:
            lda         w_op
            cmp         #OP_SUB
            beq         @sub
            cmp         #OP_MUL
            beq         @mul
@plain:
            lda         w_op
            jmp         pair_node
@sub:                                                       ; -32767 to 32767: its opposite, added
            lda         w_y + 2
            bmi         :+
            lda         w_y + 1
            bmi         @plain
            bra         @minus
:
            lda         w_y + 1
            cmp         #$80
            bne         @minus
            lda         w_y
            beq         @plain
@minus:
            sec
            lda         #0
            sbc         w_y
            sta         tv
            lda         #0
            sbc         w_y + 1
            sta         tv + 1
            lda         #0
            sbc         w_y + 2
            sta         t0
            lda         #OP_ADD
            sta         w_op
            jsr         k_node3
            STAX        w_b
            bra         @plain
@mul:                                                       ; A power of 2?
            lda         w_y + 2
            bne         @plain
            lda         w_y
            ora         w_y + 1
            beq         @plain
            ldx         #0
:
            lsr         w_y + 1
            ror         w_y
            bcs         :+
            inx
            bra         :-
:
            lda         w_y
            ora         w_y + 1
            bne         @plain
            lda         #OP_SHL
            sta         w_op
            txa
            jsr         k_node
            STAX        w_b
            bra         @plain
; The second's number, and the first's
w_yval:
            ldy         #N_V
            lda         (w_b),y
            sta         w_y
            iny
            lda         (w_b),y
            sta         w_y + 1
            iny
            lda         (w_b),y
            sta         w_y + 2
            rts
w_xval:
            ldy         #N_V
            lda         (w_a),y
            sta         w_x
            iny
            lda         (w_a),y
            sta         w_x + 1
            iny
            lda         (w_a),y
            sta         w_x + 2
            rts

; Both known: a number node of what w_op makes of them
fold:
            jsr         w_xval
            lda         w_op
            sec
            sbc         #OP_ADD
            asl
            tax
            jmp         (@to,x)
@to:        .word       @add, @sub, @mul, @and, @or, @xor, @min, @max, @quot, @rem, @shl, @shr
@add:
            clc
            ldx         #0
            ldy         #3
:
            lda         w_x,x
            adc         w_y,x
            sta         w_x,x
            inx
            dey
            bne         :-
            jmp         @made
@sub:
            jsr         w_less
            ldx         #2
:
            lda         w_d,x
            sta         w_x,x
            dex
            bpl         :-
            jmp         @made
@and:
            ldx         #2
:
            lda         w_x,x
            and         w_y,x
            sta         w_x,x
            dex
            bpl         :-
            jmp         @made
@or:
            ldx         #2
:
            lda         w_x,x
            ora         w_y,x
            sta         w_x,x
            dex
            bpl         :-
            jmp         @made
@xor:
            ldx         #2
:
            lda         w_x,x
            eor         w_y,x
            sta         w_x,x
            dex
            bpl         :-
            jmp         @made
@min:
            jsr         w_less
            jmi         @made
            bra         @isy
@max:
            jsr         w_less
            jpl         @made
@isy:
            ldx         #2
:
            lda         w_y,x
            sta         w_x,x
            dex
            bpl         :-
            bra         @made
@mul:
            jsr         w_signs
            jsr         mul32
            lda         w_p + 2
            ora         w_p + 3
            jne         @past
            bra         @signed
@quot:
            jsr         w_signs
            jsr         div16
            bra         @signed
@rem:                                                       ; (The first's sign)
            lda         w_x + 2
            pha
            jsr         w_signs
            jsr         div16
            pla
            sta         w_neg
            MOVR        w_p, w_r
            bra         @signed
@shl:
            lda         w_y
            pha
            stz         w_y
            jsr         w_signs
            MOVR        w_p, w_x
            pla
            tax
            beq         @signed
:
            asl         w_p
            rol         w_p + 1
            bcs         @past
            dex
            bne         :-
; w_p, and w_neg its sign
@signed:
            MOVR        w_x, w_p
            stz         w_x + 2
            bit         w_neg
            bpl         @made
            jsr         w_xneg
            bra         @made
@shr:
            ldx         w_y
            beq         @made
:
            lda         w_x + 2
            asl
            ror         w_x + 2
            ror         w_x + 1
            ror         w_x
            dex
            bne         :-
@made:                                                      ; w_x, -32768 to 65535?
            lda         w_x + 2
            beq         @good
            cmp         #$FF
            bne         @past
            lda         w_x + 1
            bpl         @past
@good:
            MOVR        tv, w_x
            lda         w_x + 2
            sta         t0
            jmp         k_node3
@past:
            NO          M_PAST
; w_d = w_x - w_y, and N its sign
w_less:
            sec
            lda         w_x
            sbc         w_y
            sta         w_d
            lda         w_x + 1
            sbc         w_y + 1
            sta         w_d + 1
            lda         w_x + 2
            sbc         w_y + 2
            sta         w_d + 2
            rts
; Their signs taken off, and w_neg the product's
w_signs:
            lda         w_x + 2
            eor         w_y + 2
            sta         w_neg
            bit         w_y + 2
            bpl         :+
            ldx         #w_y
            jsr         w_xneg1
:
            bit         w_x + 2
            bmi         w_xneg
            rts
w_xneg:
            ldx         #w_x
w_xneg1:
            sec
            lda         #0
            sbc         0,x
            sta         0,x
            lda         #0
            sbc         1,x
            sta         1,x
            lda         #0
            sbc         2,x
            sta         2,x
            rts
.bss
w_d:        .res        3
w_neg:      .res        1
w_p:        .res        4
w_r:        .res        2
.code
; w_p = w_x * w_y (16 bits each, 32)
mul32:
            stz         w_p + 2
            stz         w_p + 3
            ldx         #16
@bit:
            lsr         w_y + 1
            ror         w_y
            bcc         :+
            clc
            lda         w_p + 2
            adc         w_x
            sta         w_p + 2
            lda         w_p + 3
            adc         w_x + 1
            sta         w_p + 3
:
            ror         w_p + 3
            ror         w_p + 2
            ror         w_p + 1
            ror         w_p
            dex
            bne         @bit
            rts
; w_p = w_x / w_y, w_r what's left (16 bits)
div16:
            MOVR        w_p, w_x
            stz         w_r
            stz         w_r + 1
            ldx         #16
@bit:
            asl         w_p
            rol         w_p + 1
            rol         w_r
            rol         w_r + 1
            bcs         @take
            lda         w_r
            cmp         w_y
            lda         w_r + 1
            sbc         w_y + 1
            bcc         @on
@take:
            sec
            lda         w_r
            sbc         w_y
            sta         w_r
            lda         w_r + 1
            sbc         w_y + 1
            sta         w_r + 1
            inc         w_p
@on:
            dex
            bne         @bit
            rts

; ---- The forms with a way of their own (w_forms).  A buffer's name, as a word's argument.  OUT: .A it
buf_arg:
            jsr         next
            jsr         at_t
            lda         tk
            cmp         #TK_NAME
            bne         @not
            MOVR        p1, tv
            MOVR        mn, tv
            ldy         #S_IS
            lda         (p1),y
            cmp         #IS_BUF
            bne         @isnt
            iny
            lda         (p1),y
            rts
@isnt:
            NO          M_NOTBUF
@not:
            MOVR        mn, f_h
            NO          M_WANTSBUF

; A place known now in a buffer: .A bytes (0: 256) from np's number have to be in buffer .X
within:
            sta         t1
            stz         t2
            cmp         #0
            bne         :+
            inc         t2
:
            phx
            txa
            jsr         buf_at
            stz         tv                                  ; (One that isn't known: they have to fit at least)
            stz         tv + 1
            stz         t0
            lda         (np)
            bne         :+
            jsr         n_value
:
            bit         t0
            bmi         @out
            clc                                             ; t1, t2 and t0: its end
            lda         t1
            adc         tv
            sta         t1
            lda         t2
            adc         tv + 1
            sta         t2
            lda         #0
            adc         t0
            sta         t0
            bne         @past
            ldy         #B_N
            lda         (p1),y
            cmp         t1
            iny
            lda         (p1),y
            sbc         t2
            bcs         @good
@past:                                                      ; (Its last is what's said)
            sec
            lda         t1
            sbc         #1
            sta         tv
            lda         t2
            sbc         #0
            sta         tv + 1
            lda         t0
            sbc         #0
            sta         t0
@out:
            MOVR        md, tv
            lda         t0
            sta         md + 2
            pla
            jsr         say_buf
            jsr         at_o
            lda         #M_OUTSIDE | M_MD
            jmp         no_f
@good:
            plx
            rts
; The first, second and third of the list to np
first:
            MOVR        np, f_list
            rts
third:
            jsr         second
            bra         :+
second:
            jsr         first
:
            ldy         #N_NEXT
            lda         (np),y
            tax
            iny
            lda         (np),y
            stx         np
            sta         np + 1
            rts

get_form:
            jsr         buf_arg
            sta         f_b
byte_of:
            jsr         rest
            lda         f_n + 1
            bne         @no
            lda         f_n
            cmp         #1
            bne         @no
            jsr         first
            lda         #1
            ldx         f_b
            jsr         within
            lda         #OP_GET
            bra         of_buf
@no:
            lda         f_b
            jsr         say_buf
            jsr         at_o
            NO          M_BYTEOFIT
of_buf:
            ldx         f_b
            stx         tv
            jmp         of_list
len_form:
            jsr         buf_arg
            sta         f_b
            jsr         rest
            lda         #0
            tay
            jsr         count
            jsr         at_o
            jsr         buf_n
            jsr         k_node3
            jmp         form_out
; f_b's size to tv and t0
buf_n:
            lda         f_b
            jsr         buf_at
            ldy         #B_N
            lda         (p1),y
            sta         tv
            iny
            lda         (p1),y
            sta         tv + 1
            stz         t0
            rts
put_form:
            jsr         buf_arg
            sta         f_b
            jsr         rest
            lda         #2
            tay
            jsr         count
            jsr         first
            lda         #1
            ldx         f_b
            jsr         within
            lda         #OP_PUT
            bra         of_buf
; How many bytes: np's number, known now, 1 to 256.  OUT: .A it (0: 256)
many:
            lda         (np)
            bne         @no
            jsr         n_value
            lda         t0
            bne         @no
            lda         tv + 1
            beq         :+
            cmp         #1
            bne         @no
            lda         tv
            bne         @no
            rts
:
            lda         tv
            beq         @no
            rts
@no:
            jsr         at_o
            NO          M_HOWMANY
fill_form:
            jsr         buf_arg
            sta         f_b
            jsr         rest
            lda         f_n + 1
            bne         :+
            lda         f_n
            cmp         #1
            beq         @all
:
            lda         #3
            tay
            jsr         count
            jsr         third
            jsr         many
            pha
            jsr         second
            pla
            ldx         f_b
            jsr         within
@all:
            lda         #OP_FILL
            jmp         of_buf
copy_form:
            jsr         buf_arg
            sta         f_b
            jsr         list1
            jsr         buf_arg
            sta         f_c
            jsr         rest_on
            lda         #3
            tay
            jsr         count
            jsr         third
            jsr         many
            pha
            jsr         first
            pla
            pha
            ldx         f_b
            jsr         within
            jsr         second
            pla
            ldx         f_c
            jsr         within
            lda         f_b
            cmp         f_c
            bne         :+
            jsr         first
            lda         (np)
            bne         @no
            jsr         second
            lda         (np)
            bne         @no
:
            ldx         f_b
            stx         tv
            stz         tv + 1
            lda         f_c
            sta         t0
            jsr         at_o
            lda         #OP_COPY
            jsr         pnode
            LDAX        f_list
            jsr         with_kids
            jmp         form_out
@no:
            jsr         at_o
            NO          M_INSIDE
; A list of one thing, which is next
list1:
            stz         f_list
            stz         f_list + 1
            stz         f_n
            stz         f_n + 1
            jsr         expr
            jmp         list_add
fdread_form:
            lda         #OP_FDREAD
            bra         :+
fdwrite_form:
            lda         #OP_FDWRITE
:
            sta         f_v
            jsr         list1
            jsr         buf_arg
            sta         f_b
            jsr         rest_on
            lda         f_n + 1
            bne         :+
            lda         f_n
            cmp         #1
            bne         :+
            jsr         at_o                                ; (All of it)
            lda         #0
            jsr         k_node
            jsr         list_add
            jsr         at_o
            jsr         buf_n
            jsr         k_node3
            jsr         list_add
:
            lda         #3
            tay
            jsr         count
            jsr         third                               ; Both known: in it?
            lda         (np)
            bne         @good
            jsr         n_value
            LDAX        tv
            STAX        w_y
            lda         t0
            sta         w_y + 2
            jsr         second
            lda         (np)
            bne         @good
            jsr         n_value
            clc
            lda         tv
            adc         w_y
            sta         w_x
            lda         tv + 1
            adc         w_y + 1
            sta         w_x + 1
            lda         t0
            adc         w_y + 2
            sta         w_x + 2
            lda         t0
            ora         w_y + 2
            bmi         @out
            lda         w_x + 2
            bne         @out
            jsr         buf_n
            lda         tv
            cmp         w_x
            lda         tv + 1
            sbc         w_x + 1
            bcs         @good
@out:
            sec
            lda         w_x
            sbc         #1
            sta         md
            lda         w_x + 1
            sbc         #0
            sta         md + 1
            lda         w_x + 2
            sbc         #0
            sta         md + 2
            lda         f_b
            jsr         say_buf
            jsr         at_o
            lda         #M_OUTSIDE | M_MD
            jmp         no_f
@good:
            lda         f_v
            jmp         of_buf

; ---- Variables.  The one the token read is, made if it's new: .X: <> 0: a loop's.  .Y: 0: only named (byte); else it's given a number,
; and known from now in the loop it's in.  OUT: .A which, p1 it
variable:
            stx         t1
            sty         t2
            jsr         at_t
            MOVR        p2, tv
            MOVR        mn, tv
            ldy         #S_WORD
            lda         (p2),y
            ldx         #M_VARVALUE
            cmp         #W_T
            beq         @no
            cmp         #W_NIL
            beq         @no
            iny
            lda         (p2),y
            ldx         #M_VARFN
            cmp         #IS_FN
            beq         @no
            ldx         #M_VARBUF
            cmp         #IS_BUF
            beq         @no
            ldy         #S_VAR
            lda         (p2),y
            bpl         @have
            lda         nvars
            cmp         #MAXVAR
            bcc         @new
            ldx         #M_VARS
@no:
            txa
            jmp         no_f
@new:
            inc         nvars
            sta         (p2),y
            pha
            jsr         var_at
            lda         p2
            sta         (p1)
            ldy         #1
            lda         p2 + 1
            sta         (p1),y
            ldy         #V_FLAGS
            lda         #0
            sta         (p1),y
            ldy         #V_LINE
            lda         tl
            sta         (p1),y
            iny
            lda         tl + 1
            sta         (p1),y
            pla
@have:
            pha
            jsr         var_at
            lda         t2
            beq         @done
            ldx         inblocks
            lda         blocks - 1,x
            ldy         #V_BLOCK
            sta         (p1),y
            dey
            lda         (p1),y
            and         #VF_BYTE
            ora         #VF_SET
            ldx         t1
            beq         :+
            ora         #VF_LOOP
:
            sta         (p1),y
@done:
            pla
            rts

byte_form:
            lda         #M_BYTEFORM
            ldx         #1
            jsr         name_list
            LDR         p1, nl_at
            jsr         seek
@name:
            jsr         next
            beq         @end
            ldx         #0
            ldy         #0
            jsr         variable
            ldy         #V_FLAGS
            lda         (p1),y
            ora         #VF_BYTE
            sta         (p1),y
            bra         @name
@end:
            lda         #M_BYTEFORM
            jsr         close
            jsr         at_o
            stz         tv
            stz         tv + 1
            stz         t0
            lda         #OP_NOP
            jsr         pnode
            jmp         form_out

; The variable a set is of: a name, or a list of one.  OUT: f_x its symbol, and its line in t_line
target:
            jsr         next
            bne         :+
            lda         tv
            cmp         #'{'
            bne         @no
            jsr         next
            cmp         #TK_NAME
            bne         @no
            jsr         @keep
            jsr         next
            bne         @no
            lda         tv
            cmp         #')'
            bne         @no
            rts
:
            cmp         #TK_NAME
            bne         @no
@keep:
            MOVR        f_x, tv
            lda         tl
            sta         f_b                                 ; (Its line: f_b and f_c)
            lda         tl + 1
            sta         f_c
            rts
@no:
            jsr         at_o
            MOVR        mn, f_h
            NO          M_SETFORM
; f_x a variable that's known here?  OUT: C = 1 if so: .A which, p1 it
known:
            ldy         #S_VAR
            lda         (f_x),y
            bmi         @no
            pha
            jsr         var_at
            pla
            tax
            ldy         #V_FLAGS
            lda         (p1),y
            bpl         @no
            phx
            jsr         on
            pla
            rts
@no:
            clc
            rts
set_form:
            jsr         target
            jsr         rest
            lda         #1
            tay
            jsr         count
            jsr         known
            bcc         @new
            jsr         no_loop
            ldx         inblocks
            lda         blocks - 1,x
            ldy         #V_BLOCK
            cmp         (p1),y
            beq         @new
            MOVR        mn, f_x
            jsr         at_o
            NO          M_SETOUT
@new:
            MOVR        tv, f_x
            lda         f_b
            sta         tl
            lda         f_c
            sta         tl + 1
            ldx         #0
            ldy         #1
            jsr         variable
            bra         of_set
set1_form:
            jsr         target
            jsr         rest
            lda         #1
            tay
            jsr         count
            jsr         known
            bcs         :+
            MOVR        mn, f_x
            jsr         at_o
            NO          M_NOVAR
:
            jsr         no_loop
of_set:
            sta         tv
            lda         #OP_SET
            jmp         of_list
; The variable p1, if it's a loop's: said.  Keeps .A
no_loop:
            pha
            ldy         #V_FLAGS
            lda         (p1),y
            and         #VF_LOOP
            bne         :+
            pla
            rts
:
            MOVR        mn, f_x
            jsr         at_o
            NO          M_LOOPS
dotimes_form:
            jsr         next
            bne         @no
            lda         tv
            cmp         #'{'
            bne         @no
            jsr         next
            cmp         #TK_NAME
            bne         @no
            MOVR        f_x, tv
            lda         tl
            sta         f_b
            lda         tl + 1
            sta         f_c
            jsr         list1
            jsr         next
            bne         @no
            lda         tv
            cmp         #')'
            beq         :+
@no:
            jsr         at_o
            NO          M_DOTIMES
:
            jsr         known
            bcc         :+
            MOVR        mn, f_x
            jsr         at_o
            NO          M_INUSE
:
            lda         nblocks
            inc
            bne         :+
            jsr         at_o
            NO          M_LONG
:
            sta         nblocks
            ldx         inblocks
            sta         blocks,x
            inc         inblocks
            MOVR        tv, f_x
            lda         f_b
            sta         tl
            lda         f_c
            sta         tl + 1
            ldx         #1
            ldy         #1
            jsr         variable
            sta         f_v
            jsr         rest_on
            lda         #2                                  ; (With how many times)
            ldy         #100
            jsr         count
            dec         inblocks
            lda         f_v
            sta         tv
            lda         #OP_DOTIMES
            jmp         of_list

; ---- The words: each one's letters, its number the place it's at from 1; and what it's made of: an op, one of PL_* (1+, say: + and a
; 1), or a form above ($80 on); the fewest and the most parts
.rodata
PL_ONES         = OP_COUNT
wn              .set 0
.macro WORD     name, id
.ifnblank id
id              = wn + 1
.endif
wn              .set wn + 1
            .byte       .strlen(name), name
.endmacro
words:
            WORD        "+"
            WORD        "*"
            WORD        "bit-and"
            WORD        "bit-or"
            WORD        "bit-xor"
            WORD        "min"
            WORD        "max"
            WORD        "-"
            WORD        "quot"
            WORD        "rem"
            WORD        "shl"
            WORD        "shr"
            WORD        "1+"
            WORD        "1-"
            WORD        "lo"
            WORD        "hi"
            WORD        "<"
            WORD        ">"
            WORD        "<="
            WORD        ">="
            WORD        "=="
            WORD        "eq"
            WORD        "neq"
            WORD        "!="
            WORD        "<>"
            WORD        "zero?"
            WORD        "one?"
            WORD        "pos?"
            WORD        "neg?"
            WORD        "not"
            WORD        "and"
            WORD        "or"
            WORD        "if", W_IF
            WORD        "do"
            WORD        "while"
            WORD        "dotimes"
            WORD        "set", W_SET
            WORD        "set!"
            WORD        "byte"
            WORD        "peek"
            WORD        "poke"
            WORD        "len"
            WORD        "buffer-get"
            WORD        "buffer-put"
            WORD        "buffer-fill"
            WORD        "buffer-copy"
            WORD        "fd-read"
            WORD        "fd-write"
            WORD        "fd-seek"
            WORD        "t", W_T
            WORD        "nil", W_NIL
            WORD        "native", W_NATIVE
            WORD        "native-buffer", W_BUFFER
            WORD        "native-bank", W_BANK
            WORD        "native-export", W_EXPORT
            WORD        "def", W_DEF
            .byte       0
PL_INC          = PL_ONES
PL_DEC          = PL_ONES + 1
PL_LO           = PL_ONES + 2
PL_HI           = PL_ONES + 3
PL_NE           = PL_ONES + 4
PL_ZERO         = PL_ONES + 5
PL_ONE          = PL_ONES + 6
PL_POS          = PL_ONES + 7
PL_NEG          = PL_ONES + 8
.assert     PL_NEG < $80, error, "w_how: too many"
WF_VARS         = 4             ; (The forms before this one are of variables)
w_forms:    .word       dotimes_form, set_form, set1_form, byte_form, len_form, get_form, put_form, fill_form, copy_form, fdread_form, fdwrite_form
w_how       = * - 1
            .byte       OP_ADD, OP_MUL, OP_AND, OP_OR, OP_XOR, OP_MIN, OP_MAX, OP_SUB, OP_QUOT, OP_REM, OP_SHL, OP_SHR
            .byte       PL_INC, PL_DEC, PL_LO, PL_HI, OP_LT, OP_GT, OP_LE, OP_GE, OP_EQ, OP_EQ, PL_NE, PL_NE, PL_NE
            .byte       PL_ZERO, PL_ONE, PL_POS, PL_NEG, OP_NOT, OP_LAND, OP_LOR, OP_IF, OP_DO, OP_WHILE
            .byte       $80, $81, $82, $83, OP_PEEK, OP_POKE, $84, $85, $86, $87, $88, $89, $8A, OP_FDSEEK
.assert     * - w_how = W_T, error, "w_how: one for each word"
w_min       = * - 1
            .byte       1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2
            .byte       1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2
            .byte       1, 1, 1, 1, 1, 1, 1, 2, 1, 2
            .byte       0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0, 2
w_max       = * - 1
            .byte       32, 32, 32, 32, 32, 32, 32, 32, 2, 2, 2, 2
            .byte       1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2
            .byte       1, 1, 1, 1, 1, 255, 255, 3, 255, 255
            .byte       0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0, 2
.code
