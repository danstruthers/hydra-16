; ****************************************************************************
; hfs/names.s - looking through directories: the entries, a block of them at a time; and the names' index, so a name
; is found in a big directory (or found not to be there) without looking through it.  Part of hfs.s.
;
; The index of a directory is a hash of two bytes for each of its entries, in their order (0 0: a free one), in one
; of this task's RAM banks: the low bytes from $8000, the high ones from $9000.  Up to HFS_IX_SLOTS directories have
; one, those last looked in, each in a bank of its own: a directory of HFS_IX_MIN entries or more gets it as it's
; first looked through, as far as that goes (HFS_IXNL and HFS_IXNH: the entries it has so far, from the first), and the
; next search goes on from there.  Past HFS_IX_MAX entries a directory is looked through.  A hash that's alike is only
; a place to look: the name on the disk is the one compared, always.
;   A create, a remove and a rename put the entry's new hash in; what can change a directory otherwise (a format, a
; disk started again or stopped), or one of those that failed on its way (HFS_IXCHG), forgets the disk's.  The banks are
; taken as they're wanted, from the highest module down, and all given back when a RAM disk is started (hfs_ix_free:
; its banks are this task's too).  With none to be had there's no index, and everything works as it does with one.

.segment "CODE2"

HFS_SCAN_USED       = 1         ; HFS_DIR_SCAN: an entry in use
HFS_SCAN_NAME       = $80       ;   the entry named by the path element at HFS_ELEM

; Look through the directory whose entry is at HFS_FP (its place: HFS_LOC) for an entry: HFS_SCAN says which.  For a
; name, HFS_LEN = its length, and HFS_ELEM moves past it.
; OUT: C = 0: there is one; a name's: HFS_NLOC = where it is, SD_POS = its offset in the directory, HFS_PTR -> it (in
;      the cache); or C = 1, .A = E_NOENT (none; HFS_FREE_AT: a free one), E_NAMETOOLONG (too long a name) or a card
;      error
HFS_DIR_SCAN:
            bit         HFS_SCAN
            bpl         @open
            ldy         HFS_ELEM                            ; How long the element is
            ldx         #0
:
            lda         (HFS_NM),Y
            beq         :+
            cmp         #'/'
            beq         :+
            iny
            inx
            cpx         #HFS_NAME_MAX + 1
            bne         :-
            lda         #E_NAMETOOLONG                      ; Longer than a name can be
            sec
            rts
:
            stx         HFS_LEN
            sty         HFS_ELEM                            ; (Past it: HFS_NAME_EQ works back from here)

@open:
            lda         #$FF                                ; (No free entry seen yet)
            sta         HFS_FREEP + 3
            jsr         HFS_IX_OPEN                         ; Its index, if it's big enough for one
            bcc         :+
            jsr         HFS_DIR_FIRST                       ; None: from its first entry
            bra         @look
:
            stz         HFS_IXI
            stz         HFS_IXI + 1
            bit         HFS_SCAN
            bmi         :+
            jsr         HFS_IX_USED                         ; One in use, of those the index has?
            bcs         @rest
            rts
:
            jsr         HFS_IX_ELEM                         ; The name's hash, among those the index has

