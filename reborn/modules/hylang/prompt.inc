; ****************************************************************************
; prompt.inc - hylang's prompt and pause (docs/design/plans/EVENTS.md, step 6): a run stopped part-way, and the rest of
; it a function, danlang's Machine.cs.  (prompt body...) runs its body with a mark under it on the evaluation stack (a
; frame, K_PROMPT); (pause f) in it takes the stack's words down to the mark into a list, and the mark off, and calls f
; with the rest of the run: the built-in rest, partially applied to that list.  The rest given a value puts a mark and
; the words back, and gives the value to the frame on top, as if pause's call had had it.
;   The list: the frames in it counted (a fixnum), then the words, the deepest first.  It never changes, so a rest can be
; called any number of times.  A walk's frame (map's, filter's) would change it: they add to the list they make in
; place.  So the last cons such a frame has is T in a rest's words, and the walk makes its list again, its own, before it
; adds to it (pr_copy).
;   A rest's words are the evaluator's frames only.  The bytecode machine's hold places in compiled code, which may be
; gone by the time the rest is called, so while there's a prompt round it (pr_on) a function's body is evaluated
; (eval.inc's ev_fapply).  And some built-ins' frames can't be gone back to (pr_words has $FF for them): pause under one
; is an error, nothing changed.
;   In the third bank, with the evaluator's symbols (ev_syms), which only a start with no snapshot makes.

.bss
pr_on:      .res        1                                   ; In a prompt? A value's low byte: T's, or NIL's (0)
pr_n:       .res        2                                   ; (The frames taken, or put back ...
pr_k:       .res        2                                   ;   the words left of the one at ...
pr_w:       .res        1                                   ;   to a walk's last cons; pr_copy's: a cons made)

.segment "CODE3"

; .A = 0: (pause f); else a rest and the value given it.  Their arguments at argp.  OUT: C = 1, no room (the stack as it
; was); else .A = 0 (Z = 1): ex, a value for the frame on top; .A = 1: cf to be applied to the word on top (cn = 1)
pr_go:
            cmp         #0
            beq         @pause
            jmp         pr_rest
@pause:
            jsr         bi_is_function                      ; (ex = T, or NIL)
            lda         ex
            bne         :+
            LDAX        s_pausefn
            jmp         pr_error
:
            lda         pr_on
            bne         :+
            LDAX        s_noprompt
            jmp         pr_error
:
            lda         (argp)                              ; (cf: f)
            sta         cf
            ldy         #1
            lda         (argp),y
            sta         cf + 1
            stz         ev_inargs
            jsr         drop_args
            stz         pr_n
            stz         pr_n + 1
            stz         eu                                  ; (eu: the words so far; each one's consed on)
            stz         eu + 1
@frame:
            jsr         pop                                 ; (A frame's code)
            cmp         #<FIX(K_PROMPT)
            bne         :+
            jmp         @all
:
            sta         et
            stx         et + 1
            lsr
            tax
            lda         pr_words,x                          ; (Its words)
            cmp         #$FF
            beq         @cant
            sta         pr_k
            stz         pr_k + 1
            stz         pr_w
            cpx         #K_WALK
            bne         :+
            lda         #(WK_SIZE - WK_LAST) / 2            ; (A walk's last cons: this many words down)
            sta         pr_w
:
            cpx         #K_ARG
            bne         :+
            jsr         pop                                 ; (A call's: its arguments so far, counted on top)
            jsr         push
            jsr         unfix
            clc
            adc         #4
            sta         pr_k
            txa
            adc         #0
            sta         pr_k + 1
:
            inc         pr_n
            bne         @cons
            inc         pr_n + 1
@cons:
            lda         #PK_QCONS
            jsr         make2
            bcs         @nomem
            MOVW        eu, hv
            lda         pr_k
            ora         pr_k + 1
            beq         @frame
            lda         pr_k
            bne         :+
            dec         pr_k + 1
:
            dec         pr_k
            jsr         pop
            sta         et
            stx         et + 1
            lda         pr_w
            beq         @cons
            dec         pr_w
            bne         @cons
            lda         et                                  ; (The walk's last cons: T, unless there's none yet)
            ora         et + 1
            beq         @cons
            lda         #<T_VAL
            sta         et
            stz         et + 1
            bra         @cons
@cant:
            jsr         pr_undo                             ; (One that can't be stopped in: all back, the error)
            stz         cn
            stz         cn + 1
            LDAX        s_noprompt
            jmp         pr_error
@nomem:
            jsr         pr_undo
            sec
            rts
@all:
            jsr         push                                ; (The mark: there till the rest is made)
            MOVW        ex, eu
            lda         pr_n                                ; ((n word ...), in a list, the values of the built-in)
            ldx         pr_n + 1
            jsr         fix_ax
            sta         et
            stx         et + 1
            lda         #PK_QCONS
            jsr         make2
            bcs         @full
            MOVW        et, hv
            stz         eu
            stz         eu + 1
            lda         #PK_QCONS
            jsr         make2
            bcs         @full
            MOVW        eu, hv
            lda         #<(BUILTIN0 + 2 * BIN_REST)
            sta         et
            lda         #>(BUILTIN0 + 2 * BIN_REST)
            sta         et + 1
            lda         #PK_PARTIAL
            jsr         make2
            bcs         @full
            jsr         pop                                 ; (The mark off, and what was round it as it was)
            jsr         pop
            sta         pr_on
            lda         depth                               ; (The frames taken, and the mark, off its count)
            clc
            sbc         pr_n
            sta         depth
            lda         depth + 1
            sbc         pr_n + 1
            sta         depth + 1
            lda         hv
            ldx         hv + 1
            jsr         push
            stz         cn + 1
            lda         #1
            sta         cn
            clc
            rts
@full:
            MOVW        eu, ex
            jsr         pr_back
            sec
            rts

; A rest given a value: the mark and its words put back, the value (ex) the frame's on top
pr_rest:
            lda         (argp)
            sta         et
            ldy         #1
            lda         (argp),y
            sta         et + 1
            iny
            lda         (argp),y
            sta         ex
            iny
            lda         (argp),y
            sta         ex + 1
            lda         et                                  ; (Its frames counted; its words: eu)
            ldx         et + 1
            ldy         #0
            jsr         cell_get
            jsr         unfix
            sta         pr_n
            stx         pr_n + 1
            lda         et
            ldx         et + 1
            ldy         #1
            jsr         cell_get
            sta         eu
            stx         eu + 1
            sec                                             ; (Room for them, and the mark)
            lda         depth
            adc         pr_n
            tay
            lda         depth + 1
            adc         pr_n + 1
            cmp         #>MAX_DEPTH
            bcc         @room
            bne         @deep
            cpy         #<MAX_DEPTH
            bcs         @deep
@room:
            sta         depth + 1
            sty         depth
            stz         ev_inargs
            jsr         drop_args
            lda         pr_on
            ldx         #0
            jsr         push
            lda         #<FIX(K_PROMPT)
            jsr         push
            lda         #<T_VAL
            sta         pr_on
            jsr         pr_back
            lda         #0
            clc
            rts
@deep:
            LDAX        s_toodeep
; The error .A, .X (a message), the call's value: its cn arguments dropped
pr_error:
            jsr         msg_err
            bcs         @rts
            MOVW        ex, hv
            stz         ev_inargs
            jsr         drop_args
            lda         #0
            clc
@rts:
            rts

; The words taken so far put back as they were: et, the last one popped, then eu's
pr_undo:
            lda         et
            ldx         et + 1
            jsr         push
; eu's words pushed, the first the deepest
pr_back:
            lda         eu
            ora         eu + 1
            beq         @done
            lda         eu
            ldx         eu + 1
            jsr         deref
            lda         (hp)
            pha
            ldy         #1
            lda         (hp),y
            tax
            iny
            lda         (hp),y
            sta         eu
            iny
            lda         (hp),y
            sta         eu + 1
            pla
            jsr         push
            bra         pr_back
@done:
            rts

; The list so far of the walk on top (k_walk's), a rest's too: made again, this walk's own.  Keeps ex.  OUT: hv = its last
; cons; C = 1 if there's no room
pr_copy:
            jsr         pr_wkat
            ldy         #WK_ACC
            lda         (hq),y
            sta         cr
            iny
            lda         (hq),y
            sta         cr + 1
            stz         pr_w
@item:
            lda         cr
            ldx         cr + 1
            jsr         deref
            lda         (hp)
            sta         et
            ldy         #1
            lda         (hp),y
            sta         et + 1
            iny
            lda         (hp),y
            sta         cr
            iny
            lda         (hp),y
            sta         cr + 1
            stz         eu
            stz         eu + 1
            lda         #PK_QCONS
            jsr         make2
            bcs         @rts
            MOVW        eu, hv
            jsr         pr_wkat
            lda         pr_w
            bne         @link
            inc         pr_w                                ; (The first)
            ldy         #WK_ACC
            lda         eu
            sta         (hq),y
            iny
            lda         eu + 1
            sta         (hq),y
            bra         @last
@link:
            ldy         #WK_LAST
            lda         (hq),y
            sta         hv
            iny
            lda         (hq),y
            sta         hv + 1
            lda         eu
            ldx         eu + 1
            ldy         #1
            jsr         cell_set
@last:
            ldy         #WK_LAST
            lda         eu
            sta         (hq),y
            iny
            lda         eu + 1
            sta         (hq),y
            lda         cr
            ora         cr + 1
            bne         @item
            MOVW        hv, eu
            clc
@rts:
            rts

; hq = the walk's frame (on top, its code not): forms.inc's wk_at
pr_wkat:
            sec
            lda         sp
            sbc         #WK_SIZE
            sta         hq
            lda         sp + 1
            sbc         #0
            sta         hq + 1
            rts

; Its symbols (&_ ..., &err, &code, :intr) and the error kept for no room: made (a snapshot has them).  OUT: C = 1 if
; there's no room
ev_syms:
            lda         #'&'
            sta         amp_name
            ldx         #0                                  ; (&_, &1 ... &9)
@amp:
            lda         amp_digits,x
            sta         amp_name + 1
            phx
            LDHQ        amp_name, 2
            lda         #PK_SYMBOL
            jsr         intern
            plx
            bcc         @lb5
            jmp         @rts
@lb5:
            txa
            asl
            tay
            lda         hv
            sta         amp_syms,y
            lda         hv + 1
            sta         amp_syms + 1,y
            inx
            cpx         #10
            bcc         @amp
            LDHQ        n_err, 4
            lda         #PK_SYMBOL
            jsr         intern
            bcs         @rts
            MOVW        sym_err, hv
            LDHQ        n_code, 5
            lda         #PK_SYMBOL
            jsr         intern
            bcs         @rts
            MOVW        sym_code, hv
            LDHQ        n_intr, 4
            lda         #PK_ATOM
            jsr         intern
            bcs         @rts
            MOVW        atom_intr, hv
            LDHQ        s_nomem, s_nomem_n                  ; (The error kept for when there's no room)
            jsr         error_make
            bcs         @rts
            MOVW        nomem_err, hv
            clc
@rts:
            rts

.segment "RODATA3"
; Each frame's words but its code (k_info's; K_ARG's as they come); $FF: one pause can't stop in (the machine's end, an
; output-of's, a load's, a sort's, a hash's, on-note's, a hold's, the bytecode machine's, a
; closed scope's)
pr_words:   .byte       $FF, 2, 4, 2, 2, 2, 2, 1, 0, 3, 4, 4                    ; (K_TOP to K_LETB)
            .byte       2, 2, 1, 3, 3, 2, 5, 3, 3, 6                            ; (K_LETX to K_DOTB)
            .byte       3, 2, $FF, 6, $FF, 2, 1, 2, 1, $FF                      ; (K_DOTN to K_SORT)
            .byte       3, $FF, $FF, $FF, $FF, $FF, 1, $FF                      ; (K_HKEY to K_SCOPE)
.assert     * - pr_words = K_KINDS, error, "prompt.inc: a frame's words each (pr_words)"
amp_digits: .byte       "_123456789"
n_err:      .byte       "&err"
n_code:     .byte       "&code"
n_intr:     .byte       "intr"
s_nomem:    .byte       "out of memory"
s_nomem_n = * - s_nomem

.segment "RODATA4"
s_pausefn:  .byte       "'pause' expects a function", 0
s_noprompt: .byte       "'pause': there's no prompt round it, or a built-in is calling the function it's in", 0

.code
