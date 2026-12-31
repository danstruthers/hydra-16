; ****************************************************************************
; native.s - HyForth's native code compiler (/lib/forth/native.fl: lib native).  Loaded, it compiles the common
; byte- and address-level sequences as 65C02 code of their own instead of the core's code for each word: a value
; kept in a register, memory read and written by its address (absolute, a table and an index, a pointer and an
; offset), tests joined with the IF, WHILE or UNTIL after them (an OR or AND of tests as two), SWAP done in the
; code, short moves (4 or 2 bytes a pass, a literal address in the instructions).  The core asks it about each
; word it compiles, each literal and each test (nat_vec, fcomp.inc's nat_call); `false optimizing` (lib tools)
; turns it off with the core's own optimizer.
;   How: the cells the last words pushed are kept as entries (at most VS_MAX), each an expression (nodes: a literal,
; a cell or byte at an address, a cell of the stack, a cell or byte read through an address, an operation of two, a
; shift, a test) whose code is the definition's last code: a word that takes them (+, c@, !, IF ...) has their code
; laid down again with it, as one.  Their code is always what the definition needs as it stands (each entry pushed),
; so a word it doesn't know is compiled after it as the core would, the entries forgotten.  Every way of laying code
; down is tried first without laying it (dry), and a word whose code can't be made is left to the core.
;   The stack's cells: below the entries, BEL s (s cells below the first entry's start; the first entry may take
; some, vs_cons); an entry's own, ENT j.  An entry's code starts with the stack pointer moved (dex, or inx for what
; it takes), then makes its value into its cell; positions are relative to the stack pointer at the first entry's
; start (pos: BEL s at s, ENT j at vs_cons - 1 - j), its offset from the pointer as code runs (g_cur) the zero page's.
;   Code it makes uses w (a pointer), w2 (a move's destination), tmp, tmp2 and tmp3 (values), .A and .Y; and calls
; nothing (a short move is a loop of its own).
;   Where: the dictionary keeps only a stub (some 40 bytes: nat_tramp, nat_poke); the compiler
; is assembled for the bank window (blob_start, .org BANK_WINDOW) and copied into a RAM bank of the task's as the
; library loads, its variables in that bank's last 512 bytes (NB_BSS), and the dictionary given back from blob_start.
; The core calls it through nat_tramp, which selects its bank and the bank before again; the compiler writes code
; only through the core's ccomma_a and nat_poke (here), which select the code bank meanwhile, as it can't run
; while another bank is in the window.

.include "forthlib.inc"

VS_MAX      = 4                                             ; Entries, at most
NN          = 40                                            ; Nodes to make, at most (till the entries are gone)
N_T1        = NN                                            ; The fixed nodes: the code's three values (tmp, tmp2,
N_T2        = NN + 1                                        ;   tmp3) ...
N_T3        = NN + 2
N_TGT       = NN + 3                                        ;   the cell an entry's code makes ...
N_K         = NN + 4                                        ;   and a literal a test makes (a comparison's + 1)
N_W         = NN + 5                                        ;   and the pointers w and w2 (a move's)
N_W2        = NN + 6
N_ALL       = NN + 7

NK_LIT      = 0                                             ; A node's kinds (nk): a literal (nlo, nhi)
NK_VAR      = 1                                             ;   the cell at an address (nlo, nhi)
NK_BYT      = 2                                             ;   the byte at an address
NK_SLT      = 3                                             ;   a cell of the stack (nlo: s, BEL s; $80 + j, ENT j)
NK_TMP      = 4                                             ;   a value in the zero page (nlo: its address)
NK_IND8     = 5                                             ;   the byte at an address (na) + nlo (nhi: its FM_*)
NK_IND16    = 6                                             ;   the cell there
NK_ALU      = 7                                             ;   na op nb (nlo: the op, A_*)
NK_SHL      = 8                                             ;   na shifted left nlo bits ...
NK_SHR      = 9                                             ;   right ...
NK_SAR      = 10                                            ;   right one, its sign kept
NK_TST      = 11                                            ;   a flag: test nlo (TC_*) of na (and nb), nhi 1 the
                                                            ;   other way
TC_NZ       = 0                                             ; The tests: not 0 ...
TC_ZLT      = 1                                             ;   below 0 ...
TC_EQ       = 2                                             ;   =  (of two)
TC_LT       = 3                                             ;   <
TC_ULT      = 4                                             ;   u<
TC_GT       = 5                                             ;   >
TC_UGT      = 6                                             ;   u>

F_8         = $01                                           ; A node's flags (nf): its value's high byte 0 ...
F_OPND      = $02                                           ;   an instruction's operand (one, or ldy # and one) ...
F_PB        = $04                                           ;   made a byte at a time (setup, then .A each byte) ...
F_LEAF      = $08                                           ;   a literal, an address's cell or byte, a stack cell ...
F_IND       = $10                                           ;   the reads through an address in it (2 bits) ...
F_INDS      = $30
F_C         = $40                                           ;   and the ADCs and SBCs in its bytes' code (2 bits)
F_CS        = $C0

FM_W1       = 0                                             ; An address read through: a leaf, copied to w ...
FM_W2       = 1                                             ;   two leaves added, into w ...
FM_ABSY     = 2                                             ;   a table (nb: its literal) indexed by a byte (na) ...
FM_NONE     = 3                                             ;   anything else, made into a value first

A_ORA       = $00                                           ; The instructions of group one (aaa << 5) ...
A_AND       = $20
A_EOR       = $40
A_ADC       = $60
A_STA       = $80
A_LDA       = $A0
A_CMP       = $C0
A_SBC       = $E0
M_IMM       = 0                                             ;   and their modes
M_ZP        = 1
M_ABS       = 2
M_ZPX       = 3
M_IND       = 4
M_INDY      = 5
M_ABSY      = 6

H_LIT       = 1                                             ; The words known (classify's): a literal (cl_val) ...
H_VAR       = 2                                             ;   a cell at an address (a VALUE) ...
H_FETCH     = 3                                             ;   @ c@ (cl_par 1, 0) ...
H_STORE     = 4                                             ;   ! c! +! (1, 0, 2) ...
H_BIN       = 5                                             ;   + - and or xor (the op) ...
H_ADDK      = 6                                             ;   1+ 1- cell+ char+ (the number) ...
H_SHIFT1    = 7                                             ;   2* cells 2/ (the kind) ...
H_SHIFTN    = 8                                             ;   lshift rshift ...
H_INV       = 9                                             ;   invert ...
H_TST1      = 10                                            ;   0= 0<> 0< (the test, and 1 the other way: + $80) ...
H_TST2      = 11                                            ;   = <> < > u< u> ...
H_DUP       = 12                                            ;   dup over (0, 1) ...
H_DROP      = 13                                            ;   drop ...
H_I         = 14                                            ;   i ...
H_MOVE      = 15                                            ;   move cmove cmove> (0, 1, 2) ...
H_SWAP      = 16                                            ;   swap

; (OP_DEX, OP_INX, OP_PLA, OP_BNE, OP_STZ_ZPX: the core's)
OP_TAY      = $A8
OP_LDY_IMM  = $A0
OP_INY      = $C8
OP_DEY      = $88
OP_PHA      = $48
OP_CLC_     = $18
OP_SEC_     = $38
OP_BEQ_     = $F0
OP_BCC_     = $90
OP_BCS_     = $B0
OP_BMI_     = $30
OP_BPL_     = $10
OP_BVC_     = $50
OP_BRA      = $80
OP_EOR_IMM_ = $49
OP_ASL_ZP   = $06
OP_ROL_ZP   = $26
OP_LSR_ZP   = $46
OP_ROR_ZP   = $66
OP_INC_ABS_ = $EE
OP_STZ_ZP   = $64
OP_STZ_ABS  = $9C
OP_STA_ZP   = $85
OP_LDA_ZP   = $A5
OP_CMP_IMM_ = $C9
OP_JSR      = $20
OP_LDA_INDY = $B1
OP_STA_INDY = $91
OP_CPY_IMM  = $C0
OP_LDA_IND  = $B2

FIX_MAX     = 12                                            ; Branches to fix in a test (and the tests in it)

NB_BSS      = BANK_WINDOW + BANK_SIZE - 512                ; The compiler's variables: the bank's last 512 bytes
.macro NVAR name, size
            name = nb_pc
            nb_pc .set nb_pc + size
.endmacro
nb_pc .set NB_BSS
            NVAR        vs_n,       1                                                          ; The entries: how many ...
            NVAR        vs_cons,    1                                                          ;   the cells below the first that it takes ...
            NVAR        vs_slo,     VS_MAX                                                ;   where each one's code starts ...
            NVAR        vs_shi,     VS_MAX                  
            NVAR        vs_node,    VS_MAX                                                ;   and its expression
            NVAR        nat_end,    2                                                          ; HERE as the entries' code was last laid down
            NVAR        lit_pend,   1                                                          ; <> 0: the last entry a literal the core lays down
            NVAR        nd_n,       1                                                          ; The nodes made
            NVAR        nk,         N_ALL                                                  ; The nodes: kind ...
            NVAR        nf,         N_ALL                                                  ;   flags ...
            NVAR        na,         N_ALL                                                  ;   operands ...
            NVAR        nb,         N_ALL                   
            NVAR        nlo,        N_ALL                                                  ;   number ...
            NVAR        nhi,        N_ALL                   
            NVAR        nent,       N_ALL                                                  ;   and 1 + the highest entry it reads (ENT), 0 none
            NVAR        mk_a,       1                                                          ; A node to make: its operands, number
            NVAR        mk_b,       1                       
            NVAR        mk_lo,      1                       
            NVAR        mk_hi,      1                       
            NVAR        sv_x,       1                                                          ; The core's: .X, and for a word left to it w2, cnt, tmp
            NVAR        sv_w2,      2                       
            NVAR        sv_cnt,     1                       
            NVAR        sv_tmp,     2                       
            NVAR        cl_par,     1                                                          ; The word: its handler's number
            NVAR        cl_val,     2                                                          ;   and a literal's or a cell's address
            NVAR        op_n,       3                                                          ; The operands taken (gather): the deepest first ...
            NVAR        g_k,        1                                                          ;   how many ...
            NVAR        g_m,        1                                                          ;   of them entries ...
            NVAR        g_r,        1                                                          ;   the first of those ...
            NVAR        g_ex,       1                                                          ;   cells below ...
            NVAR        g_cons2,    1                                                          ;   and the first entry's cells taken then
            NVAR        g_dry,      1                                                          ; $80: code counted, not laid down (g_len)
            NVAR        g_err,      1                                                          ; <> 0: code that can't be made
            NVAR        g_len,      1                       
            NVAR        g_cur,      1                                                          ; The stack pointer's position as the code runs
            NVAR        g_hib,      1                                                          ; 0: an operand's low byte, 1 its high
            NVAR        g_j,        1                                                          ; The entry being laid down
            NVAR        g_start,    2                                                          ; Where the code laid down starts
            NVAR        d_mode,     1                                                          ; An operand: its mode (M_*) ...
            NVAR        d_lo,       1                                                          ;   its bytes ...
            NVAR        d_hi,       1                       
            NVAR        d_pre,      1                                                          ;   and ldy #d_pre before it ($FF: none)
            NVAR        fix_n,      1                                                          ; The branches to fix: how many ...
            NVAR        fix_base,   1                                                          ;   the test's first ...
            NVAR        fix_lo,     FIX_MAX                                              ;   each one's offset's address ...
            NVAR        fix_hi,     FIX_MAX                 
            NVAR        fix_t,      FIX_MAX                                              ;   and where to: 0 false (the test's end), 1 true
            NVAR        g_c,        1                                                          ; A test's true: its end + g_c
            NVAR        g_sense,    1                                                          ; 1: a test's branch to true when it's true
            NVAR        g_tsense,   1                                                          ; The core's test's sense
            NVAR        g_d,        1                                                          ; Where a value is made (a node: a temp, the entry's cell)
            NVAR        g_tfree,    1                                                          ; The first temp free
            NVAR        tc_l,       1                                                          ; A comparison: its first ...
            NVAR        tc_r,       1                                                          ;   second ...
            NVAR        tc_c,       1                                                          ;   test ...
            NVAR        tc_s,       1                                                          ;   sense ...
            NVAR        tc_p,       1                                                          ;   <> 0: by its literal + 1 ...
            NVAR        tc_t,       1                                                          ;   and the temp for its second
            NVAR        st_v,       1                                                          ; A store: its value ...
            NVAR        st_ad,      1                                                          ;   its address (a node read through) ...
            NVAR        st_mat,     1                                                          ;   and the address made into tmp2 ($FF: none)
            NVAR        mv_n,       1                                                          ; A move: its count ...
            NVAR        mv_s,       1                                                          ;   from ...
            NVAR        mv_d,       1                                                          ;   to ...
            NVAR        mv_z,       1                                                          ;   the pointer being set ...
            NVAR        mv_k,       1                                                          ;   the bytes a loop's pass ...
            NVAR        mv_bl,      1                                                          ;   and each one's code
            NVAR        tl_c,       1                                                          ; A test measured: its true place ...
            NVAR        tl_s,       1                                                          ;   and sense
            NVAR        sb_rep,     1                                                          ; swap: the node for the top's reads of the other
            NVAR        nt1,        1                                                          ; Scratch
            NVAR        nt2,        1                       
            NVAR        nt3,        2                       
            NVAR        nt5,        1                       
            NVAR        nt6,        1                       
            NVAR        nt7,        1                       
            NVAR        dsc,        1                       
.assert nb_pc <= BANK_WINDOW + BANK_SIZE, error, "native: its variables past the bank's end"
.code
; ---- The stub, in the dictionary: nat_tramp, by which the core calls the compiler, and nat_poke; then lib_init,
; which gets the library a RAM bank, copies the compiler into it (from blob_start: assembled for the bank's window)
; and gives the dictionary back from itself on
img_start:
; The core's call (nat_call: .A, C = 1), in the library's bank.  Keeps .A, .X; the call's C
nat_tramp:
            ldy         RAM_BANK
            phy
            ldy         nat_bank
            sty         RAM_BANK
            jsr         nat_entry
            ply
            sty         RAM_BANK
            rts

; .A into the code being compiled at w3: in a code bank, its bank selected meanwhile (here, as the compiler's own
; bank is out of the window then).  Keeps .X, .Y
nat_poke:
            phx
            ldx         RAM_BANK
            bit         cmode
            bpl         :+
            pha
            lda         cbank
            sta         RAM_BANK
            pla
:
            sta         (w3)
            stx         RAM_BANK
            plx
            rts

nat_bank:   .byte       0                                   ; The library's bank

lib_init:
            lda         #1
            phx
            jsr         BANKS_ALLOC
            plx
            bcc         :+
            lda         #<-8                                ; (No bank: the dictionary's full, as for no room)
            jmp         throw_a
:
            sta         nat_bank
            lda         #<blob_start                        ; The compiler into it: whole pages (from w to w2)
            sta         w
            lda         #>blob_start
            sta         w + 1
            stz         w2
            lda         #>BANK_WINDOW
            sta         w2 + 1
            lda         RAM_BANK
            pha
            lda         nat_bank
            sta         RAM_BANK
            ldy         #0
:
            lda         (w),y
            sta         (w2),y
            iny
            bne         :-
            inc         w + 1
            inc         w2 + 1
            lda         w2 + 1
            cmp         #>(blob_end + 255)
            bne         :-
            lda         #0                                  ; (Its variables: zeros)
:
            sta         NB_BSS,y
            sta         NB_BSS + 256,y
            iny
            bne         :-
            jsr         nat_init
            pla
            sta         RAM_BANK
            lda         #<nat_tramp
            sta         nat_vec
            lda         #>nat_tramp
            sta         nat_vec + 1
            lda         #<lib_init                          ; The dictionary given back from here on (this routine,
            sta         here                                ;   once it's done, and the compiler's copy)
            lda         #>lib_init
            sta         here + 1
            lda         libs_n                              ; (libtab's record, if it's the last: its end there)
            beq         @done
            dec         a
            jsr         lib_rec
            ldy         #LR_START
            lda         (w3),y
            cmp         #<img_start
            bne         @done
            iny
            lda         (w3),y
            cmp         #>img_start
            bne         @done
            ldy         #LR_END
            lda         here
            sta         (w3),y
            iny
            lda         here + 1
            sta         (w3),y
@done:
            rts

; ---- The compiler: copied into the bank (lib_init), as assembled there
blob_start:
.org BANK_WINDOW

; ---- Loaded (lib_init, the bank selected): the fixed nodes
nat_init:
            ldy         #N_T1                               ; (The fixed nodes)
            lda         #tmp
:
            sta         nlo,y
            pha
            lda         #NK_TMP
            sta         nk,y
            lda         #F_LEAF | F_OPND | F_PB
            sta         nf,y
            lda         #0
            sta         nent,y
            pla
            clc
            adc         #2
            iny
            cpy         #N_T3 + 1
            bne         :-
            lda         #NK_SLT
            sta         nk + N_TGT
            lda         #F_LEAF | F_OPND | F_PB
            sta         nf + N_TGT
            sta         nf + N_K
            sta         nf + N_W
            sta         nf + N_W2
            stz         nk + N_K                            ; (NK_LIT)
            lda         #NK_TMP
            sta         nk + N_W
            sta         nk + N_W2
            lda         #w
            sta         nlo + N_W
            lda         #w2
            sta         nlo + N_W2
            stz         nent + N_W
            stz         nent + N_W2
            ; fall through

; No entries
vs_reset:
            stz         vs_n
            stz         vs_cons
            stz         nd_n
            stz         lit_pend
            rts

; The core's call (nat_call): .A 0 a word (w2 its xt), 1 a test, 2 a literal
nat_entry:
            stx         sv_x
            cmp         #1
            bne         :+
            jmp         nat_test
:
            bcc         n_word
; ---- A literal (pp_val), about to be laid down by the core (comp_lit): an entry
nat_lit:
            lda         opt_off
            bne         @none
            jsr         chk_valid
            jsr         room
            lda         pp_val
            sta         mk_lo
            lda         pp_val + 1
            sta         mk_hi
            lda         #NK_LIT
            jsr         nd_new
            ldy         vs_n
            sta         vs_node,y
            lda         here
            sta         vs_slo,y
            lda         here + 1
            sta         vs_shi,y
            inc         vs_n
            lda         #1
            sta         lit_pend
            ldx         sv_x
            sec
            rts
@none:
            jsr         vs_reset
            ldx         sv_x
            sec
            rts

; ---- A word (its xt w2): compiled here (C = 0), or left to the core (C = 1, w2 cnt tmp as they were)
n_word:
            lda         w2
            sta         sv_w2
            lda         w2 + 1
            sta         sv_w2 + 1
            lda         cnt
            sta         sv_cnt
            lda         tmp
            sta         sv_tmp
            lda         tmp + 1
            sta         sv_tmp + 1
            stz         g_err
            jsr         chk_valid
            jsr         classify
            beq         decline
            asl
            tax
            jmp         (h_tab - 2,x)

; The word compiled: the peephole the entries' (CT_LIB, the top's start), or nothing
h_ok:
            stz         lit_pend
            ldy         vs_n
            beq         @none
            dey
            lda         vs_slo,y
            sta         pp_start
            lda         vs_shi,y
            sta         pp_start + 1
            lda         here
            sta         nat_end
            lda         here + 1
            sta         nat_end + 1
            lda         #CT_LIB
            jsr         pp_set
            ldx         sv_x
            clc
            rts
@none:
            jsr         vs_reset
            jsr         pp_none
            ldx         sv_x
            clc
            rts

; The word left to the core: the entries forgotten (their code stays), nothing to join
decline:
            jsr         vs_reset
            jsr         pp_none
            lda         sv_w2
            sta         w2
            lda         sv_w2 + 1
            sta         w2 + 1
            lda         sv_cnt
            sta         cnt
            lda         sv_tmp
            sta         tmp
            lda         sv_tmp + 1
            sta         tmp + 1
            ldx         sv_x
            sec
            rts

h_tab:      .word       h_lit, h_var, h_fetch, h_store, h_bin, h_addk, h_shift1, h_shiftn, h_inv, h_tst1, h_tst2
            .word       h_dup, h_drop, h_i, h_move, h_swap

; The entries still the definition's last code?  (The peephole the entries', HERE where they left it; or the core's
; literal just after them, the last entry.)  Else none
chk_valid:
            jsr         pp_here
            bne         @bad
            lda         pp_kind
            cmp         #CT_LIB
            bne         @lit
            lda         nat_end
            cmp         here
            bne         @bad
            lda         nat_end + 1
            cmp         here + 1
            bne         @bad
            rts
@lit:
            cmp         #PK_LIT
            bne         @bad
            lda         lit_pend
            beq         @bad
            ldy         vs_n
            beq         @bad
            dey
            lda         vs_slo,y
            cmp         pp_start
            bne         @bad
            lda         vs_shi,y
            cmp         pp_start + 1
            bne         @bad
            rts
@bad:
            jmp         vs_reset

; Room for an entry and a few nodes: else none
room:
            lda         vs_n
            cmp         #VS_MAX
            bcs         :+
            lda         nd_n
            cmp         #NN - 12
            bcs         :+
            rts
:
            jmp         vs_reset

; ---- The word: its handler (.A, Z = 1: none), cl_par, cl_val
classify:
            lda         (w2)
            cmp         #JSR_OP
            bne         @jmp
            ldy         #1                                  ; A CREATE word's or a VALUE's: its body's address
            lda         (w2),y
            sta         cl_par
            iny
            lda         (w2),y
            tay
            clc
            lda         w2
            adc         #3
            sta         cl_val
            lda         w2 + 1
            adc         #0
            sta         cl_val + 1
            lda         cl_par
            cmp         #<dovar
            bne         :+
            cpy         #>dovar
            bne         :+
            lda         #H_LIT
            rts
:
            cmp         #<dovalue
            bne         @id
            cpy         #>dovalue
            bne         @id
            lda         #H_VAR
            rts
@jmp:
            cmp         #JMP_OP                             ; (The Core Extension library's: a jmp to the core's)
            bne         @const
            ldy         #1
            lda         (w2),y
            sta         cl_val
            iny
            lda         (w2),y
            sta         cl_val + 1
            bra         @find
@const:
            ldy         #9                                  ; A constant's: dex; lda #lo; sta dlo,x; lda #hi; sta
:                                                           ;   dhi,x; rts
            cpy         #2
            beq         :+
            cpy         #6
            beq         :+
            lda         (w2),y
            cmp         const_code,y
            bne         @id
:
            dey
            bpl         :--
            ldy         #2
            lda         (w2),y
            sta         cl_val
            ldy         #6
            lda         (w2),y
            sta         cl_val + 1
            lda         #H_LIT
            rts
@id:
            lda         w2
            sta         cl_val
            lda         w2 + 1
            sta         cl_val + 1
@find:
            ldy         #0
@next:
            lda         w_tab + 1,y
            beq         @none
            cmp         cl_val + 1
            bne         :+
            lda         w_tab,y
            cmp         cl_val
            beq         @is
:
            iny
            iny
            iny
            iny
            bne         @next
@none:
            lda         #0
            rts
@is:
            lda         w_tab + 3,y
            sta         cl_par
            lda         w_tab + 2,y
            rts

const_code: .byte       OP_DEX, $A9, 0, $95, dlo, $A9, 0, $95, dhi, RTS_OP

w_tab:      .word       fetch
            .byte       H_FETCH, 1
            .word       cfetch
            .byte       H_FETCH, 0
            .word       store
            .byte       H_STORE, 1
            .word       cstore
            .byte       H_STORE, 0
            .word       plusstore
            .byte       H_STORE, 2
            .word       plus
            .byte       H_BIN, A_ADC
            .word       minus
            .byte       H_BIN, A_SBC
            .word       and_
            .byte       H_BIN, A_AND
            .word       or_
            .byte       H_BIN, A_ORA
            .word       xor_
            .byte       H_BIN, A_EOR
            .word       oneplus
            .byte       H_ADDK, 1
            .word       oneminus
            .byte       H_ADDK, $FF
            .word       cellplus
            .byte       H_ADDK, 2
            .word       charplus
            .byte       H_ADDK, 1
            .word       twostar
            .byte       H_SHIFT1, NK_SHL
            .word       cells
            .byte       H_SHIFT1, NK_SHL
            .word       twoslash
            .byte       H_SHIFT1, NK_SAR
            .word       lshift
            .byte       H_SHIFTN, NK_SHL
            .word       rshift
            .byte       H_SHIFTN, NK_SHR
            .word       invert
            .byte       H_INV, 0
            .word       zequal
            .byte       H_TST1, TC_NZ + $80
            .word       znotequal
            .byte       H_TST1, TC_NZ
            .word       zless
            .byte       H_TST1, TC_ZLT
            .word       equal
            .byte       H_TST2, TC_EQ
            .word       notequal
            .byte       H_TST2, TC_EQ + $80
            .word       less
            .byte       H_TST2, TC_LT
            .word       greater
            .byte       H_TST2, TC_GT
            .word       uless
            .byte       H_TST2, TC_ULT
            .word       ugreater
            .byte       H_TST2, TC_UGT
            .word       dup
            .byte       H_DUP, 0
            .word       over
            .byte       H_DUP, 1
            .word       drop
            .byte       H_DROP, 0
            .word       i
            .byte       H_I, 0
            .word       move
            .byte       H_MOVE, 0
            .word       cmove
            .byte       H_MOVE, 1
            .word       cmove_up
            .byte       H_MOVE, 2
            .word       swap
            .byte       H_SWAP, 0
            .word       0

; ---- Nodes

; A node: kind .A, mk_a, mk_b, mk_lo, mk_hi; its flags worked out.  OUT: .A its number (C = 0); none left, g_err
; set (C = 1).  Keeps .X
nd_new:
            phx
            ldx         nd_n
            cpx         #NN
            bcc         :+
            sta         g_err
            plx
            sec
            rts
:
            sta         nk,x
            lda         mk_a
            sta         na,x
            lda         mk_b
            sta         nb,x
            lda         mk_lo
            sta         nlo,x
            lda         mk_hi
            sta         nhi,x
            stz         nent,x
            inc         nd_n
            lda         nk,x
            cmp         #NK_IND8
            bcs         @inner
            cmp         #NK_SLT                             ; (A leaf: an ENT's entry)
            bne         :+
            lda         mk_lo
            bpl         :+
            and         #$7F
            inc
            sta         nent,x
:
            lda         #F_LEAF | F_OPND | F_PB
            ldy         nk,x
            cpy         #NK_BYT
            beq         @eight
            cpy         #NK_LIT
            bne         @flags
            ldy         mk_hi
            bne         @flags
@eight:
            ora         #F_8
@flags:
            sta         nf,x
            txa
            plx
            clc
            rts
@inner:
            ldy         mk_a                                ; (nent: the operands')
            lda         nent,y
            ldy         mk_b
            cpy         #N_ALL
            bcs         :+
            cmp         nent,y
            bcs         :+
            lda         nent,y
:
            sta         nent,x
            lda         nk,x
            cmp         #NK_ALU
            bcs         @j629
            jmp         @ind
@j629:
            beq         @alu
            cmp         #NK_TST
            beq         @tst
            ldy         mk_a                                ; A shift: its reads; 8 bits if right and ...
            lda         nf,y
            and         #F_INDS
            sta         nf,x
            lda         nk,x
            cmp         #NK_SHR
            bne         @done
            lda         nf,y
            and         #F_8
            bne         :+
            lda         mk_lo                               ;   ... 8 or more, or of 8 bits
            cmp         #8
            bcc         @done
:
            lda         nf,x
            ora         #F_8
            sta         nf,x
            bra         @done
@tst:
            ldy         mk_a                                ; A test: its reads
            lda         nf,y
            and         #F_INDS
            ldy         mk_b
            cpy         #N_ALL
            bcs         :+
            jsr         add_inds
:
            sta         nf,x
@done:
            txa
            plx
            clc
            rts
@alu:
            ldy         mk_a                                ; Two: their reads, their carries (and this one's) ...
            lda         nf,y
            and         #F_INDS
            ldy         mk_b
            jsr         add_inds
            sta         nt1
            ldy         mk_a
            lda         nf,y
            and         #F_CS
            ldy         mk_b
            jsr         add_cs
            ldy         mk_lo
            cpy         #A_ADC
            beq         :+
            cpy         #A_SBC
            bne         :++
:
            clc
            adc         #F_C
            bcc         :+
            lda         #F_CS
:
            ora         nt1
            sta         nf,x
            ldy         mk_b                                ;   ... made a byte at a time if the second's an
            lda         nf,y                                ;   operand, the first so made, one read and one carry
            and         #F_OPND                             ;   at most
            beq         @a8
            ldy         mk_a
            lda         nf,y
            and         #F_PB
            beq         @a8
            lda         nf,x
            and         #F_INDS
            cmp         #F_IND * 2
            bcs         @a8
            lda         nf,x
            and         #F_CS
            cmp         #F_C * 2
            bcs         @a8
            lda         nf,x
            ora         #F_PB
            sta         nf,x
@a8:
            ldy         mk_a                                ;   ... 8 bits: AND's if either is, OR's and XOR's if
            lda         nf,y                                ;   both are
            ldy         mk_b
            and         nf,y
            ldy         mk_lo
            cpy         #A_AND
            bne         :+
            ldy         mk_a
            lda         nf,y
            ldy         mk_b
            ora         nf,y
            bra         @a8b
:
            cpy         #A_ORA
            beq         @a8b
            cpy         #A_EOR
            beq         @j727
            jmp         @done
@j727:
@a8b:
            and         #F_8
            ora         nf,x
            sta         nf,x
            jmp         @done
@ind:
            jsr         ind_form                            ; A read through an address: how it's addressed
            lda         nhi,x
            cmp         #FM_NONE
            beq         :+
            lda         #F_IND | F_OPND | F_PB
            bra         @ind8
:
            ldy         na,x                                ; (Not addressable: its address's reads too)
            lda         #F_IND
            jsr         add_inds
@ind8:
            ldy         nk,x
            cpy         #NK_IND8
            bne         :+
            ora         #F_8
:
            sta         nf,x
            jmp         @done

; .A (a node's F_INDS) + node .Y's, at most 3.  Keeps .X
add_inds:
            sta         nt2
            lda         nf,y
            and         #F_INDS
            clc
            adc         nt2
            cmp         #F_INDS + 1
            bcc         :+
            lda         #F_INDS
:
            rts

; .A (a node's F_CS) + node .Y's, at most 3.  Keeps .X
add_cs:
            sta         nt2
            lda         nf,y
            and         #F_CS
            clc
            adc         nt2
            bcc         :+
            lda         #F_CS
:
            rts

; Node .X (a read through na,x): how its address is reached (nhi,x: FM_*); FM_ABSY: na,x the index, nb,x the
; table's literal.  Keeps .X
ind_form:
            ldy         na,x
            lda         nk,y
            cmp         #NK_IND8
            bcs         @alu
            cmp         #NK_LIT
            beq         @none
            lda         #FM_W1                              ; A leaf (not a literal: that's a VAR or BYT)
            bra         @is
@alu:
            cmp         #NK_ALU
            bne         @none
            lda         nlo,y
            cmp         #A_ADC
            bne         @none
            phy
            lda         nb,y                                ; A table and a byte: index + literal, or literal
            pha                                             ;   + index
            lda         na,y
            tay
            pla
            jsr         @absy
            ply
            bcc         @yes
            phy
            lda         na,y
            pha
            lda         nb,y
            tay
            pla
            jsr         @absy
            ply
            bcc         @yes
            lda         na,y                                ; Two leaves
            phy
            tay
            lda         nf,y
            ply
            and         #F_LEAF
            beq         @none
            lda         nb,y
            tay
            lda         nf,y
            and         #F_LEAF
            beq         @none
            lda         #FM_W2
@is:
            sta         nhi,x
            rts
@none:
            lda         #FM_NONE
            bra         @is
@yes:
            lda         #FM_ABSY
            bra         @is
; (.Y the index, .A the literal?  C = 0: yes, na,x and nb,x set)
@absy:
            sta         nt2
            phy
            tay
            lda         nk,y
            ply
            cmp         #NK_LIT
            bne         @no
            lda         nf,y
            and         #F_8 | F_PB | F_INDS
            cmp         #F_8 | F_PB
            bne         @no
            tya
            sta         na,x
            lda         nt2
            sta         nb,x
            clc
            rts
@no:
            sec
            rts

; A literal node, .A/.Y.  OUT: .A its number (C = 1: none)
mk_lit:
            sta         mk_lo
            sty         mk_hi
            lda         #NK_LIT
            jmp         nd_new

; A stack cell's node, .A its slot (BEL s; $80 + j: ENT j)
mk_slt:
            sta         mk_lo
            lda         #NK_SLT
            jmp         nd_new

; ---- The operands a word takes: the top .A (1-3) as op_n (the deepest first): entries, and under them the cells
; below (the first entry taking them).  g_r the first entry taken (vs_n: none), g_cons2 the first entry's cells then
gather:
            sta         g_k
            lda         vs_n
            cmp         g_k
            bcc         :+
            lda         g_k
:
            sta         g_m
            sec
            lda         vs_n
            sbc         g_m
            sta         g_r
            sec
            lda         g_k
            sbc         g_m
            sta         g_ex
            clc
            adc         vs_cons
            sta         g_cons2
            ldx         #0                                  ; The cells below: BEL cons+ex-1 ... BEL cons
@bel:
            cpx         g_ex
            beq         @ents
            clc                                             ; (cons + ex - 1 - i)
            lda         vs_cons
            adc         g_ex
            sbc         #0
            stx         nt1
            sec
            sbc         nt1
            jsr         mk_slt
            sta         op_n,x
            inx
            bra         @bel
@ents:
            ldy         g_r                                 ; Then the entries
@ent:
            cpx         g_k
            beq         @done
            lda         vs_node,y
            sta         op_n,x
            inx
            iny
            bra         @ent
@done:
            lda         g_err
            rts

; Node .A reads no entry taken (g_r or after)?  C = 1 yes
ent_ok:                                                      ; (C = 1: yes)
            tay
            lda         g_r
            cmp         nent,y
            rts

; ---- The handlers (classify's)

; A literal (cl_val), a cell at an address (a VALUE's body) and i: an entry
h_lit:
            jsr         room
            lda         cl_val
            ldy         cl_val + 1
            jsr         mk_lit
            jmp         push_node
h_var:
            jsr         room
            lda         cl_val
            ldy         cl_val + 1
h_var2:
            sta         mk_lo
            sty         mk_hi
            lda         #NK_VAR
            jsr         nd_new
            jmp         push_node
h_i:
            jsr         room
            lda         #<loop_i
            ldy         #>loop_i
            bra         h_var2

; dup over: the top (or the one under it) again: the same node if it's a literal or a leaf (and reads no cell the
; first entry took), else its cell
h_dup:
            jsr         room
            lda         vs_n
            sec
            sbc         cl_par
            beq         @bel                                ; (Not an entry: a cell below)
            bcc         @bel
            dec
            tay
            ldx         vs_node,y
            lda         nk,x
            beq         @lit
            lda         nf,x
            and         #F_LEAF
            beq         :+
            tya
            bne         @lit
            lda         vs_cons
            beq         @lit
:
            tya
            ora         #$80
            jsr         mk_slt
            jmp         push_node
@lit:
            txa
            jmp         push_node
@bel:
            eor         #$FF                                ; (cons + (par - n))
            inc
            clc
            adc         vs_cons
            jsr         mk_slt
            jmp         push_node

; An entry: node .A, its code laid down at HERE
push_node:
            ldx         g_err
            beq         :+
            jmp         decline
:
            ldy         vs_n
            sta         vs_node,y
            lda         here
            sta         vs_slo,y
            lda         here + 1
            sta         vs_shi,y
            inc         vs_n
            stz         g_dry
            tya
            jsr         emit_entry
            jmp         h_ok

; swap: the top two entries the other way (the top's reads of the other its node instead), if the other reads no
; cell the first took (their code laid down again)
h_swap:
            lda         vs_n
            cmp         #2
            bcc         @no
            sbc         #2
            sta         g_r
            bne         :+
            lda         vs_cons
            bne         @no
:
            ldy         g_r
            lda         vs_node,y
            sta         sb_rep
            ldx         vs_node + 1,y
            jsr         subst
            bcs         @no
            tax
            ldy         g_r
            lda         vs_node,y
            pha
            txa
            sta         vs_node,y
            pla
            sta         vs_node + 1,y
            lda         vs_slo,y
            sta         g_start
            lda         vs_shi,y
            sta         g_start + 1
            lda         #$80
            sta         g_dry
            stz         g_err
            jsr         @two
            lda         g_err
            bne         @no
            jsr         rewind
            jsr         @two
            jmp         h_ok
@two:
            lda         g_r
            jsr         emit_entry
            ldy         g_r
            lda         here
            sta         vs_slo + 1,y
            lda         here + 1
            sta         vs_shi + 1,y
            lda         g_r
            inc
            jmp         emit_entry
@no:
            jmp         decline

; Node .X with its reads of ENT g_r node sb_rep instead.  OUT: .A the node (itself if it doesn't read it); C = 1:
; none left.  Keeps .X
subst:
            lda         g_r
            cmp         nent,x
            bcc         :+
            txa
            clc
            rts
:
            lda         nk,x
            cmp         #NK_SLT
            bne         :+
            lda         sb_rep
            clc
            rts
:
            phx                                         ; (Its first operand's ...
            lda         na,x
            tax
            jsr         subst
            plx
            bcs         @e0
            pha
            lda         nb,x                                ;   ... its second's: an op's, a comparison's)
            ldy         nk,x
            cpy         #NK_ALU
            beq         :+
            cpy         #NK_TST
            bne         @nb
            cmp         #N_ALL
            bcs         @nb
:
            phx
            tax
            jsr         subst
            plx
            bcs         @e1
@nb:
            sta         mk_b
            pla
            sta         mk_a
            lda         nlo,x
            sta         mk_lo
            lda         nhi,x
            sta         mk_hi
            lda         nk,x
            cmp         #NK_ALU
            bcs         @mk
            lda         #$FF                                ; (A read through an address: a table's its index +
            sta         mk_b                                ;   the table)
            lda         nhi,x
            cmp         #FM_ABSY
            bne         @mk
            lda         nb,x
            sta         mk_b
            lda         #A_ADC
            sta         mk_lo
            lda         #NK_ALU
            jsr         nd_new
            bcs         @e0
            sta         mk_a
            lda         #$FF
            sta         mk_b
            lda         nlo,x
            sta         mk_lo
@mk:
            lda         nk,x
            jmp         nd_new
@e1:
            pla
@e0:
            sec
            rts

; drop: an entry with no reads through an address gone (its cells taken still taken)
h_drop:
            ldy         vs_n
            beq         @no
            dey
            ldx         vs_node,y
            lda         nf,x
            and         #F_INDS
            bne         @no
            sty         vs_n
            lda         vs_slo,y
            sta         here
            lda         vs_shi,y
            sta         here + 1
            tya
            bne         @ok
            lda         vs_cons                             ; (The first: its cells taken)
            beq         @ok
            stz         g_dry
            jsr         e_adjx
            jsr         vs_reset
@ok:
            jmp         h_ok
@no:
            jmp         decline

; @ c@: the top's address read
h_fetch:
            lda         #1
            jsr         gather
            bne         @no
            lda         op_n
            ldy         cl_par
            jsr         mk_ind
            bcs         @no
            jmp         commit
@no:
            jmp         decline

; The cell (.Y 1) or byte (0) at address node .A: a literal's (VAR, BYT; not the I/O page), or IND (an offset of 0
; to 254 taken as its own).  OUT: .A the node; C = 1: none
mk_ind:
            sty         nt1
            ldy         #$FF
            sty         mk_b
            tax
            lda         nk,x
            bne         @add
            lda         nhi,x                               ; A literal
            cmp         #$FF
            bcs         @no
            sta         mk_hi
            lda         nlo,x
            sta         mk_lo
            lda         #NK_BYT
            ldy         nt1
            beq         :+
            lda         #NK_VAR
:
            jmp         nd_new
@add:
            stx         mk_a
            stz         mk_lo
            cmp         #NK_ALU
            bne         @ind
            lda         nlo,x
            cmp         #A_ADC
            bne         @ind
            ldy         nb,x
            lda         nk,y
            bne         @ind
            lda         nhi,y
            bne         @ind
            lda         nlo,y
            cmp         #255
            bcs         @ind
            sta         mk_lo
            lda         na,x
            sta         mk_a
@ind:
            lda         #NK_IND8
            clc
            adc         nt1
            jmp         nd_new
@no:
            sec
            rts

; The entries from g_r taken for one, node .A (g_cons2 the first's cells taken): its code laid down (tried dry first)
commit:
            pha
            jsr         ent_ok
            pla
            bcc         @no
            ldy         g_r
            sta         vs_node,y
            lda         here                                ; (Its start: the first taken's, or HERE)
            sta         g_start
            lda         here + 1
            sta         g_start + 1
            cpy         vs_n
            bcs         :+
            lda         vs_slo,y
            sta         g_start
            lda         vs_shi,y
            sta         g_start + 1
:
            lda         g_start
            sta         vs_slo,y
            lda         g_start + 1
            sta         vs_shi,y
            iny
            sty         vs_n
            lda         g_cons2
            sta         vs_cons
            lda         #$80
            sta         g_dry
            stz         g_err
            lda         g_r
            jsr         emit_entry
            lda         g_err
            bne         @no
            jsr         rewind
            lda         g_r
            jsr         emit_entry
            jmp         h_ok
@no:
            jmp         decline

; HERE back to g_start, code laid down from now on (not dry)
rewind:
            lda         g_start
            sta         here
            lda         g_start + 1
            sta         here + 1
            stz         g_dry
            rts

; + - and or xor: two taken for one
h_bin:
            lda         #2
            jsr         gather
            bne         h_no
            lda         cl_par
            ldx         op_n
            ldy         op_n + 1
            jsr         mk_alu
            bcs         h_no
            jmp         commit
h_no:
            jmp         decline

; 1+ 1- cell+ char+: the top + cl_par (signed)
h_addk:
            lda         #1
            jsr         gather
            bne         h_no
            lda         cl_par
            ldy         #0
            cmp         #$80
            bcc         :+
            dey
:
            jsr         mk_lit
            tay
            ldx         op_n
            lda         #A_ADC
            jsr         mk_alu
            bcs         h_no
            jmp         commit

; invert: the top XOR -1
h_inv:
            lda         #1
            jsr         gather
            bne         h_no
            lda         #$FF
            tay
            jsr         mk_lit
            tay
            ldx         op_n
            lda         #A_EOR
            jsr         mk_alu
            bcs         h_no
            jmp         commit

; Operation .A of nodes .X and .Y: folded (two literals), a literal on the right (+ and the logic's), an operand on
; the right if that keeps it made a byte at a time, x + a + b as x + (a + b), - a as + -a.  OUT: .A the node (C = 1:
; none)
mk_alu:
            sta         mk_lo
            stx         mk_a
            sty         mk_b
            lda         nk,x
            ora         nk,y
            bne         @not2
            lda         mk_lo                               ; Two literals: the result's
            cmp         #A_SBC
            beq         @sub
            ora         #$0D                                ; (The op, absolute: on nt3)
            sta         @lo
            sta         @hi
            lda         nlo,y
            sta         nt3
            lda         nhi,y
            sta         nt3 + 1
            clc
            lda         nlo,x
@lo:        ora         nt3
            pha
            lda         nhi,x
@hi:        ora         nt3 + 1
            tay
            pla
            jmp         mk_lit
@sub:
            sec
            lda         nlo,x
            sbc         nlo,y
            pha
            lda         nhi,x
            sbc         nhi,y
            tay
            pla
            jmp         mk_lit
@not2:
            lda         mk_lo
            cmp         #A_SBC
            bne         @comm
            lda         nk,y                                ; x - literal: x + -literal
            beq         @j1229
            jmp         @make
@j1229:
            sec
            lda         #0
            sbc         nlo,y
            pha
            lda         #0
            sbc         nhi,y
            tay
            pla
            jsr         mk_lit
            bcs         @fail
            sta         mk_b
            lda         #A_ADC
            sta         mk_lo
            ldx         mk_a
            ldy         mk_b
@comm:
            lda         nk,x                                ; A literal on the left: on the right
            beq         @swap
            lda         nf,y                                ; Not an operand on the right, but on the left
            and         #F_OPND
            bne         @plus
            lda         nf,x
            and         #F_OPND
            beq         @plus
@swap:
            stx         mk_b
            sty         mk_a
            ldx         mk_a
            ldy         mk_b
@plus:
            lda         mk_lo
            cmp         #A_ADC
            bne         @make
            lda         nk,y                                ; x + 0: x
            bne         @make
            lda         nlo,y
            ora         nhi,y
            bne         :+
            txa
            clc
            rts
:
            lda         nk,x                                ; (x + a) + b: x + (a + b)
            cmp         #NK_ALU
            bne         @make
            lda         nlo,x
            cmp         #A_ADC
            bne         @make
            phx
            lda         nb,x
            tax
            lda         nk,x
            plx
            cmp         #NK_LIT
            bne         @make
            phx
            lda         nb,x
            tax
            lda         #A_ADC
            jsr         mk_alu
            plx
            bcs         @fail
            tay
            lda         na,x
            tax
            lda         #A_ADC
            jmp         mk_alu
@make:
            lda         #NK_ALU
            jmp         nd_new
@fail:
            rts

; dup's literal copy and shifts, tests (more handlers)

; 2* cells 2/: shifted one (cl_par: NK_SHL, NK_SAR)
h_shift1:
            lda         #1
            jsr         gather
            bne         @no
            ldx         op_n
            lda         cl_par
            cmp         #NK_SAR
            beq         @sar
            lda         nk,x
            bne         @shl
            lda         nlo,x                               ; (A literal's)
            asl
            pha
            lda         nhi,x
            rol
            tay
            pla
            bra         @lit
@shl:
            cmp         #NK_SHL                             ; (x << n) << 1: x << n+1
            bne         @one
            lda         nlo,x
            cmp         #15
            bcs         @one
            inc
            sta         mk_lo
            lda         na,x
            sta         mk_a
            bra         @make
@sar:
            lda         nk,x
            bne         @one
            lda         nhi,x                               ; (A literal's)
            cmp         #$80
            ror
            tay
            lda         nlo,x
            ror
@lit:
            jsr         mk_lit
            bcs         @no
            jmp         commit
@one:
            stx         mk_a
            lda         #1
            sta         mk_lo
@make:
            lda         #$FF
            sta         mk_b
            lda         cl_par
            jsr         nd_new
            bcs         @no
            jmp         commit
@no:
            jmp         decline

; lshift rshift: by a literal 0-15 (cl_par: NK_SHL, NK_SHR)
h_shiftn:
            lda         #2
            jsr         gather
            bne         @no
            ldy         op_n + 1
            lda         nk,y
            bne         @no
            lda         nhi,y
            bne         @no
            lda         nlo,y
            cmp         #16
            bcs         @no
            sta         mk_lo
            ldx         op_n
            tay                                             ; (By 0: itself)
            bne         :+
            txa
            jmp         commit
:
            stx         mk_a
            lda         #$FF
            sta         mk_b
            lda         cl_par
            jsr         nd_new
            bcs         @no
            jmp         commit
@no:
            jmp         decline

; 0= 0<> 0<: a test of the top (cl_par: TC_*, + $80 the other way); 0= of a test that test the other way, 0<> it
h_tst1:
            lda         #1
            jsr         gather
            bne         @no
            ldx         op_n
            stx         mk_a
            lda         #$FF
            sta         mk_b
            lda         cl_par
            and         #$7F
            sta         mk_lo
            cmp         #TC_ZLT
            beq         @new
            lda         nk,x
            cmp         #NK_TST
            bne         @new
            lda         cl_par                              ; (A test: 0<> it; 0= it the other way)
            bmi         :+
            txa
            jmp         commit
:
            lda         na,x
            sta         mk_a
            lda         nb,x
            sta         mk_b
            lda         nlo,x
            sta         mk_lo
            lda         nhi,x
            eor         #1
            bra         @make
@new:
            lda         cl_par
            asl
            lda         #0
            rol
@make:
            sta         mk_hi
            lda         #NK_TST
            jsr         nd_new
            bcs         @no
            jmp         commit
@no:
            jmp         decline

; = <> < > u< u>: a test of two (cl_par: TC_*, + $80 the other way)
h_tst2:
            lda         #2
            jsr         gather
            bne         @no
            lda         op_n
            sta         mk_a
            lda         op_n + 1
            sta         mk_b
            lda         cl_par
            and         #$7F
            sta         mk_lo
            lda         cl_par
            asl
            lda         #0
            rol
            sta         mk_hi
            lda         #NK_TST
            jsr         nd_new
            bcs         @no
            jmp         commit
@no:
            jmp         decline

; ! c! +!: the second stored at the top's address (cl_par: 1, 0, 2)
h_store:
            lda         vs_n                                ; (The address an entry)
            beq         @no
            lda         #2
            jsr         gather
            bne         @no
            lda         op_n
            jsr         ent_ok
            bcc         @no
            lda         op_n + 1
            jsr         ent_ok
            bcc         @no
            lda         #$FF                                ; The address: a cell's or a byte's (VAR, BYT, IND);
            sta         st_mat                              ;   not addressable, made into tmp2 first (st_mat)
            ldy         cl_par
            beq         :+
            ldy         #1
:
            lda         op_n + 1
            jsr         mk_ind
            bcs         @no
            sta         st_ad
            tax
            lda         nk,x
            cmp         #NK_IND8
            bcc         @go
            lda         nhi,x
            cmp         #FM_NONE
            bne         @go
            lda         na,x
            sta         st_mat
            lda         #N_T2
            sta         mk_a
            lda         nlo,x
            sta         mk_lo
            lda         nk,x
            jsr         nd_new
            bcs         @no
            sta         st_ad
@go:
            jsr         taken
            lda         #$80
            sta         g_dry
            stz         g_err
            jsr         emit_store
            lda         g_err
            bne         @no
            jsr         rewind
            jsr         emit_store
            jsr         vs_reset
            jmp         h_ok
@no:
            jmp         decline

; The operands taken (gather's): the entries from g_r gone, the code from g_start
taken:
            lda         here
            sta         g_start
            lda         here + 1
            sta         g_start + 1
            ldy         g_r
            cpy         vs_n
            bcs         :+
            lda         vs_slo,y
            sta         g_start
            lda         vs_shi,y
            sta         g_start + 1
:
            sty         vs_n
            lda         g_cons2
            sta         vs_cons
            rts

; The stack pointer moved for the operands taken, g_cur where it is then
consume:
            lda         #N_T1
            sta         g_tfree
            stz         fix_n
            lda         g_r
            bne         :+
            lda         g_cons2
            sta         g_cur
            jmp         e_adjx
:
            sec
            lda         g_cons2
            sbc         g_r
            sta         g_cur
            rts

; A store's code: the value (op_n) into tmp if it must be, the address into tmp2 (st_mat), then each byte
emit_store:
            jsr         consume
            ldx         op_n
            stx         st_v
            ldy         st_ad
            lda         nk,y
            cmp         #NK_IND8
            bcc         @abs
@leaf:
            lda         nf,x                                ; (Through a pointer or a table: a leaf)
            and         #F_LEAF
            bne         @vok
            bra         @vt
@abs:
            lda         cl_par                              ; (At an address: c! and ! any made a byte at a time)
            cmp         #2
            beq         @leaf
            lda         nf,x
            and         #F_PB
            bne         @vok
@vt:
            lda         #N_T1
            jsr         gen_into
            lda         #N_T1
            sta         st_v
@vok:
            lda         st_mat
            bmi         :+
            tax
            lda         #N_T2
            jsr         gen_into
:
            ldx         st_ad
            jsr         setup
            ldx         st_v
            jsr         setup
            lda         cl_par
            cmp         #2
            beq         @plus
            jsr         emit_lo
            ldx         st_ad
            lda         #A_STA
            jsr         opx
            lda         cl_par
            beq         @done
            ldx         st_v
            lda         nf,x
            and         #F_8
            beq         @hv
            lda         #1
            sta         g_hib
            ldx         st_ad
            lda         nk,x
            cmp         #NK_IND8
            bcs         :+
            jmp         e_stz
:
            lda         #$A9                                ; (lda #0)
            ldy         #0
            jsr         eb2
            bra         @sth
@hv:
            lda         nk,x                                ; (A literal's high byte the same as its low)
            bne         :+
            lda         nlo,x
            cmp         nhi,x
            beq         @sth
:
            jsr         emit_hi
@sth:
            lda         #1
            sta         g_hib
            ldx         st_ad
            lda         #A_STA
            jmp         opx
@done:
            rts
@plus:
            lda         nk,x                                ; 1 at an address: inc a; bne; inc a+1
            bne         @add
            lda         nlo,x
            cmp         #1
            bne         @add
            lda         nhi,x
            bne         @add
            ldx         st_ad
            lda         nk,x
            cmp         #NK_VAR
            bne         @add
            lda         #1
            sta         g_hib
            jsr         desc
            lda         #3
            ldy         d_mode
            cpy         #M_ZP
            bne         :+
            lda         #2
:
            pha
            stz         g_hib
            jsr         @inc
            pla
            tay
            lda         #OP_BNE
            jsr         eb2
            lda         #1
            sta         g_hib
@inc:
            jsr         desc
            lda         #$E6                                ; (inc zp, or $EE inc abs)
            ldy         d_mode
            cpy         #M_ZP
            beq         :+
            lda         #$EE
:
            jmp         e_op2
@add:
            lda         #OP_CLC_
            jsr         eb
            stz         g_hib
            jsr         @byte
            lda         #1
            sta         g_hib
@byte:
            ldx         st_ad
            lda         #A_LDA
            jsr         opx
            ldx         st_v
            lda         #A_ADC
            jsr         opx
            ldx         st_ad
            lda         #A_STA
            jmp         opx

; move cmove cmove>: a literal count under 256 (cl_par: 0, 1, 2)
h_move:
            ldy         vs_n
            beq         @no
            dey
            ldx         vs_node,y
            lda         nk,x
            bne         @no
            lda         nhi,x
            bne         @no
            lda         nlo,x
            cmp         #129                                ; (1-128: a loop on .Y)
            bcs         @no
            sta         mv_n
            lda         #3
            jsr         gather
            bne         @no
            lda         op_n
            jsr         ent_ok
            bcc         @no
            lda         op_n + 1
            jsr         ent_ok
            bcc         @no
            jsr         taken
            lda         #$80
            sta         g_dry
            stz         g_err
            jsr         emit_move
            lda         g_err
            bne         @no
            jsr         rewind
            jsr         emit_move
            jsr         vs_reset
            jmp         h_ok
@no:
            jmp         decline

; A move's code: to (op_n + 1) into w2, from (op_n) into w (made in tmp first if it reads through an address
; but its own way), a literal's address in the loop's instructions instead (abs,y); then the loop (a count of 1
; to 128: 4 or 2 bytes a pass when the count allows, its direction move's by the way they lie)
emit_move:
            jsr         consume
            lda         mv_n
            bne         :+
            rts
:
            ldy         #4                                  ; (The bytes a pass)
            and         #3
            beq         :+
            ldy         #2
            and         #1
            beq         :+
            ldy         #1
:
            sty         mv_k
            ldx         op_n + 1
            stx         mv_d
            lda         nk,x
            beq         :+
            lda         #N_W2
            jsr         gen_into
:
            ldx         op_n
            stx         mv_s
            lda         nk,x
            beq         @dir
            lda         nf,x
            and         #F_INDS
            beq         @sw
            cmp         #F_IND                              ; (A read through an address it makes with none)
            bne         @st
            lda         nk,x
            cmp         #NK_IND8
            bcc         @st
            cmp         #NK_ALU
            bcs         @st
            lda         nhi,x
            cmp         #FM_NONE
            bne         @st
            ldy         na,x
            lda         nf,y
            and         #F_INDS
            bne         @st
@sw:
            lda         #N_W
            jsr         gen_into
            bra         @dir
@st:
            lda         #N_T1
            jsr         gen_into
            ldx         #N_T1
            lda         #w
            jsr         @val
@dir:
            lda         #5                                  ; (Each byte's code: lda, sta (3 for abs,y, else 2);
            ldx         mv_s                                ;   dey or iny)
            ldy         nk,x
            bne         :+
            inc
:
            ldx         mv_d
            ldy         nk,x
            bne         :+
            inc
:
            sta         mv_bl
            lda         cl_par                              ; The loop: move's, by the way they lie; cmove's up;
            beq         @move                               ;   cmove>'s down
            dec         a
            bne         @down
            jmp         @up
@move:
            ldx         mv_d
            ldy         mv_s
            lda         nk,x
            ora         nk,y
            bne         @rt
            lda         nlo,x                               ; (Two literals: up if to is below from)
            cmp         nlo,y
            lda         nhi,x
            sbc         nhi,y
            bcs         @down
            jmp         @up
@rt:                                                        ; (lda to; cmp from; lda to+1; sbc from+1; bcc up;
            stz         g_hib                               ;   down; bra past up; up)
            lda         #$A9
            jsr         @to
            lda         #$C9
            jsr         @from
            inc         g_hib
            lda         #$A9
            jsr         @to
            lda         #$E9
            jsr         @from
            jsr         @dlen
            clc
            adc         #2
            tay
            lda         #OP_BCC_
            jsr         eb2
            jsr         @down
            jsr         @ulen
            tay
            lda         #OP_BRA
            jsr         eb2
            jmp         @up
@down:                                                      ; (ldy #n-1; k times: lda from,y; sta to,y; dey; and
            lda         #OP_LDY_IMM                         ;   bpl back if more passes)
            ldy         mv_n
            dey
            jsr         eb2
            lda         #OP_DEY
            jsr         @pass
            lda         mv_n
            cmp         mv_k
            beq         @done
            jsr         @body
            eor         #$FF
            dec
            tay
            lda         #OP_BPL_
            jmp         eb2
@up:                                                        ; (ldy #0; k times: lda from,y; sta to,y; iny; and
            lda         #OP_LDY_IMM                         ;   cpy #n; bne back if more passes)
            ldy         #0
            jsr         eb2
            lda         #OP_INY
            jsr         @pass
            lda         mv_n
            cmp         mv_k
            beq         @done
            lda         #OP_CPY_IMM
            ldy         mv_n
            jsr         eb2
            jsr         @body
            eor         #$FF
            sec
            sbc         #3
            tay
            lda         #OP_BNE
            jmp         eb2
@done:
            rts
; (A pass: mv_k bytes, .A after each)
@pass:
            pha
            lda         mv_k
            sta         nt1
@byte:
            ldx         mv_s
            lda         #$B9                                ; (lda abs,y)
            ldy         #OP_LDA_INDY
            jsr         @op
            ldx         mv_d
            lda         #$99                                ; (sta abs,y)
            ldy         #OP_STA_INDY
            jsr         @op
            pla
            pha
            jsr         eb
            dec         nt1
            bne         @byte
            pla
            rts
; (Node .X's: .A for a literal, abs,y; else .Y, its pointer)
@op:
            phy
            ldy         nk,x
            bne         :+
            ply
            jsr         eb
            lda         nlo,x
            ldy         nhi,x
            jmp         eb2
:
            pla
            ldy         #w
            cpx         mv_s
            beq         :+
            ldy         #w2
:
            jmp         eb2
; (A pass's code: .A)
@body:
            lda         #0
            ldy         mv_k
:
            clc
            adc         mv_bl
            dey
            bne         :-
            rts
; (The down loop's code: .A; the up loop's)
@dlen:
            jsr         @body
            clc
            adc         #2
            ldy         mv_n
            cpy         mv_k
            beq         :+
            clc
            adc         #2
:
            rts
@ulen:
            jsr         @body
            clc
            adc         #2
            ldy         mv_n
            cpy         mv_k
            beq         :+
            clc
            adc         #4
:
            rts
; (Instruction .A (immediate) on to's byte g_hib (w2's, or its literal's); from's (w's))
@to:
            ldx         mv_d
            ldy         #w2
            bra         :+
@from:
            ldx         mv_s
            ldy         #w
:
            pha
            lda         nk,x
            bne         :+
            pla
            jsr         eb
            lda         nlo,x
            ldy         g_hib
            beq         @lo
            lda         nhi,x
@lo:
            jmp         eb
:
            pla
            sec
            sbc         #4                                  ; (The zero page's)
            jsr         eb
            tya
            clc
            adc         g_hib
            jmp         eb
@val:
            sta         mv_z
            jsr         emit_lo
            lda         #OP_STA_ZP
            ldy         mv_z
            jsr         eb2
            lda         nf,x
            and         #F_8
            beq         :+
            lda         #OP_STZ_ZP
            ldy         mv_z
            iny
            jmp         eb2
:
            jsr         emit_hi
            lda         #OP_STA_ZP
            ldy         mv_z
            iny
            jmp         eb2

; ---- A test (the core's comp_test, until: the peephole's CT_LIB, tmp2 its kind) of the top entry, HERE at its
; start: its code, a branch past the jmp after it when it's true (CT_INV: false); or, if it can't be made, the entry
; pushed and the core's test of the top
nat_test:
            lda         tmp2
            and         #CT_INV
            cmp         #CT_INV
            lda         #0
            rol
            eor         #1
            sta         g_tsense
            lda         vs_n
            beq         @plain
            dec
            sta         g_j
            lda         #$80
            sta         g_dry
            stz         g_err
            jsr         emit_tst
            lda         g_err
            bne         @push
            stz         g_dry
            jsr         emit_tst
            bra         @done
@push:
            stz         g_dry
            lda         g_j
            jsr         emit_entry
@plain:
            stz         g_dry
            ldy         #0
:
            lda         plain_tst,y
            jsr         eb
            iny
            cpy         #5
            bne         :-
            lda         #OP_BEQ_
            ldy         g_tsense
            beq         :+
            lda         #OP_BNE
:
            ldy         #3
            jsr         eb2
@done:
            jsr         vs_reset
            ldx         sv_x
            rts

plain_tst:  .byte       OP_INX, OP_LDA_ZPX, dlo - 1, OP_ORA_ZPX, dhi - 1

emit_tst:
            lda         #N_T1
            sta         g_tfree
            stz         fix_n
            lda         g_j
            bne         :+
            lda         vs_cons
            sta         g_cur
            jsr         e_adjx
            bra         @go
:
            sec
            lda         vs_cons
            sbc         g_j
            sta         g_cur
@go:
            ldy         g_j
            ldx         vs_node,y
            lda         #3
            ldy         g_tsense
            jmp         test_wrap

; ---- Laying code down

; .A laid down at HERE (or counted: dry).  Keeps .X, .Y
eb:
            bit         g_dry
            bmi         :+
            jmp         ccomma_a
:
            inc         g_len
            rts

; .A then .Y laid down.  Keeps .X
eb2:
            jsr         eb
            tya
            jmp         eb

; The stack pointer moved .A cells (signed): inx or dex each.  Keeps .X
e_adjx:
            tay
            beq         @done
            bmi         @dex
:
            lda         #OP_INX
            jsr         eb
            dey
            bne         :-
            rts
@dex:
            lda         #OP_DEX
            jsr         eb
            iny
            bne         @dex
@done:
            rts

; Instruction .A (group one's aaa << 5) on node .X's byte g_hib.  Keeps .X
opx:
            pha
            jsr         desc
            pla
; The same on the operand desc made (d_*): ldy #d_pre first, if it has one.  Keeps .X
e_op:
            pha
            lda         d_pre
            bmi         :+
            tay
            lda         #OP_LDY_IMM
            jsr         eb2
:
            pla
            ldy         d_mode
            ora         modebits,y
; Opcode .A and the operand's byte or bytes.  Keeps .X
e_op2:
            jsr         eb
            lda         d_lo
            jsr         eb
            lda         d_mode
            cmp         #M_ABS
            beq         :+
            cmp         #M_ABSY
            bne         @done
:
            lda         d_hi
            jmp         eb
@done:
            rts

modebits:   .byte       $09, $05, $0D, $15, $12, $11, $19

; stz on node .X's byte g_hib (a zero page's, a stack cell's or an address's).  Keeps .X
e_stz:
            jsr         desc
            lda         #OP_STZ_ZPX
            ldy         d_mode
            cpy         #M_ZPX
            beq         e_op2
            lda         #OP_STZ_ZP
            cpy         #M_ZP
            beq         e_op2
            lda         #OP_STZ_ABS
            bra         e_op2

; Node .X's byte g_hib as an operand: d_mode, d_lo, d_hi, d_pre.  Keeps .X
desc:
            lda         #$FF
            sta         d_pre
            lda         nk,x
            beq         @lit
            cmp         #NK_SLT
            bne         @j2010
            jmp         @slt
@j2010:
            bcc         @var
            cmp         #NK_TMP
            bne         @j2013
            jmp         @tmp
@j2013:
            ldy         nhi,x                               ; A read through an address
            cpy         #FM_ABSY
            beq         @absy
            cmp         #NK_IND16
            beq         @w16
            lda         g_hib                               ; (A byte through w)
            bne         @zero
            lda         nlo,x
@wk:
            beq         @ind0
            sta         d_pre
            lda         #w
            sta         d_lo
            lda         #M_INDY
            sta         d_mode
            rts
@w16:
            lda         nlo,x                               ; (A cell through w: its offset, + 1 for its high
            clc                                             ;   byte)
            adc         g_hib
            bra         @wk
@ind0:
            lda         #w
            sta         d_lo
            lda         #M_IND
            sta         d_mode
            rts
@absy:
            cmp         #NK_IND8                            ; (A table: its address, + 1 for a cell's high byte)
            bne         :+
            lda         g_hib
            bne         @zero
:
            ldy         nb,x
            clc
            lda         nlo,y
            adc         g_hib
            sta         d_lo
            lda         nhi,y
            adc         #0
            sta         d_hi
            lda         #M_ABSY
            sta         d_mode
            rts
@zero:
            stz         d_lo
            lda         #M_IMM
            sta         d_mode
            rts
@lit:
            lda         nlo,x
            ldy         g_hib
            beq         :+
            lda         nhi,x
:
            sta         d_lo
            lda         #M_IMM
            sta         d_mode
            rts
@var:
            cmp         #NK_BYT                             ; (A byte's high byte: 0)
            bne         :+
            lda         g_hib
            bne         @zero
:
            clc
            lda         nlo,x
            adc         g_hib
            sta         d_lo
            lda         nhi,x
            adc         #0
            sta         d_hi
            bne         :+
            lda         #M_ZP
            sta         d_mode
            rts
:
            lda         #M_ABS
            sta         d_mode
            rts
@slt:
            lda         nlo,x                               ; (Its position, less the pointer's: on dlo or dhi)
            bpl         @pos
            and         #$7F
            sta         dsc
            clc
            lda         vs_cons
            sbc         dsc
@pos:
            sec
            sbc         g_cur
            clc
            adc         #dlo
            ldy         g_hib
            beq         :+
            clc
            adc         #dhi - dlo
:
            sta         d_lo
            lda         #M_ZPX
            sta         d_mode
            rts
@tmp:
            lda         nlo,x
            clc
            adc         g_hib
            sta         d_lo
            lda         #M_ZP
            sta         d_mode
            rts

; The setup node .X's bytes need: its read through an address, if it has one (w set, or .Y a table's index).  Keeps
; .X
setup:
            lda         nf,x
            and         #F_INDS
            beq         @done
            lda         nk,x
            cmp         #NK_ALU
            bne         @j2133
            jmp         @alu
@j2133:
            cmp         #NK_IND8
            bcc         @done
            cmp         #NK_ALU
            bcs         @done
            lda         nhi,x
            cmp         #FM_ABSY
            beq         @absy
            cmp         #FM_W2
            beq         @w2
            phx                                             ; A leaf into w
            lda         na,x
            tax
            stz         g_hib
            jsr         @to_w
            lda         #1
            sta         g_hib
            jsr         desc
            lda         d_mode
            bne         :+
            lda         d_lo
            bne         :+
            lda         #OP_STZ_ZP
            ldy         #w + 1
            jsr         eb2
            plx
            rts
:
            jsr         @to_w
            plx
@done:
            rts
@to_w:
            lda         #A_LDA
            jsr         opx
@sta_w:
            lda         #OP_STA_ZP
            ldy         g_hib
            beq         :+
            ldy         #w + 1
            jmp         eb2
:
            ldy         #w
            jmp         eb2
@w2:
            phx                                             ; Two leaves added into w
            ldy         na,x
            lda         na,y
            pha
            lda         nb,y
            pha
            lda         #OP_CLC_
            jsr         eb
            stz         g_hib
            jsr         @pair
            lda         #1
            sta         g_hib
            jsr         @pair
            pla
            pla
            plx
            rts
@pair:
            tsx                                             ; (The two: on the stack, under the return address)
            lda         $0103,x
            pha
            lda         $0104,x
            tax
            lda         #A_LDA
            jsr         opx
            plx
            lda         #A_ADC
            jsr         opx
            jmp         @sta_w
@absy:
            phx                                             ; A table's index into .Y
            lda         na,x
            tax
            jsr         emit_lo
            plx
            lda         #OP_TAY
            jmp         eb
@alu:
            phx
            lda         na,x
            tax
            jsr         setup
            plx
            phx
            lda         nb,x
            tax
            jsr         setup
            plx
            rts

; Node .X's low byte (emit_lo) or high (emit_hi) into .A (its setup done).  Keeps .X
emit_lo:
            stz         g_hib
            bra         emit_b
emit_hi:
            lda         #1
            sta         g_hib
emit_b:
            lda         nf,x
            and         #F_OPND
            beq         @alu
            lda         #A_LDA
            jmp         opx
@alu:
            phx
            lda         na,x
            tax
            jsr         emit_b
            plx
            lda         g_hib
            bne         @op
            lda         nlo,x
            cmp         #A_ADC
            bne         :+
            lda         #OP_CLC_
            jsr         eb
            bra         @op
:
            cmp         #A_SBC
            bne         @op
            lda         #OP_SEC_
            jsr         eb
@op:
            phx
            ldy         nlo,x
            lda         nb,x
            tax
            tya
            jsr         opx
            plx
            rts

; sta (or stz) on the destination g_d's byte g_hib.  Keeps .X
st_d:
            phx
            ldx         g_d
            lda         #A_STA
            jsr         opx
            plx
            rts
stz_d:
            phx
            ldx         g_d
            jsr         e_stz
            plx
            rts

; Node .X's value into node .A (a temp, or the entry's cell).  Keeps .X
gen_into:
            ldy         g_d
            phy
            sta         g_d
            jsr         gen_to
            ply
            sty         g_d
            rts

; Node .X's value into g_d (a temp: the temps from it on free for it).  Keeps .X
gen_to:
            lda         g_tfree
            pha
            ldy         g_d
            cpy         #N_T3 + 1                           ; (w, w2: not the temps')
            bcs         :+
            lda         nk,y
            cmp         #NK_TMP
            bne         :+
            sty         g_tfree
:
            jsr         @gen
            pla
            sta         g_tfree
            rts
@gen:
            lda         nf,x                                ; Made a byte at a time
            and         #F_PB
            beq         @np
            jsr         setup
            jsr         emit_lo
            jsr         st_d
@hi:
            lda         nf,x
            and         #F_8
            beq         :+
            lda         #1
            sta         g_hib
            jmp         stz_d
:
            jsr         emit_hi
            jmp         st_d
@np:
            lda         nk,x                                ; A test: its flag
            cmp         #NK_TST
            bne         @acc
            lda         #4
            ldy         #1
            jsr         test_wrap
            ldy         #0
:
            lda         flag_code,y
            jsr         eb
            iny
            cpy         #6
            bne         :-
            stz         g_hib
            jsr         st_d
            lda         #1
            sta         g_hib
            jmp         st_d
@acc:
            ldy         g_d                                 ; Else made in a temp: the destination, or the first
            lda         nk,y                                ;   free one, then copied
            cmp         #NK_TMP
            beq         gen_acc
            lda         g_tfree
            cmp         #N_T3 + 1
            bcs         gen_err
            lda         g_d
            pha
            lda         g_tfree
            sta         g_d
            jsr         gen_to
            pla
            sta         g_d
            phx
            ldy         g_tfree
            ldx         g_tfree
            jsr         emit_lo
            plx
            jsr         st_d
            lda         nf,x
            and         #F_8
            beq         :+
            lda         #1
            sta         g_hib
            jmp         stz_d
:
            phx
            ldx         g_tfree
            jsr         emit_hi
            plx
            jmp         st_d

gen_err:
            lda         #1
            sta         g_err
            rts

flag_code:  .byte       $A9, 0, OP_BRA, 2, $A9, $FF         ; (F: lda #0; bra; T: lda #-1)

; Node .X made in temp g_d (not made a byte at a time): an op, a shift, a read through an address not addressable
gen_acc:
            lda         nk,x
            cmp         #NK_ALU
            bne         @j2390
            jmp         @alu
@j2390:
            cmp         #NK_IND8
            bne         @j2392
            jmp         @ind
@j2392:
            cmp         #NK_IND16
            bne         @j2394
            jmp         @ind
@j2394:
            cmp         #NK_SHL
            bcc         gen_err
            cmp         #NK_TST
            bcs         gen_err
            phx                                             ; A shift: its operand in the temp first
            lda         na,x
            tax
            jsr         gen_to
            plx
            ldy         g_d
            lda         nlo,y
            sta         nt5                                 ; (The temp's address)
            lda         nlo,x
            sta         nt6                                 ; (The bits)
            lda         nk,x
            cmp         #NK_SAR
            bne         @j2411
            jmp         @sar
@j2411:
            cmp         #NK_SHL
            bne         @shr
            lda         nt6
            cmp         #8
            bcc         @shl1
            lda         #OP_LDA_ZP                          ; (8 or more: a byte up)
            ldy         nt5
            jsr         eb2
            lda         #OP_STA_ZP
            iny
            jsr         eb2
            lda         #OP_STZ_ZP
            ldy         nt5
            jsr         eb2
            sec
            lda         nt6
            sbc         #8
            sta         nt6
@shl1:
            ldy         nt6
            bne         @j2432
            jmp         @done
@j2432:
            lda         #OP_ASL_ZP
            ldy         nt5
            jsr         eb2
            lda         #OP_ROL_ZP
            iny
            jsr         eb2
            dec         nt6
            bra         @shl1
@shr:
            lda         nt6
            cmp         #8
            bcc         @shr1
            lda         #OP_LDA_ZP                          ; (8 or more: a byte down)
            ldy         nt5
            iny
            jsr         eb2
            lda         #OP_STA_ZP
            ldy         nt5
            jsr         eb2
            lda         #OP_STZ_ZP
            iny
            jsr         eb2
            sec
            lda         nt6
            sbc         #8
            sta         nt6
@shr1:
            ldy         nt6
            beq         @done
            lda         nf,x
            and         #F_8
            bne         :+
            lda         #OP_LSR_ZP
            ldy         nt5
            iny
            jsr         eb2
            lda         #OP_ROR_ZP
            bra         :++
:
            lda         #OP_LSR_ZP
:
            ldy         nt5
            jsr         eb2
            dec         nt6
            bra         @shr1
@sar:
            lda         #OP_LDA_ZP
            ldy         nt5
            iny
            jsr         eb2
            lda         #OP_CMP_IMM_
            ldy         #$80
            jsr         eb2
            lda         #OP_ROR_ZP
            ldy         nt5
            iny
            jsr         eb2
            lda         #OP_ROR_ZP
            ldy         nt5
            jmp         eb2
@done:
            rts
@ind:
            phx                                             ; A read through an address: the address in the temp,
            lda         na,x                                ;   then read through it
            tax
            jsr         gen_to
            plx
            ldy         g_d
            lda         nlo,y
            sta         nt5
            lda         nk,x
            cmp         #NK_IND8
            bne         @i16
            lda         nlo,x                               ; (ldy #k; lda (t),y; sta t; stz t+1)
            beq         :+
            tay
            lda         #OP_LDY_IMM
            jsr         eb2
            lda         #OP_LDA_INDY
            bra         :++
:
            lda         #OP_LDA_IND
:
            ldy         nt5
            jsr         eb2
            lda         #OP_STA_ZP
            ldy         nt5
            jsr         eb2
            lda         #OP_STZ_ZP
            iny
            jmp         eb2
@i16:
            ldy         nlo,x                               ; (ldy #k+1; lda (t),y; pha; dey; lda (t),y; sta t;
            iny                                             ;   pla; sta t+1)
            lda         #OP_LDY_IMM
            jsr         eb2
            lda         #OP_LDA_INDY
            ldy         nt5
            jsr         eb2
            lda         #OP_PHA
            jsr         eb
            lda         #OP_DEY
            jsr         eb
            lda         #OP_LDA_INDY
            ldy         nt5
            jsr         eb2
            lda         #OP_STA_ZP
            ldy         nt5
            jsr         eb2
            lda         #OP_PLA
            jsr         eb
            lda         #OP_STA_ZP
            ldy         nt5
            iny
            jmp         eb2
@alu:
            phx                                             ; An op: the first in the temp ...
            lda         na,x
            tax
            jsr         gen_to
            plx
            ldy         nb,x
            lda         nf,y
            and         #F_OPND
            beq         @r2
            phx                                             ;   ... the second an operand (its setup) ...
            tya
            tax
            jsr         setup
            plx
            ldy         nb,x
            bra         @op
@r2:
            ldy         g_d                                 ;   ... or made in the next temp (w, w2: the first
            tya                                             ;   free one)
            cmp         #N_W
            bcc         :+
            lda         g_tfree
            dec
:
            inc
            cmp         #N_T3 + 1
            bcc         @j2569
            jmp         gen_err
@j2569:
            pha
            phy
            sta         g_d
            phx
            lda         nb,x
            tax
            jsr         gen_to
            plx
            pla
            sta         g_d
            ply
@op:
            sty         nt5
            stz         g_hib
            jsr         @one
            lda         nf,x
            and         #F_8
            beq         :+
            lda         #1
            sta         g_hib
            jmp         stz_d
:
            lda         #1
            sta         g_hib
@one:
            phx
            ldx         g_d
            lda         #A_LDA
            jsr         opx
            plx
            lda         g_hib
            bne         :++
            lda         nlo,x
            cmp         #A_ADC
            bne         :+
            lda         #OP_CLC_
            jsr         eb
            bra         :++
:
            cmp         #A_SBC
            bne         :+
            lda         #OP_SEC_
            jsr         eb
:
            phx
            ldy         nlo,x
            ldx         nt5
            tya
            jsr         opx
            plx
            jmp         st_d

; ---- Tests

; A branch, .A, to .Y's place (0 false: the test's end; 1 true: its end + g_c), to be fixed.  Keeps .X
br:
            jsr         eb
            phx
            ldx         fix_n
            cpx         #FIX_MAX
            bcs         @err
            tya
            sta         fix_t,x
            lda         here
            sta         fix_lo,x
            lda         here + 1
            sta         fix_hi,x
            inc         fix_n
            plx
            lda         #0
            jmp         eb
@err:
            plx
            lda         #1
            sta         g_err
            lda         #0
            jmp         eb

; Node .X's test (.Y 1: a branch to true when it's true; 0: when it isn't), true g_c (.A) bytes past its end, its
; branches fixed.  Keeps .X
test_wrap:
            sty         nt7
            tay
            lda         g_c
            pha
            lda         fix_base
            pha
            lda         g_len
            pha
            sty         g_c
            lda         fix_n
            sta         fix_base
            phx
            lda         nt7
            jsr         emit_test
            plx
            pla                                             ; (Not too long for its branches)
            sec
            eor         #$FF
            adc         g_len
            clc
            adc         g_c
            cmp         #120
            bcc         :+
            lda         #1
            sta         g_err
:
            bit         g_dry
            bmi         @dry
            ldy         fix_base
@fix:
            cpy         fix_n
            beq         @dry
            lda         fix_lo,y                            ; (offset = place - (its address + 1))
            sta         w3
            lda         fix_hi,y
            sta         w3 + 1
            lda         fix_t,y
            beq         :+
            lda         g_c
:
            clc
            adc         here
            clc
            sbc         w3
            jsr         nat_poke
            iny
            bra         @fix
@dry:
            lda         fix_base
            sta         fix_n
            pla
            sta         fix_base
            pla
            sta         g_c
            rts

; Node .X's test, .A as test_wrap's .Y (g_sense)
emit_test:
            sta         g_sense
            lda         nk,x
            cmp         #NK_ALU                             ; (OR of two, one a flag; AND of two flags: two tests)
            bne         @nalu
            lda         nlo,x
            cmp         #A_ORA
            beq         @or
            cmp         #A_AND
            bne         @plain
            jsr         flags2
            bcc         @plain
            lda         #0
            jmp         test_andor
@or:
            ldy         na,x
            jsr         flagy
            bcs         :+
            ldy         nb,x
            jsr         flagy
            bcc         @plain
:
            lda         #1
            jmp         test_andor
@plain:
            jmp         test_nz
@nalu:
            cmp         #NK_TST
            beq         :+
            jmp         test_nz
:
            lda         nhi,x                               ; (A test the other way)
            eor         g_sense
            sta         g_sense
            lda         nlo,x
            beq         @nz
            cmp         #TC_ZLT
            beq         @zlt
            jmp         test_cmp
@nz:
            lda         na,x
            tax
            jmp         test_nz
@zlt:
            lda         na,x
            tax
            jmp         test_zlt

; Node .X, OR (.A 1) or AND (0) of two, tested (g_sense) as two: the first's branch to past the second's code or
; to true, then the second's.  Keeps .X
test_andor:
            ldy         g_sense
            phy
            pha
            phx
            lda         nb,x
            tax
            lda         g_c
            jsr         tlen                                ; (The second's length)
            plx
            ply
            sty         nt1                                 ; (The first's sense: OR's 1, AND's 0)
            ply
            sty         nt2
            cpy         nt1                                 ; (Its place: past the second, and to true if the
            bne         :+                                  ;   senses are the same)
            clc
            adc         g_c
:
            phy
            ldy         nt1
            phx
            pha
            lda         na,x
            tax
            pla
            jsr         test_wrap
            plx
            ply
            phx
            lda         nb,x
            tax
            lda         g_c
            jsr         test_wrap
            plx
            rts

; Node .Y a flag (0 or -1: a test, or OR or AND of two flags)?  C = 1 yes.  Keeps .X
flagy:
            lda         nk,y
            cmp         #NK_TST
            beq         @yes
            cmp         #NK_ALU
            bne         @no
            lda         nlo,y
            cmp         #A_ORA
            beq         :+
            cmp         #A_AND
            bne         @no
:
            phx
            tya
            tax
            jsr         flags2
            plx
            rts
@yes:
            sec
            rts
@no:
            clc
            rts
; Node .X's two flags?  C = 1 yes.  Keeps .X
flags2:
            ldy         na,x
            jsr         flagy
            bcc         :+
            ldy         nb,x
            jmp         flagy
:
            rts

; Node .X's test (test_wrap's: .A, .Y) measured, nothing laid down: .A its length.  Keeps .X
tlen:
            sta         tl_c
            sty         tl_s
            lda         g_dry
            pha
            lda         g_len
            pha
            lda         #$80
            sta         g_dry
            stz         g_len
            lda         tl_c
            ldy         tl_s
            jsr         test_wrap
            lda         g_len
            sta         tl_c
            pla
            sta         g_len
            pla
            sta         g_dry
            lda         tl_c
            rts

; Value .X not 0 (g_sense)
test_nz:
            lda         nf,x
            and         #F_PB
            beq         @np
            jsr         setup
            jsr         emit_lo
            lda         nf,x
            and         #F_8
            beq         @16
@br:
            lda         #OP_BEQ_                            ; (sense 0: beq to true)
            ldy         g_sense
            beq         :+
            lda         #OP_BNE
:
            ldy         #1
            jmp         br
@16:
            lda         g_sense
            beq         :+
            lda         #OP_BNE                             ; (bne true; high; bne true)
            ldy         #1
            jsr         br
            jsr         emit_hi
            lda         #OP_BNE
            ldy         #1
            jmp         br
:
            lda         #OP_BNE                             ; (bne false; high; beq true)
            ldy         #0
            jsr         br
            jsr         emit_hi
            lda         #OP_BEQ_
            ldy         #1
            jmp         br
@np:
            lda         nk,x
            cmp         #NK_TST
            bne         :+
            lda         g_sense
            jmp         emit_test
:
            lda         g_sense                             ; Made in the first free temp: its two bytes ORed
            pha
            lda         g_tfree
            cmp         #N_T3 + 1
            bcc         :+
            pla
            jmp         gen_err
:
            jsr         gen_into
            pla
            sta         g_sense
            ldy         g_tfree
            lda         nlo,y
            tay
            lda         #OP_LDA_ZP
            jsr         eb2
            lda         nf,x
            and         #F_8
            bne         @br
            iny
            lda         #$05                                ; (ora zp)
            jsr         eb2
            bra         @br

; Value .X below 0 (g_sense)
test_zlt:
            lda         nf,x
            and         #F_8
            beq         @16
            lda         g_sense                             ; (Never: nothing, or the other way always)
            bne         @done
            lda         #OP_BRA
            ldy         #1
            jmp         br
@done:
            rts
@16:
            lda         nf,x
            and         #F_PB
            beq         @np
            jsr         setup
            lda         nf,x
            and         #F_CS
            beq         :+
            jsr         emit_lo
:
            jsr         emit_hi
@br:
            lda         #OP_BPL_
            ldy         g_sense
            beq         :+
            lda         #OP_BMI_
:
            ldy         #1
            jmp         br
@np:
            lda         g_sense
            pha
            lda         g_tfree
            cmp         #N_T3 + 1
            bcc         :+
            pla
            jmp         gen_err
:
            jsr         gen_into
            pla
            sta         g_sense
            ldy         g_tfree
            lda         nlo,y
            tay
            iny
            lda         #OP_LDA_ZP
            jsr         eb2
            bra         @br

; Test .X (TC_EQ to TC_UGT) of its two (g_sense): the first loaded a byte at a time with no carries, the second an
; operand, one read through an address at most (else made in the free temps first); a > by a literal as not < by
; it + 1, else the two swapped
.macro TCPUSH
            lda         tc_l
            pha
            lda         tc_r
            pha
            lda         tc_c
            pha
            lda         tc_s
            pha
            lda         tc_p
            pha
.endmacro
.macro TCPOP
            pla
            sta         tc_p
            pla
            sta         tc_s
            pla
            sta         tc_c
            pla
            sta         tc_r
            pla
            sta         tc_l
.endmacro
test_cmp:
            lda         na,x
            sta         tc_l
            lda         nb,x
            sta         tc_r
            lda         nlo,x
            sta         tc_c
            lda         g_sense
            sta         tc_s
            stz         tc_p
            lda         tc_c
            cmp         #TC_GT
            bcc         @norm
            ldy         tc_r                                ; > u>: by a literal (not the last number)?
            lda         nk,y
            bne         @swap
            lda         nlo,y
            and         nhi,y
            cmp         #$FF
            bne         :+
            lda         tc_c                                ; ($FFFF: only u>'s last)
            cmp         #TC_UGT
            beq         @swap
:
            lda         nlo,y
            cmp         #$FF
            bne         :+
            lda         nhi,y
            cmp         #$7F
            bne         :+
            lda         tc_c                                ; ($7FFF: >'s last)
            cmp         #TC_GT
            beq         @swap
:
            lda         #1
            sta         tc_p
            lda         tc_s
            eor         #1
            sta         tc_s
            bra         @less
@swap:
            lda         tc_l
            ldy         tc_r
            sta         tc_r
            sty         tc_l
@less:
            sec
            lda         tc_c
            sbc         #TC_GT - TC_LT
            sta         tc_c
@norm:
            ldy         tc_l                                ; The first: loaded a byte at a time, no carries
            lda         nf,y
            and         #F_PB | F_CS
            cmp         #F_PB
            beq         @lok
            lda         g_tfree
            cmp         #N_T3 + 1
            bcc         @j2947
            jmp         @err
@j2947:
            TCPUSH
            ldx         tc_l
            lda         g_tfree
            jsr         gen_into
            TCPOP
            lda         g_tfree
            sta         tc_l
@lok:
            lda         tc_p                                ; (A literal + 1)
            beq         @rchk
            ldy         tc_r
            clc
            lda         nlo,y
            adc         #1
            sta         nlo + N_K
            lda         nhi,y
            adc         #0
            sta         nhi + N_K
            lda         #F_LEAF | F_OPND | F_PB
            ldy         nhi + N_K
            bne         :+
            ora         #F_8
:
            sta         nf + N_K
            lda         #N_K
            sta         tc_r
@rchk:
            ldy         tc_r                                ; The second: an operand, and one read through an
            lda         nf,y                                ;   address at most
            and         #F_OPND
            beq         @rm
            lda         nf,y
            and         #F_INDS
            beq         @rok
            ldy         tc_l
            lda         nf,y
            and         #F_INDS
            beq         @rok
@rm:
            ldy         g_tfree                             ; (The temp after the first's, if that's one)
            lda         tc_l
            cmp         g_tfree
            bne         :+
            iny
:
            cpy         #N_T3 + 1
            bcc         @j2994
            jmp         @err
@j2994:
            sty         tc_t
            TCPUSH
            ldx         tc_r
            lda         tc_t
            jsr         gen_into
            TCPOP
            lda         tc_t
            sta         tc_r
@rok:
            ldx         tc_l
            jsr         setup
            ldx         tc_r
            jsr         setup
            ldx         tc_l
            jsr         emit_lo
            ldx         tc_r
            lda         #A_CMP
            jsr         opx
            ldy         tc_l
            lda         nf,y
            ldy         tc_r
            and         nf,y
            and         #F_8
            beq         @16
            lda         tc_c                                ; 8 bits
            cmp         #TC_EQ
            bne         @lt8
@eq:
            lda         #OP_BNE
            ldy         tc_s
            beq         @t
            lda         #OP_BEQ_
            bra         @t
@lt8:
            lda         #OP_BCS_
            ldy         tc_s
            beq         @t
            lda         #OP_BCC_
@t:
            ldy         #1
            jmp         br
@16:
            lda         tc_c
            cmp         #TC_EQ
            bne         @lt16
            lda         tc_s                                ; (bne: false, or true the other way)
            eor         #1
            tay
            lda         #OP_BNE
            jsr         br
            ldx         tc_l
            jsr         emit_hi
            ldx         tc_r
            lda         #A_CMP
            jsr         opx
            bra         @eq
@lt16:
            ldx         tc_l
            jsr         emit_hi
            ldx         tc_r
            lda         #A_SBC
            jsr         opx
            lda         tc_c
            cmp         #TC_ULT
            beq         @lt8
            lda         #OP_BVC_
            ldy         #2
            jsr         eb2
            lda         #OP_EOR_IMM_
            ldy         #$80
            jsr         eb2
            lda         #OP_BPL_
            ldy         tc_s
            beq         @t
            lda         #OP_BMI_
            bra         @t
@err:
            jmp         gen_err

; ---- Entry .A's code (g_j): the stack pointer moved (dex; the first's cells taken: inx), its value into its cell
emit_entry:
            sta         g_j
            lda         #N_T1
            sta         g_tfree
            stz         fix_n
            ldy         g_j
            bne         :+
            lda         vs_cons                             ; (cons - 1)
            dec
            bra         @adj
:
            lda         #$FF
@adj:
            jsr         e_adjx
            clc                                             ; (cons - 1 - j)
            lda         vs_cons
            sbc         g_j
            sta         g_cur
            lda         g_j
            ora         #$80
            sta         nlo + N_TGT
            lda         #N_TGT
            sta         g_d
            ldy         g_j
            ldx         vs_node,y
            lda         nk,x                                ; (Its own cell + 1 or - 1: inc or dec in place)
            cmp         #NK_ALU
            bne         @gen
            lda         nlo,x
            cmp         #A_ADC
            bne         @gen
            ldy         na,x
            lda         nk,y
            cmp         #NK_SLT
            bne         @gen
            lda         nlo,y
            cmp         g_cur
            bne         @gen
            ldy         nb,x
            lda         nk,y                                ; (NK_LIT)
            bne         @gen
            lda         nlo,y
            cmp         nhi,y
            beq         @dec
            cmp         #1
            bne         @gen
            lda         nhi,y
            bne         @gen
            lda         #OP_INC_ZPX                         ; (inc lo,x; bne +2; inc hi,x)
            ldy         #dlo
            jsr         eb2
            lda         #OP_BNE
            ldy         #2
            jsr         eb2
            lda         #OP_INC_ZPX
            ldy         #dhi
            jmp         eb2
@dec:
            cmp         #$FF
            bne         @gen
            lda         #OP_LDA_ZPX                         ; (lda lo,x; bne +2; dec hi,x; dec lo,x)
            ldy         #dlo
            jsr         eb2
            lda         #OP_BNE
            ldy         #2
            jsr         eb2
            lda         #OP_DEC_ZPX
            ldy         #dhi
            jsr         eb2
            lda         #OP_DEC_ZPX
            ldy         #dlo
            jmp         eb2
@gen:
            jmp         gen_to

blob_end:
.assert blob_end <= NB_BSS, error, "native: the compiler runs into its variables"
.reloc
