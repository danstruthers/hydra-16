; ****************************************************************************
; layout - IDML's layout (docs/design/idml.md; docs/design/plans/GRID.md, step 3a): the document idml read, in rows for
; a program to draw; and its colours.
; A library module (HT_LIBRARY) of one bank of the paged ROM, run in its caller's task through XCALL (spec/idml.def); its sources
; are in hydra-os/idml.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"

            HYX2_LIBRARY "layout", "HEADER", "ROM"
.include "layout_jt.inc"

.include "../../lib/idml/idml.inc"
.include "../../lib/idml/lib.inc"
.include "../../lib/idml/common.inc"
.include "../../lib/idml/look.inc"
.include "../../lib/idml/layout.inc"

.code
ix_page:
            LIBCALL     layout_new
ix_do:
            LIBCALL     layout_do
ix_row:
            LIBCALL     @row, few
@row:
            jsr         layout_row
            bra         ix_run
ix_next:
            LIBCALL     @next, few
@next:
            jsr         layout_next
ix_run:                                                     ; (Where its text is)
            bcs         :+
            MOVR        r0, ly_p
            lda         $00
:
            rts
ix_id:
            LIBCALL     @id
@id:
            ldx         r0
            ldy         r0 + 1
            jmp         layout_id
ix_act:
            LIBCALL     layout_act, few
ix_attr:
            LIBCALL     layout_attr
ix_style:
            asl
            tay                                             ; (No zero page, nor a bank)
            lda         ss_ink,y
            sta         r1
            lda         ss_ink + 1,y
            sta         r1 + 1
            lda         ss_paper,y
            sta         r2
            lda         ss_paper + 1,y
            sta         r2 + 1
            tya
            lsr
            tay
            lda         ss_at,y
            sta         r0
            lda         ss_line,y
            sta         r0 + 1
            rts
ix_colour:
            LIBCALL     looks_colour
ix_near:
            LIBCALL     looks_near
ix_title:
            LIBCALL     layout_title
ix_form:
            LIBCALL     layout_form
ix_field:
            LIBCALL     layout_field
ix_more:
            LIBCALL     layout_more

; Has the link to the SURF in id_buf been followed?  The program's routine asked, its zero page and RAM bank its own.  C = 0: yes
ib_ask:
            jsr         ib_swap
            LDR         r0, id_buf
            MOVR        r15, ly_visited
            lda         ly_visited + 2
            sta         r14
            ldx         id_len
            stz         id_buf,x
            txa
            jsr         XCALL
            php
            jsr         ib_swap
            plp
            rts
; What's in the input of the record .A/.X now?  The program's routine asked, as ib_ask does.  C = 0: it's at r0
ib_value:
            pha
            phx
            jsr         ib_swap
            MOVR        r15, ly_values
            lda         ly_values + 2
            sta         r14
            plx
            pla
            jsr         XCALL
            php
            jsr         ib_swap
            plp
            rts
; ... and is the ~img of the record .A/.X a picture?  (.Y = 1: it is, and here it is)
ib_picture:
            pha
            phx
            phy
            jsr         ib_swap
            MOVR        r15, ly_pictures
            lda         ly_pictures + 2
            sta         r14
            ply
            plx
            pla
            jsr         XCALL
            php
            jsr         ib_swap
            plp
            rts
ib_swap:
            ldx         #IB_ZP - 1
:
            lda         ib_zp,x
            ldy         ib_kept,x
            sta         ib_kept,x
            sty         ib_zp,x
            dex
            bpl         :-
            lda         $00
            ldy         ib_bank
            sta         ib_bank
            sty         $00
            rts
