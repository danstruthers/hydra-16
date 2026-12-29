; ****************************************************************************
; hybase.inc - what HyBase's two banks share (hybase.s, pages.s): its sizes, the file's format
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
DEPTH_MAX       = 8                                         ; A tree's levels: more is a damaged file
CONDS_MAX       = 16                                        ; A name's conditions ...
BOUNDS          = 512                                       ;   and all their values' bytes
LAST_SIZE       = 2 * (KEY_MAX + 1)                         ; An index's cell: a value and a key
LOOKS           = 128                                       ; What a request may look at: so many records ...
PAGE_LOOKS      = 8                                         ;   a page read from the file being so many (16 pages)

; ---- A condition's flags (c_flags): what it has
C_LOW           = 1                                         ; A least value ...
C_HIGH          = 2                                         ;   a greatest ...
C_START         = 4                                         ;   its least is how the text starts

; ---- The file's pages
PAGE_SIZE       = 512
PH_FORMAT       = 6                                         ; A header: "HYBASE", its format ...
PH_GEN          = 8                                         ; (4) the generation ...
PH_PAGES        = 12                                        ; (2) the file's pages (0: 65536) ...
PH_ROOTS        = 16                                        ; (128) the trees' roots ...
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

; ---- Zero page.  All of it is below $70: the numbers library uses $70-$7F, and isn't asked to keep them
.globalzp   db, tree, pg, sl, cp, kp, vp, pn, depth, parts, trec, eq, t1, t2, cr, rk, rkn

; ---- RAM (hybase.s's)
.global     db_fd, db_pages, db_gen, db_roots
.global     kinds, skey, rec, rc_off, win
.global     cache_bank, cache_n, looks
.global     tb_n, tb_kind, tb_tree
.global     q_nc, c_col, c_flags, c_llo, c_lhi, c_hlo, c_hhi
.global     a_has, last, last_n
.global     num_bank, num_mod, math_mod

; ---- The second bank's routines (pages.s): FAR2's
.global     pg_reset, hdr_load, t_find, t_first, t_next, t_cell, rec_load, val_size, crc_start, crc_add
.global     cu_lo, cu_hi, cu_i, t_err, val_cmp                  ; (... and what ask.s uses of its)

; ---- And ask.s's
.global     a_start, a_next, a_right, table_tree
