; ****************************************************************************
; idml.inc - what the two IDML libraries have in common (modules/idml: read.inc and looks.inc; modules/layout: look.inc and
; layout.inc; and common.inc in both): the tokens, the names, and the state, all of it in RAM their caller lends them.  Both
; assemble it, first, so it's at the same places for both.  What a program uses of it too, the constants for a record (IR_), its
; kind (IK_) and a colour (LC_, CO_), are spec/idml.def's.

.include "idmllib.inc"

; ---- The reader's
T_DONE          = 0
T_LIT           = 1
T_OPEN          = 2
T_ATTR          = 3
T_END           = 4
T_CLOSE         = 5
T_BANK          = 6

LEVELS          = 200           ; The elements open, one in another, at most
NAME_MAX        = 63            ; An element's name's characters, or an attribute's (a ~ and more is text)
CHUNK           = 2048          ; The file's read by so many bytes
ID_BANKS        = 40            ; The document's banks, at most
OPEN_SIZE       = 5

ST_NEW          = 1             ; lv_state: no paragraph's open, or one of nothing but odd spaces (\r \v \f)
ST_SPACE        = 2             ;   the last character's a space, a tab or a new line
ST_LINE         = 4             ;   there's been nothing but spaces since a new line

; ---- The looks'
LS_NARROW   = 1                                             ; What can be so, in the order they're laid on
LS_PLAIN    = 2
LS_VISITED  = 4
LS_CHOSEN   = 8
LS_PRESSED  = 16
LS_COUNT    = 5

CO_NONE     = $0200                                         ; (An edge without one)

LP_TEXT     = 0                                             ; The properties: their bits ...
LP_INK      = 1
LP_PAPER    = 2
LP_KIND     = 3
LP_SPACE    = 4
LP_PAD      = 5
LP_EDGE     = 6
LP_RULE     = 7
LP_WIDTH    = 8
LP_ALIGN    = 9
LP_LINES    = 10
LP_MARKS    = 11
LP_FLOW     = 12
LP_SHARE    = 13
LP_COLUMNS  = 14
LP_GAP      = 15
LP_COUNT    = 16

LV_TEXT     = 0                                             ;   and their values' places in lk_v
                                                            ; Bits, bold's the lowest; then 1: plain
LV_INK      = 2                                             ; A colour
LV_PAPER    = 4
LV_KIND     = 6                                             ; 0 block, 1 inline, 2 none
LV_SPACE    = 7                                             ; Lines, columns
LV_PAD      = 9
LV_EDGE     = 11                                            ; 0 none, 1 line, 2 double, 3 bar; and a colour
LV_RULE     = 14                                            ; The character
LV_WIDTH    = 15                                            ; Columns, and 0; or a share: n, and of how many
LV_ALIGN    = 19                                            ; 0 left, 1 centre, 2 right
LV_LINES    = 20                                            ; 0 wrap, 1 kept
LV_MARKS    = 21                                            ; Its characters' count (0 none, $FF number), and they
LV_FLOW     = 30                                            ; 0 down, 1 across, 2 grid, 3 table
LV_SHARE    = 31                                            ; A string's address: twice their count, and they
LV_COLUMNS  = 33
LV_GAP      = 35
LV_COUNT    = 37

; A look's record, a when:'s, or a palette's colour
LR_NEXT     = 0                                             ; The next in its list, or 0
LR_NAME     = 2
LR_WHENS    = 4                                             ; A look's when:s, one for each state it has
LR_STATE    = 6                                             ; A when:'s
LR_SET      = 7                                             ; lk_set and lk_v
LR_SIZE     = LR_SET + 2 + LV_COUNT
LR_COLOUR   = LR_SET                                        ; A palette's

SHARES      = 32

; ---- The layout's
LY_ROWS     = 8192                                          ; The rows, at most
LY_BANKS    = 24                                            ; The runs' banks, at most
LY_LEAST    = 16                                            ; The columns a block side by side has at least
LY_FEW      = 2                                             ; And any block, or it goes without its edge, pad and room
LY_COLS     = 64                                            ; A table's columns, at most
IDS         = 448                                           ; What has an id, or can be acted on, at most
IDS_LONG    = 64                                            ;   and an id's characters that count
SEGS        = 128
STYLES      = 64

