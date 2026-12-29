; ****************************************************************************
; HydraFS's sparse files (in hfs.s: the storage driver's second bank), ported from the old OS's fs/hfs_sparse.s.
;
; A file can have holes: runs of clusters with nothing on the card, which read as zeros.  A hole is an
; extent whose first cluster is HFS_HOLE ($FFFFFFFF, never a cluster), with its clusters: it takes a place in
; the file's extent list as any extent does, and nothing in the free map (freeing a file, and the check,
; pass it by: HFS_EXT_RUN).
;   A write past the end of a file (HFS_EXTEND) makes the file that long first, with zeros: the rest of its
; last cluster written with zeros, the whole clusters after it a hole, and zeros written from the start of
; the write's cluster to where it starts.  So a file's bytes before its end always read as they were
; written, or as zeros.
;   A write into a hole (HFS_FILL) gives its cluster a cluster of the card, written with zeros first, and
; the hole's extent is split round it: {hole, k clusters}, {the cluster, 1}, {hole, the rest}, by one block's
; writing (HFS_REPLACE).

.segment "CODE2"

; ****************************************************************************
; A write past the end of the file

; The file whose entry is at HFS_FP is made SD_POS long, with zeros after its end (a write is about to start
; there).  The write's own SD_POS, SD_LEFT and SD_DONE are kept.  OUT: C = 0; or C = 1, .A = error
HFS_EXTEND:
            ldx         #3                                  ; (The write's, kept)
:
            lda         SD_POS,X
            sta         HFS_WPOS,X
            dex
            bpl         :-
            lda         SD_LEFT
            sta         HFS_WLEFT
            lda         SD_LEFT + 1
            sta         HFS_WLEFT + 1
            lda         SD_DONE
            sta         HFS_WDONE
            lda         SD_DONE + 1
            sta         HFS_WDONE + 1
            lda         #$80                                ; (HFS_W_RANGE writes zeros)
            sta         HFS_WZERO
            ldy         #HFS_E_SIZE                         ; SD_POS = the file's end
            ldx         #0
:
            lda         (HFS_FP),Y
            sta         SD_POS,X
            iny
            inx
            cpx         #4
            bne         :-
            lda         SD_POS + 1                          ; Inside a cluster: zeros to its end (or to the
            and         HFS_CBYTEMASKHI                     ;   write, if that's sooner)
            ora         SD_POS
            beq         @holes
            sec                                             ; SD_LEFT = the bytes to the cluster's end
            lda         #0
            sbc         SD_POS
            sta         SD_LEFT
            lda         SD_POS + 1
            and         HFS_CBYTEMASKHI
            sta         SD_TMP
            lda         HFS_CBYTEHI
            sbc         SD_TMP
            sta         SD_LEFT + 1
            jsr         HFS_W_GAP                           ; HFS_CL = the gap: the write's start - SD_POS
            lda         HFS_CL + 2                          ; ... if that's less
            ora         HFS_CL + 3
            bne         :+
            lda         HFS_CL
            cmp         SD_LEFT
            lda         HFS_CL + 1
            sbc         SD_LEFT + 1
            bcs         :+
            lda         HFS_CL
            sta         SD_LEFT
            lda         HFS_CL + 1
            sta         SD_LEFT + 1
:
            stz         SD_DONE
            stz         SD_DONE + 1
            jsr         HFS_W_RANGE
            bcc         @far3
            jmp         @done
@far3:

@holes:                                                     ; Whole clusters to the write's: a hole
            jsr         HFS_W_GAP
            ldx         #HFS_CL - HFS_CL                    ; (HFS_CL >> 9 + the shift: the gap in clusters, as
            lda         HFS_SHIFT                           ;   SD_POS is on a cluster's start now)
            clc
            adc         #9
            tay
            jsr         HFS_CL_SHR
            ldx         #3
:
            lda         HFS_CL,X
            sta         HFS_WK,X
            dex
            bpl         :-

@hole:
            lda         HFS_WK                              ; Holes of 65535 clusters at most
            ora         HFS_WK + 1
            ora         HFS_WK + 2
            ora         HFS_WK + 3
            bne         :+
            jmp         @tail
:
            lda         #$FF                                ; HFS_XNEW = {HFS_HOLE, min(HFS_WK, 65535)}
            ldx         #HFS_EXT_SIZE - 1
:
            sta         HFS_XNEW,X
            dex
            bpl         :-
            lda         HFS_WK + 2
            ora         HFS_WK + 3
            bne         :+
            lda         HFS_WK
            sta         HFS_XNEW + 4
            lda         HFS_WK + 1
            sta         HFS_XNEW + 5
:
            sec                                             ; HFS_WK less them
            lda         HFS_WK
            sbc         HFS_XNEW + 4
            sta         HFS_WK
            lda         HFS_WK + 1
            sbc         HFS_XNEW + 5
            sta         HFS_WK + 1
            lda         HFS_WK + 2
            sbc         #0
            sta         HFS_WK + 2
            lda         HFS_WK + 3
            sbc         #0
            sta         HFS_WK + 3
            lda         HFS_XNEW + 4                        ; SD_POS on past them, to the file's end: their
            sta         HFS_CL                              ;   clusters' bytes (a cluster's 512 << HFS_SHIFT:
            lda         HFS_XNEW + 5                        ;   the count << HFS_SHIFT + 1, a byte up; it was
            sta         HFS_CL + 1                          ;   << 4 for every volume, 4K clusters', and a
            stz         HFS_CL + 2                          ;   RAM disk's file came out too long, its write
            ldx         HFS_SHIFT                           ;   past its clusters: E_EOF)
            inx
