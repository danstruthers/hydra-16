; ****************************************************************************
; idmllib.s - the IDML libraries, for a program in assembly: included at the end of its source (as toollib.s is), with idmllib.inc
; at its top.  The libraries (spec/idml.def; the plan docs/design/plans/GRID.md) are modules of the paged ROM, idml (a document
; read, and its looks) and layout (it laid out in rows); a call is an XCALL, which idmllib.inc's macros make.
;   idml_open   the libraries found (MODINFO: the modules named idml and layout) and readied (IDML_INIT).  OUT: C = 0; or C = 1 and
;               .A = E_NOENT: they aren't both there
; Then IDMLCALL IDML_READ (an entry of the idml library's) and LAYOUTCALL LAYOUT_DO (the layout library's), .A, .X, .Y and r0 as
; the entry takes them, with idml_mod and layout_mod, the bytes idml_open sets.  The RAM from IDML_RAM to IDML_RAM_END is theirs:
; the program's own must end under it (checked as it's linked).

.pushseg

.bss
idml_mod:   .res        1                                   ; The idml library's module (its paged ROM bank: r14) ...
layout_mod: .res        1                                   ;   and the layout library's
ml_info:    .res        ME_SIZE                             ; (idml_open's: a module's MODINFO ...
ml_i:       .res        1                                   ;   and its entry)

.import     __BSS_RUN__, __BSS_SIZE__
.assert     __BSS_RUN__ + __BSS_SIZE__ <= IDML_RAM, lderror, "idmllib.s: the program runs into the IDML libraries' RAM"

.code
idml_open:
            stz         idml_mod
            stz         layout_mod
            stz         ml_i
@find:
            LDR         r0, ml_info
            lda         ml_i
            jsr         MODINFO
            bcs         @found                              ; (Past the last)
            lda         ml_info + ME_TYPE
            cmp         #HT_LIBRARY
            bne         @next
            ldx         #<(ml_sidml - ml_names)
            jsr         ml_is
            bne         :+
            lda         ml_info + ME_BANK
            sta         idml_mod
:
            ldx         #<(ml_slayout - ml_names)
            jsr         ml_is
            bne         @next
            lda         ml_info + ME_BANK
            sta         layout_mod
@next:
            inc         ml_i
            bra         @find
@found:
            lda         idml_mod
            beq         @none
            lda         layout_mod
            beq         @none
            IDMLCALL    IDML_INIT
            clc
            rts
@none:
            lda         #E_NOENT
            sec
            rts

; Is ml_info's name the one at ml_names,x (a 0 after it)?  OUT: Z = 1 yes
ml_is:
            ldy         #0
:
            lda         ml_names,x
            cmp         ml_info + ME_NAME,y
            bne         :+
            inx
            iny
            cmp         #0
            bne         :-
:
            rts

.rodata
ml_names:
ml_sidml:   .byte       "idml", 0
ml_slayout: .byte       "layout", 0

.popseg
