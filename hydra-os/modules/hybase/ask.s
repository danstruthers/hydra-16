; ****************************************************************************
; ask.s - HyBase's second bank, its questions' part (pages.s is the trees'): the records a name picks, one after another
; (a_next), and whether one's right (a_right).  A name's conditions are c_*, made by hybase.s (conds).
;
; The first condition gives the order, if its column is the key or has an index: the walk starts at its least value,
; and ends past its greatest.  Else it's the table's order, and all of it is looked at.
;
; A walk starts after the last cell looked at (last, if a_has), so it can stop anywhere and go on at another request:
; the caller keeps last (its fid's f_last).  It stops too when it's looked for long enough (looks: a record is 1, a page
; read from the file PAGE_LOOKS), so that whoever else is waiting has a turn: E_AGAIN.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "hybase.inc"

.zeropage
ci:         .res        1                                   ; The condition looked at
an:         .res        1                                   ; Bytes to copy

.bss
a_on:       .res        1                                   ; <> 0: the walk's begun, its cursor there
a_ix:       .res        1                                   ; The index's tree it goes by (0: the table's own)
a_by:       .res        1                                   ; <> 0: the first condition gives its order
a_key:      .res        1                                   ; An index's cell's key: where in last
ix_lo:      .res        DEPTH_MAX                           ; The index's cursor, while the table's is used
ix_hi:      .res        DEPTH_MAX
ix_i:       .res        DEPTH_MAX
ix_depth:   .res        1

.segment "CODE2"

; A walk from after last (a_has <> 0), or from its beginning
a_start:
            stz         a_on
            rts

; The next record the name picks: rec, rc_off, and last its cell.  OUT: C = 0; or C = 1: .A = 0, there are no more;
; E_AGAIN, it's looked for long enough (last: how far); or an error
a_next:
            lda         looks
            bne         :+
            lda         #E_AGAIN
            sec
            rts
:
            dec         looks
            lda         a_on
            bne         @on
            inc         a_on
            jsr         a_order
            jsr         a_tree
            lda         a_has
            bne         @after
            lda         a_by
            beq         @first
            lda         c_flags
            and         #C_LOW
            beq         @first
            ldx         #0                                  ; From the first condition's least: its value, and (an
            jsr         c_lowp                              ;   index's) no key, which comes before any
            MOVR        vp, kp
            ldx         kinds
            jsr         val_size
            sta         an
            ldy         #0
:
            lda         (kp),Y
            sta         skey,Y
            iny
            cpy         an
            bne         :-
            lda         #V_NONE
            sta         skey,Y
            jsr         t_find
            bra         @there

@first:
            jsr         t_first
            bra         @there

@after:
            ldy         #0
:
            lda         last,Y
            sta         skey,Y
            iny
            bpl         :-                                  ; (All 128 it may have)
            jsr         t_find
            bcs         @done
            lda         eq
            beq         @there
            jsr         t_next
            bra         @there

@on:
            lda         a_ix
            beq         :+
            jsr         ix_back
:
            jsr         t_next
@there:
            bcs         @done
            lda         a_ix
            bne         @index
            jsr         rec_load
            bcs         @done
            LDR         vp, rec + RC_VALUES
            ldx         kinds
            jsr         val_size
            sta         last_n
            tay
:
            lda         rec + RC_VALUES - 1,Y
            sta         last - 1,Y
            dey
            bne         :-
            lda         a_by
            bne         :+
            jmp         @right
:
            LDR         cp, rec + RC_VALUES                 ; Past the last there can be?
            ldx         #0
            jsr         c_past
            bcs         @end
            jmp         @right

@end:
            lda         #0
            sec
@done:
            rts

@index:
            jsr         t_cell
            bcs         @done
            MOVR        vp, cp                              ; Its value, then its record's key
            ldx         kinds
            jsr         val_size
            sta         a_key
            clc
            adc         cp
            sta         vp
            lda         cp + 1
            adc         #0
            sta         vp + 1
            ldx         kinds + 1
            jsr         val_size
            clc
            adc         a_key
            bcs         @bad
            cmp         #LAST_SIZE + 1
            bcs         @bad
            sta         last_n
            tay
:
            dey
            lda         (cp),Y
            sta         last,Y
            cpy         #0
            bne         :-
            LDR         cp, last
            ldx         #0
            jsr         c_past
            bcs         @end
            jsr         ix_keep                             ; The record, from the table
            jsr         table_tree
            ldx         a_key
            ldy         #0
:
            lda         last,X
            sta         skey,Y
            inx
            iny
            cpx         last_n
            bne         :-
            jsr         t_find
            bcs         @done
            lda         eq
            beq         @bad                                ; (An index has records there are)
            jsr         rec_load
            bcs         @done
@right:
            jsr         a_right
            bcc         @yes
            cmp         #0
            bne         @done
            jmp         a_next

@yes:
            rts

@bad:
            lda         #E_IO
            sec
            rts

; Whose order it goes in: a_by, a_ix
a_order:
            stz         a_by
            stz         a_ix
            lda         q_nc
            beq         @done
            ldx         c_col
            bmi         @done                               ; (One that links lead to: the table's order)
            beq         @by
            lda         tb_tree,X
            beq         @done
            sta         a_ix
@by:
            inc         a_by
@done:
            rts

; The search's tree: the walk's
a_tree:
            lda         a_ix
            beq         table_tree
            ldx         c_col
; The search's tree: column .X's index.  Keeps .X
col_tree:
            lda         tb_tree,X
            sta         tree
            stz         trec
            lda         #2
            sta         parts
            lda         tb_kind,X
            sta         kinds
            lda         tb_kind
            sta         kinds + 1
            rts

; The search's tree: the table's (tb_*).  Modifies .A
table_tree:
            lda         tb_tree
            sta         tree
            lda         #1
            sta         trec
            sta         parts
            lda         tb_kind
            sta         kinds
            LDR         rk, tb_kind
            lda         tb_n
            sta         rkn
            rts

; The cursor kept (the index's) ...
ix_keep:
            ldx         depth
            stx         ix_depth
:
            lda         cu_lo - 1,X
            sta         ix_lo - 1,X
            lda         cu_hi - 1,X
            sta         ix_hi - 1,X
            lda         cu_i - 1,X
            sta         ix_i - 1,X
            dex
            bne         :-
            rts

; ... and back (ix_back: with its tree)
ix_back:
            jsr         ix_rest
            bra         a_tree

ix_rest:
            ldx         ix_depth
            stx         depth
:
            lda         ix_lo - 1,X
            sta         cu_lo - 1,X
            lda         ix_hi - 1,X
            sta         cu_hi - 1,X
            lda         ix_i - 1,X
            sta         cu_i - 1,X
            dex
            bne         :-
            rts

; ****************************************************************************
; Conditions

; Is rec right: is each condition true of it?  OUT: C = 0 yes; C = 1: .A = 0 no, else an error
a_right:
            stz         ci
            stz         t_err
@one:
            ldx         ci
            cpx         q_nc
            beq         @yes
            ldy         c_col,X
            bmi         @follow
            lda         rc_off,Y
            beq         @no                                 ; (Nothing: true of no condition)
            clc
            adc         #<rec
            sta         cp
            lda         #>rec
            adc         #0
            sta         cp + 1
@value:
            lda         c_flags,X
            and         #C_LOW | C_START
            cmp         #C_LOW                              ; (With C_START, c_past looks at it all)
            bne         :+
            jsr         c_lowp
            lda         tb_kind,Y
            jsr         val_cmp
            bmi         @no
            ldx         ci
:
            jsr         c_past
            bcs         @no
            inc         ci
            bra         @one

@follow:                                                    ; One that links lead to
            tya
            and         #<~FOLLOW
            tax
            jsr         follow
            bcs         @done
            tax
            beq         @no
            MOVR        cp, vp
            ldx         ci
            ldy         #FP_COL
            bra         @value

@yes:
            lda         t_err                               ; (A number that isn't one)
            cmp         #1
            rts

@no:
            lda         t_err
            sec
@done:
            rts

; Is the value at cp past all condition .X is true of: past its greatest; or (a start) not one that starts so?
; OUT: C = 1 yes.  Modifies .A, .X, .Y, kp
c_past:
            lda         c_flags,X
            and         #C_START
            bne         @start
            lda         c_flags,X
            and         #C_HIGH
            beq         @no
            lda         c_hlo,X
            sta         kp
            lda         c_hhi,X
            sta         kp + 1
            ldy         c_col,X
            bpl         :+
            ldy         #FP_COL
:
            lda         tb_kind,Y
            jsr         val_cmp
            beq         @no
            bmi         @no
@yes:
            sec
            rts

@start:
            jsr         c_lowp
            lda         (cp)
            cmp         (kp)
            bcc         @yes
            lda         (kp)
            tay
:
            lda         (cp),Y
            cmp         (kp),Y
            bne         @yes
            dey
            bne         :-
@no:
            clc
            rts

; kp = condition .X's least.  Modifies .A
c_lowp:
            lda         c_llo,X
            sta         kp
            lda         c_lhi,X
            sta         kp + 1
            rts
