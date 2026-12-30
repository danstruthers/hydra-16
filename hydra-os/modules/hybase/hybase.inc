; ****************************************************************************
; hybase.inc - what HyBase's two banks share (hybase.s, change.s; pages.s, ask.s, write.s; link.s): its sizes, the file's format
; (docs/design/plans/HYBASE.md, section 9), and the names each gives the other.

DBS             = 4                                         ; Databases open at once
FIDS            = 16                                        ; Files open at once
CACHE_BANKS     = 8                                         ; The cache's RAM banks, unless start hybase N says ...
CACHE_MAX       = 15                                        ;   and the most (a page's place in it is a byte)
DB_NAME_MAX     = 8                                         ; A database's name (a mount's spec holds it)
NAME_MAX        = 15                                        ; A table's or a column's name
COLS_MAX        = 32                                        ; A table's columns
KEY_MAX         = 63                                        ; A key's bytes (a text's without its length)
REC_MAX         = 240                                       ; A record's cell, all of it
ID_NAME         = '#'                                       ; The name of the column that has a table's row IDs (link.s)
LINKS_MAX       = 4                                         ; The links a question's name follows (follow.s), at most
DEPTH_MAX       = 8                                         ; A tree's levels: more is a damaged file
CONDS_MAX       = 16                                        ; A name's conditions ...
BOUNDS          = 512                                       ;   and all their values' bytes
FP_COL          = COLS_MAX                                  ; Tb_*'s column that stands for one followed links lead to ...
FP_MAX          = COLS_MAX + CONDS_MAX                      ; which a question has so many of ...
FOLLOW          = $80                                       ; each in q_cols and c_col as this and its number
LAST_SIZE       = 2 * (KEY_MAX + 1)                         ; An index's cell: a value and a key
IX_TICKS        = 12                                        ; An index is made so long at a time (60 ms)
LOOKS           = 128                                       ; What a request may look at: so many records ...
PAGE_LOOKS      = 16                                        ;   a page read from the file being so many (8 pages)

NONE            = $FF                                       ; (A fid, a database: none)
PATH_SIZE       = PATH_MAX + 1

; ---- What a name is (q_kind, e_kind)
Q_ROOT          = 0                                         ; /
Q_DBCTL         = 1                                         ; /ctl
Q_DB            = 2                                         ; /NAME
Q_CTL           = 3                                         ; /NAME/ctl
Q_ASK           = 4                                         ; /NAME/ask, before its first question
Q_TABLE         = 5                                         ; /NAME/TABLE, and /NAME/TABLE/COLUMN=VALUE
Q_RECORD        = 6                                         ; /NAME/TABLE/KEY
Q_VALUES        = 7                                         ; /NAME/TABLE/KEY:COLUMN,...
Q_ROWS          = 8                                         ; /NAME/TABLE/COLUMN=VALUE:COLUMN,...: many records' values
Q_KEYS          = 9                                         ; (A folder asked for on ask: its keys, a line each)
Q_LOG           = 10                                        ; /NAME/log
Q_NEW           = 11                                        ; /NAME/new

RO_DISK         = 1                                         ; db_ro: its file can't be written ...
RO_LOST         = 2                                         ;   or a header wasn't, for certain: not until it's opened again

; ---- A draft: what's been written to a file open for that, until its close (change.s)
DRAFTS          = 4                                         ; At once
LINE_MAX        = 768                                       ; A line (a table's command with 32 columns has 757 characters)
D_FLAGS         = 0                                         ; What it is (DR_*; 0: free) ...
D_ERR           = 1                                         ;   its first error (DR_BAD) ...
D_VN            = 2                                         ;   its values' bytes so far ...
D_N             = 3                                         ; (2) its last line's, not ended yet ...
D_OFF           = 5                                         ; (COLS_MAX) each column's value: 0 none, V_NONE nothing, or
                                                            ;   its place in D_VALS, from 1 ...
D_VALS          = D_OFF + COLS_MAX                          ; (REC_MAX) the values, as a record has them ...
D_LINE          = D_VALS + REC_MAX                          ; (LINE_MAX + 1) and the line
D_SIZE          = D_LINE + LINE_MAX + 1
DR_ON           = $01                                       ; In use ...
DR_MAKE         = $02                                       ;   made, if there's none ...
DR_WHOLE        = $04                                       ;   what isn't written is nothing ...
DR_BAD          = $08                                       ;   a line was wrong: it changes nothing ...
DR_LINE         = $10                                       ;   there's been a line ...
DR_CTL          = $20                                       ;   a ctl's: its lines are done as they come

; ---- A condition's flags (c_flags): what it has
C_LOW           = 1                                         ; A least value ...
C_HIGH          = 2                                         ;   a greatest ...
C_START         = 4                                         ;   its least is how the text starts

; ---- The file's pages
PAGE_SIZE       = 512
HDR_MAGIC_N     = 8                                         ; What a header begins with (hdr_magic)
PH_FORMAT       = 6                                         ; A header: "HYBASE", its format ...
PH_GEN          = 8                                         ; (4) the generation ...
PH_PAGES        = 12                                        ; (2) the file's pages (0: 65536) ...
PH_ROOTS        = 16                                        ; (128) the trees' roots ...
PH_IDS          = 144                                       ; (4) the last row ID given (0: none; else the format is 2) ...
PH_SUM          = 508                                       ; (4) and its checksum
TREES           = 64
PN_TREE         = 1                                         ; A node (its type first): its tree ...
PN_COUNT        = 2                                         ;   its cells ...
PN_START        = 4                                         ; (2) where they begin ...
PN_LEFT         = 6                                         ; (2) a branch: the page before its first key ...
PN_SLOTS        = 8                                         ; (2 each) and the cells' places
PT_LEAF         = 1
PT_BRANCH       = 2
CELLS_MAX       = (PAGE_SIZE - PN_SLOTS) / 4                ; (A cell is 2 bytes at least, and its place 2)
RC_VERSION      = 1                                         ; A record's cell (its length first): its version (2) ...
RC_TIME         = 3                                         ; (4) its time ...
RC_VALUES       = 7                                         ;   and its columns
V_NONE          = $FF                                       ; A value: nothing
KIND_TEXT       = 0
KIND_NUMBER     = 1
LK_KEEPS        = 1                                         ; A column that's a link (tb_lk; 0: it isn't): what it's to can't be removed ...
LK_CASCADES     = 2                                         ; or its record is too

