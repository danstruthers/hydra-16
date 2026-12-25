; ****************************************************************************
; runs.inc - a stopped run as text, and back (docs/design/plans/FREEZE.md, 8c): freeze.inc's (freeze k) and (thaw text scope), of the
; rest of a run that pause gives (prompt.inc: its frames' words, a list).  With it, in hylang's library module hywire (bank 9 here).
;   (run version {step ...} {thing ...}): each step a frame, the innermost first: {code word ...}, its words from the top of the
; stack down, as fz_kinds has them for each frame; a call's (K_ARG) last, its arguments, from the last to the first, and its function
; whole (a wrapped function's or a rest's own values aren't among them, as they are on the stack: fz_call, th_uncall).  A thing is
; what a run shares and changes, by its number (from 1): (env parent {name value} ...), the variables of a call or a let, inside
; those of the thing parent (0: the scope's own names), which is always before it; (hash {key value tag ...} ... tag ...).
;   A value is freeze's data, and  (at n), the hash n;  (self n), its methods' own view of it (&0);  (in n x), the code x, with the
; variables n;  (code x), code alone;  (the name), the function of that name in the scope (the one it's thawed into has its own);
; (bound f value ...), a built-in partially applied;  (fun n {names} {code});  (error "message" code);  (rest {step ...}), another
; run's.  Code is as it's written, and ("value" x) in it is a value.
;   thaw makes nothing that hylang could not have made: each word is checked for its kind (whoever has the text can change it), so
; it can do what code in the scope could, and no more.
;   RUN_VERSION: another whenever the frames are (eval.inc's K_*, their words; forms.inc's W_*): a run's text from another is an
; error.  FRAMES_CRC is of the lines that say them (tests.js's hyruns works it out again).

RUN_VERSION     = 1
FRAMES_CRC      = $52AA

RW_END          = 0             ; What each word of a frame is (fz_kinds): no more ...
RW_ARGS         = 1             ;   a call's arguments: any values ...
RW_VALUE        = 2             ;   any value ...
RW_LIST         = 3             ;   a list of values, maybe empty (its conses) ...
RW_HASH         = 4             ;   a hash ...
RW_FN           = 5             ;   a call's function: not a special form ...
RW_ENV          = 6             ;   a scope: variables, by their thing's number (0: none) ...
RW_FRAME        = 7             ;   the same, but not 0 ...
RW_NAME         = 8             ;   a name ...
RW_NUM          = 9             ;   a whole number ...
RW_KIND         = 10            ;   which of def, set and set! ...
RW_WALK         = 11            ;   which walk (W_*) ...
RW_CODE         = 12            ;   code: a list, maybe empty (from here to RW_ITEM: read as code) ...
RW_CODE1        = 13            ;   a list with something in it ...
RW_NAMES        = 14            ;   a list of names ...
RW_CASES        = 15            ;   a list of lists ...
RW_ITEM         = 16            ;   an expression, in a list; NIL: none (UNBOUND)

.bss
fz_run:     .res        1                                   ; <> 0: writing a run
fz_w:       .res        2                                   ; The scope whose functions' names they go by (NIL: the program's)
fz_n:       .res        2                                   ; The things, counted
fz_k:       .res        2                                   ; (One's number; a frame's words; a chain of symbols)
fz_o:       .res        1                                   ; (A word's place in fz_kinds)
fz_t:       .res        2                                   ; (The frames left, a fixnum)
fz_sep:     .res        1                                   ; <> 0: the next is a list's first: no space before it
fz_sp:      .res        1                                   ; The 65C02's stack as freeze began (no room: back to there)
fz_lv:      .res        2                                   ; The last value whose name was looked for and found, its symbol
fz_ls:      .res        2
th_run:     .res        1                                   ; <> 0: reading a run
th_k:       .res        2                                   ; (A number)
th_o:       .res        1                                   ; (A word's kind)

.segment "CODE9"

; ---- freeze

; ex, a run's rest (its words: a list in a list): the run
fz_rest:
            lda         #1
            sta         fz_sep
            ldx         fz_run
            bne         @rest
            sta         fz_run
            stz         fz_things
            stz         fz_things + 1
            stz         fz_n
            stz         fz_n + 1
            stz         fz_lv + 1
            LDAX        s_fzrun
            jsr         out_text
            ldx         #')'
            jsr         fz_closer
            lda         #TAG(FZ_THINGS)
            jsr         fz_tag
            bra         @steps
@rest:
            LDAX        s_fzrest
            jsr         out_text
            ldx         #')'
            jsr         fz_closer
@steps:
            lda         #' '
            jsr         out_byte
            lda         #'{'
            ldx         #'}'
            jsr         fz_open
            ldy         #1                                  ; (Its words, on the stack as they were; the frames counted)
            jsr         fz_word
            jsr         fz_car
            ldy         #0
            jsr         th_word
            sta         fz_t
            stx         fz_t + 1
@word:
            ldy         #1
            jsr         fz_word
            ldx         ex + 1
            beq         @all
            ldy         #0
            jsr         th_word
            jsr         push
            bra         @word
@all:
            PUSHV       fz_t
            lda         #TAG(FZ_STEP)
            jsr         fz_tag
            jmp         fz_next

; A frame: a space, {, its code, and its words to do
fz_step:
            POPV        fz_t
            cpx         #0
            bne         :+
            cmp         #<FIX(0)
            bne         :+
            stz         fz_sep                              ; (None at all: as if there'd been one)
            jmp         fz_next
:
            sec                                             ; (One less left)
            sbc         #2
            sta         fz_t
            bcs         :+
            dec         fz_t + 1
:
            jsr         fz_space
            lda         #'{'
            jsr         out_byte
            jsr         pop                                 ; (Its code, a fixnum)
            lsr
            pha
            ldx         #0
            jsr         out_dec
            stz         fz_k
            stz         fz_k + 1
            plx
            lda         fz_offs,x
            sta         fz_o
            cpx         #K_ARG
            bne         :+
            jsr         fz_call
:
            lda         fz_k                                ; (The arguments of a call's)
            ldx         fz_k + 1
            jsr         fix_ax
            pha
            phx
            PUSHV       fz_t
            plx
            pla
            jsr         push
            lda         fz_o
            sec
            rol
            ldx         #0
            jsr         push
            lda         #TAG(FZ_WORD)
            jsr         fz_tag
            jmp         fz_next

; A frame's next word: [words... frames left, arguments left, its place]
fz_word1:
            jsr         pop
            lsr
            sta         fz_o
            jsr         pop
            jsr         unfix
            sta         fz_k
            stx         fz_k + 1
            ldx         fz_o
            lda         fz_kinds,x
            beq         @end                                ; (RW_END)
            cmp         #RW_ARGS
            bne         @one
            lda         fz_k
            ora         fz_k + 1
            beq         @end
            lda         fz_k
            bne         :+
            dec         fz_k + 1
:
            dec         fz_k
            lda         #RW_VALUE
            bra         @word
@end:
            lda         #'}'
            jsr         out_byte
            lda         #TAG(FZ_STEP)
            jsr         fz_tag
            jmp         fz_next
@one:
            inc         fz_o
@word:
            sta         th_o
            POPV        fz_t
            POPV        ex
            PUSHV       fz_t
            lda         fz_k
            ldx         fz_k + 1
            jsr         fix_ax
            jsr         push
            lda         fz_o
            sec
            rol
            ldx         #0
            jsr         push
            lda         #TAG(FZ_WORD)
            jsr         fz_tag
            lda         #' '
            jsr         out_byte
            lda         th_o
            cmp         #RW_CODE
            bcs         @code
            cmp         #RW_NAME
            bcs         @leaf
            cmp         #RW_ENV
            bcs         @env
            jmp         fz_value
@env:
            jsr         fz_env
            jmp         fz_next
@leaf:
            jmp         fz_leaf
@code:
            cmp         #RW_ITEM
            beq         @item
            lda         ex + 1                              ; (NIL, or a list, whatever its conses are)
            beq         @leaf
            inc         fz_m
            jmp         fz_list
@item:
            lda         ex + 1
            bne         :+
            lda         ex
            cmp         #<UNBOUND
            bne         :+
            stz         ex
            bra         @leaf
:
            lda         #'{'
            ldx         #'}'
            jsr         fz_open
            inc         fz_m
            jmp         fz_value

; A call's frame on the stack, [arguments... cf cr ee cn], its code popped: cn off (fz_k), and if cf is one whose own values are
; among the arguments (a rest, a function wrapped), it partially applied to them again
fz_call:
            jsr         pop
            jsr         unfix
            sta         fz_k
            stx         fz_k + 1
            POPV        w_t
            POPV        w_c
            POPV        w_f
            ldy         #1
            cpx         #>(BUILTIN0 + 2 * BIN_REST)
            bne         :+
            cmp         #<(BUILTIN0 + 2 * BIN_REST)
            beq         @own
:
            iny
            cpx         #>(BUILTIN0 + 2 * BIN_BRIDGE)
            bne         @lb900
            cmp         #<(BUILTIN0 + 2 * BIN_BRIDGE)
            beq         @own
            cmp         #<(BUILTIN0 + 2 * BIN_BRIDGEE)
            beq         @own
@lb900:
            jmp         @back
@own:
            sty         th_o                                ; (How many)
            stz         fz_lv + 1                           ; (A new cell, perhaps where one looked for was)
            stz         w_out
            stz         w_out + 1
            MOVW        th_k, fz_k
@arg:
            lda         th_k                                ; (The arguments, a list: w_out)
            ora         th_k + 1
            beq         @all
            lda         th_k
            bne         :+
            dec         th_k + 1
:
            dec         th_k
            POPV        et
            MOVW        eu, w_out
            jsr         fz_cons
            MOVW        w_out, hv
            bra         @arg
@all:
            lda         w_out                               ; (Its own: the first, or two)
            ldx         w_out + 1
            ldy         #0
            jsr         cell_get
            sta         w_val
            stx         w_val + 1
            jsr         @first
            stz         eu
            stz         eu + 1
            lda         th_o
            lsr
            bcs         @one
            lda         w_out
            ldx         w_out + 1
            jsr         cell_get
            sta         et
            stx         et + 1
            jsr         @first
            jsr         fz_cons
            MOVW        eu, hv
@one:
            MOVW        et, w_val
            jsr         fz_cons
            MOVW        eu, hv
            MOVW        et, w_f
            lda         #PK_PARTIAL
            jsr         fz_make2
            MOVW        w_f, hv
@push:
            lda         w_out                               ; (The rest of them back)
            ldx         w_out + 1
            beq         @back
            ldy         #0
            jsr         cell_get
            jsr         push
            jsr         @rest
            bra         @push
@back:
            PUSHV       w_f
            PUSHV       w_c
            PUSHV       w_t
            rts
@first:
            lda         fz_k
            bne         :+
            dec         fz_k + 1
:
            dec         fz_k
@rest:
            lda         w_out
            ldx         w_out + 1
            ldy         #1
            jsr         cell_get
            sta         w_out
            stx         w_out + 1
            dey
            rts

; hv = a cons of et and eu (fz_make2: a cell of the kind .A).  No room: freeze ends
fz_cons:
            lda         #PK_QCONS
fz_make2:
            jsr         make2
            bcs         fz_nomem
            rts
fz_nomem:
            ldx         fz_sp
            txs
            jsr         fz_undo
            sec
            rts

; A space, but before a list's first
fz_space:
            lda         fz_sep
            stz         fz_sep
            bne         :+
            lda         #' '
            jmp         out_byte
:
            rts

; The scope ex's number out: its thing's, its parents' before it (NIL: 0)
fz_env:
            lda         #0
            tax
            jsr         push
@up:
            lda         ex + 1                              ; (Those not things yet: on the stack, the innermost first)
            beq         @none
            jsr         fz_find
            bcc         @down
            PUSHV       ex
            jsr         fz_car
            bra         @up
@none:
            lda         #0
            tax
@down:
            sta         fz_k
            stx         fz_k + 1
            jsr         pop
            cpx         #0
            beq         :+
            sta         et
            stx         et + 1
            jsr         fz_add1
            bra         @down
:
            lda         fz_k
            ldx         fz_k + 1
            jmp         out_dec

; The hash ex's number out
fz_number:
            jsr         fz_find
            bcc         :+
            MOVW        et, ex
            jsr         fz_add1
:
            jmp         out_dec

; OUT: C = 0, .A, .X = the number of ex, a thing; C = 1 if it isn't one yet
fz_find:
            stz         fz_k
            stz         fz_k + 1
            lda         fz_things
            ldx         fz_things + 1
@thing:
            cpx         #0
            beq         @no
            inc         fz_k
            bne         :+
            inc         fz_k + 1
:
            jsr         deref
            lda         (hp)
            cmp         ex
            bne         @next
            ldy         #1
            lda         (hp),y
            cmp         ex + 1
            beq         @yes
@next:
            ldy         #3
            lda         (hp),y
            tax
            dey
            lda         (hp),y
            bra         @thing
@yes:
            lda         fz_k
            ldx         fz_k + 1
            clc
            rts
@no:
            sec
            rts

; et, a thing more.  OUT: .A, .X = its number
fz_add1:
            stz         eu
            stz         eu + 1
            jsr         fz_cons
            lda         hv
            ldx         hv + 1
            ldy         fz_n
            bne         @link
            ldy         fz_n + 1
            bne         @link
            sta         fz_things
            stx         fz_things + 1
            bra         @last
@link:
            pha
            phx
            MOVW        hv, fz_tlast
            plx
            pla
            pha
            phx
            ldy         #1
            jsr         cell_set
            plx
            pla
@last:
            sta         fz_tlast
            stx         fz_tlast + 1
            inc         fz_n
            bne         :+
            inc         fz_n + 1
:
            lda         fz_n
            ldx         fz_n + 1
            rts

; The things: { and each in turn, one it names after it
fz_athings:
            lda         #' '
            jsr         out_byte
            lda         #'{'
            ldx         #'}'
            jsr         fz_open
            lda         #1
            sta         fz_sep
            MOVW        ex, fz_things
            bra         fz_thing1
fz_thing:
            jsr         pop
            ldy         #1
            jsr         cell_get
            sta         ex
            stx         ex + 1
fz_thing1:
            lda         ex + 1
            bne         :+
            stz         fz_run                              ; (No more)
            stz         fz_sep
            jsr         wr_clear
            jmp         fz_next
:
            jsr         fz_space
            PUSHV       ex
            lda         #TAG(FZ_THING)
            jsr         fz_tag
            jsr         fz_car
            lda         ex
            ldx         ex + 1
            jsr         kind_of
            cmp         #PK_HASH
            bne         @env
            LDAX        s_fzhash
            jsr         out_text
            ldx         #')'
            jsr         fz_closer
            ldy         #H_ITEMS                            ; (Its entries, its tags: a list's items)
            jsr         fz_word
            PUSHV       ex
            lda         #TAG(FZ_ITEMS)
            jsr         fz_tag
            jmp         fz_next
@env:
            LDAX        s_fzenv
            jsr         out_text
            ldx         #')'
            jsr         fz_closer
            PUSHV       ex
            jsr         fz_car
            jsr         fz_env
            lda         #<FIX(1)
            ldx         #0
            jsr         push
            lda         #TAG(FZ_PAIR)
            jsr         fz_tag
            jmp         fz_next

; A scope's next variable: [its cell, the pair's place in it, from 1]
fz_pair:
            jsr         pop
            and         #$FE
            asl
            sta         fz_o                                ; (4 bytes each)
            POPV        ex
@cell:
            lda         ex
            ldx         ex + 1
            jsr         deref
            ldy         pk,x
            lda         fz_o
            cmp         kd_size,y
            bcs         @on
            tay
            lda         (hp),y
            sta         et
            iny
            lda         (hp),y
            beq         @done                               ; (No name: no more)
            sta         et + 1
            iny
            lda         (hp),y
            sta         w_val
            iny
            lda         (hp),y
            sta         w_val + 1
            iny
            sty         fz_o
            lda         w_val + 1
            bne         :+
            lda         w_val
            cmp         #<UNBOUND                           ; (A hole: not bound)
            beq         @cell
:
            PUSHV       ex
            lda         fz_o
            lsr
            ora         #1
            ldx         #0
            jsr         push
            lda         #TAG(FZ_PAIR)
            jsr         fz_tag
            lda         #' '
            jsr         out_byte
            lda         #'{'
            ldx         #'}'
            jsr         fz_open
            lda         et
            ldx         et + 1
            ldy         #3
            jsr         wr_print
            lda         #' '
            jsr         out_byte
            MOVW        ex, w_val
            jmp         fz_value
@on:
            lda         #4                                  ; (The cell its pairs go on in)
            sta         fz_o
            ldy         #1
            jsr         fz_word
            lda         ex + 1
            bne         @cell
@done:
            jmp         fz_next

; A value alone, after a space
fz_one:
            POPV        ex
            lda         #' '
            jsr         out_byte
            jmp         fz_value

; The world as it was before a function of another's
fz_unworld:
            POPV        fz_w
            jmp         fz_next

; ---- A run's values

; Code: (code x)
fz_rcode:
            LDAX        s_fzrcode
            jsr         fz_opentext
            inc         fz_m
            jmp         fz_value

; A list with the scope it was written in: (in n x), if there's code in it; else the list
fz_rin:
            jsr         fz_hascode
            bcs         :+
            jsr         fz_car
            jmp         fz_value
:
            LDAX        s_fzin
            jsr         fz_opentext
            PUSHV       ex
            ldy         #1
            jsr         fz_word
            jsr         fz_env
            POPV        ex
            jsr         fz_car
            lda         #' '
            jsr         out_byte
            inc         fz_m
            jmp         fz_value
; The same in code: the list, if there's no code in it; else as a value
fz_cscoped:
            jsr         fz_hascode
            bcs         fz_embed
            jsr         fz_car
            jmp         fz_value

; A value in code: ("value" x)
fz_embed:
            LDAX        s_fzvalue
            jsr         fz_opentext
            stz         fz_m
            jmp         fz_value

; An S-expression in code: an error if it's what a value looks like there
fz_csexpr:
            PUSHV       ex
            jsr         fz_car
            jsr         th_isvalue
            jsr         pop1
            bcs         :+
            jmp         fz_sexpr
:
            jmp         fz_cant

; (error "message" code)
fz_rerror:
            LDAX        s_fzerror
            jsr         fz_opentext
            ldy         #1
            jsr         th_word
            jsr         push
            lda         #TAG(FZ_ONE)
            jsr         fz_tag
            jsr         fz_car
            jmp         fz_value

; (at n); (self n)
fz_rhash:
            ldy         #H_FLAGS
            jsr         th_word
            and         #H_PROXY
            bne         :+
            LDAX        s_fzat
            bra         @out
:
            ldy         #H_REAL
            jsr         fz_word
            LDAX        s_fzself
@out:
            jsr         out_text
            jsr         fz_number
fz_paren:
            lda         #')'
            jsr         out_byte
            jmp         fz_next

; A built-in, by its name
fz_rbuiltin:
            jsr         fz_named
            bcs         :+
; Its name found: (the name)
fz_the:
            LDAX        s_fzthe
            jsr         out_text
            lda         fz_ls
            ldx         fz_ls + 1
            ldy         #3
            jsr         wr_print
            bra         fz_paren
:
            jmp         fz_nobuiltin

; A function: by its name, if it has one; else (fun n {names} {code})
fz_rfunc:
            jsr         fz_named
            bcc         fz_the
            ldy         #3
            jsr         th_word
            and         #FN_FEXPR
            beq         :+
            LDAX        s_fzfexpr
            jmp         fz_plain
:
            LDAX        s_fzfun
            jsr         fz_opentext
            ldy         #1
            jsr         th_word
            jsr         push
            lda         #TAG(FZ_CODE)
            jsr         fz_tag
            ldy         #0
            jsr         th_word
            jsr         push
            lda         #TAG(FZ_CODE)
            jsr         fz_tag
            ldy         #2
            jsr         fz_word
            jsr         fz_env
            jmp         fz_next

; A partially applied built-in: a rest; one that has a name; (bound (the f) value ...)
fz_rpartial:
            jsr         fz_isrest
            bcc         :+
            jmp         fz_rest
:
            jsr         fz_named
            bcc         fz_the
            lda         ex
            ldx         ex + 1
            FARN        3, w_isbridge
            bcs         @bound
            ldy         #0
            jsr         cell_get
            jsr         kind_of
            cmp         #PK_SCOPE
            beq         :+
            jmp         fz_outside
:
            LDAX        s_fzscope
            jmp         fz_plain
@bound:
            PUSHV       ex
            jsr         fz_car
            jsr         fz_named
            bcc         :+
            jmp         fz_nobuiltin
:
            POPV        ex
            LDAX        s_fzbound
            jsr         fz_opentext
            ldy         #1
            jsr         th_word
            jsr         push
            lda         #TAG(FZ_ITEMS)
            jsr         fz_tag
            jmp         fz_the

; OUT: C = 1 if ex, a partially applied built-in, is a run's rest
fz_isrest:
            ldy         #0
            jsr         th_word
            cpx         #>(BUILTIN0 + 2 * BIN_REST)
            bne         :+
            cmp         #<(BUILTIN0 + 2 * BIN_REST)
            bne         :+
            sec
            rts
:
            clc
            rts

; The text .A, .X out, a ) to do
fz_opentext:
            jsr         out_text
            ldx         #')'
            jmp         fz_closer

; OUT: C = 1 if there's code in ex, a list with its scope (a symbol, an S-expression with something in it).  Keeps ex
fz_hascode:
            lda         #0                                  ; (The lists not finished with, over a NIL)
            tax
            jsr         push
            ldy         #0
            jsr         th_word
@value:
            sta         et
            stx         et + 1
            jsr         kind_of
            cmp         #PK_SYMBOL
            beq         @yes
            cmp         #PK_SCONS
            beq         @yes
            cmp         #PK_QCONS
            beq         @list
            cmp         #PK_SCOPED
            bne         @next
            lda         et
            ldy         #0
            jsr         cell_get
            bra         @value
@next:
            jsr         pop
            cpx         #0
            beq         @no
            sta         et
            stx         et + 1
@list:
            lda         et
            ldx         et + 1
            ldy         #1
            jsr         cell_get
            cpx         #0
            beq         :+
            jsr         push
:
            lda         et
            ldx         et + 1
            ldy         #0
            jsr         cell_get
            bra         @value
@no:
            clc
            rts
@yes:
            jsr         pop
            cpx         #0
            bne         @yes
            sec
            rts

; OUT: C = 0 and hv = the symbol whose value, in fz_w, is ex, a function (a built-in's own name first); C = 1 if there's none.
; (A function wrapped, or partially applied: one like it.)  Keeps ex
fz_named:
            lda         ex + 1
            cmp         fz_lv + 1
            bne         :+
            lda         ex
            cmp         fz_lv
            bne         :+
            MOVW        hv, fz_ls
            clc
            rts
:
            ldx         ex + 1
            cpx         #IMM_PAGES
            bcs         @look
            MOVW        i_scope, fz_w                       ; (Its own)
            FARN        8, bi_symbol
            bcs         @look
            lda         hv
            ldx         hv + 1
            ldy         #1
            jsr         cell_get
            cmp         ex
            bne         @look
            cpx         ex + 1
            bne         @lb959
            jmp         @found
@lb959:
@look:
            stz         fz_c
@chain:
            ldx         fz_c
            lda         fz_w + 1
            bne         @scope
            lda         sym_lo,x
            pha
            lda         sym_hi,x
            tax
            pla
            bra         @symbol
@scope:
            cpx         #CS_BUCKETS
            bcs         @none
            txa
            clc
            adc         #CS_CHAINS
            tay
            lda         fz_w
            ldx         fz_w + 1
            jsr         cell_get
@symbol:
            cmp         fz_w                                ; (A chain's end: the scope)
            bne         :+
            cpx         fz_w + 1
            beq         @next
:
            sta         hv
            stx         hv + 1
            jsr         deref
            ldy         pk,x
            cpy         #PK_SYMBOL
            bne         @on
            ldy         #2
            lda         (hp),y
            tax
            iny
            lda         (hp),y
            cpx         ex
            bne         @like
            cmp         ex + 1
            beq         @found
@like:
            stx         et
            sta         et + 1
            txa
            lsr
            bcs         @on
            ldx         et + 1
            cpx         #IMM_PAGES
            bcc         @on
            lda         pk,x
            cmp         #PK_PARTIAL
            bne         @on
            jsr         fz_alike
            bcs         @found
            lda         hv
            ldx         hv + 1
            jsr         deref
@on:
            ldy         #5
            lda         (hp),y
            tax
            dey
            lda         (hp),y
            bra         @symbol
@next:
            inc         fz_c
            bne         @chain
@none:
            sec
            rts
@found:
            MOVW        fz_lv, ex
            MOVW        fz_ls, hv
            clc
            rts

; OUT: C = 1 if ex and et, a partially applied built-in, are the same one, given the same values.  Keeps ex
fz_alike:
            lda         ex
            ldx         ex + 1
            jsr         kind_of
            cmp         #PK_PARTIAL
            bne         @no
            lda         ex
@word:
            ldy         #0                                  ; (.A, .X and et: the first of each)
            pha
            phx
            jsr         cell_get
            sta         fz_k
            stx         fz_k + 1
            lda         et
            ldx         et + 1
            jsr         cell_get
            cmp         fz_k
            bne         @not
            cpx         fz_k + 1
            bne         @not
            iny                                             ; (The rest of each)
            lda         et
            ldx         et + 1
            jsr         cell_get
            sta         et
            stx         et + 1
            plx
            pla
            jsr         cell_get
            cpx         #0
            beq         @end
            ldy         et + 1
            bne         @word
@no:
            clc
            rts
@not:
            pla
            pla
            clc
            rts
@end:
            lda         et + 1
            bne         @no
            sec
            rts

; ---- thaw

; ex, (run version {step ...} {thing ...}): its things made, all but what's in them, so that they can name each other; then what's in
; each; then its steps (levels: TH_THINGS, TH_STEPS)
th_arun:
            lda         th_scoped
            bne         :+
            jmp         th_code
:
            inc         th_run
            jsr         th_cdr
            jsr         th_first                            ; (Its version)
            lsr
            bcs         :+
@bad:
            jmp         th_norun
:
            cmp         #RUN_VERSION
            bne         @old
            cpx         #0
            beq         :+
@old:
            LDAX        s_thold
            jmp         th_inval
:
            jsr         th_cdr                              ; (Its steps: w_t.  Its things: ex)
            lda         ex
            ldx         ex + 1
            jsr         th_quoted
            bcs         @bad
            sta         w_t
            stx         w_t + 1
            jsr         th_cdr
            lda         ex
            ldx         ex + 1
            jsr         th_quoted
            bcs         @bad
            pha
            phx
            jsr         th_cdr
            plx
            pla
            ldy         ex + 1
            bne         @bad
            sta         ex
            stx         ex + 1
            jsr         push
            stz         th_things
            stz         th_things + 1
@thing:
            bit         intr
            bpl         :+
            jmp         th_intr
:
            ldx         ex + 1
            bne         :+
            jmp         @made
:
            PUSHV       ex
            jsr         th_car
            jsr         th_sexpr
            bcs         @bad
            ldx         #th_tforms - th_forms
            jsr         th_find
            bcs         @bad
            cpx         #TH_FENV
            beq         @env
            lda         #PK_HASH
            jsr         cell_alloc
            bcs         @nomem
            lda         #<FIX(0)
            ldx         #0
            ldy         #H_COUNT
            jsr         cell_set
            bra         @add
@env:
            jsr         th_cdr
            jsr         th_first
            jsr         th_env
            bcc         @lb958
            jmp         @bad
@lb958:
            sta         et
            stx         et + 1
            lda         #PK_FRAME16
            jsr         cell_alloc
            bcs         @nomem
            lda         et
            ldx         et + 1
            ldy         #0
            jsr         cell_set
@add:
            MOVW        et, hv                              ; (At the list's end: w_f its last)
            stz         eu
            stz         eu + 1
            lda         #PK_QCONS
            jsr         make2
            bcs         @nomem
            lda         hv
            ldx         hv + 1
            ldy         th_things + 1
            bne         :+
            sta         th_things
            stx         th_things + 1
            bra         @last
:
            pha
            phx
            MOVW        hv, w_f
            plx
            pla
            ldy         #1
            jsr         cell_set
            lda         ht
            ldx         ht + 1
@last:
            sta         w_f
            stx         w_f + 1
            POPV        ex
            jsr         th_cdr
            jmp         @thing
@nomem:
            jmp         th_nomem
@made:
            POPV        ex                                  ; (What's in them)
            lda         #TAG(TH_THINGS)
            jsr         th_push
            MOVW        th_out, th_things
            MOVW        th_last, w_t
            jmp         th_item

; The error that it isn't a run, its code :inval (th_inval: the text .A, .X)
th_norun:
            LDAX        s_thnorun
th_inval:
            jsr         th_plainu
            bcs         :+
            jmp         wr_inval
:
            rts

; ex = its rest (NIL: NIL)
th_cdr:
            ldx         ex + 1
            beq         :+
            lda         ex
            jsr         th_rest
            sta         ex
            stx         ex + 1
:
            rts
; .A, .X = ex's first (none: NIL)
th_first:
            ldx         ex + 1
            beq         :+
            ldy         #0
            jmp         th_word
:
            lda         #0
            rts

; OUT: C = 1 if ex isn't an S-expression.  (th_kindis: isn't of the kind .Y)
th_sexpr:
            ldy         #PK_SCONS
th_kindis:
            lda         ex
            ldx         ex + 1
            jsr         kind_of
            sty         th_o
            cmp         th_o
            beq         :+
            sec
            rts
:
            clc
            rts

; ex, an S-expression: what its first, a name, is among the forms from th_forms + .X.  OUT: C = 0 and .X = its code; C = 1 if it
; isn't one
th_find:
            phx
            PUSHV       ex
            jsr         th_car
            ldy         #PK_SYMBOL
            jsr         th_kindis
            bcs         @not
            ldy         #0
            jsr         th_word
            jsr         blob_data
            jsr         pop
            sta         ex
            stx         ex + 1
            plx                                             ; (Each: its name's length, its name, its code)
@form:
            lda         th_forms,x
            beq         @none
            sta         th_n
            inx
            ldy         #0
            cmp         hn
            bne         @skip
@byte:
            lda         th_forms,x
            cmp         (hp),y
            bne         @skip
            inx
            iny
            cpy         th_n
            bne         @byte
            lda         th_forms,x
            tax
            clc
            rts
@skip:
            inx
            iny
            cpy         th_n
            bne         @skip
            inx
            bra         @form
@not:
            POPV        ex
            plx
@none:
            sec
            rts

; The scope whose number is the value .A, .X: .A, .X (NIL: 0's).  OUT: C = 1 if there's none
th_env:
            jsr         th_nth
            bcs         @rts
            cpx         #0
            beq         @ok
            ldy         pk,x
            cpy         #PK_FRAME8
            bcc         @no
            cpy         #PK_FRAME64 + 1
            bcs         @rts
@ok:
            clc
@rts:
            rts
@no:
            sec
            rts

; The thing whose number is the value .A, .X: .A, .X (NIL: 0's).  OUT: C = 1 if there's none
th_nth:
            cpx         #$80                                ; (Not below 0)
            bcs         @rts
            jsr         unfix_whole
            bcs         @rts
            sta         th_k
            stx         th_k + 1
            ora         th_k + 1
            beq         @zero
            lda         th_things
            ldx         th_things + 1
@thing:
            cpx         #0
            beq         @no
            pha
            lda         th_k
            bne         :+
            dec         th_k + 1
:
            dec         th_k
            lda         th_k
            ora         th_k + 1
            beq         @this
            pla
            jsr         th_rest
            bra         @thing
@this:
            pla
            ldy         #0
            jsr         cell_get
            clc
            rts
@zero:
            ldx         #0
            clc
            rts
@no:
            sec
@rts:
            rts

; .A, .X = the number of the fixnum .A, .X.  OUT: C = 1 if it isn't one
unfix_whole:
            pha
            lsr
            pla
            bcc         :+
            jsr         unfix
            clc
            rts
:
            sec
            rts

; ---- What's in the things: the level's items, their texts; th_out, those made that they're of

; ex, a thing's text
th_thing:
            jsr         th_cdr
            lda         th_out
            ldx         th_out + 1
            ldy         #0
            jsr         cell_get
            sta         et
            stx         et + 1
            jsr         kind_of
            cmp         #PK_HASH
            bne         :+
            lda         #TAG(TH_LIST)                       ; (A hash's entries and tags: a list)
            jmp         th_open
:
            jsr         th_cdr                              ; (A scope's variables)
            lda         #TAG(TH_ENV)
            jsr         th_push
            MOVW        th_last, et
            jmp         th_item

; Its end: a hash's list, looked at, and in it
th_thinggot:
            lda         th_out
            ldx         th_out + 1
            ldy         #0
            jsr         cell_get
            jsr         kind_of
            cmp         #PK_HASH
            beq         :+
            jmp         @next
:
            PUSHV       ex
            stz         cf
            stz         cf + 1
@entry:
            ldx         ex + 1                              ; (Its entries, {key value tag ...} ...)
            beq         @try
            PUSHV       ex
            jsr         th_car
            ldy         #PK_QCONS
            jsr         th_kindis
            bcs         @tags
            jsr         th_first
            sta         et
            stx         et + 1
            jsr         th_iskey
            bcs         @bad
            jsr         th_cdr
            jsr         th_cdr1
            bcs         @bad
            jsr         th_atoms
            bcs         @bad
            stz         eu                                  ; (... and each key, {key key}, in a list: cf)
            stz         eu + 1
            lda         #PK_QCONS
            jsr         make2
            bcs         @nomem
            MOVW        eu, hv
            lda         #PK_QCONS
            jsr         make2
            bcs         @nomem
            MOVW        et, hv
            jsr         fz_add
            bcs         @nomem
            POPV        ex
            jsr         th_cdr
            bra         @entry
@bad:
            jmp         th_norun
@nomem:
            jmp         th_nomem
@tags:
            POPV        ex                                  ; (... then its tags)
            jsr         th_atoms
            bcs         @bad
@try:
            stz         ex                                  ; (The keys tried in a hash of their own: it has the same ones, in
            stz         ex + 1                              ;   their order, if there's nothing wrong with any)
            FARN        4, h_fromlist
            bcs         @nomem
            ldy         #PK_ERROR
            jsr         th_kindis
            bcc         @bad
            lda         hv
            ldx         hv + 1
            ldy         #H_ITEMS
            jsr         cell_get
            sta         et
            stx         et + 1
            POPV        ex
            PUSHV       ex
            stz         th_k
            stz         th_k + 1
@key:
            lda         et
            ldx         et + 1
            beq         @keys
            ldy         #0
            jsr         cell_get
            jsr         cell_get
            sta         cf
            stx         cf + 1
            jsr         th_first
            jsr         cell_get
            cmp         cf
            bne         @bad
            cpx         cf + 1
            bne         @bad
            inc         th_k
            bne         :+
            inc         th_k + 1
:
            jsr         th_cdr
            lda         et
            ldx         et + 1
            jsr         th_rest
            sta         et
            stx         et + 1
            bra         @key
@keys:
            ldx         ex + 1                              ; (No more entries than keys)
            beq         :+
            jsr         th_car
            ldy         #PK_QCONS
            jsr         th_kindis
            bcs         @lb957
            jmp         @bad
@lb957:
:
            lda         th_out                              ; (The hash)
            ldx         th_out + 1
            ldy         #0
            jsr         cell_get
            sta         hv
            stx         hv + 1
            jsr         pop
            ldy         #H_ITEMS
            jsr         cell_set
            lda         th_k
            ldx         th_k + 1
            jsr         fix_ax
            ldy         #H_COUNT
            jsr         cell_set
@next:
            lda         th_out
            ldx         th_out + 1
            jsr         th_rest
            sta         th_out
            stx         th_out + 1
            jmp         th_next

; ex = its rest.  OUT: C = 1 if it has nothing in it
th_cdr1:
            ldx         ex + 1
            beq         :+
            jsr         th_cdr
            clc
            rts
:
            sec
            rts

; OUT: C = 1 if the list ex has anything in it but atoms (th_names: names; th_alls: things of the kind .Y)
th_atoms:
            ldy         #PK_ATOM
            bra         th_alls
th_names:
            ldy         #PK_SYMBOL
th_alls:
            sty         th_n
            lda         ex
            ldx         ex + 1
@item:
            cpx         #0
            beq         @yes
            pha
            phx
            ldy         #0
            jsr         cell_get
            jsr         kind_of
            plx
            tay
            pla
            cpy         th_n
            bne         @no
            jsr         th_rest
            bra         @item
@yes:
            clc
            rts
@no:
            sec
            rts

; OUT: C = 1 if .A, .X isn't of a kind that's a hash's key
th_iskey:
            jsr         kind_of
            ldx         #THK_KINDS - 1
:
            cmp         th_keys,x
            beq         :+
            dex
            bpl         :-
            sec
            rts
:
            clc
            rts

; The things done: the steps
th_thingsend:
            lda         #TAG(TH_STEPS)
            sta         th_kind
            MOVW        th_cur, th_last
            stz         th_out
            stz         th_out + 1
            jmp         th_item

; ex, a scope's variable: {name value}, its value next (th_bind's)
th_evar:
            ldy         #PK_QCONS
            jsr         th_kindis
            bcs         @bad
            PUSHV       ex
            jsr         th_car
            ldy         #PK_SYMBOL
            jsr         th_kindis
            jsr         pop1
            bcs         @bad
            jsr         th_cdr
            jsr         th_only
            bcs         @bad
            jmp         th_value
@bad:
            jmp         th_norun

; ex popped.  Keeps C
pop1:
            php
            POPV        ex
            plp
            rts

; ex = the one item of the list ex.  OUT: C = 1 if it hasn't one, or has more
th_only:
            ldx         ex + 1
            beq         @no
            ldy         #1
            jsr         th_word
            cpx         #0
            bne         @no
            jsr         th_car
            clc
            rts
@no:
            sec
            rts

; ---- The steps: a level's items, each {code word ...}; th_out, their words so far as a rest has them, the deepest first; th_last,
; all the steps

; ex, a step: a level, its words.  In it th_i is the place in fz_kinds of the word at, and th_last the frame's code, till a call's
; has its function: then its cons in th_out
th_step:
            ldy         #PK_QCONS
            jsr         th_kindis
            bcs         @bad
            jsr         th_first
            cpx         #0
            bne         @bad
            lsr
            bcc         @bad
            cmp         #K_KINDS
            bcs         @bad
            tax
            ldy         fz_offs,x
            cpy         #$FF
            beq         @bad
            phy
            phx
            txa
            sec
            rol
            sta         et
            stz         et + 1
            jsr         th_cdr
            jsr         th_cons
            bcs         @nomem
            plx
            phx
            cpx         #K_ARG                              ; (A call's: its arguments counted, none yet)
            bne         :+
            lda         #<FIX(0)
            sta         et
            stz         et + 1
            jsr         th_cons
            bcs         @nomem
:
            MOVW        et, th_out
            lda         #TAG(TH_STEP)
            jsr         th_push
            MOVW        th_out, et
            plx
            txa
            sec
            rol
            sta         th_last
            stz         th_last + 1
            ply
            sty         th_i
            jmp         th_item
@bad:
            jmp         th_norun
@nomem:
            plx
            ply
            jmp         th_nomem

; th_out = et consed on it.  OUT: C = 1 if there's no room
th_cons:
            MOVW        eu, th_out
            lda         #PK_QCONS
            jsr         make2
            bcs         :+
            MOVW        th_out, hv
:
            rts

; ex, a step's word, as its place says
th_aword:
            ldx         th_i
            ldy         fz_kinds,x
            beq         @bad                                ; (RW_END: one too many)
            cpy         #RW_CODE
            bcs         @code
            cpy         #RW_ENV
            bcs         :+
            jmp         th_value
:
            cpy         #RW_NAME
            bcs         @self
            phy
            lda         ex
            ldx         ex + 1
            jsr         th_env
            ply
            bcs         @bad
            sta         ex
            stx         ex + 1
            cpx         #0
            bne         @got
            cpy         #RW_FRAME
            bne         @got
@bad:
            jmp         th_norun
@self:
            bne         :+                                  ; (A name)
            ldy         #PK_SYMBOL
            jsr         th_kindis
            bcs         @bad
@got:
            jmp         th_got
:
            lda         ex                                  ; (A number: any; 0 to 2; 0 to W_COUNT)
            lsr
            bcc         @bad
            cpy         #RW_NUM
            beq         @got
            ldx         ex + 1
            bne         @bad
            cpy         #RW_KIND
            bne         :+
            cmp         #3
            bcs         @bad
            bra         @got
:
            cmp         #W_COUNT + 1
            bcs         @bad
            bra         @got
@code:
            lda         ex + 1                              ; (A list: what's a value in it made)
            bne         :+
            lda         ex
            beq         @got
            bra         @bad
:
            ldy         #PK_QCONS
            jsr         th_kindis
            bcs         @bad
th_opencode:
            lda         #TAG(TH_CODE)
            jsr         th_push
            MOVW        th_out, th_cur
            jmp         th_item

; ex, a step's word made: looked at, on the list, and the next
th_wordgot:
            ldx         th_i
            lda         fz_kinds,x
            asl
            tax
            jmp         (th_looks,x)
th_look1:                                                   ; (A list with something in it)
            lda         ex + 1
            beq         th_lookbad
            bra         th_lookok
th_looknames:
            lda         ex + 1
            beq         th_lookbad
            jsr         th_names
            bcs         th_lookbad
            bra         th_lookok
th_lookcases:
            PUSHV       ex
@case:
            jsr         th_first
            jsr         q_conses
            bcs         :+
            jsr         th_cdr
            ldx         ex + 1
            bne         @case
            clc
:
            jsr         pop1
            bcs         th_lookbad
            bra         th_lookok
th_lookitem:
            lda         ex + 1
            bne         :+
            lda         #<UNBOUND
            sta         ex
            bra         th_lookok
:
            jsr         th_only
            bcs         th_lookbad
            bra         th_lookok
th_looklist:
            jsr         th_islist
            bcs         th_lookbad
            bra         th_lookok
th_lookhash:
            ldy         #PK_HASH
            jsr         th_kindis
            bcc         th_lookok
th_lookbad:
            jmp         th_norun
th_lookok:
            MOVW        et, ex
            jsr         th_cons
            bcs         th_looknomem
            inc         th_i
            jmp         th_next
th_looknomem:
            jmp         th_nomem

; A call's function: not a special form, nor anything but a function.  Then its place kept
th_lookfn:
            lda         ex
            ldx         ex + 1
            jsr         th_isbuiltin
            bcc         @ok
            lda         ex
            ldx         ex + 1
            jsr         kind_of
            cmp         #PK_FUNC
            beq         @ok
            cmp         #PK_PARTIAL
            bne         th_lookbad
@ok:
            MOVW        et, ex
            jsr         th_cons
            bcs         th_looknomem
            MOVW        th_last, th_out
            inc         th_i
            jmp         th_next

; A call's argument: one more
th_lookarg:
            MOVW        et, ex
            jsr         th_cons
            bcs         th_looknomem
            jsr         th_counted
            jmp         th_next

; A call's arguments counted: one more (its count, three words on from its function in th_out)
th_counted:
            lda         th_last
            ldx         th_last + 1
            jsr         th_rest
            jsr         th_rest
            jsr         th_rest
            sta         hv
            stx         hv + 1
            ldy         #0
            jsr         cell_get
            clc
            adc         #2
            bcc         :+
            inx
:
            jmp         cell_set

; OUT: C = 0 if .A, .X is a built-in that's called with values; C = 1 if it's a special form, or anything else
th_isbuiltin:
            cpx         #IMM_PAGES
            bcs         @rts
            cpx         #>BUILTIN0
            bcc         @no
            lsr                                             ; (C = 1: a fixnum)
            bcs         @rts
            cpx         #>BUILTIN2
            bcs         @yes
            cpx         #>BUILTIN0 + 1
            bcc         :+
            ora         #$80
:
            tax
            lda         fz_bflags,x
            asl
            rts
@yes:
            clc
            rts
@no:
            sec
@rts:
            rts

; OUT: C = 1 if ex isn't a list of values: NIL, or a list with no scope
th_islist:
            lda         ex + 1
            bne         :+
            lda         ex
            beq         @yes
            sec
            rts
:
            ldy         #PK_QCONS
            jmp         th_kindis
@yes:
            clc
            rts

; A step's end: ex, its words with those before; what of them must go together looked at
th_stepend:
            ldx         th_i
            lda         fz_kinds,x
            beq         :+
            cmp         #RW_ARGS
            bne         @lb956
            jmp         @call
@lb956:
@bad:
            jmp         th_norun
:
            lda         th_last
            cmp         #<FIX(K_DEFV)
            beq         @defv
            cmp         #<FIX(K_WALK)
            beq         @walk
@ok:
            jmp         th_close

; def's: one more name than values
@defv:
            jsr         th_two                              ; (cf: the names, ex: the values)
@each:
            ldx         ex + 1
            beq         @last
            jsr         th_cdr
            lda         cf
            ldx         cf + 1
            jsr         th_rest
            sta         cf
            stx         cf + 1
            cpx         #0
            bne         @each
            bra         @bad
@last:
            lda         cf
            ldx         cf + 1
            jsr         th_rest
            cpx         #0
            bne         @bad
@back:
            MOVW        ex, th_out
            bra         @ok

; A walk's: what it's made so far, a list (map's, filter's: with its last cons, T if there's one, NIL if not) or a number (count's)
@walk:
            jsr         th_cdr                              ; (f, items, so far, last, item, which)
            jsr         th_cdr
            jsr         th_two
            MOVW        et, ex                              ; (cf: so far, et: last)
            MOVW        ex, th_out
            ldy         #5
:
            phy
            jsr         th_cdr
            ply
            dey
            bne         :-
            jsr         th_first
            lsr
            cmp         #W_COUNT
            beq         @count
            cmp         #W_FILTER + 1
            bcs         @back
            MOVW        ex, cf
            jsr         th_islist
            bcs         @bad1
            lda         et + 1
            bne         @bad1
            ldx         #<NIL
            lda         cf + 1
            beq         :+
            ldx         #<T_VAL
:
            cpx         et
            beq         @back
@bad1:
            jmp         th_norun
@count:
            lda         cf
            lsr
            bcc         @bad1
            bra         @back

; A call's: its function, if it's partially applied, taken apart: the values it has are arguments, the first ones
@call:
            lda         th_last
            ldx         th_last + 1
            ldy         #0
            jsr         cell_get
            sta         cf
            stx         cf + 1
            jsr         kind_of
            cmp         #PK_PARTIAL
            bne         @back
            MOVW        hv, th_last
            lda         cf
            jsr         cell_get
            jsr         cell_set
            lda         #0                                  ; (Its values, on the stack over a NIL; the last on the list first)
            tax
            jsr         push
            lda         cf
            ldx         cf + 1
            ldy         #1
            jsr         cell_get
@value:
            cpx         #0
            beq         @pop
            sta         cf
            stx         cf + 1
            ldy         #0
            jsr         cell_get
            jsr         push                                ; (Each marked: over the NIL)
            lda         #<T_VAL
            ldx         #0
            jsr         push
            lda         cf
            ldx         cf + 1
            jsr         th_rest
            bra         @value
@pop:
            jsr         pop
            cmp         #0
            beq         @back1
            POPV        et
            jsr         th_cons
            bcs         @nomem
            jsr         th_counted
            bra         @pop
@back1:
            jmp         @back
@nomem:
            jmp         th_nomem

; cf = ex's first; ex = its second
th_two:
            jsr         th_first
            sta         cf
            stx         cf + 1
            jsr         th_cdr
            jsr         th_first
            sta         ex
            stx         ex + 1
            rts

; ex, a step's words with those before
th_stepgot:
            MOVW        th_out, ex
            jmp         th_next

; The steps' end: the rest (its frames counted, then their words: pause's list, prompt.inc)
th_runend:
            stz         th_run                              ; (The run's own: the things let go)
            stz         th_things
            stz         th_things + 1
th_stepsend:
            stz         th_k
            stz         th_k + 1
            MOVW        ex, th_last
@step:
            ldx         ex + 1
            beq         @counted
            inc         th_k
            bne         :+
            inc         th_k + 1
:
            jsr         th_cdr
            bra         @step
@counted:
            lda         th_k
            ldx         th_k + 1
            jsr         fix_ax
            sta         et
            stx         et + 1
            jsr         th_cons
            bcs         @nomem
            MOVW        et, th_out
            stz         th_out
            stz         th_out + 1
            jsr         th_cons
            bcs         @nomem
            lda         #<(BUILTIN0 + 2 * BIN_REST)
            ldx         #>(BUILTIN0 + 2 * BIN_REST)
            jsr         th_apply
            bcs         @nomem
            jmp         th_close
@nomem:
            jmp         th_nomem

; ex = the built-in .A, .X partially applied to the values th_out.  OUT: C = 1 if there's no room
th_apply:
            sta         et
            stx         et + 1
            MOVW        eu, th_out
            lda         #PK_PARTIAL
            jsr         make2
            bcs         :+
            MOVW        ex, hv
:
            rts

; ---- Code in a run: the text's tree itself, each ("value" x) in it changed for its value

; ex, an item of it
th_citem:
            lda         ex
            ldx         ex + 1
            jsr         kind_of
            cmp         #PK_QCONS
            beq         @list
            cmp         #PK_SCONS
            beq         :+
            jmp         th_next
:
            PUSHV       ex
            jsr         th_car
            jsr         th_isvalue
            jsr         pop1
            bcs         :+
@list:
            jmp         th_opencode
:
            jsr         th_cdr
            jsr         th_only
            bcs         :+
            jmp         th_value
:
            jmp         th_norun
; ex, it as it's to be
th_cgot:
            MOVW        hv, th_cur
            lda         ex
            ldx         ex + 1
            ldy         #0
            jsr         cell_set
            jmp         th_next

; OUT: C = 1 if ex is the string "value"
th_isvalue:
            ldy         #PK_STRING
            jsr         th_kindis
            bcs         @no
            lda         ex
            ldx         ex + 1
            ldy         #0
            jsr         cell_get
            cpx         #0
            bne         @no
            cmp         #5
            bne         @no
            iny
            lda         ex
            ldx         ex + 1
            jsr         cell_get
            jsr         blob_data
            ldy         #4
:
            lda         (hp),y
            cmp         s_value,y
            bne         @no
            dey
            bpl         :-
            sec
            rts
@no:
            clc
            rts

; ---- A run's values, each form's

; (code x); (in n x): a level for x, th_last the scope (a number: none)
th_acode:
            jsr         th_cdr
            lda         #<FIX(0)
            ldx         #0
            bra         th_scopedx
th_in:
            jsr         th_cdr
            jsr         th_first
            jsr         th_env
            bcs         th_formbad
            pha
            phx
            jsr         th_cdr
            plx
            pla
th_scopedx:
            sta         et
            stx         et + 1
            ldx         ex + 1                              ; (Just one)
            beq         th_formbad
            ldy         #1
            jsr         th_word
            cpx         #0
            bne         th_formbad
            lda         #TAG(TH_IN)
            jsr         th_push
            MOVW        th_last, et
            jmp         th_opencode
th_formbad:
            jmp         th_norun
; ex, x in a list, its values made
th_ingot:
            jsr         th_car
            lda         ex
            ldx         ex + 1
            jsr         kind_of
            cmp         #PK_SYMBOL
            beq         :+
            cmp         #PK_SCONS
            beq         :+
            cmp         #PK_QCONS
            beq         :+
            lda         ex + 1                              ; ((): none)
            bne         th_formbad
            lda         ex
            cmp         #SNIL
            bne         th_formbad
:
            lda         th_last
            lsr
            bcs         @done
            MOVW        et, ex
            MOVW        eu, th_last
            lda         #PK_SCOPED
            jsr         make2
            bcs         th_formnomem
            MOVW        ex, hv
@done:
            jmp         th_close
th_formnomem:
            jmp         th_nomem

; (at n): the hash; (self n): its methods' view of it
th_at:
            jsr         th_ahash
            bcs         th_formbad
            jmp         th_got
th_self:
            jsr         th_ahash
            bcs         th_formbad
            lda         #PK_HASH
            jsr         cell_alloc
            bcs         th_formnomem
            lda         ex
            ldx         ex + 1
            ldy         #H_REAL
            jsr         cell_set
            lda         #<FIX(0)
            ldx         #0
            iny
            jsr         cell_set
            lda         #H_PROXY
            ldx         #0
            iny
            jsr         cell_set
            MOVW        ex, hv
            jmp         th_got
.assert     H_COUNT = H_REAL + 1 .and H_FLAGS = H_COUNT + 1, error, "runs.inc: a hash's words (th_self)"
; ex, (at n): ex = the hash n.  OUT: C = 1 if there's none
th_ahash:
            jsr         th_cdr
            jsr         th_only
            bcs         :+
            lda         ex
            ldx         ex + 1
            jsr         th_nth
            bcs         :+
            sta         ex
            stx         ex + 1
            ldy         #PK_HASH
            jmp         th_kindis
:
            rts

; (the name): its value in the scope (the library's, if it has that; none, that error)
th_the:
            jsr         th_cdr
            jsr         th_only
            bcc         @lb955
            jmp         th_formbad
@lb955:
            ldy         #PK_SYMBOL
            jsr         th_kindis
            bcc         @lb954
            jmp         th_formbad
@lb954:
            PUSHV       ee
            stz         ee
            stz         ee + 1
            FARN        1, value_of
            php
            jsr         pop
            sta         ee
            stx         ee + 1
            plp
            bcs         :+
            jmp         th_got
:
            PUSHV       th_things                           ; (cs_lib walks the wall: its registers, ours)
            PUSHV       th_cur
            PUSHV       th_out
            PUSHV       th_last
            FARN        6, sys_lazy
            php
            pha
            POPV        th_last
            POPV        th_out
            POPV        th_cur
            POPV        th_things
            pla
            plp
            bcs         :+
            jmp         th_got
:
            cmp         #E_NOMEM
            beq         @nomem
            jsr         th_undo
            jsr         wr_begin
            LDAX        s_unbsym
            jsr         msg_out
            lda         ex
            ldx         ex + 1
            FARN        1, out_name
            lda         #$27
            jsr         out_byte
            jsr         wr_enderror
            jmp         th_exit
@nomem:
            jmp         th_nomem

; (bound (the f) value ...): f and its values, a list first
th_bound:
            jsr         th_cdr
            ldx         ex + 1
            bne         @lb953
            jmp         th_formbad1
@lb953:
            lda         #TAG(TH_BOUND)
            jmp         th_open
th_boundend:
            jsr         th_first
            jsr         th_isbuiltin
            bcc         @lb952
            jmp         th_formbad1
@lb952:
            lda         th_out
            ldx         th_out + 1
            jsr         th_rest
            sta         th_out
            stx         th_out + 1
            cpx         #0
            beq         th_formbad1
            jsr         th_car
            lda         ex
            ldx         ex + 1
            jsr         th_apply
            bcs         :+
            jmp         th_close
:
            jmp         th_nomem

; (fun n {names} {code}): a level for its code, th_out its names, th_last its scope
th_fun:
            jsr         th_cdr
            jsr         th_first
            jsr         th_env
            bcs         th_formbad1
            sta         et
            stx         et + 1
            jsr         th_cdr
            lda         ex
            ldx         ex + 1
            jsr         th_quoted
            bcs         th_formbad1
            sta         cf
            stx         cf + 1
            PUSHV       ex
            MOVW        ex, cf
            jsr         th_names
            jsr         pop1
            bcs         th_formbad1
            jsr         th_cdr
            jsr         th_only
            bcs         th_formbad1
            lda         ex
            ldx         ex + 1
            jsr         q_conses
            bcs         th_formbad1
            lda         #TAG(TH_FUN)
            jsr         th_push
            MOVW        th_out, cf
            MOVW        th_last, et
            lda         ex + 1
            beq         th_fungot
            jmp         th_opencode
th_formbad1:
            jmp         th_norun
th_fungot:
            MOVW        et, th_out
            MOVW        eu, ex
            PUSHV       ee
            MOVW        ee, th_last
            stz         fa_flags
            FARN        3, fn_make
            php
            jsr         pop
            sta         ee
            stx         ee + 1
            plp
            bcs         :+
            jmp         th_close
:
            jmp         th_nomem

; (error "message" code)
th_error:
            jsr         th_cdr
            jsr         th_two1
            bcs         th_formbad1
            lda         cf
            ldx         cf + 1
            jsr         kind_of
            cmp         #PK_STRING
            bne         th_formbad1
            lda         ex
            ora         ex + 1
            beq         :+
            ldy         #PK_ATOM
            jsr         th_kindis
            bcs         th_formbad1
:
            MOVW        et, cf
            MOVW        eu, ex
            lda         #PK_ERROR
            jsr         make2
            bcs         :+
            MOVW        ex, hv
            jmp         th_got
:
            jmp         th_nomem
; cf, ex = the two items of the list ex.  OUT: C = 1 if it hasn't two
th_two1:
            ldx         ex + 1
            beq         :+
            jsr         th_first
            sta         cf
            stx         cf + 1
            jsr         th_cdr
            jmp         th_only
:
            sec
            rts

; (rest {step ...}): another run's
th_arest:
            jsr         th_cdr
            jsr         th_only
            bcc         @lb951
            jmp         th_formbad1
@lb951:
            lda         ex
            ldx         ex + 1
            jsr         q_conses
            bcc         @lb950
            jmp         th_formbad1
@lb950:
            lda         #TAG(TH_RSTEPS)
            jsr         th_push
            MOVW        th_last, ex
            jmp         th_item

.segment "RODATA9"
; Each frame's words, from the top of the stack down (eval.inc's K_*, the other way round), what each is (RW_*); fz_offs: where
; each frame's are ($FF: one that a pause can't stop in, prompt.inc's pr_words).  A call's arguments last
.macro FRAME name
            .ident(.concat("fzo_", name)) = * - fz_kinds
.endmacro
fz_kinds:
            FRAME       "none"                              ; (exit's status: [])
            .byte       RW_END
            FRAME       "head"
            .byte       RW_ENV, RW_CODE, RW_END
            FRAME       "some"                              ; (if, do, and, or, let's body, each's and dotimes' first)
            .byte       RW_ENV, RW_CODE1, RW_END
            FRAME       "eval"
            .byte       RW_ENV, RW_END
            FRAME       "defn"
            .byte       RW_KIND, RW_ENV, RW_CODE, RW_END
            FRAME       "defv"
            .byte       RW_KIND, RW_ENV, RW_CODE, RW_NAMES, RW_END
            FRAME       "letb"
            .byte       RW_NAME, RW_FRAME, RW_CODE1, RW_CODE, RW_END
            FRAME       "try"
            .byte       RW_ENV, RW_ITEM, RW_END
            FRAME       "value"                             ; (try's handler, each's list, dotimes' function)
            .byte       RW_VALUE, RW_END
            FRAME       "wtest"
            .byte       RW_ENV, RW_VALUE, RW_CODE1, RW_END
            FRAME       "wbody"
            .byte       RW_ENV, RW_CODE, RW_CODE1, RW_END
            FRAME       "eachf"
            .byte       RW_LIST, RW_VALUE, RW_END
            FRAME       "eachb"
            .byte       RW_FRAME, RW_NAME, RW_CODE, RW_CODE, RW_LIST, RW_END
            FRAME       "loop"                              ; (each's list, dotimes' count)
            .byte       RW_ENV, RW_NAME, RW_CODE, RW_END
            FRAME       "dotf"
            .byte       RW_NUM, RW_NUM, RW_VALUE, RW_END
            FRAME       "dotb"
            .byte       RW_FRAME, RW_NAME, RW_CODE, RW_CODE, RW_NUM, RW_NUM, RW_END
            FRAME       "space"
            .byte       RW_ENV, RW_CASES, RW_END
            FRAME       "walk"
            .byte       RW_WALK, RW_VALUE, RW_VALUE, RW_VALUE, RW_LIST, RW_VALUE, RW_END
            FRAME       "hkey"
            .byte       RW_ENV, RW_CODE, RW_HASH, RW_END
            FRAME       "arg"
            .byte       RW_ENV, RW_CODE, RW_FN, RW_ARGS
fz_offs:    .byte       $FF, fzo_head, fzo_arg, fzo_some, fzo_some, fzo_some, fzo_some, fzo_eval        ; (K_TOP to K_EVAL)
            .byte       fzo_none, fzo_defn, fzo_defv, fzo_letb, fzo_some, fzo_try, fzo_value, fzo_wtest ; (K_EXIT to K_WTEST)
            .byte       fzo_wbody, fzo_eachf, fzo_eachb, fzo_loop, fzo_dotf, fzo_dotb, fzo_loop, fzo_space ; (K_WBODY to K_SPACE)
            .byte       $FF, fzo_walk, $FF, fzo_some, fzo_value, fzo_some, fzo_value, $FF               ; (K_OUTPUT to K_SORT)
            .byte       fzo_hkey, $FF, $FF, $FF, $FF, $FF, $FF, $FF                                     ; (K_HKEY to K_SCOPE)
.assert     * - fz_offs = K_KINDS, error, "runs.inc: a frame's words each (fz_offs)"
th_looks:   .addr       th_lookbad, th_lookarg, th_lookok, th_looklist, th_lookhash, th_lookfn, th_lookok, th_lookok ; (RW_END to RW_FRAME)
            .addr       th_lookok, th_lookok, th_lookok, th_lookok, th_lookok, th_look1, th_looknames, th_lookcases ; (RW_NAME to RW_CASES)
            .addr       th_lookitem
fz_bflags:                                                  ; (The first table's built-ins' flags: bi_flags, here)
.repeat     256, I
            .byte       .ident(.sprintf("bi_fl_%d", I))
.endrep
s_fzrun:    .byte       "(run ", '0' + RUN_VERSION, 0
.assert     RUN_VERSION < 10, error, "runs.inc: a version of a digit (s_fzrun)"
s_fzrest:   .byte       "(rest", 0
s_fzenv:    .byte       "(env ", 0
s_fzrcode:  .byte       "(code ", 0
s_fzin:     .byte       "(in ", 0
s_fzvalue:  .byte       "("
            .byte       $22, "value", $22, " ", 0
s_value     = s_fzvalue + 2
s_fzerror:  .byte       "(error ", 0
s_fzat:     .byte       "(at ", 0
s_fzself:   .byte       "(self ", 0
s_fzthe:    .byte       "(the ", 0
s_fzfun:    .byte       "(fun ", 0
s_fzbound:  .byte       "(bound ", 0
s_fzscope:  .byte       "a scope can't be sent", 0
s_thnorun:  .byte       ": it isn't a run that was frozen", 0
s_thold:    .byte       ": another version of hylang froze it", 0
