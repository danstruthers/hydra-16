; ****************************************************************************
; follow.s - HyBase's links followed in a question (docs/design/plans/HYBASE.md, section 18), in its second bank: student.team.name is
; a column of the record that the link in column student is to, or of the one that that's to.
;
; Such a name is made into a path as the question's taken apart (fp_make): for each link on it, the table it's to (ft_*: the trees to look
; in) and the column there.  So a record's value is two searches a link (follow), by the row ID and then the key, and no design is read
; again.  The records found last are kept (fr_*): a line with three columns of one of them looks for it once.
;
; Who shows a value, or compares it, asks for column FP_COL: tb_*'s one more, past any table's, which follow and fp_make make like the path's
; last.  All this is good as long as the question is (cur_fid, epoch): one taken apart starts with none of it.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "hybase.inc"

FT_MAX          = (TREES - 1) / 3                           ; The tables that can be linked to: each has a tree and its row IDs' index, and ...
FT_NAME         = 0                                         ;   its link an index of its own.  Each one's name ...
FT_TREE         = 16                                        ;   its tree ...
FT_IX           = 17                                        ;   its row IDs' index ...
FT_KIND         = 18                                        ;   and its columns' kinds, as they're kept
FT_SIZE         = 64
FP_ALL          = FP_MAX * (LINKS_MAX + 1)
FR_MAX          = 4                                         ; The records kept
FR_LOOKS        = 2                                         ; What finding one is, of what a request may look at
.assert FT_KIND + COLS_MAX <= FT_SIZE, error, "FT_SIZE"
.assert FP_ALL <= 256 - 16, error, "follow.s: a path's place is a byte"

.bss
ft_n:       .res        1                                   ; The tables the question's paths go to ...
ft_all:     .res        FT_MAX * FT_SIZE
fp_n:       .res        1                                   ; Its paths ...
fp_col:     .res        FP_ALL                              ; each one's columns, FP_MAX apart: the first the question's own table's
                                                            ;   (after the last: NONE) ...
fp_to:      .res        FP_ALL                              ; the table that one's a link to, from 1 (0: it isn't one) ...
fp_dk:      .res        FP_MAX                              ; and the last one's kind, as it was declared
fr_t:       .res        FR_MAX                              ; A record kept: its table, as fp_to (0: none) ...
fr_id:      .res        FR_MAX * 4                          ; its row ID ...
fr_next:    .res        1                                   ; (the one that the next goes over) ...
fr_rec:     .res        FR_MAX * 256                        ; and its cell
fk:         .res        1                                   ; The path ...
fi:         .res        1                                   ; where on it: its column's place in fp_* ...
ft:         .res        1                                   ; the table there ...
fw:         .res        1                                   ; and where in word
f_link:     .res        16                                  ; The table a column found is a link to

.segment "CODE2"
; ****************************************************************************
; A path made