@known:
            jsr         HFS_IX_FIND
            bcs         @rest
            jsr         HFS_IX_POS
            jsr         HFS_DIR_AT
            bcs         @done
            jsr         HFS_NAME_EQ
            bcc         @found
            inc         HFS_IXI                             ; (Another name's: the next one)
            bne         @known
            inc         HFS_IXI + 1
            bra         @known

@rest:
            ldx         HFS_IXS                             ; The entries after those
            lda         HFS_IXNL,X
            sta         HFS_IXI
            lda         HFS_IXNH,X
            sta         HFS_IXI + 1
            jsr         HFS_IX_POS
            jsr         HFS_DIR_AT

@look:
            bcs         @done

@entry:
            bit         HFS_IXS                             ; (Into the index, if there is one)
            bmi         :+
            jsr         HFS_IX_ENTRY
:
            lda         (HFS_PTR)                           ; (Free: a 0 first byte)
            beq         @free
            bit         HFS_SCAN
            bpl         @used                               ; (HFS_SCAN_USED)
            jsr         HFS_NAME_EQ
            bcc         @found

@next:
            jsr         HFS_DIR_NEXT
            bcc         @entry

@done:
            rts

@free:
            lda         HFS_FREEP + 3                       ; The first one: noted, for a create
            cmp         #$FF
            bne         @next
            ldx         #3
:
            lda         SD_POS,X
            sta         HFS_FREEP,X
            dex
            bpl         :-
            bra         @next

@used:
            clc
            rts

@found:                                                     ; HFS_NLOC = where it is

; HFS_NLOC = the place of the entry at SD_POS in its directory, its block at SD_LBA: the block, and the index in it.
; OUT: C = 0.  Modifies: .A, .X
HFS_NLOC_AT:
            ldx         #3
:
            lda         SD_LBA,X
            sta         HFS_NLOC,X
            dex
            bpl         :-
            jsr         HFS_POS_IDX
            sta         HFS_NLOC + 4
            clc
            rts

; .A = the index in its block of the entry at SD_POS (0-7)
HFS_POS_IDX:
            lda         SD_POS + 1
            and         #1
            sta         SD_TMP
            lda         SD_POS
            asl
            rol         SD_TMP
            asl
            rol         SD_TMP
            lda         SD_TMP
            rts

; ---- A directory's entries, one after another: the directory's entry at HFS_FP, SD_POS = the offset of the one
; wanted.  OUT: C = 0: HFS_PTR -> it, in the cache; or C = 1, .A = E_NOENT (past the last) or a card error.  Modify:
; .A, .X, .Y

; The first entry
HFS_DIR_FIRST:
            stz         SD_POS
            stz         SD_POS + 1
            stz         SD_POS + 2
            stz         SD_POS + 3

; The entry at SD_POS, wherever that is
HFS_DIR_AT:
            jsr         HFS_AT_END
            bcs         HFS_DIR_LAST
            jsr         HFS_FILE_BLOCK
            bcs         HFS_DIR_DONE
HFS_DIR_LOAD:
            jsr         HFS_LOAD
            bcs         HFS_DIR_DONE
HFS_DIR_PTR:
            lda         SD_POS + 1                          ; HFS_PTR = the cache + the offset in its block
            and         #1
            tax
            lda         SD_CACHE
            clc
            adc         SD_POS
            sta         HFS_PTR
            txa
            adc         SD_CACHE + 1
            sta         HFS_PTR + 1
            clc
HFS_DIR_DONE:
            rts

HFS_DIR_LAST:
            lda         #E_NOENT
            sec
            rts

; The entry after the one HFS_DIR_AT or this gave last: SD_POS up to it, then HFS_DIR_ON's
HFS_DIR_NEXT:
            jsr         HFS_DIR_UP

; The entry at SD_POS, which HFS_DIR_UP has just moved up: mostly in the block that's in the cache, else the next
; block of the cluster, else wherever the directory's extents say.  (Nothing else has used the cache, SD_LBA or
; HFS_SUB since the last one)
HFS_DIR_ON:
            jsr         HFS_AT_END
            bcs         HFS_DIR_LAST
            lda         SD_POS + 1
            and         #1
            ora         SD_POS
            bne         HFS_DIR_PTR
            lda         HFS_SUB
            inc         a
            cmp         HFS_CBLK
            bcs         HFS_DIR_AT
            sta         HFS_SUB
            inc         SD_LBA
            bne         HFS_DIR_LOAD
            inc         SD_LBA + 1
            bne         HFS_DIR_LOAD
            inc         SD_LBA + 2
            bne         HFS_DIR_LOAD
            inc         SD_LBA + 3
            bra         HFS_DIR_LOAD

; SD_POS on to the next entry.  Modifies: .A
HFS_DIR_UP:
            lda         SD_POS
            clc
            adc         #HFS_ENTRY_SIZE
            sta         SD_POS
            bcc         :+
            inc         SD_POS + 1
            bne         :+
            inc         SD_POS + 2
            bne         :+
            inc         SD_POS + 3
:
            rts

; A free entry in the directory HFS_DIR_SCAN has just looked through for a name that isn't there: the first.
; OUT: C = 0: SD_POS = its offset; or C = 1: none.  Modifies: .A, .X
HFS_FREE_AT:
            ldx         HFS_IXS
            bmi         @seen
            lda         HFS_IXFH,X                          ; The index's first ...
            cmp         #$FF
            beq         @seen
            sta         HFS_IXI + 1
            lda         HFS_IXFL,X
            sta         HFS_IXI
            jsr         HFS_IX_POS
            clc
            rts

