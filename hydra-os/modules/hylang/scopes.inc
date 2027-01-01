; ****************************************************************************
; scopes.inc - hylang's closed scopes (docs/design/plans/SCOPES.md, the events plan's step 7): danlang's new-scope (Scopes.cs).
; (new-scope names) gives a function that runs code with the names it's given and no others.
;   A name's value is in its symbol, so a scope has symbols of its own: a cell (PK_SCOPE) of 16 chains of them, found
; by the name's hash as the program's are (heap.inc's intern_in).  cs_cur is the scope whose code is running (NIL: the
; program's), and what turns text into a symbol goes by it (intern_here).  Nothing else knows there's a scope: the
; evaluator, the compiler and the compiled code go by symbols.  Each chain ends in the scope's cell, not NIL, so what
; keeps one of its symbols keeps them all, and when nothing does they all go.  The names the evaluator binds itself (&_,
; &1 ..., &err, &code) are the program's everywhere, and can't be a scope's global (cs_guard).
;   The wall: a value crosses from the scope it's in to another by a walk over it (w_walk).  Data does, a hash as a copy;
; a symbol or an S-expression is an error; a function is wrapped (w_wrap): the built-in "scope" (BIN_BRIDGE), partially
; applied to it and the scope it's of; or it's unwrapped, where that's where it goes.  A scope is that built-in too,
; partially applied to its cell.  Called (cs_bridge), it takes the arguments across, puts a frame (K_SCOPE) on the stack
; with the scope it was called from, and applies the function in its own; what comes back to the frame goes across the
; other way (cs_leave), an error as it is.
;   With :library, the library's functions are there as well: each copied, its symbols the scope's, as its name is first
; looked up there, unbound (cs_lib).  What the library defined, as it defined it (the program may have changed it), is in
; lib_vals, by the number in its name's symbol (lib_note).
;   A run there may have limits (:ms, :mb, :kb), in what a run it's in has left: its time by an alarm (the note NOTE_ALARM:
; lim_alarm), its memory by what each collection finds in use (lim_look; one comes each 16K while more's in use than it lets:
; heap.inc's lim_due).  Past one, intr's bit 7 is set, as by Ctrl-C, and what sees that has the error (intr_err, lim_err),
; again and again till the run has ended (cs_leave, lim_leave), so try can't go on past it, and no name's bound to it (k_defv,
; vm_ending).  Ctrl-C is the same there, till the first of the runs one in another has ended.
;   In the third bank, but what each bank calls, and lib_note and the limits (the eighth), and lim_look (the sixth).

CS_FLAGS        = 0             ; A scope's words: its flags (the first four aren't values) ...
CSF_MADE        = $01           ;   (its names have their values: else cs_bridge is given them)
CSF_LIBRARY     = $02           ;   (it has the library: cs_lib)
CSF_TIME        = $04           ;   (it has a time limit, a memory limit)
CSF_MEM         = $08
CS_TICKS        = 2             ;   ... at these of its bytes, its time in ticks (3 bytes) ...
CS_MOST         = 6             ;   and the most in use, in 256 bytes (2 bytes)
CS_CHAINS       = 4             ;   its symbols' chains (CS_BUCKETS: heap.inc's) ...
CS_TERR         = 20            ;   its limits' errors, made with it
CS_MERR         = 21
CS_NAMES        = 250           ; (The most names it's given: they're a call's arguments)
OV_TIME         = 1             ; What's over (lim_over): the time, the memory, or it's Ctrl-C's
OV_MEM          = 2
OV_INTR         = 3
MS_TICK         = 1000 / TICK_HZ                            ; (A tick, in milliseconds)
CSP_PROMPT      = 2             ; K_SCOPE's frame: a prompt was round the call, it was in a run already, the limits there were are
CSP_IN          = 4             ;   below it
CSP_LIMITS      = 8
W_END           = 0             ; The walk's levels on the evaluation stack: its end ...
W_LIST          = 1             ;   a list, an S-expression, a hash: [head cur out last]
W_SEXPR         = 2
W_HASH          = 3
W_DEEP          = 250           ; (A value nested deeper than this doesn't cross)
W_SHOWN         = 60            ; (An error shows this much of what can't)

; The walk's level (the reader's registers, roots: it isn't reading): the list (a hash: its copy), the cons at, the copy
; made so far, its last cons; a value for it; and a call's across the wall: the function, the scope it's of, the caller's
w_head          = vr
w_cur           = vr + 2
w_out           = vr + 4
w_last          = vr + 6
w_val           = vr + 8
w_f             = vr + 10
w_t             = vr + 12
w_c             = vr + 14

.bss
cs_cur:     .res        2                                   ; The scope whose code runs (NIL: the program's)
w_from:     .res        2                                   ; The scopes a value crosses from and to
w_to:       .res        2
w_code:     .res        1                                   ; <> 0: it's code for w_to: its symbols changed for w_to's
w_bad:      .res        1                                   ; <> 0: it can't cross (ex the error)
w_kind:     .res        1                                   ; The level's kind (W_*), and how many it's in
w_deep:     .res        1
w_tk:       .res        1                                   ; (A function wrapped: $80, it takes errors)
w_n:        .res        2                                   ; (An error's: the capture's length, its flag)
w_o:        .res        1
cs_i:       .res        1                                   ; (cs_make's: the argument at)
cs_pr:      .res        1                                   ; (cs_leave's: pr_on, as it was)
cs_in:      .res        1                                   ; <> 0: a run in a closed scope is going on (a function of the
                                                            ;   program's it calls, too)
lim_over:   .res        1                                   ; What's over (OV_*; 0: nothing) ...
lim_tsc:    .res        2                                   ;   the scope whose time limit is on (NIL: none), when it ends ...
lim_until:  .res        3
lim_msc:    .res        2                                   ;   the scope whose memory limit is on, the most in use
lim_most:   .res        2
lim_last:   .res        3                                   ; The tick count when last looked at, with its turns since
lim_busy:   .res        1                                   ; <> 0: these are being changed (an alarm's note does nothing)
lim_d:      .res        3
lim_u:      .res        2                                   ; (lim_used's)
lb_n:       .res        1                                   ; (lib_note's: how many names so far, the bucket at, 1: lib_mark's)
lb_i:       .res        1
lb_first:   .res        1

.segment "DATA4"                                            ; (In the task's RAM: every bank's)

; intern, for a name that's text: a symbol is the running scope's (but the evaluator's own names: the program's)
intern_here:
            cmp         #PK_SYMBOL
            bne         @plain
            ldx         cs_cur + 1
            beq         @plain
            lda         (hq)                                ; (Here, not in the third bank: the reader's own names are in its bank)
            cmp         #'&'
            bne         @scope
            FARN        3, cs_shared
            bcc         @scope
            lda         #PK_SYMBOL
@plain:
            jmp         intern
@scope:
            lda         #PK_SYMBOL
            ldx         cs_cur
            stx         i_scope
            ldx         cs_cur + 1
            stx         i_scope + 1
            jmp         intern_in

; The symbol .A, .X is about to be given a global value.  OUT: C = 1 and ex = the error, if a scope's code runs and it's
; one of the evaluator's; else C = 0.  Keeps .A, .X
cs_guard:
            ldy         cs_cur + 1
            bne         :+
            clc
            rts
:
            pha
            phx
            FARN        3, cs_guard3
            plx
            pla
            rts

.segment "CODE3"

; What the first bank calls here (eval.inc's cs_go), .A which: 0, 1: pause, a run's rest (prompt.inc's); 2: new-scope; 3: the
; built-in scope; 4: a value for its frame (K_SCOPE); 5: exit given a status in a scope; 6: a note (ex) for on-note's
; function while a scope's code runs.  OUT: C = 1, no room; else .A = 0 (Z = 1): ex, a value for the frame on top; 1: cf to be
; applied to the cn values on top; 2: ex to be evaluated in ee
cs_far:
            cmp         #2
            bcs         :+
            jmp         pr_go
:
            bne         :+
            FARN        8, cs_new                               ; (In the eighth bank, with the wall: below)
            rts
:
            cmp         #4
            bcs         :+
            jmp         cs_bridge
:
            bne         :+
            jmp         cs_leave
:
            cmp         #6
            beq         cs_note
            LDAX        s_noexit
            bra         cs_noperm

; ex = the error "'on-note': not allowed here" (hydrabi.inc's)
cs_nonote:
            LDAX        s_nonote
; ex = the error .A, .X (a message), its code :perm.  OUT: C = 1 if there's no room; else .A = 0
cs_noperm:
            jsr         msg_err
            bcs         cs_rts
            MOVW        ex, hv
cs_perm:
            LDHQ        s_perm, 4
; ex, an error, given the code hq, hn (an atom's name)
cs_code:
            lda         #PK_ATOM
            jsr         intern
            bcs         cs_rts
            lda         ex
            ldx         ex + 1
            jsr         deref
            ldy         #2
            lda         hv
            sta         (hp),y
            iny
            lda         hv + 1
            sta         (hp),y
            lda         #0
            clc
cs_rts:
            rts

; hv = a scope's cell, with no names (thaw's too, for what's in a text).  OUT: C = 1 if there's no room
cs_empty:
            lda         #PK_SCOPE
            jsr         cell_alloc
            bcs         @rts
            ldy         #CS_CHAINS * 2                      ; (Its chains: each its end, the cell)
:
            lda         hv
            sta         (hp),y
            iny
            lda         hv + 1
            sta         (hp),y
            iny
            cpy         #(CS_CHAINS + CS_BUCKETS) * 2
            bcc         :-
            clc
@rts:
            rts

; ex, a note: on-note's function is the program's, so it's called through the bridge
cs_note:
            PUSHV       nt_f
            lda         #0
            tax
            jsr         push
            PUSHV       ex
            lda         #<(BUILTIN0 + 2 * BIN_BRIDGE)
            sta         cf
            lda         #>(BUILTIN0 + 2 * BIN_BRIDGE)
            sta         cf + 1
            lda         #3
            sta         cn
            stz         cn + 1
            lda         #1
            clc
            rts

; The error .A, .X (a message), or ex, the built-in's value: its arguments dropped
cs_error:
            jsr         msg_err
            bcs         cs_rts
            MOVW        ex, hv
cs_value:
            jsr         cs_drop
            lda         #0
            clc
            rts
cs_drop:
            stz         ev_inargs
            jmp         drop_args

; .A, .X = the second item of the list .A, .X; its first
cs_second:
            ldy         #1
            jsr         cell_get
cs_first:
            ldy         #0
            jmp         cell_get
; .A, .X = its rest
cs_rest:
            ldy         #1
            jmp         cell_get

; The wall, in the eighth bank (below)
cs_walk:
            FARN        8, w_walk
            rts
cs_clear:
            FARN        8, w_clear
            rts

; ---- The library in a scope

; ex, a symbol unbound in the scope running: the library's of that name, copied there.  OUT: as sys_lazy's: C = 0 and ex = its value
; (or the error: Ctrl-C); C = 1 and .A = 0 if the scope has no library, or that has no such name; .A = E_NOMEM, no room
cs_lib:
            MOVW        w_c, ex
            lda         cs_cur
            ldx         cs_cur + 1
            ldy         #CS_FLAGS
            jsr         cell_get
            and         #CSF_LIBRARY
            bne         :+
            jmp         @no
:
            lda         ex                                  ; (The program's symbol of that name, if there's one)
            ldx         ex + 1
            jsr         cs_copy
            stz         i_scope
            stz         i_scope + 1
            lda         #1
            sta         i_look
            lda         #PK_SYMBOL
            jsr         intern_in
            stz         i_look
            bcc         :+
            jmp         @no
:
            lda         hv                                  ; (Its number: the library's)
            ldx         hv + 1
            ldy         #3
            jsr         cell_get
            txa
            bne         :+
            jmp         @no
:
            pha                                             ; (Its value, as the library made it)
            lsr
            lsr
            lsr
            lsr
            lsr
            tay
            lda         lib_vals
            ldx         lib_vals + 1
            jsr         cell_get
            tay
            pla
            phy
            and         #31
            tay
            pla
            jsr         cell_get
            sta         w_f
            stx         w_f + 1
            sta         ex
            stx         ex + 1
            jsr         kind_of
            cmp         #PK_FUNC
            beq         @function
            cmp         #PK_IMM                             ; (A built-in by another name, or partially applied: if the scope
            beq         @builtin                            ;   has it itself)
            cmp         #PK_PARTIAL
            beq         @lb952
            jmp         @bind
@lb952:
            lda         w_f
            ldx         w_f + 1
            jsr         cs_first
            bra         :+
@builtin:
            lda         w_f
            ldx         w_f + 1
:
            cpx         #>BUILTIN0                          ; (NIL, T: themselves)
            bcc         @bind
            jsr         cs_has
            bcc         @bind
            jmp         @no
@function:
            stz         w_from                              ; (Its formals and its body, their symbols the scope's)
            stz         w_from + 1
            MOVW        w_to, cs_cur
            lda         #1
            sta         w_code
            lda         w_f
            ldx         w_f + 1
            jsr         cs_first
            jsr         @across
            bcs         @nomem
            bne         @value
            MOVW        w_t, ex
            lda         w_f
            ldx         w_f + 1
            jsr         cs_second1
            jsr         @across
            bcs         @nomem
            bne         @value
            lda         #PK_FUNC
            jsr         cell_alloc
            bcs         @nomem
            lda         w_t
            ldx         w_t + 1
            ldy         #0
            jsr         cell_set
            lda         ex
            ldx         ex + 1
            iny
            jsr         cell_set
            lda         w_f                                 ; (Its flags; its scope NIL, no code yet)
            ldx         w_f + 1
            ldy         #3
            jsr         cell_get
            jsr         cell_set
            MOVW        ex, hv
@bind:
            MOVW        hv, w_c
            lda         ex
            ldx         ex + 1
            ldy         #1
            jsr         cell_set
@value:
            clc
            rts
@no:
            MOVW        ex, w_c                             ; (Its symbol still: the error's)
            lda         #0
            sec
            rts
@nomem:
            lda         #E_NOMEM
            sec
            rts
@across:
            sta         ex
            stx         ex + 1
            stz         w_deep
            jsr         cs_walk
            lda         w_bad
            rts

; .A, .X = the second word of the cell .A, .X
cs_second1      = cs_rest

; Has a name in the scope running the value .A, .X, a built-in?  OUT: C = 0 if one has
cs_has:
            sta         et
            stx         et + 1
            ldy         #CS_CHAINS
@chain:
            sty         cs_i
            lda         cs_cur
            ldx         cs_cur + 1
            jsr         cell_get
@symbol:
            sta         eu
            stx         eu + 1
            cmp         cs_cur                              ; (The chain's end: the cell)
            bne         :+
            cpx         cs_cur + 1
            beq         @next
:
            ldy         #1
            jsr         cell_get
            cmp         et
            bne         :+
            cpx         et + 1
            beq         @yes
:
            lda         eu
            ldx         eu + 1
            ldy         #2
            jsr         cell_get
            bra         @symbol
@next:
            ldy         cs_i
            iny
            cpy         #CS_CHAINS + CS_BUCKETS
            bcc         @chain
            rts
@yes:
            clc
            rts

; The call (scope cell names value ...), the cell (w_f) not made yet: each name's symbol made there, its value given it;
; then the scope's function, the built-in partially applied to the cell.  (The names' list, cr, and the cell are on the
; stack too)
cs_make:
            lda         w_t
            ldx         w_t + 1
            jsr         q_conses
            sta         cr
            stx         cr + 1
            lda         #2
            sta         cs_i
@name:
            lda         cr
            ldx         cr + 1
            bne         :+
            jmp         @made
:
            lda         cs_i                                ; (Its value: across)
            jsr         cs_arg
            MOVW        w_from, cs_cur
            MOVW        w_to, w_f
            stz         w_code
            stz         w_deep
            jsr         cs_walk
            bcc         @lb961
            jmp         @rts
@lb961:
            lda         cr                                  ; (Its name: the item, or the item's first)
            ldx         cr + 1
            jsr         cs_first
            sta         w_val
            stx         w_val + 1
            jsr         kind_of
            cmp         #PK_SYMBOL
            beq         :+
            lda         w_val
            jsr         q_conses
            jsr         cs_first
            sta         w_val
            stx         w_val + 1
:
            lda         w_bad
            bne         @bad
            lda         w_val
            ldx         w_val + 1
            jsr         cs_copy
            jsr         cs_shared
            bcs         @shared
            MOVW        i_scope, w_f
            lda         #PK_SYMBOL
            jsr         intern_in
            bcc         @lb960
            jmp         @rts
@lb960:
            lda         ex
            ldx         ex + 1
            ldy         #1
            jsr         cell_set
            lda         cr
            ldx         cr + 1
            jsr         cs_rest
            sta         cr
            stx         cr + 1
            inc         cs_i
            jmp         @name
@shared:
            jsr         cs_sherr
            jmp         cs_value
@bad:
            jsr         nu_begin                            ; ("'new-scope': NAME: what's wrong", its code)
            LDAX        s_csnew
            jsr         msg_out
            lda         w_val
            ldx         w_val + 1
            FARN        1, out_name
            LDAX        s_colon
            jsr         msg_out
            MOVW        w_val, ex
            lda         ex
            ldx         ex + 1
            jsr         cs_first
            ldy         #1
            FARN        2, print_val
            jsr         nu_end
            bcc         @lb950
            jmp         @rts
@lb950:
            lda         w_val
            ldx         w_val + 1
            jsr         cs_rest
            pha
            MOVW        hv, ex
            pla
            ldy         #1
            jsr         cell_set
            jmp         cs_value
@made:
            lda         w_f
            ldx         w_f + 1
            jsr         deref
            lda         #CSF_MADE
            ora         (hp)
            sta         (hp)
            and         #CSF_MEM                            ; (Its memory limit: over what's in use now)
            beq         :+
            MOVW        ex, w_f
            jsr         cs_clear
            MOVW        w_f, ex
            GC_CALL
            FARN        6, lim_used
            lda         w_f
            ldx         w_f + 1
            jsr         deref
            ldy         #CS_MOST
            clc
            lda         (hp),y
            adc         lim_u
            sta         (hp),y
            iny
            lda         (hp),y
            adc         lim_u + 1
            sta         (hp),y
:
            MOVW        et, w_f
            stz         eu
            stz         eu + 1
            lda         #PK_QCONS
            jsr         make2
            bcs         @rts
            lda         #<(BUILTIN0 + 2 * BIN_BRIDGE)
            FARN        8, w_applied
            bcs         @rts
            jmp         cs_value
@rts:
            rts

; ex = the argument .A (0 the first), wherever the stack has it now
cs_arg:
            pha
            jsr         args_at
            pla
            asl
            tay
            bcc         :+
            inc         argp + 1
:
            lda         (argp),y
            sta         ex
            iny
            lda         (argp),y
            sta         ex + 1
            rts

; ---- The built-in scope

; A scope called, [cell x value ...]: x a list, its expressions run there; a function, called with the values, a built-in
; there, any other where it's from.  A function wrapped called, [function scope value ...], the scope it's of
cs_bridge:
            lda         (argp)
            sta         w_f
            ldy         #1
            lda         (argp),y
            sta         w_f + 1
            iny
            lda         (argp),y
            sta         w_t
            iny
            lda         (argp),y
            sta         w_t + 1
            lda         w_f
            ldx         w_f + 1
            jsr         kind_of
            cmp         #PK_SCOPE
            beq         :+
            jmp         @call
:
            lda         w_f
            jsr         deref
            lda         (hp)                                ; (Its cell not made yet: its names' values)
            and         #CSF_MADE
            bne         :+
            jmp         cs_make
:
            MOVW        ex, w_t
            lda         ex
            ldx         ex + 1
            jsr         q_conses
            bcs         @function
            sta         ex                                  ; (A list, run there: none in it, NIL)
            stx         ex + 1
            lda         cn
            cmp         #2
            bne         @not
            cpx         #0
            bne         :+
            jmp         cs_value
:
            MOVW        w_t, w_f
            jsr         cs_drop
            MOVW        w_from, cs_cur
            jsr         cs_enter
            bcs         @value
            MOVW        w_to, w_t                           ; (Its symbols the scope's: (do x...), evaluated)
            lda         #1
            sta         w_code
            lda         #$FF
            sta         w_deep
            jsr         cs_walk
            bcs         @rts
            lda         w_bad
            bne         @value
            MOVW        eu, ex
            lda         #<(BUILTIN0 + 2 * BIN_DO)
            sta         et
            lda         #>(BUILTIN0 + 2 * BIN_DO)
            sta         et + 1
            lda         #PK_SCONS
            jsr         make2
            bcs         @rts
            MOVW        ex, hv
            stz         ee
            stz         ee + 1
            lda         #2
            rts
@not:
            LDAX        s_csruns
            jmp         cs_error
@value:
            lda         #0
            clc
@rts:
            rts
@function:
            jsr         type_index
            cmp         #TY_FUNCTION
            bne         @not
            MOVW        w_t, w_f                            ; (A built-in, a scope: called there)
            MOVW        w_f, ex
            lda         ex
            ldx         ex + 1
            cpx         #IMM_PAGES
            bcc         @call
            ldy         pk,x
            cpy         #PK_PARTIAL
            bne         @here
            FARN        8, w_isbridge
            bcs         @here
            sta         et                                  ; (One wrapped: itself, where it's of)
            stx         et + 1
            jsr         cs_first
            jsr         kind_of
            cmp         #PK_SCOPE
            beq         @call
            lda         et
            ldx         et + 1
            jsr         cs_first
            sta         w_f
            stx         w_f + 1
            lda         et
            ldx         et + 1
            jsr         cs_second
            sta         w_t
            stx         w_t + 1
            bra         @call
@here:
            MOVW        w_t, cs_cur                         ; (Any other: here)
@call:
            FARN        1, args_list                        ; (The values, a list: across)
            lda         hv
            ldx         hv + 1
            jsr         cs_rest
            jsr         cs_rest
            sta         ex
            stx         ex + 1
            MOVW        w_from, cs_cur
            MOVW        w_to, w_t
            stz         w_code
            lda         #$FF
            sta         w_deep
            jsr         cs_walk
            bcc         @lb958
            jmp         @rts
@lb958:
            jsr         cs_drop
            lda         w_bad
            beq         @lb957
            jmp         @value
@lb957:
            jsr         cs_enter
            bcc         @lb956
            jmp         @value
@lb956:
            stz         cn
            stz         cn + 1
@arg:
            lda         ex
            ldx         ex + 1
            beq         @apply
            jsr         cs_first
            jsr         push
            inc         cn
            lda         ex
            ldx         ex + 1
            jsr         cs_rest
            sta         ex
            stx         ex + 1
            bra         @arg
@apply:
            MOVW        cf, w_f
            lda         #1
            clc
            rts

; The scope w_t's code runs from here, till its frame is given a value.  OUT: C = 1 and ex = the error, if there are too
; many frames.  Keeps ex
cs_enter:
            lda         depth + 1
            cmp         #>(MAX_DEPTH - 1)
            bcc         @room
            bne         @deep
            lda         depth
            cmp         #<(MAX_DEPTH - 1)
            bcc         @room
@deep:
            LDAX        s_toodeep
            jsr         msg_err
            bcs         :+
            MOVW        ex, hv
:
            sec
            rts
@room:
            lda         #0                                  ; (Its limits, if it has any: put on, what there was pushed)
            ldx         w_t + 1
            beq         :+
            lda         w_t
            ldy         #CS_FLAGS
            jsr         cell_get
            and         #CSF_TIME | CSF_MEM
            beq         :+
            FARN        8, lim_enter
            lda         #CSP_LIMITS
:
            ldx         pr_on
            beq         :+
            ora         #CSP_PROMPT
:
            ldx         cs_in
            beq         :+
            ora         #CSP_IN
:
            ora         #1
            pha
            PUSHV       cs_cur
            PUSHV       w_t
            pla
            ldx         #0
            jsr         push
            lda         #1
            sta         cs_in
            lda         #<FIX(K_SCOPE)
            ldx         #0
            jsr         push
            inc         depth
            bne         :+
            inc         depth + 1
:
            stz         pr_on
            MOVW        cs_cur, w_t
            clc
            rts

; ex, a value for the frame K_SCOPE: across to who called, whose code runs again.  An error is itself; exit is NIL (it means
; nothing out there); on-note's function's value is only NIL or not
cs_leave:
            jsr         pop
            sta         cs_pr
            POPV        w_t
            POPV        w_c
            jsr         n_is_err
            bcs         @back
            jsr         pop
            jsr         push
            cmp         #<FIX(K_NOTE)
            beq         @note
            cmp         #<FIX(K_VMNOTE)
            beq         @note
            lda         ex + 1
            bne         @walk
            lda         ex
            cmp         #<EXIT_VAL
            bne         @walk
            stz         ex
            bra         @back
@note:
            lda         ex + 1
            beq         @back
            lda         #<T_VAL
            sta         ex
            stz         ex + 1
            bra         @back
@walk:
            MOVW        w_from, w_t
            MOVW        w_to, w_c
            stz         w_code
            stz         w_deep
            jsr         cs_walk
            bcs         :+
@back:
            clc
:
            php
            MOVW        cs_cur, w_c
            lda         cs_pr
            and         #CSP_PROMPT
            beq         :+
            lda         #<T_VAL
:
            sta         pr_on
            lda         cs_pr
            and         #CSP_LIMITS
            beq         :+
            FARN        8, lim_leave
:
            lda         cs_pr                               ; (The first of the runs, one in another: nothing's over now)
            and         #CSP_IN
            sta         cs_in
            bne         :+
            lda         lim_over
            beq         :+
            stz         lim_over
            lda         #$80
            trb         intr
:
            jsr         cs_clear
            plp
            lda         #0
            rts

; ---- The evaluator's names

; IN: .A, .X = a symbol.  OUT: C = 1 if its name is one the evaluator binds.  Keeps hq, hn (the compiler's own: vm.inc)
cs_evals:
            ldy         hq
            phy
            ldy         hq + 1
            phy
            ldy         hn
            phy
            ldy         hn + 1
            phy
            jsr         cs_name
            jsr         cs_shared
            ply
            sty         hn + 1
            ply
            sty         hn
            ply
            sty         hq + 1
            ply
            sty         hq
            rts

; IN: hq, hn = a name.  OUT: C = 1 if it's one the evaluator binds: &_, &err, &code, or & and 1 to 3 digits.  Keeps hq, hn
cs_shared:
            lda         (hq)
            cmp         #'&'
            bne         @no
            lda         hn
            cmp         #2
            bcc         @no
            cmp         #6
            bcs         @no
            ldy         #1
            lda         (hq),y
            cmp         #'_'
            bne         :+
            lda         hn
            cmp         #2
            beq         @yes
            bra         @no
:
            ldx         #0
            cmp         #'e'
            beq         @word
            ldx         #w_word2 - w_words
            cmp         #'c'
            beq         @word
            lda         hn
            cmp         #5
            bcs         @no
@digit:
            lda         (hq),y
            cmp         #'0'
            bcc         @no
            cmp         #'9' + 1
            bcs         @no
            iny
            cpy         hn
            bcc         @digit
@yes:
            sec
            rts
@word:
            lda         hn
            cmp         w_words,x
            bne         @no
            inx
:
            lda         (hq),y
            cmp         w_words,x
            bne         @no
            inx
            iny
            cpy         hn
            bcc         :-
            bra         @yes
@no:
            clc
            rts

; hq, hn = the name of the symbol .A, .X (in the window)
cs_name:
            jsr         cs_first
            jsr         blob_data
            MOVW        hq, hp
            rts

; The same, a copy of it in the task's RAM (scratch): intern's, which looks through other banks
cs_copy:
            jsr         cs_name
            ldy         #0
:
            lda         (hq),y
            sta         scratch,y
            iny
            cpy         hn
            bne         :-
            lda         #<scratch
            sta         hq
            lda         #>scratch
            sta         hq + 1
            rts

; cs_guard's, in a scope: the symbol .A, .X
cs_guard3:
            sta         w_val
            stx         w_val + 1
            jsr         cs_evals
            bcs         cs_sherr
            rts
; ex = the error: the symbol w_val can't be a scope's global.  OUT: C = 1 (no room: ex the error kept for that)
cs_sherr:
            jsr         nu_begin
            lda         #$27
            jsr         out_byte
            lda         w_val
            ldx         w_val + 1
            FARN        1, out_name
            LDAX        s_csshared
            jsr         msg_out
            jsr         nu_end
            bcs         @nomem
            jsr         cs_perm
            bcs         @nomem
            sec
            rts
@nomem:
            MOVW        ex, nomem_err
            sec
            rts

.segment "RODATA3"
w_words:    .byte       4, "err"                            ; (The names &err and &code: each its length, what's after the &)
w_word2:    .byte       5, "code"
s_perm:     .byte       "perm"

.segment "RODATA4"                                          ; (Messages: read through msg_out, msg_err)
s_noexit:   .byte       "'exit': not allowed here", 0
s_nonote:   .byte       "'on-note': not allowed here", 0
s_csnames:  .byte       "'new-scope' expects a list of names", 0
s_csname:   .byte       "'new-scope' expects names, or {name value}", 0
s_csmany:   .byte       "'new-scope': more than 250 names", 0
s_cshash:   .byte       "'new-scope' expects a hash of options after the names", 0
s_csoption: .byte       "'new-scope': there's no option ", 0
s_csnew:    .byte       "'new-scope': ", 0
s_csruns:   .byte       "A scope runs a list of expressions, or a function with its arguments", 0
s_csshared: .byte       "' can't be defined in a scope", 0
s_cscode:   .byte       "Code can't pass into a scope or out of it: ", 0
s_csfexpr:  .byte       "An fexpr can't pass into a scope or out of it", 0
s_cstoodeep: .byte      "Too deep: a value nested more than 250 deep", 0
s_dots:     .byte       "...", 0

.segment "CODE6"

; A collection's end: is what's in use past the memory limit that's on?
lim_look:
            lda         lim_msc + 1
            beq         @rts
            jsr         lim_full
            bcc         @rts
            lda         lim_over
            bne         @rts
            lda         #OV_MEM
            sta         lim_over
            lda         #$80
            tsb         intr
@rts:
            rts

; OUT: C = 1 if more's in use than the memory limit lets.  Keeps hp to ht
lim_full:
            jsr         lim_used
            clc                                             ; (In use, less the most and 1)
            lda         lim_u
            sbc         lim_most
            lda         lim_u + 1
            sbc         lim_most + 1
            rts

; lim_u = the heap in use, in 256 bytes (as a collection leaves it, or with what's to be collected): the cells' pages (512
; bytes) with any, the blobs
lim_used:
            lda         cell_banks
            asl
            asl
            asl
            asl
            sec
            sbc         #IMM_PAGES
            sec
            sbc         free_pages
            stz         lim_u + 1
            asl
            sta         lim_u
            rol         lim_u + 1
            ldx         #0
@bank:
            cpx         blob_banks
            bcs         @rts
            lda         lim_u
            adc         blob_thi,x
            sta         lim_u
            bcc         :+
            inc         lim_u + 1
:
            inx
            bra         @bank
@rts:
            rts

.segment "CODE8"

; ---- new-scope, and the wall (in this bank for the third's room, 2026-12-26)

; The third bank's, called from here
c8_begin:
            FARN        3, nu_begin
            rts
c8_end:
            FARN        3, nu_end
            rts
c8_u32:
            FARN        3, n_to_u32
            rts
c8_empty:
            FARN        3, cs_empty
            rts
; ex, an error, given the code hq, hn (cs_code, but its name in this bank)
c8_code:
            lda         #PK_ATOM
            jsr         intern
            bcs         c8_rts
            lda         ex
            ldx         ex + 1
            jsr         deref
            ldy         #2
            lda         hv
            sta         (hp),y
            iny
            lda         hv + 1
            sta         (hp),y
            lda         #0
            clc
c8_rts:
            rts
; hq, hn = the name of the symbol .A, .X (in the window); a copy of it in the task's RAM (cs_name's, cs_copy's)
c8_name:
            jsr         c8_first
            jsr         blob_data
            MOVW        hq, hp
            rts
c8_copy:
            jsr         c8_name
            ldy         #0
:
            lda         (hq),y
            sta         scratch,y
            iny
            cpy         hn
            bne         :-
            lda         #<scratch
            sta         hq
            lda         #>scratch
            sta         hq + 1
            rts
; .A, .X = the second item of the list .A, .X; its first; its rest (cs_second's, cs_first's, cs_rest's)
c8_second:
            ldy         #1
            jsr         cell_get
c8_first:
            ldy         #0
            jmp         cell_get
c8_rest:
            ldy         #1
            jmp         cell_get
; The error .A, .X (a message), or ex, the built-in's value: its arguments dropped (cs_error's, cs_value's, cs_drop's)
c8_error:
            jsr         msg_err
            bcs         c8_rts
            MOVW        ex, hv
c8_value:
            jsr         c8_drop
            lda         #0
            clc
            rts
c8_drop:
            stz         ev_inargs
            jmp         drop_args

; ---- (new-scope names [options])

; The scope's cell made, its options in it; then the call (scope cell names value ...) evaluated, whose arguments are
; the names' values, each's the name itself or {name value}'s value: cs_make, with the cell not made yet
cs_new:
            lda         (argp)                              ; (Its names: a list, its scope's frame the values')
            sta         w_cur
            ldy         #1
            lda         (argp),y
            sta         w_cur + 1
            tax
            lda         w_cur
            jsr         list_kind
            cmp         #PK_SCOPED
            bne         :+
            lda         w_cur
            ldx         w_cur + 1
            jsr         c8_rest
            sta         ee
            stx         ee + 1
:
            lda         w_cur
            ldx         w_cur + 1
            jsr         q_conses
            bcc         :+
            LDAX        s_csnames
            bra         c8_error
:
            sta         w_cur
            stx         w_cur + 1
            jsr         count_list
            cmp         #CS_NAMES + 1
            bcc         :+
            LDAX        s_csmany
            bra         c8_error
:
            jsr         c8_empty
            bcc         @lb964
            jmp         c8_rts
@lb964:
            MOVW        w_head, hv
            jsr         cs_options
            bcc         :+
            rts
:
            lda         w_bad
            beq         @lb963
            jmp         c8_value
@lb963:
            stz         w_out
            stz         w_out + 1
            lda         #W_SEXPR
            sta         w_kind
            lda         #<(BUILTIN0 + 2 * BIN_BRIDGE)
            sta         w_val
            lda         #>(BUILTIN0 + 2 * BIN_BRIDGE)
            sta         w_val + 1
            jsr         w_append
            bcc         @lb962
            jmp         @rts
@lb962:
            MOVW        w_val, w_head
            jsr         w_append
            bcs         @rts
            MOVW        w_val, w_cur
            jsr         w_append
            bcs         @rts
@name:
            lda         w_cur
            ldx         w_cur + 1
            bne         :+
            jmp         @call
:
            jsr         c8_first
            sta         w_val
            stx         w_val + 1
            jsr         kind_of
            cmp         #PK_SYMBOL
            beq         @add
            lda         w_val                               ; ({name value}: the value)
            jsr         q_conses
            bcs         @bad
            sta         w_val
            stx         w_val + 1
            jsr         count_list
            cmp         #2
            bne         @bad
            lda         w_val
            ldx         w_val + 1
            jsr         c8_first
            jsr         kind_of
            cmp         #PK_SYMBOL
            bne         @bad
            lda         w_val
            ldx         w_val + 1
            jsr         c8_second
            sta         w_val
            stx         w_val + 1
@add:
            jsr         w_append
            bcs         @rts
            lda         w_cur
            ldx         w_cur + 1
            jsr         c8_rest
            sta         w_cur
            stx         w_cur + 1
            bra         @name
@bad:
            LDAX        s_csname
            jmp         c8_error
@call:
            MOVW        ex, w_out
            jsr         c8_drop
            lda         #2
            clc
@rts:
            rts

; Its options (the second argument, a hash), in the cell w_head.  OUT: C = 1 if there's no room; w_bad <> 0 and ex the
; error, if they aren't
cs_options:
            stz         w_bad
            lda         cn
            cmp         #2
            bcs         @lb954
            jmp         @done
@lb954:
            ldy         #2
            lda         (argp),y
            sta         et
            iny
            lda         (argp),y
            sta         et + 1
            tax
            lda         et
            jsr         kind_of
            cmp         #PK_HASH
            beq         :+
            inc         w_bad
            LDAX        s_cshash
            jsr         msg_err
            bcc         @lb953
            jmp         @rts
@lb953:
            MOVW        ex, hv
            rts
:
            lda         et
            jsr         w_real
            ldy         #H_ITEMS
            jsr         cell_get
@entry:
            sta         w_out
            stx         w_out + 1
            cpx         #0
            bne         :+
            jmp         @done
:
            jsr         c8_first
            sta         w_last
            stx         w_last + 1
            jsr         kind_of                             ; (A tag of the hash's own: no more entries)
            cmp         #PK_QCONS
            beq         :+
            jmp         @done
:
            lda         w_last                              ; (Its key: an atom, one of o_names)
            ldx         w_last + 1
            jsr         c8_first
            sta         w_val
            stx         w_val + 1
            jsr         kind_of
            cmp         #PK_ATOM
            bne         @none
            lda         w_val
            jsr         c8_name
            ldx         #0
@name:
            ldy         #0
:
            lda         o_names,x
            beq         @other
            cmp         (hq),y
            bne         @other
            inx
            iny
            cpy         hn
            bcc         :-
            lda         o_names,x
            beq         @found
@other:
            lda         o_names,x
            beq         :+
            inx
            bra         @other
:
            inx
            cpx         #o_names_n
            bcc         @name
@none:
            inc         w_bad
            jsr         c8_begin                            ; ("'new-scope': there's no option :x")
            LDAX        s_csoption
            jsr         msg_out
            jsr         cs_key
            jmp         c8_end
@range:
            inc         w_bad
            jsr         c8_begin                            ; ("'new-scope': :ms is a number from 1 to 1000000")
            LDAX        s_csnew
            jsr         msg_out
            jsr         cs_key
            LDAX        s_csrange
            jsr         out_text
            jmp         c8_end
@found:
            stx         cs_i
            lda         w_last                              ; (Its value)
            ldx         w_last + 1
            jsr         c8_second
            sta         w_f
            stx         w_f + 1
            ldy         cs_i
            cpy         #O_LIBRARY
            bne         @number
            cpx         #0                                  ; (:library: anything but NIL)
            bne         :+
            tax
            beq         @next
:
            lda         #CSF_LIBRARY
            jsr         cs_flag
            bra         @next
@number:
            jsr         cs_million
            bcs         @range
            lda         cs_i
            cmp         #O_MS
            beq         :+
            jsr         cs_size
            bra         :++
:
            jsr         cs_time
:
            bcs         @rts
@next:
            lda         w_out
            ldx         w_out + 1
            jsr         c8_rest
            jmp         @entry
@done:
            clc
@rts:
            rts

; The option's key, w_val, out
cs_key:
            lda         w_val
            ldx         w_val + 1
            ldy         #1
            FARN        2, print_val
            rts
; The scope w_head's flag .A set
cs_flag:
            pha
            lda         w_head
            ldx         w_head + 1
            jsr         deref
            pla
            ora         (hp)
            sta         (hp)
            rts
; n_w32 = .A, .X, a number from 1 to 1000000.  OUT: C = 1 if it isn't one
cs_million:
            jsr         c8_u32
            bcs         @rts
            lda         n_w32 + 3
            bne         @no
            lda         #<1000000
            cmp         n_w32
            lda         #>1000000
            sbc         n_w32 + 1
            lda         #^1000000
            sbc         n_w32 + 2
            bcc         @no
            lda         n_w32
            ora         n_w32 + 1
            ora         n_w32 + 2
            beq         @no
            clc
            rts
@no:
            sec
@rts:
            rts

; :ms's value, w_f and n_w32: the scope w_head's time limit, in ticks (one more, as the first may be nearly over), and its
; error.  OUT: C = 1 if there's no room
cs_time:
            clc
            lda         n_w32
            adc         #MS_TICK - 1
            sta         n_w32
            bcc         :+
            inc         n_w32 + 1
            bne         :+
            inc         n_w32 + 2
:
            ldx         #24                                 ; (Divided by MS_TICK)
            lda         #0
@bit:
            asl         n_w32
            rol         n_w32 + 1
            rol         n_w32 + 2
            rol
            cmp         #MS_TICK
            bcc         :+
            sbc         #MS_TICK
            inc         n_w32
:
            dex
            bne         @bit
            inc         n_w32
            bne         :+
            inc         n_w32 + 1
            bne         :+
            inc         n_w32 + 2
:
            lda         #CSF_TIME
            jsr         cs_flag
            ldy         #CS_TICKS
            ldx         #0
:
            lda         n_w32,x
            sta         (hp),y
            iny
            inx
            cpx         #3
            bcc         :-
            jsr         c8_begin
            LDAX        s_cstime
            jsr         out_text
            jsr         cs_number
            LDAX        s_csms
            jsr         out_text
            jsr         c8_end
            bcs         cs_trts
            LDHQ        s_time, 4
            jsr         c8_code
            bcs         cs_trts
            ldy         #CS_TERR
; ex kept in the scope w_head's word .Y.  OUT: C = 0
cs_keep:
            MOVW        hv, w_head
            lda         ex
            ldx         ex + 1
            jsr         cell_set
            clc
cs_trts:
            rts

; :kb's value, or :mb's (cs_i which), w_f and n_w32: the scope w_head's memory limit, in 256 bytes (over what's in use, cs_make
; adds that), and its error; the smaller, if there are both.  OUT: C = 1 if there's no room
cs_size:
            lda         cs_i
            cmp         #O_MB
            bne         @kb
            lda         n_w32 + 2                           ; (A megabyte is 1024K, and past 4095K is all there is)
            ora         n_w32 + 1
            bne         @most
            lda         n_w32
            cmp         #4
            bcs         @most
            asl
            asl
            sta         n_w32 + 1
            stz         n_w32
            bra         @units
@kb:
            lda         n_w32 + 2
            bne         @most
            lda         n_w32 + 1
            cmp         #>4096
            bcc         @units
@most:
            lda         #<4095
            sta         n_w32
            lda         #>4095
            sta         n_w32 + 1
@units:
            asl         n_w32
            rol         n_w32 + 1
            asl         n_w32
            rol         n_w32 + 1
            lda         w_head
            ldx         w_head + 1
            jsr         deref
            ldy         #CS_MOST
            lda         (hp)
            and         #CSF_MEM
            beq         :+
            lda         n_w32
            cmp         (hp),y
            iny
            lda         n_w32 + 1
            sbc         (hp),y
            dey
            bcc         :+
            clc
            rts
:
            lda         n_w32
            sta         (hp),y
            iny
            lda         n_w32 + 1
            sta         (hp),y
            lda         #CSF_MEM
            jsr         cs_flag
            jsr         c8_begin
            LDAX        s_csmem
            jsr         out_text
            jsr         cs_number
            lda         cs_i
            cmp         #O_MB
            beq         :+
            LDAX        s_cskb
            bra         :++
:
            LDAX        s_csmb
:
            jsr         out_text
            jsr         c8_end
            bcc         @lb952
            jmp         cs_trts
@lb952:
            LDHQ        s_nomemc, 5
            jsr         c8_code
            bcc         @lb951
            jmp         cs_trts
@lb951:
            ldy         #CS_MERR
            jmp         cs_keep
; The option's value, w_f, out
cs_number:
            lda         w_f
            ldx         w_f + 1
            ldy         #1
            FARN        2, print_val
            rts

; The walk's registers let go of what they hold (roots: a scope's body, and so all of it, with the scope dropped)
w_clear:
            ldx         #15
:
            stz         vr,x
            dex
            bpl         :-
            rts

; ---- The wall

; ex, a value of the scope w_from's, taken across to w_to (w_code <> 0: code to be run there, its symbols w_to's of the same
; names).  OUT: C = 1 if there's no room; else ex = it there, or, w_bad <> 0, the error
w_walk:
            stz         w_bad
            lda         #<FIX(W_END)
            ldx         #0
            jsr         push
w_go:
            lda         ex
            lsr
            bcc         @lb955                              ; (A number)
            jmp         w_ret
@lb955:
            ldx         ex + 1
            cpx         #IMM_PAGES
            bcs         @cell
            cpx         #>BUILTIN0                          ; (NIL, T, a character; a built-in: itself in a scope, which
            bcc         w_ret                               ;   runs it there; the program has it wrapped)
            lda         w_to + 1
            bne         w_ret
            jmp         w_wrap
@cell:
            lda         pk,x
            cmp         #PK_QCONS
            bne         :+
            lda         #W_LIST
            jmp         w_list
:
            cmp         #PK_SCONS
            bne         :+
            lda         w_code
            beq         @code
            lda         #W_SEXPR
            jmp         w_list
:
            cmp         #PK_SCOPED                          ; (A list, without the frame it was written in)
            bne         :+
            lda         ex
            jsr         c8_first
            sta         ex
            stx         ex + 1
            bra         w_go
:
            cmp         #PK_SYMBOL
            bne         :+
            lda         w_code
            beq         @code
            jmp         w_symbol
@code:
            jmp         w_iscode
:
            cmp         #PK_HASH
            bne         :+
            jmp         w_ahash
:
            cmp         #PK_PARTIAL
            bne         :+
            jmp         w_apartial
:
            cmp         #PK_FUNC
            bne         w_ret
            lda         ex
            ldy         #3
            jsr         cell_get
            and         #FN_FEXPR
            bne         :+
            jmp         w_wrap
:
            LDAX        s_csfexpr
            jsr         msg_err
            bcs         w_nomem
            MOVW        ex, hv
            jsr         w_inval
            bcs         w_nomem
            bra         w_error

; ex, a value across: the level's it's in
w_ret:
            jsr         pop
            lsr
            beq         @end
            sta         w_kind
            POPV        w_last
            POPV        w_out
            POPV        w_cur
            POPV        w_head
            bra         w_got
@end:
            clc
            rts

; Ctrl-C; and ex the error: the levels dropped
w_intr:
            FARN        1, intr_err
            bcs         w_nomem
w_error:
            inc         w_bad
            jsr         w_unwind
            clc
            rts
w_nomem:
            jsr         w_unwind
            sec
            rts
w_unwind:
            jsr         pop
            lsr
            beq         @done
            jsr         pop
            jsr         pop
            jsr         pop
            jsr         pop
            bra         w_unwind
@done:
            rts

; ex, the item at w_cur across
w_got:
            lda         w_kind
            cmp         #W_HASH
            bne         :+
            jmp         w_hgot
:
            lda         w_out + 1                           ; (A copy's begun with the first that changed)
            bne         @append
            lda         w_cur
            ldx         w_cur + 1
            jsr         c8_first
            cmp         ex
            bne         @before
            cpx         ex + 1
            beq         w_next
@before:
            lda         w_head                              ; (Those before it)
            cmp         w_cur
            bne         :+
            lda         w_head + 1
            cmp         w_cur + 1
            beq         @append
:
            lda         w_head
            ldx         w_head + 1
            jsr         c8_first
            sta         w_val
            stx         w_val + 1
            jsr         w_append
            bcs         w_nomem
            lda         w_head
            ldx         w_head + 1
            jsr         c8_rest
            sta         w_head
            stx         w_head + 1
            bra         @before
@append:
            MOVW        w_val, ex
            jsr         w_append
            bcs         w_nomem
w_next:
            lda         w_cur
            ldx         w_cur + 1
            jsr         c8_rest
            sta         w_cur
            stx         w_cur + 1
            cpx         #0
            bne         w_item
            MOVW        ex, w_head                          ; (Its end: the list itself, or the copy)
            lda         w_out + 1
            beq         :+
            MOVW        ex, w_out
:
            dec         w_deep
            jmp         w_ret

; The list ex (the level's kind .A)
w_list:
            sta         w_kind
            jsr         w_deeper
            bcs         w_toodeep
            MOVW        w_head, ex
            MOVW        w_cur, ex
            stz         w_out
            stz         w_out + 1
w_item:
            bit         intr
            bpl         @lb954
            jmp         w_intr
@lb954:
            lda         w_cur
            ldx         w_cur + 1
            jsr         c8_first
            sta         ex
            stx         ex + 1
; ex, an item or a hash's value: across (one that's itself, at once)
w_one:
            lda         ex
            lsr
            bcc         @lb953
            jmp         w_got
@lb953:
            ldx         ex + 1
            cpx         #>BUILTIN0
            bcs         @lb952
            jmp         w_got
@lb952:
            cpx         #IMM_PAGES
            bcc         @in
            ldy         pk,x
            lda         w_same,y
            beq         @lb951
            jmp         w_got
@lb951:
@in:
            PUSHV       w_head
            PUSHV       w_cur
            PUSHV       w_out
            PUSHV       w_last
            lda         w_kind
            sec
            rol
            ldx         #0
            jsr         push
            jmp         w_go

; A level more.  OUT: C = 1 if that's too many
w_deeper:
            inc         w_deep
            lda         w_deep
            cmp         #W_DEEP + 1
            rts
w_toodeep:
            LDAX        s_cstoodeep
            jsr         msg_err
            bcs         @nomem
            MOVW        ex, hv
            jmp         w_error
@nomem:
            jmp         w_nomem

; w_val at the copy's end.  OUT: C = 1 if there's no room
w_append:
            MOVW        et, w_val
            stz         eu
            stz         eu + 1
            lda         #PK_QCONS
            ldx         w_kind
            cpx         #W_SEXPR
            bne         :+
            lda         #PK_SCONS
:
            jsr         make2
            bcs         @rts
            lda         w_out + 1
            bne         :+
            MOVW        w_out, hv
            bra         @last
:
            MOVW        et, hv                              ; (The last's rest: it)
            MOVW        hv, w_last
            lda         et
            ldx         et + 1
            ldy         #1
            jsr         cell_set
            MOVW        hv, et
@last:
            MOVW        w_last, hv
            clc
@rts:
            rts

; ex, a hash: a copy, its values across, its tags left
w_ahash:
            jsr         w_deeper
            bcs         w_toodeep
            lda         ex
            ldx         ex + 1
            jsr         w_real
            sta         ex
            stx         ex + 1
            lda         #PK_HASH
            jsr         cell_alloc
            bcc         :+
            jmp         w_nomem
:
            MOVW        w_head, hv
            lda         ex
            ldx         ex + 1
            ldy         #H_COUNT
            jsr         cell_get
            jsr         cell_set
            stz         w_out
            stz         w_out + 1
            lda         #W_HASH
            sta         w_kind
            lda         ex
            ldx         ex + 1
            ldy         #H_ITEMS
            jsr         cell_get
            sta         w_cur
            stx         w_cur + 1
            bra         w_entry
w_hnext:
            lda         w_cur
            ldx         w_cur + 1
            jsr         c8_rest
            sta         w_cur
            stx         w_cur + 1
; The entry at w_cur, {key value tag ...}: its value
w_entry:
            bit         intr
            bpl         :+
            jmp         w_intr
:
            lda         w_cur
            ldx         w_cur + 1
            beq         @end
            jsr         c8_first
            sta         ex
            stx         ex + 1
            jsr         kind_of                             ; (An atom, a tag of the hash's: no more)
            cmp         #PK_QCONS
            bne         @end
            lda         ex
            jsr         c8_second
            sta         ex
            stx         ex + 1
            jmp         w_one
@end:
            MOVW        hv, w_head
            lda         w_out
            ldx         w_out + 1
            ldy         #H_ITEMS
            jsr         cell_set
            MOVW        ex, w_head
            dec         w_deep
            jmp         w_ret
; ex, its value across: the entry itself, if that's the same and it has no tags; else {key ex}
w_hgot:
            lda         w_cur
            ldx         w_cur + 1
            jsr         c8_first
            sta         w_val
            stx         w_val + 1
            jsr         c8_rest
            sta         et
            stx         et + 1
            jsr         c8_rest
            cpx         #0
            bne         @new
            lda         et
            ldx         et + 1
            jsr         c8_first
            cmp         ex
            bne         @new
            cpx         ex + 1
            beq         @append
@new:
            MOVW        et, ex
            stz         eu
            stz         eu + 1
            lda         #PK_QCONS
            jsr         make2
            bcs         @nomem
            MOVW        eu, hv
            lda         w_val
            ldx         w_val + 1
            jsr         c8_first
            sta         et
            stx         et + 1
            lda         #PK_QCONS
            jsr         make2
            bcs         @nomem
            MOVW        w_val, hv
@append:
            jsr         w_append
            bcs         @nomem
            jmp         w_hnext
@nomem:
            jmp         w_nomem

; .A, .X = the hash .A, .X, or, a proxy, its hash
w_real:
            ldy         #H_FLAGS
            sta         et
            stx         et + 1
            jsr         cell_get
            and         #H_PROXY
            beq         :+
            lda         et
            ldx         et + 1
            ldy         #H_REAL
            jmp         cell_get
:
            lda         et
            ldx         et + 1
            rts

; ex, a symbol in code: the scope's of that name
w_symbol:
            lda         ex
            jsr         c8_copy
            lda         #PK_SYMBOL
            jsr         intern_here
            bcs         w_nomem2
            MOVW        ex, hv
            jmp         w_ret
w_nomem2:
            jmp         w_nomem

; ex, code: the error, its first W_SHOWN characters shown
w_iscode:
            jsr         c8_begin
            LDAX        s_cscode
            jsr         msg_out
            jsr         w_short
            jsr         c8_end
            bcs         w_nomem2
            jsr         w_inval
            bcs         w_nomem2
            jmp         w_error
w_inval:
            LDHQ        s8_inval, 5
            jmp         c8_code

; ex out as print shows it, its first W_SHOWN characters (freeze.inc's too)
w_short:
            MOVW        w_n, cap_len
            lda         cap_over
            sta         w_o
            lda         ex
            ldx         ex + 1
            ldy         #1
            FARN        2, print_val
            lda         w_n
            clc
            adc         #W_SHOWN
            sta         w_n
            bcc         :+
            inc         w_n + 1
:
            lda         w_n
            cmp         cap_len
            lda         w_n + 1
            sbc         cap_len + 1
            bcs         :+
            MOVW        cap_len, w_n                        ; (More: cut)
            lda         w_o
            sta         cap_over
            LDAX        s_dots
            jsr         msg_out
:
            rts

; ex, partially applied: a scope is itself; one that's wrapped too, but home it's what it was; any other is wrapped
w_apartial:
            lda         ex
            jsr         w_isbridge
            bcs         w_wrap
            sta         et
            stx         et + 1
            jsr         c8_first
            sta         w_val
            stx         w_val + 1
            jsr         kind_of
            cmp         #PK_SCOPE
            beq         @same
            lda         et
            ldx         et + 1
            jsr         c8_second
            cmp         w_to
            bne         @same
            cpx         w_to + 1
            bne         @same
            MOVW        ex, w_val
@same:
            jmp         w_ret

; IN: .A, .X = a partially applied built-in.  OUT: C = 0, .A, .X = its values, if it's the bridge (a scope, or a function
; wrapped); else C = 1
w_isbridge:
            sta         et
            stx         et + 1
            jsr         c8_first
            cpx         #>(BUILTIN0 + 2 * BIN_BRIDGE)
            bne         @no
            cmp         #<(BUILTIN0 + 2 * BIN_BRIDGE)
            beq         @yes
            cmp         #<(BUILTIN0 + 2 * BIN_BRIDGEE)
            bne         @no
@yes:
            lda         et
            ldx         et + 1
            jsr         c8_rest
            clc
            rts
@no:
            sec
            rts

; ex, a function, wrapped: the built-in scope partially applied to it and w_from (one that takes errors: the one that does)
w_wrap:
            lda         w_from
            cmp         w_to
            bne         :+
            lda         w_from + 1
            cmp         w_to + 1
            bne         :+
            jmp         w_ret
:
            MOVW        cf, ex
            ldx         ex + 1
            jsr         kind_of
            cmp         #PK_PARTIAL
            bne         :+
            lda         cf
            ldx         cf + 1
            jsr         c8_first
            sta         cf
            stx         cf + 1
:
            FARN        1, takes_err
            ror         w_tk
            MOVW        et, w_from
            stz         eu
            stz         eu + 1
            lda         #PK_QCONS
            jsr         make2
            bcc         @lb950
            jmp         w_nomem2
@lb950:
            MOVW        eu, hv
            MOVW        et, ex
            lda         #PK_QCONS
            jsr         make2
            bcs         @nomem
            lda         #<(BUILTIN0 + 2 * BIN_BRIDGE)
            bit         w_tk
            bpl         :+
            lda         #<(BUILTIN0 + 2 * BIN_BRIDGEE)
:
            jsr         w_applied
            bcs         @nomem
            jmp         w_ret
@nomem:
            jmp         w_nomem

; ex = the bridge (its value's low byte .A) partially applied to the values hv.  OUT: C = 1 if there's no room
w_applied:
            sta         et
            lda         #>(BUILTIN0 + 2 * BIN_BRIDGE)
            sta         et + 1
            MOVW        eu, hv
            lda         #PK_PARTIAL
            jsr         make2
            bcs         :+
            MOVW        ex, hv
            clc
:
            rts
.assert     >(BUILTIN0 + 2 * BIN_BRIDGE) = >(BUILTIN0 + 2 * BIN_BRIDGEE), error, "scopes.inc: the two bridges' high bytes the same"

.segment "RODATA8"
; <> 0: a value of this kind is the same across the wall (a string, a number, an error, an atom, a stream, a buffer)
w_same:     .byte       0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 1                  ; (PK_NONE to PK_ERROR)
            .byte       0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 1                     ; (PK_PARTIAL to PK_BUFFER)
.assert     * - w_same = PK_KINDS, error, "scopes.inc: a kind each (w_same)"
o_names:    .byte       "library", 0, "ms", 0, "mb", 0, "kb", 0 ; (new-scope's options, and where each's name ends)
o_names_n       = * - o_names
O_LIBRARY       = 7
O_MS            = 10
O_MB            = 13
O_KB            = 16
s_csrange:  .byte       " is a number from 1 to 1000000", 0         ; (These in this bank: out_text's)
s_cstime:   .byte       "Out of time: more than ", 0
s_csmem:    .byte       "Out of memory: more than ", 0
s_csms:     .byte       " ms", 0
s_csmb:     .byte       " MB", 0
s_cskb:     .byte       " KB", 0
s_time:     .byte       "time"
s_nomemc:   .byte       "nomem"
s8_inval:   .byte       "inval"

.segment "CODE8"

; ---- The limits

; A run in the scope w_t starts, which has limits: what's on now pushed (the errors' scopes last: K_SCOPE's frame is next, and
; cs_leave looks for on-note's below that by a byte no reference has), then each of its limits put on, if it's less than that
lim_enter:
            inc         lim_busy
            ldy         #0
:
            ldx         lim_until,y
            lda         #1                                  ; (A byte: a fixnum, its high one)
            jsr         push
            iny
            cpy         #3
            bcc         :-
            lda         lim_most
            sec
            rol
            tay
            lda         lim_most + 1
            rol
            tax
            tya
            jsr         push
            PUSHV       lim_tsc
            PUSHV       lim_msc
            jsr         lim_now
            jsr         lim_left
            lda         w_t
            ldx         w_t + 1
            jsr         deref
            lda         (hp)
            and         #CSF_TIME
            beq         @memory
            ldy         #CS_TICKS
            lda         lim_tsc + 1
            beq         @time
            lda         lim_d + 2                           ; (Past already: that stays)
            bmi         @memory
            lda         (hp),y                              ; (Less than what's left?)
            cmp         lim_d
            iny
            lda         (hp),y
            sbc         lim_d + 1
            iny
            lda         (hp),y
            sbc         lim_d + 2
            bcs         @memory
            ldy         #CS_TICKS
@time:
            clc
            lda         (hp),y
            adc         lim_last
            sta         lim_until
            iny
            lda         (hp),y
            adc         lim_last + 1
            sta         lim_until + 1
            iny
            lda         (hp),y
            adc         lim_last + 2
            sta         lim_until + 2
            MOVW        lim_tsc, w_t
@memory:
            lda         (hp)
            and         #CSF_MEM
            beq         @set
            ldy         #CS_MOST
            lda         lim_msc + 1
            beq         :+
            lda         (hp),y
            cmp         lim_most
            iny
            lda         (hp),y
            sbc         lim_most + 1
            dey
            bcs         @set
:
            lda         (hp),y
            sta         lim_most
            iny
            lda         (hp),y
            sta         lim_most + 1
            MOVW        lim_msc, w_t
@set:
            jsr         lim_arm
            stz         lim_busy
            rts

; That run has ended: what was on before is again.  If what it had was over it's over still if that's past too, else not (Ctrl-C:
; as it is)
lim_leave:
            inc         lim_busy
            lda         lim_over                            ; (Over, and it ends with an error, the heap's "out of memory"
            beq         @given                              ;   perhaps: the limit's)
            cmp         #OV_INTR
            beq         @given
            ldx         ex + 1
            cpx         #IMM_PAGES
            bcc         @given
            lda         ex
            lsr
            bcs         @given
            lda         pk,x
            cmp         #PK_ERROR
            bne         @given
            jsr         lim_err
@given:
            MOVW        lim_d, lim_most
            POPV        lim_msc
            POPV        lim_tsc
            jsr         pop
            tay
            txa
            lsr
            sta         lim_most + 1
            tya
            ror
            sta         lim_most
            ldy         #2
:
            jsr         pop
            txa
            sta         lim_until,y
            dey
            bpl         :-
            lda         lim_over
            cmp         #OV_TIME                            ; (lim_arm says, again)
            beq         @over
            cmp         #OV_MEM
            bne         @arm
            lda         lim_msc + 1
            beq         @over
            lda         lim_d                               ; (The same limit?)
            cmp         lim_most
            bne         @over
            lda         lim_d + 1
            cmp         lim_most + 1
            beq         @arm
@over:
            stz         lim_over
            lda         #$80
            trb         intr
@arm:
            jsr         lim_now
            jsr         lim_arm
            stz         lim_busy
            rts

; The note NOTE_ALARM, while a time limit's on (hylang.s's notes, between any two instructions): its time has come, or it's time
; for another alarm
lim_alarm:
            lda         lim_busy                            ; (lim_arm's coming)
            beq         :+
            rts
:
            jsr         lim_now
; The alarm set for lim_until's time (32,767 ticks at most: then another), or none if no time limit's on.  If that's past, it's over
lim_arm:
            lda         #0
            tax
            ldy         lim_tsc + 1
            beq         @alarm
            jsr         lim_left
            lda         lim_d + 2
            bmi         @over
            ora         lim_d
            ora         lim_d + 1
            beq         @over
            lda         lim_d
            ldx         lim_d + 1
            bmi         @most
            ldy         lim_d + 2
            beq         @alarm
@most:
            lda         #$FF
            ldx         #$7F
@alarm:
            jmp         ALARM
@over:
            lda         lim_over
            bne         :+
            lda         #OV_TIME
            sta         lim_over
:
            lda         #$80
            tsb         intr
            rts
; lim_last = the tick count, with its turns (24 bits)
lim_now:
            jsr         TICKS
            tay
            cmp         lim_last
            txa
            sbc         lim_last + 1
            bcs         :+
            inc         lim_last + 2
:
            sty         lim_last
            stx         lim_last + 1
            rts
; lim_d = the ticks left then, till lim_until (24 bits, signed)
lim_left:
            sec
            lda         lim_until
            sbc         lim_last
            sta         lim_d
            lda         lim_until + 1
            sbc         lim_last + 1
            sta         lim_d + 1
            lda         lim_until + 2
            sbc         lim_last + 2
            sta         lim_d + 2
            rts

; What's over in a scope's run (intr's bit 7 is set, and stays so): OUT: C = 0 and ex = the limit's error; C = 1 if it's Ctrl-C
lim_err:
            lda         lim_over
            bne         :+
            lda         #OV_INTR
            sta         lim_over
:
            cmp         #OV_INTR
            bcs         @rts
            cmp         #OV_TIME
            bne         :+
            lda         lim_tsc
            ldx         lim_tsc + 1
            ldy         #CS_TERR
            bra         :++
:
            lda         lim_msc
            ldx         lim_msc + 1
            ldy         #CS_MERR
:
            jsr         cell_get
            sta         ex
            stx         ex + 1
            clc
@rts:
            rts

; No scope's code runs, and there's no limit (the stack made empty)
lim_off:
            inc         lim_busy
            stz         cs_cur
            stz         cs_cur + 1
            stz         cs_in
            stz         lim_msc
            stz         lim_msc + 1
            lda         lim_over
            beq         :+
            stz         lim_over
            lda         #$80
            trb         intr
:
            lda         lim_tsc + 1
            beq         :+
            stz         lim_tsc
            stz         lim_tsc + 1
            jsr         lim_arm
:
            stz         lim_busy
            rts

; ---- The library's values

; Before the library's loaded: each name with a value marked (its number $FF), the built-ins'.  OUT: ex = (load "globals");
; C = 1 if there's no room
lib_mark:
            lda         #1
            sta         lb_first
            jsr         lib_each
            LDHQ        s_globals, s_globals_n
            jsr         string_make
            bcc         @lb952
            jmp         lb_rts
@lb952:
            MOVW        et, hv
            stz         eu
            stz         eu + 1
            lda         #PK_SCONS
            jsr         make2
            bcc         @lb951
            jmp         lb_rts
@lb951:
            MOVW        eu, hv
            lda         #<(BUILTIN0 + 2 * BIN_LOAD)
            sta         et
            lda         #>(BUILTIN0 + 2 * BIN_LOAD)
            sta         et + 1
            lda         #PK_SCONS
            jsr         make2
            bcc         @lb950
            jmp         lb_rts
@lb950:
            MOVW        ex, hv
            rts
; ... and after: each other name with a value the library's, numbered from 1 in its symbol, its value kept in lib_vals (a
; cell of up to 8 cells, of 32 values each); a built-in's number 0.  OUT: C = 1 if there's no room
lib_note:
            stz         lb_first
            lda         #PK_FRAME64
            jsr         cell_alloc
            bcc         @lb951
            jmp         lb_rts
@lb951:
            MOVW        lib_vals, hv
            stz         lb_n
            jsr         lib_cell
            bcc         @lb950
            jmp         lb_rts
@lb950:
lib_each:
            ldx         #0
@bucket:
            stx         lb_i
            lda         sym_lo,x
            sta         ex
            lda         sym_hi,x
            sta         ex + 1
@symbol:
            lda         ex + 1
            bne         :+
            jmp         @next
:
            tax
            lda         pk,x
            cmp         #PK_SYMBOL
            bne         @on
            lda         ex
            ldy         #1
            jsr         cell_get
            cmp         #<UNBOUND
            bne         :+
            cpx         #>UNBOUND
            beq         @on
:
            sta         et
            stx         et + 1
            lda         ex
            ldx         ex + 1
            jsr         deref
            ldy         #7
            lda         lb_first
            beq         :+
            lda         #$FF
            sta         (hp),y
            bra         @on
:
            lda         (hp),y
            inc         a
            bne         @library
            sta         (hp),y                              ; (A built-in's)
            bra         @on
@library:
            inc         lb_n
            beq         @full                               ; (255 at most)
            lda         lb_n
            sta         (hp),y
            and         #31
            bne         :+
            jsr         lib_cell
            bcs         lb_rts
:
            lda         lb_n
            lsr
            lsr
            lsr
            lsr
            lsr
            tay
            lda         lib_vals
            ldx         lib_vals + 1
            jsr         cell_get
            sta         hv
            stx         hv + 1
            lda         lb_n
            and         #31
            tay
            lda         et
            ldx         et + 1
            jsr         cell_set
@on:
            lda         ex
            ldx         ex + 1
            ldy         #2
            jsr         cell_get
            sta         ex
            stx         ex + 1
            jmp         @symbol
@full:
            dec         lb_n
            bra         @on
@next:
            ldx         lb_i
            inx
            beq         :+
            jmp         @bucket
:
            clc
lb_rts:
            rts
s_globals:  .byte       "hylib"                             ; (globals.hl, then hylang's own)
s_globals_n = * - s_globals
; Another cell for lb_n's values
lib_cell:
            lda         #PK_FRAME64
            jsr         cell_alloc
            bcs         @rts
            lda         hv
            ldx         hv + 1
            phx
            pha
            MOVW        hv, lib_vals
            lda         lb_n
            lsr
            lsr
            lsr
            lsr
            lsr
            tay
            pla
            plx
            jsr         cell_set
            clc
@rts:
            rts

.code
