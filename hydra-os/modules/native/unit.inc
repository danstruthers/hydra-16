; ****************************************************************************
; unit.inc - a unit: the forms at a file's top, the buffers' places and the functions noted; then each function compiled, those it
; calls first, and put at its bank's end.  native.js's Unit, and nativegen.js's compile and make.  native.s has it

.bss
o_line:     .res        2                                   ; A top form's bracket's line
nl_m:       .res        1                                   ; name_list's: what's said ...
nl_min:     .res        1                                   ;   the fewest ...
nl_n:       .res        1                                   ;   how many there are ...
nl_at:      .res        3                                   ;   and where the first is
v_at:       .res        3                                   ; Another place among the tokens
d_sym:      .res        2                                   ; define's: the name ...
d_was:      .res        1                                   ;   and what it was: IS_* ...
d_wasv:     .res        1                                   ;   and which
b_n:        .res        2                                   ; A buffer's size
b_at:       .res        2                                   ;   and place
b_left:     .res        2                                   ;   and its list's room
v_deep:     .res        1                                   ; visit's: the brackets it's in
ends_lo:    .res        2                                   ; What a function gives (kind.inc's ends)
ends_hi:    .res        2
ends_r:     .res        1
same:       .res        1                                   ; <> 0: in the place of the one before it

.code
; { name ... }: .A what's said if it isn't there (M_*), .X the fewest.  OUT: nl_at, nl_n
name_list:
            sta         nl_m
            stx         nl_min
            stz         nl_n
            jsr         next
            jsr         at_t
            lda         tk
            bne         @no
            lda         tv
            cmp         #'{'
            beq         :+
            cmp         #'['
            bne         @no
:
            LDR         p1, nl_at
            jsr         tell
@name:
            jsr         next
            beq         @end
            cmp         #TK_NAME
            bne         @here
            inc         nl_n
            bne         @name
            dec         nl_n
            bra         @name
@end:
            lda         tv
            cmp         #')'
            bne         @here
            lda         nl_n
            cmp         nl_min
            bcc         @no
            rts
@here:
            jsr         at_t
@no:
            lda         nl_m
            jmp         no_0
; The form's end, or it's said (.A: M_*)
close:
            pha
            jsr         next
            bne         @no
            lda         tv
            cmp         #')'
            bne         @no
            pla
            rts
@no:
            jsr         at_t
            pla
            jmp         no_0
at_top:
            MOVR        mline, o_line
            rts

; ---- The files' forms in turn, and then the functions
unit:
            jsr         to_start
            stz         exports
@form:
            jsr         next
            bne         @not
            lda         tv
            cmp         #TM_END
            beq         @all
            cmp         #TM_FILE
            bne         :+
            lda         tv + 1
            sta         file
            bra         @form
:
            cmp         #'('
            bne         @not
            MOVR        o_line, tl
            jsr         next
            cmp         #TK_NAME
            bne         @not1
            MOVR        p1, tv
            ldy         #S_WORD
            lda         (p1),y
            cmp         #W_NATIVE
            bcc         @not1
            sbc         #W_NATIVE
            asl
            tax
            jsr         @do
            bra         @form
@do:
            jmp         (@to,x)
@to:        .word       fn_form, buffer_form, bank_form, export_form, def_form
@not:
            MOVR        o_line, tl
@not1:
            jsr         at_top
            NO0         M_TOP
@all:
            lda         exports
            beq         @functions
            jsr         export_all
@functions:                                                 ; Those an ordinary function can call ...
            lda         nfns
            beq         @none
@pub:
            dec
            pha
            sta         cfn
            jsr         fget
            lda         cg + F_FLAGS
            and         #FF_DONE
            bne         @next
            lda         exports
            beq         :+
            lda         opts
            and         #O_INC
            beq         @next
:
            lda         cg + F_FLAGS
            ora         #FF_PUB
            jsr         set_flags
@next:
            pla
            bne         @pub
            sta         cfn                                 ; ... and each compiled (0 on)
@fn:
            lda         cfn
            pha
            jsr         fget
            lda         cg + F_FLAGS
            and         #FF_DONE
            bne         :+
            pla
            pha
            jsr         visit
:
            pla
            inc
            sta         cfn
            cmp         nfns
            bcc         @fn
@none:
            rts
; cfn's flags: .A
set_flags:
            pha
            lda         cfn
            jsr         f_at
            pla
            ldy         #F_FLAGS
            sta         (p1),y
            jmp         f_done
to_start:
            LDR         tp, $8000
            stz         tb
            rts
; The names of (native-export ...), in all the files: each a function
export_all:
            jsr         to_start
@form:
            jsr         next
            bne         @form                               ; (Words of a form are passed over, its brackets too)
            lda         tv
            cmp         #TM_END
            beq         @done
            cmp         #TM_FILE
            bne         :+
            lda         tv + 1
            sta         file
            bra         @form
:
            cmp         #'('
            bne         @form
            jsr         next
            MOVR        p1, tv
            ldy         #S_WORD
            lda         (p1),y
            cmp         #W_EXPORT
            beq         @names
            jsr         to_end
            bra         @form
@names:
            jsr         next
@name:
            jsr         next
            beq         @form
            MOVR        p1, tv
            MOVR        mn, tv
            ldy         #S_IS
            lda         (p1),y
            cmp         #IS_FN
            beq         :+
            jsr         at_t
            NO0         M_NOTFN
:
            iny
            lda         (p1),y
            sta         cfn
            jsr         fget
            lda         cg + F_FLAGS
            ora         #FF_PUB
            jsr         set_flags
            bra         @name
@done:
            rts
; On to the end of what's open, one bracket of it read
to_end:
            lda         #1
            sta         t4
@next:
            jsr         to_mark
            jsr         next
            lda         tv
            cmp         #')'
            beq         :+
            jsr         is_open
            bcc         @next
            inc         t4
            bra         @next
:
            dec         t4
            bne         @next
            rts
; .A: a bracket that opens?  OUT: C = 1 if so
is_open:
            cmp         #'('
            beq         @rts
            cmp         #'{'
            beq         @rts
            cmp         #'['
            beq         @rts
            clc
@rts:
            rts

; (native-bank): what follows is in the next
bank_form:
            lda         #M_BANKFORM
            jsr         close
            lda         cur
            inc
            cmp         noted                               ; (A function for this one, its code not in it yet)
            beq         @on
            dec
            asl
            tax
            lda         #<(HEADCODE + HEADSIZE)             ; (Nothing in this one: it stays)
            cmp         bends,x
            lda         #>(HEADCODE + HEADSIZE)
            sbc         bends + 1,x
            bcs         bank_rts
@on:
            jsr         at_top
; The next bank, at mline
bank_on:
            lda         cur
            inc
            cmp         nbanks
            bcc         :+
            jsr         new_bank
            bcs         bank_no
:
            inc         cur
bank_rts:
            rts
bank_no:
            NO0         M_BANKS
; Another bank, its head in it.  OUT: C = 1 if there are 8
new_bank:
            ldx         nbanks
            cpx         #NBANKS
            bcs         @rts
            jsr         add_bank
            lda         #<(HEADCODE + HEADSIZE - BUF0)
            ldx         #>(HEADCODE + HEADSIZE - BUF0)
            jsr         lay
            ldx         #0
:
            lda         headcode,x
            cpx         #3
            bne         :+
            lda         lbank
:
            jsr         lay1
            inx
            cpx         #<(HEADCODE + HEADSIZE - BUF0)
            bne         :--
            clc
@rts:
            rts
.assert     HEADCODE + HEADSIZE - BUF0 < 256, error, "new_bank: a bank's head is a page at most"
; A bank in the tables, with nothing in it: lbank
add_bank:
            ldx         nbanks
            jsr         bank
            sta         images,x
            stx         lbank
            inc         nbanks
            txa
            asl
            tax
            lda         #<BUF0
            sta         bends,x
            lda         #>BUF0
            sta         bends + 1,x
            rts

; (native-export {name ...}): looked at again once all the functions are known
export_form:
            lda         #M_EXPORTFORM
            ldx         #1
            jsr         name_list
            inc         exports
            bne         :+
            dec         exports
:
            lda         #M_EXPORTFORM
            jmp         close

; (def {name ...} number ...)
def_form:
            lda         #M_DEFFORM
            ldx         #1
            jsr         name_list
@name:
            LDR         p1, v_at
            jsr         tell
            LDR         p1, nl_at
            jsr         seek
            jsr         next
            beq         @done
            MOVR        d_sym, tv
            lda         tl
            pha
            lda         tl + 1
            pha
            LDR         p1, nl_at
            jsr         tell
            LDR         p1, v_at
            jsr         seek
            lda         #M_DEFFORM
            jsr         number_now
            pla
            sta         mline + 1
            pla
            sta         mline
            jsr         constant
            bra         @name
@done:
            LDR         p1, v_at
            jsr         seek
            lda         #M_DEFFORM
            jmp         close
; d_sym a name for tv and t0, at mline
constant:
            MOVR        p2, d_sym
            lda         opts
            and         #O_INC
            beq         @new
            ldy         #S_IS
            lda         (p2),y
            cmp         #IS_CONST
            beq         const_val
@new:
            lda         #IS_CONST
            ldx         #0
            jsr         define
            lda         nconsts
            cmp         #MAXCONST
            bcc         const_add
            NO0         M_CONSTS
const_add:
            asl
            tax
            lda         d_sym
            sta         consts,x
            lda         d_sym + 1
            sta         consts + 1,x
            inc         nconsts
            MOVR        p2, d_sym
const_val:
            ldy         #S_VAL
            lda         tv
            sta         (p2),y
            iny
            lda         tv + 1
            sta         (p2),y
            iny
            lda         t0
            sta         (p2),y
            rts
; The name d_sym given a meaning: .A IS_*, .X which; at mline.  OUT: d_was and d_wasv, what it had.  Keeps tv, t0
define:
            sta         t1
            stx         t2
            MOVR        p2, d_sym
            MOVR        mn, d_sym
            ldy         #S_WORD
            lda         (p2),y
            beq         :+
            cmp         #W_NATIVE
            bcs         :+
            NO0         M_ISWORD
:
            iny
            lda         (p2),y
            sta         d_was
            beq         :+
            lda         opts
            and         #O_INC
            bne         :+
            NO0         M_TWICE
:
            lda         t1
            sta         (p2),y
            iny
            lda         (p2),y
            sta         d_wasv
            lda         t2
            sta         (p2),y
            rts

; (native-buffer {name} size [fill])
buffer_form:
            lda         #M_BUFFORM
            ldx         #1
            jsr         name_list
            LDR         p1, v_at
            jsr         tell
            LDR         p1, nl_at
            jsr         seek
            jsr         next
            MOVR        d_sym, tv
            MOVR        mn, tv
            MOVR        b_at, tl                            ; (Its line, for a while)
            jsr         next
            beq         :+
            jsr         at_t
            NO0         M_BUFFORM
:
            LDR         p1, v_at
            jsr         seek
            lda         nbufs
            cmp         #MAXBUF
            bcc         :+
            jsr         at_top
            NO0         M_BUFS
:
            lda         b_at
            pha
            lda         b_at + 1
            pha
            lda         #M_BUFFORM
            jsr         number_now
            MOVR        b_n, tv
            lda         t0
            bne         @size
            lda         b_n
            ora         b_n + 1
            beq         @size
            lda         #<8000
            cmp         b_n
            lda         #>8000
            sbc         b_n + 1
            bcs         :+
@size:
            jsr         at_top
            MOVR        mn, d_sym
            NO0         M_BUFSIZE
:
            clc                                             ; Room for it, and 5 more?
            lda         b_n
            adc         #5
            sta         t1
            lda         b_n + 1
            adc         #0
            sta         t2
            lda         cur
            asl
            tax
            clc
            lda         bends,x
            adc         t1
            sta         t1
            lda         bends + 1,x
            adc         t2
            sta         t2
            lda         #<BEND
            cmp         t1
            lda         #>BEND
            sbc         t2
            bcs         @room
            jsr         at_top
            lda         opts
            and         #O_INC
            bne         :+
            MOVR        mn, d_sym
            lda         cur
            sta         me
            stz         me + 1
            NO0         M_BUFROOM
:
            jsr         bank_on
@room:
            lda         cur                                 ; 4 bytes before it, at an even place
            sta         lbank
            asl
            tax
            lda         bends,x
            sta         lay_at
            and         #1
            ora         #4
            sta         lay_n
            stz         lay_n + 1
            lda         bends + 1,x
            sta         lay_at + 1
            stz         pc_kind
            stz         pc_v
            jsr         skip_on
            MOVR        b_at, lay_at
            jsr         look                                ; What's in it
            bne         @one
            lda         tv
            cmp         #')'
            beq         @zeros
            cmp         #'('
            beq         @one
            jsr         is_open
            bcs         @list
@one:
            jsr         b_byte
            bra         :+
@zeros:
            lda         #0
:
            sta         pc_v
            stz         pc_kind
            MOVR        lay_n, b_n
            jsr         skip_on
            jmp         @named
@list:
            jsr         next
            MOVR        b_left, b_n
@item:
            jsr         look
            bne         :+
            lda         tv
            cmp         #')'
            beq         @rest
:
            jsr         b_byte
            pha
            lda         b_left
            ora         b_left + 1
            bne         :+
            MOVR        mn, d_sym
            MOVR        me, b_n
            NO0         M_LISTLONG
:
            lda         b_left
            bne         :+
            dec         b_left + 1
:
            dec         b_left
            lda         #1
            ldx         #0
            jsr         lay
            pla
            jsr         lay1
            bra         @item
@rest:                                                      ; (Zeros after them)
            jsr         next
            lda         cur
            asl
            tax
            lda         bends,x
            sta         lay_at
            lda         bends + 1,x
            sta         lay_at + 1
            MOVR        lay_n, b_left
            stz         pc_kind
            stz         pc_v
            jsr         skip_on
@named:
            lda         #M_BUFFORM
            jsr         close
            pla
            sta         mline + 1
            pla
            sta         mline
            lda         #IS_BUF
            ldx         nbufs
            jsr         define
            lda         cur
            sta         lbank
            lda         #1                                  ; (New)
; The buffer d_sym, b_n bytes at b_at in lbank; .A: whether it's new
buf_add:
            pha
            lda         nbufs
            jsr         buf_at
            inc         nbufs
            lda         d_sym
            sta         (p1)
            ldy         #1
            lda         d_sym + 1
            sta         (p1),y
            iny
            lda         lbank
            sta         (p1),y
            iny
            lda         b_at
            sta         (p1),y
            iny
            lda         b_at + 1
            sta         (p1),y
            iny
            lda         b_n
            sta         (p1),y
            iny
            lda         b_n + 1
            sta         (p1),y
            iny
            pla
            sta         (p1),y
            rts
; A byte of a buffer's, known now.  OUT: .A
b_byte:
            jsr         look
            lda         tl
            pha
            lda         tl + 1
            pha
            lda         #M_BUFFORM
            jsr         number_now
            pla
            sta         mline + 1
            pla
            sta         mline
            lda         tv + 1
            ora         t0
            bne         :+
            lda         tv
            rts
:
            NO0         M_BUFFORM
; lay_n bytes that are each pc_v (they aren't in the bank here) at lbank's end, lay_at.  OUT: lay_at after them
skip_on:
            jsr         piece
            lda         lbank
            asl
            tax
            clc
            lda         lay_at
            adc         lay_n
            sta         lay_at
            sta         bends,x
            lda         lay_at + 1
            adc         lay_n + 1
            sta         lay_at + 1
            sta         bends + 1,x
            rts

; (native {name argument ...} {body}): noted, and where its tokens are
fn_form:
            lda         #M_FNFORM
            ldx         #1
            jsr         name_list
            LDR         p1, v_at
            jsr         tell
            LDR         p1, nl_at
            jsr         seek
            jsr         next
            MOVR        d_sym, tv
            MOVR        mn, tv
            jsr         at_t
            LDR         p1, v_at
            jsr         seek
            lda         nl_n
            dec
            cmp         #MAXARG + 1
            bcc         :+
            NO0         M_ARGS
:
            sta         cf + F_NARGS
            ldx         #2
:
            lda         nl_at,x
            sta         cf + F_LIST,x
            lda         v_at,x
            sta         cf + F_BODY,x
            dex
            bpl         :-
            jsr         look
            bne         @no
            lda         tv
            cmp         #'{'
            beq         :+
@no:
            NO0         M_FNFORM
:
            MOVR        cf + F_LINE, mline                  ; (Its name's, for a moment)
            jsr         next
            jsr         to_end
            lda         #M_FNFORM
            jsr         close
            MOVR        mline, cf + F_LINE
            lda         nfns
            cmp         #MAXFN
            bcc         :+
            NO0         M_FNS
:
            tax
            lda         #IS_FN
            jsr         define
            MOVR        cf + F_NAME, d_sym
            MOVR        cf + F_LINE, o_line
            lda         cur
            sta         cf + F_BANK
            inc
            sta         noted
            stz         cf + F_FLAGS
            lda         #$FF
            sta         cf + F_ENTRY + 1
            sta         cf + F_BACK
            sta         cf + F_WAS
            lda         file
            sta         cf + F_FILE
            lda         d_was
            cmp         #IS_FN
            bne         :+
            lda         d_wasv                              ; (Beside the one before it: its buffers are there)
            sta         cf + F_WAS
            jsr         fget
            lda         cg + F_BANK
            sta         cf + F_BANK
:
; cf another function, which calls none so far
fn_add:
            lda         nfns
            sta         cfn
            inc         nfns
            jsr         fput
            lda         cfn
            jsr         set_at
            ldy         #31
            lda         #0
:
            sta         (p1),y
            dey
            bpl         :-
            jmp         f_done
; .A: a function.  OUT: p1 those it calls, a bit each, their bank at $8000
set_at:
            jsr         f_at
            lda         fbank
            inc
            sta         $00
            rts
; The function .A, and all it calls, called by cfn too
set_add:
            pha
            jsr         set_at
            MOVR        p2, p1
            lda         cfn
            jsr         set_at
            ldy         #31
:
            lda         (p2),y
            ora         (p1),y
            sta         (p1),y
            dey
            bpl         :-
            pla
            jsr         bit_of
            ora         (p1),y
            sta         (p1),y
            jmp         f_done
; .A's bit: .A, in the byte .Y.  Keeps .X
bit_of:
            pha
            lsr
            lsr
            lsr
            tay
            pla
            phx
            and         #7
            tax
            lda         bits,x
            plx
            rts
bits:       .byte       1, 2, 4, 8, 16, 32, 64, 128
; Does the function .X call .A?  OUT: Z = 0 if so.  Keeps .X
calls:
            pha
            txa
            jsr         set_at
            pla
            jsr         bit_of
            and         (p1),y
            pha
            lda         wbank
            sta         $00
            pla
            rts

; ---- The function .A compiled, those it calls first (a name after a bracket in its tokens); which of them wanted it is in its F_BACK, so
; any number can wait for one another
visit:
            ldx         #$FF
@begin:
            sta         cfn
            phx
            jsr         to_cf
            pla
            sta         cf + F_BACK
            lda         #FF_GOING
            tsb         cf + F_FLAGS
            ldx         #2
:
            lda         cf + F_BODY,x
            sta         cf + F_WALK,x
            dex
            bpl         :-
            stz         cf + F_RET                          ; (The brackets it's in, till it's known)
            jsr         fput
@go:
            LDR         p1, cf + F_WALK
            jsr         seek
            lda         cf + F_RET
            sta         v_deep
@token:
            jsr         to_mark
            LDR         p1, cf + F_WALK
            jsr         tell
            jsr         next
            lda         tv
            jsr         is_open
            bcs         @open
            cmp         #')'
            bne         @token
            dec         v_deep
            bne         @token
            jsr         compile
            lda         cf + F_BACK                         ; Back to the one that wanted it
            cmp         #$FF
            beq         @done
            sta         cfn
            jsr         to_cf
            bra         @go
@done:
            rts
@open:
            inc         v_deep
            jsr         look
            cmp         #TK_NAME
            bne         @token
            MOVR        p1, tv
            ldy         #S_IS
            lda         (p1),y
            cmp         #IS_FN
            bne         @token
            iny
            lda         (p1),y
            cmp         cfn
            bne         :+
            jsr         at_t
            NO          M_ITSELF
:
            pha
            jsr         fget
            lda         cg + F_FLAGS
            and         #FF_GOING
            beq         :+
            jsr         at_t
            MOVR        mn, cg + F_NAME
            NO          M_ROUND
:
            lda         cg + F_FLAGS
            and         #FF_DONE
            beq         @first
            pla
            jsr         set_add
            jmp         @token
@first:
            lda         v_deep                              ; (Here again after it)
            dec
            sta         cf + F_RET
            jsr         fput
            ldx         cfn
            pla
            jmp         @begin
; cfn to cf, and whose file it's in
to_cf:
            lda         cfn
            jsr         fget
            ldx         #F_SIZE - 1
:
            lda         cg,x
            sta         cf,x
            dex
            bpl         :-
            lda         cf + F_FILE
            sta         file
            rts

; ---- cfn (cf) compiled.  If its bank is full it's said; at the prompt, it's done again in the next
compile:
            MOVR        cframe, frame
            tsx
            stx         csp
compile_again:
            jsr         make
            lda         #FF_GOING
            trb         cf + F_FLAGS
            lda         #FF_DONE
            tsb         cf + F_FLAGS
            lda         same                                ; (It's the one before it now: gone)
            bmi         :+
            jmp         fput
:
            rts
; (From the middle of it: lay)
full:
            ldx         csp
            txs
            jsr         at_fn
            lda         opts
            and         #O_INC
            bne         :+
            lda         cf + F_BANK
            sta         me
            stz         me + 1
            NO          M_FULL
:
            lda         cf + F_FLAGS
            and         #FF_MOVED
            beq         :+
            NO          M_TOOLONG
:
            MOVR        frame, cframe
            lda         cf + F_BANK
            cmp         cur
            bne         :+
            jsr         bank_on
            lda         #FF_MOVED
            tsb         cf + F_FLAGS
:
            lda         cur
            sta         cf + F_BANK
            jmp         compile_again

; A function's tree, its code, and both put in their place.  cf is all that's known of it then
make:
            LDR         ssp, stack
            lda         nvars                               ; The last one's variables are names again
            beq         @clear
@var:
            dec
            pha
            jsr         var_at
            lda         (p1)
            sta         p2
            ldy         #1
            lda         (p1),y
            sta         p2 + 1
            ldy         #S_VAR
            lda         #$FF
            sta         (p2),y
            pla
            bne         @var
@clear:
            stz         nvars
            stz         nblocks
            stz         blocks
            lda         #1
            sta         inblocks
            stz         same
            jsr         t_begin
            LDR         p1, cf + F_LIST                     ; Its arguments are its first variables
            jsr         seek
            jsr         next
            lda         cf + F_NARGS
            beq         @body
@arg:
            pha
            jsr         next
            MOVR        p1, tv
            MOVR        mn, tv
            ldy         #S_VAR
            lda         (p1),y
            bmi         :+
            jsr         at_t
            NO          M_ARGTWICE
:
            ldx         #0
            ldy         #1
            jsr         variable
            pla
            dec
            bne         @arg
@body:
            lda         #FF_FRESH
            tsb         cf + F_FLAGS
            LDR         p1, cf + F_BODY
            jsr         seek
            jsr         tree
            STAX        l_e
            ldx         #0                                  ; (byte {x}), and x never set?
@set:
            cpx         nvars
            bcs         @ends
            txa
            jsr         var_at
            ldy         #V_FLAGS
            lda         (p1),y
            bmi         :+
            lda         (p1)
            sta         mn
            ldy         #1
            lda         (p1),y
            sta         mn + 1
            ldy         #V_LINE
            lda         (p1),y
            sta         mline
            iny
            lda         (p1),y
            sta         mline + 1
            NO          M_NEVERSET
:
            inx
            bra         @set
@ends:
            LDAX        l_e
            FAR2        ends
            lda         ends_r
            sta         cf + F_RET
            ldx         #3
:
            lda         ends_lo,x                           ; (F_LO and F_HI)
            sta         cf + F_LO,x
            dex
            bpl         :-
            jsr         arg_bits
; Defined again at the prompt, its arguments and what it gives as they were: in its place for those that call it
            lda         cf + F_WAS
            cmp         #$FF
            beq         @places
            jsr         fget
            lda         cg + F_RET
            cmp         cf + F_RET
            bne         @places
            lda         cg + F_NARGS
            cmp         cf + F_NARGS
            bne         @places
            lda         cg + F_BITS
            cmp         cf + F_BITS
            bne         @places
            lda         cg + F_BITS + 1
            cmp         cf + F_BITS + 1
            bne         @places
            inc         same
            ldx         cfn
            lda         cf + F_WAS
            jsr         calls
            beq         @places
            MOVR        mn, cf + F_NAME
            jsr         at_fn
            NO          M_ROUND
@places:                                                    ; Its variables' places
            MOVR        p2, cg + F_FRAME
            ldx         #0
@place:
            cpx         nvars
            bcs         @run
            txa
            jsr         var_at
            ldy         #V_FLAGS
            lda         (p1),y
            and         #VF_BYTE
            eor         #1
            inc                                             ; (1 or 2 bytes)
            sta         t1
            lda         same
            beq         @space
            cpx         cf + F_NARGS
            bcs         @space
            ldy         #V_ADDR                             ; (The same as the one before it has)
            lda         p2
            sta         (p1),y
            iny
            lda         p2 + 1
            sta         (p1),y
            clc
            lda         p2
            adc         t1
            sta         p2
            bcc         @on
            inc         p2 + 1
            bra         @on
@space:
            phx
            lda         p1
            pha
            lda         p1 + 1
            pha
            lda         t1
            jsr         space
            ply
            sty         p1 + 1
            ply
            sty         p1
            ldy         #V_ADDR
            sta         (p1),y
            iny
            txa
            sta         (p1),y
            plx
@on:
            inx
            bra         @place
@run:
            stz         cf + F_FRAME
            stz         cf + F_FRAME + 1
            lda         cf + F_NARGS
            beq         :+
            MOVR        cf + F_FRAME, vars + V_ADDR
:
            LDAX        l_e
            FAR2        gen
            MOVR        cf + F_ADDR, lay_at
            lda         cf + F_FLAGS
            and         #FF_PUB
            beq         :+
            jsr         entry
:
            lda         cf + F_WAS
            cmp         #$FF
            beq         @rts
            lda         same
            beq         :+
            jsr         again
            bcc         @rts
:
            ldx         nfns                                ; Others call the one before it: they still do
@other:
            dex
            cpx         cfn
            beq         :+
            lda         cf + F_WAS
            jsr         calls
            beq         :+
            MOVR        old, cf + F_NAME
:
            cpx         #0
            bne         @other
            lda         cf + F_WAS                          ; (And it has no name)
            jsr         f_at
            lda         #0
            sta         (p1)
            ldy         #1
            sta         (p1),y
            jmp         f_done
@rts:
            rts
; Which of its arguments are bytes: F_BITS
arg_bits:
            stz         cf + F_BITS
            stz         cf + F_BITS + 1
            ldx         cf + F_NARGS
@arg:
            dex
            bmi         @rts
            txa
            jsr         var_at
            ldy         #V_FLAGS
            lda         (p1),y
            lsr                                             ; (VF_BYTE)
            rol         cf + F_BITS
            rol         cf + F_BITS + 1
            bra         @arg
@rts:
            rts
; The entry native-call finds it by (natives.inc's NE_*), at its bank's end
entry:
            lda         cf + F_BANK
            sta         lbank
            MOVR        p1, cf + F_NAME
            ldy         #S_LEN
            lda         (p1),y
            sta         t4
            clc
            adc         #11
            ldx         #0
            jsr         lay
            sec
            lda         lay_at
            sbc         #<BUF0
            sta         cf + F_ENTRY
            lda         lay_at + 1
            sbc         #>BUF0
            sta         cf + F_ENTRY + 1
            lda         #$6E
            jsr         lay1
            lda         #$76
            jsr         lay1
            lda         cf + F_NARGS
            jsr         lay1
            lda         cf + F_RET
            jsr         lay1
            ldx         #0
:
            lda         cf + F_ADDR,x
            jsr         lay1
            inx
            cpx         #2
            bne         :-
            ldx         #0
:
            lda         cf + F_FRAME,x                      ; (And F_BITS)
            jsr         lay1
            inx
            cpx         #4
            bne         :-
            MOVR        p1, cf + F_NAME
            ldy         #S_LEN
:
            lda         (p1),y
            jsr         lay1
            iny
            dec         t4
            bpl         :-
            rts
.assert     F_BITS = F_FRAME + 2, error, "entry: F_FRAME and F_BITS together"
; The one before it (F_WAS) begins with a jump to it, and is what it is from now on.  OUT: C = 1 if its bank has no room for one
again:
            lda         cf + F_WAS
            jsr         fget
            MOVR        p2, cf + F_ADDR
            lda         cg + F_BANK
            sta         lbank
            cmp         cf + F_BANK
            beq         @near
            asl
            tax
            lda         bends,x
            cmp         #<(BEND - THUNK + 1)
            lda         bends + 1,x
            sbc         #>(BEND - THUNK + 1)
            bcc         :+
            rts
:
            jsr         fput                                ; (Its address is wanted there)
            lda         cfn
            ldx         lbank
            jsr         far
            STAX        p2
            lda         cf + F_WAS
            jsr         fget
            lda         cg + F_BANK
            sta         lbank
@near:
            MOVR        lp, cg + F_ADDR
            MOVR        lay_at, lp
            lda         #$4C
            jsr         lay1
            lda         p2
            jsr         lay1
            lda         p2 + 1
            jsr         lay1
            lda         #3
            sta         lay_n
            stz         lay_n + 1
            lda         #1
            sta         pc_kind
            stz         pc_v
            jsr         piece
            ldx         nfns                                ; Those that call it call what this one does
@other:
            dex
            lda         cf + F_WAS
            jsr         calls
            beq         :+
            phx
            lda         cfn
            pha
            stx         cfn
            jsr         sets_or
            pla
            sta         cfn
            plx
:
            cpx         #0
            bne         @other
            lda         cf + F_WAS
            pha
            jsr         set_at
            MOVR        p2, p1
            lda         cfn
            jsr         set_at
            ldy         #31
:
            lda         (p1),y
            sta         (p2),y
            dey
            bpl         :-
            pla
            sta         cfn
            ldx         #$FF
            stx         cf + F_WAS
            stx         same
            dec         nfns
            MOVR        p1, cf + F_NAME
            ldy         #S_VAL
            lda         cfn
            sta         (p1),y
            lda         #FF_GOING
            trb         cf + F_FLAGS
            lda         #FF_DONE
            tsb         cf + F_FLAGS
            jsr         fput
            clc
            rts
; cfn calls what the last function does too
sets_or:
            ldx         nfns
            dex
            txa
            jsr         set_at
            MOVR        p2, p1
            lda         cfn
            jsr         set_at
            ldy         #31
:
            lda         (p2),y
            ora         (p1),y
            sta         (p1),y
            dey
            bpl         :-
            jmp         f_done