@seen:
            lda         HFS_FREEP + 3                       ;   ... or the first seen
            cmp         #$FF
            beq         @none
            ldx         #3
:
            lda         HFS_FREEP,X
            sta         SD_POS,X
            dex
            bpl         :-
            clc
            rts

@none:
            sec
            rts

; ****************************************************************************
; The index

; The index of the directory whose entry is at HFS_LOC on disk HFS_CARD.  OUT: C = 0: .X and HFS_IXS = its slot; or
; C = 1: it has none, HFS_IXS = $FF.  Modifies: .A, .Y
HFS_IX_LOOK:
            ldx         #HFS_IX_SLOTS - 1
@slot:
            lda         HFS_IXD,X
            cmp         HFS_CARD
            bne         @next
            lda         HFS_IXL0,X
            cmp         HFS_LOC
            bne         @next
            lda         HFS_IXL1,X
            cmp         HFS_LOC + 1
            bne         @next
            lda         HFS_IXL2,X
            cmp         HFS_LOC + 2
            bne         @next
            lda         HFS_IXL3,X
            cmp         HFS_LOC + 3
            bne         @next
            lda         HFS_IXL4,X
            cmp         HFS_LOC + 4
            beq         HFS_IX_NOW
@next:
            dex
            bpl         @slot
            stx         HFS_IXS                             ; ($FF)
            sec
            rts

; Slot .X used now: HFS_IXS = it, its age 0 and the others' up
HFS_IX_NOW:
            stx         HFS_IXS
            ldy         #HFS_IX_SLOTS - 1
:
            lda         HFS_IXA,Y
            inc         a
            beq         :+                                  ; (255 at most)
            sta         HFS_IXA,Y
:
            dey
            bpl         :--
            stz         HFS_IXA,X
            clc
            rts

; The index of the directory whose entry is at HFS_FP, and at HFS_LOC on disk HFS_CARD: its own, or a new one with no
; entry in it yet, if it's a directory of HFS_IX_MIN entries or more and not the ROM disk's.  OUT: as HFS_IX_LOOK's.  Modifies: .A, .Y
HFS_IX_OPEN:
            jsr         HFS_IX_LOOK
            bcs         :+
            rts
