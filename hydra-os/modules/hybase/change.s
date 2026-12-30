; ****************************************************************************
; change.s - HyBase's first bank, its changes' part: what's written to a record, to its values, or to a database's ctl, and
; what's made, renamed and removed (docs/design/plans/HYBASE.md, section 6).  write.s, in the second bank, does it to the file.
;
; A file open for writing has a draft (DRAFTS of them): the line it's in, and the values of the lines before it, each looked
; at as it came.  The record is changed as the file closes, whole, and saved.  So a record's never seen half written, and two
; programs that each write other columns of one both have theirs.  A line that's wrong is its write's error, and then the
; close changes nothing.  A database's ctl does each line as it comes, a save each.
;
; What's done to the file is between chg_begin and chg_end, which saves it, or puts it back as it was.  A database being changed has
; two sets of roots: those it was saved with, which everyone reads by, and the change's (view).  So a change can go on from one
; request to another.  It has a holder then (t_own: a file), and nobody else can change the database: a transaction's is the
; file new, and its tree is NAME/N/.  What's changed there isn't saved until a line, save, to its ctl; and it's all undone as new is
; closed.  A file of many records' values, written (d_row), is one too, which saves as it's closed.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "numbers.inc"
.include "hybase.inc"

.zeropage
dp:         .res        2                                   ; A draft (0: none)
lp:         .res        2                                   ; A line: what's still to look at
            .assert     * <= $70, error, "HyBase's zero page runs into the numbers library's"

