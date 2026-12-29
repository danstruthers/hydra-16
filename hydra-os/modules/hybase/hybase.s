; ****************************************************************************
; hybase - HyBase, the database driver (docs/design/plans/HYBASE.md): #h, for binding at /db.  A database is a file on
; a disk, and a folder tree here, whose names are questions.  Not started at boot: start hybase [BANKS] (the RAM banks
; its cache has, 1 to 15: 8 unless it says).  A module of two banks: this file is its first (the requests, the names,
; the text), pages.s its second (the file's pages and trees).
;
;   ctl                     open NAME FILE, close NAME; reads as the opens that would make it so
;   NAME/                   a database.  With a spec (mount '#h' /n/x NAME), that one alone
;     ctl                   reads as the commands that would make its tables
;     TABLE/                a table: its records, each once, in the order of their keys
;       KEY                 a record: column=value, a line each, for what isn't nothing
;       KEY:COLUMN,...      values, a tab between them (KEY: alone, all its columns)
; For now it only reads: every change is E_ROFS.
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

PATH_SIZE       = PATH_MAX + 1
NBUF_SIZE       = 640                                       ; A number's text (one of 230 bytes has 554 digits)
SHORT_CUT       = 22                                        ; A long name in a folder: so much of it, ~ and its hash
ENAME_SIZE      = 48

; What a name is (q_kind, e_kind)
Q_ROOT          = 0                                         ; /
Q_DBCTL         = 1                                         ; /ctl
Q_DB            = 2                                         ; /NAME
Q_CTL           = 3                                         ; /NAME/ctl
Q_TABLE         = 4                                         ; /NAME/TABLE
Q_RECORD        = 5                                         ; /NAME/TABLE/KEY
Q_VALUES        = 6                                         ; /NAME/TABLE/KEY:COLUMN,...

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
db_pages:   .res        DBS * 2
db_gen:     .res        DBS * 4
db_name:    .res        DBS * 16
db_file:    .res        DBS * PATH_SIZE                     ; The file, as open said it
db_stat:    .res        DBS * 16                            ; Its time (4), and what it is: device, instance, qid (6)
db_roots:   .res        DBS * TREES * 2
; ---- The open files
f_refs:     .res        FIDS                                ; The fds on it (0: free)
f_db:       .res        FIDS                                ; Its database (NONE: none)
f_has:      .res        FIDS                                ; A folder: <> 0, f_last is the last it gave (the root: 1 +
                                                            ;   the number of the last)
f_pos:      .res        FIDS * 4                            ;   and the offset after it
f_path:     .res        FIDS * PATH_SIZE
f_last:     .res        FIDS * PATH_SIZE
NONE            = $FF
; ---- A name taken apart
path:       .res        PATH_SIZE                           ; The name
path_at:    .res        1                                   ;   and where in it its last part starts
word:       .res        PATH_SIZE                           ; A part of it ...
wlen:       .res        1                                   ;   and its length
q_kind:     .res        1                                   ; What it is ...
q_db:       .res        1                                   ;   its database ...
q_ncols:    .res        1                                   ;   and a : name's columns
q_cols:     .res        COLS_MAX
q_colon:    .res        1                                   ; (parse's: where the : was)
cur_fid:    .res        1                                   ; Whose name it is (NONE: nobody's) ...
cur_epoch:  .res        1                                   ;   when
epoch:      .res        1                                   ; One more at each change
; ---- A table's design
tb_db:      .res        1                                   ; Whose (NONE: none) ...
tb_epoch:   .res        1
tb_name:    .res        16
tb_n:       .res        1                                   ;   its columns ...
tb_kind:    .res        COLS_MAX
tb_tree:    .res        COLS_MAX                            ;   their trees (the first's the table's; 0: none) ...
tb_cols:    .res        COLS_MAX * 16                       ;   and names
; ---- A record, and a key
kinds:      .res        2                                   ; A tree's keys' parts' kinds
skey:       .res        2 * (KEY_MAX + 1) + 4               ; The key looked for
rec:        .res        256                                 ; The record's cell
rc_off:     .res        COLS_MAX                            ;   and its columns' places in it
; ---- Text
win:        .res        PAGE_SIZE                           ; What a text has from w_at on ...
w_fid:      .res        1                                   ;   whose (NONE: nobody's) ...
w_epoch:    .res        1                                   ;   when ...
w_at:       .res        2
w_n:        .res        2                                   ;   so many bytes ...
w_len:      .res        2                                   ;   and all the text's
w_skip:     .res        2                                   ; (While it's made: those before w_at still to come ...
w_err:      .res        1                                   ;   and an error)
nbuf:       .res        NBUF_SIZE                           ; A number's text
nlen:       .res        2
ename:      .res        ENAME_SIZE                          ; A name in a folder
elen:       .res        1
e_kind:     .res        1                                   ; What a stat record, or a text, is of
st:         .res        SR_SIZE                             ; The stat record
tname:      .res        16                                  ; A table's name, on the way through a database's
cu_ok:      .res        1                                   ; <> 0: the cursor is at the folder's last record
left:       .res        2                                   ; A folder read: the room left ...
want:       .res        4                                   ;   and the offset asked for (short_find: the hash)
cbuf:       .res        256                                 ; A ctl's line
c_n:        .res        1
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
            FAR2        pg_reset
            lda         #NONE
            sta         cur_fid
            sta         tb_db
            sta         w_fid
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

r_rofs:
            lda         #E_ROFS
            sec
            rts

; R_DUP: one more fd on the same file
r_dup:
            jsr         f_ready
            bcs         :+
            ldx         fid
            inc         f_refs,X
            stx         TASK_INBOX + RQ_FID
            jsr         q_type
            sta         TASK_INBOX + RQ_PERM
            clc
:
            rts

; R_CLUNK: one fewer
r_clunk:
            jsr         fid_good
            bcs         @done
            dec         f_refs,X
            bne         r_ok
            cpx         cur_fid                             ; The last: another may have its number
            bne         :+
            lda         #NONE
            sta         cur_fid
:
            cpx         w_fid
            bne         r_ok
            lda         #NONE
            sta         w_fid
            bra         r_ok

@done:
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

; R_OPEN
r_open:
            lda         #NONE                               ; (path is about to be another's)
            sta         cur_fid
            jsr         path_take
            bcs         @done
            jsr         parse
            bcs         @done
            lda         TASK_INBOX + RQ_MODE
            and         #O_RW_MASK | O_TRUNC
            beq         @mode
            jsr         q_type
            bne         @isdir
            lda         q_kind
            cmp         #Q_DBCTL
            bne         r_rofs
@mode:
            ldx         #0                                  ; A free one
:
            lda         f_refs,X
            beq         :+
            inx
            cpx         #FIDS
            bne         :-
            lda         #E_NFILE
            sec
@done:
            rts

@isdir:
            lda         #E_ISDIR
            sec
            rts
:
            inc         f_refs,X
            stz         f_has,X
            lda         q_db
            sta         f_db,X
            stx         fid
            stx         cur_fid
            stx         TASK_INBOX + RQ_FID
            lda         epoch
            sta         cur_epoch
            jsr         f_pos_at
            lda         #0
            sta         f_pos,Y
            sta         f_pos + 1,Y
            sta         f_pos + 2,Y
            sta         f_pos + 3,Y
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
            clc
            rts

; .A = what the name is, as a qid type: QT_DIR, or 0 (and Z)
q_type:
            ldx         q_kind
            lda         kind_type,X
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
            ldy         #0
:
            lda         (d),Y
            sta         path,Y
            beq         :+
            iny
            bra         :-
:
            jsr         parse
            bcs         @done
            lda         fid
            sta         cur_fid
            lda         epoch
            sta         cur_epoch
@here:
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
            bcs         @done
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
            jsr         mk_stat
            bcs         @done
            lda         fid                                 ; (The text was counted, and win has its start)
            sta         w_fid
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
            jsr         q_type
            beq         read_text
            jmp         read_dir

@done:
            rts

; ---- A text

; The bytes asked for, from win: made from the offset on if they aren't there
read_text:
            lda         TASK_INBOX + RQ_OFFSET + 2
            ora         TASK_INBOX + RQ_OFFSET + 3
            bne         @none                               ; (Past 64K: no text here is so long)
            lda         w_fid
            cmp         fid
            bne         @make
            lda         w_epoch
            cmp         epoch
            bne         @make
            jsr         @past                               ; The end?
            bcs         @none
            jsr         @inwin                              ; Its first byte in win, and all the rest it may have?
            bcs         @make
            jsr         @enough
            bcs         @send
@make:
            MOVR        w_at, TASK_INBOX + RQ_OFFSET
            jsr         make_text
            bcs         @done
            lda         fid
            sta         w_fid
            jsr         @past
            bcs         @none
            jsr         @inwin
            bcs         @none
@send:                                                      ; r0 = where (its place in win is r2), r2 = how many
            clc
            lda         r2
            adc         #<win
            sta         r0
            lda         r2 + 1
            adc         #>win
            sta         r0 + 1
            sec
            lda         w_n
            sbc         r2
            tax
            lda         w_n + 1
            sbc         r2 + 1
            tay                                             ; (.X/.Y: those from there on)
            cpx         TASK_INBOX + RQ_COUNT
            sbc         TASK_INBOX + RQ_COUNT + 1
            bcc         :+
            ldx         TASK_INBOX + RQ_COUNT
            ldy         TASK_INBOX + RQ_COUNT + 1
:
            stx         r2
            sty         r2 + 1
            stx         TASK_INBOX + RQ_DONE
            sty         TASK_INBOX + RQ_DONE + 1
            MOVR        r1, TASK_INBOX + RQ_BUF
            jsr         CLIENT_WRITE
@none:
            clc
@done:
            rts

@past:                                                      ; C = 1: the offset is at the text's end, or past it
            lda         TASK_INBOX + RQ_OFFSET
            cmp         w_len
            lda         TASK_INBOX + RQ_OFFSET + 1
            sbc         w_len + 1
            rts

@enough:                                                    ; C = 1: win has all that's asked for, from r2 on, or
            sec                                             ;   goes to the text's end
            lda         w_n
            sbc         r2
            tax
            lda         w_n + 1
            sbc         r2 + 1
            cpx         TASK_INBOX + RQ_COUNT
            sbc         TASK_INBOX + RQ_COUNT + 1
            bcs         :+
            clc
            lda         w_at
            adc         w_n
            tax
            lda         w_at + 1
            adc         w_n + 1
            cpx         w_len
            sbc         w_len + 1
:
            rts

@inwin:                                                     ; C = 0: the offset is in win, at r2
            sec
            lda         TASK_INBOX + RQ_OFFSET
            sbc         w_at
            sta         r2
            lda         TASK_INBOX + RQ_OFFSET + 1
            sbc         w_at + 1
            sta         r2 + 1
            bcc         :+
            lda         r2
            cmp         w_n
            lda         r2 + 1
            sbc         w_n + 1
            rts
:
            sec
            rts

; The text of what e_kind says (the name's, or a folder's record's in rec) made: win its bytes from w_at on, w_n of
; them; w_len, all of it.  OUT: C = 0; or C = 1, .A = the error.  Nobody's until the caller says whose (w_fid)
make_text:
            lda         #NONE
            sta         w_fid
            lda         epoch
            sta         w_epoch
            stz         w_n
            stz         w_n + 1
            stz         w_len
            stz         w_len + 1
            stz         w_err
            MOVR        w_skip, w_at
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

; A byte .A of a text.  Keeps .A, .X, .Y
put:
            pha
            inc         w_len
            bne         :+
            inc         w_len + 1
            bne         :+
            lda         #E_TOOBIG                           ; (Past 64K)
            sta         w_err
:
            lda         w_skip
            ora         w_skip + 1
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

@skip:
            lda         w_skip
            bne         :+
            dec         w_skip + 1
:
            dec         w_skip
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
            ldy         tb_kind,X
            cpy         #KIND_NUMBER
            beq         @number
            tax
            ldy         rec,X                               ; (Its length)
@byte:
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
            dey
            bne         @byte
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

; The number at rec + .A as text: nbuf, nlen.  OUT: C = 0; or C = 1, .A = the error.  Modifies .X, .Y, r0-r4
num_text:
            clc
            adc         #<rec
            sta         r0
            lda         #>rec
            adc         #0
            sta         r0 + 1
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
            jsr         put_value
            inc         col
            bra         @column

@end:
            lda         #LF
            jsr         put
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

; A database's ctl: the commands that would make its tables
text_ctl:
            stz         tname                               ; (Before the first)
@table:
            jsr         table_after
            bcs         @end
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
            lda         #' '
            jsr         put
            ldx         col
            jsr         put_col
            lda         #':'
            jsr         put
            ldy         col
            lda         tb_kind,Y
            beq         :+
            lda         #<s_number
            ldx         #>s_number
            bra         :++
:
            lda         #<s_text
            ldx         #>s_text
:
            jsr         puts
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
            bcs         @table
            lda         tb_tree,X
            beq         @next
            lda         #<s_index
            ldx         #>s_index
            jsr         puts
            lda         #' '
            jsr         put
            lda         #<tb_name
            ldx         #>tb_name
            jsr         puts
            lda         #' '
            jsr         put
            ldx         col
            jsr         put_col
            lda         #LF
            jsr         put
@next:
            inc         col
            bra         @index

@end:
            cmp         #1                                  ; (.A = 0: there are no more; C = 1: an error)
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

@end:                                                       ; (.A = 0: no more)
            cmp         #0
            beq         @done
            sec
            rts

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
; Its name: the string at .A/.X
dir_name:
            sta         s
            stx         s + 1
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

; A database: ctl, then its tables
dir_db:
            ldx         fid
            lda         f_has,X
            bne         @table
            inc         f_has,X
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

; A table: its records.  f_last has the last one's key
dir_table:
            jsr         table_tree
            lda         cu_ok
            bne         @next
            ldx         fid
            lda         f_has,X
            bne         @after
            FAR2        t_first
            bra         @found

@after:                                                     ; After the last one given, there or not
            jsr         f_last_at
            ldy         #KEY_MAX
:
            lda         (d),Y
            sta         skey,Y
            dey
            bpl         :-
            FAR2        t_find
            bcs         @done
            lda         eq
            beq         @here
@next:
            FAR2        t_next
@found:
            bcs         @done
@here:
            lda         #1
            sta         cu_ok
            FAR2        rec_load
            bcs         @done
            jsr         f_last_at                           ; Its key: the next read's start
            ldy         #KEY_MAX                            ; (All it may have, whatever its kind)
:
            lda         rec + RC_VALUES,Y
            sta         (d),Y
            dey
            bpl         :-
            ldx         fid
            lda         #1
            sta         f_has,X
            lda         #Q_RECORD
            sta         e_kind
            jmp         key_name

@done:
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
            lda         tb_kind
            cmp         #KIND_NUMBER
            beq         @number
            LDR         s, rec + RC_VALUES + 1
            lda         rec + RC_VALUES
            sta         t1
            bra         @start

@number:
            lda         #RC_VALUES
            jsr         num_text
            LDR         s, nbuf
            bcs         @long                               ; (No text of it, or one of 256 digits and more: its hash
            lda         nlen + 1                            ;   alone)
            bne         @long
            lda         nlen
            bra         :+
@long:
            lda         #0
:
            sta         t1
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
            and         #$0F
            cmp         #10
            bcc         :+
            adc         #'A' - '9' - 2                      ; (C = 1)
:
            adc         #'0'
            sta         ename,X
            inx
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
            cpx         #Q_DBCTL
            bne         :+
            lda         #<$1B6                              ; (rw-rw-rw-)
            sta         st + SR_MODE
:
            lda         kind_type,X
            sta         st + SR_QTYPE
            beq         :+
            lda         #DM_DIR | >$124
            sta         st + SR_MODE + 1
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
            bcc         @path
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
            stz         w_at                                ; A file's length: its text made (and win has its start)
            stz         w_at + 1
            jsr         make_text
            bcs         @done
            MOVR        st + SR_LENGTH, w_len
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
            bcc         @done
            lda         db
            jsr         db_name_at
            jsr         @string
            lda         e_kind
            cmp         #Q_TABLE
            bcc         @done
            beq         @named
            lda         #<tb_name
            ldx         #>tb_name
            jsr         @string
            jsr         key_crc
            lda         e_kind
            cmp         #Q_VALUES
            bne         @done
            ldy         #0                                  ; (Values: which)
:
            cpy         q_ncols
            beq         @done
            lda         q_cols,Y
            FAR2        crc_add
            iny
            bra         :-

@named:                                                     ; (In a folder it's tname, and tb_name is it too)
            lda         #<tb_name
            ldx         #>tb_name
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

; The name in path taken apart: q_kind and what goes with it; a record's is in rec.  OUT: C = 0; or C = 1, .A =
; E_NOENT (nothing's called that), E_INVAL (a column there isn't, an escape that isn't one), or a disk's
parse:
            stz         at
            stz         path_at
            stz         q_kind                              ; (Q_ROOT)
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
            lda         #<s_ctl
            ldx         #>s_ctl
            jsr         is_word
            bne         @table
            lda         #Q_CTL
            bra         @last

@table:
            jsr         table_load
            bcs         @done
            lda         #Q_TABLE
            sta         q_kind
            jsr         part
            bcc         :+
            clc
@done:
            rts
:
            lda         #Q_RECORD
            sta         q_kind
            jsr         columns                             ; A : and columns after it?  (Off it, if so)
            bcs         @done
            lda         wlen                                ; (All the table's, and questions: step 3)
            beq         no_ent
            jsr         unescape
            bcs         @done
            jsr         table_tree
            jsr         key_read
            bcs         @short
            FAR2        t_find
            bcs         @done
            lda         eq
            beq         @short
            FAR2        rec_load
            bcs         @done
            bra         @end

@short:
            jsr         short_find
            bcs         @done
@end:
            jsr         part                                ; (Nothing's in a record)
            bcc         @none
            clc
            rts

@none:
            jmp         no_ent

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
:                                                           ; (Nothing after it: all of them)
            ldx         q_ncols
            txa
            sta         q_cols,X
            inx
            stx         q_ncols
            cpx         tb_n
            bne         :-
@none:
            clc
            rts

@column:
            sty         i                                   ; The one that starts here: which is it?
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
            cmp         #','
            beq         @is
@not:
            inc         col
            bra         @try

@is:
            ldy         q_ncols
            cpy         #COLS_MAX
            bcs         @bad
            lda         col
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
            jsr         @digit
            bcs         @bad
            asl
            asl
            asl
            asl
            sta         t1
            jsr         @digit
            bcs         @bad
            ora         t1
            beq         @bad                                ; (%00)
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

@digit:                                                     ; .A = the digit at word,X; C = 1: it isn't one
            lda         word,X
            inx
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

; Skey = the key word says, of the table's kind.  OUT: C = 1: no key is that
key_read:
            lda         tb_kind
            cmp         #KIND_NUMBER
            beq         @number
            ldy         wlen
            beq         @no
            cpy         #KEY_MAX + 1
            bcs         @no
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
            rts

@no:
            sec
            rts

; ****************************************************************************
; Tables

; The search's tree: the table's (tb_*)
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
            lda         tb_db                               ; It's there already?
            cmp         db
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
            jmp         @end                                ; (The design's last)
:
            ldy         skey                                ; Another table's?
:
            lda         rec + RC_VALUES,Y
            cmp         skey,Y
            bne         @end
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
            ldy         tb_n                                ;   its kind ...
            ldx         rc_off + 2
            beq         @bad
            lda         rec,X
            cmp         #KIND_NUMBER + 1
            bcs         @bad
            sta         tb_kind,Y
            lda         #0                                  ;   and its tree
            ldx         rc_off + 3
            beq         :+
            lda         rec,X
            cmp         #TREES
            bcs         @bad
:
            sta         tb_tree,Y
            inc         tb_n
            FAR2        t_next
            jmp         @column

@bad:
            lda         #E_IO
            sec
            rts

@end:
            lda         tb_n
            bne         :+
            jmp         @none
:
            lda         tb_tree                             ; (A table has a tree)
            beq         @bad
            lda         db
            sta         tb_db
            lda         epoch
            sta         tb_epoch
            clc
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
; /ctl: a line a command

r_write:
            jsr         f_ready
            bcs         @done
            lda         q_kind
            cmp         #Q_DBCTL
            beq         :+
            jmp         r_rofs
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
            stz         at
@line:
            lda         at
            cmp         c_n
            bcs         @end
            jsr         command
            bcs         @done
            bra         @line

@end:
            lda         c_n
            sta         TASK_INBOX + RQ_DONE
            clc
@done:
            rts

; The line at cbuf + at done, and at past it
command:
            jsr         cword                               ; (An empty line: nothing)
            bcs         @ok
            lda         #<s_open
            ldx         #>s_open
            jsr         is_word
            beq         c_open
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

; open NAME FILE
c_open:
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
            jmp         db_open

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

; Word: may a database be called it?  A letter, then letters, digits, _ and -, DB_NAME_MAX at most, and none of the names
; a folder here has.  OUT: C = 1: no
good_name:
            ldy         wlen
            cpy         #DB_NAME_MAX + 1
            bcs         @no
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
            beq         @words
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

@words:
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
            rts

@bad:
            sec
            rts

; The line's next word: word, wlen.  OUT: C = 1: there are no more, and at is past the line's end
cword:
            ldx         at
:
            lda         cbuf,X
            cpx         c_n
            bcs         @none
            inx
            cmp         #LF
            beq         @none
            cmp         #' '
            beq         :-
            cmp         #TAB
            beq         :-
            dex
            ldy         #0
:
            lda         cbuf,X
            cpx         c_n
            bcs         :+
            cmp         #' ' + 1
            bcc         :+
            cpy         #PATH_MAX
            bcs         :+                                  ; (Too long for any: the rest isn't wanted, and is an error)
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
            stx         at
            sec
            rts

; ---- Opening and closing

; Something has changed: nothing that was found out before is so any more.  (Forgotten here too, as epoch is a byte, and
; comes round)
changed:
            inc         epoch
            lda         #NONE
            sta         cur_fid
            sta         tb_db
            sta         w_fid
            rts

; Database db, its name and its file's in place: its file opened.  OUT: C = 0; or C = 1, .A = the error
db_open:
            ldx         db
            stz         db_ro,X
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
            lda         db
            jsr         db_file_at
            sta         r0
            stx         r0 + 1
            pla
            jmp         OPEN

; What its file is: db_stat.  OUT: C = 0; or C = 1: .A = E_BUSY, it's open already by another name
db_known:
            ldx         db
            lda         db_fd,X
            pha
            LDR         r0, st
            pla
            jsr         FSTAT
            bcs         @done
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
reqvec:     .word       r_open, r_rofs, r_read, r_write, r_clunk, r_stat, r_rofs, r_rofs, r_ok, r_dup
kind_type:  .byte       QT_DIR, 0, QT_DIR, 0, QT_DIR, 0, 0  ; (By Q_*)
textvec:    .word       no_text, text_dbctl, no_text, text_ctl, no_text, text_record, text_values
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
s_table:    .byte       "table", 0
s_index:    .byte       "index", 0
s_text:     .byte       "text", 0
s_number:   .byte       "number", 0

.data
design_kinds: .byte     KIND_TEXT, KIND_TEXT, KIND_NUMBER, KIND_NUMBER ; (In RAM: both banks look)
DESIGN_N    = * - design_kinds

.include "numlib.s"
