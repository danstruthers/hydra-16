; ****************************************************************************
; write.s - HyBase's second bank, its changes' part: the pages in use, the trees' cells put in and taken out, and the
; save (docs/design/plans/HYBASE.md, sections 9 and 10).  change.s, in the first bank, is what asks for them.
;
; Nothing the saved database has is written over.  A page about to change is given another number first, one that's free
; (pg_own): it stays where it is in the cache, so nothing is copied, and it's written when it's given up there, or at the
; save.  Its branch then names it by its new number, so that changes too, and so on up to the root (t_up).
;
; Two maps, a bit a page, a RAM bank each: the pages in use (now), and those this change took or let go of.
;   in use  changed
;     0       0     free
;     1       0     the saved database's
;     1       1     this change's: written over as often as it likes, and free again if it's let go of
;     0       1     the saved database's, let go of: free once this is saved
; So a save makes the second all 0, and to undo a change is to turn over the first's bits where the second's are 1.
;
; A change's errors all end the same way: it's undone, whatever it had done (db_undo).

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "hybase.inc"

.macpack longbranch

ROOM            = PAGE_SIZE - PN_SLOTS                      ; What a page has for its cells and their places
GROW            = 32                                        ; The pages the file gets at once
MAPS            = $8000                                     ; A map, in its bank
SEP_SIZE        = LAST_SIZE + 4                             ; A branch's cell

.zeropage
mp:         .res        2                                   ; A page's byte in a map (and a second place in a list)
fp:         .res        2                                   ; Bytes moved: from ...
gp:         .res        2                                   ;   to
cl:         .res        1                                   ; A cell's length
            .assert     * <= $70, error, "HyBase's zero page runs into the numbers library's"

.bss
db_map:     .res        DBS                                 ; Each database's maps: the first's bank, the second's after it (0:
                                                            ;   not made yet: it's not been changed)