; The path in word whose first column is col, its first . at word + .X.  OUT: C = 0: .A = FOLLOW + its number, .X = where in word it ends, and column
; FP_COL is its last; or C = 1, .A = E_INVAL (a column there isn't, one that's no link, too many of them), or a disk's.  Rec stays
fp_make:
            stx         fw
            ldx         fp_n
            cpx         #FP_MAX
            bcs         @bad
            txa
            bne         :+
            stz         ft_n                                ; (The question's first)
            stz         fr_t
            stz         fr_t + 1
            stz         fr_t + 2
            stz         fr_t + 3
            .assert     FR_MAX = 4, error, "FR_MAX"
:
            stx         fk
            stx         fi
            ldx         col
            lda         tb_lk,X
            beq         @bad
            txa
            ldy         fi
            sta         fp_col,Y
            jsr         to_at2
@link:                                                      ; It's a link to the table called what's at .A/.X
            jsr         ft_get
            bcs         @done
            ldx         fi
            sta         fp_to,X
            sta         ft
            ldx         fw
            lda         word,X
            cmp         #'.'
            bne         @end
@column:                                                    ; So on, to a column of that one's
            lda         fi
            clc
            adc         #FP_MAX
            bcs         @bad
            cmp         #FP_ALL
            bcs         @bad
            sta         fi
            inc         fw
            jsr         ft_col
            bcs         @done
            lda         f_link
            beq         @plain
            lda         #<f_link
            ldx         #>f_link
            bra         @link

@bad:
            lda         #E_INVAL
            sec
@done:
            rts

@plain:
            ldx         fi
            stz         fp_to,X
            ldx         fw
            lda         word,X
            cmp         #'.'
            beq         @bad
@end:
            lda         fi                                  ; Its end marked
            clc
            adc         #FP_MAX
            bcs         :+
            cmp         #FP_ALL
            bcs         :+
            tax
            lda         #NONE
            sta         fp_col,X
:
            inc         fp_n
            jsr         fp_last
            lda         fk
            ora         #FOLLOW
            ldx         fw
            clc
            rts

; Kp = table .A's (from 1) in ft_all.  Modifies .A
ft_at:
            dec
            sta         kp + 1
            lda         #0
            lsr         kp + 1
            ror
            lsr         kp + 1
            ror
            clc
            adc         #<ft_all
            sta         kp
            lda         kp + 1
            adc         #>ft_all
            sta         kp + 1
            rts

; .A = the number of the table called what's at .A/.X, from 1: in ft_all, put there if it isn't.  OUT: C = 0; or C = 1, .A = the error (E_IO: a link to
; none, or one without row IDs)
ft_get:
            sta         lz
            stx         lz + 1
            stz         ft
@one:
            lda         ft
            inc         ft
            cmp         ft_n
            beq         @new
            lda         ft
            jsr         ft_at
            ldy         #0
:
            lda         (kp),Y
            cmp         (lz),Y
            bne         @one
            iny
            cmp         #0
            bne         :-
            bra         @is

@new:
            cmp         #FT_MAX
            bcs         @bad
            lda         lz
            ldx         lz + 1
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
            lda         lt_ix
            beq         @bad
            lda         ft
            jsr         ft_at
            ldy         #FT_KIND + COLS_MAX - 1
:
            lda         lt_kind - FT_KIND,Y
            sta         (kp),Y
            dey
            cpy         #FT_KIND
            bcs         :-
            lda         lt_ix                               ; (.Y = FT_IX)
            sta         (kp),Y
            dey
            lda         lt_tree
            sta         (kp),Y
            .assert     FT_IX = FT_KIND - 1 .and FT_TREE = FT_IX - 1 .and FT_NAME = 0, error, "ft_get"
:
            dey
            lda         lt_name,Y
            sta         (kp),Y
            tya
            bne         :-
            inc         ft_n
@is:
            lda         ft
            clc
            rts

; Table ft's column that's called what's at word + fw (to its end, a ., a , or an =): fp_col at fi, fp_dk; f_link the name of what it's a link to (empty: it's
; none), and fw at its end.  OUT: C = 0; or C = 1, .A = E_INVAL: there's none; or a disk's error
ft_col:
            lda         ft
            jsr         ft_at
            MOVR        lz, kp
            ldx         fi
            lda         #NONE
            sta         fp_col,X
            jsr         dw_find
@column:
            bcs         @done
            ldx         fi
            inc         fp_col,X
            jsr         dw_col
            bcs         @last
            lda         (vp)                                ; Is this one it?
            sta         t1
            ldx         fw
            ldy         #0
:
            cpy         t1
            beq         @end
            iny
            lda         (vp),Y
            cmp         word,X
            bne         @next
            inx
            bra         :-

@end:
            lda         word,X
            beq         @is
            cmp         #'.'
            beq         @is
            cmp         #','
            beq         @is
            cmp         #'='
            beq         @is
@next:
            jsr         t_next
            bra         @column

@last:
            tax
            bne         @done
            lda         #E_INVAL
@done:
            sec
            rts

@is:
            stx         fw
            ldx         #KIND_TEXT
            jsr         val_past
            lda         (vp)
            ldx         fk
            sta         fp_dk,X
            stz         f_link
            jsr         dc_next                             ; (Its tree, and what it's a link to)
            bcs         @ok
            jsr         dc_next
            bcs         @ok
            lda         (vp)                                ; (+ or -, and its name)
            tay
            cpy         #NAME_MAX + 2
            bcs         @bad
            lda         #0
            sta         f_link - 1,Y
:
            lda         (vp),Y
            dey
            beq         @ok
            sta         f_link - 1,Y
            bra         :-

@ok:
            clc
            rts

@bad:
            lda         #E_IO
            rts

; Column FP_COL made as path fk's last, at fi.  Modifies .A, .X, .Y, kp
fp_last:
            ldx         fk
            lda         fp_dk,X
            sta         tb_kind + FP_COL
            ldx         fi
            lda         fp_to,X
            sta         tb_lk + FP_COL                      ; (<> 0: a link)
            beq         @done
            jsr         ft_at
            ldy         #FT_KIND
            lda         (kp),Y
            sta         tb_dkind + FP_COL
            dey
            lda         (kp),Y
            sta         tl_ix + FP_COL
            ldy         #NAME_MAX
:
            lda         (kp),Y
            sta         tb_to + FP_COL * 16,Y
            dey
            bpl         :-
            lda         #KIND_NUMBER
            sta         tb_kind + FP_COL
@done:
            rts

; ****************************************************************************
; A record's value

; What rec has by path .X: its bytes at vp (in fr_rec, till the next), .A of them, 0 for nothing (a link on the way, or the value); and column FP_COL is the path's last.
; OUT: C = 0; or C = 1, .A = the error.  The walk that's going on, and rec, stay
follow:
            stx         fk
            stx         fi
            ldy         fp_col,X
            lda         rc_off,Y
            beq         @none
            clc
            adc         #<rec
            sta         vp
            lda         #>rec
            adc         #0
            sta         vp + 1
@link:                                                      ; Vp: a row ID
            ldx         fi
            lda         fp_to,X
            sta         ft
            jsr         id_four
            jsr         fr_get
            bcs         @done
            lda         ft                                  ; Its record's column
            jsr         ft_at
            clc
            lda         kp
            adc         #FT_KIND
            sta         kp
            bcc         :+
            inc         kp + 1
:
            lda         fi
            clc
            adc         #FP_MAX
            sta         fi
            tax
            lda         fp_col,X
            jsr         cell_col
            bcs         @none
            lda         fi                                  ; Another after it?
            adc         #FP_MAX
            bcs         @last
            cmp         #FP_ALL
            bcs         @last
            tax
            lda         fp_col,X
            cmp         #NONE
            bne         @link
@last:
            jsr         fp_last
            ldx         tb_kind + FP_COL
            jsr         val_size
            clc
@done:
            rts

@none:
            lda         #0
            clc
            rts

; Cp = record .X's of those kept.  OUT: C = 0.  Modifies .A
fr_at:
            lda         #<fr_rec
            sta         cp
            txa
            clc
            adc         #>fr_rec
            sta         cp + 1
            rts

; Cp = the cell of table ft's record whose row ID is id4's (and at vp): one that's kept, or looked for and kept.  OUT: C = 0; or C = 1, .A = the
; error (E_IO: there's none)
fr_get:
            ldx         #FR_MAX - 1
@one:
            lda         fr_t,X
            cmp         ft
            bne         @next
            txa
            asl
            asl
            tay
            lda         fr_id,Y
            cmp         id4
            bne         @next
            lda         fr_id + 1,Y
            cmp         id4 + 1
            bne         @next
            lda         fr_id + 2,Y
            cmp         id4 + 2
            bne         @next
            lda         fr_id + 3,Y
            cmp         id4 + 3
            beq         fr_at
@next:
            dex
            bpl         @one
            sec
            lda         looks
            sbc         #FR_LOOKS
            bcs         :+
            lda         #0
:
            sta         looks
            jsr         walk_save
            jsr         @find
            php
            pha
            jsr         walk_rest
            pla
            plp
            rts

@find:
            lda         ft                                  ; Its key, by the ID
            jsr         ft_at
            ldy         #FT_TREE
            lda         (kp),Y
            pha
            iny
            lda         (kp),Y
            sta         tree
            iny
            lda         (kp),Y
            sta         kinds + 1
            jsr         id_find
            plx
            bcs         @none
            stx         tree
            tay
:
            dey
            lda         (vp),Y
            sta         skey,Y
            tya
            bne         :-
            lda         kinds + 1                           ; ... and its record, by that
            sta         kinds
            jsr         rec_find
            bcs         @done
            lda         eq
            beq         @bad
            jsr         t_cell
            bcs         @none
            lda         (cp)
            cmp         #RC_VALUES + 1
            bcc         @bad
            cmp         #REC_MAX + 1
            bcs         @bad
            lda         fr_next
            inc
            and         #FR_MAX - 1
            sta         fr_next
            tax
            MOVR        kp, cp
            jsr         fr_at
            lda         (kp)
            tay
:
            dey
            lda         (kp),Y
            sta         (cp),Y
            tya
            bne         :-
            lda         ft
            sta         fr_t,X
            txa
            asl
            asl
            tay
            ldx         #0
:
            lda         id4,X
            sta         fr_id,Y
            iny
            inx
            cpx         #4
            bne         :-
            clc
@done:
            rts

@none:
            tax
            bne         @sec
@bad:
            lda         #E_IO
@sec:
            sec
            rts