:
            asl         HFS_CL
            rol         HFS_CL + 1
            rol         HFS_CL + 2
            dex
            bne         :-
            clc
            lda         SD_POS + 1
            adc         HFS_CL
            sta         SD_POS + 1
            lda         SD_POS + 2
            adc         HFS_CL + 1
            sta         SD_POS + 2
            lda         SD_POS + 3
            adc         HFS_CL + 2
            sta         SD_POS + 3
            jsr         HFS_LAST_EXT                        ; The hole's extent, at the end of the list
            bcs         @done
            jsr         HFS_APPEND_EXT
            bcs         @done
            jsr         HFS_SIZE_POS                        ; (The file is that long now)
            jmp         @hole

@tail:
            jsr         HFS_W_GAP                           ; Zeros from the write's cluster's start to it
            lda         HFS_CL                              ;   (what's left: under a cluster)
            sta         SD_LEFT
            lda         HFS_CL + 1
            sta         SD_LEFT + 1
            ora         SD_LEFT
            beq         @ok
            stz         SD_DONE
            stz         SD_DONE + 1
            jsr         HFS_W_RANGE
            bcs         @done

@ok:
            clc

@done:
            php                                             ; The write's own again
            pha
            ldx         #3
:
            lda         HFS_WPOS,X
            sta         SD_POS,X
            dex
            bpl         :-
            lda         HFS_WLEFT
            sta         SD_LEFT
            lda         HFS_WLEFT + 1
            sta         SD_LEFT + 1
            lda         HFS_WDONE
            sta         SD_DONE
            lda         HFS_WDONE + 1
            sta         SD_DONE + 1
            stz         HFS_WZERO
            pla
            plp
            rts

; HFS_CL = the write's start (HFS_WPOS) - SD_POS.  Modifies: .A
HFS_W_GAP:
            sec
            lda         HFS_WPOS
            sbc         SD_POS
            sta         HFS_CL
            lda         HFS_WPOS + 1
            sbc         SD_POS + 1
            sta         HFS_CL + 1
            lda         HFS_WPOS + 2
            sbc         SD_POS + 2
            sta         HFS_CL + 2
            lda         HFS_WPOS + 3
            sbc         SD_POS + 3
            sta         HFS_CL + 3
            rts

; Shift the 4 bytes at HFS_CL + .X right by .Y bits.  Modifies: .Y
HFS_CL_SHR:
            lsr         HFS_CL + 3,X
            ror         HFS_CL + 2,X
            ror         HFS_CL + 1,X
            ror         HFS_CL,X
            dey
            bne         HFS_CL_SHR
            rts

; The file whose entry is at HFS_FP is SD_POS long.  Modifies: .A, .X, .Y
HFS_SIZE_POS:
            ldy         #HFS_E_SIZE
            ldx         #0
:
            lda         SD_POS,X
            sta         (HFS_FP),Y
            iny
            inx
            cpx         #4
            bne         :-
            rts

; ****************************************************************************
; A write into a hole

; The cluster HFS_FILE_BLOCK found in a hole (HFS_IN_HOLE: HFS_HOLEP -> the hole's extent, in the entry at
; HFS_FP, or in the cache if HFS_XBC is the extent block it's in; HFS_CL = the cluster's place in the hole,
; HFS_XLEN = the hole's clusters) gets a cluster of the card, written with zeros, and the hole's extent is
; split round it.  OUT: C = 0; or C = 1, .A = E_NOSPC or a card error
HFS_FILL:
            ldx         #3                                  ; Where the hole's extent is (the cache may not
:                                                           ;   hold it for long): HFS_POSB = its extent
            lda         HFS_XBC,X                           ;   block (0: the entry), HFS_POSO = its offset
            sta         HFS_POSB,X                          ;   there
            dex
            bpl         :-
            ldx         #HFS_FP                             ; (The entry, or the cache)
            lda         HFS_XBC
            ora         HFS_XBC + 1
            ora         HFS_XBC + 2
            ora         HFS_XBC + 3
            beq         :+
            ldx         #SD_CACHE
:
            sec
            lda         HFS_HOLEP
            sbc         0,X
            sta         HFS_POSO
            lda         HFS_HOLEP + 1
            sbc         1,X
            sta         HFS_POSO + 1
            lda         HFS_CL                              ; HFS_HK = the cluster's place in the hole (k),
            sta         HFS_HK                              ;   HFS_HN = the hole's clusters (n)
            lda         HFS_CL + 1
            sta         HFS_HK + 1
            lda         HFS_XLEN
            sta         HFS_HN
            lda         HFS_XLEN + 1
            sta         HFS_HN + 1
            lda         #$FF                                ; A cluster (any)
            ldx         #3
:
            sta         HFS_C,X
            dex
            bpl         :-
            jsr         HFS_ALLOC
            bcc         @far2
            jmp         @done
@far2:
            jsr         HFS_C_LBA                           ; Its blocks: zeros
            ldx         HFS_CBLK
:
            phx
            jsr         HFS_META_NEW                        ; (All zeros, to be written: it writes the one
            plx                                             ;   before)
            bcc         @far1
            jmp         @done
@far1:
            inc         SD_LBA
            bne         :+
            inc         SD_LBA + 1
            bne         :+
            inc         SD_LBA + 2
            bne         :+
            inc         SD_LBA + 3
:
            dex
            bne         :--
            jsr         HFS_META_FLUSH                      ; (The last)
            bcs         @done
            stz         HFS_PCN                             ; What goes in the hole's place: {hole, k} (if k > 0),
            lda         HFS_HK
            ora         HFS_HK + 1
            beq         @cluster
            MOVR        HFS_XNEW + 4, HFS_HK
            jsr         HFS_PIECE_HOLE

@cluster:
            jsr         HFS_XNEW_C                          ;   the cluster,
            jsr         HFS_PIECE
            clc                                             ;   and {hole, n - k - 1} (if that's > 0)
            lda         HFS_HK
            adc         #1
            sta         HFS_XNEW + 4
            lda         HFS_HK + 1
            adc         #0
            sta         HFS_XNEW + 5
            sec
            lda         HFS_HN
            sbc         HFS_XNEW + 4
            sta         HFS_XNEW + 4
            lda         HFS_HN + 1
            sbc         HFS_XNEW + 5
            sta         HFS_XNEW + 5
            ora         HFS_XNEW + 4
            beq         HFS_REPLACE
            jsr         HFS_PIECE_HOLE
            jmp         HFS_REPLACE

@done:
            rts

; HFS_XNEW, or a hole of HFS_XNEW + 4 clusters (HFS_PIECE_HOLE), after the pieces there are (HFS_PCS, HFS_PCN of
; them).  Modifies: .A, .X, .Y
HFS_PIECE_HOLE:
            jsr         HFS_XNEW_HOLE

HFS_PIECE:
            lda         HFS_PCN
            inc         HFS_PCN
            asl                                             ; (* 6)
            sta         SD_TMP
            asl
            adc         SD_TMP                              ; (C = 0)
            tax
            ldy         #0
:
            lda         HFS_XNEW,Y
            sta         HFS_PCS,X
            inx
            iny
            cpy         #HFS_EXT_SIZE
            bne         :-
            rts

; HFS_XNEW's first cluster = HFS_HOLE: a hole.  Modifies: .A, .X
HFS_XNEW_HOLE:
            lda         #$FF
            ldx         #3
:
            sta         HFS_XNEW,X
            dex
            bpl         :-
            rts

; ****************************************************************************
; The file's extent list, a place at a time: a place is HFS_POSB (the extent block: 0 for the entry, at
; HFS_FP) and HFS_POSO (the extent's offset there).
;   The list is in blocks of extents, and the entry is one as an extent block is: some extents (2 at most; 84), then
; which block goes on from there.  Each is as full as it is: the next one's extents follow its last

; The pieces (HFS_PCS, HFS_PCN of them) in the place of the extent at HFS_POSB/HFS_POSO, all of it by one block's
; writing, so that the power can go at any moment and the file's list is as it was or as it will be.  Where they fit in
; their block (or the entry), the extents after them there move along, and only that is written.  Where they don't, the
; end of it goes in a new block, which is written first, with a link to the block after; then the block they're in,
; shorter, with its link to the new one.  (The new one takes the next one's extents too if there's room, so that the
; blocks don't come to hold a few each, and that one's cluster is freed last.)
;   So a cut can leave a cluster lost, never an extent.
; OUT: C = 0; or C = 1, .A = error: with E_NOSPC, the list is as it was, and the cluster HFS_C free again.
; Modifies: .A, .X, .Y
HFS_REPLACE:
            jsr         HFS_POS_IN_ENTRY                    ; The block it's in: HFS_XI = the extent's index in it,
            bne         @block                              ;   HFS_XT = its extents, .X = how many it can have,
            stz         HFS_XI                              ;   HFS_XNX = the one after it
            lda         HFS_POSO
            cmp         #HFS_E_EXT1
            beq         :+
            inc         HFS_XI
:
            ldx         #1                                  ; (The entry: its second extent, if that's used)
            ldy         #HFS_E_EXT2 + 4
            lda         (HFS_FP),Y
            iny
            ora         (HFS_FP),Y
            beq         :+
            inx
:
            stx         HFS_XT
            MOVR        HFS_PTR, HFS_FP
            ldy         #HFS_E_EXTBLK
            jsr         HFS_XNX_GET
            ldx         #2
            bra         @have

@block:
            jsr         HFS_POS_BLOCK
            bcs         @fail
            jsr         HFS_POS_INDEX                       ; (HFS_PTR -> the block)
            sta         HFS_XI
            ldy         #HFS_X_COUNT
            lda         (HFS_PTR),Y
            sta         HFS_XT
            ldy         #HFS_X_NEXT
            jsr         HFS_XNX_GET
            ldx         #HFS_X_MAX

@have:
            stz         HFS_XNX_OLD
            lda         HFS_XT                              ; HFS_XT = the extents there will be: the pieces less the
            clc                                             ;   one they're for more
            adc         HFS_PCN
            dec
            sta         HFS_XT
            stx         HFS_XH                              ; HFS_XH = those that stay: all, if there's room; else as
            cmp         HFS_XH                              ;   many as it holds
            beq         @fits
            bcs         @split

@fits:
            sta         HFS_XH
            jmp         HFS_REPLACE_HERE

@fail:
            rts

@split:
            cpx         #HFS_X_MAX                          ; Or half of them, if it's a block's and more come after
            bne         :+                                  ;   the pieces (writes at random would fill each half
            lda         HFS_XI                              ;   again; those in order, from the last on, a whole one)
            clc
            adc         HFS_PCN
            cmp         HFS_XT
            bcs         :+
            lda         #(HFS_X_MAX + 2) / 2
            sta         HFS_XH
:
            jsr         HFS_ALLOC_XBLK                      ; The new block, in a cluster of its own: HFS_XN
            bcc         @got
            jmp         HFS_UNUSED

@got:
            ldx         #3
:
            lda         SD_LBA,X
            sta         HFS_XN,X
            dex
            bpl         :-
            jsr         HFS_META_NEW                        ; (Zeros, to be written; the free map first)
            bcs         @fail
            jsr         HFS_POS_IN_ENTRY                    ; The extents it takes, from the entry; or from the block,
            bne         :+                                  ;   in the cache (the new one's in the metadata buffer)
            jsr         HFS_XBAS_ENTRY
            bra         @take
:
            ldx         #3
:
            lda         HFS_POSB,X
            sta         SD_LBA,X
            dex
            bpl         :-
            jsr         HFS_LOAD
            bcs         @fail
            jsr         HFS_XBAS_CACHE

@take:
            lda         HFS_XH
            sta         HFS_XJ
:
            lda         HFS_XJ
            jsr         HFS_ITEM
            lda         HFS_XJ
            sec
            sbc         HFS_XH
            jsr         HFS_TO_META
            inc         HFS_XJ
            lda         HFS_XJ
            cmp         HFS_XT
            bne         :-
            sec                                             ; HFS_XT = how many it has
            sbc         HFS_XH
            sta         HFS_XT
            lda         HFS_XNX                             ; The one after: its extents too, if they fit
            ora         HFS_XNX + 1
            ora         HFS_XNX + 2
            ora         HFS_XNX + 3
            beq         @new
            ldx         #3
:
            lda         HFS_XNX,X
            sta         SD_LBA,X
            dex
            bpl         :-
            jsr         HFS_LOAD
            bcc         @next
            rts

@next:
            ldy         #HFS_X_COUNT
            lda         (SD_CACHE),Y
            sta         HFS_XJ
            clc
            adc         HFS_XT
            cmp         #HFS_X_MAX + 1
            bcs         @new                                ; (They don't: the new one's link is to it)
            ldx         #3                                  ; They do: the link is to the one after it, and its own
:
            lda         HFS_XNX,X
            sta         HFS_LASTB,X                         ;   cluster is freed at the end
            dex
            bpl         :-
            inc         HFS_XNX_OLD
            ldy         #HFS_X_NEXT
            MOVR        HFS_PTR, SD_CACHE
            jsr         HFS_XNX_GET
            jsr         HFS_XBAS_CACHE
            stz         HFS_XK
:
            lda         HFS_XK
            cmp         HFS_XJ
            beq         @new
            jsr         HFS_ITEM_AT
            lda         HFS_XT
            jsr         HFS_TO_META
            inc         HFS_XT
            inc         HFS_XK
            bra         :-

@new:
            stz         HFS_OFS                             ; Its count and its link
            stz         HFS_OFS + 1
            jsr         HFS_META_AT
            ldy         #HFS_X_COUNT
            lda         HFS_XT
            sta         (HFS_PTR),Y
            ldy         #HFS_X_NEXT
            jsr         HFS_XNX_PUT
            ldx         #3                                  ; It's what the pieces' block goes on to
:
            lda         HFS_XN,X
            sta         HFS_XNX,X
            dex
            bpl         :-

; The pieces in the place of the extent HFS_XI in their block (or the entry), which then has HFS_XH extents and goes on
; to HFS_XNX: that's the write that does it.  Then the block that isn't in the list any more is freed (HFS_XNX_OLD)
HFS_REPLACE_HERE:
            jsr         HFS_POS_IN_ENTRY
            bne         @block
            jsr         HFS_XBAS_ENTRY
            MOVR        HFS_PTR, HFS_FP
            ldy         #HFS_E_EXTBLK
            jsr         HFS_XNX_PUT
            bra         @move

@block:
            jsr         HFS_POS_BLOCK                       ; (The new block's written first)
            bcs         @done
            stz         HFS_OFS
            stz         HFS_OFS + 1
            jsr         HFS_META_AT
            ldy         #HFS_X_COUNT
            lda         HFS_XH
            sta         (HFS_PTR),Y
            ldy         #HFS_X_NEXT
            jsr         HFS_XNX_PUT
            clc
            lda         HFS_META
            adc         #HFS_X_FIRST
            sta         HFS_XBAS
            lda         HFS_META + 1
            adc         #0
            sta         HFS_XBAS + 1

@move:
            lda         HFS_XH                              ; From its last back to the first piece: each to its place
            sta         HFS_XJ
            dec                                             ; (None, if the pieces are all in the new block)
            cmp         HFS_XI
            bcc         @moved
:
            dec         HFS_XJ
            lda         HFS_XJ
            jsr         HFS_ITEM
            lda         HFS_XJ
            jsr         HFS_ITEM_PTR
            jsr         HFS_ITEM_COPY
            lda         HFS_XJ
            cmp         HFS_XI
            bne         :-

@moved:
            jsr         HFS_POS_IN_ENTRY
            bne         :+
            jsr         HFS_ENT_PUT
            bcs         @done
            bra         @old
:
            jsr         HFS_META_CHANGED

@old:
            lda         HFS_XNX_OLD
            beq         @ok
            jmp         HFS_LASTB_FREE                      ; (The map takes the buffer: what's in it is written first)

@ok:
            clc

@done:
            rts

; A block for extents: a cluster, HFS_C (the one that was there, a file's new one, is kept in HFS_D).
; OUT: C = 0: SD_LBA = its first block; or C = 1, .A = error.  Modifies: .A, .X, .Y
HFS_ALLOC_XBLK:
            ldx         #3
:
            lda         HFS_C,X
            sta         HFS_D,X
            lda         #$FF
            sta         HFS_C,X
            dex
            bpl         :-
            jsr         HFS_ALLOC
            bcs         :+
            jsr         HFS_C_LBA
            clc
:
            rts

; The error .A, for a file's new cluster that got no place in its list (HFS_D: HFS_ALLOC_XBLK kept it): if it's that
; the disk is full, the cluster is free again.  OUT: C = 1, .A = the error.  Modifies: .X, .Y
HFS_UNUSED:
            cmp         #E_NOSPC
            bne         @done
            ldx         #3
:
            lda         HFS_D,X
            sta         HFS_C,X
            dex
            bpl         :-
            jsr         HFS_MAP_CLR
            bcs         @done
            lda         #E_NOSPC

@done:
            sec
            rts

; HFS_XBAS -> the entry's extents, or those of the block in the cache.  Modifies: .A
HFS_XBAS_ENTRY:
            clc
            lda         HFS_FP
            adc         #HFS_E_EXT1
            sta         HFS_XBAS
            lda         HFS_FP + 1
            bra         HFS_XBAS_HI

HFS_XBAS_CACHE:
            clc
            lda         SD_CACHE
            adc         #HFS_X_FIRST
            sta         HFS_XBAS
            lda         SD_CACHE + 1

HFS_XBAS_HI:
            adc         #0
            sta         HFS_XBAS + 1
            rts

; HFS_XNX = the link at (HFS_PTR),Y; or the link there = HFS_XNX.  Modifies: .A, .X, .Y
HFS_XNX_GET:
            ldx         #0
:
            lda         (HFS_PTR),Y
            sta         HFS_XNX,X
            iny
            inx
            cpx         #4
            bne         :-
            rts

HFS_XNX_PUT:
            ldx         #0
:
            lda         HFS_XNX,X
            sta         (HFS_PTR),Y
            iny
            inx
            cpx         #4
            bne         :-
            rts

; HFS_XP -> extent .A of the block's list as it will be: one of HFS_XBAS's as it is, one of the pieces, or one of
; HFS_XBAS's after them.  (HFS_ITEM_AT: HFS_XBAS's extent .A as it is.)  Modifies: .A
HFS_ITEM:
            cmp         HFS_XI
            bcc         HFS_ITEM_AT
            sbc         HFS_XI                              ; (C = 1)
            cmp         HFS_PCN
            bcs         @after
            jsr         HFS_TIMES6
            clc
            lda         #<HFS_PCS
            adc         HFS_OFS
            sta         HFS_XP
            lda         #>HFS_PCS
            adc         #0
            sta         HFS_XP + 1
            rts

@after:
            adc         HFS_XI                              ; (C = 1: + 1, for the one that was there)
            sec
            sbc         HFS_PCN

HFS_ITEM_AT:
            jsr         HFS_TIMES6
            clc
            lda         HFS_XBAS
            adc         HFS_OFS
            sta         HFS_XP
            lda         HFS_XBAS + 1
            adc         HFS_OFS + 1
            sta         HFS_XP + 1
            rts

; HFS_PTR -> HFS_XBAS's extent .A.  Modifies: .A
HFS_ITEM_PTR:
            jsr         HFS_TIMES6
            clc
            lda         HFS_XBAS
            adc         HFS_OFS
            sta         HFS_PTR
            lda         HFS_XBAS + 1
            adc         HFS_OFS + 1
            sta         HFS_PTR + 1
            rts

; The extent at HFS_XP to extent .A of the block in the metadata buffer; or (HFS_ITEM_COPY) to HFS_PTR.  Modifies: .A, .Y
HFS_TO_META:
            jsr         HFS_TIMES6
            clc
            lda         HFS_OFS
            adc         #HFS_X_FIRST
            sta         HFS_OFS
            bcc         :+
            inc         HFS_OFS + 1
:
            jsr         HFS_META_AT

HFS_ITEM_COPY:
            ldy         #HFS_EXT_SIZE - 1
:
            lda         (HFS_XP),Y
            sta         (HFS_PTR),Y
            dey
            bpl         :-
            rts

; HFS_OFS = .A * 6 (.A: 85 at most).  Modifies: .A
HFS_TIMES6:
            stz         HFS_OFS + 1
            sta         HFS_OFS
            asl
            adc         HFS_OFS                             ; (* 3: 255 at most; C = 0)
            asl
            rol         HFS_OFS + 1
            sta         HFS_OFS
            rts

; HFS_PTR -> the extent at the place (an extent block's in the metadata buffer).
; OUT: C = 0; or C = 1, .A = a card error.  Modifies: .A, .X, .Y
HFS_POS_PTR:
            jsr         HFS_POS_IN_ENTRY
            bne         @block
            lda         HFS_FP
            clc
            adc         HFS_POSO
            sta         HFS_PTR
            lda         HFS_FP + 1
            adc         #0
            sta         HFS_PTR + 1
            clc
            rts

@block:
            jsr         HFS_POS_BLOCK
            bcs         @done
            lda         HFS_POSO
            sta         HFS_OFS
            lda         HFS_POSO + 1
            sta         HFS_OFS + 1
            jsr         HFS_META_AT
            clc

@done:
            rts

; The place's extent block into the metadata buffer.  OUT: C = 0; or C = 1, .A = a card error
HFS_POS_BLOCK:
            ldx         #3
:
            lda         HFS_POSB,X
            sta         SD_LBA,X
            dex
            bpl         :-
            jmp         HFS_META_GET

; Is the place in the entry (HFS_POSB = 0)?  OUT: Z = 1: it is.  Modifies: .A
HFS_POS_IN_ENTRY:
            lda         HFS_POSB
            ora         HFS_POSB + 1
            ora         HFS_POSB + 2
            ora         HFS_POSB + 3
            rts

; The place on to the next extent in the list (the entry's two, then each extent block's, as many as its
; count says).  OUT: C = 0; or C = 1, .A = 0: there's none after it; or C = 1, .A = a card error.
; Modifies: .A, .X, .Y
HFS_POS_NEXT:
            jsr         HFS_POS_IN_ENTRY
            bne         @block
            lda         HFS_POSO                            ; In the entry: its first extent, then its
            cmp         #HFS_E_EXT1                         ;   second (if that's used)
            bne         @to_blocks
            lda         #HFS_E_EXT2
            sta         HFS_POSO
            ldy         #HFS_E_EXT2 + 4
            lda         (HFS_FP),Y
            iny
            ora         (HFS_FP),Y
            bne         @ok
            bra         @none

@to_blocks:                                                 ; Then its first extent block's first
            ldy         #HFS_E_EXTBLK
            ldx         #0
:
            lda         (HFS_FP),Y
            sta         HFS_POSB,X
            iny
            inx
            cpx         #4
            bne         :-
            jsr         HFS_POS_IN_ENTRY
            beq         @none                               ; (None: HFS_POSB is 0 again)
            bra         @first

@block:
            jsr         HFS_POS_BLOCK                       ; In an extent block: the next in it, if its
            bcs         @done                               ;   count has one more
            clc
            lda         HFS_POSO
            adc         #HFS_EXT_SIZE
            sta         HFS_POSO
            lda         HFS_POSO + 1
            adc         #0
            sta         HFS_POSO + 1
            jsr         HFS_POS_INDEX                       ; (.A = its index)
            ldy         #HFS_X_COUNT
            cmp         (HFS_PTR),Y                         ; (HFS_PTR -> the block: HFS_POS_INDEX)
            bcc         @ok
            ldy         #HFS_X_NEXT                         ; No: the next block's first
            ldx         #0
:
            lda         (HFS_PTR),Y
            sta         HFS_POSB,X
            iny
            inx
            cpx         #4
            bne         :-
            jsr         HFS_POS_IN_ENTRY
            beq         @none

@first:
            lda         #HFS_X_FIRST
            sta         HFS_POSO
            stz         HFS_POSO + 1
            jsr         HFS_POS_BLOCK                       ; (Used, if its count isn't 0)
            bcs         @done
            stz         HFS_OFS
            stz         HFS_OFS + 1
            jsr         HFS_META_AT
            ldy         #HFS_X_COUNT
            lda         (HFS_PTR),Y
            beq         @none

@ok:
            clc
            rts

@none:
            lda         #0
            sec

@done:
            rts

; .A = the index of the extent at HFS_POSO in its block ((HFS_POSO - HFS_X_FIRST) / 6), and HFS_PTR -> the
; block (in the metadata buffer).  Modifies: .A, .X
HFS_POS_INDEX:
            stz         HFS_OFS
            stz         HFS_OFS + 1
            jsr         HFS_META_AT
            sec
            lda         HFS_POSO
            sbc         #HFS_X_FIRST
            tax
            lda         HFS_POSO + 1
            sbc         #0
            lsr                                             ; (/ 2: under 256 then)
            txa
            ror
            ldx         #0                                  ; (/ 3)
:
            cmp         #3
            bcc         :+
            sbc         #3
            inx
            bra         :-
:
            txa
            rts
