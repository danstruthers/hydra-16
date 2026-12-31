; ****************************************************************************
; textsurf - the grid's browser on a terminal (docs/design/plans/GRID.md, step 5): the program surf's (modules/surf), started
; at its main_text.  Until December 2026 it was assembled again, for two banks of its own.  Here's a task's start alone, of
; textsurf's name: this module's header has as much RAM as surf's (SURF_TOP), which the kernel has cleared, so what's left to
; do is the kernel's for surf: its bank the task's, and its data copied.  That's done in RAM, past surf's.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "../../lib/surfer/top.inc"

            HYX2_PROGRAM "textsurf", main

HEADER_AT   = $A000                                         ; surf's header, once its bank is there

.bss
ram:        .res        SURF_TOP - $0400                    ; surf's
.assert     ram = $0400, lderror, "textsurf's RAM isn't where surf's is"
info:       .res        ME_SIZE
entry:      .res        1

.code
main:
            lda         r0                                  ; (Its arguments: surf's main_text gets them)
            pha
            lda         r0 + 1
            pha
@find:
            LDR         r0, info
            lda         entry
            inc         entry
            jsr         MODINFO
            bcs         @none
            ldx         #surf_size - 1
:
            lda         info + ME_NAME,x
            cmp         surf,x
            bne         @find
            dex
            bpl         :-
            ldx         #GO_SIZE - 1
:
            lda         go_rom,x
            sta         go,x
            dex
            bpl         :-
            lda         info + ME_BANK
            jmp         go
@none:
            LDR         r0, surf
            lda         #1
            jmp         EXITS

; In RAM (go; relative branches alone).  IN: .A = surf's bank
go_rom:
            sta         $01                                 ; (This task's paged ROM bank)
            MOVR        r0, HEADER_AT + HX_DATA_LOAD        ; Its data
            MOVR        r1, HEADER_AT + HX_DATA_RUN
            ldx         HEADER_AT + HX_DATA_LEN + 1         ; (Whole pages, then the rest)
            ldy         #0
@page:
            txa
            beq         @rest
:
            lda         (r0),y
            sta         (r1),y
            iny
            bne         :-
            inc         r0 + 1
            inc         r1 + 1
            dex
            bra         @page
@rest:
            cpy         HEADER_AT + HX_DATA_LEN
            beq         :+
            lda         (r0),y
            sta         (r1),y
            iny
            bra         @rest
:
            pla
            sta         r0 + 1
            pla
            sta         r0
            jmp         (HEADER_AT + HX_SERVE)
GO_SIZE     = * - go_rom
.assert     GO_SIZE <= 128, error, "go_rom's copied by its bytes' numbers, 127 to 0"

.rodata
surf:       .byte       "surf", 0
surf_size   = * - surf

.bss
go:         .res        GO_SIZE
