; ****************************************************************************
; pages.s - HyBase's second bank (hybase.s is its first): the file's pages, through a cache in RAM banks; its two
; headers; and the search in its trees (ask.s, beside it, is the questions).  The format is docs/design/plans/HYBASE.md's, section 9.
;
; The cache: cache_n places of 512 bytes, 16 to a RAM bank from cache_bank on, a page searched where it lies, at
; $8000-$9FFF.  A page is found by a hash of its number and its database (hs_head, ps_next: a chain for each).  The
; place given up for a new page is the first the hand comes to that hasn't been used since it came by last (ps_ref).
; A page is looked at as it's read (pg_check), so that nothing else here need doubt a cell's place in a damaged file.
;
; A place in a tree (the cursor: cu_*) is the page and the cell at each level from the root.  It names pages by their
; number, not their place in the cache, so the pages may come and go under it.  It's good until the database changes.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "numbers.inc"
.include "hybase.inc"

; Byte .A added to cr (crc_add; in line where a save waits for it).  Modifies .A, .X
.macro CRC_ADD
            eor         cr
            tax
            lda         crc_0,X
            eor         cr + 1
            sta         cr
            lda         crc_1,X
            eor         cr + 2
            sta         cr + 1
            lda         crc_2,X
            eor         cr + 3
            sta         cr + 2
            lda         crc_3,X
            sta         cr + 3
.endmacro

HEADS           = 64                                        ; The hash's chains
SLOTS_MAX       = CACHE_MAX * 16
FREE            = $FF

.assert     PAGE_SIZE = 512 .and CELLS_MAX <= 127, error, "A page's places are looked up with one byte"

.zeropage
lo:         .res        1                                   ; A search in a page: the first cell it may be ...
hi:         .res        1                                   ;   the one after the last ...
mid:        .res        1                                   ;   and the one looked at
lev:        .res        1                                   ; A level of the cursor's
slot:       .res        1                                   ; A place in the cache
skip:       .res        1                                   ; What a cell has before its key

