; ****************************************************************************
; link.s - HyBase's links between tables (docs/design/plans/HYBASE.md, section 18), in both its banks.
;
; A link's column keeps a row ID: the number a record of the table it's to has in that one's column #, which never changes.  That column's
; index has each ID and its record's key.  So a link's path is a search there (id_key), and what's written to one a search in the
; table (key_id).  What a link is to is read beside the table that's in tb_*: lt_*, the design of one more.
;
; A link declared (link) or taken away (drop) is a table made anew, in a tree of its own, a slice at a time as an index is made
; (job_run: rb_slice's records), and put in the design's place at the end: so nobody sees half of one.  The table it's to may need
; IDs first (JOB_IDS), then the link's own has them for its keys (JOB_LINK), or its keys back (JOB_KEYS).
;
; A record that links go to is removed in three goes over them (rm_linked): what goes with it is found; then whether something that stays
; links to any of that, which refuses it all; and only then is anything removed.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "numbers.inc"
.include "hybase.inc"

WK_ZPS          = 6
REFS            = TREES - 1                                 ; (Each link has an index, which is a tree)
ID_MOST         = 5                                         ; A row ID's bytes, as a number's kept: a tag, and four
Q_PAGES         = 6                                         ; What's to go, in a RAM bank: its tables, then each byte of its
Q_MOST          = Q_PAGES * 256                             ; IDs, so many pages each
Q_TREES         = $8000
Q_IDS           = Q_TREES + Q_PAGES * 256
RM_FIND         = 0                                         ; A removal's goes over them: what goes ...
RM_LOOK         = 1                                         ; whether something that stays links to it ...
RM_OUT          = 2                                         ; and out
.assert Q_IDS + 4 * Q_PAGES * 256 <= $A000, error, "link.s: what's to go doesn't fit a bank"

.zeropage
lz:         .res        2                                   ; A place in that bank
            .assert     * <= $70, error, "HyBase's zero page runs into the numbers library's"

.bss
lt_whose:   .res        1                                   ; The table read beside tb_*'s: whose (as tb_db; NONE: none) ...
lt_name:    .res        16
lt_n:       .res        1                                   ; its columns ...
lt_kind:    .res        COLS_MAX                            ; and their kinds, as they're kept ...
lt_tree:    .res        1                                   ; its tree ...
lt_id:      .res        1                                   ; its column # (0: it has none) ...
lt_ix:      .res        1                                   ; and that one's index
tl_ix:      .res        COLS_MAX + 1                        ; For each of tb_*'s links, the index of what it's to
lv:         .res        KEY_MAX + 2                         ; A value found: a row ID, or a key ...
lv_n:       .res        1                                   ; and its bytes (0: nothing)
id4:        .res        4                                   ; A row ID, as four bytes
lc:         .res        1                                   ; A column
lk:         .res        1
wk_cu:      .res        3 * DEPTH_MAX                       ; walk_save's: the cursor ...
wk_depth:   .res        1
wk_kinds:   .res        2
wk_tree:    .res        WK_ZPS                              ; and the search's tree
; ---- What a removal finds
rf_n:       .res        1                                   ; The links there are ...
rf_name:    .res        REFS * 16                           ; each one's table ...
rf_to:      .res        REFS * 16                           ; and the one it's to ...
rf_col:     .res        REFS                                ; its column ...
rf_casc:    .res        REFS                                ; <> 0: it cascades ...
rf_at:      .res        REFS                                ; its index's tree ...
rf_from:    .res        REFS                                ; its table's ...
rf_kind:    .res        REFS                                ; that one's key's kind ...
rf_ix:      .res        REFS                                ; that one's row IDs' index (0: it has none) ...
rf_toix:    .res        REFS                                ; and that of the one it's to
ri:         .res        1                                   ; The one looked at ...
rm:         .res        1                                   ; (and another)
rm_go:      .res        1                                   ; which of the three goes it is ...
qv:         .res        ID_MOST + 1                         ; the ID looked for ...
rm_name:    .res        16                                  ; The table of the record that's removed ...
rm_kind:    .res        1                                   ; its key's kind ...
rm_ix:      .res        1                                   ; and its row IDs' index
q_bank:     .res        1                                   ; What's to go ...
qn:         .res        2                                   ; so many ...
qi:         .res        2                                   ; the one looked at ...
qt:         .res        1                                   ; and its table's row IDs' index

.code
; ****************************************************************************
; The first bank's: text

; .A/.X = the name of the table that column .X is a link to.  Modifies .Y
to_at:
            txa
            ldy         #0
            sty         t2
            asl
            asl
            asl
            rol         t2                                  ; (FP_COL is 32: 10 bits)
            asl
            rol         t2
            clc
            adc         #<tb_to
            pha
            lda         t2
            adc         #>tb_to
            tax
            pla
            rts

; Rec's column .X, a link, as text: the path of the record it's to, from the folder it's read in.  IN: .A = where in rec it is
put_link:
            stx         lc
            clc
            adc         #<rec
            sta         vp
            lda         #>rec
            adc         #0
            sta         vp + 1
            FAR2        id_key
            bcs         @bad
            ldy         q_deep
            lda         q_kind                              ; (A folder's: one in it)
            cmp         #Q_TABLE
            bne         @up
            iny
@up:
            phy
            lda         #<s_up
            ldx         #>s_up
            jsr         puts
            ply
            dey
            bne         @up
            ldx         lc
            jsr         to_at
            jsr         puts
            lda         #'/'
            jsr         put
            ldx         lc
            lda         tb_dkind,X
            cmp         #KIND_NUMBER
            beq         @number
            LDR         s, lv + 1
            lda         lv
            sta         t1
            bra         @key

@number:                                                    ; (A short one as any in a record: after rec's)
            MOVR        rec + REC_MAX, lv
            lda         lv + 2
            sta         rec + REC_MAX + 2
            lda         #REC_MAX
            jsr         int_text
            bcc         :+
            LDR         r0, lv
            jsr         num_at
            bcs         @bad
:
            jsr         key_num
            bcs         @bad
@key:
            lda         #'\'                                ; (That too, or a line of values would have it twice)
            sta         esc_too
            jsr         put_name
            stz         esc_too
            rts

@bad:
            cmp         #E_NOENT                            ; (A link is only ever to a record that's there)
            bne         :+
            lda         #E_IO
:
            sta         w_err
            rts

; Lv, lv_n = the row ID of the record whose key is the text at r0, of r1 bytes, in the table that column .X is a link to.
; OUT: C = 0: eq <> 0 if there's one; or C = 1, .A = E_INVAL (no key's written so), or a disk's error
link_key:
            stx         lc
            lda         tb_dkind,X
            cmp         #KIND_NUMBER
            beq         @number
            lda         r1 + 1
            bne         @none
            ldy         r1
            beq         @bad
            cpy         #KEY_MAX + 1
            bcs         @none
            sty         skey
:
            dey
            lda         (r0),Y
            sta         skey + 1,Y
            tya
            bne         :-
@look:
            ldx         lc
            jsr         to_at
            FAR2        lt_at_kept
            bcs         :+
            FAR2        key_id
:
            rts

@number:
            LDR         r2, skey
            LDR         r3, KEY_MAX
            stz         r4
            stz         r4 + 1
            ldy         #NPARSE_WHOLE
            NUMCALL     NUM_PARSE
            bcc         @look
            cmp         #NE_NOTNUM
            beq         @bad
@none:                                                      ; (Too long for any)
            stz         eq
            clc
            rts

@bad:
            lda         #E_INVAL
            sec
            rts

; Vbuf, vsize = the row ID that the text at lp, d_len long, is for column col, a link: a path, ../ any number of times, then its table
; and the key as in a name; or the key alone; no text is nothing.  OUT: C = 0; or C = 1, .A = E_NOENT (to nobody), E_INVAL ...
link_take:
            jsr         v_text
            bcs         @done
            ldx         vbuf
            cpx         #V_NONE
            bne         :+
            clc
            rts
:
            stz         vbuf + 1,X                          ; (Its end)
            ldx         #1
@up:
            lda         vbuf,X
            cmp         #'.'
            bne         :+
            cmp         vbuf + 1,X
            bne         :+
            lda         vbuf + 2,X
            cmp         #'/'
            bne         :+
            inx
            inx
            inx
            bra         @up
:
            cpx         #1
            beq         @key
            stx         lk
            ldx         col
            jsr         to_at
            sta         s
            stx         s + 1
            ldx         lk
            ldy         #0
:
            lda         (s),Y
            beq         :+
            cmp         vbuf,X
            bne         @bad
            inx
            iny
            bra         :-
:
            lda         vbuf,X
            cmp         #'/'
            bne         @bad
            inx
            ldy         #0                                  ; The key, its escapes put back
@byte:
            lda         vbuf,X
            beq         @end
            inx
            cmp         #'/'
            beq         @bad
            cmp         #'%'
            bne         :+
            jsr         @hex
            bcs         @bad
:
            sta         nbuf,Y
            iny
            bra         @byte

@bad:
            lda         #E_INVAL
            sec
@done:
            rts

@nobody:
            lda         #E_NOENT
            sec
            rts

@end:
            LDR         r0, nbuf
            bra         :+

@key:
            LDR         r0, vbuf + 1
            ldy         vbuf
:
            sty         r1
            stz         r1 + 1
            ldx         col
            jsr         link_key
            bcs         @done
            lda         eq
            beq         @nobody
            ldy         lv_n
            sty         vsize
:
            dey
            lda         lv,Y
            sta         vbuf,Y
            tya
            bne         :-
            clc
            rts

@hex:                                                       ; .A = the byte the two hex digits at vbuf,X say; C = 1: they aren't, or it's 0
            lda         vbuf,X
            inx
            jsr         hexval
            bcs         :+
            asl
            asl
            asl
            asl
            sta         t1
            lda         vbuf,X
            inx
            jsr         hexval
            bcs         :+
            ora         t1
            cmp         #1                                  ; (C = 1: it's not 0)
            bcc         :++
            clc
:
            rts
:
            sec
            rts

.segment "CODE2"
; ****************************************************************************
; The second bank's: what a link is to

; Lt_* = the table called what's at .A/.X, of database db.  OUT: C = 0; or C = 1, .A = E_NOENT: there's none; or a disk's error.  The
; search is the design's after; rec stays
lt_at:
            sta         lz
            stx         lz + 1
            jsr         lt_mine
            cmp         lt_whose
            bne         lt_load
            ldy         #0
:
            lda         (lz),Y
            cmp         lt_name,Y
            bne         lt_load
            iny
            cmp         #0
            bne         :-
            clc
            rts

lt_mine:                                                    ; (As tb_whose)
            lda         view
            lsr
            ror
            ora         db
            rts

lt_load:
            lda         #NONE
            sta         lt_whose
            stz         lt_tree
            ldy         #NONE
:
            iny
            lda         (lz),Y
            sta         lt_name,Y
            bne         :-
            stz         lt_n
            stz         lt_id
            stz         lt_ix
            jsr         dw_find
@column:
            bcc         :+
            rts
:
            jsr         dw_col
            bcs         @last
            ldx         lt_n
            cpx         #COLS_MAX
            bcs         @bad
            lda         (vp)                                ; Its name: is it #? ...
            cmp         #1
            bne         :+
            ldy         #1
            lda         (vp),Y
            cmp         #'#'
            bne         :+
            stx         lt_id
:
            ldx         #KIND_TEXT
            jsr         val_past
            lda         (vp)                                ; its kind ...
            ldx         lt_n
            sta         lt_kind,X
            jsr         dc_next
            bcs         @next
            cmp         #V_NONE                             ; its tree ...
            beq         :+
            ldx         lt_n
            bne         @index
            sta         lt_tree
@index:
            cpx         lt_id
            bne         :+
            sta         lt_ix                               ; (The first column isn't #: what it sets there's put right by the last)
:
            jsr         dc_next
            bcs         @next
            ldx         lt_n                                ; and a link is kept as a number
            lda         #KIND_NUMBER
            sta         lt_kind,X
@next:
            inc         lt_n
            jsr         t_next
            bra         @column

@last:                                                      ; (.A = 0: its last)
            tax
            bne         @done
            lda         #E_NOENT
            ldx         lt_n
            beq         @done
            lda         lt_tree
            beq         @bad
            lda         lt_id
            bne         :+
            stz         lt_ix
:
            jsr         lt_mine
            sta         lt_whose
            clc
            rts

@bad:
            lda         #E_IO
@done:
            sec
            rts

; The search's tree: the design's, for its cells alone (design_tree's in the other bank)
design_walk:
            stz         tree
            stz         kinds
            lda         #1
            sta         trec
            sta         parts
            rts

; The design's walk to before the columns of the table called what's at lz: the first after "NAME/".  OUT: as t_find
dw_find:
            jsr         design_walk
            ldy         #0
:
            lda         (lz),Y
            beq         :+
            sta         skey + 1,Y
            iny
            bra         :-
:
            lda         #'/'
            sta         skey + 1,Y
            iny
            sty         skey
            jmp         t_find

; Its next column: vp = its name in its cell, cp.  OUT: C = 0; or C = 1: .A = 0, there are no more; else the error
dw_col:
            jsr         t_cell
            bcs         @done
            jsr         cell_key
            ldy         skey                                ; Another table's?
:
            lda         (vp),Y
            cmp         skey,Y
            bne         @none
            dey
            bne         :-
            ldx         #KIND_TEXT
            jsr         val_past
            clc
@done:
            rts

@none:
            lda         #0
            sec
            rts

; vp = the key of the record's cell at cp
cell_key:
            clc
            lda         cp
            adc         #RC_VALUES
            sta         vp
            lda         cp + 1
            adc         #0
            sta         vp + 1
            rts

; Vp on past a number of the design's (a byte each) in the cell at cp: .A = the first byte of the next column.  OUT: C = 1: there's none
dc_next:
            inc         vp
            bne         dc_more
            inc         vp + 1
dc_more:
            sec
            lda         vp
            sbc         cp
            cmp         (cp)
            bcs         :+
            lda         (vp)
:
            rts

; For each of tb_*'s columns that's a link, the index of the IDs it's to: tl_ix.  OUT: C = 0; or C = 1, .A = the error (E_IO: it's to no
; table, or one without IDs).  Rec stays
links_known:
            ldx         tb_n
@column:
            dex
            beq         @ok
            lda         tb_lk,X
            beq         @column
            stx         lc
            jsr         to_at2
            jsr         lt_at
            bcc         :+
            cmp         #E_NOENT
            bne         @done
@bad:
            lda         #E_IO
@done:
            sec
            rts
:
            ldx         lc
            lda         lt_ix
            beq         @bad
            sta         tl_ix,X
            bra         @column

@ok:
            clc
            rts

; .A/.X = the name of the table that column .X is a link to (to_at's in the other bank)
to_at2:
            LDR         lz, tb_to
            txa
; .A/.X = the .A'th 16 bytes from lz on
nth_16:
            ldx         #0
            stx         t2
            asl
            rol         t2
            asl
            rol         t2
            asl
            rol         t2
            asl
            rol         t2
            clc
            adc         lz
            pha
            lda         t2
            adc         lz + 1
            tax
            pla
            rts

; ****************************************************************************
; Row IDs and keys

; Where a search is, kept while another's made: the cursor, and its tree.  Modifies .A, .X, .Y
walk_save:
            ldx         #DEPTH_MAX - 1
:
            lda         cu_lo,X
            sta         wk_cu,X
            lda         cu_hi,X
            sta         wk_cu + DEPTH_MAX,X
            lda         cu_i,X
            sta         wk_cu + 2 * DEPTH_MAX,X
            dex
            bpl         :-
            lda         depth
            sta         wk_depth
            MOVR        wk_kinds, kinds
            ldx         #WK_ZPS - 1
:
            ldy         wk_zp,X
            lda         a:$00,Y
            sta         wk_tree,X
            dex
            bpl         :-
            rts

walk_rest:
            ldx         #DEPTH_MAX - 1
:
            lda         wk_cu,X
            sta         cu_lo,X
            lda         wk_cu + DEPTH_MAX,X
            sta         cu_hi,X
            lda         wk_cu + 2 * DEPTH_MAX,X
            sta         cu_i,X
            dex
            bpl         :-
            lda         wk_depth
            sta         depth
            MOVR        kinds, wk_kinds
            ldx         #WK_ZPS - 1
:
            ldy         wk_zp,X
            lda         wk_tree,X
            sta         a:$00,Y
            dex
            bpl         :-
            rts

wk_zp:      .byte       <tree, <trec, <parts, <rk, <(rk + 1), <rkn
            .assert     * - wk_zp = WK_ZPS, error, "WK_ZPS"

; Skey = the row ID at vp and nothing: before the cell that has it in an index.  OUT: C = 0; or C = 1, .A = E_IO: it isn't one.
; Modifies .A, .X, .Y, t1
id_skey:
            ldx         #KIND_NUMBER
            jsr         val_size
            cmp         #ID_MOST + 1
            bcs         @bad
            tay
            tax
            lda         #V_NONE
            sta         skey,X
:
            dey
            lda         (vp),Y
            sta         skey,Y
            tya
            bne         :-
            clc
            rts

@bad:
            lda         #E_IO
            rts

; The cursor's cell in an index of row IDs: is it the ID's that id_skey was given last (kp: where it still is)?  OUT: C = 0: vp = its
; record's key, whose kind is kinds + 1, .A its bytes; or C = 1: .A = 0, there's none; <> 0, the error
id_cell:
            jsr         t_cell
            bcs         @done
            lda         #KIND_NUMBER
            jsr         val_cmp
            bne         @none
            MOVR        vp, cp
            ldx         #KIND_NUMBER
            jsr         val_past
            ldx         kinds + 1
            jsr         val_size
            cmp         #KEY_MAX + 2
            bcc         @done
            lda         #E_IO
@done:
            rts

@none:
            lda         #0
            sec
            rts

; Lv, lv_n = the key of the record that the row ID at vp is of, in the table that column .X of tb_*'s is a link to.  The walk that's
; going on, and rec, stay.  OUT: C = 0; or C = 1, .A = E_NOENT: it's nobody's; or a disk's error
id_key:
            phx
            jsr         walk_save
            plx
            lda         tl_ix,X
            sta         tree
            lda         tb_dkind,X
            sta         kinds + 1
            jsr         id_find
            bcs         @none
            jsr         lv_take
            clc
@done:
            php
            pha
            jsr         walk_rest
            pla
            plp
            rts

@none:
            cmp         #0
            bne         :+
            lda         #E_NOENT
:
            sec
            bra         @done

; The row ID at vp looked for in tree, an index of them whose records' keys are of kind kinds + 1.  OUT: as id_cell
id_find:
            stz         trec
            lda         #2
            sta         parts
            lda         #KIND_NUMBER
            sta         kinds
            jsr         id_skey
            bcs         :+
            jsr         t_find
            bcs         :+
            LDR         kp, skey
            jmp         id_cell
:
            rts

; Lv = the .A bytes at vp.  Modifies .A, .Y
lv_take:
            sta         lv_n
            tay
:
            dey
            lda         (vp),Y
            sta         lv,Y
            tya
            bne         :-
            rts

; Lv, lv_n = the row ID of lt_*'s record whose key is skey's.  OUT: C = 0: eq <> 0 if there's one (a table with no IDs yet: the longest); or
; C = 1, .A = the error.  Rec stays
key_id:
            jsr         lt_find
            bcs         @done
            lda         eq
            beq         @ok
            jsr         t_cell
            bcs         @done
            LDR         kp, lt_kind
            lda         lt_id
            beq         @longest
            jsr         cell_col
            bcs         @bad                                ; (Every record of its has one)
            ldx         #KIND_NUMBER
            jsr         val_size
            cmp         #ID_MOST + 1
            bcs         @bad
            jsr         lv_take
@ok:
            clc
@done:
            rts

@longest:
            lda         #$83
            sta         lv
            lda         #ID_MOST
            sta         lv_n
            clc
            rts

@bad:
            lda         #E_IO
            sec
            rts

; The record of lt_*'s whose key is skey's looked for: as t_find
lt_find:
            lda         lt_tree
            sta         tree
            lda         lt_kind
            sta         kinds
; Tree's, whose keys are of kind kinds
rec_find:
            lda         #1
            sta         trec
            sta         parts
            jmp         t_find

; Vp = column .A of the record's cell at cp, its table's columns' kinds at kp.  OUT: C = 1: there's nothing in it.  Modifies .A, .X, .Y, t1
cell_col:
            sta         lk
            stz         lc
            jsr         cell_key
@column:
            ldy         lc
            cpy         lk
            beq         @here
            lda         (kp),Y
            tax
            jsr         val_past
            jsr         dc_more
            bcs         @done
            inc         lc
            bra         @column

@here:
            lda         (vp)
            cmp         #V_NONE                             ; (C = 1: that's the highest byte)
@done:
            rts

; Lv, lv_n = the next row ID of database db's (id4 too).  It's given once id_took says so.  OUT: C = 0; or C = 1, .A = E_NOSPC: that was all
id_next:
            lda         db
            asl
            asl
            tax
            ldy         #0
            sec
            php
:
            plp
            lda         db_ids,X
            adc         #0
            sta         id4,Y
            php
            inx
            iny
            cpy         #4
            bne         :-
            plp
            bcc         id_value
            lda         #E_NOSPC
            rts

; Lv, lv_n = the row ID in id4, as a number's kept.  OUT: C = 0.  Modifies .A, .X, .Y
id_value:
            ldx         #3
:
            lda         id4,X
            bne         :+
            dex
            bne         :-
            lda         id4                                 ; (0 to 63 are their own tag)
            cmp         #$40
            bcs         :+
            sta         lv
            lda         #1
            sta         lv_n
            rts
:
            txa
            ora         #$80
            sta         lv
            inx
            inx
            stx         lv_n
            ldx         #3
:
            lda         id4,X
            sta         lv + 1,X
            dex
            bpl         :-
            clc
            rts

; Id4 = the row ID at vp.  Modifies .A, .X, .Y
id_four:
            stz         id4 + 1
            stz         id4 + 2
            stz         id4 + 3
            lda         (vp)
            cmp         #$80
            bcs         :+
            sta         id4
            rts
:
            and         #$03
            tay
:
            iny
            lda         (vp),Y
            sta         id4 - 1,Y
            dey
            dey
            bpl         :-
            rts

; The row ID in id4 is given.  Modifies .A, .X, .Y
id_took:
            lda         db
            asl
            asl
            tax
            ldy         #0
:
            lda         id4,Y
            sta         db_ids,X
            inx
            iny
            cpy         #4
            bne         :-
            rts

; Has each link that the draft at dp gives nrec a record still?  OUT: C = 0; or C = 1, .A = E_NOENT: one hasn't; or the error
links_good:
            lda         dp + 1
            beq         @ok
            lda         tb_n
            sta         lk
@column:
            dec         lk
            beq         @ok
            ldx         lk
            lda         tb_lk,X
            beq         @column
            txa
            clc
            adc         #D_OFF
            tay
            lda         (dp),Y
            beq         @column
            lda         nrc_off,X
            beq         @column
            clc
            adc         #<nrec
            sta         vp
            lda         #>nrec
            adc         #0
            sta         vp + 1
            jsr         id_key
            bcc         @column
            rts

@ok:
            clc
            rts

; ****************************************************************************
; A table made anew (job_run's slices; ix_slice goes through its records)

; Lv, lv_n = what rec's column job_col is to have (0 bytes: nothing), by the job's kind.  OUT: C = 0; or C = 1, .A = the error
rb_value:
            lda         job_kind
            cmp         #JOB_IDS
            bne         :+
            jmp         id_next
:
            stz         lv_n
            ldx         job_col
            lda         rc_off,X
            beq         @ok
            clc
            adc         #<rec
            sta         vp
            lda         #>rec
            adc         #0
            sta         vp + 1
            lda         job_kind
            cmp         #JOB_KEYS
            bne         :+
            jsr         id_key
            bcc         @done
            cmp         #E_NOENT
            bne         @sec
            lda         #E_IO
@sec:
            sec
@done:
            rts
:
            lda         tb_kind,X                           ; A link's: the ID of the record of that key
            tax
            jsr         val_size
            cmp         #KEY_MAX + 2
            bcs         @nobody
            tay
:
            dey
            lda         (vp),Y
            sta         skey,Y
            tya
            bne         :-
            lda         #<lj_to
            ldx         #>lj_to
            jsr         lt_at_kept
            bcs         @done
            jsr         key_id
            bcs         @done
            lda         eq
            bne         @ok
@nobody:
            lda         #E_NOENT
            bra         @sec

@ok:
            clc
            rts

; Lt_at, and skey as it was
lt_at_kept:
            sta         lz
            ldy         #KEY_MAX + 1
:
            lda         skey,Y
            sta         lv,Y
            dey
            bpl         :-
            lda         lz
            jsr         lt_at
            bcs         :++
            ldy         #KEY_MAX + 1
:
            lda         lv,Y
            sta         skey,Y
            dey
            bpl         :-
:
            rts

; Rec, with that: into the new table, and its index.  OUT: C = 0; or C = 1, .A = the error
rb_record:
            jsr         rb_value
            bcs         @done
            stz         n_key                               ; (Its key stays: this may be a rename's before)
            lda         #1
            sta         rb_on
            jsr         nrec_make
            stz         rb_on
            bcs         @done
            lda         job_kind
            cmp         #JOB_IDS
            bne         :+
            jsr         id_took                             ; (Tried first: they're put back after: job_begin's)
:
            lda         job_fit
            beq         :+
            clc
@done:
            rts
:
            jsr         table_tree
            lda         job_tb
            sta         tree
            LDR         vp, nrec + RC_VALUES
            jsr         key_cell
            LDR         nc, nrec
            lda         nrec
            sta         nc_n
            jsr         t_put
            bcs         @done
            lda         job_kind                            ; (Keys have no index: a link's was the link's)
            cmp         #JOB_KEYS
            beq         @ok
            ldy         lv_n
            beq         @ok
:
            dey
            lda         lv,Y
            sta         skey,Y
            tya
            bne         :-
            LDR         vp, nrec + RC_VALUES
            ldx         tb_kind
            jsr         val_size
            sta         t1
            ldx         lv_n
            ldy         #0
:
            lda         (vp),Y
            sta         skey,X
            inx
            iny
            cpy         t1
            bne         :-
            stx         nc_n
            LDR         nc, skey
            lda         job_tree
            sta         tree
            stz         trec
            lda         #2
            sta         parts
            lda         #KIND_NUMBER
            sta         kinds
            lda         tb_kind
            sta         kinds + 1
            jmp         t_put

@ok:
            clc
            rts

; ****************************************************************************
; The links there are

; Rf_* = each link of database db's: its table's name, its column, whether it cascades, the name of the table it's to, and its index's
; tree.  OUT: C = 0; or C = 1, .A = the error.  Rec and tb_* stay
links_all:
            stz         rf_n
            jsr         design_walk
            jsr         t_first
            bcs         @out
@column:
            jsr         t_cell
            bcc         :+
            cmp         #1                                  ; (.A = 0: that was the last)
@out:
            rts
:
            ldx         rf_n
            cpx         #REFS
            bcs         @bad
            jsr         cell_key
            lda         (vp)                                ; NAME/nn
            sec
            sbc         #3
            cmp         #NAME_MAX + 1
            bcs         @bad
            sta         lk
            lda         rf_n
            jsr         rf_name_at
            ldy         #0
@name:
            cpy         lk
            beq         :+
            iny
            lda         (vp),Y
            dey
            sta         (lz),Y
            iny
            bra         @name

@bad:
            lda         #E_IO
            sec
            rts
:
            lda         #0
            sta         (lz),Y
            iny
            iny
            lda         (vp),Y
            and         #$0F
            sta         t1
            asl                                             ; * 10
            asl
            adc         t1
            asl
            sta         t1
            iny
            lda         (vp),Y
            and         #$0F
            adc         t1
            ldx         rf_n
            sta         rf_col,X
            ldx         #KIND_TEXT
            jsr         val_past
            ldx         #KIND_TEXT
            jsr         val_past
            jsr         dc_next
            bcs         @next
            ldx         rf_n
            sta         rf_at,X
            jsr         dc_next
            bcs         @next
            lda         (vp)                                ; It's one: + or -, and the name
            sta         lk
            cmp         #NAME_MAX + 2
            bcs         @bad
            ldy         #1
            ldx         rf_n
            stz         rf_casc,X
            lda         (vp),Y
            cmp         #'+'
            bne         :+
            inc         rf_casc,X
:
            txa
            jsr         rf_to_at
            ldy         #1
@to:
            cpy         lk
            beq         :+
            iny
            lda         (vp),Y
            dey
            dey
            sta         (lz),Y
            iny
            iny
            bra         @to
:
            dey
            lda         #0
            sta         (lz),Y
            inc         rf_n
@next:
            jsr         t_next
            jmp         @column

; Lz, and .A/.X = the place of link .A's table's name, or of the name of the one it's to
rf_name_at:
            pha
            LDR         lz, rf_name
            bra         :+

rf_to_at:
            pha
            LDR         lz, rf_to
:
            pla
            jsr         nth_16
            sta         lz
            stx         lz + 1
            rts

; Is the name at lz the one at .A/.X?  OUT: Z = 1 yes.  Modifies .A, .Y, vp
name_is:
            sta         vp
            stx         vp + 1
            ldy         #0
:
            lda         (lz),Y
            cmp         (vp),Y
            bne         :+
            iny
            cmp         #0
            bne         :-
:
            rts

; May the table in tb_* be dropped?  OUT: C = 0; or C = 1, .A = E_NOTEMPTY: another has a link to it; or the error
linked_to:
            jsr         links_all
            bcs         @done
            stz         ri
@link:
            lda         ri
            cmp         rf_n
            beq         @ok
            jsr         rf_to_at
            jsr         @is
            bne         @next
            lda         ri
            jsr         rf_name_at
            jsr         @is                                 ; (Its own go with it)
            beq         @next
            lda         #E_NOTEMPTY
            sec
@done:
            rts

@next:
            inc         ri
            bra         @link

@ok:
            clc
            rts

@is:
            lda         #<tb_name
            ldx         #>tb_name
            bra         name_is

; ****************************************************************************
; A record removed from a table with row IDs

; Rec's, of the table in tb_*, in a change that's begun: it, and what links to it by a cascading link, and so on.  First what goes is
; found, all of it; then no link that stays may be to any of that.  OUT: C = 0, .A = 0 (and Z): nothing's a link to its table, and
; it's still there; <> 0, they're gone; or C = 1, .A = the error (E_NOTEMPTY; E_TOOBIG: too many)
rm_linked:
            jsr         links_all
            bcs         @done
            ldy         #NAME_MAX
:
            lda         tb_name,Y
            sta         rm_name,Y
            dey
            bpl         :-
            ldx         tb_id
            lda         tb_tree,X
            sta         rm_ix
            lda         tb_kind
            sta         rm_kind
            stz         rm
            stz         ri
@link:                                                      ; What each is to and from
            ldx         ri
            cpx         rf_n
            beq         @found
            txa
            jsr         rf_to_at
            jsr         lt_at
            bcs         @lost
            ldx         ri
            lda         lt_ix
            sta         rf_toix,X
            cmp         rm_ix
            bne         :+
            inc         rm
:
            txa
            jsr         rf_name_at
            jsr         lt_at
            bcs         @lost
            ldx         ri
            lda         lt_tree
            sta         rf_from,X
            lda         lt_ix
            sta         rf_ix,X
            lda         lt_kind
            sta         rf_kind,X
            inc         ri
            bra         @link

@lost:
            cmp         #E_NOENT
            bne         :+
@bad:
            lda         #E_IO
:
            sec
@done:
            rts

@found:
            lda         rm
            bne         :+
            clc
            rts
:
            ldx         tb_id
            lda         rc_off,X
            beq         @bad
            clc
            adc         #<rec
            sta         vp
            lda         #>rec
            adc         #0
            sta         vp + 1
            jsr         id_four
            lda         #1
            jsr         BANKS_ALLOC
            bcs         @done
            sta         q_bank
            stz         qn
            stz         qn + 1
            lda         rm_ix
            jsr         q_add
            lda         #RM_FIND
            jsr         rm_pass
            bcs         :+
            lda         #RM_LOOK
            jsr         rm_pass
            bcs         :+
            lda         #RM_OUT
            jsr         rm_pass
            bcs         :+
            lda         #1
:
            php
            pha
            lda         q_bank
            ldx         #1
            jsr         BANKS_FREE
            pla
            plp
            rts

; One go over all that's to go (which grows as RM_FIND goes on), .A (RM_*), and what links to each.  OUT: C = 0; or C = 1, .A = the error
rm_pass:
            sta         rm_go
            stz         qi
            stz         qi + 1
@one:
            lda         qi
            cmp         qn
            bne         :+
            lda         qi + 1
            cmp         qn + 1
            bne         :+
            clc
            rts
:
            stz         ri
@link:                                                      ; Each link that's to its table, if it's one this go is for: those that cascade are followed
            lda         ri                                  ; (RM_FIND, RM_OUT: from tables with row IDs, and without), and the others looked at
            cmp         rf_n
            beq         @linked
            jsr         q_get
            ldx         ri
            lda         rf_toix,X
            cmp         qt
            bne         @next
            ldy         rm_go
            lda         rf_casc,X
            beq         @plain
            cpy         #RM_LOOK
            beq         @next
            lda         rf_ix,X
            beq         @leaf
            cpy         #RM_FIND
            bne         @next
            bra         @open

@leaf:
            cpy         #RM_OUT
            bne         @next
            bra         @open

@plain:
            cpy         #RM_LOOK
            bne         @next
@open:
            jsr         ln_open
            bcs         @done
@cell:
            jsr         ln_key
            bcs         @last
            lda         rm_go
            cmp         #RM_OUT
            beq         @out
            jsr         walk_save
            jsr         @go
            bcs         @done
            jsr         walk_rest
            jsr         t_next
            bra         @cell

@out:                                                       ; (Its cell in the index goes too: the next is the first, then)
            lda         ri
            jsr         rf_name_at
            jsr         rm_rec
            bcs         @done
            bra         @link

@last:
            cmp         #1                                  ; (.A = 0: that was the last)
            bcs         @done
@next:
            inc         ri
            bra         @link

@linked:
            lda         rm_go
            cmp         #RM_OUT
            bne         :+
            jsr         rm_own
            bcs         @done
:
            inc         qi
            bne         :+
            inc         qi + 1
:
            jmp         @one

@done:
            rts

@go:
            lda         rm_go                               ; (RM_FIND, or RM_LOOK)
            bne         rm_look
; Skey's record, of the table link ri is of, goes too
            jsr         ln_id
            bcs         :+
            ldx         ri
            lda         rf_ix,X
            jmp         q_add
:
            rts

; Does skey's record, of the table link ri is of, go?  OUT: C = 0 yes; or C = 1, .A = E_NOTEMPTY: no; or the error
rm_look:
            ldx         ri
            lda         rf_ix,X
            beq         @leaf
            jsr         ln_id
            bcs         @done
            jsr         q_has
            bcc         @done
@stays:
            lda         #E_NOTEMPTY
            sec
@done:
            rts

@bad:
            lda         #E_IO
            sec
            rts

@leaf:                                                      ; It has no row ID: it goes if a link of its that cascades is to one that does
            jsr         ln_from
            bcs         @done
            jsr         lt_find
            bcs         @done
            lda         eq
            beq         @bad
            stz         rm
@link:
            ldx         rm
            cpx         rf_n
            beq         @stays
            lda         rf_casc,X
            beq         @next
            lda         rf_from,X
            ldy         ri
            cmp         rf_from,Y
            bne         @next
            jsr         t_cell
            bcs         @bad
            ldx         rm
            lda         rf_col,X
            jsr         cell_col
            bcs         @next
            jsr         id_four
            jsr         q_has
            bcc         @done
@next:
            inc         rm
            bra         @link

; ---- A link's records

; The cursor on the first of link ri's index with the ID in id4: qv, too.  OUT: C = 0; or C = 1, .A = the error
ln_open:
            jsr         id_value
            ldy         #ID_MOST - 1
:
            lda         lv,Y
            sta         qv,Y
            dey
            bpl         :-
            ldx         ri
            lda         rf_kind,X
            tay
            lda         rf_at,X
; The cursor in the index .A of row IDs, of keys of kind .Y, before qv's
ix_open:
            sta         tree
            sty         kinds + 1
            stz         trec
            lda         #2
            sta         parts
            lda         #KIND_NUMBER
            sta         kinds
            LDR         vp, qv
            jsr         id_skey
            bcs         :+
            jmp         t_find
:
            rts

; Skey = the key in the cursor's cell, if that's of the ID in qv.  OUT: C = 0; or C = 1, .A = 0: it isn't; <> 0, the error
ln_key:
            LDR         kp, qv
            jsr         id_cell
            bcs         @done
            tay
:
            dey
            lda         (vp),Y
            sta         skey,Y
            tya
            bne         :-
            clc
@done:
            rts

; Lt_* = the table link ri is of.  Skey stays.  OUT: C = 0; or C = 1, .A = the error
ln_from:
            lda         ri
            jsr         rf_name_at
            jmp         lt_at_kept

; Id4 = the row ID of its record whose key is skey's.  OUT: C = 0; or C = 1, .A = the error
ln_id:
            jsr         ln_from
            bcs         @done
            jsr         key_id
            bcs         @done
            lda         eq
            beq         @bad
            LDR         vp, lv
            jsr         id_four
            clc
@done:
            rts

@bad:
            lda         #E_IO
            sec
            rts

; ---- What's to go

; Qt, id4 = number qi of it.  Modifies .A, .X, lz
q_get:
            lda         qi
            sta         lz
            lda         qi + 1
            jsr         q_here
            lda         (lz)
            sta         qt
            ldx         #0
:
            jsr         q_plane
            lda         (lz)
            sta         id4,X
            inx
            cpx         #4
            bne         :-
            rts

; Lz's high byte: page .A of its first bytes, the tables'; its bank there
q_here:
            clc
            adc         #>Q_TREES
            sta         lz + 1
            lda         q_bank
            sta         $00
            rts

; Lz on to the same one's next byte
q_plane:
            clc
            lda         lz + 1
            adc         #Q_PAGES
            sta         lz + 1
            rts

; Is the ID in id4 among it?  (No two records of a database have one.)  OUT: C = 0 yes; C = 1 no.  Modifies .A, .X, .Y, lz
q_has:
            stz         lz
            lda         #Q_PAGES
            jsr         q_here
            ldy         #0
@look:
            cpy         qn
            bne         :+
            lda         lz + 1
            sbc         #>Q_IDS                             ; (C = 1: they're equal)
            cmp         qn + 1
            beq         @no
:
            lda         (lz),Y
            cmp         id4
            beq         @low
@next:
            iny
            bne         @look
            inc         lz + 1
            bra         @look

@low:                                                       ; Its lowest byte: and the others?
            lda         lz + 1
            pha
            ldx         #1
:
            jsr         q_plane
            lda         (lz),Y
            cmp         id4,X
            bne         @not
            inx
            cpx         #4
            bne         :-
            pla
            clc
            rts

@not:
            pla
            sta         lz + 1
            bra         @next

@no:
            sec
            rts

; The ID in id4, of the table whose index of them is .A, among it, if it isn't yet.  OUT: C = 0; or C = 1, .A = E_TOOBIG
q_add:
            pha
            jsr         q_has
            pla
            bcc         @ok
            ldx         qn + 1
            cpx         #Q_PAGES
            bcs         @big
            pha
            lda         qn
            sta         lz
            txa
            jsr         q_here
            pla
            sta         (lz)
            ldx         #0
:
            jsr         q_plane
            lda         id4,X
            sta         (lz)
            inx
            cpx         #4
            bne         :-
            inc         qn
            bne         @ok
            inc         qn + 1
@ok:
            clc
            rts

@big:
            lda         #E_TOOBIG
            rts

; ---- Out

; Number qi of what's to go removed: its key from its table's row IDs.  OUT: C = 0; or C = 1, .A = the error
rm_own:
            jsr         q_get
            jsr         id_value
            ldy         #ID_MOST - 1
:
            lda         lv,Y
            sta         qv,Y
            dey
            bpl         :-
            LDR         lz, rm_name
            ldy         rm_kind
            lda         qt
            cmp         rm_ix
            beq         @is
            ldx         #0
:
            cmp         rf_ix,X                             ; (It's of one that has a link)
            beq         :+
            inx
            bra         :-
:
            ldy         rf_kind,X
            phy
            txa
            jsr         rf_name_at
            ply
            lda         qt
@is:
            jsr         ix_open
            bcs         :+
            jsr         ln_key
            bcc         rm_rec
            cmp         #0
            bne         :+
            lda         #E_IO
:
            sec
            rts

; Skey's record of the table called what's at lz removed.  OUT: C = 0; or C = 1, .A = the error
rm_rec:
            ldy         #KEY_MAX + 1
:
            lda         skey,Y
            sta         lv,Y
            dey
            bpl         :-
            iny
:
            lda         (lz),Y
            sta         word,Y
            beq         :+
            iny
            bra         :-
:
            sty         wlen
            FAR1        table_load
            bcs         @done
            ldy         #KEY_MAX + 1
:
            lda         lv,Y
            sta         skey,Y
            dey
            bpl         :-
            jsr         table_tree
            jsr         t_find
            bcs         @done
            lda         eq
            beq         @bad
            jsr         rec_load
            bcs         @done
            lda         #1
            sta         a_old
            stz         a_new
            jsr         rec_apply
            bcs         @done
            FAR1        log_drop
            clc
@done:
            rts

@bad:
            lda         #E_IO
            sec
            rts