:
            lda         HFS_CARD                            ; (Not the ROM disk's: read quickly, and never changed, so
            cmp         #DISK_X                             ;   the walk cache keeps its names)
            beq         @none
            ldy         #HFS_E_SIZE + 3                     ; Big enough?
            lda         (HFS_FP),Y
            dey
            ora         (HFS_FP),Y
            bne         @big
            dey
            lda         (HFS_FP),Y
            cmp         #>(HFS_IX_MIN * HFS_ENTRY_SIZE)
            bcs         @big
@none:
            lda         #$FF
            sta         HFS_IXS
            sec
            rts

@big:
            ldx         #HFS_IX_SLOTS - 1                   ; A slot with a bank and no directory ...
:
            lda         HFS_IXB,X
            cmp         #$FF
            beq         :+
            lda         HFS_IXD,X
            cmp         #$FF
            beq         @take
:
            dex
            bpl         :--
            ldx         #HFS_IX_SLOTS - 1                   ;   else one with no bank, if there's a bank to be had ...
:
            lda         HFS_IXB,X
            cmp         #$FF
            beq         @bank
            dex
            bpl         :-
@old:
            ldy         #$FF                                ;   else the one not used for longest
            ldx         #HFS_IX_SLOTS - 1
:
            lda         HFS_IXB,X
            cmp         #$FF
            beq         :++
            cpy         #$FF
            beq         :+
            lda         HFS_IXA,Y
            cmp         HFS_IXA,X
            bcs         :++
:
            txa
            tay
:
            dex
            bpl         :---
            tya
            tax
            bmi         @none
@take:
            stz         HFS_IXNL,X                          ; No entry in it yet, and so no free one
            stz         HFS_IXNH,X
            lda         #$FF
            sta         HFS_IXFL,X
            sta         HFS_IXFH,X
            lda         HFS_CARD
            sta         HFS_IXD,X
            lda         HFS_LOC
            sta         HFS_IXL0,X
            lda         HFS_LOC + 1
            sta         HFS_IXL1,X
            lda         HFS_LOC + 2
            sta         HFS_IXL2,X
            lda         HFS_LOC + 3
            sta         HFS_IXL3,X
            lda         HFS_LOC + 4
            sta         HFS_IXL4,X
            jmp         HFS_IX_NOW

@bank:
            stx         HFS_IXS                             ; A bank: from the highest module that has one
            lda         #$E0
:
            pha
            tax
            ora         #$0F
            tay
            lda         #1
            jsr         BANKS_ALLOC_IN
            bcc         :+
            pla
            sec
            sbc         #$10
            bcs         :-
            bra         @old

:
            plx
            ldx         HFS_IXS
            sta         HFS_IXB,X
            bra         @take

; Every index forgotten, and the banks given back.  (storage.s, as it starts a RAM disk: FAR2; and at the start, none)
; OUT: C = 0.  Modifies: .A, .X, .Y
hfs_ix_free:
            ldy         #HFS_IX_SLOTS - 1
@slot:
            lda         HFS_IXB,Y
            cmp         #$FF
            beq         :+
            phy
            ldx         #1
            jsr         BANKS_FREE
            ply
:
            lda         #$FF
            sta         HFS_IXB,Y
            sta         HFS_IXD,Y
            dey
            bpl         @slot
            clc
            rts

; What's kept of disk .A's directories between requests forgotten: the walk cache's names and entries, the indexes,
; and where the open ones' listings were.  Modifies: .A, .X
HFS_NAMES_FORGET:
            pha
            jsr         HFS_IX_FORGET
            pla

; ... but the indexes, which a create, a remove or a rename has put right
HFS_NAMES_CHANGED:
            pha
            jsr         HFS_WC_FORGET
            pla
            ldx         #HFS_MAX_OPEN - 1
:
            cmp         HFS_H_CARD,X
            bne         :+
            stz         HFS_H_LRECL,X
            stz         HFS_H_LRECH,X
:
            dex
            bpl         :--
            rts

; Disk .A's indexes forgotten (their banks kept).  Modifies: .X
HFS_IX_FORGET:
            ldx         #HFS_IX_SLOTS - 1
:
            cmp         HFS_IXD,X
            bne         :+
            pha
            lda         #$FF
            sta         HFS_IXD,X
            pla
:
            dex
            bpl         :--
            rts

; HFS_IXH = the hash of the path element at HFS_ELEM (HFS_DIR_SCAN's: HFS_LEN characters before it) ...
HFS_IX_ELEM:
            sec
            lda         HFS_ELEM
            sbc         HFS_LEN
            clc
            adc         HFS_NM
            sta         HFS_XP
            lda         HFS_NM + 1
            adc         #0
            sta         HFS_XP + 1
            ldx         HFS_LEN
            bra         HFS_IX_HASH

; ... or of the entry at .A (low) and .Y: its name's, or 0 0 for a free one.  Modify: .A, .X, .Y, HFS_XP
HFS_IX_NAME:
            sta         HFS_XP
            sty         HFS_XP + 1
            ldx         #HFS_NAME_MAX + 1

; The name at HFS_XP, .X characters at most, to its 0
HFS_IX_HASH:
            stz         HFS_IXH
            stz         HFS_IXH + 1
            lda         (HFS_XP)
            beq         @free
            ldy         #0
@char:
            lda         (HFS_XP),Y
            beq         @end
            eor         HFS_IXH                             ; t = (low ^ the character) * 5
            sta         HFS_IXH
            asl
            asl
            clc
            adc         HFS_IXH
            sta         HFS_IXH
            lda         HFS_IXH + 1                         ; high = high rolled left + t; low = high ^ t
            asl
            adc         #0
            clc
            adc         HFS_IXH
            sta         HFS_IXH + 1
            eor         HFS_IXH
            sta         HFS_IXH
            iny
            dex
            bne         @char
@end:
            lda         HFS_IXH + 1                         ; (Never 0 0)
            ora         #$80
            sta         HFS_IXH + 1
@free:
            rts

; Slot HFS_IXS's bank in the window, HFS_XP -> its byte (low) for entry HFS_IXI; and back (HFS_IX_OUT: keeps .A, C).
; Modifies: .A, .X
HFS_IX_IN:
            lda         RAM_BANK
            sta         HFS_IXW
            ldx         HFS_IXS
            lda         HFS_IXB,X
            sta         RAM_BANK
            lda         HFS_IXI
            sta         HFS_XP
            lda         HFS_IXI + 1
            ora         #>BANK_WINDOW
            sta         HFS_XP + 1
            rts

HFS_IX_OUT:
            pha
            lda         HFS_IXW
            sta         RAM_BANK
            pla
            rts

; The first entry from HFS_IXI on, in slot HFS_IXS, whose hash is HFS_IXH.  OUT: C = 0, HFS_IXI = it; or C = 1: none
; Modifies: .A, .X, .Y, HFS_XP
HFS_IX_FIND:
            jsr         HFS_IX_IN
            stz         HFS_XP                              ; (.Y: the entry's low byte)
            ldy         HFS_IXI
@page:
            lda         HFS_IXI + 1                         ; HFS_IXE: this page's last + 1, or 0: a whole one
            cmp         HFS_IXNH,X
            bcc         @whole
            bne         @none
            tya
            cmp         HFS_IXNL,X
            bcs         @none
            lda         HFS_IXNL,X
            bra         :+
@whole:
            lda         #0
:
            sta         HFS_IXE
            lda         HFS_IXH
@entry:
            cmp         (HFS_XP),Y
            beq         @low
@no:
            iny
            cpy         HFS_IXE
            bne         @entry
            cpy         #0
            bne         @none
            inc         HFS_XP + 1
            inc         HFS_IXI + 1
            bra         @page

@low:
            lda         HFS_XP + 1                          ; The high byte too?
            ora         #$10
            sta         HFS_XP + 1
            lda         (HFS_XP),Y
            cmp         HFS_IXH + 1
            beq         @found
            lda         HFS_XP + 1
            and         #$EF
            sta         HFS_XP + 1
            lda         HFS_IXH
            bra         @no

@found:
            sty         HFS_IXI
            clc
            bra         HFS_IX_OUT

@none:
            sec
            bra         HFS_IX_OUT

; Is one of the entries slot HFS_IXS has in use?  OUT: C = 0: yes.  Modifies: .A, .X, .Y, HFS_XP
HFS_IX_USED:
            jsr         HFS_IX_IN
            lda         HFS_IXNL,X
            sta         HFS_IXE
            lda         HFS_IXNH,X
            tax                                             ; .X = the whole pages, then HFS_IXE more
            lda         #>BANK_WINDOW + $10                 ; (The high bytes: 0 only for a free one)
            sta         HFS_XP + 1
            stz         HFS_XP
            ldy         #0
@page:
            txa
            beq         @last
:
            lda         (HFS_XP),Y
            bne         @used
            iny
            bne         :-
            inc         HFS_XP + 1
            dex
            bra         @page

@last:
            cpy         HFS_IXE
            beq         @none
            lda         (HFS_XP),Y
            bne         @used
            iny
            bra         @last

@used:
            clc
            jmp         HFS_IX_OUT

@none:
            sec
            jmp         HFS_IX_OUT

; SD_POS = entry HFS_IXI's offset in its directory (* 64).  Modifies: .A
HFS_IX_POS:
            stz         SD_POS
            stz         SD_POS + 3
            lda         HFS_IXI
            sta         SD_POS + 1
            lda         HFS_IXI + 1
            lsr
            ror         SD_POS + 1
            ror         SD_POS
            lsr
            ror         SD_POS + 1
            ror         SD_POS
            sta         SD_POS + 2
            rts

; HFS_IXI = the entry at SD_POS (/ 64), or $FFFF: one past any index.  Modifies: .A
HFS_IX_AT:
            lda         SD_POS + 3
            bne         @far
            lda         SD_POS + 2
            cmp         #$40
            bcs         @far
            sta         HFS_IXI + 1
            lda         SD_POS + 1
            sta         HFS_IXI
            lda         SD_POS
            asl
            rol         HFS_IXI
            rol         HFS_IXI + 1
            asl
            rol         HFS_IXI
            rol         HFS_IXI + 1
            rts

@far:
            lda         #$FF
            sta         HFS_IXI
            sta         HFS_IXI + 1
            rts

; The entry at HFS_PTR, at SD_POS in its directory, into slot HFS_IXS if it's the next one the index wants (it is,
; but past HFS_IX_MAX).  Modifies: .A, .X, .Y, HFS_XP, HFS_IXI
HFS_IX_ENTRY:
            lda         HFS_PTR
            ldy         HFS_PTR + 1
            jsr         HFS_IX_NAME
            jsr         HFS_IX_AT

; Entry HFS_IXI's hash in slot HFS_IXS is HFS_IXH now (0 0: it's free): one the index has, or the next; one further
; on, nothing.  Modifies: .A, .X, .Y, HFS_XP, HFS_IXI
HFS_IX_PUT:
            ldx         HFS_IXS
            bmi         @done                               ; (No index)
            lda         HFS_IXI + 1
            cmp         #>HFS_IX_MAX
            bcs         @done
            lda         HFS_IXNL,X                          ; Is it past the next one?
            cmp         HFS_IXI
            lda         HFS_IXNH,X
            sbc         HFS_IXI + 1
            bcc         @done
            jsr         HFS_IX_IN
            lda         HFS_IXH
            sta         (HFS_XP)
            lda         HFS_XP + 1
            ora         #$10
            sta         HFS_XP + 1
            lda         HFS_IXH + 1
            sta         (HFS_XP)
            jsr         HFS_IX_OUT
            lda         HFS_IXI                             ; The next one: one more
            cmp         HFS_IXNL,X
            bne         :+
            lda         HFS_IXI + 1
            cmp         HFS_IXNH,X
            bne         :+
            inc         HFS_IXNL,X
            bne         :+
            inc         HFS_IXNH,X
:
            lda         HFS_IXH + 1
            bne         @used
            lda         HFS_IXI                             ; A free one: the first, if it's before that
            cmp         HFS_IXFL,X
            lda         HFS_IXI + 1
            sbc         HFS_IXFH,X
            bcs         @done
@first:
            lda         HFS_IXI
            sta         HFS_IXFL,X
            lda         HFS_IXI + 1
            sta         HFS_IXFH,X
@done:
            rts

@used:
            lda         HFS_IXI                             ; One in use now: if it was the first free one,
            cmp         HFS_IXFL,X                          ;   that's the next free one after it
            bne         @done
            lda         HFS_IXI + 1
            cmp         HFS_IXFH,X
            bne         @done
            stz         HFS_IXH
            stz         HFS_IXH + 1
            jsr         HFS_IX_FIND
            ldx         HFS_IXS
            bcc         @first
            lda         #$FF
            sta         HFS_IXFL,X
            sta         HFS_IXFH,X
            rts

; Which entry of slot HFS_IXS's directory (its entry at HFS_FP) is the one at HFS_NLOC, its name's hash HFS_IXH?
; OUT: C = 0: HFS_IXI = it; or C = 1: none the index has, or a card error (and the disk's indexes forgotten), or no
; index.  Modifies: .A, .X, .Y, HFS_XP, SD_POS
HFS_IX_WHERE:
            lda         HFS_IXS
            bmi         @none
            stz         HFS_IXI
            stz         HFS_IXI + 1
@look:
            jsr         HFS_IX_FIND
            bcs         @done
            jsr         HFS_IX_POS
            jsr         HFS_FILE_BLOCK
            bcs         @error
            jsr         HFS_POS_IDX                         ; The same index in its block ...
            cmp         HFS_NLOC + 4
            bne         @next
            ldx         #3                                  ;   and the same block?
:
            lda         SD_LBA,X
            cmp         HFS_NLOC,X
            bne         @next
            dex
            bpl         :-
            clc
            rts

@next:
            inc         HFS_IXI
            bne         @look
            inc         HFS_IXI + 1
            bra         @look

@error:
            lda         HFS_CARD
            jsr         HFS_IX_FORGET
@none:
            sec
@done:
            rts

.assert     HFS_IX_SLOTS <= 128 .and HFS_IX_MAX = $1000, error, "The index: its low bytes a bank's first half, its high ones the second"
.assert     HFS_IX_MIN * HFS_ENTRY_SIZE .mod 256 = 0 .and HFS_ENTRY_SIZE = 64, error, "HFS_IX_OPEN looks at the size's second byte; an entry is 64 bytes"