db_next:    .res        DBS * 2                             ; Where in them to look for a free page from
z_at:       .res        2                                   ; A compressed file's: the byte this change takes pages from ...
z_loose:    .res        1                                   ;   and <> 0: the disk's full, and any free page will do
db_spages:  .res        DBS * 2                             ; Its file's pages as it was saved
chg:        .res        1                                   ; <> 0: something has changed since
mend:       .res        2                                   ; The end of its pages, in a map
gpages:     .res        2                                   ; The file's pages, once it's grown
gleft:      .res        1                                   ; (How many more it's to have)
gst:        .res        SR_SIZE                             ;   and the stat record that says so
opn:        .res        2                                   ; pg_own: the page as it was
pb:         .res        PAGE_SIZE                           ; A page being divided, or joined to another
cs:         .res        CELLS_MAX + 2                       ; Its cells' sizes, their places too
ntype:      .res        1                                   ; What it is: PT_*
ni:         .res        1                                   ; Where the new cell goes among them (none: $FF)
nc:         .res        2                                   ; The new cell ...
nc_n:       .res        1                                   ;   and its length
di:         .res        1
vk:         .res        1                                   ; One of its cells
total:      .res        2
diff:       .res        1
sp_at:      .res        1                                   ; The first in the second page
rleft:      .res        2                                   ; A branch's second page: its first page
sepc:       .res        SEP_SIZE                            ; What a page divided gives the branch above: a cell ...
sep_n:      .res        1                                   ;   its length (0: none)
ins:        .res        SEP_SIZE                            ; (That, as it's put in)
gone:       .res        1                                   ; t_del: <> 0, the page had nothing left
small:      .res        1                                   ;   <> 0: less than half
jc:         .res        1                                   ; join: which of a branch's pages ...
ja:         .res        2                                   ;   its number ...
jb:         .res        2                                   ;   and the next's
used:       .res        2
t_act:      .res        1                                   ; t_pages: 0, they're marked in use; <> 0, let go of
w_leaf:     .res        1                                   ;   the leaves' level
nrec:       .res        256                                 ; A record's new cell ...
nrc_off:    .res        COLS_MAX                            ;   and its columns' places in it (0: nothing)
n_key:      .res        1                                   ; <> 0: its key is skey's, not the old one's
rb_on:      .res        1                                   ; <> 0: it's rec's but for column job_col, which is lv (rb_record: a table made anew)
npos:       .res        1
nend:       .res        1
job_fit:    .res        1                                   ; An index being made (ix_slice; change.s's job)
job_has:    .res        1
job_key:    .res        KEY_MAX + 2
job_n:      .res        1
job_t:      .res        1
a_old:      .res        1                                   ; rec_apply: <> 0, there's one now (rec) ...
a_new:      .res        1                                   ;   and one there will be (nrec)
ac:         .res        1                                   ;   a column
icell:      .res        LAST_SIZE                           ;   an index's new cell ...
ic_n:       .res        1                                   ;   its length (0: none)
sk_n:       .res        1                                   ;   and the old one's (in skey)

.data
sync_fd:    .byte       $FF                                 ; The disks' ctl, kept open ($FF: not yet)
s_dctl:     .byte       "#d/0/ctl", 0
S_DISK      = 3
s_sync:     .byte       "sync"
bits:       .byte       $01, $02, $04, $08, $10, $20, $40, $80

.segment "CODE2"

; ****************************************************************************
; The pages in use

; mp = page pn's byte in the maps, .X = which bit; the first map's bank set
map_at:
            lda         pn + 1
            sta         mp + 1
            lda         pn
            and         #7
            tax
            lda         pn
            lsr         mp + 1
            ror
            lsr         mp + 1
            ror
            lsr         mp + 1
            ror
            sta         mp
            lda         mp + 1
            ora         #>MAPS
            sta         mp + 1
; The first map's bank.  Keeps .X
map_used:
            ldy         db
            lda         db_map,Y
            sta         $00
            rts

; The second's.  Keeps .X
map_mine:
            ldy         db
            lda         db_map,Y
            inc
            sta         $00
            rts

; mend = the end of the file's pages in a map.  Modifies .A, .X
map_end:
            lda         db
            asl
            tax
            lda         db_pages,X
            ora         db_pages + 1,X
            beq         @all
            lda         db_pages + 1,X
            sta         mend + 1
            lda         db_pages,X
            lsr         mend + 1
            ror
            lsr         mend + 1
            ror
            lsr         mend + 1
            ror
            sta         mend
            lda         mend + 1
            ora         #>MAPS
            sta         mend + 1
            rts

@all:                                                       ; (65536)
            stz         mend
            lda         #>MAPS + $20
            sta         mend + 1
            rts

; Both maps empty but for the headers' pages
map_clear:
            jsr         map_mine
            jsr         map_zero
            jsr         map_used
            jsr         map_zero
            lda         #%00000011
            sta         MAPS
            stz         z_loose
; A free page is looked for from the first
map_first:
            stz         z_at + 1
            lda         db
            asl
            tay
            lda         #<MAPS
            sta         db_next,Y
            lda         #>MAPS
            sta         db_next + 1,Y
            rts

map_zero:
            LDR         mp, MAPS
            ldy         #0
            tya
:
            sta         (mp),Y
            iny
            bne         :-
            inc         mp + 1
            ldx         mp + 1
            cpx         #>MAPS + $20
            bne         :-
            rts

; pn = a page that was free, and is this change's now; the file grown if there's none.  A byte of the maps is 8 pages, and 8 pages are a
; piece of a compressed file, packed again whole if one changes: so there a change takes its pages together, from pieces with half of
; theirs free, and none beside the headers, while the disk has room.  OUT: C = 0; or C = 1, .A = the error
pg_alloc:
            lda         #1
            sta         chg
            lda         db
            asl
            tax
            lda         db_next,X
            sta         mp
            lda         db_next + 1,X
            sta         mp + 1
@from:
            jsr         map_end
@byte:
            lda         mp
            cmp         mend
            lda         mp + 1
            sbc         mend + 1
            bcc         @look
            jsr         db_grow
            bcc         @from
            tax
            ldy         db
            lda         db_z,Y
            beq         @full
            lda         z_loose
            bne         @full
            inc         z_loose
            LDR         mp, MAPS
            bra         @from

@full:
            txa
            sec
            rts

@look:
            ldy         db
            lda         db_z,Y
            beq         @any
            lda         z_loose
            bne         @any
            lda         mp                                  ; (The one it takes from?)
            cmp         z_at
            bne         @piece
            lda         mp + 1
            cmp         z_at + 1
            beq         @any
@piece:
            lda         mp + 1                              ; (The headers')
            and         #$1F
            ora         mp
            beq         @next
            lda         db_map,Y
            sta         $00
            lda         (mp)
            sta         t1
            lda         db_map,Y
            inc
            sta         $00
            lda         (mp)
            ora         t1
            ldx         #8                                  ; (How many are free)
            ldy         #0
:
            lsr
            bcs         :+
            iny
:
            dex
            bne         :--
            cpy         #4
            bcc         @next
            MOVR        z_at, mp
            ldy         db
@any:
            lda         db_map,Y
            sta         $00
            lda         (mp)
            cmp         #$FF
            beq         @next
            sta         t1
            lda         db_map,Y
            inc
            sta         $00
            lda         (mp)
            ora         t1
            cmp         #$FF
            bne         @here
@next:
            inc         mp
            bne         :+
            inc         mp + 1
:
            jmp         @byte

@here:
            ldx         #$FF                                ; Its first that's 0 in both
:
            inx
            lsr
            bcs         :-
            lda         (mp)
            ora         bits,X
            sta         (mp)
            lda         db_map,Y
            sta         $00
            lda         (mp)
            ora         bits,X
            sta         (mp)
            jsr         @hint
            lda         mp + 1
            and         #$1F
            sta         pn + 1
            lda         mp
            asl
            rol         pn + 1
            asl
            rol         pn + 1
            asl
            rol         pn + 1
            sta         pn
            txa
            ora         pn
            sta         pn
            clc
            rts

@hint:
            lda         db
            asl
            tay
            lda         mp
            sta         db_next,Y
            lda         mp + 1
            sta         db_next + 1,Y
            rts

; Page pn let go of: free now if this change took it, else once it's saved.  Modifies .A, .X, .Y, mp
pg_let:
            jsr         pg_forget
            lda         #1
            sta         chg
            jsr         map_at
            lda         (mp)
            eor         bits,X
            sta         (mp)
            jsr         map_mine
            lda         (mp)
            eor         bits,X
            sta         (mp)
            and         bits,X
            bne         @left
            ldy         db                                  ; (A compressed file's change goes on where it was)
            lda         db_z,Y
            beq         :+
            lda         z_loose
            beq         @left
:
            lda         db                                  ; Free: a page is looked for from there, if it's before
            asl
            tay
            lda         mp
            cmp         db_next,Y
            lda         mp + 1
            sbc         db_next + 1,Y
            bcs         @left
            lda         mp
            sta         db_next,Y
            lda         mp + 1
            sta         db_next + 1,Y
@left:
            rts

; Page pn out of the cache, if it's there: what it has isn't wanted.  Modifies .A, .X, .Y (and slot, if it was)
pg_forget:
            jsr         pg_look
            bcs         :+
            jmp         pg_drop
:
            rts

; The file GROW pages longer, or as many as there's room for: they're written, with zeros, at its end.  (Not by its length
; alone: that leaves a hole, which HydraFS fills later by moving the file's extents after it, in more than one block: with the
; power gone between them, pages after the hole aren't where they were.)  Then its length on the disk, before anything's saved
; there (HydraFS keeps a file's length in RAM until its last close, unless it's told).  OUT: C = 0; or C = 1, .A = the error
; (E_NOSPC).  Modifies .A, .X, .Y, r0, r1, win
db_grow:
            lda         #GROW
            sta         gleft
            lda         db
            asl
            tax
            lda         db_pages,X
            sta         gpages
            lda         db_pages + 1,X
            sta         gpages + 1
            ora         gpages
            beq         @full                               ; (65536)
            ldx         #0
:
            stz         win,X
            stz         win + 256,X
            inx
            bne         :-
            lda         gpages
            ldx         gpages + 1
            ldy         db
            jsr         pg_seek
            bcs         @done
@page:
            LDR         r0, win
            LDR         r1, PAGE_SIZE
            ldy         db
            lda         db_fd,Y
            jsr         WRITE
            bcs         @stop
            cpx         #>PAGE_SIZE
            bne         @full
            inc         gpages
            bne         :+
            inc         gpages + 1
            beq         @length                             ; (65536 just)
:
            dec         gleft
            bne         @page
            bra         @length

@stop:
            cmp         #E_NOSPC
            bne         @error
@full:
            lda         gleft                               ; What there was room for will do
            cmp         #GROW
            bne         @length
            lda         #E_NOSPC
@error:
            sec
@done:
            rts

@length:
            ldx         #SR_SIZE - 1                        ; Its new length, nothing else
            lda         #$FF
:
            sta         gst,X
            dex
            bpl         :-
            stz         gst + SR_NAME
            stz         gst + SR_LENGTH
            lda         gpages
            asl
            sta         gst + SR_LENGTH + 1
            lda         gpages + 1
            rol
            sta         gst + SR_LENGTH + 2
            lda         #0
            rol
            sta         gst + SR_LENGTH + 3
            lda         gpages
            ora         gpages + 1
            bne         :+
            lda         #2                                  ; (65536 * 512)
            sta         gst + SR_LENGTH + 3
:
            LDR         r0, gst
            ldy         db
            lda         db_fd,Y
            jsr         FWSTAT
            bcs         @done
            lda         db
            asl
            tax
            lda         gpages
            sta         db_pages,X
            lda         gpages + 1
            sta         db_pages + 1,X
            clc
            rts

; ---- Pages to change

; A new page, with nothing in it: pn, at pg.  IN: .A = what it is (PT_*); its tree's tree.  OUT: C = 0; or C = 1, .A = the error
pg_new:
            pha
            jsr         pg_alloc
            bcs         pg_fail
            jsr         pg_forget                           ; (What a page of that number had)
            jsr         pg_slot
            bcs         pg_fail
            jsr         pg_link
            ldy         slot
            lda         #1
            sta         ps_dirty,Y
            pla
            sta         (pg)
            ldy         #PN_TREE
            lda         tree
            sta         (pg),Y
            lda         #0
            ldy         #PN_LEFT
            sta         (pg),Y
            iny
            sta         (pg),Y
; The page at pg without its cells
pg_empty:
            lda         #0
            ldy         #PN_COUNT
            sta         (pg),Y
            iny
            sta         (pg),Y
            iny
            sta         (pg),Y
            iny
            lda         #>PAGE_SIZE
            sta         (pg),Y
            clc
            rts

pg_fail:
            plx
            sec
            rts

; The page at pg (pn, slot: pg_get's) made this change's, if it isn't: it has a new number, pn.  OUT: C = 0; or C = 1, .A =
; the error
pg_own:
            jsr         map_at
            jsr         map_mine
            lda         (mp)
            and         bits,X
            bne         @mine
            MOVR        opn, pn
            lda         slot
            pha
            jsr         pg_alloc
            bcs         @fail
            jsr         pg_forget
            ply                                             ; Its place in the cache: the new number's
            jsr         pg_drop
            jsr         pg_link
            lda         pn
            pha
            lda         pn + 1
            pha
            MOVR        pn, opn
            jsr         pg_let
            pla
            sta         pn + 1
            pla
            sta         pn
@mine:
            ldy         slot
            lda         #1
            sta         ps_dirty,Y
            sta         chg
            jmp         pg_map

@fail:
            plx
            sec
            rts

; The cursor's page at level lev, made this change's, at pg.  OUT: C = 0, .X = lev; or C = 1, .A = the error
cu_own:
            jsr         cu_page
            bcs         @done
            jsr         pg_own
            bcs         @done
            ldx         lev
            lda         pn
            sta         cu_lo,X
            lda         pn + 1
            sta         cu_hi,X
@done:
            rts

; ****************************************************************************
; A page's cells

; The length of the cell at cp, in a page that's ntype: cl, .A.  OUT: C = 0; or C = 1, .A = E_IO.  Modifies .X, .Y, vp, t1
cell_size:
            lda         ntype
            cmp         #PT_LEAF
            bne         @parts
            lda         trec
            beq         @parts
            lda         (cp)
            sta         cl
            clc
            rts

@parts:
            MOVR        vp, cp
            ldx         kinds
            jsr         val_size
            sta         cl
            lda         parts
            lsr
            bcs         @one
            lda         cl
            clc
            adc         vp
            sta         vp
            bcc         :+
            inc         vp + 1
:
            ldx         kinds + 1
            jsr         val_size
            clc
            adc         cl
            bcs         @bad
            sta         cl
@one:
            lda         ntype
            cmp         #PT_LEAF
            beq         @ok
            lda         cl                                  ; (A branch's: and its page)
            clc
            adc         #2
            bcs         @bad
            sta         cl
@ok:
            lda         cl
            clc
            rts

@bad:
            lda         #E_IO
            sec
            rts

; Has the page at pg room for a cell of cl bytes, and its place?  OUT: C = 1 yes.  Modifies .A, .Y, t1, t2
cell_room:
            stz         t2
            ldy         #PN_COUNT
            lda         (pg),Y
            asl
            clc
            adc         #PN_SLOTS + 2
            bcc         :+
            inc         t2
            clc
:
            adc         cl
            sta         t1
            bcc         :+
            inc         t2
:
            ldy         #PN_START
            lda         (pg),Y
            cmp         t1
            iny
            lda         (pg),Y
            sbc         t2
            rts

; The cell at cp, of cl bytes, the page's last.  OUT: C = 0; or C = 1, .A = E_IO (no room: only damage brings it)
cell_app:
            jsr         cell_room
            bcs         :+
            lda         #E_IO
            sec
            rts
:
            ldy         #PN_COUNT
            lda         (pg),Y
; The cell at cp, of cl bytes, the page's cell .A.  There's room.  OUT: C = 0
cell_ins:
            asl
            sta         di
            ldy         #PN_START                           ; It goes below the others
            sec
            lda         (pg),Y
            sbc         cl
            sta         (pg),Y
            sta         gp
            iny
            lda         (pg),Y
            sbc         #0
            sta         (pg),Y
            sta         t2
            clc
            adc         pg + 1
            sta         gp + 1
            ldy         cl
:
            dey
            lda         (cp),Y
            sta         (gp),Y
            tya
            bne         :-
            jsr         places_2
            ldy         #PN_COUNT                           ; The places from there on, one further
            lda         (pg),Y
            inc
            sta         (pg),Y
            dec
            asl
            tay
@place:
            cpy         di
            beq         @here
            dey
            lda         (sl),Y
            sta         (mp),Y
            dey
            lda         (sl),Y
            sta         (mp),Y
            bra         @place

@here:
            lda         gp                                  ; (A page starts on a 256's edge)
            sta         (sl),Y
            iny
            lda         t2
            sta         (sl),Y
            clc
            rts

; mp = the page's cells' places, from the second on
places_2:
            lda         sl
            clc
            adc         #2
            sta         mp
            lda         sl + 1
            sta         mp + 1
            rts

; The page's cell .A taken out: those below it move up, so that the room is all in one place.  OUT: C = 0; or C = 1, .A = E_IO
cell_del:
            asl
            sta         di
            lsr
            jsr         cell_at
            lda         (pg)
            sta         ntype
            jsr         cell_size
            bcs         @done
            clc                                             ; Is it all in the page?
            lda         cp
            adc         cl
            sta         t1
            lda         cp + 1
            adc         #0
            sec
            sbc         pg + 1
            cmp         #>PAGE_SIZE
            bcc         @good
            bne         @bad
            lda         t1
            beq         @good
@bad:
            lda         #E_IO
            sec
@done:
            rts

@good:
            ldy         #PN_START                           ; From where they begin, to it
            lda         (pg),Y
            sta         fp
            clc
            adc         cl
            sta         gp
            sta         (pg),Y
            iny
            lda         (pg),Y
            sta         t2
            adc         #0
            sta         (pg),Y
            clc
            adc         pg + 1
            sta         gp + 1
            lda         t2
            clc
            adc         pg + 1
            sta         fp + 1
            sec
            lda         cp
            sbc         fp
            sta         t1
            lda         cp + 1
            sbc         fp + 1
            sta         t2
            jsr         move_up
            sec                                             ; The places of those that moved
            lda         cp + 1
            sbc         pg + 1
            sta         t2
            ldy         #PN_COUNT
            lda         (pg),Y
            tax
            dec
            sta         (pg),Y
            txa
            asl
            sta         t1
            ldy         #0
@place:
            cpy         t1
            beq         @out
            lda         (sl),Y
            cmp         cp
            iny
            lda         (sl),Y
            sbc         t2
            bcs         :+
            dey
            lda         (sl),Y
            adc         cl
            sta         (sl),Y
            iny
            lda         (sl),Y
            adc         #0
            sta         (sl),Y
:
            iny
            bra         @place

@out:                                                       ; Its own place out of them
            jsr         places_2
            dec         t1
            dec         t1
            ldy         di
:
            cpy         t1
            bcs         :+
            lda         (mp),Y
            sta         (sl),Y
            iny
            bra         :-
:
            clc
            rts

; The t1 + 256 * t2 bytes at fp to gp, which is after it: from the last back.  Modifies .A, .Y, fp, gp, t2
move_up:
            lda         fp + 1
            clc
            adc         t2
            sta         fp + 1
            lda         gp + 1
            clc
            adc         t2
            sta         gp + 1
            ldy         t1
            beq         @page
@byte:
            dey
            lda         (fp),Y
            sta         (gp),Y
            tya
            bne         @byte
@page:
            lda         t2
            beq         @done
            dec         t2
            dec         fp + 1
            dec         gp + 1
            ldy         #0
            bra         @byte

@done:
            rts

; The page at pg kept in pb
pb_keep:
            ldy         #0
:
            lda         (pg),Y
            sta         pb,Y
            iny
            bne         :-
            inc         pg + 1
:
            lda         (pg),Y
            sta         pb + 256,Y
            iny
            bne         :-
            dec         pg + 1
            lda         pb
            sta         ntype
            rts

; cp = cell .A of pb's, the new one among them at ni (none: ni = $FF)
vcell:
            cmp         ni
            beq         @new
            bcc         :+
            dec
:
            asl
            tay
            lda         pb + PN_SLOTS,Y
            clc
            adc         #<pb
            sta         cp
            lda         pb + PN_SLOTS + 1,Y
            adc         #>pb
            sta         cp + 1
            rts

@new:
            MOVR        cp, nc
            rts

; ****************************************************************************
; A cell put in

; The cell at nc, of nc_n bytes, whose key is skey's, put in tree tree (t_find's kinds, parts, trec): instead of the one with
; that key, if there's one.  OUT: C = 0; or C = 1, .A = the error
t_put:
            jsr         t_find
            bcs         @done
            lda         depth
            bne         @leaf
            lda         #PT_LEAF                            ; Its first
            jsr         pg_new
            bcs         @done
            jsr         nc_cell
            jsr         cell_app
            bcs         @done
            jmp         root_set

@leaf:
            dec
            sta         lev
            jsr         cu_own
            bcs         @done
            lda         cu_i,X
            sta         ni
            ldy         eq
            beq         :+
            jsr         cell_del
            bcs         @done
:
            jsr         cell_put
            bcc         t_up
@done:
            rts

; The page at level lev has its number in cu_*, and what it gave the branch above it, if it was divided, in sepc: the
; branches from there up
t_up:
            ldx         lev
            beq         @root
            dec         lev
            jsr         cu_page
            bcs         @done
            lda         sep_n                               ; The same page, and no other?  Then that's all
            bne         @own
            lda         cu_i,X
            jsr         pg_child
            ldx         lev
            lda         pn
            cmp         cu_lo + 1,X
            bne         @own
            lda         pn + 1
            cmp         cu_hi + 1,X
            beq         @ok
@own:
            jsr         cu_own
            bcs         @done
            jsr         child_set
            lda         sep_n
            beq         t_up
            sta         nc_n                                ; The second page, after it
            tay
:
            lda         sepc - 1,Y
            sta         ins - 1,Y
            dey
            bne         :-
            LDR         nc, ins
            ldx         lev
            lda         cu_i,X
            sta         ni
            jsr         cell_put
            bcc         t_up
@done:
            rts

@root:
            lda         sep_n
            beq         root_is
            lda         #PT_BRANCH                          ; The root's two: a branch over them
            jsr         pg_new
            bcs         @done
            ldy         #PN_LEFT
            lda         cu_lo
            sta         (pg),Y
            iny
            lda         cu_hi
            sta         (pg),Y
            LDR         cp, sepc
            lda         sep_n
            sta         cl
            jsr         cell_app
            bcc         root_set
            rts

@ok:
            clc
            rts

; The tree's root = the cursor's first page (root_set: pn).  OUT: C = 0
root_is:
            lda         cu_lo
            sta         pn
            lda         cu_hi
            sta         pn + 1
root_set:
            jsr         roots_at
            lda         tree
            asl
            tay
            lda         pn
            sta         (vp),Y
            iny
            lda         pn + 1
            sta         (vp),Y
            clc
            rts

nc_cell:
            MOVR        cp, nc
            lda         nc_n
            sta         cl
            rts

; The branch at pg (level lev, this change's): its page that the cursor went to has the number the cursor has now
child_set:
            ldx         lev
            lda         cu_i,X
            jsr         child_at
            ldx         lev
            lda         cu_lo + 1,X
            sta         (vp)
            ldy         #1
            lda         cu_hi + 1,X
            sta         (vp),Y
            rts

; The cell at nc, the ni'th of the page at pg (this change's): there, or in the first or the second of the two it becomes.
; OUT: C = 0, sepc and sep_n = what the branch above needs (sep_n = 0: nothing); or C = 1, .A = the error
cell_put:
            stz         sep_n
            jsr         nc_cell
            jsr         cell_room
            bcc         @divide
            lda         ni
            jmp         cell_ins

@divide:
            jsr         pb_keep
            stz         total                               ; Their sizes, and all of them
            stz         total + 1
            stz         vk
@size:
            lda         vk
            jsr         vcell
            jsr         cell_size
            jcs         @done
            ldx         vk
            adc         #2
            jcs         @bad
            sta         cs,X
            adc         total
            sta         total
            bcc         :+
            inc         total + 1
:
            inc         vk
            lda         pb + PN_COUNT
            cmp         vk
            bcs         @size
            lda         ni                                  ; The new one's the last: alone in the second page, so that
            cmp         pb + PN_COUNT                       ;   records put in in order fill their pages
            beq         @at
            ldx         #0                                  ; Else in halves, as near as can be
            stz         t1
            stz         t2
@sum:
            clc
            lda         t1
            adc         cs,X
            sta         t1
            bcc         :+
            inc         t2
:
            inx
            asl
            sta         diff
            lda         t2
            rol
            tay
            sec                                             ; Twice the first ones: more than all?  By how much
            lda         diff
            sbc         total
            sta         diff
            tya
            sbc         total + 1
            bcc         @sum
            bne         @back
            lda         diff                                ; (Without its last it's nearer?)
            cmp         cs - 1,X
            bcc         @have
@back:
            cpx         #1
            beq         @have
            dex
@have:
            txa
@at:
            sta         sp_at
            jsr         pg_empty                            ; The first page
            stz         vk
:
            jsr         @add
            bcs         @done
            lda         vk
            cmp         sp_at
            bcc         :-
            lda         ntype
            cmp         #PT_LEAF
            bne         @branch
            lda         sp_at                               ; What's between them
            dec
            jsr         vcell
            jsr         @key
            MOVR        kp, cp
            lda         sp_at
            jsr         vcell
            jsr         @key
            jsr         sep_make
            bcs         @done
            bra         @second

@bad:
            lda         #E_IO
@done:
            rts

@branch:                                                    ; A branch's: a cell of its own, whose page begins the second
            lda         sp_at
            jsr         vcell
            ldx         sp_at
            lda         cs,X
            sec
            sbc         #4
            cmp         #LAST_SIZE + 1                      ; (Damage)
            bcs         @bad
            sta         sep_n
            tay
            lda         (cp),Y
            sta         rleft
            iny
            lda         (cp),Y
            sta         rleft + 1
            dey
:
            dey
            lda         (cp),Y
            sta         sepc,Y
            tya
            bne         :-
            inc         vk
@second:
            lda         ntype
            jsr         pg_new
            bcs         @done
            lda         ntype
            cmp         #PT_LEAF
            beq         @more
            ldy         #PN_LEFT
            lda         rleft
            sta         (pg),Y
            iny
            lda         rleft + 1
            sta         (pg),Y
@more:
            lda         pb + PN_COUNT
            cmp         vk
            bcc         @all
            jsr         @add
            bcs         @done
            bra         @more

@all:
            ldx         sep_n                               ; ... and its number
            lda         pn
            sta         sepc,X
            lda         pn + 1
            sta         sepc + 1,X
            inx
            inx
            stx         sep_n
            clc
            rts

@add:                                                       ; The page's next: the vk'th
            lda         vk
            jsr         vcell
            ldx         vk
            inc         vk
            lda         cs,X
            sec
            sbc         #2
            sta         cl
            jmp         cell_app

@key:                                                       ; cp on to a record's key
            lda         trec
            beq         :+
            lda         cp
            clc
            adc         #RC_VALUES
            sta         cp
            bcc         :+
            inc         cp + 1
:
            rts

; Sepc, sep_n = the shortest key after the one at kp and not after the one at cp: a text cut short, a number whole.
; OUT: C = 0; or C = 1, .A = the error
sep_make:
            stz         sep_n
            stz         t_err
            lda         parts
            lsr
            bcs         @only
            lda         kinds
            jsr         val_cmp
            beq         @second
            ldx         kinds                               ; Two parts, the first ones differ: the second's nothing,
            jsr         sep_val                             ;   which comes before all
            ldx         sep_n
            lda         #V_NONE
            sta         sepc,X
            inc         sep_n
            bra         @done

@second:                                                    ; The first ones are equal: that, whole, and the second
            ldx         kinds
            jsr         sep_whole
            MOVR        vp, cp
            ldx         kinds
            jsr         val_past
            MOVR        cp, vp
            MOVR        vp, kp
            ldx         kinds
            jsr         val_past
            MOVR        kp, vp
            ldx         kinds + 1
            bra         :+

@only:
            ldx         kinds
:
            jsr         sep_val
@done:
            lda         t_err
            cmp         #1
            rts

; The value at cp, of kind .X, added to sepc: a text as far as it differs from kp's
sep_val:
            cpx         #KIND_NUMBER
            beq         sep_whole
            lda         (kp)                                ; (Nothing: a text with no bytes)
            cmp         #V_NONE
            bne         :+
            lda         #0
:
            sta         t1
            ldy         #0
:
            iny
            tya
            cmp         (cp)                                ; (All of it)
            bcs         :+
            cpy         t1                                  ; (Longer than kp's now)
            beq         @look
            bcs         :+
@look:
            lda         (cp),Y
            cmp         (kp),Y
            beq         :-
:
            cpy         #KEY_MAX + 1                        ; (Too long for a key: damage)
            bcs         sep_bad
            sty         t2
            ldx         sep_n
            tya
            sta         sepc,X
            ldy         #0
:
            inx
            iny
            lda         (cp),Y
            sta         sepc,X
            cpy         t2
            bne         :-
            inx
            stx         sep_n
            rts

; The value at cp, of kind .X, added to sepc whole
sep_whole:
            MOVR        vp, cp
            jsr         val_size
            cmp         #KEY_MAX + 2
            bcs         sep_bad
            sta         t2
            ldx         sep_n
            ldy         #0
:
            lda         (cp),Y
            sta         sepc,X
            inx
            iny
            cpy         t2
            bne         :-
            stx         sep_n
            rts

sep_bad:
            lda         #E_IO
            sta         t_err
            rts

; ****************************************************************************
; A cell taken out

; The cell of tree tree whose key is skey's taken out: it's there (else E_IO, a damaged file).  A page with nothing left is let
; go of, and one with less than half joined to one beside it, if they fit in one.  OUT: C = 0; or C = 1, .A = the error
t_del:
            jsr         t_find
            bcs         @done
            lda         eq
            bne         :+
            lda         #E_IO
            sec
@done:
            rts
:
            lda         depth
            dec
            sta         lev
            jsr         cu_own
            bcs         @done
            lda         cu_i,X
            jsr         cell_del
            bcs         @done
@up:                                                        ; The page at level lev, changed: what's left of it?
            jsr         cu_page
            bcs         @done
            stz         gone
            jsr         pg_used
            lda         used                                ; (Less than half: ROOM / 2 is less than 256)
            cmp         #ROOM / 2
            lda         used + 1
            sbc         #0
            lda         #0
            rol
            eor         #1
            sta         small
            ldy         #PN_COUNT
            lda         (pg),Y
            bne         @some
            lda         (pg)
            cmp         #PT_LEAF
            beq         @none
            ldy         #PN_LEFT
            lda         (pg),Y
            iny
            ora         (pg),Y
            bne         @some
@none:
            jsr         pg_let
            inc         gone
@some:
            lda         lev
            jeq         @root
            dec         lev
            jsr         cu_page
            bcs         @done
            lda         gone
            ora         small
            bne         @own
            lda         cu_i,X                              ; (As t_up: the same page, and nothing else to do)
            jsr         pg_child
            ldx         lev
            lda         pn
            cmp         cu_lo + 1,X
            bne         @own
            lda         pn + 1
            cmp         cu_hi + 1,X
            bne         @own
            clc
            rts

@own:
            jsr         cu_own
            bcs         @out
            lda         gone
            bne         @remove
            jsr         child_set
            lda         small
            beq         @up
            ldx         lev
            lda         cu_i,X
            jsr         join
            bcs         @out
            jne         @up
            ldx         lev
            lda         cu_i,X
            dec
            jsr         join
            jcc         @up
@out:
            rts

@remove:                                                    ; Its place in the branch
            ldx         lev
            lda         cu_i,X
            beq         @first
            dec
            jsr         cell_del
            jcc         @up
            rts

@first:                                                     ; (The page before the first key: the next is, now)
            ldy         #PN_COUNT
            lda         (pg),Y
            beq         @empty
            lda         #1
            jsr         pg_child
            ldy         #PN_LEFT
            lda         pn
            sta         (pg),Y
            iny
            lda         pn + 1
            sta         (pg),Y
            lda         #0
            jsr         cell_del
            bcc         @up2
            rts

@empty:
            ldy         #PN_LEFT
            sta         (pg),Y
            iny
            sta         (pg),Y
@up2:
            jmp         @up

@root:
            lda         gone
            beq         :+
            stz         pn
            stz         pn + 1
            jmp         root_set
:
            jsr         cu_page
@over:                                                      ; A branch with one page isn't needed over it
            bcs         @out
            lda         (pg)
            cmp         #PT_LEAF
            beq         @is
            ldy         #PN_COUNT
            lda         (pg),Y
            bne         @is
            ldy         #PN_LEFT
            lda         (pg),Y
            pha
            iny
            lda         (pg),Y
            pha
            jsr         pg_let
            pla
            sta         pn + 1
            pla
            sta         pn
            jsr         pg_get
            bra         @over

@is:
            jmp         root_set

; used = the bytes the page at pg uses, of its ROOM.  Modifies .A, .Y
pg_used:
            sec
            lda         #<PAGE_SIZE
            ldy         #PN_START
            sbc         (pg),Y
            sta         used
            iny
            lda         #>PAGE_SIZE
            sbc         (pg),Y
            sta         used + 1
            ldy         #PN_COUNT
            lda         (pg),Y
            asl
            adc         used
            sta         used
            bcc         :+
            inc         used + 1
:
            rts

; The .A'th page of the branch at level lev (this change's; 0 the one before its first key) and the next made one, if they fit
; in one.  OUT: C = 0, .A <> 0 (and Z): they were; or C = 1, .A = the error
join:
            sta         jc
            jsr         cu_page
            jcs         @done
            lda         jc
            jmi         @no
            ldy         #PN_COUNT
            cmp         (pg),Y
            jcs         @no
            jsr         pg_child                            ; Their numbers, and the key between them
            MOVR        ja, pn
            lda         jc
            inc
            jsr         pg_child
            MOVR        jb, pn
            lda         jc
            jsr         cell_at
            lda         #PT_BRANCH
            sta         ntype
            jsr         cell_size
            bcs         @done
            sta         sep_n
            cmp         #SEP_SIZE + 1
            bcs         @bad
            tay
:
            dey
            lda         (cp),Y
            sta         sepc,Y
            tya
            bne         :-
            MOVR        pn, ja                              ; What the two have
            jsr         pg_get
            bcs         @done
            jsr         pg_used
            MOVR        total, used
            MOVR        pn, jb
            jsr         pg_get
            bcs         @done
            jsr         pg_used
            clc
            lda         total
            adc         used
            sta         total
            lda         total + 1
            adc         used + 1
            sta         total + 1
            lda         (pg)
            cmp         #PT_LEAF
            beq         :+
            clc                                             ; (Two branches: and the key between them)
            lda         sep_n
            adc         #2
            adc         total
            sta         total
            bcc         :+
            inc         total + 1
:
            lda         #<ROOM
            cmp         total
            lda         #>ROOM
            sbc         total + 1
            bcs         @fit
@no:
            lda         #0
            clc
@done:
            rts

@bad:
            lda         #E_IO
            sec
            rts

@fit:
            jsr         pb_keep                             ; The second into the first
            jsr         pg_let
            MOVR        pn, ja
            jsr         pg_get
            bcs         @done
            jsr         pg_own
            bcs         @done
            MOVR        ja, pn
            lda         ntype
            cmp         (pg)
            bne         @bad
            cmp         #PT_LEAF
            beq         @cells
            LDR         cp, sepc
            ldx         sep_n
            stx         cl
            lda         pb + PN_LEFT
            sta         sepc - 2,X
            lda         pb + PN_LEFT + 1
            sta         sepc - 1,X
            jsr         cell_app
            bcs         @done
@cells:
            lda         #$FF
            sta         ni
            stz         vk
@cell:
            lda         vk
            cmp         pb + PN_COUNT
            bcs         @joined
            inc         vk
            jsr         vcell
            jsr         cell_size
            bcs         @done
            jsr         cell_app
            bcc         @cell
            rts

@joined:
            jsr         cu_page                             ; The branch: one page instead of two
            bcs         @done
            lda         jc
            jsr         child_at
            lda         ja
            sta         (vp)
            ldy         #1
            lda         ja + 1
            sta         (vp),Y
            lda         jc
            jsr         cell_del
            jcs         @done
            lda         #1
            clc
            rts

; ****************************************************************************
; All of a tree's pages

; Each page of tree tree marked in use (t_act = 0), or let go of, and the tree without any.  Its branches are read; its
; leaves aren't, but the first: they're all on that one's level.  OUT: C = 0; or C = 1, .A = the error (E_IO: a page that
; isn't one, or is another's too)
t_pages:
            jsr         t_first
            bcs         @done
            lda         depth
            beq         @ok
            dec
            sta         w_leaf
            beq         @only
            stz         lev
@branch:                                                    ; The branch at level lev: its page cu_i
            jsr         cu_page
            bcs         @done
            lda         (pg)
            cmp         #PT_BRANCH
            bne         @bad
            ldy         #PN_COUNT
            lda         (pg),Y
            cmp         cu_i,X
            bcc         @up
            lda         cu_i,X
            jsr         pg_child
            ldx         lev
            inx
            cpx         w_leaf
            beq         @leaf
            lda         pn                                  ; (A branch: down to it)
            sta         cu_lo,X
            lda         pn + 1
            sta         cu_hi,X
            stz         cu_i,X
            stx         lev
            bra         @branch

@leaf:
            jsr         t_page
            bcs         @done
            ldx         lev
            inc         cu_i,X
            bra         @branch

@up:                                                        ; Its pages are done: itself
            jsr         t_page
            bcs         @done
            dec         lev
            bmi         @ok
            ldx         lev
            inc         cu_i,X
            bra         @branch

@only:
            lda         cu_lo
            sta         pn
            lda         cu_hi
            sta         pn + 1
            jsr         t_page
            bcs         @done
@ok:
            lda         t_act
            beq         :+
            stz         pn
            stz         pn + 1
            jmp         root_set
:
            clc
@done:
            rts

@bad:
            lda         #E_IO
            sec
            rts

; Page pn marked, or let go of (t_act)
t_page:
            lda         t_act
            beq         :+
            jsr         pg_let
            clc
            rts
:
            lda         db                                  ; One of the file's ...
            asl
            tax
            lda         db_pages,X
            ora         db_pages + 1,X
            beq         :+
            lda         pn
            cmp         db_pages,X
            lda         pn + 1
            sbc         db_pages + 1,X
            bcs         @bad
:
            jsr         map_at                              ;   and nobody else's (nor a header)
            lda         (mp)
            and         bits,X
            bne         @bad
            lda         (mp)
            ora         bits,X
            sta         (mp)
            clc
            rts

@bad:
            lda         #E_IO
            sec
            rts

; ****************************************************************************
; Saves

; A change of database db begins: its roots are a second set from here on (view), as they were saved, and the way to its disk's
; sync is there.  OUT: C = 0; or C = 1, .A = the error
chg_start:
            stz         chg
            stz         view
            jsr         roots_at
            MOVR        fp, vp
            inc         view
            jsr         roots_copy
            jsr         pages_kept
            lda         sync_fd
            cmp         #$FF
            bne         @ok
            jsr         on_card
            bcs         @ok
            sta         s_dctl + S_DISK
            LDR         r0, s_dctl
            lda         #O_WRITE
            jsr         OPEN
            bcs         @done
            sta         sync_fd
@ok:
            clc
@done:
            rts

; The roots at fp are those of database db as view has it.  Modifies .A, .Y, vp
roots_copy:
            jsr         roots_at
            ldy         #TREES * 2 - 1
:
            lda         (fp),Y
            sta         (vp),Y
            dey
            bpl         :-
            rts

; Database db's file has the pages it has now as it's saved, and the row IDs given.  Modifies .A, .X
pages_kept:
            jsr         ids_at
:
            lda         db_ids,X
            sta         db_sids,X
            dex
            dey
            bpl         :-
            lda         db
            asl
            tax
            lda         db_pages,X
            sta         db_spages,X
            lda         db_pages + 1,X
            sta         db_spages + 1,X
            rts

; .X = the last of database db's 4 bytes, .Y = 3.  Modifies .A
ids_at:
            lda         db
            asl
            asl
            ora         #3
            tax
            ldy         #3
            rts

; Is database db on a card?  OUT: C = 0, .A = its disk's letter; C = 1: no (a RAM disk's writes go at once)
on_card:
            lda         db
            asl
            asl
            asl
            asl
            tay
            lda         db_stat + 4,Y
            cmp         #'f'
            bne         @no
            lda         db_stat + 5,Y
            cmp         #'f' + 1                            ; (0 to 9, a to f; r and s are RAM's)
            rts

@no:
            sec
            rts

; Database db saved: its changed pages, and sync; then the header that names its new roots, in the other's place, and sync: so it's
; what it was, whole, until the header's whole.  Then the roots are everyone's.  OUT: C = 0; or C = 1, .A = the error (it's to be
; undone)
db_save:
            lda         chg
            bne         :+
            clc
            rts
:
@least:                                                     ; (The first in the file, and so on: a compressed file's pieces are written once)
            ldy         #0
            ldx         #$FF
@page:
            lda         ps_dirty,Y
            beq         @next
            lda         ps_db,Y
            cmp         db
            bne         @next
            cpx         #$FF
            beq         @lower
            lda         ps_lo,Y
            cmp         ps_lo,X
            lda         ps_hi,Y
            sbc         ps_hi,X
            bcs         @next
@lower:
            tya
            tax
@next:
            iny
            cpy         cache_n
            bcc         @page
            cpx         #$FF
            beq         @pages
            stx         slot
            jsr         pg_write
            bcc         @least
            jmp         @done

@pages:
            jsr         db_sync                             ; (The last of them is only kept back: the header's write would send
            bcs         @done                               ;   it to the card, and be done though the card refused it)
            jsr         hdr_put
            bcs         @lost
            jsr         db_flush
            bcc         :+
            cmp         #E_NOSPC                            ; (No room for a compressed file's: the other one stands)
            beq         @done
            bra         @lost
:
            jsr         db_sync
            bcs         @lost
            jsr         hdr_now
            jsr         roots_at
            MOVR        fp, vp
            stz         view
            jsr         roots_copy
            inc         view
            jsr         pages_kept
            jsr         map_first                           ; The pages it let go of are free
            jsr         map_end
            jsr         map_mine
            LDR         mp, MAPS
@map:
            lda         mp
            cmp         mend
            lda         mp + 1
            sbc         mend + 1
            bcs         @clean
            lda         #0
            sta         (mp)
            inc         mp
            bne         @map
            inc         mp + 1
            bra         @map

@clean:
            stz         chg
            clc
@done:
            rts

@lost:                                                      ; Which header the card has isn't known, so nothing more is
            pha                                             ;   written until it's been opened again
            ldy         db
            lda         #RO_LOST
            sta         db_ro,Y
            pla
            sec
            rts

; What the kernel keeps back of database db's file, if that's compressed, is written: up to 4K of it (a WRITE of no bytes does it).
; An error of its earlier writes is said here, and done with.  OUT: C = 0; or C = 1, .A = the error
db_flush:
            ldx         db
            lda         db_z,X
            clc
            beq         db_flushed
            LDR         r0, s_sync
            stz         r1
            stz         r1 + 1
            lda         db_fd,X
            jsr         WRITE
; An error (C = 1, .A) of a write to a file: if the disk's full, z_loose.  Keeps .A, C
no_room:
            bcc         db_flushed
            cmp         #E_NOSPC
            bne         :+
            stz         z_loose
            inc         z_loose
:
            sec
db_flushed:
            rts

; What's written to database db's file is on its card.  OUT: C = 0; or C = 1, .A = the error
db_sync:
            jsr         db_flush
            bcs         db_flushed
            jsr         on_card
            bcs         :+
            LDR         r0, s_sync
            LDR         r1, 4
            lda         sync_fd
            jmp         WRITE
:
            clc
            rts

; A new database's file, open as database db: two headers, with no trees.  OUT: C = 0; or C = 1, .A = the error
db_new:
            lda         db
            asl
            asl
            tax
            stz         db_ids,X
            stz         db_ids + 1,X
            stz         db_ids + 2,X
            stz         db_ids + 3,X
            lda         #$FF                                ; (The first's generation is 0)
            sta         db_gen,X
            sta         db_gen + 1,X
            sta         db_gen + 2,X
            sta         db_gen + 3,X
            lda         db
            asl
            tax
            lda         #2
            sta         db_pages,X
            stz         db_pages + 1,X
            jsr         roots_at
            ldy         #TREES * 2 - 1
            lda         #0
:
            sta         (vp),Y
            dey
            bpl         :-
            jsr         hdr_put
            bcs         :+
            jsr         hdr_now
; Database db's next header written, in its place.  OUT: C = 0; or C = 1, .A = the error
hdr_put:
            jsr         hdr_make
            lda         win + PH_GEN                        ; (Page 0 if it's even, 1 if it's odd)
            and         #1
            ldx         #0
            ldy         db
            jsr         pg_seek
            bcs         :+
            LDR         r0, win
            LDR         r1, PAGE_SIZE
            ldy         db
            lda         db_fd,Y
            jsr         WRITE
            bcs         :+
            cpx         #>PAGE_SIZE
            beq         @whole
            lda         #E_IO
            sec
:
            rts

@whole:
            clc
            rts

; Win's header is the database's: its generation
hdr_now:
            lda         db
            asl
            asl
            tax
            ldy         #0
:
            lda         win + PH_GEN,Y
            sta         db_gen,X
            inx
            iny
            cpy         #4
            bne         :-
            rts

; Win = database db's next header
hdr_make:
            ldx         #0
:
            stz         win,X
            stz         win + 256,X
            inx
            bne         :-
            ldx         #HDR_MAGIC_N - 1
:
            lda         hdr_magic,X
            sta         win,X
            dex
            bpl         :-
            lda         db
            asl
            asl
            tax
            sec                                             ; (One more)
            php
            ldy         #0
:
            plp
            lda         db_gen,X
            adc         #0
            sta         win + PH_GEN,Y
            php
            inx
            iny
            cpy         #4
            bne         :-
            plp
            lda         db
            asl
            tax
            lda         db_pages,X
            sta         win + PH_PAGES
            lda         db_pages + 1,X
            sta         win + PH_PAGES + 1
            jsr         ids_at                              ; The last row ID given: with one, it's a file that a driver without links mustn't write
:
            lda         db_ids,X
            sta         win + PH_IDS,Y
            beq         :+
            lda         #2
            sta         win + PH_FORMAT
:
            dex
            dey
            bpl         :--
            jsr         roots_at
            ldy         #TREES * 2 - 1
:
            lda         (vp),Y
            sta         win + PH_ROOTS,Y
            dey
            bpl         :-
            jsr         hdr_sum
            ldx         #3
:
            lda         cr,X
            sta         win + PH_SUM,X
            dex
            bpl         :-
            rts

; What's been done to database db since it was saved is undone: its pages are free, and its file has those it had.  (Its roots as they
; were saved are there still.) The row IDs it gave are to be given again.  Modifies all but db
db_undo:
            jsr         db_flush                            ; (A compressed file's error done with, or the next change would have it)
            jsr         ids_at
:
            lda         db_sids,X
            sta         db_ids,X
            dex
            dey
            bpl         :-
            lda         chg
            bne         :+
            rts
:
            ldy         #0                                  ; Nothing of it in the cache
@page:
            lda         ps_db,Y
            cmp         db
            bne         :+
            jsr         pg_drop
:
            iny
            cpy         cache_n
            bcc         @page
            jsr         map_end                             ; The first map turned over where the second is 1
            LDR         mp, MAPS
@map:
            lda         mp
            cmp         mend
            lda         mp + 1
            sbc         mend + 1
            bcs         @roots
            jsr         map_mine
            lda         (mp)
            beq         :+
            tax
            lda         #0
            sta         (mp)
            jsr         map_used
            txa
            eor         (mp)
            sta         (mp)
:
            inc         mp
            bne         @map
            inc         mp + 1
            bra         @map

@roots:
            jsr         map_first
            lda         db
            asl
            tax
            lda         db_spages,X
            sta         db_pages,X
            lda         db_spages + 1,X
            sta         db_pages + 1,X
            stz         chg
            rts

; ****************************************************************************
; Records

; Nrec, nrc_off = rec's record with what the draft at dp has (dp + 1 = 0: with nothing new), a version later, its time now; its
; key as it was first written, or (n_key) skey's; its row ID, if its table has them, the one it had, or (a_old = 0) the next.
; Or (rb_on) rec's record as it is, but for column job_col: lv, of lv_n bytes (0: nothing).  OUT: C = 0; or C = 1, .A = E_TOOBIG, E_NOSPC
nrec_make:
            lda         rb_on
            beq         :++
            ldx         #RC_VALUES - 1
:
            lda         rec,X
            sta         nrec,X
            dex
            bne         :-
            bra         @values
:
            jsr         TIME
            MOVR        nrec + RC_TIME, r0
            MOVR        nrec + RC_TIME + 2, r1
            clc
            lda         rec + RC_VERSION
            adc         #1
            sta         nrec + RC_VERSION
            lda         rec + RC_VERSION + 1
            adc         #0
            sta         nrec + RC_VERSION + 1
@values:
            lda         #RC_VALUES
            sta         npos
            sta         nend
            stz         ac
            lda         n_key
            beq         @old
            LDR         vp, skey
            bra         @put

@column:
            ldx         ac
            stz         nrc_off,X
            lda         rb_on
            beq         :+
            cpx         job_col
            bne         @old
            jmp         @lv
:
            cpx         tb_id
            bne         :+
            jmp         @id
:
            lda         dp + 1
            beq         @old
            txa                                             ; In the draft?
            clc
            adc         #D_OFF
            tay
            lda         (dp),Y
            beq         @kept
            cmp         #V_NONE
            beq         @nothing
            clc                                             ; (From 1)
            adc         #D_VALS - 1
            bcc         :+
            clc
            adc         dp
            tax
            lda         dp + 1
            adc         #1
            bra         :++
:
            adc         dp
            tax
            lda         dp + 1
            adc         #0
:
            stx         vp
            sta         vp + 1
            bra         @put

@kept:
            lda         (dp)                                ; It isn't: as it was, unless it's a whole new one
            and         #DR_WHOLE
            beq         @old
            ldx         ac
            bne         @nothing                            ; (Its key's not in it, ever)
@old:
            ldx         ac
            lda         rc_off,X
            beq         @nothing
            clc
            adc         #<rec
            sta         vp
            lda         #>rec
            adc         #0
            sta         vp + 1
@put:
            ldx         ac
            lda         tb_kind,X
            tax
            jsr         val_size
            sta         t2
            ldx         ac                                  ; (A key, or a value in a column with an index?)
            lda         tb_tree,X
            beq         :+
            jsr         key_most
            cmp         t2
            bcc         @big
:
@fits:
            clc
            lda         npos
            tax
            adc         t2
            bcs         @big
            cmp         #REC_MAX + 1
            bcs         @big
            sta         npos
            sta         nend
            txa
            ldy         ac
            sta         nrc_off,Y
            ldy         #0
:
            lda         (vp),Y
            sta         nrec,X
            inx
            iny
            cpy         t2
            bne         :-
            bra         @next

@nothing:
            ldx         npos                                ; (Room or not: those at the end aren't kept)
            cpx         #REC_MAX
            bcs         @next
            lda         #V_NONE
            sta         nrec,X
            inc         npos
@next:
            inc         ac
            lda         ac
            cmp         tb_n
            bcs         :+
            jmp         @column
:
            lda         nend
            sta         nrec
            clc
@done:
            rts

@lv:
            LDR         vp, lv
            ldy         lv_n
            sty         t2
            bne         :+
            jmp         @nothing
:
            jmp         @fits

@id:
            lda         a_old
            beq         :+
            jmp         @old
:
            jsr         id_next
            bcs         @done
            LDR         vp, lv
            jmp         @put

@big:
            lda         #E_TOOBIG
            sec
            rts

; The table's record rec (a_old: there's one) made nrec (a_new: there'll be one): in its indexes, and the table.  OUT: C = 0;
; or C = 1, .A = the error
rec_apply:
            stz         ac
@column:
            inc         ac
            ldx         ac
            cpx         tb_n
            jcs         @table
            lda         tb_tree,X
            beq         @column
            jsr         col_tree
            stz         ic_n                                ; Its new cell ...
            ldx         ac
            lda         a_new
            beq         :+
            ldy         nrc_off,X
            beq         :+
            LDR         vp, nrec
            jsr         ix_cell
            sta         ic_n
            tay
@keep:
            lda         skey - 1,Y
            sta         icell - 1,Y
            dey
            bne         @keep
:
            ldx         ac                                  ;   and its old one
            lda         a_old
            beq         @put
            ldy         rc_off,X
            beq         @put
            LDR         vp, rec
            jsr         ix_cell
            sta         sk_n
            cmp         ic_n                                ; The same: as it is
            bne         @del
            tay
:
            lda         skey - 1,Y
            cmp         icell - 1,Y
            bne         @del
            dey
            bne         :-
            bra         @column

@del:
            jsr         t_del                               ; (First: the new one can be its equal, 1/2 for 0.5)
            bcs         @done
@put:
            ldy         ic_n
            beq         @column
            sty         nc_n
:
            lda         icell - 1,Y
            sta         skey - 1,Y
            dey
            bne         :-
            LDR         nc, icell
            jsr         t_put
            jcc         @column
@done:
            rts

@table:
            jsr         table_tree
            lda         a_old
            beq         @new
            LDR         vp, rec + RC_VALUES                 ; Another key: the old one's out
            jsr         key_cell
            lda         a_new
            beq         @out
:
            lda         nrec + RC_VALUES - 1,Y
            cmp         skey - 1,Y
            bne         @out
            dey
            bne         :-
            bra         @new

@out:
            jsr         t_del
            bcs         @done
@new:
            lda         a_new
            beq         @ok
            LDR         vp, nrec + RC_VALUES
            jsr         key_cell
            LDR         nc, nrec
            lda         nrec
            sta         nc_n
            jsr         t_put
            bcs         @done
            lda         a_old                               ; (A new one: its row ID is given)
            bne         @ok
            lda         tb_id
            bmi         @ok
            jsr         id_took
@ok:
            clc
            rts
.assert NONE & $80, error, "rec_apply: a table with no row IDs"

; .A = the most bytes a key, or a value with an index, has in column .X: a text's length is one more
key_most:
            lda         tb_kind,X
            cmp         #KIND_NUMBER
            beq         :+
            lda         #KEY_MAX + 1
            rts
:
            lda         #KEY_MAX
            rts

; Skey = the table's key at vp.  OUT: .Y = its length
key_cell:
            ldx         tb_kind
            jsr         val_size
            tay
            pha
:
            dey
            lda         (vp),Y
            sta         skey,Y
            tya
            bne         :-
            ply
            rts

; Skey = column .X's index's cell for the record at vp, the column's value .Y in it: the value, then the key.  OUT: .A = its
; length
ix_cell:
            MOVR        gp, vp
            jsr         :+                                  ; (vp = the value's)
            lda         tb_kind,X
            tax
            jsr         val_size
            sta         t2
            tay
@value:
            dey
            lda         (vp),Y
            sta         skey,Y
            tya
            bne         @value
            ldy         #RC_VALUES
            jsr         :+
            ldx         tb_kind
            jsr         val_size
            sta         t1
            ldx         t2
            ldy         #0
@key:
            lda         (vp),Y
            sta         skey,X
            inx
            iny
            cpy         t1
            bne         @key
            txa
            rts
:
            tya
            clc
            adc         gp
            sta         vp
            lda         gp + 1
            adc         #0
            sta         vp + 1
            rts

; Some more of the job (job_kind).  A table made anew: rb_record has each of its records.  Else column col's index, whose tree (tb_tree) isn't
; in the design yet: looked at, if each of the table's records'
; value has room in one (job_fit <> 0), or put in it.  From the first, or (job_has <> 0) from the one whose key is job_key.  OUT: C = 0:
; that was the last; or C = 1, .A = E_AGAIN: there are more; or the error (E_TOOBIG: a value too long for one)
ix_slice:
            stz         job_n
            jsr         TICKS
            sta         job_t
            jsr         table_tree
            lda         job_has
            bne         @on
            jsr         t_first
            bra         @record

@on:
            ldy         #KEY_MAX + 1
:
            lda         job_key,Y
            sta         skey,Y
            dey
            bpl         :-
            jsr         t_find
@record:
            bcs         @failed
            jsr         rec_load
            bcc         :+
            jmp         @end
:
            lda         job_n                               ; (One at least)
            beq         :+
            jsr         TICKS
            sec
            sbc         job_t
            cmp         #IX_TICKS
            bcs         @part
:
            inc         job_n
            lda         job_kind
            beq         :+
            jmp         @anew
:
            ldx         col
            ldy         rc_off,X
            beq         @next
            jsr         ix_keep                             ; (The table's place, while the index's is used)
            ldx         col
            jsr         col_tree
            ldx         col
            ldy         rc_off,X
            LDR         vp, rec
            jsr         ix_cell
            sta         nc_n
            ldx         col
            jsr         key_most
            cmp         t2                                  ; (ix_cell's: the value's bytes)
            bcc         @big
            lda         job_fit
            bne         :+
            LDR         nc, skey
            jsr         t_put
            bcs         @failed
:
            jsr         ix_rest
            jsr         table_tree
@next:
            jsr         t_next
            bra         @record

@failed:
            rts

@part: ; This one's the next to be done
            LDR         vp, rec + RC_VALUES
            jsr         key_cell
:
            lda         skey - 1,Y
            sta         job_key - 1,Y
            dey
            bne         :-
            lda         #1
            sta         job_has
            lda         #E_AGAIN
            sec
            rts

@end:
            cmp         #1                                  ; (.A = 0: that was the last)
@done:
            rts

@anew:
            jsr         ix_keep
            jsr         rb_record
            bcs         @done
            jsr         ix_rest
            jsr         table_tree
            jmp         @next

@big:
            lda         #E_TOOBIG
            sec
            rts
