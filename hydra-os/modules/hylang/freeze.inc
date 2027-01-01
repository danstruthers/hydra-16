; ****************************************************************************
; freeze.inc - hylang's values as text, to send and to keep (docs/design/plans/FREEZE.md, the events plan's step 8), and back:
; danlang's freeze and thaw (Wire.cs).  (freeze x) writes one and (thaw text) reads it, and neither runs any of it, whoever wrote
; it.  Data is as danlang writes it: NIL, T, numbers (decimal, whatever the base), atoms, characters (one the text can't have as
; it is, (char code)), strings, lists of them, and a hash, (hash {key value} ...), its tags left.
;   They're a library module of hylang's own, hywire (one bank, linked with it: hylang.cfg), found at their first call (wr_find,
; in the eighth bank).  It has the id of the hylang it was built with (wire_id: tools/hysnap.js, as the snapshot's), and another's
; isn't called.
;   The writer (its leaves are the printer's: pm 3) and the way back (the reader has made the text a tree) both work without
; recursion: what's still to do is on the evaluation stack, where the collector finds
; it, above a mark, FZ_END.  So what a text has nested costs no more than its brackets, and an error drops it all.
;   thaw's symbols are a scope's: with no scope to put code in, one made for the time it takes, so that what a stranger's text names
; goes with it (and an atom once nothing has it: heap.inc's gc_atoms).
;   A function is (fn {names} {code} {name value} ...): its code as it's written, then the variables of the calls it was made in
; that the code names (a {name} alone: the function itself).  It's thawed only into a scope, whose names and limits it has there.

FZ_END          = $0100         ; The mark under what's to do (no value has page 1)
FZ_DEEP         = 250           ; (A value nested deeper isn't written: the reader's own most is 255)
FZ_ITEMS        = 0             ; What's to do, a tag (a fixnum) on top of its words: [rest] a list's items after the first ...
FZ_CLOSE        = 1             ;   [] a bracket closed (the tag's high byte) ...
FZ_ITEM         = 2             ;   [rest] a space, and the first item alone ...
FZ_ENTRY        = 3             ;   [items] a hash's entries ...
FZ_CITEMS       = 4             ;   FZ_ITEMS's, in a function's code (fz_m: its symbols and S-expressions can be there) ...
FZ_CODE         = 5             ;   [a list] a space, and it as code ...
FZ_FREE         = 6             ;   [a function] the variables its code names looked for ...
FZ_VARS         = 7             ;   [name value ...] and written ...
FZ_STEP         = 8             ;   and a run's (runs.inc): [words... frames] its frames ...
FZ_WORD         = 9             ;   [words... frames arguments place] one's words ...
FZ_THINGS       = 10            ;   [] what it shares ...
FZ_THING        = 11            ;   [things] the rest of that after the first ...
FZ_PAIR         = 12            ;   [cell pair] a scope's variables ...
FZ_ONE          = 13            ;   [a value] a space, and it ...
FZ_WORLD        = 14            ;   [scope] fz_w as it was
WE_PLAIN        = 0             ; What an error's message ends with (wr_msg's): nothing ...
WE_SHOWN        = 1             ;   ex, its first 60 characters ...
WE_NAMED        = 2             ;   the built-in ex's name ...
WE_ERROR        = 3             ;   the error ex's message ...
WE_CLOSERS      = 4             ;   the closers wanted

TH_LIST         = 0             ; A level of the way back: a list ...
TH_ENTRY        = 1             ;   a hash's entry ...
TH_HASH         = 2             ;   a hash, its entries ...
TH_FN           = 3             ;   a function (th_out), its variables (in th_last, its frame's last cell) ...
TH_THINGS       = 4             ;   and a run's (runs.inc): its things, each made already (th_out: those left) ...
TH_ENV          = 5             ;   one's variables (as TH_FN's) ...
TH_STEPS        = 6             ;   its steps (th_out: the words so far; th_last: the steps) ...
TH_RSTEPS       = 7             ;   (those of a rest in it) ...
TH_STEP         = 8             ;   one's words ...
TH_CODE         = 9             ;   a list of code, changed where it is ...
TH_IN           = 10            ;   (in n x), (code x), its code next ...
TH_FUN          = 11            ;   (fun n {names} {code}), its code next ...
TH_BOUND        = 12            ;   (bound f value ...)
.define TAG(n) <FIX(n)

.bss
wr_bank:    .res        1                                   ; The module's bank (0: not looked for yet), the entry looked at
wr_i:       .res        1
md_name:    .res        1                                   ; (mod_find's: its name's place in md_names)
wr_start:   .res        2                                   ; (A capture's start)
fz_deep:    .res        1                                   ; How many brackets are open
fz_c:       .res        1                                   ; (A tag's high byte)
fz_m:       .res        1                                   ; <> 0: in a function's code
fz_over:    .res        1                                   ; (cap_over, as it was)
th_scoped:  .res        1                                   ; <> 0: there's a scope to put code in
th_deep:    .res        1                                   ; The levels open; the one at's kind (a tag), its items so far (255
th_kind:    .res        1                                   ;   at most counted)
th_i:       .res        1
th_n:       .res        1                                   ; (A form's name's length)

; The way back's level (the reader's registers, as the wall's walk has them): the items not come to yet, the values so far, their
; last cons
th_cur          = w_cur
th_out          = w_out
th_last         = w_last
; A run's things (freeze: each a frame or a hash, in their order; thaw: the ones made), and the list's last cons
fz_things       = w_head
fz_tlast        = w_last
th_things       = w_head

.segment "CODE8"

; (freeze x), (thaw text [scope]): the module's
bi_freeze:
            jsr         wr_find
            bcs         wr_none
            FARX        wr_bank, wr_freeze
            rts
bi_thaw:
            jsr         wr_find
            bcs         wr_none
            FARX        wr_bank, wr_thaw
            rts
wr_none:
            FARN        3, nu_begin
            LDAX        s_wrnone
            jsr         out_text
            FARN        3, nu_end
            rts

; The module's bank found, once (wr_bank).  OUT: C = 1 if there's none, or it's another hylang's
wr_find:
            lda         wr_bank
            bne         @found
            ldy         #MD_HYWIRE
            jsr         mod_find
            bcs         @rts
            sta         wr_bank
            FARX        wr_bank, WR_CHECK
            bcc         @rts
            stz         wr_bank
            rts
@found:
            clc
@rts:
            rts

; A library module of the ROM's found.  IN: .Y = its name's place in md_names (MD_...).  OUT: .A = its bank; C = 1 if there's none
mod_find:
            sty         md_name
            stz         wr_i
@entry:
            LDR         r0, sn_me                           ; (The snapshot's: the start's over)
            lda         wr_i
            jsr         MODINFO
            bcs         @rts
            ldy         md_name
            ldx         #0
:
            lda         sn_me + ME_NAME,x
            cmp         md_names,y
            bne         @next
            iny
            inx
            cmp         #0
            bne         :-
            lda         sn_me + ME_TYPE
            cmp         #HT_LIBRARY
            bne         @next
            lda         sn_me + ME_BANK
            clc
@rts:
            rts
@next:
            inc         wr_i
            bra         @entry

.segment "RODATA8"
md_names:
MD_HYWIRE       = * - md_names
            .byte       "hywire", 0
MD_SHA          = * - md_names
            .byte       "sha", 0
s_wrnone:   .byte       "no module hywire made with this hylang", 0

            HYX2_LIBRARY "hywire", "HEADER9", "ROM9"

.segment "CODE9"
WR_CHECK        = $A000 + 48                                ; (Its first routine, at the same place in every build's)

; OUT: C = 1 if this module isn't of the hylang that's running
wr_check:
            lda         wire_id
            cmp         sn_key
            bne         :+
            lda         wire_id + 1
            cmp         sn_key + 1
            bne         :+
            clc
            rts
:
            sec
            rts
wire_id:    .word       0
.assert     wr_check = WR_CHECK, lderror, "freeze.inc: wr_check first in hywire's bank"

; (native-part b at n): a buffer, n bytes of the buffer b, its header at at in b's bank; (native-part b): the number of b's
; bank, as $00 takes it; (native-part b fd): b, a whole bank's, read from fd: how many bytes
nv_part:
            lda         cn
            cmp         #3
            bcc         :+
            jmp         @part
:
            jsr         nv_blob
            lda         blob_bank,x
            ldx         #0
            ldy         cn
            dey
            bne         @read
            jsr         fix_ax
            jmp         @ex
@read:
            sta         hd_x
            ldy         #2
            lda         (argp),y
            lsr
            sta         hd_a
            LDAX        $8008
            sta         hd_n
            stx         hd_n + 1
@some:
            lda         hd_x
            sta         $00
            lda         hd_n
            sta         r0
            ldx         hd_n + 1
            stx         r0 + 1
            sec                                             ; (To the bank's end, 4K at most)
            lda         #0
            sbc         hd_n
            sta         r1
            lda         #$A0
            sbc         hd_n + 1
            sta         r1 + 1
            ora         r1
            beq         @all
            lda         r1 + 1
            cmp         #$10
            bcc         :+
            LDR         r1, $1000
:
            lda         hd_a
            jsr         READ
            bcs         @all
            sta         hd_w
            stx         hd_w + 1
            ora         hd_w + 1
            beq         @all
            clc
            lda         hd_n
            adc         hd_w
            sta         hd_n
            lda         hd_n + 1
            adc         hd_w + 1
            sta         hd_n + 1
            bra         @some
@all:
            sec
            lda         hd_n
            sbc         #8
            pha
            lda         hd_n + 1
            sbc         #$80
            tax
            pla
            jsr         fix_ax
            bra         @ex
@part:
            stz         hn
            stz         hn + 1
            lda         #PK_BUFFER
            jsr         kind_alloc
            bcs         @nomem
            jsr         nv_blob                             ; (Its blob: in b's bank, by its header)
            ldy         #3
            lda         (argp),y
            lsr
            sta         hd_n + 1
            dey
            lda         (argp),y
            ror
            lsr         hd_n + 1                            ; (A fixnum's value, halved)
            ror
            sta         hd_n
            lda         hd_x
            and         #$F0
            ora         hd_n + 1
            sta         hd_n + 1
            ldy         #5
            lda         (argp),y
            lsr
            pha
            dey
            lda         (argp),y
            ror
            pha
            lda         hv
            ldx         hv + 1
            jsr         deref
            pla
            sta         (hp)
            ldy         #1
            pla
            sta         (hp),y
            iny
            lda         hd_n
            sta         (hp),y
            iny
            lda         hd_n + 1
            sta         (hp),y
            lda         hv
            ldx         hv + 1
@ex:
            sta         ex
            stx         ex + 1
            clc
            rts
@nomem:
            FARN        5, y_nomem9
            rts
; .X = the number of the blobs' bank b (argument 0) is in, hd_x its blob's high byte
nv_blob:
            ldy         #1
            lda         (argp),y
            tax
            lda         (argp)
            jsr         deref
            ldy         #3
            lda         (hp),y
            sta         hd_x
            lsr
            lsr
            lsr
            lsr
            tax
            rts

; What's in hylang's banks
wr_print:
            FARN        2, print_val
            rts
wr_clear:
            FARN        8, w_clear
            rts
wr_intr:
            FARN        1, intr_err
            rts

; A text begun (the output captured) ...
wr_begin:
            jsr         cap_begin
            sta         wr_start
            stx         wr_start + 1
            rts
;   and made: ex, a string.  OUT: C = 1 if there's no room
wr_end:
            lda         wr_start
            ldx         wr_start + 1
            jsr         cap_end
            bcs         :+
            MOVW        ex, hv
:
            rts

; ex = an error: the zero-terminated texts at .A, .X and hq, and what .Y says (WE_PLAIN ...).  OUT: C = 1 if there's no room
wr_msg:
            pha
            phx
            phy
            lda         hq + 1
            pha
            lda         hq
            pha
            jsr         wr_begin
            pla
            plx
            jsr         out_text
            ply
            plx
            pla
            jsr         out_text
            cpy         #WE_CLOSERS
            beq         @closers
            lda         ex
            ldx         ex + 1
            dey
            beq         @shown
            dey
            beq         @named
            dey
            bne         wr_enderror
            jsr         cell_get                            ; (An error's message, as print has it: .Y 0)
            iny
            jsr         wr_print
            bra         wr_enderror
@shown:
            FARN        8, w_short
            bra         wr_enderror
@named:
            FARN        2, pr_bname
            bra         wr_enderror
@closers:
            ldx         #0
:
            cpx         cl_len
            beq         wr_enderror
            lda         closers,x
            jsr         out_byte
            inx
            bra         :-
; The text so far made ex, an error.  OUT: C = 1 if there's no room
wr_enderror:
            jsr         wr_end
            bcs         @rts
            lda         ex                                  ; (Past a string's most: an error already)
            ldx         ex + 1
            jsr         kind_of
            cmp         #PK_ERROR
            clc
            beq         @rts
            MOVW        hv, ex
            jsr         error_wrap
            bcs         @rts
            MOVW        ex, hv
@rts:
            rts

; ex, an error: its code :inval, or the atom of the name hq, hn (wr_code).  OUT: C = 1 if there's no room
wr_inval:
            LDHQ        s_fzinval, 5
wr_code:
            lda         #PK_ATOM
            jsr         intern
            bcs         :+
            lda         ex
            ldx         ex + 1
            jsr         deref
            ldy         #2
            lda         hv
            sta         (hp),y
            iny
            lda         hv + 1
            sta         (hp),y
            clc
:
            rts

; (freeze x)
wr_freeze:
            tsx
            stx         fz_sp
            stz         fz_deep
            stz         fz_m
            stz         fz_run
            stz         fz_sep
            MOVW        fz_w, cs_cur
            lda         cap_over
            sta         fz_over
            jsr         wr_begin
            lda         #<FZ_END
            ldx         #>FZ_END
            jsr         push
            ldy         #0
            jsr         th_arg
            sta         ex
            stx         ex + 1
            jmp         fz_value

; On with what's to do
fz_next:
            bit         intr
            bmi         fz_intr
            lda         cap_over
            bne         fz_toobig
            jsr         pop
            lsr                                             ; (A tag, or FZ_END)
            bcs         :+
            jmp         wr_end
:
            asl
            stx         fz_c
            tax
            stz         fz_m
            jmp         (fz_tab,x)

; Ctrl-C (or a limit): ex the error
fz_intr:
            jsr         fz_undo
            jmp         wr_intr
fz_toobig:
            LDAX        s_fztoobig
            ldy         #WE_PLAIN
            jsr         fz_msg
            bcs         :+
            LDHQ        s_fzrange, 5
            jmp         wr_code
:
            rts
fz_toodeep:
            jsr         fz_undo
            LDAX        s_cstoodeep
            jsr         msg_err
            bcs         :+
            MOVW        ex, hv
:
            rts

; ex = the error "'freeze': ", the zero-terminated text at .A, .X and what .Y says (WE_PLAIN ...)
fz_msg:
            pha
            phx
            phy
            jsr         fz_undo
            lda         #<s_fzq
            sta         hq
            lda         #>s_fzq
            sta         hq + 1
            ply
            plx
            pla
            jmp         wr_msg

; What's to do dropped, and the text so far, and a run's things
fz_undo:
            jsr         wr_clear
@word:
            jsr         pop
            cmp         #<FZ_END
            bne         @word
            cpx         #>FZ_END
            bne         @word
            lda         fz_over
            sta         cap_over
            lda         wr_start
            ldx         wr_start + 1
            jmp         cap_drop

; A closer out
fz_close:
            lda         fz_c
            jsr         out_byte
            dec         fz_deep
            jmp         fz_next

; A list's items after the first, each after a space (fz_citems: in code)
fz_citems:
            inc         fz_m
fz_items:
            jsr         pop
            cpx         #0
            bne         @lb961
            jmp         fz_next
@lb961:
            sta         ex
            stx         ex + 1
            lda         #' '
            jsr         out_byte
; ex, a cons: its first item, the rest to do
fz_first:
            lda         #TAG(FZ_ITEMS)
            ldy         fz_m
            beq         :+
            lda         #TAG(FZ_CITEMS)
:
            jsr         fz_split
; ex, a value, out
fz_value:
            lda         ex
            lsr
            bcs         fz_leaf
            ldx         ex + 1
            cpx         #IMM_PAGES
            bcs         @cell
            cpx         #>BUILTIN0
            bcc         @lb973
            jmp         fz_builtin
@lb973:
            cpx         #>CHAR0
            bcc         @lb955
            jmp         fz_char
@lb955:
            cmp         #SNIL / 2                           ; (NIL and T; (), code; exit)
            bcc         fz_leaf
            beq         fz_snil
            jmp         fz_cant
@cell:
            ldy         pk,x
            lda         fz_run
            bne         @run
            lda         fz_m                                ; (In code: no function, no hash)
            beq         :+
            cpy         #PK_PARTIAL
            beq         @cant
            cpy         #PK_FUNC
            beq         @cant
            cpy         #PK_HASH
            beq         @cant
:
            ldx         fz_how,y
            jmp         (fz_hows,x)
@run:
            ldx         fz_rhow,y
            lda         fz_m
            beq         :+
            ldx         fz_chow,y
:
            jmp         (fz_hows,x)
@cant:
            jmp         fz_cant

; One the printer writes as it's to be: a number, a string, NIL, T, a name ...
fz_leaf:
            lda         ex
            ldx         ex + 1
            ldy         #3
            jsr         wr_print
            jmp         fz_next

; An item alone, after a space
fz_item:
            jsr         pop
            sta         ex
            stx         ex + 1
            lda         #' '
            jsr         out_byte
            jsr         fz_car
            bra         fz_value

; Code: only in a function's.  An S-expression (empty, NIL); a symbol
fz_sexpr:
            lda         fz_m
            beq         fz_code
            lda         #'('
            ldx         #')'
            jsr         fz_open
            jmp         fz_first
fz_snil:
            lda         fz_m
            beq         fz_code
            lda         fz_run                              ; (In a run, as it is)
            bne         :+
            stz         ex
:
            jmp         fz_leaf
fz_symbol:
            lda         fz_m
            bne         fz_leaf
; What can't be written: code; a built-in; the rest.  (A run's can be)
fz_code:
            lda         fz_run
            beq         :+
            jmp         fz_rcode
:
            LDAX        s_fzcode
            ldy         #WE_SHOWN
            jmp         fz_msg
fz_builtin:
            lda         fz_run
            beq         :++
            lda         fz_m
            bne         :+
            jmp         fz_rbuiltin
:
            jmp         fz_embed
:
            lda         fz_m
            bne         fz_cant
fz_nobuiltin:
            LDAX        s_fzbuiltin
            ldy         #WE_NAMED
            jmp         fz_msg
fz_cant:
            LDAX        s_fzcant
            ldy         #WE_SHOWN
            jmp         fz_msg
fz_buffer:
            LDAX        s_fzbuffer
            bra         fz_plain
fz_stream:
            LDAX        s_fzstream
            bra         fz_plain
fz_strlong:
            LDAX        s_fzstrlong
fz_plain:
            ldy         #WE_PLAIN
            jmp         fz_msg

; A character: itself, from a space to ~, or by its name in code (there (char code) is a call); else (char code)
fz_char:
            lda         ex + 1                              ; (Its code: the value's bits 8-1)
            lsr
            lda         ex
            ror
            cmp         #' '
            bcc         :+
            cmp         #127
            bcs         @lb972
            jmp         fz_leaf
@lb972:
:
            ldy         fz_m
            beq         :+
            FARN        2, char_name
            bcs         @lb954
            jmp         fz_leaf
@lb954:
            ldy         fz_run
            beq         :+
            jmp         fz_embed
:
            pha
            LDAX        s_fzchar
            jsr         out_text
            pla
            ldx         #0
            jsr         out_dec
            lda         #')'
            jsr         out_byte
            jmp         fz_next

; A string: no longer than the reader has room for
fz_string:
            lda         ex
            ldx         ex + 1
            jsr         deref
            ldy         #1
            lda         (hp),y
            cmp         #>SCRATCH_SIZE
            bcs         @lb953
            jmp         fz_leaf
@lb953:
            bne         fz_strlong
            lda         (hp)
            bne         fz_strlong
            jmp         fz_leaf

; An atom: its name one that can be read
fz_atom:
            jsr         fz_readable
            bcs         @lb960
            jmp         fz_leaf
@lb960:
            LDAX        s_fzname
            ldy         #WE_SHOWN
            jmp         fz_msg

; A list with the scope it was written in: the list
fz_scoped:
            jsr         fz_car
            jmp         fz_value

fz_list:
            lda         #'{'
            ldx         #'}'
            jsr         fz_open
            jmp         fz_first

; A partially applied built-in: an error, as it is (a scope's one too), but a run's rest (runs.inc), and a function that's wrapped
; (scopes.inc's): itself, its scope's names the ones that count in it (fz_w); in a scope, an error
fz_partial:
            jsr         fz_isrest
            bcc         :+
            jmp         fz_rest
:
            lda         ex
            ldx         ex + 1
            FARN        8, w_isbridge
            bcs         @plain
            sta         eu
            stx         eu + 1
            ldy         #0
            jsr         cell_get
            sta         et
            stx         et + 1
            jsr         kind_of
            cmp         #PK_SCOPE
            beq         @plain
            lda         cs_cur + 1
            bne         fz_outside
            PUSHV       fz_w
            lda         #TAG(FZ_WORLD)
            jsr         fz_tag
            lda         eu
            ldx         eu + 1
            jsr         th_rest
            dey
            jsr         cell_get
            sta         fz_w
            stx         fz_w + 1
            MOVW        ex, et
            jmp         fz_value
@plain:
            jsr         fz_car
            jmp         fz_value
fz_outside:
            LDAX        s_fzoutside
            ldy         #WE_PLAIN
            jsr         fz_msg
            bcs         :+
            FARN        3, cs_perm
:
            rts

; A function: its names, its code, then the variables it names
fz_func:
            ldy         #3
            lda         ex
            ldx         ex + 1
            jsr         cell_get
            and         #FN_FEXPR
            beq         :+
            LDAX        s_fzfexpr
            jmp         fz_plain
:
            LDAX        s_fzfn
            jsr         out_text
            ldx         #')'
            jsr         fz_closer
            PUSHV       ex
            lda         #TAG(FZ_FREE)
            jsr         fz_tag
            ldy         #1
            lda         ex
            ldx         ex + 1
            jsr         cell_get
            jsr         push
            lda         #TAG(FZ_CODE)
            jsr         fz_tag
            inc         fz_m
            jsr         fz_car
            jmp         fz_value
; Its code, after a space
fz_body:
            inc         fz_m
            jsr         pop
            sta         ex
            stx         ex + 1
            lda         #' '
            jsr         out_byte
            jmp         fz_value

; Its variables found (cf: a name, its value ...; UNBOUND, the function itself): each symbol in its code, once, that isn't one of
; its names or the evaluator's (&1 ...), and is bound where it was made
fz_free:
            jsr         pop
            sta         w_f
            stx         w_f + 1
            PUSHV       ee
            stz         cf
            stz         cf + 1
            lda         w_f
            ldx         w_f + 1
            ldy         #2
            jsr         cell_get
            sta         ee
            stx         ee + 1
            lda         #0                                  ; (The lists not finished with, over a NIL)
            tax
            jsr         push
            lda         w_f
            ldx         w_f + 1
            ldy         #1
            jsr         cell_get
@list:
            sta         w_cur
            stx         w_cur + 1
@next:
            ldx         w_cur + 1
            bne         @item
            jsr         pop
            cpx         #0
            bne         @list
            POPV        ee
            MOVW        ex, cf
            jsr         wr_clear
            jmp         fz_vars1
@item:
            lda         w_cur
            ldy         #0
            jsr         cell_get
            sta         ex
            stx         ex + 1
            lda         w_cur
            ldx         w_cur + 1
            iny
            jsr         cell_get
            sta         w_cur
            stx         w_cur + 1
@what:
            lda         ex
            ldx         ex + 1
            jsr         kind_of
            cmp         #PK_SYMBOL
            beq         @symbol
            cmp         #PK_SCOPED
            bne         :+
            jsr         fz_car
            bra         @what
:
            cmp         #PK_QCONS
            beq         :+
            cmp         #PK_SCONS
            bne         @next
:
            lda         w_cur + 1
            beq         :+
            PUSHV       w_cur
:
            lda         ex
            ldx         ex + 1
            bra         @list
@symbol:
            jsr         fz_name
            lda         (hp)
            cmp         #'&'
            beq         @next
            lda         w_f
            ldx         w_f + 1
            ldy         #0
            jsr         cell_get
            stz         fz_c
            jsr         fz_in
            bcc         @lb952
            jmp         @next
@lb952:
            lda         cf
            ldx         cf + 1
            inc         fz_c
            jsr         fz_in
            bcc         @lb951
            jmp         @next
@lb951:
            FARN        1, find_bound
            bcc         @lb950
            jmp         @next
@lb950:
            lda         (hp),y
            sta         w_val
            iny
            lda         (hp),y
            sta         w_val + 1
            MOVW        et, ex
            jsr         fz_add
            bcs         @nomem
            lda         w_val                               ; (The function itself: its code, its scope)
            ldx         w_val + 1
            jsr         kind_of
            cmp         #PK_FUNC
            bne         @value
            ldy         #2
@same:
            lda         w_f
            ldx         w_f + 1
            jsr         cell_get
            sta         et
            stx         et + 1
            lda         w_val
            ldx         w_val + 1
            jsr         cell_get
            cmp         et
            bne         @value
            cpx         et + 1
            bne         @value
            dey
            bne         @same
            lda         #<UNBOUND
            sta         w_val
            stz         w_val + 1
@value:
            MOVW        et, w_val
            jsr         fz_add
            bcs         @nomem
            jmp         @next
@nomem:
            jsr         pop                                 ; (The lists, and ee)
            cpx         #0
            bne         @nomem
            POPV        ee
            jsr         fz_undo
            sec
            rts

; et at the end of the list cf
fz_add:
            FARN        2, lb_add
            rts

; A function's variables: { and a name, a space and its value, and }
fz_vars:
            jsr         pop
            sta         ex
            stx         ex + 1
fz_vars1:
            ldx         ex + 1
            bne         :+
            jmp         fz_next
:
            lda         ex
            ldy         #1
            jsr         cell_get
            sta         et
            stx         et + 1
            jsr         cell_get
            jsr         push
            lda         #TAG(FZ_VARS)
            jsr         fz_tag
            lda         #' '
            jsr         out_byte
            lda         #'{'
            ldx         #'}'
            jsr         fz_open
            jsr         fz_car
            ldy         #3
            jsr         wr_print
            lda         et
            ldx         et + 1
            ldy         #0
            jsr         cell_get
            sta         ex
            stx         ex + 1
            cpx         #0
            bne         :+
            cmp         #UNBOUND
            bne         :+
            jmp         fz_next
:
            lda         #' '
            jsr         out_byte
            jmp         fz_value

; OUT: C = 1 if ex is one of the list .A, .X's items (fz_c <> 0: of its first, third ...)
fz_in:
            cpx         #0
            beq         @no
            pha
            phx
            ldy         #0
            jsr         cell_get
            cmp         ex
            bne         :+
            cpx         ex + 1
            beq         @yes
:
            plx
            pla
            ldy         #1
            jsr         cell_get
            ldy         fz_c
            beq         fz_in
            ldy         #1
            jsr         cell_get
            bra         fz_in
@yes:
            pla
            pla
            rts                                             ; (C = 1: the same)
@no:
            clc
            rts

; A hash: its entries (a proxy's: its hash's)
fz_hash:
            lda         ex
            ldx         ex + 1
            ldy         #H_FLAGS
            jsr         cell_get
            and         #H_PROXY
            beq         :+
            ldy         #H_REAL
            jsr         fz_word
:
            LDAX        s_fzhash
            jsr         out_text
            ldx         #')'
            jsr         fz_closer
            ldy         #H_ITEMS
            jsr         fz_word
            bra         fz_entry1
fz_entry:
            jsr         pop
            sta         ex
            stx         ex + 1
fz_entry1:
            ldx         ex + 1
            beq         @done
            lda         #TAG(FZ_ENTRY)
            jsr         fz_split
            lda         ex
            ldx         ex + 1
            jsr         kind_of                             ; (Past the entries, its tags: left)
            cmp         #PK_QCONS
            bne         @done
            lda         #' '
            jsr         out_byte
            lda         #'{'
            ldx         #'}'
            jsr         fz_open
            lda         #TAG(FZ_ITEM)                       ; (Its key, then its value, and no more)
            jsr         fz_split
            jmp         fz_value
@done:
            jmp         fz_next

; ex, a cons: its rest to do (.A the tag), ex its first
fz_split:
            pha
            lda         ex
            ldx         ex + 1
            ldy         #1
            jsr         cell_get
            jsr         push
            pla
            ldx         #0
            jsr         push
            bra         fz_car
; The tag .A
fz_tag:
            ldx         #0
            jmp         push
; ex = its first word (fz_car), its word .Y (fz_word)
fz_car:
            ldy         #0
fz_word:
            lda         ex
            ldx         ex + 1
            jsr         cell_get
            sta         ex
            stx         ex + 1
            rts

; An opener, .A, out, and its closer, .X, to do (fz_closer: that alone).  Too many of them: the error, from here
fz_open:
            phx
            jsr         out_byte
            plx
fz_closer:
            lda         #TAG(FZ_CLOSE)
            jsr         push
            inc         fz_deep
            lda         fz_deep
            cmp         #FZ_DEEP + 1
            bcs         :+
            rts
:
            pla
            pla
            jmp         fz_toodeep

; OUT: C = 1 if the name of ex, an atom, isn't one that can be read back as it is.  (Letters, digits and - : it can.  Any other:
; the reader's asked, but one with a capital, which it would change)
fz_readable:
            jsr         fz_name
            lda         hn + 1
            beq         @lb959
            jmp         @no
@lb959:
            ldy         #0
            stz         fz_c
@byte:
            cpy         hn
            beq         @all
            lda         (hp),y
            iny
            cmp         #'-'
            beq         @byte
            cmp         #'0'
            bcc         @ask
            cmp         #'9' + 1
            bcc         @byte
            cmp         #'A'
            bcc         @ask
            cmp         #'Z' + 1
            bcs         @lb971
            jmp         @no
@lb971:
            cmp         #'a'
            bcc         @ask
            cmp         #'z' + 1
            bcc         @byte
@ask:
            sta         fz_c
            bra         @byte
@all:
            lda         fz_c
            bne         @lb970
            jmp         @yes
@lb970:
            lda         #':'                                ; (In the reader's text)
            sta         text
            ldy         #0
:
            lda         (hp),y
            sta         text + 1,y
            iny
            cpy         hn
            bne         :-
            lda         #0
            sta         text + 1,y
            lda         hn
            sta         t_len
            stz         t_len + 1
            inc         t_len
            bne         :+
            inc         t_len + 1
:
            PUSHV       fz_things                           ; (The reader's registers: a run's things there)
            PUSHV       fz_tlast
            FARN        2, read_text
            php
            pha
            POPV        fz_tlast
            POPV        fz_things
            pla
            plp
            stz         t_len
            stz         t_len + 1
            bcs         @nomem
            cmp         #RD_DONE
            bne         @no
            lda         hv                                  ; (One item, the same atom)
            ldx         hv + 1
            ldy         #1
            jsr         cell_get
            cpx         #0
            bne         @no
            lda         hv
            ldx         hv + 1
            dey
            jsr         cell_get
            cmp         ex
            bne         @no
            cpx         ex + 1
            bne         @no
@yes:
            clc
            rts
@no:
            sec
            rts
@nomem:
            pla
            pla
            jsr         fz_undo
            sec
            rts

; hp, hn = the name of ex, an atom or a symbol
fz_name:
            lda         ex
            ldx         ex + 1
            ldy         #0
            jsr         cell_get
            jmp         blob_data

.segment "RODATA9"
fz_tab:     .addr       fz_items, fz_close, fz_item, fz_entry, fz_citems, fz_body, fz_free, fz_vars
            .addr       fz_step, fz_word1, fz_athings, fz_thing, fz_pair, fz_one, fz_unworld
FZH_CANT        = 0             ; How each kind is written (fz_hows's, twice)
FZH_LEAF        = 2
FZH_SEXPR       = 4
FZH_LIST        = 6
FZH_SCOPED      = 8
FZH_STRING      = 10
FZH_PARTIAL     = 12
FZH_ATOM        = 14
FZH_HASH        = 16
FZH_STREAM      = 18
FZH_BUFFER      = 20
FZH_SYMBOL      = 22
FZH_FUNC        = 24
FZH_RCODE       = 26            ; (In a run: runs.inc)
FZH_RIN         = 28
FZH_RERROR      = 30
FZH_RPARTIAL    = 32
FZH_RFUNC       = 34
FZH_RHASH       = 36
FZH_CSEXPR      = 38
FZH_CSCOPED     = 40
FZH_EMBED       = 42
fz_hows:    .addr       fz_cant, fz_leaf, fz_sexpr, fz_list, fz_scoped, fz_string, fz_partial, fz_atom, fz_hash, fz_stream, fz_buffer
            .addr       fz_symbol, fz_func, fz_rcode, fz_rin, fz_rerror, fz_rpartial, fz_rfunc, fz_rhash, fz_csexpr, fz_cscoped, fz_embed
fz_how:     .byte       FZH_CANT, FZH_CANT, FZH_CANT, FZH_SEXPR, FZH_LIST, FZH_SCOPED   ; (PK_NONE to PK_SCOPED)
            .byte       FZH_STRING, FZH_LEAF, FZH_LEAF, FZH_CANT, FZH_CANT, FZH_CANT    ; (PK_STRING to PK_ERROR)
            .byte       FZH_PARTIAL, FZH_SYMBOL, FZH_ATOM, FZH_FUNC, FZH_HASH           ; (PK_PARTIAL to PK_HASH)
            .byte       FZH_STREAM, FZH_CANT, FZH_CANT, FZH_CANT, FZH_CANT, FZH_BUFFER  ; (PK_STREAM to PK_BUFFER)
.assert     * - fz_how = PK_KINDS, error, "freeze.inc: a kind each (fz_how)"
fz_rhow:    .byte       FZH_CANT, FZH_CANT, FZH_CANT, FZH_RCODE, FZH_LIST, FZH_RIN      ; (A run's values: PK_NONE to PK_SCOPED)
            .byte       FZH_STRING, FZH_LEAF, FZH_LEAF, FZH_CANT, FZH_CANT, FZH_RERROR  ; (PK_STRING to PK_ERROR)
            .byte       FZH_RPARTIAL, FZH_RCODE, FZH_ATOM, FZH_RFUNC, FZH_RHASH         ; (PK_PARTIAL to PK_HASH)
            .byte       FZH_STREAM, FZH_CANT, FZH_CANT, FZH_CANT, FZH_CANT, FZH_BUFFER  ; (PK_STREAM to PK_BUFFER)
.assert     * - fz_rhow = PK_KINDS, error, "freeze.inc: a kind each (fz_rhow)"
fz_chow:    .byte       FZH_CANT, FZH_CANT, FZH_CANT, FZH_CSEXPR, FZH_LIST, FZH_CSCOPED ; (Its code: PK_NONE to PK_SCOPED)
            .byte       FZH_STRING, FZH_LEAF, FZH_LEAF, FZH_CANT, FZH_CANT, FZH_EMBED   ; (PK_STRING to PK_ERROR)
            .byte       FZH_EMBED, FZH_LEAF, FZH_ATOM, FZH_EMBED, FZH_EMBED             ; (PK_PARTIAL to PK_HASH)
            .byte       FZH_STREAM, FZH_CANT, FZH_CANT, FZH_CANT, FZH_CANT, FZH_BUFFER  ; (PK_STREAM to PK_BUFFER)
.assert     * - fz_chow = PK_KINDS, error, "freeze.inc: a kind each (fz_chow)"
s_fzq:      .byte       "'freeze': ", 0
s_fztoobig: .byte       "it's too big to send", 0
s_fzrange:  .byte       "range"
s_fzinval:  .byte       "inval"
s_fzcode:   .byte       "code isn't data: ", 0
s_fzbuiltin: .byte      "a built-in can't be sent: ", 0
s_fzcant:   .byte       "it can't be sent: ", 0
s_fzbuffer: .byte       "a buffer can't be sent", 0
s_fzstream: .byte       "a stream can't be sent", 0
s_fzstrlong: .byte      "a string of more than 4096 bytes can't be sent", 0
s_fzname:   .byte       "it has a name that can't be written: ", 0
s_fzchar:   .byte       "(char ", 0
s_fzhash:   .byte       "(hash", 0
s_fzfn:     .byte       "(fn ", 0
s_fzfexpr:  .byte       "an fexpr can't be sent", 0
s_fzoutside: .byte      "it has a function from outside the scope", 0

.segment "CODE9"

; (thaw text [scope])
wr_thaw:
            ldy         #0
            jsr         th_arg
            jsr         kind_of
            cmp         #PK_STRING
            beq         :+
            LDAX        s_thstring
            jmp         th_plain
:
            lda         cn
            cmp         #2
            bcs         @given
            FARN        3, cs_empty                         ; (None: one for the symbols in the text, dropped after)
            bcc         :+
            rts
:
            MOVW        et, hv
            lda         #0
            bra         @scope
@given:
            ldy         #2
            jsr         th_arg
            jsr         kind_of
            cmp         #PK_PARTIAL
            bne         @noscope
            jsr         th_arg
            FARN        8, w_isbridge
            bcs         @noscope
            ldy         #0
            jsr         cell_get
            sta         et
            stx         et + 1
            jsr         kind_of
            cmp         #PK_SCOPE
            beq         @scope
@noscope:
            LDAX        s_thscope
            jmp         th_plain
@scope:
            sta         th_scoped                           ; (0, or PK_SCOPE)
            PUSHV       cs_cur
            PUSHV       et
            lda         #<FZ_END
            ldx         #>FZ_END
            jsr         push
            MOVW        cs_cur, et
            stz         th_deep
            stz         th_run
            lda         #1                                  ; (The text to a tree: its numbers decimal)
            sta         rd_dec
            ldy         #0
            jsr         th_arg
            FARN        2, read_string
            stz         rd_dec
            bcc         :+
            jmp         th_nomem
:
            cmp         #RD_DONE
            beq         @one
            cmp         #RD_MORE
            beq         @more
            MOVW        ex, hv                              ; (An error: its message)
            LDAX        s_thcolon
            ldy         #WE_ERROR
            jmp         th_msg
@more:
            LDAX        s_thmiss
            ldy         #WE_CLOSERS
            jmp         th_msg
@one:
            jsr         wr_clear                            ; (The registers: the reader's no more)
            lda         hv                                  ; (One item)
            ldx         hv + 1
            jsr         kind_of
            cmp         #PK_SCONS
            bne         @notone
            MOVW        ex, hv
            ldy         #1
            jsr         th_word
            cpx         #0
            bne         @notone
            jsr         th_car
            jmp         th_value
@notone:
            LDAX        s_thone
            jmp         th_plainu

; .A, .X = the argument at .Y (twice its place).  Keeps .Y
th_arg:
            lda         (argp),y
            pha
            iny
            lda         (argp),y
            dey
            tax
            pla
            rts

; .A, .X = ex's word .Y; ex = its first
th_word:
            lda         ex
            ldx         ex + 1
            jmp         cell_get
th_car:
            ldy         #0
            jsr         th_word
            sta         ex
            stx         ex + 1
            rts

; ex, a piece of the tree, to the value it's the text of
th_value:
            lda         ex
            lsr
            bcs         th_got
            ldx         ex + 1
            cpx         #IMM_PAGES
            bcs         @cell
            cpx         #0
            bne         th_got
            cmp         #SNIL / 2                           ; ((): code)
            beq         th_code
            bra         th_got
@cell:
            lda         pk,x
            cmp         #PK_QCONS
            bne         :+
            lda         #TAG(TH_LIST)
            jmp         th_open
:
            cmp         #PK_SCONS
            beq         th_form
            cmp         #PK_SYMBOL
            bne         th_got

; ex, code: an error (in a run: it isn't one)
th_code:
            lda         th_run
            beq         :+
            jmp         th_norun
:
            LDAX        s_thcode
            ldy         th_scoped
            bne         :+
            LDAX        s_thnoscope
:
            ldy         #WE_SHOWN
            jmp         th_msg

; ex, a value: the level's it's in (none: thaw's)
th_got:
            ldx         th_kind
            lda         th_deep
            beq         :+
            jmp         (th_gots - 1,x)
:
            jmp         th_done
; An entry's: its key
th_entrygot:
            lda         th_i
            bne         th_more
            lda         ex
            ldx         ex + 1
            jsr         kind_of
            ldx         #THK_KINDS - 1
:
            cmp         th_keys,x
            beq         th_more
            dex
            bpl         :-
            LDAX        s_thkey
            ldy         #WE_SHOWN
            jmp         th_msg
; A list's: at its end
th_more:
            jsr         th_append
            bcc         :+
            jmp         th_nomem
:
            inc         th_i
            bne         th_next
            dec         th_i
th_next:
            lda         th_cur
            ldx         th_cur + 1
            ldy         #1
            jsr         cell_get
            sta         th_cur
            stx         th_cur + 1
            jmp         th_item

; ex, an S-expression: what its first, a symbol, says it is
th_form:
            ldx         #0
            lda         th_run
            beq         :+
            ldx         #th_rforms - th_forms
:
            jsr         th_find
            bcs         :+
            jmp         (th_formtab,x)
:
            jmp         th_code

; (char code)
th_char:
            ldy         #1
            jsr         th_word
            cpx         #0
            bne         @lb958
            jmp         th_code
@lb958:
            sta         et
            stx         et + 1
            jsr         cell_get                            ; (No more than that)
            cpx         #0
            beq         @lb957
            jmp         th_code
@lb957:
            lda         et
            ldx         et + 1
            ldy         #0
            jsr         cell_get
            cpx         #2                                  ; (0 to 255: a fixnum's value, 2 * it + 1)
            bcc         @lb956
            jmp         th_code
@lb956:
            lsr
            bcs         @lb955
            jmp         th_code
@lb955:
            asl
            sta         ex
            txa
            adc         #>CHAR0
            sta         ex + 1
            jmp         th_got

; (hash {key value} ...)
th_hash:
            ldy         #1
            jsr         th_word
            sta         ex
            stx         ex + 1
            lda         #TAG(TH_HASH)
; A level opened, its kind .A, the items ex
th_open:
            jsr         th_push
            jmp         th_item
th_push:
            pha
            PUSHV       th_cur
            PUSHV       th_out
            PUSHV       th_last
            lda         th_kind
            ora         #1
            ldx         th_i
            jsr         push
            pla
            sta         th_kind
            stz         th_i
            inc         th_deep
            MOVW        th_cur, ex
            stz         th_out
            stz         th_out + 1
            rts

; The item at th_cur
th_item:
            bit         intr
            bpl         :+
            jmp         th_intr
:
            lda         th_cur
            ldx         th_cur + 1
            bne         :+
            MOVW        ex, th_out
            ldx         th_kind
            jmp         (th_ends - 1,x)
:
            ldy         #0
            jsr         cell_get
            sta         ex
            stx         ex + 1
            ldx         th_kind
            jmp         (th_items - 1,x)

; (fn {names} {code} {name value} ...), if there's a scope for it
th_fn:
            lda         th_scoped
            bne         :+
            jmp         th_code
:
            lda         ex                                  ; (cr: the names on)
            ldx         ex + 1
            jsr         th_rest
            sta         cr
            stx         cr + 1
            jsr         th_quoted
            bcs         @bad
            sta         et
            stx         et + 1
@name:
            cpx         #0
            beq         @code
            sta         cf
            stx         cf + 1
            ldy         #0
            jsr         cell_get
            jsr         kind_of
            cmp         #PK_SYMBOL
            bne         @bad
            lda         cf
            ldx         cf + 1
            jsr         th_rest
            bra         @name
@code:
            jsr         th_crnext
            jsr         th_quoted
            bcs         @bad
            sta         eu
            stx         eu + 1
            jsr         th_crnext                           ; (Its variables: each {name} or {name value})
@var:
            sta         cf
            stx         cf + 1
            cpx         #0
            beq         @make
            jsr         th_quoted
            cpx         #0                                  ; (Not one, or an empty one)
            beq         @bad
            pha
            phx
            ldy         #0
            jsr         cell_get
            jsr         kind_of
            plx
            tay
            pla
            cpy         #PK_SYMBOL
            bne         @bad
            jsr         th_rest
            cpx         #0
            beq         :+
            jsr         th_rest
            cpx         #0
            bne         @bad
:
            lda         cf
            ldx         cf + 1
            jsr         th_rest
            bra         @var
@bad:
            LDAX        s_thfn
            jmp         th_plainu
@make:
            PUSHV       ee
            stz         ee
            stz         ee + 1
            lda         cr + 1                              ; (Its variables' frame, if it has any)
            beq         :+
            lda         #PK_FRAME16
            jsr         cell_alloc
            bcs         @nomem
            MOVW        ee, hv
:
            stz         fa_flags
            FARN        3, fn_make
@nomem:
            php
            lda         ee
            ldx         ee + 1
            sta         cf
            stx         cf + 1
            POPV        ee
            plp
            bcc         :+
            jmp         th_nomem
:
            MOVW        et, ex
            MOVW        ex, cr
            lda         #TAG(TH_FN)
            jsr         th_push
            MOVW        th_out, et
            MOVW        th_last, cf
            jmp         th_item

; .A, .X = its rest
th_rest:
            ldy         #1
            jmp         cell_get
; cr, .A, .X = cr's rest
th_crnext:
            lda         cr
            ldx         cr + 1
            jsr         th_rest
            sta         cr
            stx         cr + 1
            rts
; .A, .X = the first of the conses .A, .X, a list ({...}): its own.  OUT: C = 1 and .X = 0 if there's none, or it isn't a list
th_quoted:
            cpx         #0
            beq         @no
            ldy         #0
            jsr         cell_get
            jsr         q_conses
            bcc         :+
@no:
            ldx         #0
            sec
:
            rts

; A function's variable: {name value}, its value next; or {name}, the function itself
th_var:
            ldy         #1
            jsr         th_word
            cpx         #0
            beq         :+
            dey
            jsr         cell_get
            sta         ex
            stx         ex + 1
            jmp         th_value
:
            MOVW        ex, th_out
; ex, the value of the variable at th_cur: a pair in the function's frame (th_last its last cell, of three: th_i)
th_bind:
            lda         th_i
            cmp         #3
            bcc         :+
            stz         th_i
            lda         #PK_FRAME16
            jsr         cell_alloc
            bcs         @nomem
            MOVW        et, hv                              ; (Linked from the last one)
            MOVW        hv, th_last
            lda         et
            ldx         et + 1
            ldy         #1
            jsr         cell_set
            MOVW        th_last, et
:
            MOVW        hv, th_last
            lda         th_i
            inc
            inc         th_i
            asl
            tay
            iny
            lda         ex
            ldx         ex + 1
            jsr         cell_set
            phy
            lda         th_cur
            ldx         th_cur + 1
            ldy         #0
            jsr         cell_get
            jsr         cell_get
            ply
            dey
            jsr         cell_set
            lda         ht                                  ; (Bound in a frame: looked for there)
            ldx         ht + 1
            jsr         deref
            ldy         #6
            lda         (hp),y
            lsr
            bcs         :+
            lda         (hp),y
            ora         #SF_LOCAL
            sta         (hp),y
            jsr         vm_rebind
:
            jmp         th_next
@nomem:
            jmp         th_nomem

; A hash's entry: {key value}
th_entry:
            lda         ex
            ldx         ex + 1
            jsr         kind_of
            cmp         #PK_QCONS
            bne         @bad
            ldy         #1
            jsr         th_word
            cpx         #0
            beq         @bad
            jsr         cell_get
            cpx         #0
            bne         @bad
            lda         #TAG(TH_ENTRY)
            jmp         th_open
@bad:
            LDAX        s_thentry
            jmp         th_plainu

; An entry's end: ex, {key value}.  A key a hash may not take (a number that isn't an integer, a name of its own) is tried in one
; of its own first: the error's what that says
th_entryend:
            ldy         #0
            jsr         th_word
            sta         et
            stx         et + 1
            jsr         kind_of
            cmp         #PK_NUMBER
            beq         @try
            cmp         #PK_SNUM
            beq         @try
            cmp         #PK_ATOM
            beq         @lb954
            jmp         th_close
@lb954:
            lda         et
            jsr         cell_get
            jsr         blob_data
            lda         (hp)
            cmp         #'_'
            beq         @lb962
            jmp         th_close
@lb962:
@try:
            MOVW        et, ex
            stz         eu
            stz         eu + 1
            lda         #PK_QCONS
            jsr         make2
            bcc         @lb953
            jmp         th_nomem
@lb953:
            PUSHV       ex
            MOVW        cf, hv
            FARN        4, h_fromlist
            bcc         @lb952
            jmp         th_nomem
@lb952:
            lda         ex
            ldx         ex + 1
            jsr         kind_of
            cmp         #PK_ERROR
            bne         @lb951
            jmp         th_fail
@lb951:
            POPV        ex
            bra         th_close

; A hash's end: its entries (ex) put in one
th_hashend:
            MOVW        cf, ex
            FARN        4, h_fromlist
            bcc         @lb950
            jmp         th_nomem
@lb950:
            MOVW        ex, hv
; A level's end: ex, its value
th_close:
            jsr         pop
            sta         th_kind
            stx         th_i
            POPV        th_last
            POPV        th_out
            POPV        th_cur
            dec         th_deep
            jmp         th_got

; ex at the end of the level's values.  OUT: C = 1 if there's no room
th_append:
            MOVW        et, ex
            stz         eu
            stz         eu + 1
            lda         #PK_QCONS
            jsr         make2
            bcs         @rts
            lda         hv
            ldx         hv + 1
            ldy         th_out + 1
            bne         :+
            sta         th_out
            stx         th_out + 1
            bra         @last
:
            pha                                             ; (The last's rest: it)
            MOVW        hv, th_last
            pla
            ldy         #1
            jsr         cell_set
            lda         ht
            ldx         ht + 1
@last:
            sta         th_last
            stx         th_last + 1
            clc
@rts:
            rts

; ex, what the text says: with a scope given, across the wall
th_done:
            jsr         th_undo
            lda         th_scoped
            beq         th_ok
            MOVW        w_to, cs_cur
            stz         w_code
            stz         w_deep
            FARN        8, w_walk
            bra         th_exit

; Ctrl-C (or a limit)
th_intr:
            jsr         wr_intr
            bcs         th_nomem
; ex, an error: thaw's value
th_fail:
            jsr         th_undo
th_ok:
            clc
; Back, C as it is, the registers' values let go
th_exit:
            php
            jsr         wr_clear
            plp
            rts
th_nomem:
            jsr         th_undo
            sec
            bra         th_exit

; What's to do dropped; the scope's the caller's again (w_from the one the text was read in)
th_undo:
            jsr         pop
            cmp         #<FZ_END
            bne         th_undo
            cpx         #>FZ_END
            bne         th_undo
            POPV        w_from
            POPV        cs_cur
            rts

; ex = the error "'thaw'", the zero-terminated text at .A, .X and what .Y says (WE_PLAIN ...), what's to do dropped (th_plainu:
; the text alone; th_plain: there's nothing to do yet)
th_plainu:
            ldy         #WE_PLAIN
th_msg:
            pha
            phx
            phy
            jsr         th_undo
            ply
            plx
            pla
            bra         th_msg1
th_plain:
            ldy         #WE_PLAIN
th_msg1:
            pha
            lda         #<s_thaw
            sta         hq
            lda         #>s_thaw
            sta         hq + 1
            pla
            jsr         wr_msg
            jmp         th_exit

.segment "RODATA9"
TH_FCHAR        = 0             ; (The forms' codes: th_formtab's, twice)
TH_FHASH        = 2
TH_FFN          = 4
TH_FRUN         = 6             ; (A run: runs.inc)
TH_FAT          = 8
TH_FSELF        = 10
TH_FCODE        = 12
TH_FIN          = 14
TH_FTHE         = 16
TH_FBOUND       = 18
TH_FFUN         = 20
TH_FERROR       = 22
TH_FREST        = 24
TH_FENV         = 26
th_forms:   .byte       4, "char", TH_FCHAR
            .byte       4, "hash", TH_FHASH
            .byte       2, "fn", TH_FFN
            .byte       3, "run", TH_FRUN
            .byte       0
th_rforms:  .byte       3, "the", TH_FTHE                   ; (In a run)
            .byte       2, "in", TH_FIN
            .byte       4, "code", TH_FCODE
            .byte       2, "at", TH_FAT
            .byte       4, "self", TH_FSELF
            .byte       3, "fun", TH_FFUN
            .byte       5, "bound", TH_FBOUND
            .byte       4, "char", TH_FCHAR
            .byte       5, "error", TH_FERROR
            .byte       4, "rest", TH_FREST
            .byte       0
th_tforms:  .byte       3, "env", TH_FENV                   ; (Its things)
            .byte       4, "hash", TH_FHASH
            .byte       0
.assert     * - th_forms < 256, error, "freeze.inc: th_forms is a page's most"
th_formtab: .addr       th_char, th_hash, th_fn, th_arun, th_at, th_self, th_acode, th_in, th_the, th_bound, th_fun, th_error, th_arest
; Each kind of level (TH_LIST to TH_FN; TH_THINGS to TH_BOUND): an item of it, its value; the level's end
th_items:   .addr       th_value, th_value, th_entry, th_var
            .addr       th_thing, th_evar, th_step, th_step, th_aword, th_citem, th_norun, th_norun, th_value
th_gots:    .addr       th_more, th_entrygot, th_more, th_bind
            .addr       th_thinggot, th_bind, th_stepgot, th_stepgot, th_wordgot, th_cgot, th_ingot, th_fungot, th_more
th_ends:    .addr       th_close, th_entryend, th_hashend, th_close
            .addr       th_thingsend, th_close, th_runend, th_stepsend, th_stepend, th_close, th_norun, th_norun, th_boundend
th_keys:    .byte       PK_ATOM, PK_STRING, PK_FIXNUM, PK_NUMBER, PK_SNUM
THK_KINDS       = * - th_keys
s_thaw:     .byte       "'thaw'", 0
s_thcolon:  .byte       ": ", 0
s_thmiss:   .byte       ": missing ", 0
s_thstring: .byte       " expects a string", 0
s_thscope:  .byte       " expects a scope (new-scope's) after the text", 0
s_thone:    .byte       " expects one value's text", 0
s_thnoscope: .byte      ": there's code in it, and no scope to put it in: ", 0
s_thcode:   .byte       ": there's code in it that isn't a function: ", 0
s_thfn:     .byte       ": a function is (fn {names} {code} {name value} ...)", 0
s_thentry:  .byte       ": a hash's entries are {key value}", 0
s_thkey:    .byte       ": it can't be a hash's key: ", 0