IR_NEXT     = 0                                             ; (The next with its hash)
IR_NAME     = 8                                             ; A sum of its id's characters (id_char); or where its element is
IR_HASH     = 11
IR_ELEMENT  = 12                                            ; Its T_OPEN's place
IR_SIZE     = 16
IB_ORDER    = $8080                                         ; (The bank: the hashes' lists, the actions in order, the records)
IB_RECORDS  = $8400

RN_NEXT     = 0                                             ; A run: the next's place, in the row
RN_X        = 3
RN_LEN      = 4
RN_STYLE    = 5
RN_ACT      = 6
RN_ID       = 8
RN_TEXT     = 10

EF_INPUTS   = 1                                             ; What a block's content is like: an ~input is a block ...
EF_PARA     = 2                                             ;   its text's paragraphs, not made by the reader ...
EF_BLOCKS   = 4                                             ;   (a run of elements that are blocks to the reader, not by their looks)
EF_ALL      = 8                                             ;   (a run: blocks are part of it too)
EF_ONE      = 16                                            ;   (one element)

.pushseg
.zeropage
ib_zp:                                                      ; (The caller's, kept in a call: lib.inc.  The first IB_FEW alone for
ly_p:       .res        2                                   ;   a run of a row)
ly_q:       .res        2
ly_t:       .res        2
IB_FEW      = * - ib_zp

; ---- What a program sees (spec/idml.def has their addresses)
.bss
ib_ram:
ly_width:   .res        1
ly_numbers: .res        1
ly_plain:   .res        1
ly_chosen:  .res        2
ly_visited: .res        3                                   ; (A routine's address, and its paged ROM bank)
ly_rows:    .res        2
ly_short:   .res        1
ly_seen:    .res        2
ly_ibank:   .res        1
rr_at:      .res        3
rr_x:       .res        1                                   ; (These five in a run's order)
rr_len:     .res        1
rr_style:   .res        1
rr_act:     .res        2
rr_id:      .res        2
lc_rgb:     .res        3
lk_bank:    .res        1                                   ; (0: none yet)
id_banks:   .res        1                                   ; The document's banks: how many
rn_banks:   .res        1                                   ; The rows' text's
ly_values:  .res        3                                   ; (A routine's address, and its paged ROM bank)
ly_pictures: .res       3                                   ; (Another)
ly_room:    .res        1
fm_el:      .res        3                                   ; The element layout_attr's record 0 is ...
fm_pos:     .res        3                                   ;   (the one being looked at) ...
fm_at:      .res        3                                   ;   and where in its form to go on from ...
fm_end:     .res        3                                   ;   and the form's end
fm_form:    .res        3
fm_have:    .res        1
in_val:     .res        2                                   ; What's in an input
at_more:    .res        3                                   ; Where the rest is of the value layout_attr gave (+ 2: 0, there's none)

; ---- Room used in turn: the reader's chunk; and, once the document's read, a value, and text being made rows
rd_chunk:   .res        CHUNK + 2
lw_val      = rd_chunk
sg_at       = rd_chunk + 256
sg_sty      = sg_at + SEGS + 1
sg_lo       = sg_sty + SEGS
sg_hi       = sg_lo + SEGS
sg_ilo      = sg_hi + SEGS
sg_ihi      = sg_ilo + SEGS
wb0         = sg_ihi + SEGS                                 ; (A space)
wb          = wb0 + 1
.assert     wb + 256 - rd_chunk <= CHUNK, error, "idml.inc: past the chunk"

.segment "RODATA"
; ---- The names it knows: their numbers from 1, and what they are
TG_BLOCK    = 1                                             ; Stands on its own: any other's part of the text round it
TG_HOLDER   = 2                                             ; Loose text in it is paragraphs
TG_CODE     = 4                                             ; What's in it is code, as it is
TAG_NAME    = $FF                                           ; (Another name)

tag_n       .set        1
.macro TAG  id, name, flags
id          = tag_n
tag_n       .set        tag_n + 1
            .byte       flags, name, 0
.endmacro
rd_tags:
            TAG         TAG_IDML, "idml", TG_BLOCK | TG_HOLDER
            TAG         TAG_METADATA, "metadata", TG_BLOCK | TG_HOLDER
            TAG         TAG_TITLE, "title", TG_BLOCK
            TAG         TAG_DOCUMENT, "document", TG_BLOCK | TG_HOLDER
            TAG         TAG_CODE, "code", TG_BLOCK | TG_CODE
            TAG         TAG_H1, "h1", TG_BLOCK
            TAG         TAG_H2, "h2", TG_BLOCK
            TAG         TAG_H3, "h3", TG_BLOCK
            TAG         TAG_H4, "h4", TG_BLOCK
            TAG         TAG_H5, "h5", TG_BLOCK
            TAG         TAG_H6, "h6", TG_BLOCK
            TAG         TAG_P, "p", TG_BLOCK
            TAG         TAG_PRE, "pre", TG_BLOCK
            TAG         TAG_HR, "hr", TG_BLOCK
            TAG         TAG_LIST, "list", TG_BLOCK | TG_HOLDER
            TAG         TAG_ITEM, "item", TG_BLOCK
            TAG         TAG_QUOTE, "quote", TG_BLOCK | TG_HOLDER
            TAG         TAG_FORM, "form", TG_BLOCK | TG_HOLDER
            TAG         TAG_INPUT, "input", TG_BLOCK
            TAG         TAG_STEPS, "steps", TG_BLOCK | TG_HOLDER
            TAG         TAG_TABLE, "table", TG_BLOCK | TG_HOLDER
            TAG         TAG_ROW, "row", TG_BLOCK | TG_HOLDER
            TAG         TAG_HEAD, "head", TG_BLOCK
            TAG         TAG_CELL, "cell", TG_BLOCK
            TAG         TAG_PALETTE, "palette", TG_BLOCK
            TAG         TAG_LOOK, "look", TG_BLOCK
            TAG         TAG_LOOKS, "looks", TG_BLOCK
            TAG         TAG_LINK, "link", 0
            TAG         TAG_B, "b", 0
            TAG         TAG_I, "i", 0
            TAG         TAG_U, "u", 0
            TAG         TAG_S, "s", 0
            TAG         TAG_DIM, "dim", 0
            TAG         TAG_BLINK, "blink", 0
            TAG         TAG_REV, "rev", 0
            TAG         TAG_HIDE, "hide", 0
            TAG         TAG_BR, "br", 0
            TAG         TAG_IMG, "img", 0
            TAG         TAG_SPAN, "span", 0
            .byte       $FF

.zeropage
rd_in:      .res        2                                   ; The next byte of the file's chunk
rd_out:     .res        2                                   ; The next token's place, in the window
rd_t:       .res        2                                   ; (Scratch)
; The level: an element's, or the document's (the first)
lv:
lv_state:   .res        1                                   ; ST_*: 0, a paragraph's text (always, if it isn't a holder)
lv_holder:  .res        1                                   ; TG_HOLDER: its loose text is paragraphs; or 0
lv_para:    .res        1                                   ; <> 0: a paragraph's open
lv_depth:   .res        2                                   ; The braces open in its text
lv_line:    .res        2                                   ; The line it starts on
lv_open:    .res        3                                   ; Where its T_OPEN is (a bank's index, an address) ...
lv_p:       .res        3                                   ;   its paragraph's ...
lv_last:    .res        3                                   ;   the end of its text less the spaces after it ...
lv_nl:      .res        3                                   ;   and that before its last new line
LV_SIZE     = * - lv
rd_sp:      .res        2                                   ; The levels' stack
rd_zpos:    .res        3                                   ; (rd_close's: an element's T_OPEN)

.bss
id_bank:    .res        ID_BANKS                            ; The document's banks, for $00 ...
id_cur:     .res        1                                   ;   and the one in the window
rd_fd:      .res        1
rd_end:     .res        2                                   ; The chunk's end (a 0 there)
rd_crlast:  .res        1                                   ; <> 0: the chunk before ended with a CR
rd_line:    .res        2                                   ; The line it's at
rd_level:   .res        1                                   ; The levels on the stack
rd_eline:   .res        2                                   ; An element's: the line it starts on ...
rd_epos:    .res        3                                   ;   its T_OPEN's place ...
rd_tag:     .res        1                                   ;   its name's number ...
rd_flags:   .res        1                                   ;   and that's TG_*
rd_nlen:    .res        1                                   ; A name's length
rd_name:    .res        NAME_MAX + 1                        ;   and characters
rd_klen:    .res        1                                   ; An attribute's (its spaces after it left out) ...
rd_kn:      .res        1                                   ;   (and with them)
rd_key:     .res        NAME_MAX + 1
rd_kbad:    .res        1                                   ; <> 0: it isn't a name (seen as it's put, @begin)
rd_kany:    .res        1                                   ; <> 0: there's been an attribute
rd_vany:    .res        1                                   ; <> 0: its value has something in it
rd_q:       .res        1                                   ; (Quotes in a row)
rd_cdepth:  .res        2                                   ; (Code's braces)
rd_kpos:    .res        3                                   ; (Its T_ATTR's place)
rd_vlast:   .res        3                                   ; (A value's end less its spaces)
rd_vsp:     .res        1
rd_s:       .res        1                                   ; (The stack, for an error)
rd_c:       .res        1
id_msg:     .res        160                                 ; What's wrong
rd_mi:      .res        1
rd_num:     .res        2
rd_sbank:   .res        1                                   ; The levels' stack: a bank of the task's (0: none yet)
.assert     LEVELS * LV_SIZE <= $2000, error, "read.inc: the levels are more than a bank"

.zeropage
lw_p:       .res        2                                   ; The walk through the tokens
lk_p:       .res        2
lk_q:       .res        2
lk_s:       .res        2

; ---- The bank's head
LK_LOW      = $8000                                         ; Where the next record goes ...
LK_HIGH     = $8002                                         ;   the last string ...
LK_FREE     = $8004                                         ;   records given back ...
LK_OTHERS   = $8006                                         ;   the looks of names that aren't tags ...
LK_PALETTE  = $8008                                         ;   the palette's ...
LK_TAGS     = $800A                                         ;   and each tag's look
LK_FIRST    = LK_TAGS + 2 * tag_n

.bss
lk_base:    .res        1                                   ; The first looks', kept (0: none)
lk_from:    .res        1
lk_to:      .res        1
lk_set:     .res        2                                   ; What a look has ...
lk_v:       .res        LV_COUNT                            ;   and the values
lk_was:     .res        1
lk_so:      .res        1
lk_state:   .res        1
lk_name:    .res        2                                   ; The ~look's: its name, its like: ...
lk_like:    .res        2
lk_liked:   .res        2                                   ;   and that one's record
lk_has:     .res        1                                   ;   bit 7 a when:, 6 a like:, 0 a name:
lk_when:    .res        1                                   ;   its state, LS_* (0: none there is)
lk_prop:    .res        1
lk_t:       .res        LV_WIDTH - LV_EDGE + 6              ; A value being made (the longest: LV_MARKS, 9)
lk_n:       .res        2                                   ; A number
lk_w0:      .res        1                                   ; A word: its first character, and past its last
lk_w1:      .res        1
lk_c:       .res        2
lk_list:    .res        1 + 2 * SHARES
lk_turns:   .res        1

lw_bank:    .res        1                                   ; The walk's bank (id_bank's index)
lw_real:    .res        1                                   ;   and it for $00
lw_rom:     .res        1                                   ; <> 0: it's the first looks, in the program
lw_tag:     .res        1
lw_end:     .res        3
lw_depth:   .res        1
lw_want:    .res        1                                   ; $FF: looks; else a count down of ~looks
lw_any:     .res        1                                   ; <> 0: there's a metadata
lw_save:    .res        3
lw_here:    .res        3
lw_vlen:    .res        1
lw_long:    .res        1                                   ; <> 0: past 255 characters

lc_to:      .res        3
lc_best:    .res        3
lc_sum:     .res        3
lc_at:      .res        1
lc_n:       .res        1

.zeropage
ly_sp:      .res        2                                   ; The stack
r_p:        .res        2                                   ; A run's text to be
wb_n:       .res        1                                   ; The word's characters, so far
wr_w:       .res        1                                   ; The width

.bss
ly_live:    .res        1                                   ; <> 0: something's chosen, or pressed
ly_states:  .res        1
ly_y:       .res        2                                   ; The row it's at
ly_meas:    .res        1                                   ; <> 0: measuring
ms_max:     .res        1                                   ;   how far to the right it's come ...
ms_last:    .res        1                                   ;   and in the last row
ly_tagf:    .res        tag_n                               ; Each tag's TG_*
ly_ready:   .res        1

ss_n:       .res        1
ss_at:      .res        STYLES
ss_line:    .res        STYLES
ss_ink:     .res        STYLES * 2
ss_paper:   .res        STYLES * 2
st_new:     .res        6

rn_bank:    .res        LY_BANKS
rn_top:     .res        3                                   ; The heap's end: a place
rw_bank:    .res        LY_ROWS / 1024
rw_banks:   .res        1
rw_high:    .res        2                                   ; The rows that are ready
rw_y:       .res        2
r_x:        .res        1                                   ; (These six in a run's order)
r_len:      .res        1
r_style:    .res        1
r_act:      .res        2
r_id:       .res        2
cr_on:      .res        1                                   ; <> 0: the last run can go on: ...
cr_at:      .res        3
cr_end:     .res        1
cu:         .res        3
pv:         .res        3
nw:         .res        3
nx:         .res        3
fl_x:       .res        1
fl_to:      .res        1
fl_at:      .res        1
fl_style:   .res        1
fl_fill:    .res        1
fl_mark:    .res        3

id_n:       .res        2
id_anon:    .res        1
id_pos:     .res        3
id_hash:    .res        1
id_len:     .res        1
id_buf:     .res        IDS_LONG + 1
id_rec:     .res        2
mk_k:       .res        1                                   ; An element's mark: 0 none, 1 it's acted on, 2 a place
mk_rec:     .res        2
mk_kind:    .res        1
mk_own:     .res        1                                   ; <> 0: the id's its own
pc_on:      .res        1                                   ; <> 0: an ~img, and its program has it: a picture ...
pc_cols:    .res        1                                   ;   so wide and so high
pc_rows:    .res        1

el_pos:     .res        3                                   ; An element: its T_OPEN, its end, its attributes, its tag and TG_*
el_end:     .res        3
el_at:      .res        3
el_tag:     .res        1
el_flags:   .res        1
el_virtual: .res        1                                   ; <> 0: a paragraph with no element
el_so:      .res        1
el_word:    .res        8

e_type:     .res        1                                   ; A block's next: 0 a run, 1 a block, 2 a paragraph's run
e_pos:      .res        3
e_flags:    .res        1
e_virtual:  .res        1
e_p:        .res        3                                   ; The paragraph
en_para:    .res        1
ph_at:      .res        3
sv_it:      .res        5
sv_lev:     .res        12

; Text being made rows
wr_x:       .res        1
wr_at:      .res        1                                   ; The columns the row has
wr_align:   .res        1
wr_kept:    .res        1
wr_mark:    .res        3                                   ; Where its runs start
wr_gsty:    .res        1                                   ; The style of the space before the word
wr_gact:    .res        2
wr_gid:     .res        2
wr_size:    .res        1
wr_c:       .res        1
wr_by:      .res        1
sg_n:       .res        1                                   ; The word's parts: where each starts, its style ($FF: a place), its act
sg_i:       .res        1
nb:         .res        12                                  ; A number's text
nb_n:       .res        1

wk_flags:   .res        1
wk_depth:   .res        1
wk_sty:     .res        1
wk_act:     .res        2
wk_id:      .res        2
wk_end:     .res        3
wk_ret:     .res        3
wk_at:      .res        3
wk_nl:      .res        1
wl:                                                         ; The element of the text it's in: what's to come back after it ...
wl_sty:     .res        1
wl_act:     .res        2
wl_id:      .res        2
wl_num:     .res        2                                   ;   its number to be shown ...
wl_in:      .res        1                                   ;   and an ~input's kind, and attributes
wl_at:      .res        3
WL_SIZE     = * - wl
uc_n:       .res        1
uc_more:    .res        1
uc_hi:      .res        1
uc_lo:      .res        1
uc_big:     .res        1
uc_at:      .res        3

dv_num:     .res        3
dv_den:     .res        3
dv_m:       .res        2
dv_q:       .res        1

; A block's frame
fr:
f_ret:      .res        2                                   ; (Where it goes back to)
f_base:     .res        2                                   ; The stack, with nothing of its own on it
f_x:        .res        1                                   ; Its content's column, width, style, act, align
f_w:        .res        1
f_sty:      .res        1
f_act:      .res        2
f_id:       .res        2                                   ; The nearest element with an id that it's in: its record, or 0
f_align:    .res        1
f_pos:      .res        3                                   ; Its content's next
f_flags:    .res        1
f_nlev:     .res        1                                   ; (The paragraphs it's in that have blocks in them)
f_stack:    .res        1                                   ; <> 0: what's in it goes one under another ...
f_any:      .res        1                                   ;   there's been something ...
f_room:     .res        1                                   ;   and that much room after it
f_y0:       .res        2
f_flow:     .res        1
f_gap:      .res        1
f_msize:    .res        1                                   ; Marks: their width, and the number it's at
f_num:      .res        2
f_n:        .res        1                                   ; Columns
f_i:        .res        1
f_cx:       .res        1
f_ty:       .res        2
f_ym:       .res        2
f_groom:    .res        1
f_cells:    .res        1                                   ; <> 0: a table's row, with the widths at f_wp
f_wp:       .res        2
f_start:    .res        3
f_tmax:     .res        1
f_was:      .res        1
f_pc:       .res        1
f_emark:    .res        3
; ... and what goes round it
f_top:      .res        2
f_cy:       .res        2
f_bx:       .res        1
f_in:       .res        1
f_padl:     .res        1
f_padc:     .res        1
f_has:      .res        1                                   ; Bit 0 a paper, 1 an edge
f_edge:     .res        1
f_esty:     .res        1
f_osty:     .res        1
f_rule:     .res        1
f_mk:       .res        1
f_mrec:     .res        2
f_tag:      .res        1
f_type:     .res        1                                   ; (e_type)
f_tab:      .res        1                                   ; <> 0: a table: what's in it are rows
f_space:    .res        1
f_marked:   .res        1                                   ; <> 0: it's a list, or in one: its look, or that of a block round it, has marks
f_omax:     .res        1
f_mark:     .res        3
            .res        (4 - (* - fr) .mod 4) .mod 4        ; (Copied by fours)
FR_SIZE     = * - fr
f_marks:    .res        9                                   ; (Saved only if they're in use)
f_lev:      .res        12
            .res        (4 - (* - fr) .mod 4) .mod 4
FR_FULL     = * - fr
            .assert     FR_FULL <= 252, error, "layout.inc: a frame's too long"

n_x:        .res        1                                   ; A block's to be: its column and width ...
n_w:        .res        1
n_cells:    .res        1
n_ret:      .res        2
n_type:     .res        1
n_virtual:  .res        1
n_flags:    .res        1
n_pos:      .res        3
n_has:      .res        1
n_spl:      .res        1
n_spc:      .res        1
n_padl:     .res        1
n_padc:     .res        1
n_edge:     .res        1
n_ecol:     .res        2
n_wide:     .res        4
n_ec:       .res        1
n_room:     .res        1
n_osty:     .res        1
n_oact:     .res        2
n_parent:   .res        1
b_rows:     .res        1
b_out:      .res        1                                   ; <> 0: it had no rows
ret_top:    .res        2
ret_space:  .res        1
t_n:        .res        1
t_most:     .res        1
t_sum:      .res        2
t_room:     .res        1
t_gaps:     .res        2
t_share:    .res        2
t_y:        .res        2

.bss
ib_end:
.zeropage
ib_zpend:
IB_ZP       = ib_zpend - ib_zp
.popseg