; ---- What's made a slice at a time (job_kind; change.s, ix_slice)
JOB_INDEX       = 0                                         ; An index; or a table made anew: with
JOB_IDS         = 1                                         ; row IDs (and their index) ...
JOB_LINK        = 2                                         ; a column's keys made row IDs, a link's ...
JOB_KEYS        = 3                                         ; or a link's made keys again

; ---- Zero page.  All of it is below $70: the numbers library uses $70-$7F, and isn't asked to keep them
.globalzp   db, tree, pg, sl, cp, kp, vp, pn, lev, slot, depth, parts, trec, eq, t1, t2, cr, rk, rkn, col, i, s, d, fid, dp, lp, lz

.globalzp   hyx2_to, hyx2_a                                 ; The trampolines between the banks (hyx2.inc)
.global     hyx2_far1, hyx2_far2

; ---- RAM (hybase.s's)
.global     db_fd, db_pages, db_gen, db_roots, db_ro, db_stat, db_z
.global     kinds, skey, rec, rc_off, win
.global     cache_bank, cache_n, looks
.global     tb_n, tb_kind, tb_tree, tb_name, f_log, f_has, f_pos, f_end, f_pos_at, win, w_fid, text_none, left, ename, elen, key_name
.global     log_open, log_close, log_put, log_drop, log_table, log_saved, log_undone, log_read, log_len
.global     view, t_own, t_num, t_bad, t_chg
.global     q_nc, c_col, c_flags, c_llo, c_lhi, c_hlo, c_hhi
.global     a_has, last, last_n
.global     num_bank, num_mod, math_mod

; ---- The first bank's (hybase.s), for change.s
.global     path_take, path_at, parse, no_ent, f_ready, f_at, changed, p_make, q_new, q_kind, q_ncols, q_cols
.global     f_refs, f_db, f_draft, f_path, cur_fid, st, cbuf, c_n, nbuf, word, wlen, tname, tb_name
.global     design_tree, table_after, table_load, unescape, key_read, is_word, col_find, col_name, cword, good_name, plain_name
.global     s_table, s_index, s_text, s_number

; ---- change.s's, for hybase.s
.global     rec_new, ix_slice, job_fit, job_has, job_cancel, r_flush, d_new, d_number, d_fid, d_write, d_close, map_free, no_perm, ro_err, r_remove, r_wstat, t_begin, t_new, t_end, t_busy

; ---- The second bank's routines (pages.s): FAR2's
.global     pg_reset, hdr_load, t_find, t_first, t_next, t_cell, rec_load, val_size, crc_start, crc_add
.global     cu_lo, cu_hi, cu_i, t_err, val_cmp                  ; (... and what ask.s and write.s use of its)
.global     ps_db, ps_dirty, ps_lo, ps_hi, hdr_magic
.global     pg_get, pg_look, pg_slot, pg_link, pg_map, pg_drop, pg_seek, pg_write, pg_child, child_at, cu_page, cell_at, val_past, roots_at, hdr_sum

; ---- ask.s's
.global     a_start, a_next, a_right, table_tree, col_tree, ix_keep, ix_rest

; ---- write.s's
.global     map_clear, chg_start, db_new, db_save, db_undo, no_room, t_pages, t_put, t_del, nrec_make, rec_apply, ix_fill
.global db_map, t_act, nc, nc_n, nrec, n_key, a_old, a_new, chg, db_spages, nrc_off, rb_on, table_tree, key_cell

; ---- link.s's, and what it uses
.global put_link, link_key, link_take, to_at
.global id_key, lt_at, links_known, links_good, linked_to, rm_linked, id_next, id_took, rb_record, lt_whose, lt_n, lt_kind, lt_id, lv, lv_n
.global db_ids, db_sids, tb_id, tb_dkind, tb_lk, tb_to, tb_db, tb_epoch, q_deep, esc_too, vbuf, vsize, d_len, s_up
.global puts, put, put_name, num_at, key_num, int_text, hexval, w_err, v_text, s_link, s_cascade
.global to_at2, dw_find, dw_col, dc_next, cell_col, id_four, id_find, rec_find, walk_save, walk_rest, id4, lt_name, lt_tree, lt_ix, tl_ix

; ---- follow.s's
.global fp_make, follow, fp_n, fp_col
.global job_db, job_kind, job_col, job_tree, job_tb, lj_to
