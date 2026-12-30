; ****************************************************************************
; hybase - HyBase, the database driver (docs/design/plans/HYBASE.md): #h, for binding at /db.  A database is a file on
; a disk, and a folder tree here, whose names are questions.  Not started at boot: start hybase [BANKS] (the RAM banks
; its cache has, 1 to 15: 8 unless it says).  A module of two banks: this file is its first (the requests, the names,
; the text), pages.s its second (the file's pages and trees).  Links between tables are link.s's, in both.
;
;   ctl                     open NAME FILE, close NAME; reads as the opens that would make it so
;   NAME/                   a database.  With a spec (mount '#h' /n/x NAME), that one alone
;     ctl                   reads as the commands that would make its tables
;     TABLE/                a table: its records, each once, in the order of their keys
;       KEY                 a record: column=value, a line each, for what isn't nothing
;       KEY:COLUMN,...      values, a tab between them (KEY: alone, all its columns)
;       COLUMN=VALUE,...    a question: a folder of the records it's true of (=A..B, =A.., =..B, =START*, =: any).  A name
;                           in it is as one in the table's, and in another's is "and"
;       COLUMN=VALUE:COLUMN,...   those records' values, a line each (:COLUMN,... alone, all the table's)
;                           A link's column reads as ../TABLE/KEY, and is asked about by the key.  KEY:# is a row ID, #=ID its record
;                           (a table's that has links to it: link.s)
;     new                   (not listed) a transaction: read, it begins one, and is its number, N; closed, what wasn't saved is undone
;     log                   (nor this) what's changed since it was opened, a line a record, and waits for the next (log.s)
;     N/                    (nor this) the database as the transaction has it: a tree like NAME/.  A line, save, to its ctl saves
;     ask                   questions on a file kept open: a name from the table on written, its answer read
; Written to (change.s, write.s): NAME/ctl, a command a line (table, column, index, link, drop); a record, a line a column; its
; values, a line of them; a record made (CREATE), renamed (WSTAT) or removed.  Each is saved as the file closes, or not at all.
;
; It isn't on srvlib, as its tree isn't a fixed one: it takes every request itself (serve).  An open file (a fid) is
; its name (f_path), taken apart again (parse) when a request is about another than the last was, or something has
; changed (epoch).  So nothing is kept that a change could make wrong.  A folder being read keeps the last key it gave
; (f_last), and goes on after it.  A text is made each time, from its start, and what's wanted of it kept in win, 512
; bytes: so it may be any length, and no buffer is.
;
; It uses other drivers while it serves: the disks', for its pages.  They never use it.  The files it opens are named in
; a namespace of its own (names_init), the same whoever asks.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "numbers.inc"
.include "hybase.inc"

            HYX2_DRIVER "hybase", init, serve, 0, 0, 0, 2

NBUF_SIZE       = 640                                       ; A number's text (one of 230 bytes has 554 digits)
SHORT_CUT       = 22                                        ; A long name in a folder: so much of it, ~ and its hash
ENAME_SIZE      = 48

.zeropage
db:         .res        1                                   ; The database a routine's about ...
tree:       .res        1                                   ;   its tree ...
trec:       .res        1                                   ;   <> 0: whose cells are records ...
parts:      .res        1                                   ;   and whose keys have so many parts
pg:         .res        2                                   ; A page (pages.s) ...
sl:         .res        2                                   ;   its cells' places ...
pn:         .res        2                                   ;   its number ...
cp:         .res        2                                   ;   and a cell of it
kp:         .res        2
vp:         .res        2
depth:      .res        1
eq:         .res        1
rk:         .res        2                                   ; A record's columns' kinds ...
rkn:        .res        1                                   ;   and how many
t1:         .res        1
t2:         .res        1
cr:         .res        4                                   ; A checksum
fid:        .res        1                                   ; The request's file
s:          .res        2                                   ; A text read
d:          .res        2                                   ;   and written
wp:         .res        2                                   ; Where in win the next byte goes
col:        .res        1                                   ; A column
i:          .res        1
j:          .res        1
at:         .res        1                                   ; parse: where in path it is
zp_end:
.assert     zp_end <= $70, error, "HyBase's zero page runs into the numbers library's"

.bss
; ---- The databases
db_used:    .res        DBS                                 ; <> 0: open
db_fd:      .res        DBS
db_ro:      .res        DBS                                 ; <> 0: it can't be written
db_z:       .res        DBS                                 ; <> 0: its file's compressed (db_flush)
db_pages:   .res        DBS * 2
db_gen:     .res        DBS * 4
db_name:    .res        DBS * 16
db_file:    .res        DBS * PATH_SIZE                     ; The file, as open said it
db_stat:    .res        DBS * 16                            ; Its time (4), and what it is: device, instance, qid (6)
db_roots:   .res        2 * DBS * TREES * 2                 ; As it was saved; and all four again, as a change has them
db_ids:     .res        DBS * 4                             ; The last row ID it gave (link.s) ...
db_sids:    .res        DBS * 4                             ; and as it was saved
view:       .res        1                                   ; <> 0: a routine's about the second
t_own:      .res        DBS                                 ; The file whose change goes on, its fid + 1 (0: none's) ...
t_num:      .res        DBS * 2                             ;   its number, a transaction's (0: it isn't one) ...
t_chg:      .res        DBS                                 ;   <> 0: it's changed something ...
t_bad:      .res        DBS                                 ;   and <> 0: an error that spoiled it
; ---- The open files
f_refs:     .res        FIDS                                ; The fds on it (0: free)
f_db:       .res        FIDS                                ; Its database (NONE: none)
f_has:      .res        FIDS                                ; A folder: <> 0, f_last is the last it gave (the root: 1 +
                                                            ;   the number of the last)
f_pos:      .res        FIDS * 4                            ;   and the offset after it (many records' text: so too)
f_base:     .res        FIDS * 4                            ; A text: the offset it starts at (ask: its answer, wherever
                                                            ;   the file's place was as it was first read) ...
f_end:      .res        FIDS * 4                            ;   and the one after the last read (or question)
f_ask:      .res        FIDS                                ; <> 0: ask
f_log:      .res        FIDS                                ; <> 0: a log
f_draft:    .res        FIDS                                ; Its draft's number, from 1 (0: it isn't open for writing)
f_fresh:    .res        FIDS                                ; <> 0: a question not read of yet
f_path:     .res        FIDS * PATH_SIZE
f_last:     .res        FIDS * PATH_SIZE                    ; (LAST_SIZE)
.assert     LAST_SIZE <= PATH_SIZE, error, "f_last is too small"
; ---- A name taken apart
path:       .res        PATH_SIZE                           ; The name
path_at:    .res        1                                   ;   and where in it its last part starts
word:       .res        PATH_SIZE                           ; A part of it ...
wlen:       .res        1                                   ;   and its length
q_kind:     .res        1                                   ; What it is ...
q_new:      .res        1                                   ;   <> 0: a record that isn't there yet ...
p_make:     .res        1                                   ;   which it may be, <> 0
o_flags:    .res        1                                   ; (r_open: its draft's flags ...
o_draft:    .res        1                                   ;   and its number)
making:     .res        1                                   ; (c_open: <> 0, its file's to be made)
q_db:       .res        1                                   ;   its database ...
q_view:     .res        1                                   ;   <> 0: as the change going on has it ...
q_deep:     .res        1                                   ; how many parts it has after its table (a link's path starts there) ...
q_ncols:    .res        1                                   ;   and a : name's columns
q_cols:     .res        COLS_MAX                            ;     (FOLLOW + n: one that links lead to: follow.s)
q_col:      .res        1                                   ; (col_path's)
q_nc:       .res        1                                   ;   its conditions ...
c_col:      .res        CONDS_MAX                           ;     each one's column ...
c_flags:    .res        CONDS_MAX                           ;     what it has ...
c_llo:      .res        CONDS_MAX                           ;     its least value's place ...
c_lhi:      .res        CONDS_MAX
c_hlo:      .res        CONDS_MAX                           ;     and its greatest's ...
c_hhi:      .res        CONDS_MAX
bounds:     .res        BOUNDS                              ;     in here ...
b_n:        .res        2                                   ;     so far
b_at:       .res        1                                   ; (conds's: a value's start in word, its end ...
b_end:      .res        1
b_dots:     .res        1                                   ;   and its ..'s place, or 0)
cur_fid:    .res        1                                   ; Whose name it is (NONE: nobody's) ...
cur_epoch:  .res        1                                   ;   when
epoch:      .res        1                                   ; One more at each change
; ---- A table's design
tb_db:      .res        1                                   ; Whose (NONE: none) ...
tb_epoch:   .res        1
tb_name:    .res        16
tb_n:       .res        1                                   ;   its columns ...
tb_kind:    .res        COLS_MAX + 1                        ; what their values are (a link's: numbers; and FP_COL's) ...
tb_tree:    .res        COLS_MAX                            ;   their trees (the first's the table's; 0: none) ...
tb_cols:    .res        COLS_MAX * 16                       ; names ...
tb_dkind:   .res        COLS_MAX + 1                        ; kinds as they were declared (a link's: its keys') ...
tb_lk:      .res        COLS_MAX + 1                        ; and, of a link (LK_*; 0: it isn't one) ...
tb_to:      .res        (COLS_MAX + 1) * 16                 ; the table it's to
tb_id:      .res        1                                   ; The column with its row IDs (NONE: it has none; nobody links to it)
; ---- A record, and a key
kinds:      .res        2                                   ; A tree's keys' parts' kinds
skey:       .res        2 * (KEY_MAX + 1) + 4               ; The key looked for
rec:        .res        256                                 ; The record's cell
rc_off:     .res        COLS_MAX + 1                        ;   and its columns' places in it
a_has:      .res        1                                   ; A walk (ask.s): <> 0, it goes on after last ...
last:       .res        LAST_SIZE                           ;   the last cell it looked at: a key, or an index's ...
last_n:     .res        1                                   ;   and its bytes
looks:      .res        1                                   ; What this request may look at still
; ---- Text
O_SIZE      = 8
OLDS        = 6                                             ; (Two readers by turns, each in three at once: a read of 640 bytes is
                                                            ;   two requests)
win:        .res        PAGE_SIZE                           ; What a text has from w_at on ...
olds:       .res        PAGE_SIZE * OLDS                    ; (What it had before that: right after win)
w_fid:      .res        1                                   ;   whose (NONE: nobody's) ...
w_epoch:    .res        1                                   ;   when ...
w_at:       .res        4
w_n:        .res        2                                   ;   so many bytes ...
w_len:      .res        4                                   ;   and all the text's ...
w_whole:    .res        1                                   ;   if <> 0 (else as far as it was made)
w_skip:     .res        4                                   ; (While it's made: those before w_at still to come ...
w_skips:    .res        1                                   ;   <> 0: there are some ...
w_err:      .res        1                                   ;   and an error)
o_fid:      .res        O_SIZE * OLDS                       ; Whose each of olds is, when, where and how many bytes: as w_fid to w_n
o_next:     .res        1                                   ;   and the one win goes to next
pieces:     .res        1                                   ; How many of them this read has had something of ...
w_most:     .res        1                                   ;   and the last one's bytes, high byte
nbuf:       .res        NBUF_SIZE                           ; A number's text
v_end:      .res        1                                   ; put_value's: a text's last byte, in rec
f_n:        .res        1                                   ; put_column's: a value's bytes ...
f_from:     .res        2                                   ;   and where they were
esc_too:    .res        1                                   ; must_escape's: one more that it says yes to (0: none)
nlen:       .res        2
ename:      .res        ENAME_SIZE                          ; A name in a folder
elen:       .res        1
e_kind:     .res        1                                   ; What a stat record, or a text, is of
st:         .res        SR_SIZE                             ; The stat record
tname:      .res        16                                  ; A table's name, on the way through a database's
cu_ok:      .res        1                                   ; <> 0: the cursor is at the folder's last record
left:       .res        2                                   ; A folder read: the room left ...
want:       .res        4                                   ;   and the offset asked for, in the text (short_find: the hash)
cbuf:       .res        256                                 ; A ctl's line
ask_n:                                                      ; (... its length, as four bytes)
c_n:        .res        4
cache_bank: .res        1
cache_n:    .res        1                                   ; The cache's places
args:       .res        2

.code
; ****************************************************************************
; Init: its banks, the numbers library, the cache, the disks' names, and its letter.  IN: r0 = its arguments
init:
            MOVR        args, r0
            HYX2_BANKS_INIT
            jsr         num_open
            bcs         @done
            lda         #1                                  ; ($70-$7F needn't be kept: they aren't used)
            NUMCALL     NUM_OPTIONS
            jsr         cache_size
            bcs         @done
            pha
            jsr         BANKS_ALLOC
            sta         cache_bank
            pla
            bcs         @nomem
            asl                                             ; 16 pages a bank
            asl
            asl
            asl
            sta         cache_n
            stz         o_next
            FAR2        pg_reset
            lda         #NONE
            sta         cur_fid
            sta         tb_db
            jsr         text_none
            jsr         names_init
            bcs         @done
            lda         #'h'
            jmp         SRV_REGISTER                        ; (E_EXIST: there's one running)

@nomem:
            lda         #E_NOMEM
            sec
@done:
            rts

; .A = the cache's banks: the first argument, or CACHE_BANKS.  OUT: C = 1, .A = E_INVAL: it isn't 1 to 15
cache_size:
            MOVR        s, args
            lda         (s)
            beq         @none
            stz         t1
            ldy         #0
@digit:
            lda         (s),Y
            beq         @end
            sec
            sbc         #'0'
            cmp         #10
            bcs         @bad
            sta         t2
            lda         t1
            cmp         #2
            bcs         @bad
            asl                                             ; * 10
            sta         t1
            asl
            asl
            adc         t1
            adc         t2
            sta         t1
            iny
            bra         @digit

@end:
            lda         t1
            beq         @bad
            cmp         #CACHE_MAX + 1
            bcs         @bad
            rts

@none:
            lda         #CACHE_BANKS
            clc
            rts

@bad:
            lda         #E_INVAL
            sec
            rts

; Its namespace: the disks, where everyone has them.  Its first MOUNT makes it one of its own
names_init:
            ldx         #0
@mount:
            stx         i
            lda         n_spec,X
            sta         r0
            lda         n_spec + 1,X
            sta         r0 + 1
            lda         n_at,X
            sta         r1
            lda         n_at + 1,X
            sta         r1 + 1
            lda         #MREPL
            ldx         #'f'
            jsr         MOUNT
            bcs         @done
            ldx         i
            inx
            inx
            cpx         #N_NAMES * 2
            bcc         @mount
            clc
@done:
            rts

; ****************************************************************************
; The requests

; The serve entry
serve:
            jsr         SRV_TAKE                            ; .A = the request
            stz         TASK_INBOX + RQ_DONE
            stz         TASK_INBOX + RQ_DONE + 1
            ldx         #N_REQS - 1
:
            cmp         reqs,X
            beq         :+
            dex
            bpl         :-
            lda         #E_NOSYS
            sec
            jmp         SRV_REPLY
:
            txa
            asl
            tax
            lda         TASK_INBOX + RQ_FID
            sta         fid
            jsr         @go
            jmp         SRV_REPLY                           ; (It keeps .A and C)

@go:
            jmp         (reqvec,X)

r_ok:
            lda         #0
            clc
            rts

; R_DUP: one more fd on the same file
r_dup:
            jsr         fid_good
            bcs         @done
            lda         f_ask,X                             ; (A text, whatever was asked last, and if that's there still or not)
            beq         :+
            lda         #0
            bra         @is

:
            jsr         f_ready
            bcs         @done
            jsr         q_type
@is:
            sta         TASK_INBOX + RQ_PERM
            ldx         fid
            inc         f_refs,X
            stx         TASK_INBOX + RQ_FID
            clc
@done:
            rts

; R_CLUNK: one fewer.  The last: what was written is done, and an error in that is this one's, though it's closed
r_clunk:
            jsr         fid_good
            bcs         @done
            lda         f_refs,X
            dec
            bne         @kept
            jsr         d_fid
            bcs         @none
            jsr         d_close
            php
            pha
            jsr         d_fid
            lda         #0
            sta         (dp)
            ldx         fid
            jsr         @forget
            pla
            plp
@done:
            rts

@kept:
            sta         f_refs,X
            bra         r_ok

@none:
            jsr         @forget
            bra         r_ok

@forget:
            jsr         job_cancel
            ldx         fid
            ldy         f_db,X                              ; (What it was changing, and hasn't saved, is undone)
            cpy         #DBS
            bcs         :+
            lda         t_own,Y
            dec
            cmp         fid
            bne         :+
            sty         db
            jsr         t_end
            ldx         fid
:
            stz         f_refs,X
            stz         f_draft,X
            lda         f_log,X
            beq         :+
            stz         f_log,X
            lda         f_db,X
            sta         db
            jsr         log_close
            ldx         fid
:
            lda         #NONE                               ; (Another may have its number)
            cpx         cur_fid
            bne         :+
            sta         cur_fid
:
            cpx         w_fid
            bne         :+
            sta         w_fid
:
            ldy         #0
@old:
            txa
            cmp         o_fid,Y
            bne         :+
            lda         #NONE
            sta         o_fid,Y
:
            tya
            clc
            adc         #O_SIZE
            tay
            cpy         #O_SIZE * OLDS
            bcc         @old
            rts

; Is fid open?  OUT: C = 0, .X = it; or C = 1, .A = E_BADF
fid_good:
            ldx         fid
            cpx         #FIDS
            bcs         @bad
            lda         f_refs,X
            beq         @bad
            clc
            rts

@bad:
            lda         #E_BADF
            sec
            rts

; R_CREATE: a record, or values of one, that needn't be there; one that is, is replaced.  Anything else as R_OPEN has it
r_create:
            lda         TASK_INBOX + RQ_PERM
            bpl         :+
            jmp         no_perm                             ; (DM_DIR: a table's made by its database's ctl)
:
            lda         #DR_ON | DR_MAKE | DR_WHOLE
            sta         p_make
            bra         r_opens
.assert     DM_DIR = $80, error, "r_create: DM_DIR"

; R_OPEN
r_open:
            stz         p_make
            lda         TASK_INBOX + RQ_MODE
            and         #O_TRUNC
            beq         :+
            lda         #DR_MAKE | DR_WHOLE
:
            ora         #DR_ON
r_opens:                                                    ; (Its draft's flags, if it has one: .A)
            sta         o_flags
            stz         o_draft
            lda         #NONE                               ; (path is about to be another's)
            sta         cur_fid
            jsr         path_take
            bcs         @done
            jsr         parse
            bcs         @done
            lda         TASK_INBOX + RQ_MODE
            and         #O_RW_MASK | O_TRUNC
            ora         p_make
            beq         @mode
            jsr         q_type
            bne         @isdir
            lda         q_kind
            cmp         #Q_DBCTL
            beq         @mode
            cmp         #Q_ASK
            beq         @mode
            jsr         @drafted
            bcs         @done
@mode:
            ldx         #0                                  ; A free one
:
            lda         f_refs,X
            beq         @free
            inx
            cpx         #FIDS
            bne         :-
            jsr         @undraft
            lda         #E_NFILE
            sec
@done:
            rts

@isdir:
            lda         #E_ISDIR
            sec
            rts

@drafted:                                                   ; To be written: a draft for it
            ldx         q_db
            lda         db_ro,X
            beq         :+
            jmp         ro_err
:
            ldy         q_kind
            cpy         #Q_LOG                              ; (Those are only read)
            bcs         @noperm
            lda         t_own,X                             ; (Another's changing it)
            beq         :+
            lda         q_view
            beq         @busy
            lda         job_db                              ; (Nor what's being made anew here)
            dec
            cmp         q_db
            bne         :+
            lda         q_kind
            cmp         #Q_CTL
            beq         :+
@busy:
            jmp         t_busy

@noperm:
            jmp         no_perm
:
            ldx         q_kind
            lda         #DR_ON | DR_CTL
            cpx         #Q_CTL
            beq         :+
            lda         o_flags
            cpx         #Q_ROWS                             ; (Many records' values are only read, but for a table's, with their keys)
            bne         :+
            jsr         rows_open
            bne         @noperm
            lda         #DR_ON
:
            jsr         d_new
            sta         o_draft
            rts

@undraft:                                                   ; (No room for it)
            lda         o_draft
            beq         :+
            jsr         d_number
            lda         #0
            sta         (dp)
:
            rts

@free:
            inc         f_refs,X
            stz         f_has,X
            lda         o_draft
            sta         f_draft,X
            lda         q_db
            sta         f_db,X
            stx         fid
            stx         cur_fid
            stx         TASK_INBOX + RQ_FID
            lda         epoch
            sta         cur_epoch
            stz         f_fresh,X
            stz         f_ask,X
            stz         f_log,X
            lda         q_kind
            cmp         #Q_ASK
            bne         :+
            inc         f_ask,X
:
            cmp         #Q_LOG
            bne         :+
            inc         f_log,X
            jsr         log_open
            bcs         @nolog
:
            jsr         f_pos_at
            ldx         #3
            lda         #0
:
            sta         f_pos,Y
            sta         f_base,Y
            sta         f_end,Y
            iny
            dex
            bpl         :-
            lda         #<f_path
            ldy         #>f_path
            jsr         f_at                                ; d = its name's place
            ldy         #0
:
            lda         path,Y
            sta         (d),Y
            beq         :+
            iny
            bra         :-
:
            jsr         q_type
            sta         TASK_INBOX + RQ_PERM
            lda         q_kind                              ; Many records to be written are a change from now till it's closed
            cmp         #Q_ROWS
            bne         :+
            lda         o_draft
            beq         :+
            lda         q_view
            bne         :+
            jsr         t_begin
            bcs         @nolog
:
            clc
            rts

@nolog: ; (It's not to be opened after all: .A)
            pha
            jsr         @undraft
            pla
            ldx         fid
            stz         f_refs,X
            stz         f_log,X
            stz         f_draft,X
            ldy         #NONE
            sty         cur_fid
            sec
            rts

; .A = what the name is, as a qid type: QT_DIR, or 0 (and Z)
q_type:
            ldx         q_kind
            lda         kind_type,X
            rts

; Can the name's many records be written?  OUT: Z = 1 yes: they're all of a table's, and their keys are among the values.  Modifies .A, .X
rows_open:
            lda         q_nc
            bne         @done
            tax
:
            cpx         q_ncols
            beq         @no
            lda         q_cols,X
            beq         @done
            inx
            bra         :-

@no:
            lda         #1
@done:
            rts

; .Y = 4 * fid
f_pos_at:
            lda         fid
            asl
            asl
            tay
            rts

; d = the fid's PATH_SIZE bytes of the table at .A/.Y
f_at:
            sta         d
            sty         d + 1
            lda         fid
            lsr
            tax
            lda         #0
            ror                                             ; (C = 0 after: .A was 0)
            adc         d
            sta         d
            txa
            adc         d + 1
            sta         d + 1
            rts

; The request's file: its name taken apart, if it isn't already.  OUT: C = 0; or C = 1, .A = the error
f_ready:
            jsr         fid_good
            bcs         @done
            cpx         cur_fid
            bne         @again
            lda         epoch
            cmp         cur_epoch
            beq         @here
@again:
            lda         #NONE
            sta         cur_fid
            lda         #<f_path
            ldy         #>f_path
            jsr         f_at
            ldx         fid
            ldy         #0
:
            lda         (d),Y
            sta         path,Y
            beq         :+
            iny
            bra         :-
:
            stz         p_make                              ; (One being made needn't be there)
            lda         f_draft,X
            beq         :+
            jsr         d_number
            lda         (dp)
            and         #DR_MAKE
            sta         p_make
:
            jsr         parse
            bcs         @done
            ldx         fid                                 ; (A folder, on ask, is its keys as text)
            lda         f_ask,X
            beq         :+
            lda         q_kind
            cmp         #Q_TABLE
            bne         :+
            lda         #Q_KEYS
            sta         q_kind
:
            lda         fid
            sta         cur_fid
            lda         epoch
            sta         cur_epoch
@here:
            lda         q_view
            sta         view
            lda         q_db
            sta         db
            lda         q_kind
            sta         e_kind
            clc
@done:
            rts

; R_STAT
r_stat:
            jsr         f_ready
            bcc         :+
            rts
:
            ldx         path_at                             ; Its name: the last part of the one it was opened by
            ldy         #0
:
            lda         path,X
            beq         :+
            cmp         #'/'                                ; (A spec's, after it)
            beq         :+
            sta         ename,Y
            inx
            iny
            cpy         #SR_QTYPE - 1
            bne         :-
:
            sty         elen
            lda         q_kind
            bne         :+
            lda         #'/'
            sta         ename
            lda         #1
            sta         elen
:
            ldx         fid
            lda         f_ask,X
            beq         @named
            LDR         s, s_ask
            jsr         dir_named
            lda         #Q_ASK
            sta         e_kind
@named:
            jsr         mk_stat
            bcs         @done
            lda         e_kind
            cmp         #Q_ASK
            beq         @ready
            cmp         #Q_ROWS
            beq         @ready
            cmp         #Q_LOG
            bne         :+
            jsr         log_len
            bra         @send
:
            lda         fid                                 ; (The text was counted, and win has its start)
            sta         w_fid
            bra         @send

@ready:
            lda         q_kind
            sta         e_kind
            jsr         ready_len
            bcs         @done
@send:
            MOVR        r1, TASK_INBOX + RQ_BUF
            jsr         st_send
            LDR         TASK_INBOX + RQ_DONE, SR_SIZE
            clc
@done:
            rts

; The stat record to the client, at r1.  Modifies .A, .X, .Y, r0, r2
st_send:
            LDR         r0, st
            LDR         r2, SR_SIZE
            jmp         CLIENT_WRITE

; R_READ
r_read:
            jsr         f_ready
            bcs         @done
            lda         q_kind
            cmp         #Q_LOG
            bne         :+
            jmp         log_read
:
            cmp         #Q_NEW                              ; (Its first read begins it)
            bne         :+
            ldx         q_db
            ldy         t_own,X
            dey
            cpy         fid
            beq         :+
            jsr         t_new
            bcs         @done
            jsr         f_ready
:
            jsr         q_type
            beq         read_text
            jmp         read_dir

@done:
            rts

; ---- A text

; The bytes asked for, from win: made again from where it ends, as long as more's wanted and there's more
read_text:
            lda         #LOOKS
            sta         looks
            jsr         f_pos_at                            ; A new answer starts wherever its first read is ...
            ldx         fid
            lda         f_fresh,X
            bne         @base
            lda         TASK_INBOX + RQ_OFFSET              ;   and so does an old one, read again from before it
            cmp         f_base,Y
            lda         TASK_INBOX + RQ_OFFSET + 1
            sbc         f_base + 1,Y
            lda         TASK_INBOX + RQ_OFFSET + 2
            sbc         f_base + 2,Y
            lda         TASK_INBOX + RQ_OFFSET + 3
            sbc         f_base + 3,Y
            bcs         @want
@base:
            stz         f_fresh,X
            ldx         #0
:
            lda         TASK_INBOX + RQ_OFFSET,X
            sta         f_base,Y
            iny
            inx
            cpx         #4
            bne         :-
            jsr         f_pos_at
@want:
            ldx         #0                                  ; Want: the offset in the text
            sec
            php
:
            plp
            lda         TASK_INBOX + RQ_OFFSET,X
            sbc         f_base,Y
            sta         want,X
            php
            iny
            inx
            cpx         #4
            bne         :-
            plp
            MOVR        left, TASK_INBOX + RQ_COUNT
            stz         pieces
@piece:
            jsr         one_more
            bcc         :+
            jmp         @ok

:
            jsr         have_text
            bcs         @end
            cpx         left                                ; (.X/.Y: those there are; no more than are wanted)
            tya
            sbc         left + 1
            bcc         :+
            ldx         left
            ldy         left + 1
:
            stx         r2
            sty         r2 + 1
            inc         pieces
            clc
            lda         TASK_INBOX + RQ_BUF
            adc         TASK_INBOX + RQ_DONE
            sta         r1
            lda         TASK_INBOX + RQ_BUF + 1
            adc         TASK_INBOX + RQ_DONE + 1
            sta         r1 + 1
            clc
            txa
            adc         TASK_INBOX + RQ_DONE
            sta         TASK_INBOX + RQ_DONE
            tya
            adc         TASK_INBOX + RQ_DONE + 1
            sta         TASK_INBOX + RQ_DONE + 1
            clc
            txa
            adc         want
            sta         want
            tya
            adc         want + 1
            sta         want + 1
            bcc         :+
            inc         want + 2
            bne         :+
            inc         want + 3
:
            sec
            lda         left
            sbc         r2
            sta         left
            lda         left + 1
            sbc         r2 + 1
            sta         left + 1
            jsr         CLIENT_WRITE
            bra         @piece

@end:                                                       ; (.A = 0: the text's end.  An error is the next read's, if
            tax                                             ;   this one has something; but not E_AGAIN: half a line
            beq         @ok                                 ;   would look like the last.  All of it's asked again)
            cmp         #E_AGAIN
            bne         :+
            stz         TASK_INBOX + RQ_DONE
            stz         TASK_INBOX + RQ_DONE + 1
:
            lda         TASK_INBOX + RQ_DONE
            ora         TASK_INBOX + RQ_DONE + 1
            bne         @ok
            txa
            jmp         again

@ok:
            jsr         f_pos_at                            ; Where its next read will likely be
            clc
            lda         TASK_INBOX + RQ_OFFSET
            adc         TASK_INBOX + RQ_DONE
            sta         f_end,Y
            lda         TASK_INBOX + RQ_OFFSET + 1
            adc         TASK_INBOX + RQ_DONE + 1
            sta         f_end + 1,Y
            lda         TASK_INBOX + RQ_OFFSET + 2
            adc         #0
            sta         f_end + 2,Y
            lda         TASK_INBOX + RQ_OFFSET + 3
            adc         #0
            sta         f_end + 3,Y
            clc
            rts

; May this read have one more piece?  Not if there's no room left.  Many records': two at most, and the second only if the first was cut short of a line's
; end by its room.  So it has a whole line, and the piece it began in is kept for a reader that goes back to the line's end.
; OUT: C = 0 yes; C = 1 no.  Modifies .A, .X
one_more:
            lda         left
            ora         left + 1
            beq         @no
            lda         q_kind
            cmp         #Q_ROWS
            bcc         @yes
            ldx         pieces
            beq         @yes
            dex
            bne         @no
            lda         w_most
            cmp         #>PAGE_SIZE
            bne         @no
            lda         looks                               ; (It may look for the rest of that line)
            cmp         #LOOKS / 4
            bcs         @yes
            lda         #LOOKS / 4
            sta         looks
@yes:
            clc
            rts

@no:
            sec
            rts

; Error .A given; E_AGAIN: it's asked again at once, after whoever else is waiting
again:
            cmp         #E_AGAIN
            bne         :+
            inc         TASK_EVENT
:
            sec
            rts

; The text at offset want: in win, or in what win had before (a program that reads a line at a time reads past its end and
; goes back), or made from there on.  OUT: C = 0, r0 = where, .X/.Y = how many bytes there; or C = 1: .A = 0, it's the
; text's end; <> 0, the error
have_text:
            ldx         #0
            jsr         @in
            bcc         @done
            lda         w_fid                               ; Past it all?
            cmp         fid
            bne         @old
            lda         w_epoch
            cmp         epoch
            bne         @old
            lda         w_whole
            beq         @old
            lda         want
            cmp         w_len
            lda         want + 1
            sbc         w_len + 1
            lda         want + 2
            sbc         w_len + 2
            lda         want + 3
            sbc         w_len + 3
            bcs         @none
@old:
            ldx         #o_fid - w_fid
:
            jsr         @in
            bcc         @done
            txa
            adc         #O_SIZE - 1                         ; (C = 1)
            tax
            cpx         #o_fid - w_fid + O_SIZE * OLDS
            bcc         :-
            jsr         keep_win
            MOVR        w_at, want
            MOVR        w_at + 2, want + 2
            jsr         make_text
            bcs         @done
            lda         fid
            sta         w_fid
            ldx         #0
            jsr         @in
            bcc         @done
@none:
            lda         #0
            sec
@done:
            rts

@in: ; Has it win (.X = 0), or one of olds?
            lda         w_fid,X
            cmp         fid
            bne         @not
            lda         w_epoch,X
            cmp         epoch
            bne         @not
            sec
            lda         want
            sbc         w_at,X
            sta         r0
            lda         want + 1
            sbc         w_at + 1,X
            sta         r0 + 1
            lda         want + 2
            sbc         w_at + 2,X
            sta         r1
            lda         want + 3
            sbc         w_at + 3,X
            bcc         @not
            ora         r1
            bne         @not
            sec                                             ; How many from there on
            lda         w_n,X
            sbc         r0
            sta         r1
            lda         w_n + 1,X
            sbc         r0 + 1
            sta         r1 + 1
            bcc         @not
            ora         r1
            beq         @not
            lda         w_n + 1,X
            sta         w_most
            lda         #>win                               ; (olds are right after win)
            cpx         #0
            beq         :+
            txa                                             ; (The Nth of them: O_SIZE * N on, and 512 * N)
            sbc         #o_fid - w_fid
            lsr
            lsr
            clc
            adc         #>olds
:
            tax
            clc
            lda         r0
            adc         #<win
            sta         r0
            txa
            adc         r0 + 1
            sta         r0 + 1
            ldx         r1
            ldy         r1 + 1
            clc
            rts

@not:
            sec
            rts

; What win has kept in olds, as it's to be another's: over the oldest of them.  Modifies .A, .X, .Y, r0, r1
keep_win:
            lda         w_fid
            cmp         #NONE
            beq         @done
            ldy         o_next
            tya
            lsr
            lsr
            clc
            adc         #>olds
            sta         r0 + 1
            inc
            sta         r1 + 1
            lda         #<olds
            sta         r0
            sta         r1
            ldx         #0
:
            lda         w_fid,X
            sta         o_fid,Y
            iny
            inx
            cpx         #O_SIZE
            bne         :-
            cpy         #O_SIZE * OLDS
            bcc         :+
            ldy         #0
:
            sty         o_next
            ldy         #0
:
            lda         win,Y
            sta         (r0),Y
            lda         win + 256,Y
            sta         (r1),Y
            iny
            bne         :-
@done:
            rts

; What's been made of a text is nobody's, in win or in olds.  Modifies .A
text_none:
            phx
            ldx         #O_SIZE * OLDS - 1
            lda         #NONE
            sta         w_fid
:
            sta         o_fid,X
            dex
            bpl         :-
            plx
            rts

; The length st gives for a text that's never made whole (ask's, many records'): the end of what's ready.  So it's past
; the file's place (where its last read ended) as long as there's more, and at it once there's none: BASIC's EOF.
; OUT: C = 0; or C = 1, .A = the error
ready_len:
            lda         #LOOKS
            sta         looks
            jsr         f_pos_at
            ldx         #0
            lda         q_kind                              ; (Nothing asked: nothing's ready)
            cmp         #Q_ASK
            beq         @ok
            ldx         fid
            lda         f_fresh,X
            bne         @fresh
            ldx         #0
            sec
            php
:
            plp
            lda         f_end,Y
            sbc         f_base,Y
            sta         want,X
            php
            iny
            inx
            cpx         #4
            bne         :-
            plp
            bra         @look

@fresh:
            stz         want
            stz         want + 1
            stz         want + 2
            stz         want + 3
@look:
            jsr         have_text
            bcc         @more
            tax
            beq         :+
            jmp         again
:
            ldx         fid                                 ; There's no more: its place, or 0 if it's not been read of
            lda         f_fresh,X                           ;   (which its place can't be before)
            bne         @ok
            ldx         #0
            ldy         #0
@more:                                                      ; Its place, and .X/.Y more
            sty         t1
            txa
            pha
            jsr         f_pos_at
            pla
            clc
            adc         f_end,Y
            sta         st + SR_LENGTH
            lda         t1
            adc         f_end + 1,Y
            sta         st + SR_LENGTH + 1
            lda         f_end + 2,Y
            adc         #0
            sta         st + SR_LENGTH + 2
            lda         f_end + 3,Y
            adc         #0
            sta         st + SR_LENGTH + 3
@ok:
            clc
            rts

; The text of what e_kind says (the name's, or a folder's record's in rec) made: win its bytes from w_at on, w_n of
; them; w_len, all of it (w_whole).  OUT: C = 0; or C = 1, .A = the error.  Nobody's until the caller says whose (w_fid)
make_text:
            lda         #NONE
            sta         w_fid
            lda         epoch
            sta         w_epoch
            stz         w_n
            stz         w_n + 1
            stz         w_err
            ldx         #3
:
            stz         w_len,X
            lda         w_at,X
            sta         w_skip,X
            dex
            bpl         :-
            jsr         skips
            lda         #1
            sta         w_whole
            LDR         wp, win
            lda         e_kind
            asl
            tax
            jsr         @go
            bcs         :+
            lda         w_err
            cmp         #1
:
            rts

@go:
            jmp         (textvec,X)

no_text:
            clc
            rts

; w_skips: is there any of w_skip?  Modifies .A
skips:
            lda         w_skip
            ora         w_skip + 1
            ora         w_skip + 2
            ora         w_skip + 3
            sta         w_skips
            rts

; A byte .A of a text.  Keeps .A, .X, .Y
put:
            pha
            inc         w_len
            beq         @carry
@counted:
            lda         w_skips
            bne         @skip
            lda         w_n + 1
            cmp         #>PAGE_SIZE
            bcs         @out
            pla
            sta         (wp)
            pha
            inc         wp
            bne         :+
            inc         wp + 1
:
            inc         w_n
            bne         @out
            inc         w_n + 1
@out:
            pla
            rts

@carry:
            inc         w_len + 1
            bne         @counted
            inc         w_len + 2
            bne         @counted
            inc         w_len + 3
            bra         @counted

@skip:
            lda         w_skip
            bne         @low
            lda         w_skip + 1
            bne         :++
            lda         w_skip + 2
            bne         :+
            dec         w_skip + 3
:
            dec         w_skip + 2
:
            dec         w_skip + 1
@low:
            dec         w_skip
            jsr         skips
            pla
            rts

; The string at .A/.X.  Modifies .A, .X, .Y, s
puts:
            sta         s
            stx         s + 1
            ldy         #0
:
            lda         (s),Y
            beq         :+
            jsr         put
            iny
            bne         :-
:
            rts

; Column .X's name.  Modifies .A, .X, .Y, s
put_col:
            jsr         col_name
            jmp         puts

; .A/.X = column .X's name
col_name:
            stz         t2
            txa
            asl
            asl
            asl
            asl
            rol         t2                                  ; (COLS_MAX is 32: 9 bits)
            clc
            adc         #<tb_cols
            pha
            lda         t2
            adc         #>tb_cols
            tax
            pla
            rts

; rec's column .X, as text: its new lines, tabs and backslashes escaped; nothing for nothing
put_value:
            lda         rc_off,X
            beq         @done
            ldy         tb_lk,X
            beq         :+
            jmp         put_link
:
            ldy         tb_kind,X
            cpy         #KIND_NUMBER
            beq         @number
            tax
            clc                                             ; Its last byte's place (a record's 240 at most)
            adc         rec,X
            sta         v_end
            jsr         put_plain                           ; What can be put all at once
@byte:
            cpx         v_end
            beq         @done
            inx
            lda         rec,X
            cmp         #'\'
            beq         @esc
            cmp         #TAB
            beq         @tab
            cmp         #LF
            beq         @lf
@put:
            jsr         put
            bra         @byte

@done:
            rts

@tab:
            lda         #'t'
            bra         @esc

@lf:
            lda         #'n'
@esc:
            pha
            lda         #'\'
            jsr         put
            pla
            bra         @put

@number:
            jsr         num_text
            bcs         @bad
            ldx         nlen                                ; (nlen's bytes, counted down in .X and t2)
            lda         nlen + 1
            sta         t2
            LDR         s, nbuf
:
            txa
            bne         :+
            lda         t2
            beq         @done
            dec         t2
:
            dex
            lda         (s)
            jsr         put
            inc         s
            bne         :--
            inc         s + 1
            bra         :--

@bad:
            sta         w_err
            rts

; The bytes after rec + .X, to rec + v_end, straight into win: all, if none of a text comes before it (w_skips) and there's
; room, or as far as the first to escape.  OUT: .X = the last put.  Modifies .A, .Y
put_plain:
            lda         w_skips
            bne         @none
            sec                                             ; Room for them all?
            stx         t2
            lda         v_end
            sbc         t2
            clc
            adc         w_n
            tay
            lda         w_n + 1
            adc         #0
            cmp         #>PAGE_SIZE
            bcs         @none                               ; (Just full too: put sees to it)
            ldy         #0
@byte:
            cpx         v_end
            beq         @end
            inx
            lda         rec,X
            cmp         #'\'
            beq         @stop
            cmp         #LF + 1
            bcc         @low
@plain:
            sta         (wp),Y
            iny
            bra         @byte

@low:
            cmp         #TAB
            bcc         @plain
@stop:
            dex
@end:
            clc                                             ; .Y more
            tya
            adc         wp
            sta         wp
            bcc         :+
            inc         wp + 1
            clc
:
            tya
            adc         w_n
            sta         w_n
            bcc         :+
            inc         w_n + 1
            clc
:
            tya
            adc         w_len
            sta         w_len
            bcc         @none
            inc         w_len + 1
            bne         @none
            inc         w_len + 2
            bne         @none
            inc         w_len + 3
@none:
            rts

; An integer of two bytes at most, at rec + .A, as text: nbuf, nlen, as the library writes it in tens (two numbers in a
; record were a third of a table's reading).  OUT: C = 0; or C = 1: it's another number.  Modifies .X, .Y, .A, t1, t2
int_text:
            tax
            stz         t2
            ldy         #0
            lda         rec,X
            bmi         @long
            cmp         #$40                                ; (0 to 63, and -64 to -1)
            bcc         @have
            lda         #'-'
            sta         nbuf
            iny
            sec
            lda         #$80
            sbc         rec,X
            bra         @have

@long:
            and         #$EE                                ; ($80, $81, $90, $91)
            cmp         #$80
            bne         @other
            lda         rec,X
            and         #$10
            beq         :+
            lda         #'-'
            sta         nbuf
            iny
:
            lda         rec,X
            lsr
            bcc         :+
            lda         rec + 2,X
            sta         t2
:
            lda         rec + 1,X
@have:
            sta         t1
            stz         nlen + 1                            ; (No digit yet)
            ldx         #0
@ten:
            lda         #'0' - 1
            sta         nlen
@less:
            inc         nlen
            sec
            lda         t1
            sbc         tens_lo,X
            pha
            lda         t2
            sbc         tens_hi,X
            bcc         @digit
            sta         t2
            pla
            sta         t1
            bra         @less

@digit:
            pla
            lda         nlen
            cmp         #'0'
            bne         :+
            bit         nlen + 1                            ; (A nought before the first digit)
            bpl         @next
:
            sta         nbuf,Y
            iny
            lda         #$80
            sta         nlen + 1
@next:
            inx
            cpx         #4
            bne         @ten
            lda         t1
            ora         #'0'
            sta         nbuf,Y
            iny
            sty         nlen
            stz         nlen + 1
            clc
            rts

@other:
            sec
            rts

tens_lo:    .byte       <10000, <1000, <100, <10
tens_hi:    .byte       >10000, >1000, >100, >10

; The number at rec + .A as text: nbuf, nlen.  OUT: C = 0; or C = 1, .A = the error.  Modifies .X, .Y, r0-r4, t1, t2
num_text:
            pha
            jsr         int_text
            pla
            bcs         :+
            rts
:
            clc
            adc         #<rec
            sta         r0
            lda         #>rec
            adc         #0
            sta         r0 + 1
; The number at r0, so
num_at:
            LDR         r2, nbuf
            LDR         r3, NBUF_SIZE
            stz         r4
            stz         r4 + 1
            NUMCALL     NUM_DISPLAY
            bcs         :+
            sta         nlen
            stx         nlen + 1
            rts
:
            cmp         #NE_ROOM
            beq         :+
            lda         #E_IO                               ; (Not a number: damage)
            sec
            rts
:
            lda         #E_TOOBIG
            sec
            rts

; ---- The texts

; A record: column=value, a line each
text_record:
            stz         col
@column:
            ldx         col
            cpx         tb_n
            beq         @end
            cpx         tb_id                               ; (Its row ID isn't shown, unless it's asked for)
            beq         @next
            lda         rc_off,X
            beq         @next
            jsr         put_col
            lda         #'='
            jsr         put
            ldx         col
            jsr         put_value
            lda         #LF
            jsr         put
@next:
            inc         col
            bra         @column

@end:
            clc
            rts

; A : name's values, a tab between them, and a new line
text_values:
            stz         col
@column:
            ldy         col
            cpy         q_ncols
            beq         @end
            tya
            beq         :+
            lda         #TAB
            jsr         put
:
            ldx         q_cols,Y
            jsr         put_column
            inc         col
            bra         @column

@end:
            lda         #LF
            jsr         put
            clc
            rts

; Rec's column .X as text, as q_cols has it: one that links lead to is in rec while it's put, where the first column's
put_column:
            txa
            bmi         :+
            jmp         put_value
:
            and         #<~FOLLOW
            tax
            FAR2        follow
            bcs         @bad
            tay
            beq         @done
            sty         f_n
            MOVR        f_from, vp
            jsr         @swap
            ldx         #RC_VALUES
            stx         rc_off + FP_COL
            ldx         #FP_COL
            jsr         put_value
            MOVR        vp, f_from
            ldy         f_n
@swap:
            dey
            lda         (vp),Y
            ldx         rec + RC_VALUES,Y
            sta         rec + RC_VALUES,Y
            txa
            sta         (vp),Y
            tya
            bne         @swap
@done:
            rts

@bad:
            sta         w_err
            rts

; Many records': their values, or (Q_KEYS) their keys, a line each.  Made from the line that the last one read of begins
; (f_pos, f_last), so it never goes through more than that; as far as win holds, or as long as it may look
text_rows:
            jsr         f_pos_at                            ; Before that line: from the first
            lda         w_at
            cmp         f_pos,Y
            lda         w_at + 1
            sbc         f_pos + 1,Y
            lda         w_at + 2
            sbc         f_pos + 2,Y
            lda         w_at + 3
            sbc         f_pos + 3,Y
            bcs         @from
            ldx         fid
            stz         f_has,X
            lda         #0
            sta         f_pos,Y
            sta         f_pos + 1,Y
            sta         f_pos + 2,Y
            sta         f_pos + 3,Y
@from:
            ldx         #0                                  ; Its offset, and what comes before w_at after it
            sec
            php
:
            lda         f_pos,Y
            sta         w_len,X
            plp
            lda         w_at,X
            sbc         f_pos,Y
            sta         w_skip,X
            php
            iny
            inx
            cpx         #4
            bne         :-
            plp
            jsr         skips
            jsr         walk_at
@row:
            FAR2        a_next
            bcs         @end
            lda         e_kind
            cmp         #Q_KEYS
            beq         @key
            jsr         text_values
            bra         @put

@key:
            jsr         put_key
            lda         #LF
            jsr         put
@put:
            lda         w_err
            bne         @bad
            lda         w_n + 1                             ; Full?  (The next goes on from this line, all of it or not)
            cmp         #>PAGE_SIZE
            bcs         @part
            jsr         @here
            bra         @row

@bad:
            sec
            rts

@end:
            tax
            beq         @ok                                 ; (There are no more: it's whole)
            cmp         #E_AGAIN
            bne         @bad
            jsr         @here                               ; It's looked for long enough: what there is, if there's any
            lda         w_n
            ora         w_n + 1
            bne         @part
            lda         #E_AGAIN
            sec
            rts

@part:
            stz         w_whole
@ok:
            clc
            rts

@here:                                                      ; The next line starts here, after last
            jsr         f_pos_at
            ldx         #0
:
            lda         w_len,X
            sta         f_pos,Y
            iny
            inx
            cpx         #4
            bne         :-
; The fid's walk: as far as last
walk_keep:
            jsr         f_last_at
            ldy         last_n
            beq         :++
:
            dey
            lda         last,Y
            sta         (d),Y
            cpy         #0
            bne         :-
            ldx         fid
            lda         #1
            sta         f_has,X
:
            rts

; A walk through what the name picks, from after the fid's last
walk_at:
            ldx         fid
            lda         f_has,X
            sta         a_has
            stz         last_n                              ; (Nothing looked at yet)
            beq         :++
            jsr         f_last_at
            ldy         #LAST_SIZE - 1
:
            lda         (d),Y
            sta         last,Y
            dey
            bpl         :-
:
            FAR2        a_start
            rts

; Rec's key, as a name has it: escaped, all of it
put_key:
            jsr         key_text
            bcc         put_name
            sta         w_err
            rts

; The t1 bytes at s, as a name has them.  Modifies .A, .Y
put_name:
            ldy         #0
@byte:
            cpy         t1
            beq         @done
            lda         (s),Y
            jsr         must_escape
            bcc         @put
            pha
            lda         #'%'
            jsr         put
            pla
            pha
            lsr
            lsr
            lsr
            lsr
            jsr         hex
            jsr         put
            pla
            jsr         hex
@put:
            jsr         put
            iny
            bra         @byte

@done:
            rts

; Rec's key as text: s, t1 bytes (a number's no longer than 255 digits).  OUT: C = 0; or C = 1, .A = the error
key_text:
            lda         tb_kind
            cmp         #KIND_NUMBER
            beq         @number
            LDR         s, rec + RC_VALUES + 1
            lda         rec + RC_VALUES
            sta         t1
            clc
            rts

@number:
            lda         #RC_VALUES
            jsr         num_text
            bcc         key_num
            rts

; Num_text's, or num_at's, as a key's text: s, t1.  OUT: C = 0; or C = 1, .A = E_TOOBIG
key_num:
            LDR         s, nbuf
            lda         nlen
            sta         t1
            lda         nlen + 1
            beq         @ok
            lda         #E_TOOBIG
            sec
            rts

@ok:
            clc
            rts

; The databases' ctl: open NAME FILE, a line each
text_dbctl:
            stz         i
@db:
            ldx         i
            lda         db_used,X
            beq         @next
            lda         #<s_open
            ldx         #>s_open
            jsr         puts
            lda         #' '
            jsr         put
            lda         i
            jsr         db_name_at
            jsr         puts
            lda         #' '
            jsr         put
            lda         i
            jsr         db_file_at
            jsr         puts
            lda         #LF
            jsr         put
@next:
            inc         i
            lda         i
            cmp         #DBS
            bne         @db
            clc
            rts

; .A/.X = database .A's name.  Modifies .Y
db_name_at:
            asl
            asl
            asl
            asl
            ldx         #>db_name
            clc
            adc         #<db_name
            bcc         :+
            inx
:
            rts

; .A/.X = database .A's file's name
db_file_at:
            lsr
            tax
            lda         #0
            ror
            adc         #<db_file                           ; (C = 0)
            pha
            txa
            adc         #>db_file
            tax
            pla
            rts

; A transaction's number: four digits
text_new:
            lda         db
            asl
            tax
            phx
            lda         t_num + 1,X
            jsr         @two
            plx
            lda         t_num,X
            jsr         @two
            lda         #LF
            jsr         put
            clc
            rts

@two:
            pha
            lsr
            lsr
            lsr
            lsr
            jsr         @digit
            pla
            and         #$0F
@digit:
            ora         #'0'
            jmp         put

; A database's ctl: the commands that would make its tables, each one's indexes after it; and its links, after all of them
text_ctl:
            stz         tname                               ; (Before the first)
@table:
            jsr         table_after
            bcc         :+
            jmp         @end
:
            lda         #<s_table                           ; table NAME COLUMN:KIND ...
            ldx         #>s_table
            jsr         puts
            lda         #' '
            jsr         put
            lda         #<tb_name
            ldx         #>tb_name
            jsr         puts
            stz         col
@column:
            ldx         col
            cpx         tb_id
            beq         @shown
            lda         #' '
            jsr         put
            ldx         col
            jsr         put_col
            lda         #':'
            jsr         put
            ldy         col
            lda         tb_dkind,Y
            beq         :+
            lda         #<s_number
            ldx         #>s_number
            bra         :++
:
            lda         #<s_text
            ldx         #>s_text
:
            jsr         puts
@shown:
            inc         col
            lda         col
            cmp         tb_n
            bcc         @column
            lda         #LF
            jsr         put
            lda         #1                                  ; index NAME COLUMN
            sta         col
@index:
            ldx         col
            cpx         tb_n
            bcc         :+
            jmp         @table
:
            cpx         tb_id                               ; (A row ID's, and a link's own, are made with them)
            beq         @next
            lda         tb_lk,X
            bne         @next
            lda         tb_tree,X
            beq         @next
            lda         #<s_index
            ldx         #>s_index
            jsr         @of
            lda         #LF
            jsr         put
@next:
            inc         col
            bra         @index

@of:                                                        ; .A/.X, the table's name, column col's
            jsr         puts
            lda         #' '
            jsr         put
            lda         #<tb_name
            ldx         #>tb_name
            jsr         puts
            lda         #' '
            jsr         put
            ldx         col
            jmp         put_col

@end:
            tax                                             ; (.A = 0: there are no more; else an error)
            bne         @last
            stz         tname
@links:
            jsr         table_after
            bcs         @last
            stz         col
@link:                                                      ; link NAME COLUMN ../TO [cascade]
            inc         col
            ldx         col
            cpx         tb_n
            bcs         @links
            lda         tb_lk,X
            beq         @link
            lda         #<s_link
            ldx         #>s_link
            jsr         @of
            lda         #' '
            jsr         put
            lda         #<s_up
            ldx         #>s_up
            jsr         puts
            ldx         col
            jsr         to_at
            jsr         puts
            ldx         col
            lda         tb_lk,X
            cmp         #LK_CASCADES
            bne         :+
            lda         #' '
            jsr         put
            lda         #<s_cascade
            ldx         #>s_cascade
            jsr         puts
:
            lda         #LF
            jsr         put
            bra         @link

@last:
            cmp         #1
            rts

; ****************************************************************************
; Folders

; The records from the offset on, as many whole ones as there's room for.  A read goes on from the one before it; one from
; another place starts again
read_dir:
            ldx         #3
:
            lda         TASK_INBOX + RQ_OFFSET,X
            sta         want,X
            dex
            bpl         :-
            lda         want
            and         #SR_SIZE - 1
            beq         :+
            lda         #E_INVAL
            sec
            rts
:
            MOVR        left, TASK_INBOX + RQ_COUNT
            stz         cu_ok
            lda         #LOOKS
            sta         looks
            jsr         f_pos_at                            ; Is it where the last one ended?
            lda         want
            cmp         f_pos,Y
            lda         want + 1
            sbc         f_pos + 1,Y
            lda         want + 2
            sbc         f_pos + 2,Y
            lda         want + 3
            sbc         f_pos + 3,Y
            bcs         @skip
            lda         #0                                  ; Before it: from the start
            sta         f_pos,Y
            sta         f_pos + 1,Y
            sta         f_pos + 2,Y
            sta         f_pos + 3,Y
            ldx         fid
            stz         f_has,X
@skip:                                                      ; After it: on to there
            jsr         f_pos_at
            lda         want
            cmp         f_pos,Y
            bne         :+
            lda         want + 1
            cmp         f_pos + 1,Y
            bne         :+
            lda         want + 2
            cmp         f_pos + 2,Y
            bne         :+
            lda         want + 3
            cmp         f_pos + 3,Y
            beq         @record
:
            jsr         dir_one
            bcs         @end
            jsr         dir_on
            bra         @skip

@record:
            lda         left + 1
            bne         :+
            lda         left
            cmp         #SR_SIZE
            bcc         @done
:
            jsr         dir_one
            bcs         @end
            jsr         mk_stat
            bcs         @end
            clc
            lda         TASK_INBOX + RQ_BUF
            adc         TASK_INBOX + RQ_DONE
            sta         r1
            lda         TASK_INBOX + RQ_BUF + 1
            adc         TASK_INBOX + RQ_DONE + 1
            sta         r1 + 1
            jsr         st_send
            jsr         dir_on
            clc
            lda         TASK_INBOX + RQ_DONE
            adc         #SR_SIZE
            sta         TASK_INBOX + RQ_DONE
            bcc         :+
            inc         TASK_INBOX + RQ_DONE + 1
:
            sec
            lda         left
            sbc         #SR_SIZE
            sta         left
            bcs         @record
            dec         left + 1
            bra         @record

@done:
            clc
            rts

@end:                                                       ; (.A = 0: no more.  An error is the next read's, if this
            tax                                             ;   one has some)
            beq         @done
            lda         TASK_INBOX + RQ_DONE
            ora         TASK_INBOX + RQ_DONE + 1
            bne         @done
            txa
            jmp         again

; The fid's place in its folder one record on
dir_on:
            jsr         f_pos_at
            clc
            lda         f_pos,Y
            adc         #SR_SIZE
            sta         f_pos,Y
            bcc         :+
            lda         f_pos + 1,Y
            adc         #0
            sta         f_pos + 1,Y
            lda         f_pos + 2,Y
            adc         #0
            sta         f_pos + 2,Y
            lda         f_pos + 3,Y
            adc         #0
            sta         f_pos + 3,Y
:
            rts

; The folder's next: what it is (e_kind, and db, tb_*, rec: what mk_stat looks at), and its name (ename, elen).
; OUT: C = 0; or C = 1: .A = 0, there are no more; <> 0, the error
dir_one:
            lda         q_kind
            cmp         #Q_DB
            beq         dir_db
            cmp         #Q_TABLE
            bne         :+
            jmp         dir_table
:

; /: ctl, then the databases
            ldx         fid
            ldy         f_has,X
            bne         @db
            inc         f_has,X
            lda         #Q_DBCTL
            sta         e_kind
            bra         dir_ctl

@db:
            cpy         #DBS + 1
            bcs         dir_end
            inc         f_has,X
            lda         db_used - 1,Y
            beq         :+
            dey
            sty         db
            lda         #Q_DB
            sta         e_kind
            tya
            jsr         db_name_at
            bra         dir_name
:
            iny
            bra         @db

dir_ctl:
            lda         #<s_ctl
            ldx         #>s_ctl
; Its name: the string at .A/.X (dir_named: at s)
dir_name:
            sta         s
            stx         s + 1
dir_named:
            ldy         #0
:
            lda         (s),Y
            beq         :+
            sta         ename,Y
            iny
            bra         :-
:
            sty         elen
            clc
            rts

dir_end:
            lda         #0
            sec
            rts

; A database: ctl, ask, then its tables.  (new, log and a transaction's N aren't listed: whoever copies all there is would begin
; a transaction, wait for a change that needn't come, and have every record twice)
dir_db:
            ldx         fid
            ldy         f_has,X
            cpy         #2
            bcs         @table
            inc         f_has,X
            lda         #Q_ASK
            sta         e_kind
            lda         #<s_ask
            ldx         #>s_ask
            cpy         #1
            beq         dir_name
            lda         #Q_CTL
            sta         e_kind
            jsr         f_last_at
            lda         #0
            sta         (d)                                 ; (Its tables: from the first)
            bra         dir_ctl

@table:
            jsr         f_last_at
            ldy         #NAME_MAX
:
            lda         (d),Y
            sta         tname,Y
            dey
            bpl         :-
            jsr         table_after
            bcs         @done
            jsr         f_last_at
            ldy         #NAME_MAX
:
            lda         tname,Y
            sta         (d),Y
            dey
            bpl         :-
            lda         #Q_TABLE
            sta         e_kind
            lda         #<tname
            ldx         #>tname
            bra         dir_name

@done:
            rts

; A table's records, or a question's.  f_last has the last one looked at
dir_table:
            lda         cu_ok
            bne         :+
            inc         cu_ok
            jsr         walk_at
:
            FAR2        a_next
            bcs         @end
            jsr         walk_keep
            lda         #Q_RECORD
            sta         e_kind
            jmp         key_name

@end:
            pha                                             ; (It's looked for long enough: it goes on from there)
            jsr         walk_keep
            pla
            sec
            rts

; d = the fid's f_last
f_last_at:
            lda         #<f_last
            ldy         #>f_last
            jmp         f_at

; ename = the name that opens rec's record: its key, escaped; one too long for a stat record cut, with a ~ and its
; hash (short_find finds it by them).  OUT: C = 0
key_name:
            stz         elen
            jsr         key_text
            bcc         @start
            stz         t1                                  ; (No text of it, or one of 256 digits and more: its hash alone)
@start:
            ldy         #0
            ldx         #0
@byte:
            cpy         t1
            beq         @end
            cpx         #ENAME_SIZE - 3
            bcs         @end                                ; (Too long already)
            lda         (s),Y
            jsr         must_escape
            bcs         @escape
            sta         ename,X
            inx
@on:
            iny
            bra         @byte

@escape:
            pha
            lda         #'%'
            sta         ename,X
            inx
            pla
            pha
            lsr
            lsr
            lsr
            lsr
            jsr         hex_put
            pla
            jsr         hex_put
            bra         @on

@end:
            stx         elen
            cpx         #SR_QTYPE
            bcs         @short
            txa
            bne         @ok
@short:
            cpx         #SHORT_CUT                          ; Cut, but not in the middle of an escape
            bcc         @cut
            ldx         #SHORT_CUT
            lda         ename + SHORT_CUT - 1
            cmp         #'%'
            beq         :+
            lda         ename + SHORT_CUT - 2
            cmp         #'%'
            bne         @cut
            dex
:
            dex
@cut:
            lda         #'~'
            sta         ename,X
            inx
            stx         elen
            jsr         key_hash
            ldx         elen
            ldy         #3
:
            lda         cr,Y
            pha
            lsr
            lsr
            lsr
            lsr
            jsr         hex_put
            pla
            jsr         hex_put
            dey
            bpl         :-
            stx         elen
@ok:
            clc
            rts

; Hex digit .A (its low 4 bits) at ename,X
hex_put:
            jsr         hex
            sta         ename,X
            inx
            rts

; .A = the hex digit of its low 4 bits
hex:
            and         #$0F
            cmp         #10
            bcc         :+
            adc         #'A' - '9' - 2                      ; (C = 1)
:
            adc         #'0'
            rts

; Must the key's byte .A, at (s),Y of t1, be escaped?  OUT: C = 1 yes.  Keeps .A, .X, .Y
must_escape:
            cmp         #' '
            bcc         @yes
            cmp         #$7F
            beq         @yes
            cmp         #'/'
            beq         @yes
            cmp         #'='
            beq         @yes
            cmp         #':'
            beq         @yes
            cmp         #','
            beq         @yes
            cmp         #'%'
            beq         @yes
            cmp         esc_too
            beq         @yes
            cmp         #'*'
            beq         @star
            cmp         #'.'
            beq         @dot
            clc
            rts

@star:                                                      ; At its end
            iny
            cpy         t1
            beq         @yesy
@noy:
            dey
            clc
            rts

@yesy:
            dey
@yes:
            sec
            rts

@dot:                                                       ; Alone, or beside another
            pha
            lda         t1
            cmp         #1
            beq         @yesp
            tya
            beq         :+
            dey
            lda         (s),Y
            iny
            cmp         #'.'
            beq         @yesp
:
            iny
            cpy         t1
            beq         :+
            lda         (s),Y
            cmp         #'.'
            beq         :++
:
            pla
            bra         @noy
:
            pla
            bra         @yesy

@yesp:
            pla
            bra         @yes

; cr = the hash of rec's key a short name has: its CRC-32, as it's stored.  Modifies .A, .X, .Y, vp, t1
key_hash:
            FAR2        crc_start
            jsr         key_crc
            ldx         #3
:
            lda         cr,X
            eor         #$FF
            sta         cr,X
            dex
            bpl         :-
            rts

; Rec's key added to cr, as it's stored
key_crc:
            LDR         vp, rec + RC_VALUES
            ldx         tb_kind
            FAR2        val_size
            sta         t1
            ldy         #0
:
            lda         (vp),Y
            FAR2        crc_add
            iny
            cpy         t1
            bne         :-
            rts

; ****************************************************************************
; Stat records

; st = the stat record of what e_kind says, called ename.  OUT: C = 0; or C = 1, .A = the error
mk_stat:
            ldx         #SR_SIZE - 1
:
            stz         st,X
            dex
            bpl         :-
            ldy         elen
            bra         :++
:
            lda         ename,Y
            sta         st + SR_NAME,Y
:
            dey
            bpl         :--
            lda         #'h'
            sta         st + SR_DEV
            lda         #<$124                              ; (r--r--r--)
            sta         st + SR_MODE
            lda         #>$124
            sta         st + SR_MODE + 1
            ldx         e_kind
            cpx         #Q_ROWS
            bne         :+
            jsr         rows_open
            beq         @if
            ldx         e_kind
:
            lda         kind_mode,X                         ; What can be written: some always, some if its database can
            beq         @mode
            dec
            beq         @write
@if:
            ldy         db
            lda         db_ro,Y
            bne         @mode
@write:
            lda         #<$1B6                              ; (rw-rw-rw-)
            sta         st + SR_MODE
@mode:
            ldx         e_kind
            lda         kind_type,X
            sta         st + SR_QTYPE
            beq         :+
            lda         #DM_DIR
            tsb         st + SR_MODE + 1
:
            lda         epoch
            sta         st + SR_QVERS
            cpx         #Q_DB                               ; Its time: its database's file's, or a record's
            bcc         @path
            lda         db
            asl
            asl
            asl
            asl
            tay
            ldx         #0
:
            lda         db_stat,Y
            sta         st + SR_MTIME,X
            iny
            inx
            cpx         #4
            bne         :-
            lda         e_kind
            cmp         #Q_RECORD
            beq         @record
            cmp         #Q_VALUES
            bne         @path
@record:
            lda         rec + RC_VERSION
            sta         st + SR_QVERS
            ldx         #3
:
            lda         rec + RC_TIME,X
            sta         st + SR_MTIME,X
            dex
            bpl         :-
@path:
            jsr         path_hash
            ldx         #3
:
            lda         cr,X
            sta         st + SR_QPATH,X
            dex
            bpl         :-
            lda         st + SR_QTYPE
            bne         @ok
            lda         e_kind                              ; (Many records', and ask's: ready_len's)
            cmp         #Q_ROWS
            beq         @ok
            cmp         #Q_ASK
            beq         @ok
            cmp         #Q_LOG
            beq         @ok
            jsr         keep_win                            ; A file's length: its text made (and win has its start)
            stz         w_at
            stz         w_at + 1
            stz         w_at + 2
            stz         w_at + 3
            jsr         make_text
            bcs         @done
            MOVR        st + SR_LENGTH, w_len
            MOVR        st + SR_LENGTH + 2, w_len + 2
@ok:
            clc
@done:
            rts

; cr = what tells it from all else here: a hash of what it is, its database, its table and its key; so a record has
; one, by whatever name it's reached
path_hash:
            FAR2        crc_start
            lda         e_kind
            FAR2        crc_add
            lda         e_kind
            cmp         #Q_DB
            bcs         :+
            rts
:
            lda         db
            jsr         db_name_at
            jsr         @string
            lda         view                                ; (A transaction's: its number)
            beq         :+
            lda         db
            asl
            tax
            lda         t_num,X
            FAR2        crc_add
            lda         db
            asl
            tax
            lda         t_num + 1,X
            FAR2        crc_add
:
            lda         e_kind
            cmp         #Q_TABLE
            bcc         @done
            cmp         #Q_LOG
            bcs         @done
            lda         #<tb_name
            ldx         #>tb_name
            jsr         @string
            lda         e_kind
            cmp         #Q_TABLE
            beq         @question
            cmp         #Q_ROWS
            beq         @named
            cmp         #Q_KEYS
            beq         @done
            jsr         key_crc
            lda         e_kind
            cmp         #Q_VALUES
            bne         @done
            ldy         #0                                  ; (Values: which)
:
            cpy         q_ncols
            beq         @done
            lda         q_cols,Y
            pha
            FAR2        crc_add
            pla
            bpl         :+
            jsr         way_crc
:
            iny
            bra         :--

@question:                                                  ; (A folder that's a question: the name's own, not one in a
            cmp         q_kind                              ;   database's folder)
            bne         @done
            lda         q_nc
            beq         @done
@named:                                                     ; A question: its name is what it is
            lda         #<path
            ldx         #>path
@string:
            sta         s
            stx         s + 1
            ldy         #0
:
            lda         (s),Y
            pha
            FAR2        crc_add
            iny
            pla
            bne         :-
@done:
            rts

; Into cr: each column on the way of the one that q_cols has as .A.  Keeps .Y
way_crc:
            and         #<~FOLLOW
@column:
            tax
            phx
            lda         fp_col,X
            pha
            FAR2        crc_add
            pla
            plx
            inc                                             ; (NONE: it's past the last)
            beq         @done
            txa
            clc
            adc         #FP_MAX
            bcs         @done
            cmp         #FP_MAX * (LINKS_MAX + 1)
            bcc         @column
@done:
            rts

; ****************************************************************************
; Names

; The request's name, after its spec if it has one: path.  OUT: C = 0; or C = 1, .A = E_NAMETOOLONG
path_take:
            ldx         #0
:
            lda         TASK_INBOX + RQ_SPEC,X
            beq         :+
            sta         path,X
            inx
            cpx         #8
            bne         :-
:
            ldy         #0
            txa
            beq         @name
            lda         #'/'
            sta         path,X
            inx
@name:
            lda         TASK_PATH,Y
            sta         path,X
            beq         @done
            iny
            inx
            cpx         #PATH_SIZE
            bcc         @name
            lda         #E_NAMETOOLONG
            sec
            rts

@done:
            clc
            rts

; The name's next part: word, wlen; path_at where it starts.  OUT: C = 1: there are no more
part:
            ldx         at
:
            lda         path,X
            beq         @none
            cmp         #'/'
            bne         :+
            inx
            bra         :-
:
            stx         path_at
            ldy         #0
:
            lda         path,X
            beq         :+
            cmp         #'/'
            beq         :+
            sta         word,Y
            inx
            iny
            bra         :-
:
            stx         at
            lda         #0
            sta         word,Y
            sty         wlen
            clc
            rts

@none:
            sec
            rts

; Is word the string at .A/.X?  OUT: Z = 1 yes.  Modifies .A, .Y, s
is_word:
            sta         s
            stx         s + 1
            ldy         #0
:
            lda         word,Y
            cmp         (s),Y
            bne         :+
            iny
            cmp         #0
            bne         :-
:
            rts

no_ent:
            lda         #E_NOENT
            sec
            rts

; The name in path taken apart: q_kind and what goes with it; a record's is in rec.  With p_make <> 0 its record needn't be
; there: then q_new <> 0, and rec has its key.  OUT: C = 0; or C = 1, .A =
; E_NOENT (nothing's called that), E_INVAL (a column there isn't, an escape that isn't one), or a disk's
parse:
            stz         view
            stz         q_view
            stz         at
            stz         path_at
            stz         q_kind                              ; (Q_ROOT)
            stz         q_nc
            stz         q_new
            stz         q_deep
            stz         fp_n
            stz         b_n
            stz         b_n + 1
            lda         #NONE
            sta         q_db
            jsr         part
            bcc         :+
            clc
            rts
:
            lda         #<s_ctl
            ldx         #>s_ctl
            jsr         is_word
            bne         @database
            lda         #Q_DBCTL
@last:                                                      ; What it is, if that's all of the name
            sta         q_kind
            jsr         part
            bcc         no_ent
            clc
            rts

@database:
            jsr         db_find
            bcs         no_ent
            lda         i
            sta         q_db
            sta         db
            lda         #Q_DB
            sta         q_kind
            jsr         part
            bcc         :+
            clc
            rts
:
            lda         word
            cmp         #'9' + 1
            bcs         @base
            jsr         t_part                              ; A transaction's number: then what's in its tree
            bcs         @done
            jsr         part
            bcc         @tree
            clc
            rts

@base:
            ldy         #Q_NEW
            lda         #<s_new
            ldx         #>s_new
            jsr         @is
            beq         @last
            ldy         #Q_LOG
            lda         #<s_log
            ldx         #>s_log
            jsr         @is
            beq         @last
@tree:
            ldy         #Q_CTL
            lda         #<s_ctl
            ldx         #>s_ctl
            jsr         @is
            beq         @last
            ldy         #Q_ASK
            lda         #<s_ask
            ldx         #>s_ask
            jsr         @is
            beq         @last
            bra         @table

@is: ; (Is word the string at .A/.X?  Z = 1: yes, .A = what was in .Y)
            phy
            jsr         is_word
            bne         :+
            pla
            ldy         #0
            rts
:
            pla
            lda         #1
            rts

@table:
            jsr         table_load
            bcs         @done
@part:                                                      ; Each part after it
            lda         #Q_TABLE
            sta         q_kind
            jsr         part
            bcc         :+
            clc
@done:
            rts
:
            inc         q_deep
            jsr         columns                             ; A : and columns after it?  (Off it, if so)
            bcs         @done
            jsr         conds                               ; Conditions?
            bcs         @done
            lda         wlen
            bne         @key
            lda         q_kind                              ; (They were)
            cmp         #Q_VALUES
            bne         @part
            inc         q_kind                              ; (Q_ROWS)
            jmp         @end

@key:
            lda         q_kind
            cmp         #Q_VALUES
            beq         :+
            inc         q_kind                              ; (Q_RECORD)
:
            jsr         unescape
            bcs         @done
            FAR2        table_tree
            jsr         key_read
            bcs         @short
            FAR2        t_find
            bcs         @done
            lda         eq
            beq         @short
            FAR2        rec_load
            bcs         @done
            bra         @found

@short:
            jsr         short_find
            bcc         @found
            cmp         #E_NOENT
            bne         @error
            ldx         p_make
            beq         @error
            jsr         key_read                            ; None's there: one's to be made
            bcs         @error
            jsr         rec_new
            inc         q_new
            bra         @end

@found:
            FAR2        a_right                             ; It's in the question's folder?
            bcc         @end
            tax
            bne         @error
            lda         p_make                              ; (It's there, but not here: not to be made over)
            beq         @none
            lda         #E_EXIST
@error:
            sec
            rts

@none:
            jmp         no_ent

@end:
            jsr         part                                ; (Nothing's in a file)
            bcc         @none
            clc
            rts
.assert     O_SIZE = 8 .and olds = win + PAGE_SIZE .and w_n + 2 = w_fid + O_SIZE .and Q_KEYS = Q_ROWS + 1, error, "have_text"
.assert     Q_RECORD = Q_TABLE + 1 .and Q_ROWS = Q_VALUES + 1, error, "parse: the kinds' order"

; Word is the number of database db's transaction?  OUT: C = 0: view, q_view; or C = 1, .A = E_NOENT
t_part:
            lda         word
            cmp         #'0'
            beq         @no
            stz         t1                                  ; (Four digits, two to a byte, as t_num's)
            stz         t2
            ldy         #0
@digit:
            lda         word,Y
            beq         @end
            sec
            sbc         #'0'
            cmp         #10
            bcs         @no
            cpy         #4
            bcs         @no
            ldx         #4
:
            asl         t1
            rol         t2
            dex
            bne         :-
            ora         t1
            sta         t1
            iny
            bra         @digit

@end:
            lda         db
            asl
            tax
            lda         t1
            cmp         t_num,X
            bne         @no
            lda         t2
            cmp         t_num + 1,X
            bne         @no
            inc         view
            inc         q_view
            clc
            rts

@no:
            jmp         no_ent

; Word's conditions, if it has an =: added to c_* and q_nc, and wlen = 0.  None: as it was.  OUT: C = 0; or C = 1, .A =
; E_INVAL (a column there isn't, a value that isn't one), or E_TOOBIG (too many, or too long)
conds:
            ldy         #0
:
            lda         word,Y
            beq         @none
            cmp         #'='
            beq         :+
            iny
            bra         :-

@none:
            clc
            rts
:
            stz         i
@one:                                                       ; The one that starts at i
            lda         q_nc
            cmp         #CONDS_MAX
            bcs         @big
            jsr         col_path
            bcs         @done
            lda         word,X
            cmp         #'='
            bne         @bad
            inx
            stx         b_at
            stz         b_dots
@char:                                                      ; Its value: to a , or the end.  Its first ..
            lda         word,X
            beq         @value
            cmp         #','
            beq         @value
            cmp         #'='
            beq         @bad
            cmp         #'.'
            bne         :+
            cmp         word + 1,X
            bne         :+
            lda         b_dots
            bne         :+
            stx         b_dots
:
            inx
            bra         @char

@big:
            lda         #E_TOOBIG
            sec
@done:
            rts

@bad:
            lda         #E_INVAL
            sec
            rts

@value:
            stx         b_end
            ldy         col
            lda         tb_lk,Y                             ; (A link's: one key, or nothing)
            beq         :+
            lda         b_dots
            bne         @bad
            cpx         b_at
            beq         :+
            lda         word - 1,X
            cmp         #'*'
            beq         @bad
:
            ldy         q_nc
            lda         q_col
            sta         c_col,Y
            lda         #0
            sta         c_flags,Y
            ldx         b_dots
            beq         @single
            stx         j                                   ; A..B: from A ...
            jsr         c_low
            bcs         @done
            ldx         b_dots                              ;   to B
            inx
            inx
            stx         b_at
            ldx         b_end
            stx         j
            jsr         c_high
            bcs         @done
            bra         @next

@single:
            ldx         b_end
            stx         j
            cpx         b_at
            beq         @next                               ; (Nothing: any value)
            lda         word - 1,X
            cmp         #'*'
            bne         @equal
            ldx         col                                 ; START*: a text's
            lda         tb_kind,X
            cmp         #KIND_NUMBER
            beq         @bad
            dec         j
            jsr         c_low
            bcs         @done
            ldy         q_nc
            lda         c_flags,Y
            beq         @next                               ; (* alone: any)
            ora         #C_START
            sta         c_flags,Y
            bra         @next

@equal:
            jsr         c_low                               ; One value: the least and the greatest
            bcc         :+
            rts
:
            ldy         q_nc
            lda         c_llo,Y
            sta         c_hlo,Y
            lda         c_lhi,Y
            sta         c_hhi,Y
            lda         #C_LOW | C_HIGH
            sta         c_flags,Y
@next:
            inc         q_nc
            ldx         b_end
            lda         word,X
            beq         :+
            inx
            stx         i
            jmp         @one
:
            stz         wlen
            clc
            rts

; Condition q_nc's greatest value, or its least: the text in word from b_at to j (none: it has none).  OUT: C = 0; or
; C = 1, .A = the error
c_high:
            jsr         c_place
            sta         c_hhi,Y
            txa
            sta         c_hlo,Y
            lda         #C_HIGH
            bra         c_value

c_low:
            jsr         c_place
            sta         c_lhi,Y
            txa
            sta         c_llo,Y
            lda         #C_LOW
c_value:
            sta         t2
            ldx         b_at
            cpx         j
            beq         @none
            ldy         q_nc
            ora         c_flags,Y
            sta         c_flags,Y
            jsr         c_place                             ; d = its place
            stx         d
            sta         d + 1
            ldx         b_at                                ; Its text, its escapes put back: nbuf
            ldy         #0
@byte:
            cpx         j
            beq         @end
            lda         word,X
            inx
            cmp         #'%'
            bne         @put
            jsr         hexbyte
            bcs         @bad
@put:
            sta         nbuf,Y
            iny
            bra         @byte

@none:
            clc
            rts

@bad:
            lda         #E_INVAL
            sec
            rts

@big:
            lda         #E_TOOBIG
            sec
            rts

@end:
            lda         b_n + 1                             ; (There's always room for the longest: a text's 128, a
            cmp         #>(BOUNDS - $80)                    ;   number's 127)
            bcc         @room
            bne         @big
            lda         b_n
            cmp         #<(BOUNDS - $80) + 1
            bcs         @big
@room:
            ldx         col
            lda         tb_lk,X
            beq         :+
            jsr         c_link
            bcc         @add
            rts
:
            lda         tb_kind,X
            cmp         #KIND_NUMBER
            beq         @number
            tya                                             ; Text: its length, and its bytes
            sta         (d)
:
            lda         nbuf - 1,Y
            sta         (d),Y
            dey
            bne         :-
            lda         (d)
            inc
@add:
            clc
            adc         b_n
            sta         b_n
            bcc         @none
            inc         b_n + 1
            clc
            rts

@number:
            sty         r1
            stz         r1 + 1
            LDR         r0, nbuf
            MOVR        r2, d
            LDR         r3, 127
            stz         r4
            stz         r4 + 1
            ldy         #NPARSE_WHOLE
            NUMCALL     NUM_PARSE
            bcc         @add
            cmp         #NE_NOTNUM
            beq         :+
            lda         #E_TOOBIG
            sec
            rts
:
            lda         #E_INVAL
            rts                                             ; (C = 1)

; A link's key, .Y bytes at nbuf, for column col: at d, the row ID of its record, or (there's no such record) one that nothing has.
; OUT: C = 0, .A = its bytes; or C = 1, .A = the error
c_link:
            ldx         col
            sty         r1
            stz         r1 + 1
            LDR         r0, nbuf
            jsr         link_key
            bcs         @done
            lda         eq
            bne         :+
            stz         lv
            lda         #1
            sta         lv_n
:
            ldy         lv_n
:
            dey
            lda         lv,Y
            sta         (d),Y
            tya
            bne         :-
            lda         lv_n
            clc
@done:
            rts

; .X/.A = the place the next value goes, .Y = q_nc
c_place:
            clc
            lda         b_n
            adc         #<bounds
            tax
            lda         b_n + 1
            adc         #>bounds
            ldy         q_nc
            rts

; i = the database called word.  OUT: C = 0; or C = 1: none is
db_find:
            stz         i
@db:
            ldx         i
            lda         db_used,X
            beq         @next
            txa
            jsr         db_name_at
            jsr         is_word
            beq         @yes
@next:
            inc         i
            lda         i
            cmp         #DBS
            bne         @db
            sec
            rts

@yes:
            clc
            rts

; Word's columns, after a : in it: q_ncols, q_cols, q_kind = Q_VALUES, and the : and what follows taken off.  None: as
; it was.  OUT: C = 0; or C = 1, .A = E_INVAL
columns:
            ldy         #0
:
            lda         word,Y
            beq         @none
            cmp         #':'
            beq         :+
            iny
            bra         :-
:
            lda         #0                                  ; (The key's end)
            sta         word,Y
            sty         wlen
            lda         #Q_VALUES
            sta         q_kind
            stz         q_ncols
            iny
            lda         word,Y
            bne         @column
            ldx         #0                                  ; (Nothing after it: all of them, but the row ID)
            ldy         #0
:
            cpx         tb_id
            beq         :+
            txa
            sta         q_cols,Y
            iny
:
            inx
            cpx         tb_n
            bne         :--
            sty         q_ncols
@none:
            clc
            rts

@column:
            sty         i                                   ; The one that starts here: which is it?
            jsr         col_path
            bcs         @done
            lda         word,X
            cmp         #'='
            beq         @bad
            ldy         q_ncols
            cpy         #COLS_MAX
            bcs         @bad
            lda         q_col
            sta         q_cols,Y
            inc         q_ncols
            lda         word,X
            beq         @none
            txa
            tay
            iny
            bra         @column

@bad:
            lda         #E_INVAL
            sec
@done:
            rts

; q_col = the column whose name starts at word + i, or that links lead to by it (LINK.COLUMN, to four of them), to its end, a , or an = (word + .X); col = it, or
; FP_COL.  OUT: C = 0; or C = 1, .A = E_INVAL: there's none; or a disk's error
col_path:
            jsr         col_find
            bcs         :++
            lda         word,X
            cmp         #'.'
            clc
            bne         :+
            FAR2        fp_make
            bcs         :++
            ldy         #FP_COL
            sty         col
            sta         q_col
            rts
:
            lda         col
            sta         q_col
:
            rts

; col = the column whose name starts at word + i, to its end, a ., a , or an = (word + .X).  OUT: C = 1, .A = E_INVAL: none
col_find:
            stz         col
@try:
            ldx         col
            cpx         tb_n
            beq         @bad
            jsr         col_name
            sta         s
            stx         s + 1
            ldx         i
            ldy         #0
:
            lda         (s),Y
            beq         @end
            cmp         word,X
            bne         @not
            inx
            iny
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
@not:
            inc         col
            bra         @try

@is:
            clc
            rts

@bad:
            lda         #E_INVAL
            sec
            rts

; Word's escapes (% and two hex digits) put back, where it is.  OUT: C = 0; or C = 1, .A = E_INVAL
unescape:
            ldx         #0
            ldy         #0
@byte:
            lda         word,X
            beq         @end
            inx
            cmp         #'%'
            bne         @put
            jsr         hexbyte
            bcs         @bad
@put:
            sta         word,Y
            iny
            bra         @byte

@end:
            sta         word,Y
            sty         wlen
            clc
            rts

@bad:
            lda         #E_INVAL
            sec
            rts

; .A = the byte the two hex digits at word,X say.  OUT: C = 1: they aren't, or it's 0.  Modifies .X (past them), t1
hexbyte:
            jsr         @digit
            bcs         @no
            asl
            asl
            asl
            asl
            sta         t1
            jsr         @digit
            bcs         @no
            ora         t1
            beq         @no
            clc
            rts

@no:
            sec
            rts

@digit:
            lda         word,X
            inx
; .A = what the hex digit .A says; C = 1: it isn't one.  Keeps .X, .Y
hexval:
            sec
            sbc         #'0'
            cmp         #10
            bcc         :+
            sbc         #'A' - '0'
            and         #$DF                                ; (a-f too)
            cmp         #6
            bcs         :+
            adc         #10                                 ; (C = 0)
:
            rts

; Rec = the record of the table that a folder shows by the short name word (key_name's: its key's start, ~ and its key's
; hash).  A text key's start says where to look, and how far; a number's doesn't: they're all looked at.  OUT: C = 0; or
; C = 1, .A = E_NOENT, or a disk's
short_find:
            sec
            lda         wlen
            sbc         #9
            bcc         @no
            tay
            sta         i                                   ; (Its start's length)
            lda         word,Y
            cmp         #'~'
            bne         @no
            iny
            ldx         #3                                  ; The hash
@hash:
            jsr         @digit
            bcs         @no
            asl
            asl
            asl
            asl
            sta         t1
            jsr         @digit
            bcs         @no
            ora         t1
            sta         want,X
            dex
            bpl         @hash
            bra         @hashed

@no:
            jmp         no_ent

@hashed:
            lda         tb_kind
            bne         @first
            ldy         i
            beq         @first
            sty         skey
:
            lda         word - 1,Y
            sta         skey,Y
            dey
            bne         :-
            FAR2        t_find
            bra         @look

@first:
            stz         skey
            FAR2        t_first
@look:
            bcs         @error
            FAR2        rec_load
            bcs         @error
            ldy         skey                                ; Past those that start so?
            beq         @is
:
            lda         rec + RC_VALUES,Y
            cmp         skey,Y
            bne         @none
            dey
            bne         :-
@is:
            jsr         key_hash
            ldx         #3
:
            lda         cr,X
            cmp         want,X
            bne         @next
            dex
            bpl         :-
            clc
            rts

@next:
            FAR2        t_next
            bra         @look

@error:                                                     ; (.A = 0: there are no more)
            cmp         #0
            beq         @none
            sec
            rts

@none:
            jmp         no_ent

@digit:                                                     ; .A = the hex digit at word,Y; C = 1: it isn't one
            lda         word,Y
            iny
            sec
            sbc         #'0'
            cmp         #10
            bcc         :+
            sbc         #'A' - '0'
            cmp         #6
            bcs         :+
            adc         #10
:
            rts

; Rec = a record with a key and nothing more: skey's
rec_new:
            ldx         #RC_VALUES - 1
:
            stz         rec,X
            dex
            bpl         :-
            ldx         #COLS_MAX - 1
:
            stz         rc_off,X
            dex
            bpl         :-
            LDR         vp, skey
            ldx         tb_kind
            FAR2        val_size
            tay
            clc
            adc         #RC_VALUES
            sta         rec
:
            lda         skey - 1,Y
            sta         rec + RC_VALUES - 1,Y
            dey
            bne         :-
            lda         #RC_VALUES
            sta         rc_off
            rts

; Skey = the key word says, of the table's kind.  OUT: C = 1: no key is that, .A = why (E_INVAL, E_TOOBIG)
key_read:
            lda         tb_kind
            cmp         #KIND_NUMBER
            beq         @number
            ldy         wlen
            beq         @no
            cpy         #KEY_MAX + 1
            bcs         @big
            sty         skey
:
            lda         word - 1,Y
            sta         skey,Y
            dey
            bne         :-
            clc
            rts

@number:
            LDR         r0, word
            lda         wlen
            sta         r1
            stz         r1 + 1
            LDR         r2, skey
            LDR         r3, KEY_MAX
            stz         r4
            stz         r4 + 1
            ldy         #NPARSE_WHOLE
            NUMCALL     NUM_PARSE
            bcc         @done
            cmp         #NE_NOTNUM
            bne         @big
@no:
            lda         #E_INVAL
            sec
@done:
            rts

@big:
            lda         #E_TOOBIG
            sec
            rts

; ****************************************************************************
; Tables

; The search's tree: the design's
design_tree:
            stz         tree
            lda         #1
            sta         trec
            sta         parts
            stz         kinds                               ; (KIND_TEXT)
            LDR         rk, design_kinds
            lda         #DESIGN_N
            sta         rkn
            rts

; The table called word, of database db: its design in tb_*.  OUT: C = 0; or C = 1, .A = E_NOENT, or a disk's
table_load:
            jsr         tb_whose                            ; It's there already?
            cmp         tb_db
            bne         @load
            lda         tb_epoch
            cmp         epoch
            bne         @load
            lda         #<tb_name
            ldx         #>tb_name
            jsr         is_word
            bne         @load
            clc
            rts

@none:
            lda         #E_NOENT
            sec
@done:
            rts

@load:
            lda         #NONE
            sta         tb_db
            sta         tb_id
            lda         wlen
            beq         @none
            cmp         #NAME_MAX + 1
            bcs         @none
            jsr         design_tree
            ldy         wlen                                ; Its first column's record: "NAME/00"
            lda         #'/'                                ;   (the first after "NAME/")
            sta         skey + 1,Y
            lda         #0
            sta         tb_name,Y
            iny
            sty         skey
            dey
:
            lda         word - 1,Y
            sta         skey,Y
            sta         tb_name - 1,Y
            dey
            bne         :-
            stz         tb_n
            FAR2        t_find
            bcs         @done
@column:
            FAR2        rec_load
            bcc         :+
            tax
            bne         @done
@after:
            jmp         @end                                ; (The design's last)

@bad:
            lda         #E_IO
            sec
            rts
:
            ldy         skey                                ; Another table's?
:
            lda         rec + RC_VALUES,Y
            cmp         skey,Y
            bne         @after
            dey
            bne         :-
            ldx         tb_n
            cpx         #COLS_MAX
            bcs         @bad
            ldy         rc_off + 1                          ; Its name ...
            beq         @bad
            ldx         tb_n
            jsr         col_name
            sta         d
            stx         d + 1
            ldx         rc_off + 1
            lda         rec,X
            cmp         #NAME_MAX + 1
            bcs         @bad
            tay
            sta         t1
            lda         #0
            sta         (d),Y
            ldy         #0
:
            cpy         t1
            beq         :+
            inx
            lda         rec,X
            sta         (d),Y
            iny
            bra         :-
:
            lda         (d)                                 ; (Is it the row IDs'?)
            cmp         #ID_NAME
            bne         :+
            lda         tb_n
            sta         tb_id
:
            ldy         tb_n                                ;   its kind ...
            ldx         rc_off + 2
            beq         @bad
            lda         rec,X
            cmp         #KIND_NUMBER + 1
            bcs         @bad
            sta         tb_kind,Y
            sta         tb_dkind,Y
            lda         #0                                  ; its tree ...
            ldx         rc_off + 3
            beq         :+
            lda         rec,X
            cmp         #TREES
            bcs         @bad
:
            sta         tb_tree,Y
            jsr         design_link                         ; and what it's a link to
            bcs         @bad
            inc         tb_n
            FAR2        t_next
            jmp         @column

@end:
            lda         tb_n
            bne         :+
            jmp         @none
:
            lda         tb_tree                             ; (A table has a tree)
            bne         :+
            jmp         @bad
:
            FAR2        links_known
            bcs         :+
            jsr         tb_whose
            sta         tb_db
            lda         epoch
            sta         tb_epoch
            clc
:
            rts

; What table_load's column .Y is a link to, if it's one.  OUT: C = 1: it isn't right.  Modifies .A, .X, .Y, d, t1
design_link:
            lda         #0
            sta         tb_lk,Y
            ldx         rc_off + 4
            beq         @ok
            lda         rec,X
            cmp         #NAME_MAX + 2
            bcs         @done
            sta         t1
            cmp         #2
            bcc         @bad
            lda         #KIND_NUMBER
            sta         tb_kind,Y
            lda         rec + 1,X
            sec
            sbc         #'+'
            beq         :+
            lda         #LK_KEEPS ^ LK_CASCADES
:
            eor         #LK_CASCADES
            sta         tb_lk,Y
            phx
            tya
            tax
            jsr         to_at
            sta         d
            stx         d + 1
            plx
            ldy         #0
:
            dec         t1
            beq         :+
            lda         rec + 2,X
            sta         (d),Y
            inx
            iny
            bra         :-
:
            lda         #0
            sta         (d),Y
@ok:
            clc
@done:
            rts

@bad:
            sec
            rts

; .A = what tb_db is for database db's: with bit 7, as the change going on has it.  Modifies nothing else
tb_whose:
            lda         view
            lsr
            ror
            ora         db
            rts

; The table after the one called tname ("" before the first): tname, its design in tb_*.  OUT: C = 0; or C = 1: .A = 0,
; there are no more; <> 0, the error
table_after:
            jsr         design_tree
            lda         tname
            beq         @first
            ldy         #0                                  ; The first past "NAME/99": NAME0, as 0 is after /
:
            lda         tname,Y
            beq         :+
            sta         skey + 1,Y
            iny
            bra         :-
:
            lda         #'/' + 1
            sta         skey + 1,Y
            iny
            sty         skey
            FAR2        t_find
            bra         :+

@first:
            FAR2        t_first
:
            bcs         @done
            FAR2        rec_load
            bcs         @done
            ldy         #0                                  ; Its name: its key's, to the /
:
            lda         rec + RC_VALUES + 1,Y
            cmp         #'/'
            beq         :+
            sta         word,Y
            sta         tname,Y
            iny
            cpy         #NAME_MAX + 1
            bcc         :-
            lda         #E_IO
            sec
            rts
:
            lda         #0
            sta         word,Y
            sta         tname,Y
            sty         wlen
            jmp         table_load

@done:
            rts

; ****************************************************************************
; Writes: /ctl, a line a command; ask's question; a draft's (change.s)

r_write:
            jsr         fid_good
            bcs         @done
            lda         f_ask,X                             ; (What was asked last needn't be there any more)
            bne         :+
            jsr         f_ready
            bcs         @done
            lda         q_kind
            cmp         #Q_DBCTL
            beq         :+
            jmp         d_write
:
            lda         TASK_INBOX + RQ_COUNT + 1
            beq         :+
            lda         #E_TOOBIG
            sec
            rts
:
            LDR         r0, cbuf
            MOVR        r1, TASK_INBOX + RQ_BUF
            lda         TASK_INBOX + RQ_COUNT
            sta         c_n
            sta         r2
            stz         r2 + 1
            jsr         CLIENT_READ
            ldx         c_n
            stz         cbuf,X
            ldx         fid
            lda         f_ask,X
            bne         ask
            LDR         lp, cbuf
@line:
            lda         (lp)
            beq         @end
            jsr         command
            bcs         @done
            bra         @line

@end:
            lda         c_n
            sta         TASK_INBOX + RQ_DONE
            clc
@done:
            rts

; A question for ask: the fid's name is it, after its database's; so it's answered as an open of that name would be, at
; each read.  One that's wrong is this write's error, and there's nothing to read
ask:
            jsr         f_name                              ; d, .Y: after its database's name and the /
            ldx         #0
@up:                                                        ; (A link, as it was read: ../ is the database's folder, however many)
            lda         cbuf,X
            cmp         #'.'
            bne         @byte
            cmp         cbuf + 1,X
            bne         @byte
            lda         cbuf + 2,X
            cmp         #'/'
            bne         @byte
            inx
            inx
            inx
            bne         @up
@byte:
            lda         cbuf,X
            beq         @end
            cmp         #CR
            beq         @end
            cmp         #LF
            beq         @end
            cpy         #PATH_MAX
            bcs         @long
            sta         (d),Y
            iny
            inx
            bra         @byte

@long:
            lda         #E_NAMETOOLONG
            bra         @bad

@end:
            lda         #0
            sta         (d),Y
:                                                           ; (Nothing after the line's end but its end)
            cpx         c_n
            bcs         :+
            lda         cbuf,X
            inx
            cmp         #CR
            beq         :-
            cmp         #LF
            beq         :-
            lda         #E_INVAL
            bra         @bad
:
            lda         #NONE
            sta         cur_fid
            jsr         text_none
            ldx         fid
            stz         f_has,X
            jsr         f_pos_at
            ldx         #0
            clc
            php
:
            lda         #0
            sta         f_pos,Y
            sta         f_base,Y
            plp
            lda         TASK_INBOX + RQ_OFFSET,X
            adc         ask_n,X
            sta         f_end,Y
            php
            iny
            inx
            cpx         #4
            bne         :-
            plp
            ldx         fid
            lda         #1
            sta         f_fresh,X
            jsr         f_ready
            bcs         @bad
            lda         q_kind                              ; (A table's, or something in one)
            cmp         #Q_LOG
            bcs         :+
            cmp         #Q_TABLE
            bcs         :++
:
            lda         #E_NOENT
            bra         @bad
:
            lda         c_n
            sta         TASK_INBOX + RQ_DONE
            clc
            rts

@bad:
            pha
            jsr         f_name                              ; No question
            ldx         #0
:
            lda         s_ask,X
            sta         (d),Y
            beq         :+
            iny
            inx
            bra         :-
:
            lda         #NONE
            sta         cur_fid
            jsr         text_none
            pla
            sec
            rts

; d = the fid's name, .Y = where in it its database's ends (or its transaction's number): after its /
f_name:
            lda         #<f_path
            ldy         #>f_path
            jsr         f_at
            ldy         #0
:
            lda         (d),Y                               ; (One before it isn't it)
            cmp         #'/'
            bne         :+
            iny
            bra         :-
:
@name:
            iny
            lda         (d),Y
            cmp         #'/'
            bne         @name
            iny
            lda         (d),Y
            cmp         #'9' + 1
            bcs         :+
            cmp         #'0'
            bcs         @name
:
            rts

; The line at lp done, and lp past it
command:
            jsr         cword                               ; (An empty line: nothing)
            bcs         @ok
            lda         #<s_open
            ldx         #>s_open
            jsr         is_word
            beq         c_open
            lda         #<s_make
            ldx         #>s_make
            jsr         is_word
            beq         c_make
            lda         #<s_close
            ldx         #>s_close
            jsr         is_word
            bne         c_bad
            jsr         cword
            bcs         c_bad
            jsr         db_find
            bcs         @noent
            jsr         cword                               ; (Nothing after it)
            bcc         c_bad
            jmp         db_close

@noent:
            jmp         no_ent

@ok:
            clc
            rts

c_bad:
            lda         #E_INVAL
            sec
            rts

; make NAME FILE: a new one, with nothing in it, opened
c_make:
            lda         #1
            bra         :+

; open NAME FILE
c_open:
            lda         #0
:
            sta         making
            jsr         cword
            bcs         c_bad
            jsr         db_find
            lda         #E_EXIST
            bcs         :+
            sec
            rts
:
            ldx         #0                                  ; A free place: db
:
            lda         db_used,X
            beq         :+
            inx
            cpx         #DBS
            bne         :-
            lda         #E_NFILE
            sec
            rts
:
            stx         db
            lda         #DB_NAME_MAX
            jsr         good_name
            bcs         c_bad
            lda         db                                  ; Its name
            jsr         db_name_at
            jsr         @keep
            jsr         cword                               ;   and its file's
            bcs         c_bad
            lda         db
            jsr         db_file_at
            jsr         @keep
            jsr         cword
            bcc         c_bad
            lda         making
            bne         :+
            jmp         db_open
:
            jmp         db_make

@keep:                                                      ; Word at .A/.X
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
            rts

; Word: may a database, or a table, be called it?  As plain_name, and none of the names a folder here has.  OUT: C = 1: no
good_name:
            jsr         plain_name
            bcs         @no
            ldx         #0
@word:
            phx
            lda         s_kept,X
            pha
            lda         s_kept + 1,X
            tax
            pla
            jsr         is_word
            php
            pla
            plx
            and         #$02                                ; (Z)
            bne         @bad
            inx
            inx
            cpx         #N_KEPT * 2
            bcc         @word
            clc
@no:
            rts

@bad:
            sec
            rts

; Is word a letter, then letters, digits, _ and -, .A characters at most?  OUT: C = 1: no.  Modifies .A, .Y
plain_name:
            cmp         wlen
            bcc         @bad
            ldy         #0
            lda         word
            and         #$DF
            cmp         #'A'
            bcc         @bad
            cmp         #'Z' + 1
            bcs         @no
@char:
            iny
            lda         word,Y
            beq         @yes
            cmp         #'_'
            beq         @char
            cmp         #'-'
            beq         @char
            cmp         #'0'
            bcc         @bad
            cmp         #'9' + 1
            bcc         @char
            and         #$DF
            cmp         #'A'
            bcc         @bad
            cmp         #'Z' + 1
            bcc         @char
@no:
            rts                                             ; (C = 1)

@yes:
            clc
            rts

@bad:
            sec
            rts

; The next word of the line at lp (which ends with a new line or a 0): word, wlen, and lp after it.  OUT: C = 1: there are no
; more, and lp is past the line's end (at its 0)
cword:
            lda         (lp)
            beq         @none
            cmp         #' ' + 1
            bcs         @word
            inc         lp
            bne         :+
            inc         lp + 1
:
            cmp         #LF
            bne         cword
@none:
            sec
            rts

@word:
            ldy         #0
:
            lda         (lp),Y
            cmp         #' ' + 1
            bcc         :+
            cpy         #PATH_MAX
            bcs         :+                                  ; (Too long for any: the rest isn't wanted, and is an error)
            sta         word,Y
            iny
            bra         :-
:
            lda         #0
            sta         word,Y
            sty         wlen
            tya
            clc
            adc         lp
            sta         lp
            bcc         :+
            inc         lp + 1
            clc
:
            rts

; ---- Opening and closing

; Something has changed: nothing that was found out before is so any more.  (Forgotten here too, as epoch is a byte, and
; comes round)
changed:
            inc         epoch
            lda         #NONE
            sta         cur_fid
            sta         tb_db
            sta         lt_whose
            jsr         text_none
            rts

; Database db, its name and its file's in place: its file opened.  OUT: C = 0; or C = 1, .A = the error
db_open:
            stz         view
            ldx         db
            stz         db_ro,X
            stz         t_own,X
            stz         db_map,X
            lda         #O_RDWR
            jsr         @open
            bcc         @opened
            cmp         #E_ROFS                             ; It can't be written: for reading, then
            beq         :+
            cmp         #E_PERM
            bne         @failed
:
            ldx         db
            inc         db_ro,X
            lda         #O_READ
            jsr         @open
            bcs         @failed
@opened:
            ldx         db
            sta         db_fd,X
            jsr         db_known
            bcs         @undo
            lda         #NONE                               ; (win is used)
            sta         w_fid
            FAR2        hdr_load
            bcs         @undo
            jsr         db_whole
            bcs         @undo
            ldx         db
            inc         db_used,X
            jsr         changed
            clc
            rts

@undo:
            pha
            ldx         db
            lda         db_fd,X
            jsr         CLOSE
            pla
            sec
@failed:
            rts

@open:
            pha
            jsr         db_file_r0
            pla
            jmp         OPEN

; Its file made, where there's none: two headers, no trees; then db_open's
db_make:
            stz         view
            jsr         db_file_r0
            LDR         r1, st
            jsr         STAT
            lda         #E_EXIST
            bcc         @no
            jsr         db_file_r0
            lda         #O_WRITE
            ldx         #0
            jsr         CREATE
            bcs         @no
            ldx         db
            sta         db_fd,X
            lda         #NONE                               ; (win is used)
            sta         w_fid
            FAR2        db_new
            php
            pha
            ldx         db
            lda         db_fd,X
            jsr         CLOSE
            bcc         :+                                  ; (What the card refused can be said as late as this)
            plx
            plx
            bra         @undo
:
            pla
            plp
            bcs         @undo
            jmp         db_open

@undo:                                                      ; (No room, or no writing there: no file)
            pha
            jsr         db_file_r0
            jsr         REMOVE
            pla
@no:
            sec
            rts

; r0 = database db's file's name
db_file_r0:
            lda         db
            jsr         db_file_at
            sta         r0
            stx         r0 + 1
            rts

; What its file is: db_stat.  OUT: C = 0; or C = 1: .A = E_BUSY, it's open already by another name
db_known:
            ldx         db
            lda         db_fd,X
            pha
            LDR         r0, st
            pla
            jsr         FSTAT
            bcs         @done
            ldx         db
            lda         st + SR_MODE + 1
            and         #DM_COMPRESS
            sta         db_z,X
            lda         db
            asl
            asl
            asl
            asl
            tay
            ldx         #0
:
            lda         st + SR_MTIME,X                     ; (Its time, device and instance: beside each other)
            sta         db_stat,Y
            iny
            inx
            cpx         #6
            bne         :-
            ldx         #0
:
            lda         st + SR_QPATH,X
            sta         db_stat,Y
            iny
            inx
            cpx         #4
            bne         :-
            ldx         #0
@other:
            lda         db_used,X
            beq         @next
            stx         i
            txa
            asl
            asl
            asl
            asl
            tay
            ldx         #0
:
            lda         st + SR_DEV,X
            cmp         db_stat + 4,Y
            bne         @differs
            iny
            inx
            cpx         #2
            bne         :-
            ldx         #0
:
            lda         st + SR_QPATH,X
            cmp         db_stat + 4,Y
            bne         @differs
            iny
            inx
            cpx         #4
            bne         :-
            lda         #E_BUSY
            sec
@done:
            rts

@differs:
            ldx         i
@next:
            inx
            cpx         #DBS
            bne         @other
            clc
            rts
.assert     SR_DEV = SR_MTIME + 4 .and SR_INST = SR_DEV + 1, error, "db_known: a stat record's time, device and instance"

; Has its file (st: its stat) all the pages its header says?  OUT: C = 0; or C = 1, .A = E_IO
db_whole:
            lda         db
            asl
            tax
            lda         st + SR_LENGTH + 3                  ; (Its length / 512, against the pages: 0 is 65536)
            lsr
            lda         st + SR_LENGTH + 2
            ror
            tay
            lda         st + SR_LENGTH + 1
            ror
            sta         t1                                  ; (t1/.Y: the pages it has)
            lda         st + SR_LENGTH + 3
            cmp         #2                                  ; (32 MB and more: enough for any)
            bcs         @ok
            lda         db_pages,X
            ora         db_pages + 1,X
            beq         @short
            lda         t1
            cmp         db_pages,X
            tya
            sbc         db_pages + 1,X
            bcs         @ok
@short:
            lda         #E_IO
            sec
            rts

@ok:
            clc
            rts

; Database i closed, if none of its files is open.  OUT: C = 0; or C = 1, .A = E_BUSY
db_close:
            ldx         #FIDS - 1
:
            lda         f_refs,X
            beq         :+
            lda         f_db,X
            cmp         i
            beq         @busy
:
            dex
            bpl         :--
            ldx         i
            stz         db_used,X
            stx         db
            jsr         map_free
            jsr         changed
            FAR2        pg_reset
            ldx         i
            lda         db_fd,X
            jmp         CLOSE

@busy:
            lda         #E_BUSY
            sec
            rts

; ****************************************************************************
.rodata
reqs:       .byte       R_OPEN, R_CREATE, R_READ, R_WRITE, R_CLUNK, R_STAT, R_WSTAT, R_REMOVE, R_FLUSH, R_DUP
N_REQS      = * - reqs
reqvec:     .word       r_open, r_create, r_read, r_write, r_clunk, r_stat, r_wstat, r_remove, r_flush, r_dup
kind_type:  .byte       QT_DIR, 0, QT_DIR, 0, 0, QT_DIR, 0, 0, 0, 0, 0, 0 ; (By Q_*)
kind_mode:  .byte       0, 1, 0, 2, 1, 2, 2, 2, 0, 0, 0, 0  ; (Can it be written?  1 yes, 2 if its database can)
textvec:    .word       no_text, text_dbctl, no_text, text_ctl, no_text, no_text, text_record, text_values, text_rows, text_rows
            .word       no_text, text_new
n_spec:     .word       0, s_x, s_s                         ; Its namespace's mounts of #f: the spec, and where
n_at:       .word       s_sd, s_rom, s_sram
N_NAMES     = (* - n_at) / 2
s_kept:     .word       s_ctl, s_log, s_new, s_ask
N_KEPT      = (* - s_kept) / 2
s_x:        .byte       "x", 0
s_s:        .byte       "s", 0
s_sd:       .byte       "/sd", 0
s_rom:      .byte       "/rom", 0
s_sram:     .byte       "/sram", 0
s_ctl:      .byte       "ctl", 0
s_log:      .byte       "log", 0
s_new:      .byte       "new", 0
s_ask:      .byte       "ask", 0
s_open:     .byte       "open", 0
s_close:    .byte       "close", 0
s_make:     .byte       "make", 0
s_table:    .byte       "table", 0
s_index:    .byte       "index", 0
s_link:     .byte       "link", 0
s_cascade:  .byte       "cascade", 0
s_up:       .byte       "../", 0
s_text:     .byte       "text", 0
s_number:   .byte       "number", 0

.data
design_kinds: .byte     KIND_TEXT, KIND_TEXT, KIND_NUMBER, KIND_NUMBER, KIND_TEXT ; (In RAM: both banks look)
DESIGN_N    = * - design_kinds

.include "numlib.s"
