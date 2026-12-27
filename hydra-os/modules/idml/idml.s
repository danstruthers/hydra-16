; ****************************************************************************
; idml - IDML's reader and looks (docs/design/idml.md; docs/design/plans/GRID.md, step 3a): a document read into
; RAM banks, and the looks it has.
; A library module (HT_LIBRARY) of one bank of the paged ROM, run in its caller's task through XCALL (spec/idml.def); its sources
; are in hydra-os/idml.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"

            HYX2_LIBRARY "idml", "HEADER", "ROM"
.include "idml_jt.inc"

.include "../../lib/idml/idml.inc"
.include "../../lib/idml/lib.inc"
.include "../../lib/idml/common.inc"
.include "../../lib/idml/read.inc"
.include "../../lib/idml/looks.inc"
.include "../../lib/idml/save.inc"

.code
; The state all 0: no banks yet, no document
ib_init:
            LDR         r0, ib_ram
            ldx         #>(ib_last - ib_ram + $FF)          ; (By pages: IDML_RAM has whole ones)
            ldy         #0
            tya
:
            sta         (r0),y
            iny
            bne         :-
            inc         r0 + 1
            dex
            bne         :-
            stz         sv_auto
            stz         sv_auto + 1
            rts
.assert     (<ib_ram) = 0, lderror, "The IDML libraries' RAM isn't at a page's start"

; The banks given back
.macro FREE_ONE bank
            lda         bank
            beq         * + 5                               ; (None)
            jsr         ib_giveback
.endmacro
.macro FREE_ALL banks, count
.local next, done
            ldy         count
next:
            dey
            bmi         done
            lda         banks,y
            phy
            jsr         ib_giveback
            ply
            bra         next
done:
.endmacro
ib_free:
            FREE_ALL    id_bank, id_banks
            FREE_ALL    rn_bank, rn_banks
            FREE_ALL    rw_bank, rw_banks
            FREE_ONE    rd_sbank
            FREE_ONE    lk_bank
            FREE_ONE    lk_base
            FREE_ONE    ly_ibank
            bra         ib_init
ib_giveback:
            ldx         #1
            jmp         BANKS_FREE

ix_read:
            LIBCALL     @read
@read:
            jsr         idml_read
            pha
            LDR         r0, id_msg
            pla
            rts
ix_find:
            LIBCALL     save_find
ix_code:
            LIBCALL     save_code
ix_save:
            LIBCALL     save
ix_new:
            LIBCALL     looks_new
ix_add:
            LIBCALL     looks_add
ix_wanted:
            LIBCALL     @wanted
@wanted:
            jsr         looks_wanted
            bcs         :+
            ldx         lw_vlen
            stz         lw_val,x
            LDR         r0, lw_val
            txa
            clc
:
            rts