.bss
drafts:     .res        DRAFTS * D_SIZE
d_left:     .res        2                                   ; A write's bytes still to come ...
d_i:        .res        1                                   ;   and the place in the piece here
d_len:      .res        2                                   ; A value's text's length
vbuf:       .res        256                                 ; A value
vsize:      .res        1
v_next:     .res        2                                   ; The next value's text ...
v_last:     .res        1                                   ;   (<> 0: there's none) ...
v_k:        .res        1                                   ;   and which it is
v_old:      .res        1                                   ; (d_put: the bytes of the one that was there)
wat:        .res        1                                   ; A place in word
cmd:        .res        1
job_db:     .res        1                                   ; An index being made: its database + 1 (0: none is) ...
job_fid:    .res        1                                   ;   the ctl's file ...
job_client: .res        1                                   ;   whose write it is ...
job_done:   .res        2                                   ;   how much of that was done with the line that began it ...
job_name:   .res        16                                  ;   the table ...
job_col:    .res        1
job_tree:   .res        1                                   ; the index's tree ...
job_tb:     .res        1                                   ; and its own, if it's made anew ...
job_kind:   .res        1                                   ; which is for what (JOB_*)
job_ids:    .res        4                                   ; The last row ID given before it
lj_name:    .res        16                                  ; A link's: its table ...
lj_col:     .res        1                                   ; its column ...
lj_to:      .res        16                                  ; the table it's to ...
lj_casc:    .res        1                                   ; what tb_lk is to be ...
lj_first:   .res        1                                   ; and the job_kind it begins with
t_last:     .res        2                                   ; The last transaction's number: four digits, two to a byte

.code
; ****************************************************************************
; A change

; Database db is to be changed: its maps made, if this is the first.  OUT: C = 0, .A <> 0 (and Z): they were, so what parse and
; f_ready found is gone (ask them again); or C = 1, .A = the error (E_ROFS, E_IO, E_BUSY: another's changing it; or what spoiled the
; transaction)
chg_begin:
            ldx         db
            lda         db_ro,X
            beq         :+
            jmp         ro_err
:
            lda         t_own,X
            bne         chg_held
; As chg_begin, for a database nobody's changing
chg_new:
            ldx         db
            lda         db_map,X
            beq         @first
            FAR2        chg_start
            bcs         @done
            lda         #0
@done:
            rts

@first:
            jsr         map_make
            bcs         @done
            FAR2        chg_start
            bcs         @done
            lda         #1
            rts

; (It has a holder: is it this one?)
chg_held:
            lda         view
            beq         t_busy
            jsr         job_on
            beq         t_busy
            lda         t_bad,X
            cmp         #1
            bcs         :+
            stz         chg                                 ; (.A = 0)
:
            rts

t_busy:
            lda         #E_BUSY
            sec
            rts

; The error of a database whose db_ro is .A.  OUT: C = 1
ro_err:
            cmp         #RO_DISK
            beq         :+
            lda         #E_IO
            sec
            rts
:
            lda         #E_ROFS
            sec
            rts

; The change is done: saved (its holder's isn't yet).  Or (C = 1, .A = the error) it isn't, or can't be saved: as it was; a holder's
; can't be put back alone, so if it had begun, no more can be done to it.  OUT: C, .A
chg_end:
            php
            ldx         db
            ldy         t_own,X
            beq         :+
            plp
            jsr         chg_kept
            php
            pha
            jsr         changed
            pla
            plp
            rts
:
            plp
            bcs         @undo
            FAR2        db_save
            bcs         @undo
            jsr         db_timed
            jsr         log_saved
            stz         view
            jsr         changed
            clc
            rts

@undo:
            pha
            FAR2        db_undo
            jsr         log_undone
            stz         view
            jsr         changed
            pla
            sec
            rts

; As chg_end, for a holder's change that leaves the tables' designs as they were
chg_kept:
            jsr         chg_did
            bcc         :+
            ldy         chg
            beq         :+
            sta         t_bad,X
:
            rts

; The holder of database db has changed something, if chg says so.  Keeps .A and C.  OUT: .X = db
chg_did:
            php
            pha
            ldx         db
            lda         chg
            ora         t_chg,X
            sta         t_chg,X
            pla
            plp
            rts

; Database db's file's time is now.  Modifies all
db_timed:
            jsr         TIME
            lda         db
            asl
            asl
            asl
            asl
            tay
            ldx         #0
:
            lda         r0,X
            sta         db_stat,Y
            iny
            inx
            cpx         #4
            bne         :-
            rts
.assert     r1 = r0 + 2, error, "db_timed: TIME's r0 and r1"

; ****************************************************************************
; Changes that go on: a transaction

; The fid (new's) begins a transaction of database db: its number is the next.  OUT: C = 0; or C = 1, .A = the
; error (E_BUSY: there's one, or a record's being written)
t_new:
            jsr         t_begin
            bcs         @done
            sed                                             ; (Four digits)
            clc
            lda         t_last
            adc         #1
            sta         t_last
            lda         t_last + 1
            adc         #0
            sta         t_last + 1
            cld
            cmp         #$10                                ; (1000 to 9999: so new's length is always the same)
            bcs         :+
            lda         #$10
            sta         t_last + 1
:
            lda         db
            asl
            tax
            lda         t_last
            sta         t_num,X
            lda         t_last + 1
            sta         t_num + 1,X
            clc
@done:
            rts

; The fid is the one that changes database db from now on.  OUT: C = 0; or C = 1, .A = the error.  What parse found is gone
t_begin:
            ldx         db
            lda         db_ro,X
            beq         :+
            jmp         ro_err
:
            lda         t_own,X
            bne         :+
            jsr         db_writing
            bcc         :++
:
            jmp         t_busy
:
            jsr         chg_new
            bcs         @no
            ldx         db
            lda         fid
            inc
            sta         t_own,X
            stz         t_bad,X
            stz         t_chg,X
            stz         view
            jsr         changed
            clc
            rts

@no:
            stz         view
            sec
            rts

; What the holder of database db has done and not saved is undone, and it's anybody's to change.  Modifies all but db
t_end:
            jsr         job_on                              ; (An index being made in it too)
            bne         :+
            stz         job_db
:
            ldx         db
            lda         t_chg,X
            ora         t_bad,X
            beq         :+
            sta         chg
            FAR2        db_undo
            jsr         log_undone
:
            ldx         db
            stz         t_own,X
            txa
            asl
            tax
            stz         t_num,X
            stz         t_num + 1,X
            stz         view
            jmp         changed

; ---- An index being made: a slice at each asking of the write that began it (E_AGAIN: the kernel asks again), so others are answered
; between two.  They see what was saved, and in its transaction, a table without it: it's in the design at the end.  A link declared, or
; dropped, is a job too: a table made anew (job_kind), or two, one after the other

; Is there one in database db?  OUT: Z = 1 yes.  Modifies .A
job_on:
            lda         job_db
            dec
            cmp         db
            rts

; A slice.  OUT: C = 0: it's made (and saved, if it wasn't in a transaction); or C = 1, .A = E_AGAIN: there's more to do; or the error,
; and it won't be
job_run:
            ldx         job_db
            dex
            stx         db
            lda         #1
            sta         view
            ldx         #$FF
:
            inx
            lda         job_name,X
            sta         word,X
            bne         :-
            stx         wlen
            stz         chg
            jsr         table_load
            bcs         @bad
            ldx         job_col
            lda         job_kind
            beq         :+
            jsr         lj_table
            ldx         job_col
            bra         :++
:
            lda         job_tree
            sta         tb_tree,X
:
            stx         col
            FAR2        ix_slice
            jsr         chg_did
            bcs         @part
            lda         job_kind
            beq         :+
            jsr         lj_done
            bra         :++
:
            lda         job_fit
            bne         @fits
            jsr         design_put
:
            jsr         chg_did
            bcs         @part
            stz         job_db
            jsr         @alone
            beq         :+
            clc                                             ; (A transaction's: it isn't saved yet)
            bra         @changed
:
            jsr         t_save
@ended: ; (C, .A: what it came to)
            php
            pha
            jsr         t_end
            pla
            plp
            rts

@fits: ; They all do: now it's made, from the first
            stz         job_fit
            stz         job_has
            lda         #E_AGAIN
            bra         @more

@part:
            cmp         #E_AGAIN
            bne         @bad
@more:
            sec
@changed:
            php
            pha
            stz         view
            jsr         changed
            pla
            plp
            rts

@bad:
            pha
            jsr         job_drop
            jsr         @alone
            beq         :+
            pla
            sec
            bra         @changed
:
            pla
            sec
            bra         @ended

@alone: ; (Z = 1: its ctl's file is the holder)
            ldx         db
            lda         t_own,X
            dec
            cmp         job_fid
            rts

; It's given up, error .A. A transaction in which some of it's done is spoiled.  Modifies .A, .X, .Y
job_drop:
            ldx         job_db
            stz         job_db
            dex
            ldy         job_fit
            bne         ids_back
            sta         t_bad,X
            rts

; The row IDs that the job was only trying (job_fit), in database .X, are to be given again.  Modifies .A, .X, .Y
ids_back:
            jsr         ids_place
:
            lda         job_ids,Y
            sta         db_ids,X
            inx
            iny
            cpy         #4
            bne         :-
            rts

; .X = where database .X's 4 bytes are, .Y = 0.  Modifies .A
ids_place:
            txa
            asl
            asl
            tax
            ldy         #0
            rts

; The job job_kind says, for the fid, begins.  In a transaction it's looked at first, if it can be done: a value too long, or a link to
; nobody, can't be found half way (there's no undoing that alone).  OUT: C = 1, .A = E_AGAIN: job_run does it
job_go:
            ldx         db
            lda         t_own,X
            sta         job_fit
            inx
            stx         job_db
            dex
            stz         job_has
            lda         fid
            sta         job_fid
            jsr         ids_place
:
            lda         db_ids,X
            sta         job_ids,Y
            inx
            iny
            cpy         #4
            bne         :-
            lda         #E_AGAIN
            sec
            rts

; ---- Links declared (k_link) and dropped (k_drop): lj_*

; The job for a link, .A (JOB_*), of column col of the table in tb_*.  OUT: C = 1, .A = E_AGAIN, or the error
lj_go:
            sta         job_kind
            sta         lj_first
            lda         col
            sta         lj_col
            ldx         #NAME_MAX
:
            lda         tb_name,X
            sta         lj_name,X
            dex
            bpl         :-
            jsr         lj_phase
            bcs         :+
            lda         job_kind                            ; (Row IDs need an index too, which stays: a tree more, before anything's done)
            cmp         #JOB_IDS
            bne         job_go
            jsr         tree_next
            bcc         job_go
:
            rts

; Job_kind's table is to be made, from its first record: job_name, and new trees for it and an index.  OUT: C = 0; or C = 1, .A = the error
lj_phase:
            stz         job_has
            lda         lj_col
            sta         job_col
            ldy         job_kind
            ldx         #NAME_MAX
:
            lda         lj_to,X
            cpy         #JOB_IDS
            beq         :+
            lda         lj_name,X
:
            sta         job_name,X
            dex
            bpl         :--
            jsr         tree_free
            bcs         :+
            sta         job_tb
            jsr         tree_next
            bcs         :+
            sta         job_tree
:
            rts

; The table in tb_* as job_kind has it: with row IDs, one more column
lj_table:
            lda         job_kind
            cmp         #JOB_IDS
            bne         :+
            ldx         tb_n
            stx         job_col
            stx         tb_id
            inc         tb_n
            lda         #KIND_NUMBER
            sta         tb_kind,X
            sta         tb_dkind,X
            stz         tb_lk,X
            lda         job_tree
            sta         tb_tree,X
            jsr         col_name
            sta         d
            stx         d + 1
            lda         #ID_NAME
            sta         (d)
            ldy         #1
            lda         #0
            sta         (d),Y
:
            rts

; All of the table's records are done: it's put in the design's place, if they were (job_fit = 0).  OUT: C = 0: that's all; or C = 1, .A =
; E_AGAIN: there's another table to do; or the error
lj_done:
            lda         job_kind
            ldx         job_fit
            beq         @made
            cmp         #JOB_IDS
            beq         @link
            stz         job_fit                             ; It can all be done: now it is, from the first
            ldx         db
            jsr         ids_back
            lda         lj_first
            bra         @phase

@link:
            lda         #JOB_LINK
@phase:
            sta         job_kind
            jsr         lj_phase
            bcs         @done
            lda         #E_AGAIN
            sec
@done:
            rts

@made:                                                      ; The old table's pages let go of
            lda         #1
            sta         t_act
            FAR2        table_tree
            FAR2        t_pages
            bcs         @done
            lda         job_tb
            sta         tb_tree
            stz         col
            jsr         design_put
            bcs         @done
            ldx         job_col
            stx         col
            lda         job_kind
            cmp         #JOB_IDS
            beq         @column
            lda         tb_tree,X                           ; ... and the column's old index's
            beq         :+
            FAR2        col_tree
            FAR2        t_pages
            bcs         @done
            ldx         col
:
            lda         job_kind
            cmp         #JOB_KEYS
            beq         @keys
            lda         lj_casc
            sta         tb_lk,X
            lda         job_tree
            sta         tb_tree,X
            jsr         to_at
            sta         d
            stx         d + 1
            ldy         #NAME_MAX
:
            lda         lj_to,Y
            sta         (d),Y
            dey
            bpl         :-
            bra         @column

@keys:
            stz         tb_lk,X
            stz         tb_tree,X
@column:
            jsr         design_put
            bcs         :+
            lda         job_kind
            cmp         #JOB_IDS
            bne         :++
            jmp         @link
:
            rts
:
            clc
            rts

; The fid's closed, or its write given up (r_flush): so's the index it was making.  Modifies .A, .X, .Y
job_cancel:
            lda         job_db
            beq         :+
            lda         job_fid
            cmp         fid
            bne         :+
            lda         #E_INTR
            jmp         job_drop
:
            rts

; R_FLUSH: the client has given up waiting
r_flush:
            lda         job_db
            beq         @ok
            lda         job_client
            cmp         TASK_INBOX + RQ_CLIENT
            bne         @ok
            lda         job_fid
            cmp         fid
            bne         @ok
            ldx         job_db
            dex
            stx         db
            jsr         job_cancel
            ldx         db
            lda         t_own,X
            dec
            cmp         fid
            bne         @ok
            jsr         t_end
@ok:
            lda         #0
            clc
            rts

; What the holder of database db has done is saved.  OUT: C = 0; or C = 1, .A = the error
t_save:
            ldx         db
            lda         t_bad,X
            cmp         #1
            bcs         @done
            lda         t_chg,X
            beq         @done                               ; (C = 0)
            sta         chg
            lda         #1
            sta         view
            FAR2        db_save
            ldx         db
            bcs         @bad
            stz         t_chg,X
            jsr         db_timed
            jsr         log_saved
            jsr         changed
            clc
@done:
            rts

@bad:
            sta         t_bad,X
            rts

; Is a record of database db's being written, or many?  OUT: C = 1 yes.  Modifies .A, .X
db_writing:
            lda         dp
            pha
            lda         dp + 1
            pha
            ldx         #FIDS - 1
@file:
            cpx         fid                                 ; (Not the one that asks)
            beq         @next
            lda         f_db,X
            cmp         db
            bne         @next
            lda         f_refs,X
            beq         @next
            lda         f_draft,X
            beq         @next
            phx
            jsr         d_number
            plx
            lda         (dp)
            and         #DR_CTL
            beq         @yes                                ; (C = ?)
@next:
            dex
            bpl         @file
            clc
            bra         :+
@yes:
            sec
:
            pla
            sta         dp + 1
            pla
            sta         dp
            rts

; Database db's maps: every page of its trees.  OUT: C = 0; or C = 1, .A = the error (E_NOMEM; E_IO: it's damaged)
map_make:
            jsr         changed                             ; (The tables are gone through)
            lda         #2
            jsr         BANKS_ALLOC
            bcc         :+
            lda         #E_NOMEM
            sec
            rts
:
            ldx         db
            sta         db_map,X
            FAR2        map_clear
            stz         t_act
            jsr         design_tree
            FAR2        t_pages
            bcs         @bad
            stz         tname
@table:
            jsr         table_after
            bcs         @end
            jsr         table_pages
            bcc         @table
@bad:
            pha
            jsr         map_free
            jsr         changed
            pla
            sec
            rts

@end:
            cmp         #0
            bne         @bad
            jsr         changed
            clc
            rts

; Database db's maps' banks given back.  Modifies .A, .X, .Y
map_free:
            ldy         db
            lda         db_map,Y
            beq         :+
            ldx         #0
            pha
            txa
            sta         db_map,Y
            pla
            ldx         #2
            jmp         BANKS_FREE
:
            rts

; All the pages of the table in tb_*, and its indexes': t_pages.  OUT: C = 0; or C = 1, .A = the error
table_pages:
            FAR2        table_tree
            FAR2        t_pages
            bcs         @done
            ldx         #1
@column:
            cpx         tb_n
            bcs         @ok
            lda         tb_tree,X
            beq         @next
            stx         col
            FAR2        col_tree
            FAR2        t_pages
            bcs         @done
            ldx         col
@next:
            inx
            bra         @column

@ok:
            clc
@done:
            rts

; ****************************************************************************
; Drafts

; dp = draft .X.  Modifies .A
d_at:
            lda         d_lo,X
            sta         dp
            lda         d_hi,X
            sta         dp + 1
            rts

; A new draft, its flags .A.  OUT: C = 0, .A = its number, from 1; or C = 1, .A = E_NFILE: they're all in use
d_new:
            pha
            ldx         #0
:
            jsr         d_at
            lda         (dp)
            beq         @free
            inx
            cpx         #DRAFTS
            bne         :-
            pla
            lda         #E_NFILE
            sec
            rts

@free:
            ldy         #D_VALS - 1
            lda         #0
:
            sta         (dp),Y
            dey
            bne         :-
            pla
            sta         (dp)
            txa
            inc
            clc
            rts

; dp = the fid's draft.  OUT: C = 1: it has none
d_fid:
            ldx         fid
            lda         f_draft,X
            beq         :+
            jsr         d_number
            clc
            rts
:
            sec
            rts

; dp = draft .A, from 1.  Modifies .A, .X
d_number:
            tax
            dex
            jmp         d_at

; R_WRITE to a file with a draft: its lines, each as it ends.  OUT: C = 0; or C = 1, .A = the error
d_write:
            jsr         d_fid
            bcc         :+
            lda         #E_BADF
            rts
:
            lda         (dp)                                ; (Wrong already: it stays so)
            and         #DR_BAD
            beq         :+
            ldy         #D_ERR
            lda         (dp),Y
            sec
            rts
:
            MOVR        d_left, TASK_INBOX + RQ_COUNT
            lda         job_db                              ; An index that a line of it began?
            beq         @piece
            lda         job_fid
            cmp         fid
            bne         @piece
            lda         job_client
            cmp         TASK_INBOX + RQ_CLIENT
            beq         :+
            jmp         k_busy                              ; (Another's write)
:
            jsr         job_run
            bcc         :+
            jmp         @job
:
            jsr         d_fid
            sec                                             ; Made: then what comes after that line
            lda         TASK_INBOX + RQ_COUNT
            sbc         job_done
            sta         d_left
            lda         TASK_INBOX + RQ_COUNT + 1
            sbc         job_done + 1
            sta         d_left + 1
            MOVR        TASK_INBOX + RQ_DONE, job_done
@piece:
            lda         d_left
            ldx         d_left + 1
            beq         :+
            lda         #$FF
:
            tax
            bne         :+
            clc
            rts
:
            sta         c_n
            sta         r2
            stz         r2 + 1
            LDR         r0, cbuf
            clc
            lda         TASK_INBOX + RQ_BUF
            adc         TASK_INBOX + RQ_DONE
            sta         r1
            lda         TASK_INBOX + RQ_BUF + 1
            adc         TASK_INBOX + RQ_DONE + 1
            sta         r1 + 1
            jsr         CLIENT_READ
            clc
            lda         TASK_INBOX + RQ_DONE
            adc         c_n
            sta         TASK_INBOX + RQ_DONE
            bcc         :+
            inc         TASK_INBOX + RQ_DONE + 1
:
            sec
            lda         d_left
            sbc         c_n
            sta         d_left
            bcs         :+
            dec         d_left + 1
:
            stz         d_i
@byte:
            ldx         d_i
            cpx         c_n
            beq         @piece
            inc         d_i
            lda         cbuf,X
            cmp         #LF
            beq         @line
            jsr         d_char
            bcc         @byte
@bad:
            jmp         d_wrong

@job: ; (.A: E_AGAIN, or the error)
            cmp         #E_AGAIN
            bne         @bad
            inc         TASK_EVENT                          ; (It's asked again at once, after whoever else is waiting)
            sec
            rts

@began: ; So much was done, with the line that began it: it's all there again when it's asked again
            clc
            lda         TASK_INBOX + RQ_DONE
            adc         d_i
            sta         job_done
            lda         TASK_INBOX + RQ_DONE + 1
            adc         #0
            sta         job_done + 1
            sec
            lda         job_done
            sbc         c_n
            sta         job_done
            bcs         :+
            dec         job_done + 1
:
            stz         TASK_INBOX + RQ_DONE
            stz         TASK_INBOX + RQ_DONE + 1
            lda         TASK_INBOX + RQ_CLIENT
            sta         job_client
            lda         #E_AGAIN
            bra         @job

@line:
            jsr         d_line
            bcc         @byte
            cmp         #E_AGAIN
            beq         @began
            bra         @bad

; The draft at dp is wrong: error .A.  A ctl's isn't: that line, or what there's of it, is all that's lost.  OUT: C = 1, .A
d_wrong:
            pha
            lda         (dp)
            and         #DR_CTL
            bne         @ctl
            lda         #DR_BAD
            ora         (dp)
            sta         (dp)
            ldy         #D_ERR
            pla
            sta         (dp),Y
            sec
            rts

@ctl:
            lda         #0
            ldy         #D_N
            sta         (dp),Y
            iny
            sta         (dp),Y
            pla
            sec
            rts

; Byte .A at the draft's line's end.  OUT: C = 0; or C = 1, .A = E_TOOBIG
d_char:
            pha
            ldy         #D_N + 1
            lda         (dp),Y
            cmp         #>LINE_MAX
            bcs         @big
            jsr         d_end
            pla
            sta         (lp)
            ldy         #D_N
            lda         (dp),Y
            inc
            sta         (dp),Y
            bne         :+
            iny
            lda         (dp),Y
            inc
            sta         (dp),Y
:
            clc
            rts

@big:
            pla
            lda         #E_TOOBIG
            sec
            rts
.assert     <LINE_MAX = 0, error, "d_char: LINE_MAX's high byte tells it's full"

; lp = the draft's line's end (d_start: its start).  Modifies .A, .Y
d_end:
            jsr         d_start
            ldy         #D_N
            clc
            lda         (dp),Y
            adc         lp
            sta         lp
            iny
            lda         (dp),Y
            adc         lp + 1
            sta         lp + 1
            rts

d_start:
            clc
            lda         dp
            adc         #<D_LINE
            sta         lp
            lda         dp + 1
            adc         #>D_LINE
            sta         lp + 1
            rts

; The draft's line has ended: a ctl's is done; a record's COLUMN=VALUE, or its values, are looked at and kept.  The next starts.
; OUT: C = 0; or C = 1, .A = the error
d_line:
            jsr         d_end                               ; A 0 after it; a CR at its end isn't its
            lda         #0
            sta         (lp)
            ldy         #D_N
            lda         (dp),Y
            sta         d_len
            iny
            lda         (dp),Y
            sta         d_len + 1
            ora         d_len
            beq         :+
            jsr         len_less
            lda         lp
            bne         @before
            dec         lp + 1
@before:
            dec         lp
            lda         (lp)
            cmp         #CR
            bne         @whole
            lda         #0
            sta         (lp)
            bra         :+

@whole:
            inc         d_len
            bne         :+
            inc         d_len + 1
:
            lda         #0                                  ; (The next: from its start)
            ldy         #D_N
            sta         (dp),Y
            iny
            sta         (dp),Y
            jsr         d_start
            lda         (dp)
            and         #DR_CTL
            beq         :+
            jsr         f_ready
            bcs         @done
            jmp         ctl_line
:
            jsr         f_ready
            bcs         @done
            lda         q_kind
            cmp         #Q_VALUES
            bne         :+
            jmp         d_values
:
            cmp         #Q_ROWS
            bne         :+
            jmp         d_row
:
            lda         d_len                               ; (An empty line: nothing)
            ora         d_len + 1
            beq         @ok
            ldy         #0                                  ; A column's name, to the =
@name:
            lda         (lp),Y
            beq         @bad
            cmp         #'='
            beq         @is
            cpy         #NAME_MAX
            bcs         @bad
            sta         word,Y
            iny
            bra         @name

@bad:
            lda         #E_INVAL
            sec
@done:
            rts

@ok:
            clc
            rts

@is:
            lda         #0
            sta         word,Y
            sty         wlen
            jsr         col_word
            bcs         @done
            sec                                             ; (C = 1: the = too)
            lda         lp
            adc         wlen
            sta         lp
            bcc         :+
            inc         lp + 1
:
            clc
            lda         d_len
            sbc         wlen
            sta         d_len
            bcs         :+
            dec         d_len + 1
:
; The value at lp, d_len of it, is column col's: in the draft
d_value:
            jsr         v_take
            bcs         :+
            jsr         d_put
:
            php
            pha
            lda         #DR_LINE
            ora         (dp)
            sta         (dp)
            pla
            plp
            rts

len_less:
            lda         d_len
            bne         :+
            dec         d_len + 1
:
            dec         d_len
            rts

; A : name's line: a value for each of its columns, a tab between them; those missing at the end are nothing.  There's one line
d_values:
            lda         (dp)
            and         #DR_LINE
            beq         @one
            lda         d_len
            ora         d_len + 1
            beq         @ok
@bad:
            lda         #E_INVAL
            sec
@done:
            rts

@ok:
            clc
            rts

@one:
            stz         v_k
@value:                                                     ; Its text: to a tab, or the end
            MOVR        d, lp
            stz         d_len
            stz         d_len + 1
            stz         v_last
@char:
            lda         (d)
            beq         @end
            cmp         #TAB
            beq         @tab
            inc         d
            bne         :+
            inc         d + 1
:
            inc         d_len
            bne         @char
            inc         d_len + 1
            bra         @char

@tab:
            inc         d
            bne         :+
            inc         d + 1
:
            inc         v_last
@end:
            MOVR        v_next, d
            ldy         v_k
            lda         q_cols,Y
            sta         col
            jsr         d_value
            bcs         @done
            MOVR        lp, v_next
            inc         v_k
            lda         v_k
            cmp         q_ncols
            bcc         @value
            lda         v_last                              ; (More of them than columns?)
            bne         @bad
            bra         @ok

; A line of TABLE/:COLUMN,...'s (d_values'): a record's values, its key's among them.  It's put in the table: made, if there's none of
; that key; else its other columns stay.  It's not saved: it's a transaction's, or it is as the file closes, with all the others.
; OUT: C = 0; or C = 1, .A = the error, and this line's not done
d_row:
            lda         d_len                               ; (An empty line: nothing)
            ora         d_len + 1
            bne         :+
            clc
            rts
:
            lda         #1                                  ; (Its holder's)
            sta         view
            ldx         db
            lda         t_bad,X
            beq         :+
            sec
            rts
:
            jsr         job_on
            bne         :+
            jmp         k_busy
:
            lda         lp
            pha
            lda         lp + 1
            pha
            lda         d_len
            pha
            lda         d_len + 1
            pha
            jsr         @key
            plx
            stx         d_len + 1
            plx
            stx         d_len
            plx
            stx         lp + 1
            plx
            stx         lp
            bcs         @done
            FAR2        table_tree
            FAR2        t_find
            bcs         @done
            lda         eq
            beq         @new
            FAR2        rec_load
            bcs         @done
            lda         #1
            bra         @has

@new:
            jsr         rec_new
            lda         #0
@has:
            pha
            lda         (dp)                                ; The draft without what the last line had
            and         #<~DR_LINE
            sta         (dp)
            lda         #0
            ldy         #D_VN
            sta         (dp),Y
            ldy         #D_OFF + COLS_MAX - 1
:
            sta         (dp),Y
            dey
            cpy         #D_OFF
            bcs         :-
            jsr         d_values
            plx
            bcs         @done
            stx         a_old
            stz         n_key
            stz         chg
            jsr         rec_put
            bcs         :+
            jsr         log_put
            clc
:
            jsr         text_none                           ; (What's been made of an answer isn't one any more)
            jmp         chg_kept

@done:
            rts

@bad:
            lda         #E_INVAL
            sec
            rts

; Skey = the key's value in the line
@key:
            ldx         #0
:
            lda         q_cols,X
            beq         @skip
            inx
            bra         :-

@tab:
            lda         (lp)                                ; On to its place
            beq         @bad
            inc         lp
            bne         :+
            inc         lp + 1
:
            cmp         #TAB
            bne         @tab
            dex
@skip:
            txa
            bne         @tab
            MOVR        d, lp                               ; To its end
            stz         d_len
            stz         d_len + 1
@char:
            lda         (d)
            beq         @end
            cmp         #TAB
            beq         @end
            inc         d
            bne         :+
            inc         d + 1
:
            inc         d_len
            bne         @char
            inc         d_len + 1
            bra         @char

@end:
            lda         d_len                               ; (There's no record without one)
            ora         d_len + 1
            beq         @bad
            stz         col
            jsr         v_read
            bcs         @done
            lda         tb_kind                             ; (KEY_MAX, and a text's length)
            cmp         #KIND_NUMBER
            lda         #KEY_MAX + 2
            bcc         :+
            dec
:
            cmp         vsize
            beq         @big
            bcc         @big
            ldy         vsize
:
            lda         vbuf - 1,Y
            sta         skey - 1,Y
            dey
            bne         :-
            clc
            rts

@big:
            lda         #E_TOOBIG
            sec
            rts

; Vbuf, vsize = the value that the text at lp, d_len long, is for column col; no text is nothing.  The key's must be the
; record's own.  OUT: C = 0; or C = 1, .A = E_INVAL, E_TOOBIG
v_take:
            ldx         col
            bmi         :+                                  ; (What a link leads to is written where it is ...)
            cpx         tb_id                               ; (... and a row ID is nobody's to write)
            bne         :++
:
            lda         #E_INVAL
            sec
            rts
:
            lda         tb_lk,X
            beq         :+
            jmp         link_take
:
            jsr         v_read
            bcs         :+
            jmp         v_fits
:
            rts

; Vbuf, vsize = it, whatever it's to be
v_read:
            ldx         col
            lda         tb_kind,X
            cmp         #KIND_NUMBER
            bne         v_text
            lda         d_len
            ora         d_len + 1
            bne         v_number
; ... as text
v_text:
            lda         d_len
            ora         d_len + 1
            bne         :+
            lda         #V_NONE
            sta         vbuf
            lda         #1
            jmp         v_sized
:
            ldx         #0                                  ; Its escapes taken for what they are
@byte:
            lda         d_len
            ora         d_len + 1
            beq         @end
            jsr         @next
            beq         @nul                                ; (No 0 in it)
            cmp         #'\'
            bne         @put
            lda         d_len
            ora         d_len + 1
            beq         @nul
            jsr         @next
            cmp         #'\'
            beq         @put
            cmp         #'n'
            beq         @lf
            cmp         #'t'
            bne         @nul
            lda         #TAB
            bra         @put

@nul:
            jmp         v_bad

@large:
            jmp         v_big

@lf:
            lda         #LF
@put:
            cpx         #REC_MAX - RC_VALUES - 1
            bcs         @large
            inx
            sta         vbuf,X
            bra         @byte

@next:                                                      ; (.A = its next byte, and Z)
            jsr         len_less
            lda         (lp)
            inc         lp
            bne         :+
            inc         lp + 1
:
            cmp         #0
            rts

@end:
            stx         vbuf
            txa
            inc
            bra         v_sized

v_number:
            MOVR        r0, lp
            MOVR        r1, d_len
            LDR         r2, vbuf
            LDR         r3, REC_MAX - RC_VALUES
            stz         r4
            stz         r4 + 1
            ldy         #NPARSE_WHOLE
            NUMCALL     NUM_PARSE
            bcc         v_sized
            cmp         #NE_NOTNUM
            bne         v_big
v_bad:
            lda         #E_INVAL
            sec
            rts

v_big:
            lda         #E_TOOBIG
            sec
            rts

v_sized:
            sta         vsize
            clc
            rts

; Is it right for column col?
v_fits:
            ldx         col
            beq         @key
            lda         tb_tree,X                           ; With an index it's a key's length at most
            beq         @ok
            lda         tb_kind,X
            cmp         #KIND_NUMBER
            lda         #KEY_MAX + 2                        ; (The first too many: a text's length is one more)
            bcc         :+
            dec
:
            cmp         vsize
            beq         @big
            bcc         @big
@ok:
            clc
            rts

@big:
            lda         #E_TOOBIG
            sec
            rts

@bad:
            lda         #E_INVAL
            sec
            rts

@key:
            LDR         cp, vbuf
            LDR         kp, rec + RC_VALUES
            lda         tb_kind
            FAR2        val_cmp
            bne         @bad
            clc
            rts

; Column col's value in vbuf, of vsize bytes, in the draft: instead of the one it had.  OUT: C = 0; or C = 1, .A = E_TOOBIG
d_put:
            lda         col                                 ; (The key's was only looked at)
            beq         @ok
            clc
            adc         #D_OFF
            tay
            sta         t2
            lda         (dp),Y
            beq         @new
            cmp         #V_NONE
            beq         @new
            jsr         @out
@new:
            ldy         t2
            lda         vbuf
            cmp         #V_NONE
            beq         @set
            ldy         #D_VN
            lda         (dp),Y
            pha
            clc
            adc         vsize
            bcs         @big
            cmp         #REC_MAX + 1
            bcs         @big
            sta         (dp),Y
            pla
            jsr         @value                              ; (d: where it goes)
            ldy         #0
:
            lda         vbuf,Y
            sta         (d),Y
            iny
            cpy         vsize
            bne         :-
            ldy         #D_VN
            lda         (dp),Y
            sec
            sbc         vsize
            inc                                             ; (From 1)
            ldy         t2
@set:
            sta         (dp),Y
@ok:
            clc
            rts

@big:
            pla
            lda         #E_TOOBIG
            sec
            rts

@value:                                                     ; d = D_VALS + .A
            clc
            adc         #<D_VALS
            bcc         :+
            clc
            adc         dp
            sta         d
            lda         dp + 1
            adc         #1
            sta         d + 1
            rts
:
            adc         dp
            sta         d
            lda         dp + 1
            adc         #0
            sta         d + 1
            rts

; The value at place .A (from 1) out of the draft's: those after it come down
@out:
            sta         t1
            dec
            jsr         @value
            MOVR        vp, d
            ldx         col
            lda         tb_kind,X
            tax
            lda         t1
            pha
            FAR2        val_size
            sta         v_old
            pla
            sta         t1
            clc                                             ; (s: what comes after it)
            lda         d
            adc         v_old
            sta         s
            lda         d + 1
            adc         #0
            sta         s + 1
            ldy         #D_VN
            lda         (dp),Y
            sec
            sbc         v_old
            sta         (dp),Y
            sec                                             ; So many come after
            sbc         t1
            inc
            tax
            beq         :++
            ldy         #0
:
            lda         (s),Y
            sta         (d),Y
            iny
            dex
            bne         :-
:
            ldy         #D_OFF + COLS_MAX - 1               ; Their places
@place:
            lda         (dp),Y
            cmp         #V_NONE
            beq         :+
            cmp         t1
            bcc         :+
            beq         :+
            sec
            sbc         v_old
            sta         (dp),Y
:
            dey
            cpy         #D_OFF
            bcs         @place
            rts

; The fid's last fd closes: what's in its draft is done.  OUT: C = 0; or C = 1, .A = the error
d_close:
            lda         (dp)
            and         #DR_BAD
            bne         @ok                                 ; (That's been said: nothing's changed)
            ldy         #D_N                                ; What isn't a whole line is one
            lda         (dp),Y
            iny
            ora         (dp),Y
            beq         :++
            jsr         d_line
            bcc         :++
:
            cmp         #E_AGAIN                            ; (An index: nobody asks again for a close, so it's made here and now)
            sec
            bne         @done
            jsr         job_run
            bcs         :-
            jsr         d_fid
:
            lda         (dp)
            and         #DR_CTL
            bne         @ok
            ldx         fid                                 ; Many records, not in a transaction: they're saved now
            ldy         f_db,X
            lda         t_own,Y
            dec
            cmp         fid
            bne         :+
            sty         db
            jmp         t_save
:
            lda         (dp)
            and         #DR_LINE | DR_WHOLE
            beq         @ok                                 ; (Nothing written: as it was)
            jsr         f_ready
            bcs         @done
            lda         q_kind
            cmp         #Q_ROWS                             ; (A transaction's: each was done)
            beq         @ok
            cmp         #Q_VALUES
            bne         @save
            lda         (dp)
            and         #DR_LINE
            bne         :+
            jsr         d_line                              ; (Values made empty: a line with nothing in it)
            bcs         @done
:
            lda         (dp)                                ; (The other columns stay)
            and         #<~DR_WHOLE
            sta         (dp)
@save:
            jsr         chg_begin
            bcs         @done
            beq         :+
            jsr         f_ready
            bcs         @end
:
            stz         n_key
            lda         q_new
            eor         #1
            sta         a_old
            jsr         rec_put
            bcs         @end
            jsr         log_put
            clc
@end:
            jmp         chg_end

@ok:
            clc
@done:
            rts

; Rec's record, with the draft at dp's columns, put in its table.  OUT: C = 0; or C = 1, .A = the error
rec_put:
            FAR2        nrec_make
            bcs         :+
            FAR2        links_good                          ; (What it's to be linked to may have gone since it was written)
            bcs         :+
            lda         #1
            sta         a_new
            FAR2        rec_apply
:
            rts

; ****************************************************************************
; Records removed and renamed

; R_REMOVE: a record (nothing else: a table's a drop); and what goes with it, or it's refused, if links are to it
r_remove:
            lda         #NONE
            sta         cur_fid
            stz         p_make
            jsr         path_take
            bcs         @done
            jsr         parse
            bcs         @done
            lda         q_kind
            cmp         #Q_RECORD
            bne         no_perm
            jsr         chg_begin
            bcs         @done
            beq         :+
            jsr         parse
            bcs         @end
:
            lda         tb_id
            bmi         :+
            FAR2        rm_linked
            bcs         @end
            bne         @end
:
            lda         #1
            sta         a_old
            stz         a_new
            FAR2        rec_apply
            bcs         @end
            jsr         log_drop
            clc
@end:
            jsr         chg_end
@done:
            rts

no_perm:
            lda         #E_PERM
            sec
            rts

; R_WSTAT: a record's new name, its key; with none, its time is now
r_wstat:
            jsr         f_ready
            bcc         :+
            rts
:
            lda         q_kind
            cmp         #Q_RECORD
            bne         no_perm
            lda         q_new                               ; (Being made: there's none yet)
            beq         :+
            jmp         no_ent
:
            LDR         r0, st
            MOVR        r1, TASK_INBOX + RQ_BUF
            LDR         r2, SR_SIZE
            jsr         CLIENT_READ
            lda         st + SR_LENGTH                      ; (Its length is what's in it)
            and         st + SR_LENGTH + 1
            and         st + SR_LENGTH + 2
            and         st + SR_LENGTH + 3
            cmp         #$FF
            bne         no_perm
            jsr         chg_begin
            bcs         @done
            beq         :+
            jsr         f_ready
            bcs         @end
:
            stz         n_key
            stz         dp + 1                              ; (No draft)
            lda         #1
            sta         a_old
            lda         st
            beq         @put
            jsr         new_key
            bcs         @end
            inc         n_key
@put:
            jsr         rec_put
            bcs         @end
            lda         n_key
            beq         :++
            jsr         log_drop
            ldx         #0                                  ; (The new name's the new record's)
:
            lda         nrec,X
            sta         rec,X
            inx
            bne         :-
:
            jsr         log_put
            clc
@end:
            jsr         chg_end
            bcs         @done
            lda         st                                  ; The fid's name: the new one
            beq         @ok
            lda         #<f_path
            ldy         #>f_path
            jsr         f_at
            ldy         path_at
            ldx         #0
:
            lda         st,X
            sta         (d),Y
            beq         @ok
            inx
            iny
            bra         :-

@ok:
            clc
@done:
            rts

; Skey = the key that the name in st is, for rec's record: nobody else's.  OUT: C = 0; or C = 1, .A = E_INVAL, E_EXIST ...
new_key:
            stz         st + SR_QTYPE                       ; (31 characters at most)
            ldx         #0
:
            lda         st,X
            sta         word,X
            beq         :+
            cmp         #'/'                                ; (What would be another kind of name)
            beq         @bad
            cmp         #':'
            beq         @bad
            cmp         #'='
            beq         @bad
            inx
            bra         :-
:
            txa
            clc
            adc         path_at
            cmp         #PATH_SIZE
            lda         #E_NAMETOOLONG
            bcs         @done
            jsr         unescape
            bcs         @done
            jsr         key_read
            bcs         @done
            FAR2        table_tree
            FAR2        t_find
            bcs         @done
            lda         eq
            beq         @ok
            LDR         cp, skey                            ; (Its own, said another way: 1/2 for 0.5)
            LDR         kp, rec + RC_VALUES
            lda         tb_kind
            FAR2        val_cmp
            beq         @ok
            lda         #E_EXIST
            sec
@done:
            rts

@bad:
            lda         #E_INVAL
            sec
            rts

@ok:
            clc
            rts

; ****************************************************************************
; A database's ctl

; The line at lp, a command to database db.  OUT: C = 0; or C = 1, .A = the error, and nothing's changed
ctl_line:
            jsr         cword                               ; (An empty line: nothing)
            bcc         :+
            clc
            rts
:
            ldx         #0
@which:
            stx         cmd
            lda         s_cmds,X
            pha
            lda         s_cmds + 1,X
            tax
            pla
            jsr         is_word
            beq         @is
            ldx         cmd
            inx
            inx
            cpx         #N_CMDS * 2
            bcc         @which
            lda         #E_INVAL
            rts                                             ; (C = 1)

@is:
            ldx         cmd
            cpx         #C_SAVE
            beq         ctl_save
            jsr         chg_begin
            bcs         :+
            ldx         cmd
            jsr         @go
            bcc         :++
            cmp         #E_AGAIN
            beq         @job
:
            sec
:
            jmp         chg_end

; An index's to be made, a slice at a time (job_run).  Not in a transaction, its ctl's file is the change's holder till it's made
@job:
            ldx         db
            lda         t_own,X
            bne         :+
            lda         fid
            inc
            sta         t_own,X
            stz         t_bad,X
            stz         t_chg,X
:
            jsr         changed
            lda         #E_AGAIN
            sec
            rts

@go:
            jmp         (cmdvec,X)

; save: a transaction's
ctl_save:
            jsr         ctl_done
            bcs         ctl_no
            lda         view
            beq         ctl_bad
            jsr         job_on
            bne         :+
            jmp         k_busy
:
            jmp         t_save

ctl_bad:
            lda         #E_INVAL
            sec
ctl_no:
            rts

; Nothing more in the line?  OUT: C = 0; or C = 1, .A = E_INVAL
ctl_done:
            jsr         cword
            bcc         ctl_bad
            clc
            rts

; The line's next word's table, in tb_*.  OUT: C = 0; or C = 1, .A = the error
ctl_table:
            jsr         cword
            bcs         ctl_bad
            jmp         table_load

; table NAME COLUMN:KIND ...
k_table:
            jsr         cword
            bcs         ctl_bad
            lda         #NAME_MAX
            jsr         good_name
            bcs         ctl_bad
            jsr         table_load
            bcc         @there
            cmp         #E_NOENT
            bne         @lost                               ; (C = 1)
            ldy         #0
:
            lda         word,Y
            sta         tb_name,Y
            beq         @column
            iny
            bra         :-

@there:
            lda         #E_EXIST
@lost:
            sec
            rts

@column:
            jsr         cword
            bcs         :+
            jsr         col_spec
            bcc         @column
            rts
:
            lda         tb_n
            beq         ctl_bad
            jsr         tree_free
            bcs         @done
            sta         tb_tree
            stz         col
@put:
            jsr         design_put
            bcs         @done
            inc         col
            lda         col
            cmp         tb_n
            bcc         @put
            clc
@done:
            rts

; column TABLE COLUMN:KIND
k_column:
            jsr         ctl_table
            bcs         @done
            jsr         cword
            bcs         ctl_bad
            jsr         col_spec
            bcs         @done
            jsr         ctl_done
            bcs         @done
            ldx         tb_n
            dex
            stx         col
            jmp         design_put

@done:
            rts

; index TABLE COLUMN
k_index:
            jsr         ctl_table
            bcs         @done
            jsr         cword
            bcs         k_bad
            jsr         col_word
            bcs         @done
            jsr         ctl_done
            bcs         @done
            ldx         col                                 ; (By its key, or it has one)
            beq         @there
            lda         tb_tree,X
            bne         @there
            lda         job_db                              ; (One at a time, whosever they are)
            bne         k_busy
            stz         job_kind
            .assert     JOB_INDEX = 0, error, "k_index"
            jsr         tree_free
            bcs         @done
            sta         job_tree
            lda         col
            sta         job_col
            ldx         #NAME_MAX
:
            lda         tb_name,X
            sta         job_name,X
            dex
            bpl         :-
            jmp         job_go

@done:
            rts

@there:
            lda         #E_EXIST
            sec
            rts

k_busy:
            lda         #E_BUSY
            sec
            rts

k_bad:
            jmp         ctl_bad

; link TABLE COLUMN ../TARGET [cascade]
k_link:
            lda         lp                                  ; First whether it's written right
            pha
            lda         lp + 1
            pha
            jsr         @written
            ply
            sty         lp + 1
            ply
            sty         lp
            bcs         @done
            jsr         ctl_table
            bcs         @done
            jsr         cword
            jsr         col_word
            bcs         @done
            jsr         cword
            lda         wlen
            cmp         #NAME_MAX + 4
            lda         #E_NOENT
            bcs         @done
            ldx         #0
:
            lda         word + 3,X
            sta         lj_to,X
            beq         :+
            inx
            bra         :-
:
            lda         #<lj_to
            ldx         #>lj_to
            FAR2        lt_at
            bcs         @done
            ldx         col
            beq         @bad                                ; (Its key can't be one)
            lda         tb_lk,X
            bne         @there
            lda         tb_dkind,X
            cmp         lt_kind
            beq         :+
@bad:
            lda         #E_INVAL
@no:
            sec
@done:
            rts

@busy:
            jmp         k_busy
:
            lda         job_db
            bne         @busy
            lda         #JOB_LINK
            ldx         lt_id
            bne         :+
            lda         lt_n
            cmp         #COLS_MAX
            lda         #E_TOOBIG
            bcs         @done
            lda         #JOB_IDS
:
            pha
            jsr         db_writing
            pla
            bcs         @busy
            jmp         lj_go

@there:                                                     ; It's a link: what removing does is all that's changed
            jsr         to_at
            sta         s
            stx         s + 1
            ldy         #0
:
            lda         (s),Y
            cmp         lj_to,Y
            bne         @other
            iny
            cmp         #0
            bne         :-
            ldx         col
            lda         lj_casc
            sta         tb_lk,X
            jmp         design_put

@other:
            lda         #E_EXIST
            bra         @no

@wrong:
            bra         @bad

@written:
            lda         #LK_KEEPS
            sta         lj_casc
            jsr         cword
            bcs         @wrong
            jsr         cword
            bcs         @wrong
            jsr         cword
            bcs         @wrong
            ldx         #2                                  ; ../, and a name
:
            lda         word,X
            cmp         s_up,X
            bne         @wrong
            dex
            bpl         :-
            ldx         #3
            lda         word,X
            beq         @wrong
:
            cmp         #'/'
            beq         @wrong
            inx
            lda         word,X
            bne         :-
            jsr         cword
            bcs         :+                                  ; (.A: it ended)
            lda         #<s_cascade
            ldx         #>s_cascade
            jsr         is_word
            bne         @wrong
            inc         lj_casc
            .assert     LK_CASCADES = LK_KEEPS + 1, error, "k_link"
            jmp         ctl_done
:
            clc
            rts

; drop TABLE, drop TABLE COLUMN (its index; or the link it is: its values are keys again)
k_drop:
            lda         #1
            sta         t_act
            jsr         ctl_table
            bcs         @done
            jsr         cword
            bcs         @table
            jsr         col_word
            bcs         @done
            jsr         ctl_done
            bcs         @done
            ldx         col
            beq         @none
            lda         tb_tree,X
            beq         @none
            lda         tb_lk,X
            beq         :+
            lda         job_db
            bne         @busy
            jsr         db_writing
            bcs         @busy
            lda         #JOB_KEYS
            jmp         lj_go
:
            FAR2        col_tree
            FAR2        t_pages
            bcs         @done
            ldx         col
            stz         tb_tree,X
            jmp         design_put

@none:
            jmp         no_ent

@done:
            rts

@table:
            jsr         db_writing                          ; (Not with a record of its database's being written: it might
            bcs         @busy                               ;   be one of its, and another table have its name by then)
            FAR2        linked_to
            bcs         @done
            jsr         table_pages
            bcs         @done
            stz         col
@column:
            jsr         design_key
            jsr         design_tree
            FAR2        t_del
            bcs         @done
            inc         col
            lda         col
            cmp         tb_n
            bcc         @column
            jsr         log_table
            clc
            rts

@busy:
            lda         #E_BUSY
            sec
            rts

; Word, a COLUMN:KIND, the table's next column.  OUT: C = 0; or C = 1, .A = E_INVAL, E_EXIST, E_TOOBIG
col_spec:
            ldx         #0                                  ; Its kind, after the :
:
            lda         word,X
            beq         @bad
            cmp         #':'
            beq         :+
            inx
            bra         :-
:
            stz         word,X
            stx         wlen
            inx
            stx         wat
            lda         #<s_text
            ldx         #>s_text
            jsr         is_at
            beq         :+                                  ; (.A = 0: KIND_TEXT)
            lda         #<s_number
            ldx         #>s_number
            jsr         is_at
            bne         @bad
            lda         #KIND_NUMBER
:
            pha
            lda         #NAME_MAX
            jsr         plain_name
            bcs         @badp
            jsr         col_word                            ; (There's one called that?)
            bcc         @there
            ldx         tb_n
            cpx         #COLS_MAX
            bcs         @big
            pla
            sta         tb_kind,X
            sta         tb_dkind,X
            stz         tb_tree,X
            stz         tb_lk,X
            jsr         col_name
            sta         d
            stx         d + 1
            ldy         #0
:
            lda         word,Y
            sta         (d),Y
            beq         :+
            iny
            bra         :-
:
            inc         tb_n
            clc
            rts

@badp:
            pla
@bad:
            lda         #E_INVAL
            sec
            rts

@there:
            pla
            lda         #E_EXIST
            sec
            rts

@big:
            pla
            lda         #E_TOOBIG
            sec
            rts
.assert     KIND_TEXT = 0, error, "col_spec: is_at's 0 is KIND_TEXT"

; Is word, from wat on, the string at .A/.X?  OUT: Z = 1 yes (.A = 0).  Modifies .X, .Y, s
is_at:
            sta         s
            stx         s + 1
            ldx         wat
            ldy         #0
:
            lda         word,X
            cmp         (s),Y
            bne         :+
            inx
            iny
            cmp         #0
            bne         :-
:
            rts

; col = the column called word.  OUT: C = 1, .A = E_INVAL: there's none (or it's the row IDs')
col_word:
            stz         i
            jsr         col_find
            bcs         :+
            lda         col
            cmp         tb_id
            beq         @no
            lda         word,X                              ; (To its end)
            clc
            beq         :+
@no:
            lda         #E_INVAL
            sec
:
            rts

; A tree that no table and no index has.  OUT: C = 0, .A = it; or C = 1, .A = E_NOSPC (or a disk's error).  Modifies nbuf, rec
tree_free:
            ldx         #TREES - 1
:
            stz         nbuf,X
            dex
            bpl         :-
            jsr         design_tree
            FAR2        t_first
@column:
            bcs         @done
            FAR2        rec_load
            bcs         @end
            ldx         rc_off + 3
            beq         :+
            lda         rec,X
            cmp         #TREES
            bcs         @bad
            tax
            inc         nbuf,X
:
            FAR2        t_next
            bra         @column

@bad:
            lda         #E_IO
@done:
            rts

@end:
            cmp         #0
            bne         @done
            ldx         #0
; Another, after tree .X, the last it gave
tree_next:
            inx
            cpx         #TREES
            bcs         :+
            lda         nbuf,X
            bne         tree_next
            txa                                             ; (C = 0)
            rts
:
            lda         #E_NOSPC
            rts

; Skey = the key of the design's record of the table's column col: NAME/00.  OUT: .Y = its length, with the byte that says it
design_key:
            ldy         #0
:
            lda         tb_name,Y
            beq         :+
            sta         skey + 1,Y
            iny
            bra         :-
:
            lda         #'/'
            sta         skey + 1,Y
            lda         col
            ldx         #'0'
:
            cmp         #10
            bcc         :+
            sbc         #10
            inx
            bra         :-
:
            ora         #'0'
            sta         skey + 3,Y
            txa
            sta         skey + 2,Y
            iny
            iny
            iny
            sty         skey
            iny
            rts

; The design's record of the table's column col made, or made again, as tb_* has it.  OUT: C = 0; or C = 1, .A = the error
design_put:
            jsr         design_key
            ldx         #RC_VALUES - 1
:
            stz         nrec,X
            dex
            bpl         :-
            inc         nrec + RC_VERSION                   ; (Its version's 1, and it has no time)
            sty         t1
            ldy         #0
:
            lda         skey,Y                              ; Its key ...
            sta         nrec + RC_VALUES,Y
            iny
            cpy         t1
            bne         :-
            tya
            clc
            adc         #RC_VALUES
            pha
            ldx         col
            jsr         col_name
            sta         s
            stx         s + 1
            plx
            stx         t1
            ldy         #0
:
            lda         (s),Y                               ;   the column's name ...
            beq         :+
            inx
            sta         nrec,X
            iny
            bra         :-
:
            tya
            ldy         t1
            sta         nrec,Y
            inx
            ldy         col                                 ;   its kind ...
            lda         tb_dkind,Y
            sta         nrec,X
            inx
            lda         tb_tree,Y                           ; its tree ...
            beq         :++
            sta         nrec,X
            inx
            lda         tb_lk,Y                             ; and what it's a link to
            beq         :++
            phx
            inx
            cmp         #LK_CASCADES
            beq         :+
            lda         #'-' ^ '+' ^ LK_CASCADES
:
            eor         #'+' ^ LK_CASCADES
            sta         nrec,X
            phx
            ldx         col
            jsr         to_at
            sta         s
            stx         s + 1
            plx
            ldy         #0
@to:
            inx
            lda         (s),Y
            beq         @named
            sta         nrec,X
            iny
            bra         @to

@named:
            ply                                             ; (How long it is: X is after it)
            stx         t1
            clc
            tya
            eor         #$FF
            adc         t1
            sta         nrec,Y
:
            stx         nrec
            stx         nc_n
            LDR         nc, nrec
            jsr         design_tree
            FAR2        t_put
            rts

.rodata
d_lo:       .repeat     DRAFTS, I
            .byte       <(drafts + I * D_SIZE)
            .endrepeat
d_hi:       .repeat     DRAFTS, I
            .byte       >(drafts + I * D_SIZE)
            .endrepeat
s_cmds:     .word       s_table, s_column, s_index, s_drop, s_save, s_link
N_CMDS      = (* - s_cmds) / 2
C_SAVE      = 4 * 2                                         ; (Not a change: ctl_save's)
cmdvec:     .word       k_table, k_column, k_index, k_drop, 0, k_link
s_column:   .byte       "column", 0
s_drop:     .byte       "drop", 0
s_save:     .byte       "save", 0
