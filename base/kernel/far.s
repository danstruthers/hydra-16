; ****************************************************************************
; far.s - system calls whose routines are not in the kernel's core (BIOS ROM pages 0 and 1).  Their jump table slots
; go to stubs in page 0 (made by tools/apigen.js from the calls marked "far" in spec/api.def):
;       FAR_NAME:   jsr K_FARJMP
;                   .byte <.bank(K_NAME)
;                   .word K_NAME
; K_FARJMP takes the page and address from after the jsr, makes the kernel's far call (common.s: K_FAR), and
; returns to the program (past the jump table's jsr) through the notes (notes.s: a call that waited may have been
; ended by one).  .A, .X, .Y and C pass both ways.  About 100 cycles more than a call in the core.

.include "kdefs.inc"

.segment "KFIX2"

K_FARJMP:
            sta         KF_A                                ; (.A, a moment)
            pla
            sta         KF_VEC                              ; KF_VEC: the stub's jsr's last byte (a moment)
            pla
            sta         KF_VEC + 1
            phy
            ldy         #1
            lda         (KF_VEC),Y
            sta         KF_PAGE                             ; The page ...
            iny
            lda         (KF_VEC),Y
            pha
            iny
            lda         (KF_VEC),Y
            sta         KF_VEC + 1                          ; ... and the routine
            pla
            sta         KF_VEC
            ply
            lda         KF_A
            jsr         K_FAR
            jmp         K_NOTE_CHECK                        ; (bankcheck: resident)
