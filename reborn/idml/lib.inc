; ****************************************************************************
; lib.inc - the IDML libraries' way in and out (modules/idml, modules/layout), after idml.inc: the caller's zero page (from $22) and
; RAM bank kept in a call, and put back after it.
;   LIBCALL routine [, few]     an entry's body: the routine, .A, .X, .Y and C passed in and out; few: it uses only the first IB_FEW
;                               bytes of the zero page

.pushseg
.bss
ib_kept:    .res        IB_ZP                               ; The caller's zero page ...
ib_bank:    .res        1                                   ;   and RAM bank
ib_a:       .res        1
ib_x:       .res        1
ib_y:       .res        1
ib_last:

.code
ib_infew:
            sta         ib_a
            stx         ib_x
            ldx         #IB_FEW - 1
            bra         ib_keep
ib_in:
            sta         ib_a
            stx         ib_x
            ldx         #IB_ZP - 1
ib_keep:
            lda         ib_zp,x
            sta         ib_kept,x
            dex
            bpl         ib_keep
            lda         $00
            sta         ib_bank
            lda         ib_a
            ldx         ib_x
            rts
ib_outfew:
            php
            sta         ib_a
            stx         ib_x
            ldx         #IB_FEW - 1
            bra         ib_back
ib_out:
            php
            sta         ib_a
            stx         ib_x
            ldx         #IB_ZP - 1
ib_back:
            lda         ib_kept,x
            sta         ib_zp,x
            dex
            bpl         ib_back
            lda         ib_bank
            sta         $00
            ldx         ib_x
            lda         ib_a
            plp
            rts
.assert     IB_ZP <= $5E, error, "lib.inc: the zero page the libraries use is past $7F"

.macro LIBCALL routine, few
.ifblank few
            jsr         ib_in
            jsr         routine
            jmp         ib_out
.else
            jsr         ib_infew
            jsr         routine
            jmp         ib_outfew
.endif
.endmacro
.popseg

; What a program sees is where spec/idml.def says
.macro IB_AT name, where
            .assert     name = where, lderror, .sprintf("idml.def: %s isn't there", .string (name))
.endmacro
            IB_AT       ib_ram, IDML_RAM
            IB_AT       ly_width, IDML_WIDTH
            IB_AT       ly_numbers, IDML_NUMBERS
            IB_AT       ly_plain, IDML_PLAIN
            IB_AT       ly_chosen, IDML_CHOSEN
            IB_AT       ly_visited, IDML_VISITED
            IB_AT       ly_rows, IDML_ROWS
            IB_AT       ly_short, IDML_SHORT
            IB_AT       ly_seen, IDML_SEEN
            IB_AT       ly_ibank, IDML_IDS
            IB_AT       rr_x, IDML_X
            IB_AT       rr_len, IDML_LEN
            IB_AT       rr_style, IDML_STYLE
            IB_AT       rr_act, IDML_ACT
            IB_AT       rr_id, IDML_ID
            IB_AT       lc_rgb, IDML_RGB
            IB_AT       lk_bank, IDML_LOOKS
            IB_AT       id_banks, IDML_BANKS
            IB_AT       rn_banks, IDML_TEXTS
            IB_AT       ly_values, IDML_VALUES
            IB_AT       ly_pictures, IDML_PICTURES
            IB_AT       ly_room, IDML_ROOM
