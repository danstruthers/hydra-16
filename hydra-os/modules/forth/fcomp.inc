; ****************************************************************************
; fcomp.inc - forth's compiler: headers, definitions, control flow and the defining words (included by forth.s).
;   A definition is 65C02 code: `jsr xt` for each word (or an F_INLINE word's code itself), a literal as
; `dex; lda #lo; sta dlo,x; lda #hi; sta dhi,x`, IF and UNTIL as `inx; lda dlo-1,x; ora dhi-1,x; bne +3; jmp target`,
; ELSE, AGAIN and REPEAT as `jmp`, ; as `rts`.  The innermost DO's index and limit are loop_i and loop_lim, an outer
; loop's kept on the return stack; LOOP is loop_tpl's code (the index on one, and a branch past the jmp at the limit),
; then `jmp body` and `jsr unloop` after it, where LEAVE goes.  The control-flow stack is the data stack.
;   Code banks: a colon definition's code (:NONAME's too) is in one of the task's RAM banks (BANKS_ALLOC'd, 8K each,
; CB_MAX of them at most), and the dictionary has its header and a stub, its xt: `jsr far_enter`, the bank, the
; code's address.  far_enter selects the bank at $8000, and the bank before is selected again as the code returns; a
; word calling one in the same bank calls its code.  While a definition is compiled HERE is the code's (cmode
; CM_CODE, the dictionary's in dhere), written with its bank selected meanwhile (ccomma_a, code_put: an immediate
; word in another bank may be running).  Its strings that outlive the call (S" C" ABORT") are in the dictionary, and
; DOES> leaves a stub there for its children (far_does).  No bank to be had, or `false code-banks` (the Hydra
; library's): the code in the dictionary, as before.

; ---- Laying code down

; jsr .A/.Y (code in a code bank: to a stub of a word in the same bank, its code)
comp_jsr:
            bit         cmode
            bpl         @jsr
            cpy         #>DICT_END                          ; (A stub is in the dictionary)
            bcs         @jsr
            sta         fe_ptr
            sty         fe_ptr + 1
            phy
            ldy         #3
            lda         (fe_ptr),y
            cmp         cbank
            bne         @not
            dey
            lda         (fe_ptr),y
            cmp         #>far_enter
            bne         @not
            dey
            lda         (fe_ptr),y
            cmp         #<far_enter
            bne         @not
            lda         (fe_ptr)
            cmp         #JSR_OP
            bne         @not
            ply
            ldy         #4
            lda         (fe_ptr),y
            pha
            iny
            lda         (fe_ptr),y
            tay
            pla
            bra         @jsr
@not:
            ply
            lda         fe_ptr
@jsr:
            pha
            lda         #JSR_OP
            jsr         ccomma_a
            pla
            jmp         comma_ay

; jmp .A/.Y
comp_jmp:
            pha
            lda         #JMP_OP
            jsr         ccomma_a
            pla
            jmp         comma_ay

; A literal: .A/.Y pushed (lit_tpl), the peephole's (PK_LIT) for the word after it
comp_lit:
            sta         pp_val
            sty         pp_val + 1
            lda         #2                                  ; (The native library told)
            jsr         nat_call
            jsr         pp_mark
            LDR         w3, lit_tpl
            stz         tmp2
            jsr         tpl_emit
            lda         #PK_LIT
; The peephole (opt_word's): what was compiled from pp_start to HERE is .A (pp_kind), to be joined with what comes
; next, while HERE is still just past it (pp_at; not optimizing: nothing)
pp_set:
            sta         pp_kind
            lda         opt_off
            bne         pp_none
            lda         here
            sta         pp_at
            lda         here + 1
            sta         pp_at + 1
            rts

; HERE back to where the peephole's thing begins, and it forgotten
pp_rewind:
            lda         pp_start
            sta         here
            lda         pp_start + 1
            sta         here + 1
; Nothing to join (HERE taken as a place to branch to: BEGIN, THEN, a LOOP's LEAVEs, HERE; a definition begun)
pp_none:
            stz         pp_at + 1
            rts

; pp_start = HERE.  Keeps .A, .Y
pp_mark:
            pha
            lda         here
            sta         pp_start
            lda         here + 1
            sta         pp_start + 1
            pla
            rts

; Z = 1: the peephole has something (pp_kind), HERE just past it
pp_here:
            lda         pp_at
            cmp         here
            bne         :+
            lda         pp_at + 1
            cmp         here + 1
:
            rts

; The template at w3 compiled: its length (bits 0-4), then its bytes; $FC-$FF among them are the literal's (pp_val:
; its low byte and high, then its + 1's).  tmp2 bit 6: its branch, at its end, the other way (bit 5 of its opcode,
; the next-to-last byte).  Keeps .X
tpl_emit:
            lda         (w3)
            and         #$1F
            sta         tmp3
            dec
            sta         tmp3 + 1
            ldy         #0
@byte:
            iny
            lda         (w3),y
            cmp         #$FC
            bcc         :+
            phy
            tay
            lda         pp_val - $FC,y
            ply
:
            bit         tmp2
            bvc         :+
            cpy         tmp3 + 1
            bne         :+
            eor         #$20
:
            jsr         ccomma_a
            cpy         tmp3
            bne         @byte
            rts

; A literal's code (its bytes $FC, $FD: comp_lit's), then rts: a constant's (opt_word's lit_code: the template's
; bytes)
lit_tpl:    .byte       LIT_LEN, OP_DEX, OP_LDA_IMM, $FC, OP_STA_ZPX, dlo, OP_LDA_IMM, $FD, OP_STA_ZPX, dhi
LIT_LEN     = * - lit_tpl - 1
            .byte       RTS_OP
lit_code    = lit_tpl + 1

; The top's test, then jmp: the jmp's address pushed (an orig, or for a dest: resolve it).  A test just compiled (a
; comparison, 0=, a literal's AND: the peephole's) joined with it: the two as one test and branch (cmp_tpl's)
comp_test:
            jsr         pp_test
            bcc         :+
            lda         #CT_NZ                              ; (inx; lda dlo-1,x; ora dhi-1,x; bne +3)
:
            jsr         cmp_emit
; jmp, its address to come: pushes the address's place (an orig)
comp_fwd:
            lda         #JMP_OP
            jsr         ccomma_a
            jsr         here_
            lda         #0
            tay
            jmp         comma_ay

; Resolve an orig (on top): its jmp to HERE (a place branched to: nothing to join, pp_none)
resolve:
            stz         pp_at + 1
            lda         dlo,x
            sta         w
            lda         dhi,x
            sta         w + 1
            inx
            lda         here
            ldy         here + 1
; .A/.Y to the cell at w, code being compiled (an orig's, a LEAVE's): in a code bank, its bank selected meanwhile (as
; ccomma_a).  Keeps .X, .Y
code_put:
            phx
            ldx         RAM_BANK
            bit         cmode
            bpl         :+
            pha
            lda         cbank
            sta         RAM_BANK
            pla
:
            sta         (w)
            phy
            tya
            ldy         #1
            sta         (w),y
            ply
            stx         RAM_BANK
            plx
            rts

; .A/.Y = the cell at w, code being compiled (as code_put).  Keeps .X
code_get:
            phx
            ldx         RAM_BANK
            bit         cmode
            bpl         :+
            lda         cbank
            sta         RAM_BANK
:
            ldy         #1
            lda         (w),y
            tay
            lda         (w)
            stx         RAM_BANK
            plx
            rts

; The locals library's routine (loc_vec: locals.fl's), .A the call: 0, the name ( c-addr u ) being compiled (a
; local's: its code compiled, the name dropped, C = 0); 1, a definition's end (; DOES>: the locals' frame let go,
; the locals forgotten); 2, EXIT (the frame let go); 3, TO's name ( c-addr u ) (as 0, the local set); 4,
; ENVIRONMENT?'s ( c-addr u ) (#LOCALS: ( n true ), C = 0).  Nothing done (or none): C = 1
loc_call:
            sec
            ldy         loc_vec + 1
            beq         :+
            jmp         (loc_vec)
:
            rts

; The numbers library's routine (num_vec: numbers.fl's), .A the call: 0, the word throw_name names, which Forth
; doesn't know: a number of the library's, pushed on its number stack or compiled (C = 0); 1, ( c-addr u -- n 1 |
; d 2 | 0 ), the interpreter's number in its base (num_custom's); 2, ( n -- c-addr u ), n as text in it; 3, ( u --
; c-addr u ); 4, ( d -- c-addr u ); 5, as 0, but only whether it is one (C = 0), nothing pushed.  Nothing done (or
; none: a base that's a radix again): C = 1, the stack as it was
num_call:
            sec
            ldy         num_vec + 1
            beq         :+
            jmp         (num_vec)
:
            rts

; No numbers library: its vectors 0
num_none:
            stz         num_vec
            stz         num_vec + 1
            stz         num_custom
            stz         num_dov
            stz         num_dov + 1
            rts

; The word whose header is at w, compiled: its code copied (F_INLINE, a length), or a jsr to it; EXIT's, the
; locals' frame let go first
comp_hdr:
            jsr         hdr_xt
            lda         w2
            cmp         #<exit
            bne         @hdr
            lda         w2 + 1
            cmp         #>exit
            bne         @hdr
            lda         w + 1
            pha
            lda         w
            pha
            lda         #2
            jsr         loc_call
            pla
            sta         w
            pla
            sta         w + 1
            jsr         hdr_xt
@hdr:
            lda         opt_off                             ; (A better way, if there is one: nat_word's)
            bne         :+
            jsr         nat_word
            bcs         :+
            rts
:
            bit         cnt                                 ; (hdr_xt: cnt its flags)
            bvs         @call                               ; (F_HIDDEN: as called)
            lda         cnt
            and         #F_INLINE
            beq         @call
            lda         tmp                                 ; (0: called, a compile-only word's)
            bne         copy_w2
@call:
            lda         w2
            ldy         w2 + 1
            jmp         comp_jsr

; tmp bytes of code at w2 compiled (an inline word's, but its rts)
copy_w2:
            ldy         #0
:
            cpy         tmp
            beq         @done
            lda         (w2),y
            jsr         ccomma_a
            iny
            bra         :-
@done:
            rts

; ---- The optimizer: a word compiled a better way than its call (or its code copied), as opt_word finds one

; The word whose xt is w2 compiled the native library's way (nat_call's 0: C = 0), or else opt_word's
nat_word:
            lda         #0
            jsr         nat_call
            bcs         opt_word
            rts

; The native library's routine (nat_vec: native.fl's), .A the call: 0, the word whose xt is w2, compiled (C = 0);
; 1, the test the peephole has (CT_LIB, tmp2 the kind: CT_INV), compiled with a branch past the jmp after it when
; it's true; 2, a literal (pp_val) about to be compiled at HERE.  None (or not its): C = 1
nat_call:
            sec
            ldy         nat_vec + 1
            beq         :+
            jmp         (nat_vec)
:
            rts

; The word whose xt is w2 compiled a better way, if there is one: C = 0; or C = 1, nothing done.  A word made by
; CREATE (a VARIABLE's too) is the literal of its body's address; a constant (a word whose code is a literal, then
; rts) its literal; a VALUE its cell fetched
opt_word:
            lda         (w2)
            cmp         #JSR_OP
            bne         @const
            ldy         #1                                  ; (The jsr's address: tmp2)
            lda         (w2),y
            sta         tmp2
            iny
            lda         (w2),y
            sta         tmp2 + 1
            clc                                             ; (The body's address: .A/.Y)
            lda         w2
            adc         #3
            pha
            lda         w2 + 1
            adc         #0
            tay
            lda         tmp2
            cmp         #<dovar
            bne         @value
            lda         tmp2 + 1
            cmp         #>dovar
            bne         @value
            pla
            bra         @lit
@value:
            lda         tmp2
            cmp         #<dovalue
            bne         @no_pla
            lda         tmp2 + 1
            cmp         #>dovalue
            bne         @no_pla
            pla
            jsr         comp_lit                            ; (Its body's address, joined with @)
            lda         #<fetch
            sta         w2
            lda         #>fetch
            sta         w2 + 1
            jmp         @join
@const:
            ldy         #LIT_LEN                            ; A literal, then rts?
:
            cpy         #2
            beq         :+
            cpy         #6
            beq         :+
            lda         (w2),y
            cmp         lit_code,y
            bne         @no
:
            dey
            bpl         :--
            ldy         #6
            lda         (w2),y
            tay
            phy
            ldy         #2
            lda         (w2),y
            ply
@lit:
            jsr         comp_lit
            clc
            rts
@no_pla:
            pla
@no:                                                        ; A test (cmp_xts': the Core Extension library's known
            stz         tmp2 + 1                            ;   by the jmp at its xt, tmp2)?  Called, and the
            lda         (w2)                                ;   peephole's for an IF after it
            cmp         #JMP_OP
            bne         :+
            ldy         #1
            lda         (w2),y
            sta         tmp2
            iny
            lda         (w2),y
            sta         tmp2 + 1
:
            ldy         #0
@test:
            lda         cmp_xts,y
            cmp         w2
            bne         :+
            lda         cmp_xts + 1,y
            cmp         w2 + 1
            beq         @is
:
            cpy         #CMP_EXT
            bcc         :+
            lda         cmp_xts,y
            cmp         tmp2
            bne         :+
            lda         cmp_xts + 1,y
            cmp         tmp2 + 1
            beq         @is
:
            iny
            iny
            cpy         #CMP_N * 2
            bne         @test
            bra         @join
@is:
            tya
            lsr
            tay
            lda         cmp_kinds,y
            sta         tmp2
            jsr         pp_here
            bne         @mark
            lda         tmp2
            ldy         pp_kind
            bmi         @after_lit
            and         #CT_MASK                            ; A test before it (0= or 0<> after it): the same test,
            bne         @mark                               ;   the other way for 0=
            tya
            eor         tmp2
            bra         @kind
@after_lit:
            and         #CT_MASK                            ; A literal before a comparison of two: the two as one,
            cmp         #CT_EQ                              ;   the comparison with the literal
            bcc         @mark
            lda         tmp2
            adc         #CT_LEQ - CT_EQ - 1                 ; (C = 1)
            bra         @kind
@mark:
            jsr         pp_mark
            lda         tmp2
@kind:
            pha
            lda         w2
            ldy         w2 + 1
            jsr         comp_jsr
            pla
            jsr         pp_set
            clc
            rts
@join:                                                      ; A literal just compiled, and a word of lit_tab's: the
            jsr         pp_here                             ;   two as one, its template's code
            bne         @none
            lda         pp_kind
            cmp         #PK_LIT
            bne         @none
            clc                                             ; (The literal + 1, for a cell's high byte)
            lda         pp_val
            adc         #1
            sta         pp_val + 2
            lda         pp_val + 1
            adc         #0
            sta         pp_val + 3
            LDR         w3, lit_tab
@entry:
            ldy         #1
            lda         (w3)
            ora         (w3),y
            beq         @none
            lda         (w3)
            cmp         w2
            bne         @next
            lda         (w3),y
            cmp         w2 + 1
            bne         @next
            iny
            lda         (w3),y                              ; (LT_HI0: only a literal whose high byte is 0)
            bpl         @take
            lda         pp_val + 1
            beq         @take
@next:
            ldy         #2
            lda         (w3),y
            and         #$1F
            sec
            adc         #2
            adc         w3
            sta         w3
            bcc         @entry
            inc         w3 + 1
            bra         @entry
@take:
            inc         w3
            bne         :+
            inc         w3 + 1
:
            inc         w3
            bne         :+
            inc         w3 + 1
:
            jsr         pp_rewind
            stz         tmp2
            jsr         tpl_emit
            lda         w2                                  ; (A literal's AND: a test, for an IF after it)
            cmp         #<and_
            bne         @done
            lda         w2 + 1
            cmp         #>and_
            bne         @done
            lda         #CT_LAND
            ldy         pp_val + 1
            bne         :+
            lda         #CT_LAND0
:
            jsr         pp_set
@done:
            clc
            rts
@none:
            sec
            rts

; C = 0: what was just compiled is a test (pp_kind, cmp_tpl's), and HERE is back at its start, .A the test; or C = 1
pp_test:
            jsr         pp_here
            bne         @no
            lda         pp_kind
            bmi         @no
            pha
            jsr         pp_rewind
            pla
            clc
            rts
@no:
            sec
            rts

; The test .A (cmp_tpl's: CT_*, and CT_INV) compiled, a branch past the jmp after it if it's true
cmp_emit:
            sta         tmp2
            and         #CT_MASK
            cmp         #CT_LIB                             ; (The native library's: its code)
            bne         :+
            lda         #1
            jmp         nat_call
:
            sta         tmp3
            LDR         w3, cmp_tpl
:
            lda         tmp3
            beq         :+
            dec         tmp3
            lda         (w3)
            sec
            adc         w3
            sta         w3
            bcc         :-
            inc         w3 + 1
            bra         :-
:
            jmp         tpl_emit

; The tests (opt_word's): the words compiled as calls (cmp_xts: the core's, then from CMP_EXT the Core Extension
; library's, known by the jmp at their xt), each one's test (cmp_kinds); and the tests, each one's code, a branch on
; its end past the jmp after it when it's true (cmp_tpl, tpl_emit's: CT_INV that branch the other way, 0= after it)
cmp_xts:    .word       zequal, zless, equal, less, greater, uless
CMP_EXT     = * - cmp_xts
            .word       znotequal, notequal, ugreater
CMP_N       = (* - cmp_xts) / 2
cmp_kinds:  .byte       CT_NZ | CT_INV, CT_ZLT, CT_EQ, CT_LT, CT_GT, CT_ULT, CT_NZ, CT_EQ | CT_INV, CT_UGT
cmp_tpl:    .byte       7, OP_INX, OP_LDA_ZPX, dlo - 1, OP_ORA_ZPX, dhi - 1, OP_BNE, 3
            .byte       5, OP_INX, OP_LDA_ZPX, dhi - 1, OP_BMI, 3
            .byte       14, OP_INX, OP_INX, OP_LDA_ZPX, dlo - 2, OP_CMP_ZPX, dlo - 1, OP_BNE, 4
            .byte       OP_LDA_ZPX, dhi - 2, OP_CMP_ZPX, dhi - 1, OP_BEQ, 3
            .byte       16, OP_INX, OP_INX, OP_LDA_ZPX, dlo - 1, OP_CMP_ZPX, dlo - 2, OP_LDA_ZPX, dhi - 1
            .byte       OP_SBC_ZPX, dhi - 2, OP_BVC, 2, OP_EOR_IMM, $80, OP_BMI, 3
            .byte       16, OP_INX, OP_INX, OP_LDA_ZPX, dlo - 2, OP_CMP_ZPX, dlo - 1, OP_LDA_ZPX, dhi - 2
            .byte       OP_SBC_ZPX, dhi - 1, OP_BVC, 2, OP_EOR_IMM, $80, OP_BMI, 3
            .byte       12, OP_INX, OP_INX, OP_LDA_ZPX, dlo - 1, OP_CMP_ZPX, dlo - 2, OP_LDA_ZPX, dhi - 1
            .byte       OP_SBC_ZPX, dhi - 2, OP_BCC, 3
            .byte       12, OP_INX, OP_INX, OP_LDA_ZPX, dlo - 2, OP_CMP_ZPX, dlo - 1, OP_LDA_ZPX, dhi - 2
            .byte       OP_SBC_ZPX, dhi - 1, OP_BCC, 3
            .byte       13, OP_INX, OP_LDA_ZPX, dlo - 1, OP_CMP_IMM, $FC, OP_BNE, 4
            .byte       OP_LDA_ZPX, dhi - 1, OP_CMP_IMM, $FD, OP_BEQ, 3
            .byte       15, OP_INX, OP_LDA_ZPX, dlo - 1, OP_CMP_IMM, $FC, OP_LDA_ZPX, dhi - 1, OP_SBC_IMM, $FD
            .byte       OP_BVC, 2, OP_EOR_IMM, $80, OP_BMI, 3
            .byte       15, OP_INX, OP_LDA_IMM, $FC, OP_CMP_ZPX, dlo - 1, OP_LDA_IMM, $FD, OP_SBC_ZPX, dhi - 1
            .byte       OP_BVC, 2, OP_EOR_IMM, $80, OP_BMI, 3
            .byte       11, OP_INX, OP_LDA_ZPX, dlo - 1, OP_CMP_IMM, $FC, OP_LDA_ZPX, dhi - 1, OP_SBC_IMM, $FD
            .byte       OP_BCC, 3
            .byte       11, OP_INX, OP_LDA_IMM, $FC, OP_CMP_ZPX, dlo - 1, OP_LDA_IMM, $FD, OP_SBC_ZPX, dhi - 1
            .byte       OP_BCC, 3
            .byte       13, OP_INX, OP_LDA_ZPX, dlo - 1, OP_AND_IMM, $FC, OP_BNE, 4
            .byte       OP_LDA_ZPX, dhi - 1, OP_AND_IMM, $FD, OP_BNE, 3
            .byte       7, OP_INX, OP_LDA_ZPX, dlo - 1, OP_AND_IMM, $FC, OP_BNE, 3

; The words joined with a literal before them (opt_word's), each one's code with the literal in it: its xt, the
; length of its code (LT_HI0: only a literal whose high byte is 0), then the code (tpl_emit's: $FC-$FF the literal's
; low byte and high, then its + 1's).  A literal is an address for @ c@ ! c! +!, a number for + - and or xor
LT_HI0      = $80
lit_tab:    .word       fetch                               ; dex; lda a; sta dlo,x; lda a+1; sta dhi,x
            .byte       11, OP_DEX, OP_LDA_ABS, $FC, $FD, OP_STA_ZPX, dlo, OP_LDA_ABS, $FE, $FF, OP_STA_ZPX, dhi
            .word       cfetch                              ; dex; lda a; sta dlo,x; stz dhi,x
            .byte       8, OP_DEX, OP_LDA_ABS, $FC, $FD, OP_STA_ZPX, dlo, OP_STZ_ZPX, dhi
            .word       store                               ; lda dlo,x; sta a; lda dhi,x; sta a+1; inx
            .byte       11, OP_LDA_ZPX, dlo, OP_STA_ABS, $FC, $FD, OP_LDA_ZPX, dhi, OP_STA_ABS, $FE, $FF, OP_INX
            .word       cstore                              ; lda dlo,x; sta a; inx
            .byte       6, OP_LDA_ZPX, dlo, OP_STA_ABS, $FC, $FD, OP_INX
            .word       plusstore                           ; clc; lda dlo,x; adc a; sta a; lda dhi,x; adc a+1; sta a+1; inx
            .byte       18, OP_CLC, OP_LDA_ZPX, dlo, OP_ADC_ABS, $FC, $FD, OP_STA_ABS, $FC, $FD
            .byte       OP_LDA_ZPX, dhi, OP_ADC_ABS, $FE, $FF, OP_STA_ABS, $FE, $FF, OP_INX
            .word       plus                                ; clc; lda dlo,x; adc #n; sta dlo,x; bcc +2; inc dhi,x
            .byte       11 | LT_HI0, OP_CLC, OP_LDA_ZPX, dlo, OP_ADC_IMM, $FC, OP_STA_ZPX, dlo, OP_BCC, 2, OP_INC_ZPX, dhi
            .word       plus                                ; clc; lda dlo,x; adc #lo; sta dlo,x; lda dhi,x; adc #hi; sta dhi,x
            .byte       13, OP_CLC, OP_LDA_ZPX, dlo, OP_ADC_IMM, $FC, OP_STA_ZPX, dlo
            .byte       OP_LDA_ZPX, dhi, OP_ADC_IMM, $FD, OP_STA_ZPX, dhi
            .word       minus                               ; sec; lda dlo,x; sbc #n; sta dlo,x; bcs +2; dec dhi,x
            .byte       11 | LT_HI0, OP_SEC, OP_LDA_ZPX, dlo, OP_SBC_IMM, $FC, OP_STA_ZPX, dlo, OP_BCS, 2, OP_DEC_ZPX, dhi
            .word       minus
            .byte       13, OP_SEC, OP_LDA_ZPX, dlo, OP_SBC_IMM, $FC, OP_STA_ZPX, dlo
            .byte       OP_LDA_ZPX, dhi, OP_SBC_IMM, $FD, OP_STA_ZPX, dhi
            .word       and_                                ; lda dlo,x; and #n; sta dlo,x; stz dhi,x
            .byte       8 | LT_HI0, OP_LDA_ZPX, dlo, OP_AND_IMM, $FC, OP_STA_ZPX, dlo, OP_STZ_ZPX, dhi
            .word       and_
            .byte       12, OP_LDA_ZPX, dlo, OP_AND_IMM, $FC, OP_STA_ZPX, dlo, OP_LDA_ZPX, dhi, OP_AND_IMM, $FD, OP_STA_ZPX, dhi
            .word       or_
            .byte       12, OP_LDA_ZPX, dlo, OP_ORA_IMM, $FC, OP_STA_ZPX, dlo, OP_LDA_ZPX, dhi, OP_ORA_IMM, $FD, OP_STA_ZPX, dhi
            .word       xor_
            .byte       12, OP_LDA_ZPX, dlo, OP_EOR_IMM, $FC, OP_STA_ZPX, dlo, OP_LDA_ZPX, dhi, OP_EOR_IMM, $FD, OP_STA_ZPX, dhi
            .word       0

; The header at w: w2 its xt, cnt its flags and length, tmp its code's length (F_INLINE), .Y the xt's offset in
; the header (F_INLINE: its byte before it), w kept
hdr_xt:
            ldy         #2
            lda         (w),y
            sta         cnt
            and         #LEN_MASK
            clc
            adc         #3
            tay
            lda         cnt
            and         #F_INLINE
            beq         :+
            lda         (w),y                               ; (Its code's length, without F_COMPILE)
            and         #CODE_MASK
            sta         tmp
            iny
:
            tya
            clc
            adc         w
            sta         w2
            lda         w + 1
            adc         #0
            sta         w2 + 1
            rts

; ---- Headers and definitions

; A header for the next name in the input, linked into the compilation word list (hidden with .A = F_HIDDEN), and
; FORTH's index (idx_add): lasthdr, lastxt.  An empty name: THROW -16
make_hdr:
            sta         tmp3
            jsr         parse_name
            lda         dlo,x
            ora         dhi,x
            bne         :+
            lda         #<-16
            jmp         throw_a
:
            lda         dlo,x                               ; (31 chars at most)
            ldy         dhi,x
            bne         :+
            cmp         #LEN_MASK + 1
            bcc         :++
:
            lda         #LEN_MASK
            sta         dlo,x
:
            lda         here                                ; Its header
            sta         lasthdr
            lda         here + 1
            sta         lasthdr + 1
            jsr         current_w3                          ; (Its link: the word list's last)
            ldy         #1
            lda         (w3),y
            tay
            lda         (w3)
            jsr         comma_ay
            lda         dlo,x
            ora         tmp3
            jsr         ccomma_a
            lda         dlo + 1,x
            sta         w
            lda         dhi + 1,x
            sta         w + 1
            lda         dlo,x
            sta         cnt
            ldy         #0
:
            cpy         cnt
            beq         :+
            lda         (w),y
            jsr         ccomma_a
            iny
            bra         :-
:
            inx
            inx
            jsr         current_w3                          ; In the list
            lda         lasthdr
            sta         (w3)
            ldy         #1
            lda         lasthdr + 1
            sta         (w3),y
            lda         here
            sta         lastxt
            lda         here + 1
            sta         lastxt + 1
            jmp         idx_add

; w3 = the compilation word list
current_w3:
            lda         current
            sta         w3
            lda         current + 1
            sta         w3 + 1
            rts

; lasthdr shown (F_HIDDEN off)
reveal:
            lda         lasthdr
            ora         lasthdr + 1
            beq         @done
            lda         lasthdr
            sta         w
            lda         lasthdr + 1
            sta         w + 1
            ldy         #2
            lda         (w),y
            and         #<~F_HIDDEN
            sta         (w),y
@done:
            rts

; A definition's code (:'s, :NONAME's: lastxt HERE) to the code bank: its xt a stub at HERE (jsr far_enter, the
; bank, the code's address), then HERE the bank's (CM_CODE) till code_end.  A bank more when this one has less than
; CB_ROOM left; none to be had (or CB_MAX taken, or code-banks off): the code at HERE, as ever.  Keeps .X
code_begin:
            stz         pp_at + 1                           ; (Nothing to join yet)
            lda         cb_off
            bne         @done
            lda         chere + 1                           ; (0: no bank yet)
            beq         @more
            cmp         #>(BANK_WINDOW + BANK_SIZE - CB_ROOM)
            bcc         @stub
@more:
            lda         cbanks
            cmp         #CB_MAX
            bcs         @done
            lda         #1
            stx         xsave
            jsr         BANKS_ALLOC
            ldx         xsave
            bcs         @done
            ldy         cbanks
            sta         cbank_tab,y
            inc         cbanks
            sta         cbank
            stz         chere
            lda         #>BANK_WINDOW
            sta         chere + 1
@stub:
            lda         #<far_enter
            ldy         #>far_enter
            jsr         comp_jsr
            lda         cbank
            jsr         ccomma_a
            lda         chere
            ldy         chere + 1
            jsr         comma_ay
            lda         here
            sta         dhere
            lda         here + 1
            sta         dhere + 1
            lda         chere
            sta         here
            lda         chere + 1
            sta         here + 1
            lda         #CM_CODE | CM_DEF
            sta         cmode
@done:
            rts

; The definition's end (;'s), or its abandoning (a THROW past it to a CATCH from before it, QUIT): HERE the
; dictionary's again, the code's noted.  Keeps .X, .Y
code_end:
            bit         cmode
            bpl         @done
            lda         here
            sta         chere
            lda         here + 1
            sta         chere + 1
            lda         dhere
            sta         here
            lda         dhere + 1
            sta         here + 1
@done:
            stz         cmode
            rts

; HERE the dictionary's while it's the code's, or back (DOES>'s stub, comp_str's strings: CM_DEF)
here_swap:
            lda         here
            ldy         dhere
            sta         dhere
            sty         here
            lda         here + 1
            ldy         dhere + 1
            sta         dhere + 1
            sty         here + 1
            lda         cmode
            eor         #CM_CODE
            sta         cmode
            rts

            HEADER      ":", 0
colon:
            lda         #F_HIDDEN
            jsr         make_hdr
            jsr         code_begin
            jmp         rbracket

            HEADERC     ";", F_IMMEDIATE
semicolon:
            lda         #1                                  ; (Its locals' frame let go)
            jsr         loc_call
            lda         #RTS_OP
            jsr         ccomma_a
            jsr         code_end
            jsr         reveal
            jmp         lbracket

            HEADER      "immediate", 0
immediate:
            lda         lasthdr
            sta         w
            lda         lasthdr + 1
            sta         w + 1
            ldy         #2
            lda         (w),y
            ora         #F_IMMEDIATE
            sta         (w),y
            rts

            HEADERC     "recurse", F_IMMEDIATE
recurse:
            lda         lastxt
            ldy         lastxt + 1
            jmp         comp_jsr

            HEADER      "[", F_IMMEDIATE
lbracket:
            stz         state
            stz         state + 1
            rts

            HEADER      "]", 0
rbracket:
            lda         #$FF
            sta         state
            sta         state + 1
            rts

            HEADERC     "literal", F_IMMEDIATE
literal:
            lda         dlo,x
            ldy         dhi,x
            inx
            jmp         comp_lit

; COMPILE,'s (the Core Extension library's header)
compilecomma:                                               ; ( xt -- ): its header's way, if it has one
            jsr         hdr_of_xt
            bcs         :+
            inx
            jmp         comp_hdr
:
            lda         dlo,x
            ldy         dhi,x
            inx
            jmp         comp_jsr

; The header in FORTH whose xt is the top: C = 0, w it; or C = 1 (a :NONAME's, another word list's)
hdr_of_xt:
            lda         forth_wl
            sta         w
            lda         forth_wl + 1
            sta         w + 1
@hdr:
            lda         w
            ora         w + 1
            beq         @none
            jsr         hdr_xt
            lda         w2
            cmp         dlo,x
            bne         @next
            lda         w2 + 1
            cmp         dhi,x
            bne         @next
            clc
            rts
@next:
            ldy         #1
            lda         (w),y
            pha
            lda         (w)
            sta         w
            pla
            sta         w + 1
            bra         @hdr
@none:
            sec
            rts

; The next name's header: w (not found: THROW -13)
name_hdr:
            jsr         parse_name
            jsr         find_name
            bcc         :+
            jmp         throw_undef
:
            inx
            inx
            rts

            HEADER      "'", 0
tick:                                                       ; ( "name" -- xt )
            jsr         name_hdr
            jsr         hdr_xt
            lda         w2
            ldy         w2 + 1
            PUSHAY
            rts

            HEADERC     "[']", F_IMMEDIATE
brackettick:
            jsr         tick
            jmp         literal

            HEADERC     "[char]", F_IMMEDIATE
bracketchar:
            jsr         char
            jmp         literal

            HEADERC     "postpone", F_IMMEDIATE
postpone:                                                   ; Immediate: compiled; else, code that compiles it
            jsr         name_hdr
            ldy         #2
            lda         (w),y
            bmi         @now                                ; (F_IMMEDIATE)
            lda         w
            ldy         w + 1
            jsr         comp_lit
            lda         #<comp_hdr_rt
            ldy         #>comp_hdr_rt
            jmp         comp_jsr
@now:
            jmp         comp_hdr

; ( hdr -- ): POSTPONE's, as the definition runs: the word compiled
comp_hdr_rt:
            lda         dlo,x
            sta         w
            lda         dhi,x
            sta         w + 1
            inx
            jmp         comp_hdr

; ---- Control flow

            HEADERC     "if", F_IMMEDIATE
if_:
            jmp         comp_test

            HEADERC     "then", F_IMMEDIATE
then:
            jmp         resolve

            HEADERC     "else", F_IMMEDIATE
else_:                                                      ; ( orig1 -- orig2 )
            jsr         comp_fwd
            jsr         swap
            jmp         resolve

            HEADERC     "begin", F_IMMEDIATE
begin:
            jmp         here_

            HEADERC     "until", F_IMMEDIATE
until:                                                      ; ( dest -- )
            jsr         pp_test                             ; (A test just compiled: the poll before it, then the
            bcs         :+                                  ;   two as one: comp_test's)
            pha
            jsr         comp_poll
            pla
            jsr         cmp_emit
            jsr         comp_fwd
            bra         @to
:
            jsr         comp_poll
            jsr         comp_test
@to:
            jmp         resolve_to                          ; (Its jmp: to dest)

; AGAIN's (the Core Extension library's header), REPEAT's
again:
            jsr         comp_poll
again_jmp:                                                  ; ( dest -- ): jmp dest (+LOOP's: xploop polls)
            lda         dlo,x
            ldy         dhi,x
            inx
            jmp         comp_jmp

            HEADERC     "while", F_IMMEDIATE
while:                                                      ; ( dest -- orig dest )
            jsr         comp_test
            jmp         swap

            HEADERC     "repeat", F_IMMEDIATE
repeat:                                                     ; ( orig dest -- )
            jsr         again
            jmp         resolve

; Ctrl-C's poll (and a note's, for a program's handler), in a loop before its branch back: bit intr; bpl +3; jsr
; intr_check
comp_poll:
            lda         #OP_BIT_ZP
            jsr         ccomma_a
            lda         #intr
            jsr         ccomma_a
            lda         #OP_BPL
            jsr         ccomma_a
            lda         #3
            jsr         ccomma_a
            lda         #<intr_check
            ldy         #>intr_check
            jmp         comp_jsr

; ( dest orig -- ): orig's jmp to dest
resolve_to:
            lda         dlo,x
            sta         w
            lda         dhi,x
            sta         w + 1
            lda         dlo + 1,x
            ldy         dhi + 1,x
            inx
            inx
            jmp         code_put

            HEADERC     "do", F_IMMEDIATE
do:
            lda         #<xdo
            ldy         #>xdo
            jsr         comp_jsr
do_rest:                                                    ; ( -- leaves dest ): this loop's LEAVEs from none
            lda         leaves
            ldy         leaves + 1
            PUSHAY
            stz         leaves
            stz         leaves + 1
            jmp         here_

            HEADERC     "leave", F_IMMEDIATE
leave:
leave_jmp:                                                  ; jmp, to the loop's end: in the chain of LEAVEs
            lda         #JMP_OP
            jsr         ccomma_a
            lda         here                                ; (Its address's place: the chain's next, then it)
            pha
            lda         here + 1
            pha
            lda         leaves
            ldy         leaves + 1
            jsr         comma_ay
            pla
            sta         leaves + 1
            pla
            sta         leaves
            rts

            HEADERC     "loop", F_IMMEDIATE
loop:
            jsr         comp_poll                           ; (loop_tpl's code, then jmp dest)
            LDR         w2, loop_tpl
            lda         #LOOP_LEN
            sta         tmp
            jsr         copy_w2
            bra         loop_end

            HEADERC     "+loop", F_IMMEDIATE
plusloop:
            lda         #<xploop                            ; (jsr xploop; bvs +3; jmp dest)
            ldy         #>xploop
            jsr         comp_jsr
            lda         #OP_BVS
            jsr         ccomma_a
            lda         #3
            jsr         ccomma_a
loop_end:                                                   ; ( leaves dest -- ): jmp dest; the LEAVEs here; UNLOOP
            jsr         again_jmp
:
            lda         leaves                              ; Each LEAVE's jmp: here
            ora         leaves + 1
            beq         :+
            lda         leaves
            sta         w
            lda         leaves + 1
            sta         w + 1
            jsr         code_get
            sta         leaves
            sty         leaves + 1
            lda         here
            ldy         here + 1
            jsr         code_put
            bra         :-
:
            lda         #<unloop                            ; UNLOOP
            ldy         #>unloop
            jsr         comp_jsr
            lda         dlo,x                               ; The outer loop's LEAVEs again
            sta         leaves
            lda         dhi,x
            sta         leaves + 1
            inx
            rts

; LOOP's code (after its poll), then jmp dest: the index (loop_i) on one, and past the jmp when it's the limit
loop_tpl:   .byte       OP_INC_ABS, <loop_i, >loop_i, OP_BNE, 3, OP_INC_ABS, <(loop_i + 1), >(loop_i + 1)
            .byte       OP_LDA_ABS, <loop_i, >loop_i, OP_CMP_ABS, <loop_lim, >loop_lim, OP_BNE, 8
            .byte       OP_LDA_ABS, <(loop_i + 1), >(loop_i + 1), OP_CMP_ABS, <(loop_lim + 1), >(loop_lim + 1)
            .byte       OP_BEQ, 3
.assert     * - loop_tpl = LOOP_LEN, error, "LOOP_LEN"

; ?DO's: as DO's; then Z = 1 if they're equal (the loop skipped: its LEAVE)
xqdo:
            lda         #1
            sta         cnt
            lda         dlo,x
            cmp         dlo + 1,x
            bne         xdo
            lda         dhi,x
            cmp         dhi + 1,x
            bne         xdo
            stz         cnt
; DO's: ( limit index -- ) R: ( -- limit' index' ): the loop's index and limit (loop_i, loop_lim: the innermost
; loop's), the outer loop's kept under the return address till UNLOOP
xdo:
            pla
            sta         tmp
            pla
            sta         tmp + 1
            lda         loop_lim + 1
            pha
            lda         loop_lim
            pha
            lda         loop_i + 1
            pha
            lda         loop_i
            pha
            lda         dlo,x
            sta         loop_i
            lda         dhi,x
            sta         loop_i + 1
            lda         dlo + 1,x
            sta         loop_lim
            lda         dhi + 1,x
            sta         loop_lim + 1
            inx
            inx
            lda         tmp + 1
            pha
            lda         tmp
            pha
            lda         cnt                                 ; (?DO's flag)
            rts

; +LOOP's: ( n -- ): the index on n (V = 1: the limit crossed, (index - limit) ^ $8000 + n's overflow); Ctrl-C (or a
; note) first
xploop:
            bit         intr
            bpl         :+
            jsr         intr_check
:
            sec
            lda         loop_i
            sbc         loop_lim
            sta         tmp
            lda         loop_i + 1
            sbc         loop_lim + 1
            eor         #$80
            sta         tmp + 1
            clc
            lda         loop_i
            adc         dlo,x
            sta         loop_i
            lda         loop_i + 1
            adc         dhi,x
            sta         loop_i + 1
            clc
            lda         tmp
            adc         dlo,x
            lda         tmp + 1
            adc         dhi,x
            inx
            rts

            HEADERI     "i", i, F_COMPILE
i:                                                          ; ( -- index )
            dex
            lda         loop_i
            sta         dlo,x
            lda         loop_i + 1
            sta         dhi,x
i_end:
            rts

            HEADERC     "j", 0
j:                                                          ; ( -- index ): the outer loop's, under the return address
            stx         xsave
            tsx
            lda         $0103,x
            ldy         $0104,x
            ldx         xsave
            dex
            sta         dlo,x
            sty         dhi,x
            rts

            HEADERC     "unloop", 0
unloop:                                                     ; The outer loop's index and limit again
            stx         xsave
            plx
            ply
            pla
            sta         loop_i
            pla
            sta         loop_i + 1
            pla
            sta         loop_lim
            pla
            sta         loop_lim + 1
            phy
            phx
            ldx         xsave
            rts

; ---- Defining words

; A header for the next name, shown, and jsr .A/.Y after it (CREATE's, VALUE's ...)
make_word:
            pha
            phy
            lda         #0
            jsr         make_hdr
            ply
            pla
            jmp         comp_jsr

            HEADER      "create", 0
create:
            lda         #<dovar
            ldy         #>dovar
            jmp         make_word

; A CREATEd word's: its body's address (its return address + 1)
dovar:
            pla
            clc
            adc         #1
            sta         tmp
            pla
            adc         #0
            tay
            lda         tmp
            PUSHAY
            rts

            HEADER      "variable", 0
variable:
            jsr         create
            lda         #0
            tay
            jmp         comma_ay

            HEADER      "constant", 0
constant:                                                   ; ( x "name" -- ): a literal and rts
            lda         #0
            jsr         make_hdr
            jsr         literal
            lda         #RTS_OP
            jmp         ccomma_a

; A VALUE's: the cell after its jsr
dovalue:
            pla
            sta         w
            pla
            sta         w + 1
            ldy         #1
            lda         (w),y
            pha
            iny
            lda         (w),y
            tay
            pla
            PUSHAY
            rts

; A 2VALUE's (the Double-Number library's; Core Extension's TO knows it by this): the two cells after its jsr, as
; 2@ has them
do2value:
            pla
            clc
            adc         #1
            sta         tmp
            pla
            adc         #0
            tay
            lda         tmp
            PUSHAY
            jmp         twofetch

            HEADER      ">body", 0
body_:
            clc
            lda         dlo,x
            adc         #3
            sta         dlo,x
            bcc         :+
            inc         dhi,x
:
            rts

            HEADERC     "does>", F_IMMEDIATE
does:                                                       ; jsr do_does, then the child's code: jsr dodoes ...
            lda         #1                                  ;   (the defining word's locals let go: the child's
            jsr         loc_call                            ;   code has its own)
            bit         cmode
            bmi         @far
            lda         #<do_does
            ldy         #>do_does
            jsr         comp_jsr
            lda         #<dodoes
            ldy         #>dodoes
            jmp         comp_jsr
@far:                                                       ; In a code bank: jsr do_does_far, the address of a stub
            lda         #<do_does_far                       ;   in the dictionary (jsr far_does, the bank, the
            ldy         #>do_does_far                       ;   child's code: after these), then that code
            jsr         comp_jsr
            lda         dhere
            ldy         dhere + 1
            jsr         comma_ay
            jsr         here_swap
            lda         #<far_does
            ldy         #>far_does
            jsr         comp_jsr
            lda         cbank
            jsr         ccomma_a
            lda         dhere
            ldy         dhere + 1
            jsr         comma_ay
            jmp         here_swap

; DOES>'s, in the defining word: the last word's jsr to the code after this one's (the child's code's jsr dodoes),
; and the defining word ends
do_does:
            pla
            clc
            adc         #1
            sta         tmp
            pla
            adc         #0
            sta         tmp + 1
does_to:                                                    ; (The last word's jsr to tmp)
            lda         lastxt
            sta         w
            lda         lastxt + 1
            sta         w + 1
            ldy         #1
            lda         tmp
            sta         (w),y
            iny
            lda         tmp + 1
            sta         (w),y
            rts

; DOES>'s in a defining word in a code bank: the last word's jsr to the stub whose address is after this one's, and
; the defining word ends
do_does_far:
            pla
            sta         w
            pla
            sta         w + 1
            ldy         #1
            lda         (w),y
            sta         tmp
            iny
            lda         (w),y
            sta         tmp + 1
            bra         does_to

; A definition's in a code bank, its stub's (its xt: jsr far_enter, the bank, the code's address): the bank selected
; and the code run, with fe_back's address to return to (and the bank before under it)
far_enter:
            pla
            sta         fe_ptr
            pla
            sta         fe_ptr + 1
fe_go:
            lda         RAM_BANK
            pha
            lda         #>(fe_back - 1)
            pha
            lda         #<(fe_back - 1)
            pha
            ldy         #1
            lda         (fe_ptr),y
            sta         RAM_BANK
            iny
            lda         (fe_ptr),y
            sta         fe_vec
            iny
            lda         (fe_ptr),y
            sta         fe_vec + 1
            jmp         (fe_vec)

; The code's return: the bank before selected again
fe_back:
            pla
            sta         RAM_BANK
            rts

; A child's of a defining word in a code bank (its jsr to the stub its DOES> left: jsr far_does, the bank, the code):
; its body pushed (its return address + 1), then the code, as far_enter runs it
far_does:
            pla
            sta         fe_ptr
            pla
            sta         fe_ptr + 1
            pla
            clc
            adc         #1
            sta         tmp
            pla
            adc         #0
            tay
            lda         tmp
            PUSHAY
            bra         fe_go

; The child's: its body pushed (its return address + 1), then the code after the jsr here (this one's + 1)
dodoes:
            pla
            clc
            adc         #1
            sta         w
            pla
            adc         #0
            sta         w + 1
            pla
            clc
            adc         #1
            sta         tmp
            pla
            adc         #0
            tay
            lda         tmp
            PUSHAY
            jmp         (w)

defer_none:
            lda         #<-256
            jmp         throw_a

; A MARKER's: all five as they were (the code banks taken since given back), and each word list without the words
; (and word lists) made since: a header or word list in RAM at HERE or after
domarker:
            stx         xsave
            pla
            sta         w
            pla
            sta         w + 1
            ldy         #1
            lda         (w),y
            sta         here
            iny
            lda         (w),y
            sta         here + 1
            iny
            lda         (w),y
            sta         current
            iny
            lda         (w),y
            sta         current + 1
            ldx         #0
:
            iny
            lda         (w),y
            sta         order_n,x
            inx
            cpx         #ORDER_MAX * 2 + 1
            bne         :-
            iny                                             ; The files INCLUDED since: not noted
            lda         (w),y
            sta         incn_len
            iny
            lda         (w),y
            sta         incn_len + 1
            iny                                             ; The code banks as they were: the banks taken since
            lda         (w),y                               ;   given back
            sta         chere
            iny
            lda         (w),y
            sta         chere + 1
            iny
            lda         (w),y
            sta         tmp3
@bank:
            ldy         cbanks
            cpy         tmp3
            beq         :+
            bcc         :+
            dey
            sty         cbanks
            lda         cbank_tab,y
            ldx         #1
            jsr         BANKS_FREE
            bra         @bank
:
            ldy         cbanks
            beq         :+
            lda         cbank_tab - 1,y
            sta         cbank
:
            lda         wl_last                             ; The word lists made since: gone
            ldy         wl_last + 1
@wl:
            jsr         since
            bcs         :+
            sta         w
            sty         w + 1
            ldy         #3
            lda         (w),y
            pha
            dey
            lda         (w),y
            ply
            bra         @wl
:
            sta         wl_last
            sty         wl_last + 1
@list:                                                      ; Each one's words made since: gone
            sta         w2
            sty         w2 + 1
            ora         w2 + 1
            beq         @done
            ldy         #1
            lda         (w2),y
            tay
            lda         (w2)
@hdr:
            jsr         since
            bcs         :+
            sta         w
            sty         w + 1
            ldy         #1
            lda         (w),y
            tay
            lda         (w)
            bra         @hdr
:
            sta         (w2)
            tya
            ldy         #1
            sta         (w2),y
            ldy         #3                                  ; The next word list
            lda         (w2),y
            pha
            dey
            lda         (w2),y
            ply
            bra         @list
@done:
            lda         loc_vec                             ; The locals library, if it's gone
            ldy         loc_vec + 1
            jsr         since
            bcs         :+
            stz         loc_vec
            stz         loc_vec + 1
:
            lda         blk_vec                             ; And the Block library
            ldy         blk_vec + 1
            jsr         since
            bcs         :+
            stz         blk_vec
            stz         blk_vec + 1
:
            lda         num_vec                             ; And the numbers library
            ldy         num_vec + 1
            jsr         since
            bcs         :+
            jsr         num_none
:
            lda         nat_vec                             ; And the native code library
            ldy         nat_vec + 1
            jsr         since
            bcs         :+
            stz         nat_vec + 1
:
            ldx         xsave
            rts

; Is .A/.Y (an address) in RAM at HERE or after (made since)?  OUT: C = 0 yes; or C = 1.  Keeps .A, .Y
since:
            cpy         #>DICT_END                          ; (ROM's, at $8000 and up; or 0)
            bcs         @no
            pha
            cmp         here
            tya
            sbc         here + 1
            pla
            bcc         @no
            clc
            rts
@no:
            sec
            rts