.bss
ps_db:      .res        SLOTS_MAX                           ; Each place in the cache: its page's database (FREE: none) ...
ps_lo:      .res        SLOTS_MAX                           ;   its number ...
ps_hi:      .res        SLOTS_MAX
ps_next:    .res        SLOTS_MAX                           ;   the next in its chain (FREE: the last) ...
ps_ref:     .res        SLOTS_MAX                           ;   <> 0: used since the hand came by ...
ps_dirty:   .res        SLOTS_MAX                           ;   and <> 0: changed, and not written yet
hs_head:    .res        HEADS                               ; Each chain's first
hand:       .res        1
mt_db:      .res        1                                   ; pg_mates: the page's database ...
mt_lo:      .res        1                                   ;   its piece's first page ...
mt_hi:      .res        1
mt_slot:    .res        1                                   ;   and its place
cu_lo:      .res        DEPTH_MAX                           ; The cursor: each level's page ...
cu_hi:      .res        DEPTH_MAX
cu_i:       .res        DEPTH_MAX                           ;   and which cell (a branch's: 0 its page before the first)
t_err:      .res        1                                   ; A comparison's error (0: none)
h_best:     .res        1                                   ; hdr_load's: <> 0, a good header found
h_error:    .res        1                                   ;   and what to say if there's none

.segment "CODE2"

; ****************************************************************************
; The cache

; Nothing in the cache (it's made ready; a database is closed).  Modifies .A, .X
pg_reset:
            lda         #FREE
            ldx         #0
:
            sta         ps_db,X
            inx
            cpx         #SLOTS_MAX
            bne         :-
            ldx         #HEADS - 1
:
            sta         hs_head,X
            dex
            bpl         :-
            stz         hand
            clc
            rts

; Page pn of database db at pg, its bank at $8000, and its cells' places at sl: from the cache, or the file.
; OUT: C = 0; or C = 1, .A = the error (E_IO: a damaged file)
pg_get:
            jsr         pg_look
            bcs         pg_miss
            lda         #1
            sta         ps_ref,Y
            sty         slot
; The cache's place slot at $8000: pg, sl.  OUT: C = 0
pg_map:
            lda         slot
            lsr
            lsr
            lsr
            lsr
            clc
            adc         cache_bank
            sta         $00
            lda         slot
            and         #$0F
            asl
            ora         #$80
            sta         pg + 1
            sta         sl + 1
            stz         pg
            lda         #PN_SLOTS
            sta         sl
            clc
            rts

; Page pn of database db in the cache?  OUT: C = 0, .Y = its place; or C = 1: it isn't
pg_look:
            jsr         pg_hash
            ldy         hs_head,X
@look:
            cpy         #FREE
            bcs         @done                               ; (C = 1)
            lda         ps_lo,Y
            cmp         pn
            bne         @next
            lda         ps_hi,Y
            cmp         pn + 1
            bne         @next
            lda         ps_db,Y
            cmp         db
            bne         @next
            clc
@done:
            rts

@next:
            lda         ps_next,Y
            tay
            bra         @look

; .X = the chain of page pn of database db
pg_hash:
            lda         db
            asl
            asl
            asl
            asl
            eor         pn
            eor         pn + 1
            and         #HEADS - 1
            tax
            rts

; Not in the cache: read into a place given up
pg_miss:
            lda         pn + 1                              ; Is it one of the file's?  (Not a header)
            bne         :+
            lda         pn
            cmp         #2
            bcc         @bad
:
            lda         db
            asl
            tax
            lda         db_pages,X
            ora         db_pages + 1,X
            beq         @take                               ; (65536 of them)
            lda         pn
            cmp         db_pages,X
            lda         pn + 1
            sbc         db_pages + 1,X
            bcc         @take
@bad:
            lda         #E_IO
            sec
@done:
            rts

@take:
            sec                                             ; (It's some of what a request may look at)
            lda         looks
            sbc         #PAGE_LOOKS
            bcs         :+
            lda         #0
:
            sta         looks
            jsr         pg_slot
            bcs         @done
            ldy         db                                  ; The page, from the file
            lda         pn
            ldx         pn + 1
            jsr         pg_seek
            bcs         @done
            MOVR        r0, pg
            LDR         r1, PAGE_SIZE
            ldy         db
            lda         db_fd,Y
            jsr         READ
            bcs         @done
            cpx         #>PAGE_SIZE                         ; (All of it)
            bne         @bad
            jsr         pg_check
            bcs         @done
; The cache's place slot is page pn of database db: in its chain, just used.  OUT: C = 0
pg_link:
            jsr         pg_hash
            ldy         slot
            lda         hs_head,X
            sta         ps_next,Y
            tya
            sta         hs_head,X
            lda         pn
            sta         ps_lo,Y
            lda         pn + 1
            sta         ps_hi,Y
            lda         #0
            sta         ps_dirty,Y
            inc
            sta         ps_ref,Y
            lda         db
            sta         ps_db,Y
            clc
            rts

; The file of database .Y at its page .A/.X: SEEK.  OUT: C = 0; or C = 1, .A = the error.  Modifies r0, r1
pg_seek:
            asl                                             ; (Its number * 512)
            sta         r0 + 1
            txa
            rol
            sta         r1
            lda         #0
            rol
            sta         r1 + 1
            stz         r0
            lda         db_fd,Y
            ldx         #0
            jmp         SEEK

; The cache's place slot written to its page's in the file.  OUT: C = 0; or C = 1, .A = the error.  Modifies pg, sl, r0, r1
pg_write:
            ldy         slot
            lda         ps_hi,Y
            tax
            lda         ps_lo,Y
            pha
            lda         ps_db,Y
            tay
            pla
            jsr         pg_seek
            bcs         @done
            jsr         pg_map
            MOVR        r0, pg
            LDR         r1, PAGE_SIZE
            ldx         slot
            ldy         ps_db,X
            lda         db_fd,Y
            jsr         WRITE
            bcs         @full
            cpx         #>PAGE_SIZE
            bne         @short
            ldy         slot
            lda         #0
            sta         ps_dirty,Y
            clc
@done:
            rts

@full:
            jmp         no_room

@short:
            lda         #E_IO
            sec
            rts

; A place in the cache given up for another page: slot, its bank at $8000, pg; what it had written first, if that's been
; changed.  It's in no chain.  OUT: C = 0; or C = 1, .A = the error
pg_slot:
@hand:
            ldy         hand                                ; The hand on, to a place not used since it came by
            iny
            cpy         cache_n
            bcc         :+
            ldy         #0
:
            sty         hand
            lda         ps_db,Y
            cmp         #FREE
            beq         @mine
            lda         ps_ref,Y
            beq         @drop
            lda         #0
            sta         ps_ref,Y
            bra         @hand

@drop:
            sty         slot
            lda         ps_dirty,Y
            beq         :+
            jsr         pg_write
            bcs         @done
            jsr         pg_mates
            bcs         @done
            ldy         slot
:
            jsr         pg_drop
@mine:
            sty         slot
            jmp         pg_map

@done:
            rts

; The page in place slot has been written.  If its file's compressed, the changed pages in the same piece of it are too: that's packed
; again whole for one, or for all.  OUT: C = 0; or C = 1, .A = the error.  Keeps slot
pg_mates:
            ldy         slot
            sty         mt_slot
            ldx         ps_db,Y
            lda         db_z,X
            clc
            beq         @none
            stx         mt_db
            lda         ps_lo,Y
            and         #$F8
            sta         mt_lo
            lda         ps_hi,Y
            sta         mt_hi
            ldy         #0
@page:
            lda         ps_dirty,Y
            beq         @next
            lda         ps_db,Y
            cmp         mt_db
            bne         @next
            lda         ps_hi,Y
            cmp         mt_hi
            bne         @next
            lda         ps_lo,Y
            and         #$F8
            cmp         mt_lo
            bne         @next
            sty         slot
            jsr         pg_write
            ldy         slot
            bcs         @done
@next:
            iny
            cpy         cache_n
            bcc         @page
            clc
@done:
            ldy         mt_slot
            sty         slot
@none:
            rts

; Place .Y out of its chain, and free.  Keeps .Y
pg_drop:
            lda         ps_db,Y                             ; (Its chain, as pg_hash has it)
            asl
            asl
            asl
            asl
            eor         ps_lo,Y
            eor         ps_hi,Y
            and         #HEADS - 1
            tax
            sty         slot
            lda         hs_head,X
            cmp         slot
            bne         @look
            lda         ps_next,Y
            sta         hs_head,X
            bra         @free

@look:
            tax                                             ; (The one before it)
            lda         ps_next,X
            cmp         slot
            bne         @look
            lda         ps_next,Y
            sta         ps_next,X
@free:
            lda         #FREE
            sta         ps_db,Y
            lda         #0
            sta         ps_dirty,Y
            rts

; The page at pg: a leaf or a branch, its cells where its header says.  OUT: C = 0; or C = 1, .A = E_IO
pg_check:
            lda         (pg)
            beq         @bad
            cmp         #PT_BRANCH + 1
            bcs         @bad
            ldy         #PN_COUNT
            lda         (pg),Y
            cmp         #CELLS_MAX + 1
            bcs         @bad
            asl
            sta         t1                                  ; (Its cells' places' bytes)
            ldy         #PN_START
            lda         (pg),Y
            sta         vp
            iny
            lda         (pg),Y
            sta         vp + 1
            lda         t1                                  ; They begin after their places ...
            clc
            adc         #PN_SLOTS
            sta         t2
            lda         #0
            rol
            tax
            lda         vp
            sec
            sbc         t2
            stx         t2
            lda         vp + 1
            sbc         t2
            bcc         @bad
            lda         vp + 1                              ;   and in the page
            cmp         #>PAGE_SIZE
            bcc         :+
            bne         @bad
            lda         vp
            bne         @bad
:
            ldy         #0                                  ; ... and each is between there and the page's end
@cell:
            cpy         t1
            beq         @good
            lda         (sl),Y
            cmp         vp
            iny
            lda         (sl),Y
            tax
            sbc         vp + 1
            bcc         @bad
            cpx         #>PAGE_SIZE
            bcs         @bad
            iny
            bra         @cell

@good:
            clc
            rts

@bad:
            lda         #E_IO
            sec
            rts

; ****************************************************************************
; The headers

; Database db's file (db_fd) opened: the good header with the higher generation gives its pages, its generation and
; its trees' roots.  Both are read through win.  OUT: C = 0; or C = 1, .A = the error (E_INVAL: it isn't a database; E_MEDIA)
hdr_load:
            stz         h_best
            lda         #E_INVAL
            sta         h_error
            stz         lev                                 ; (Which header)
@header:
            stz         r0
            lda         lev
            asl
            sta         r0 + 1
            stz         r1
            stz         r1 + 1
            ldy         db
            lda         db_fd,Y
            ldx         #0
            jsr         SEEK
            bcs         @done
            LDR         r0, win
            LDR         r1, PAGE_SIZE
            ldy         db
            lda         db_fd,Y
            jsr         READ
            bcs         @unread
            cpx         #>PAGE_SIZE                         ; (A file with less isn't one)
            bne         @next
            jsr         hdr_good
            bcs         @next
            jsr         hdr_take
@next:
            inc         lev
            lda         lev
            cmp         #2
            bcc         @header
            lda         h_best
            bne         @ok
            lda         h_error
            sec
@done:
            rts

@unread:                                                    ; One the card can't read, as a write cut short can leave it, is
            sta         h_error                             ;   as one that isn't good: the other will do
            cmp         #E_MEDIA
            beq         @next
            sec
            rts

@ok:
            clc
            rts

; Is win's a header?  OUT: C = 0 yes; C = 1 no
hdr_good:
            ldx         #HDR_MAGIC_N - 1
@magic:
            lda         win,X
            cpx         #PH_FORMAT                          ; (1, or 2: it has given row IDs)
            bne         :+
            dec
            cmp         #2
            bcs         @no
            bra         :++
:
            cmp         hdr_magic,X
            bne         @no
:
            dex
            bpl         @magic
            jsr         hdr_sum
            ldx         #3
:
            lda         cr,X
            cmp         win + PH_SUM,X
            bne         @no
            dex
            bpl         :-
            clc
            rts

@no:
            sec
            rts

; cr = the checksum of the header in win: of all before its own.  Modifies .A, .X, .Y
hdr_sum:
            jsr         crc_start
            ldy         #0
:
            lda         win,Y
            CRC_ADD
            iny
            bne         :-
:
            lda         win + 256,Y
            CRC_ADD
            iny
            cpy         #<PH_SUM
            bne         :-
            ldx         #3
:
            lda         cr,X
            eor         #$FF
            sta         cr,X
            dex
            bpl         :-
            rts

hdr_magic:  .byte       "HYBASE", 1, 0
            .assert     * - hdr_magic = HDR_MAGIC_N, error, "HDR_MAGIC_N"

; win's header the database's, if it's the first good one or its generation is higher
hdr_take:
            lda         db
            asl
            asl
            tax
            lda         h_best
            beq         @take
            lda         db_gen,X
            cmp         win + PH_GEN
            lda         db_gen + 1,X
            sbc         win + PH_GEN + 1
            lda         db_gen + 2,X
            sbc         win + PH_GEN + 2
            lda         db_gen + 3,X
            sbc         win + PH_GEN + 3
            bcs         @done
@take:
            inc         h_best
            ldy         #0
:
            lda         win + PH_GEN,Y
            sta         db_gen,X
            lda         win + PH_IDS,Y
            sta         db_ids,X
            inx
            iny
            cpy         #4
            bne         :-
            lda         db
            asl
            tax
            lda         win + PH_PAGES
            sta         db_pages,X
            lda         win + PH_PAGES + 1
            sta         db_pages + 1,X
            jsr         roots_at
            ldy         #TREES * 2 - 1
:
            lda         win + PH_ROOTS,Y
            sta         (vp),Y
            dey
            bpl         :-
@done:
            rts

; vp = database db's roots: as it was saved, or (view) as the change going on has them
roots_at:
            lda         view
            asl
            asl
            ora         db
            lsr
            tax
            lda         #0
            ror
            clc
            adc         #<db_roots
            sta         vp
            txa
            adc         #>db_roots
            sta         vp + 1
            rts

; ****************************************************************************
; The search

; Tree tree's first cell that isn't before the key at skey (kinds: what its parts are; parts: how many; trec: its
; leaves are records).  OUT: C = 0: the cursor is there (or past the last: t_cell says), eq <> 0 if it's the key
; itself; C = 1: .A = the error
t_find:
            jsr         t_root
            beq         t_empty
@down:
            jsr         t_level
            bcs         @done
            jsr         pg_find
            bcs         @done
            ldx         depth
            lda         (pg)
            cmp         #PT_LEAF
            beq         @leaf
            lda         lo                                  ; A branch: the page of the last key not after it
            ldy         eq
            beq         :+
            inc
:
            jsr         t_down
            bcc         @down
@done:
            rts

@leaf:
            lda         lo
            sta         cu_i,X
            inc         depth
            clc
            rts

; Tree tree's first cell.  OUT: as t_find's
t_first:
            jsr         t_root
            beq         t_empty
t_left:                                                     ; (Page pn and below, at level depth: its first)
            jsr         t_level
            bcs         @done
            ldx         depth
            lda         (pg)
            cmp         #PT_LEAF
            beq         @leaf
            lda         #0
            jsr         t_down
            bcc         t_left
@done:
            rts

@leaf:
            stz         cu_i,X
            inc         depth
            clc
            rts

t_empty:                                                    ; (Nothing in it: depth 0)
            stz         eq
            clc
            rts

; pn = the tree's root, depth = 0.  OUT: Z = 1 if it has none
t_root:
            stz         depth
            stz         t_err
            jsr         roots_at
            lda         tree
            asl
            tay
            lda         (vp),Y
            sta         pn
            iny
            lda         (vp),Y
            sta         pn + 1
            ora         pn
            rts

; Page pn at level depth: it's the tree's, and it's the cursor's there.  skip = what its cells have before their keys
t_level:
            jsr         pg_get
            bcs         @done
            ldy         #PN_TREE
            lda         (pg),Y
            cmp         tree
            bne         @bad
            ldx         depth
            cpx         #DEPTH_MAX
            bcs         @bad
            lda         pn
            sta         cu_lo,X
            lda         pn + 1
            sta         cu_hi,X
            stz         skip
            lda         (pg)
            cmp         #PT_LEAF
            bne         @ok
            lda         trec
            beq         @ok
            lda         #RC_VALUES
            sta         skip
@ok:
            clc
@done:
            rts

@bad:
            lda         #E_IO
            sec
            rts

; A branch's page .A (0 the one before its first key) the next level's: pn.  IN: .X = its level.  OUT: C = 0
t_down:
            sta         cu_i,X
            inc         depth
; pn = the number of a branch's page .A.  OUT: C = 0
pg_child:
            jsr         child_at
            lda         (vp)
            sta         pn
            ldy         #1
            lda         (vp),Y
            sta         pn + 1
            clc
            rts

; vp = where a branch, at pg, has the number of its page .A (0 the one before its first key)
child_at:
            dec
            bmi         @first
            jsr         cell_at
            MOVR        vp, cp
            ldx         kinds
            jsr         val_past
            lda         parts
            lsr
            bcs         @done
            ldx         kinds + 1
            jmp         val_past

@first:
            lda         #PN_LEFT
            sta         vp                                  ; (A page starts on a 256's edge)
            lda         pg + 1
            sta         vp + 1
@done:
            rts

; The cursor's cell at cp (on to the next leaf's first, if it's past its leaf's last).  OUT: C = 0; or C = 1: .A = 0,
; there are no more; <> 0, the error
t_cell:
            ldx         depth
            beq         @end
            dex
            stx         lev
            jsr         cu_page
            bcs         @done
            ldy         #PN_COUNT
            lda         cu_i,X
            cmp         (pg),Y
            bcc         cell_ok
@up:                                                        ; Up to a branch that has another page
            dec         lev
            bmi         @end
            jsr         cu_page
            bcs         @done
            ldy         #PN_COUNT
            lda         cu_i,X
            cmp         (pg),Y
            bcs         @up
            inc         cu_i,X
            lda         cu_i,X
            stx         depth
            inc         depth
            jsr         pg_child
            jsr         t_left                              ; ... and down to its first
            bcc         t_cell
@done:
            rts

@end:
            lda         #0
            sec
            rts

cell_ok:
            jsr         cell_at
            clc
            rts

; The cursor's page at level lev at pg.  OUT: C = 0, .X = lev; or C = 1, .A = the error
cu_page:
            ldx         lev
            lda         cu_lo,X
            sta         pn
            lda         cu_hi,X
            sta         pn + 1
            jsr         pg_get
            ldx         lev
            rts

; The cursor one cell on
t_next:
            ldx         depth
            beq         :+
            inc         cu_i - 1,X
:
            clc
            rts

; ---- In a page

; cp = the page's cell .A.  Modifies .A, .Y
cell_at:
            asl
            tay
            lda         (sl),Y
            sta         cp
            iny
            lda         (sl),Y
            clc
            adc         pg + 1                              ; (A page starts on a 256's edge)
            sta         cp + 1
            rts

; lo = the page's first cell that isn't before the key at skey (its count, if all are); eq <> 0: it's the key itself.
; OUT: C = 0; or C = 1, .A = the error
pg_find:
            stz         lo
            stz         eq
            ldy         #PN_COUNT
            lda         (pg),Y
            sta         hi
@look:
            lda         lo
            cmp         hi
            bcs         @done
            adc         hi                                  ; (C = 0)
            lsr
            sta         mid
            jsr         cell_cmp
            bmi         @before
            bne         :+
            inc         eq                                  ; (There's one at most, and hi is it from here on)
:
            lda         mid
            sta         hi
            bra         @look

@before:
            lda         mid
            inc
            sta         lo
            bra         @look

@done:
            lda         t_err
            cmp         #1
            rts

; The page's cell .A against the key at skey.  OUT: .A = $FF, 0 or 1 (and N, Z): before it, it, after it
cell_cmp:
            jsr         cell_at
            lda         cp
            clc
            adc         skip
            sta         cp
            bcc         :+
            inc         cp + 1
:
            LDR         kp, skey
            lda         kinds
            jsr         val_cmp
            bne         @done
            lda         parts
            lsr
            bcs         @same
            MOVR        vp, cp                              ; The first parts are equal: the second
            ldx         kinds
            jsr         val_past
            MOVR        cp, vp
            MOVR        vp, kp
            ldx         kinds
            jsr         val_past
            MOVR        kp, vp
            lda         kinds + 1
            jmp         val_cmp

@same:
            lda         #0
@done:
            rts

; ****************************************************************************
; Values

; The value at cp against the one at kp, both of kind .A.  OUT: .A = $FF, 0 or 1 (and N, Z).  Nothing comes first
val_cmp:
            tax
            lda         (cp)
            cmp         #V_NONE
            beq         @none
            lda         (kp)
            cmp         #V_NONE
            beq         @after
            cpx         #KIND_NUMBER
            beq         num_cmp
            lda         (cp)                                ; Text: by its bytes, then the shorter first
            cmp         (kp)
            bcc         :+
            lda         (kp)
:
            sta         t1
            ldy         #0
:
            cpy         t1
            beq         :+
            iny
            lda         (cp),Y
            cmp         (kp),Y
            beq         :-
            bcs         @after
            bra         @before

:
            lda         (cp)
            cmp         (kp)
            beq         @same
            bcs         @after
@before:
            lda         #$FF
            rts

@none:
            lda         (kp)
            cmp         #V_NONE
            bne         @before
@same:
            lda         #0
            rts

@after:
            lda         #1
            rts

; Two numbers, at cp and kp.  Integers of up to 16 bytes, and fixed decimals of the same places with such digits, are
; compared here; the rest by the library
num_cmp:
            lda         (cp)
            cmp         #$A0
            bcs         @fixed
            lda         (kp)
            cmp         #$A0
            bcc         int_cmp
            bra         @library

@fixed:
            cmp         (kp)                                ; The same places?
            bne         @library
            cmp         #$B0
            bcc         @library
            cmp         #$C0
            bcs         @library
            ldy         #1
            lda         (cp),Y
            cmp         #$A0
            bcs         @library
            lda         (kp),Y
            cmp         #$A0
            bcs         @library
            jsr         @on                                 ; Their digits
            jsr         int_cmp
            tax
            lda         cp                                  ; (And both back)
            bne         :+
            dec         cp + 1
:
            dec         cp
            lda         kp
            bne         :+
            dec         kp + 1
:
            dec         kp
            txa
            rts

@on:
            inc         cp
            bne         :+
            inc         cp + 1
:
            inc         kp
            bne         :+
            inc         kp + 1
:
            rts

@library:
            MOVR        r0, cp
            MOVR        r1, kp
            lda         $00                                 ; (The one at cp is in the cache's bank)
            sta         r4
            stz         r4 + 1
            ldy         #4                                  ; (ARITH's CMP)
            NUMCALL     NUM_ARITH
            bcc         :+
            lda         #E_IO                               ; (Not a number: the file is damaged)
            sta         t_err
            lda         #1
:
            ora         #0
            rts

; Two integers of up to 16 bytes, at cp and kp: by sign, by their magnitude's length, then its bytes
int_cmp:
            lda         (kp)
            jsr         int_neg
            sta         t2
            lda         (cp)
            jsr         int_neg
            cmp         t2
            beq         @signs
            tax                                             ; (One of them is negative)
            bne         @before
@after:
            lda         #1
            rts

@before:
            lda         #$FF
            rts

@signs:
            lda         (kp)
            jsr         int_size
            sta         t1
            lda         (cp)
            jsr         int_size
            cmp         t1
            bne         @size
            tay
            beq         @tags
:
            lda         (cp),Y
            cmp         (kp),Y
            bne         @size
            dey
            bne         :-
            lda         #0
            rts

@size:                                                      ; (C: the magnitude at cp is the bigger)
            lda         #0
            rol
            eor         t2                                  ; (Negative: the other way about)
            bne         @after
            bra         @before

@tags:                                                      ; -64 to 63: their tags are in their order
            lda         (cp)
            cmp         (kp)
            bcc         @before
            bne         @after
            lda         #0
            rts

; An integer's tag .A: is it negative?  OUT: .A = 1 yes, 0 no
int_neg:
            cmp         #$80
            bcs         :+
            asl                                             ; ($40-$7F)
            asl
            lda         #0
            rol
            rts
:
            and         #$10                                ; ($90-$9F)
            beq         :+
            lda         #1
:
            rts

; An integer's tag .A: its magnitude's bytes, 0 for one that is its tag.  Modifies .A
int_size:
            cmp         #$80
            bcs         :+
            lda         #0
            rts
:
            and         #$0F
            inc
            rts

; vp past the value there, of kind .X.  Modifies .A, .X, .Y, t1
val_past:
            jsr         val_size
            clc
            adc         vp
            sta         vp
            bcc         :+
            inc         vp + 1
:
            rts

; .A = the bytes of the value at vp, of kind .X.  Modifies .X, .Y, t1
val_size:
            lda         (vp)
            cmp         #V_NONE
            beq         @one
            cpx         #KIND_NUMBER
            beq         @number
            inc
            rts

@one:
            lda         #1
            rts

@number:
            ldx         #1                                  ; (The integers still to come)
            ldy         #0
@tag:
            cpy         #REC_MAX                            ; (No record has more: a damaged file)
            bcs         @one
            lda         (vp),Y
            iny
            cmp         #$80
            bcc         @next
            cmp         #$A0
            bcc         @short
            cmp         #$A2
            bcc         @long
            cmp         #$C0
            bcc         @tag                                ; (Fixed decimals: their digits next)
            bne         @two
            iny                                             ; ($C0: its places first)
            iny
            bra         @tag

@two:
            cmp         #$C3                                ; (A rational, a complex number: one more)
            bcs         @one
            inx
            bra         @tag

@short:
            and         #$0F
            bra         :+

@long:
            lda         (vp),Y                              ; (Its length, then so many)
:
            sty         t1
            sec
            adc         t1
            tay
@next:
            dex
            bne         @tag
            tya
            rts

; ****************************************************************************
; Records

; The cursor's record in rec, and its columns' places in it: rc_off, a byte each, 0 for nothing.  rk its columns'
; kinds, rkn how many.  OUT: C = 0; or C = 1: .A = 0, there are no more; <> 0, the error
rec_load:
            jsr         t_cell
            bcs         @done
            lda         (cp)
            cmp         #RC_VALUES + 1
            bcc         @bad
            cmp         #REC_MAX + 1
            bcs         @bad
            tay
:
            dey
            lda         (cp),Y
            sta         rec,Y
            cpy         #0
            bne         :-
            stz         lev                                 ; Its columns
            lda         #RC_VALUES
            sta         mid
@column:
            ldx         lev
            cpx         rkn
            beq         @end
            stz         rc_off,X
            lda         mid
            cmp         rec
            bcs         @next                               ; (Those missing at the end are nothing)
            tay
            lda         rec,Y
            cmp         #V_NONE
            beq         :+
            tya
            sta         rc_off,X
:
            tya
            clc
            adc         #<rec
            sta         vp
            lda         #>rec
            adc         #0
            sta         vp + 1
            txa
            tay
            lda         (rk),Y
            tax
            jsr         val_size
            clc
            adc         mid
            bcs         @bad
            sta         mid
@next:
            inc         lev
            bra         @column

@end:
            lda         mid                                 ; (All of it, and no more)
            cmp         rec
            bne         @bad
            clc
@done:
            rts

@bad:
            lda         #E_IO
            sec
            rts

; ****************************************************************************
; The checksum: CRC-32, as zip's and Ethernet's (cr, 4 bytes, the lowest first; the caller turns its bits over)

crc_start:
            lda         #$FF
            sta         cr
            sta         cr + 1
            sta         cr + 2
            sta         cr + 3
            rts

; Byte .A added.  Modifies .A, .X
crc_add:
            CRC_ADD
            rts

.segment "RODATA2"
.macro CRC_TABLE part
            .repeat     256, I
crc_v       .set        I
            .repeat     8
            .if         crc_v & 1
crc_v       .set        ((crc_v >> 1) & $7FFFFFFF) ^ $EDB88320
            .else
crc_v       .set        (crc_v >> 1) & $7FFFFFFF
            .endif
            .endrepeat
            .byte       (crc_v >> (8 * part)) & $FF
            .endrepeat
.endmacro
crc_0:      CRC_TABLE 0
crc_1:      CRC_TABLE 1
crc_2:      CRC_TABLE 2
crc_3:      CRC_TABLE 3
