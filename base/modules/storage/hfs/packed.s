; ****************************************************************************
; HydraFS's compressed files (in hfs.s: the storage driver's second bank): docs/design/plans/COMPRESS.md.  The kernel
; packs and unpacks (kernel/pack.s); here is only where each piece is.
;   A compressed file (HFS_M_PACKED) is in pieces of PIECE_SIZE bytes (the last may have fewer), each packed on its own,
; or as it is if that takes no more blocks.  A piece's form (PF_*) is a byte: whether it's packed, and its blocks: 0,
; none: its bytes are all zeros.  The entry's size is the file's own, unpacked, and its extents are its clusters'.
;   One piece at most: HFS_E_PACK is its form, and its place in the file, from block 0 on, or 8 (PF_PLACE: its block * 2).
; More: HFS_E_PACK is PF_MAP, and every 128th block of the file, from its first, is the map's (or empty), never a piece's:
; block 128 k has the entries of pieces 128 k to 128 k + 127, 4 bytes each: the piece's first block in the file (3 bytes),
; then its form.  A piece's blocks are in a row, and never on both sides of one of the map's.  (So a piece's entry is found
; with no search.)  Entries past the file's end mean nothing.  A block of the map's in a hole: its pieces are all zeros.
;   A disk with one on it is version 3: an older HydraOS would give the packed bytes as the file's.
.segment "CODE2"

; R_READ of a compressed file: at most RQ_COUNT bytes of a piece's blocks, as they are on the disk (RF_PACKED): from
; byte (the offset mod PIECE_SIZE) of the piece the offset is in.  Out: RQ_DONE; RQ_PERM = its form; RQ_COUNT = its
; length unpacked, or 0: it's past the file's end
HFS_PIECE_READ:
            lda         TASK_INBOX + RQ_FLAGS
            and         #RF_PACKED
            bne         :+
            lda         #E_INVAL                            ; (They aren't the file's bytes: never as if they were)
            sec
            rts
:
            stz         TASK_INBOX + RQ_COUNT
            stz         TASK_INBOX + RQ_COUNT + 1
            stz         TASK_INBOX + RQ_PERM
            lda         SD_POS                              ; HFS_PO = the place in the piece; SD_POS = its start
            sta         HFS_PO
            stz         SD_POS
            lda         SD_POS + 1
            and         #>(PIECE_SIZE - 1)
            sta         HFS_PO + 1
            eor         SD_POS + 1
            sta         SD_POS + 1
            jsr         HFS_AT_END
            bcc         :+
            jmp         HFS_PIECE_NONE
:
            jsr         HFS_TAIL                            ; Its length: what's left of the file, a piece at most
            lda         #<PIECE_SIZE
            sta         SD_N
            lda         #>PIECE_SIZE
            sta         SD_N + 1
            jsr         HFS_N_MIN
            lda         SD_N
            sta         TASK_INBOX + RQ_COUNT
            lda         SD_N + 1
            sta         TASK_INBOX + RQ_COUNT + 1
            jsr         HFS_PIECE_AT                        ; Its form, and its first block (HFS_CL)
            bcc         :+
            jmp         HFS_PIECE_RET
:
            sta         TASK_INBOX + RQ_PERM
            and         #PF_BLOCKS                          ; SD_LEFT: no more than its blocks have from there on
            asl
            sta         SD_N + 1
            sec
            lda         #0
            sbc         HFS_PO
            sta         SD_N
            lda         SD_N + 1
            sbc         HFS_PO + 1
            sta         SD_N + 1
            bcc         HFS_PIECE_NONE
            lda         SD_N
            cmp         SD_LEFT
            lda         SD_N + 1
            sbc         SD_LEFT + 1
            bcs         :+
            MOVR        SD_LEFT, SD_N
:
            lda         HFS_PO                              ; SD_POS = where that is in the file: its block * 512, and
            sta         SD_POS                              ;   HFS_PO
            asl         HFS_CL
            rol         HFS_CL + 1
            rol         HFS_CL + 2
            clc
            lda         HFS_CL
            adc         HFS_PO + 1
            sta         SD_POS + 1
            lda         HFS_CL + 1
            adc         #0
            sta         SD_POS + 2
            lda         HFS_CL + 2
            adc         #0
            sta         SD_POS + 3
@more:
            lda         SD_LEFT
            ora         SD_LEFT + 1
            beq         HFS_PIECE_NONE
            jsr         HFS_PIECE_BLOCK
            bcs         @error
            jsr         HFS_BLOCK_N                         ; What's wanted of this block
            MOVR        HFS_CL, SD_LEFT
            stz         HFS_CL + 2
            stz         HFS_CL + 3
            jsr         HFS_N_MIN
            clc
            lda         SD_POS
            adc         SD_CACHE
            sta         r0
            lda         SD_POS + 1
            and         #1
            adc         SD_CACHE + 1
            sta         r0 + 1
            jsr         HFS_TO_CLIENT
            jsr         HFS_ADVANCE
            bra         @more

@error:
            jmp         HFS_READ_ERR

HFS_PIECE_NONE:
            jmp         HFS_READ_DONE

HFS_PIECE_RET:
            rts

; Byte SD_POS of the file's clusters in the block buffer.  OUT: C = 0; or C = 1, .A = E_IO (it's in none of them), or a
; disk error
HFS_PIECE_BLOCK:
            jsr         HFS_FILE_BLOCK
            bcs         :+
            jmp         HFS_LOAD
:
            cmp         #HFS_IN_HOLE
            beq         :+
            cmp         #HFS_EOF
            bne         :++
:
            lda         #E_IO
:
            sec
            rts

; The piece at SD_POS (its start) of open file HFS_FID, whose entry is at HFS_FP.  OUT: C = 0: .A = its form, HFS_CL (3
; bytes) = its first block in the file; or C = 1, .A = E_IO, or a disk error.  Keeps SD_POS
HFS_PIECE_AT:
            ldy         #HFS_E_PACK
            lda         (HFS_FP),Y
            bit         #PF_MAP
            bne         @map
            tax                                             ; The one it has
            and         #PF_PLACE
            lsr
            sta         HFS_CL
            stz         HFS_CL + 1
            stz         HFS_CL + 2
            lda         SD_POS + 1
            ora         SD_POS + 2
            ora         SD_POS + 3
            bne         @bad
            txa
            and         #<~PF_PLACE
            clc
            rts

@bad:
            lda         #E_IO
@fail:
            sec
            rts

@map:
            lda         HFS_FID                             ; Its part of the map here already?
            cmp         HFS_PFID
            bne         @load
            lda         SD_POS + 2
            cmp         HFS_PWIN
            bne         @load
            lda         SD_POS + 3
            cmp         HFS_PWIN + 1
            beq         @have
@load:
            lda         #$FF
            sta         HFS_PFID
            ldx         #3
:
            lda         SD_POS,X
            sta         HFS_PPOS,X
            dex
            bpl         :-
            stz         SD_POS + 1                          ; The map's block for piece n: 128 * (n / 128), so 64K for
            ldx         #3                                  ;   each 512K of the file
:
            lsr         SD_POS + 3
            ror         SD_POS + 2
            dex
            bne         :-
            jsr         HFS_FILE_BLOCK
            bcs         :+
            jsr         HFS_LOAD
:
            ldx         #3                                  ; (.A and C kept)
:
            ldy         HFS_PPOS,X
            sty         SD_POS,X
            dex
            bpl         :-
            bcc         @there
            cmp         #HFS_EOF
            beq         @bad
            cmp         #HFS_IN_HOLE                        ; (In a hole: its pieces are all zeros)
            bne         @fail
            ldy         #HFS_PMAP_SIZE - 1
            lda         #0
:
            sta         HFS_PMAP,Y
            dey
            bpl         :-
            jsr         @window
            bra         @kept

@there:
            jsr         @window                             ; Its 16 pieces' entries: 64 bytes, from 64 * (n / 16 mod 8)
            and         #7
            lsr
            ror
            ror
            sta         HFS_OFS
            lda         #0
            rol
            sta         HFS_OFS + 1
            jsr         HFS_AT
            ldy         #HFS_PMAP_SIZE - 1
:
            lda         (HFS_PTR),Y
            sta         HFS_PMAP,Y
            dey
            bpl         :-
@kept:
            lda         HFS_FID
            sta         HFS_PFID
@have:
            lda         SD_POS + 1                          ; (n mod 16) * 4
            lsr
            lsr
            tax
            lda         HFS_PMAP,X
            sta         HFS_CL
            lda         HFS_PMAP + 1,X
            sta         HFS_CL + 1
            lda         HFS_PMAP + 2,X
            sta         HFS_CL + 2
            lda         HFS_PMAP + 3,X
            clc
            rts

@window:                                                    ; (Which 16 they are: .A = its low byte)
            lda         SD_POS + 3
            sta         HFS_PWIN + 1
            lda         SD_POS + 2
            sta         HFS_PWIN
            rts

.assert     PIECE_SIZE = 4096 .and HFS_PMAP_SIZE = 64 .and HFS_BLOCK = 512, error, "HFS_PIECE_AT: the map's places"

; ****************************************************************************
; Writing a piece.  The kernel gives a piece whole, packed as it's to be, a block a request, in order; the last (or the
; only one, of a piece that's all zeros: it has no blocks) puts it in the file.  Its blocks go where none of the file's
; are, and the map (or the entry) is written after them, in one block's writing: so that the power can go at any moment
; and the piece is as it was, or as it will be.  Then the old one's blocks are free, for the next.
;   Where a piece can go: the file's blocks are in regions of 128, each with its first kept for the map, and one region's
; free ones are known at a time (HFS_BM, from the whole of the map: HFS_SCAN_MAP).  When a piece doesn't fit there: in
; the next one round, if enough are free in the file (one in eight); or else in a new one at its end.
;   A file with one piece has it at its block 0 or 8 (PF_PLACE of the form in the entry), written at the other each time.
; It gets a map with its second piece, or with its first if that's a full one.

; R_WRITE of a compressed file: 512 bytes of a piece (RF_PACKED): block (the offset mod PIECE_SIZE) / 512 of the piece the
; offset is in, whose form is RQ_PERM and whose length unpacked is RQ_COUNT
HFS_PIECE_WRITE:
            jsr         HFS_PUT_PIECE
            php
            pha
            jsr         HFS_SYNC                            ; (The other copies of the entry: the same)
            pla
            plp
            bcs         :+
            jmp         HFS_READ_DONE
:
            ldx         #$FF                                ; (What's known of its map, of its free blocks: forgotten)
            stx         HFS_PFID
            stx         HFS_BFID
            rts

HFS_PUT_PIECE:
            lda         TASK_INBOX + RQ_FLAGS
            and         #RF_PACKED
            bne         :+
@inval:
            lda         #E_INVAL
            sec
            rts
:
            lda         TASK_INBOX + RQ_PERM
            bit         #PF_MAP | PF_PLACE
            bne         @inval
            and         #PF_BLOCKS
            cmp         #PIECE_SIZE / HFS_BLOCK + 1
            bcs         @inval
            sta         HFS_PN
            lda         SD_POS + 1                          ; HFS_PK = the block of it; HFS_PPOS = its start; HFS_PNUM =
            and         #>(PIECE_SIZE - 1)                  ;   its number
            lsr
            sta         HFS_PK
            stz         HFS_PPOS
            lda         SD_POS + 1
            and         #<~>(PIECE_SIZE - 1)
            sta         HFS_PPOS + 1
            sta         HFS_PNUM
            lda         SD_POS + 2
            sta         HFS_PPOS + 2
            sta         HFS_PNUM + 1
            lda         SD_POS + 3
            sta         HFS_PPOS + 3
            sta         HFS_PNUM + 2
            ldx         #4
:
            lsr         HFS_PNUM + 2
            ror         HFS_PNUM + 1
            ror         HFS_PNUM
            dex
            bne         :-
            lda         HFS_PK
            bne         :+
            jsr         HFS_PLACE                           ; Its first: where it's to go
            bcs         @done
:
            lda         HFS_PN
            beq         @commit
            lda         HFS_PK
            cmp         HFS_PN
            bcs         @inval
            jsr         HFS_PLACE_GET                       ; SD_POS = where this block goes: (its place + HFS_PK) * 512
            clc
            lda         HFS_CL
            adc         HFS_PK
            sta         HFS_CL
            bcc         :+
            inc         HFS_CL + 1
            bne         :+
            inc         HFS_CL + 2
:
            jsr         HFS_BLOCK_POS
            jsr         HFS_REACH
            bcs         @done
            ldy         #HFS_E_SIZE + 3                     ; (HFS_W_RANGE makes the file as long as what it writes:
            ldx         #3                                  ;   its size isn't that)
:
            lda         (HFS_FP),Y
            sta         HFS_WPOS,X
            dey
            dex
            bpl         :-
            stz         SD_LEFT
            lda         #>HFS_BLOCK
            sta         SD_LEFT + 1
            jsr         HFS_W_RANGE
            php
            pha
            ldy         #HFS_E_SIZE + 3
            ldx         #3
:
            lda         HFS_WPOS,X
            sta         (HFS_FP),Y
            dey
            dex
            bpl         :-
            pla
            plp
            bcs         @done
            lda         HFS_PK
            inc         a
            cmp         HFS_PN
            beq         @commit
            clc
@done:
            rts

@commit:                                                    ; All of it: what points at it, once it's on the disk
            FAR1        blk_flush
            ldx         HFS_FID
            lda         blk_err + 1,X
            cmp         #1
            bcs         @done
            ldy         #HFS_E_PACK
            lda         (HFS_FP),Y
            and         #PF_MAP
            beq         :+
            jsr         HFS_MAP_PUT
            bcs         @done
            jmp         HFS_PIECE_SIZE
:
            jsr         HFS_PIECE_SIZE                      ; (No map: its form and its place, and the file's size,
            jsr         HFS_PLACE_GET                       ;   as one)
            lda         HFS_CL
            asl
            ora         TASK_INBOX + RQ_PERM
            ldy         #HFS_E_PACK
            sta         (HFS_FP),Y
            jsr         HFS_ENT_PUT
            bcs         @done
            jmp         HFS_META_FLUSH

.assert     PF_PLACE = $30 .and PIECE_SIZE / HFS_BLOCK = 8, error, "HFS_PUT_PIECE: a place of 8: PF_PLACE's $10"

; The file is as long as the piece's end, if it was shorter
HFS_PIECE_SIZE:
            clc
            lda         HFS_PPOS
            adc         TASK_INBOX + RQ_COUNT
            sta         SD_POS
            lda         HFS_PPOS + 1
            adc         TASK_INBOX + RQ_COUNT + 1
            sta         SD_POS + 1
            lda         HFS_PPOS + 2
            adc         #0
            sta         SD_POS + 2
            lda         HFS_PPOS + 3
            adc         #0
            sta         SD_POS + 3
            jsr         HFS_AT_END
            bcc         :+
            jsr         HFS_SIZE_POS
:
            clc
            rts

; SD_POS = where block HFS_CL (3 bytes) of the file is in it
HFS_BLOCK_POS:
            stz         SD_POS
            lda         HFS_CL
            asl
            sta         SD_POS + 1
            lda         HFS_CL + 1
            rol
            sta         SD_POS + 2
            lda         HFS_CL + 2
            rol
            sta         SD_POS + 3
            rts

; The place of the piece being written of open file HFS_FID (it's kept for each file: others' requests come between a
; piece's): HFS_PLACE_GET: HFS_CL = it; HFS_PLACE_PUT: it = HFS_CL.  Modifies: .A, .X
HFS_PLACE_GET:
            ldx         HFS_FID
            lda         HFS_H_PL0,X
            sta         HFS_CL
            lda         HFS_H_PL1,X
            sta         HFS_CL + 1
            lda         HFS_H_PL2,X
            sta         HFS_CL + 2
            rts

HFS_PLACE_PUT:
            ldx         HFS_FID
            lda         HFS_CL
            sta         HFS_H_PL0,X
            lda         HFS_CL + 1
            sta         HFS_H_PL1,X
            lda         HFS_CL + 2
            sta         HFS_H_PL2,X
            rts

; The file has a block at SD_POS from here on: its clusters go on to there, with a hole before it if that's far past them;
; one that was in a hole is filled.  OUT: C = 0, SD_LBA = it; or C = 1, .A = E_NOSPC or a disk error.  Keeps SD_POS
HFS_REACH:
            jsr         HFS_FILE_BLOCK
            bcc         @done
            cmp         #HFS_IN_HOLE
            bne         :+
            jsr         HFS_FILL
            bra         @again
:
            cmp         #HFS_EOF
            bne         @fail
            lda         HFS_CL + 1                          ; (HFS_CL: the clusters between)
            ora         HFS_CL + 2
            ora         HFS_CL + 3
            bne         @hole
            lda         HFS_CL
            cmp         #HFS_REACH_MIN
            bcs         @hole
            jsr         HFS_GROW
@again:
            bcc         HFS_REACH
@done:
            rts

@hole:
            jsr         HFS_XNEW_HOLE
            lda         HFS_CL
            sta         HFS_XNEW + 4
            lda         HFS_CL + 1
            sta         HFS_XNEW + 5
            lda         HFS_CL + 2
            ora         HFS_CL + 3
            beq         :+
            lda         #$FF                                ; (65535 at most: the rest, the next time round)
            sta         HFS_XNEW + 4
            sta         HFS_XNEW + 5
:
            jsr         HFS_LAST_EXT
            bcs         @done
            jsr         HFS_APPEND_EXT
            bra         @again

@fail:
            sec
            rts

; ----------------------------------------------------------------------------
; Where a piece goes

; A place for piece HFS_PNUM's HFS_PN blocks.  OUT: C = 0: it's open file HFS_FID's (HFS_PLACE_GET); or C = 1, .A = error
HFS_PLACE:
            ldy         #HFS_E_PACK
            lda         (HFS_FP),Y
            bit         #PF_MAP
            bne         @mapped
            tax
            lda         HFS_PNUM
            ora         HFS_PNUM + 1
            ora         HFS_PNUM + 2
            bne         @map
            ldy         #HFS_E_SIZE                         ; Its first and only: a full one, in an empty file, will
            lda         (HFS_FP),Y                          ;   have more after it
            iny
            ora         (HFS_FP),Y
            iny
            ora         (HFS_FP),Y
            iny
            ora         (HFS_FP),Y
            bne         :+
            lda         TASK_INBOX + RQ_COUNT + 1
            cmp         #>PIECE_SIZE
            beq         @map
:
            stz         HFS_CL + 1
            stz         HFS_CL + 2
            stz         HFS_CL                              ; Where the old one isn't: block 0 ...
            txa
            and         #PF_BLOCKS
            beq         :+
            txa
            and         #PF_PLACE
            bne         :+
            lda         #8                                  ;   or 8
            sta         HFS_CL
:
            jsr         HFS_PLACE_PUT
            clc
            rts

@map:
            jsr         HFS_MAP_MAKE
            bcc         :+
            jmp         @done
:
@mapped:
            stz         HFS_CL
            stz         HFS_CL + 1
            stz         HFS_CL + 2
            lda         HFS_PN
            bne         :+
            jmp         @take                           ; (All zeros: it's nowhere)
:
            lda         HFS_BFID                            ; This file's free blocks known?
            cmp         HFS_FID
            beq         :+
            lda         #$FF                                ; (Its last region's)
            sta         HFS_BREG
            sta         HFS_BREG + 1
            jsr         HFS_SCAN_MAP
            bcc         :+
            jmp         @done
:
            jsr         HFS_BM_FIND
            bcc         @found
            jsr         HFS_BM_ROOM                         ; None so long here: enough free elsewhere?
            bcs         @new
            inc         HFS_BREG                            ; Then the next region, or the first after the last
            bne         :+
            inc         HFS_BREG + 1
:
            lda         HFS_BTOP
            cmp         HFS_BREG
            lda         HFS_BTOP + 1
            sbc         HFS_BREG + 1
            bcs         :+
            stz         HFS_BREG
            stz         HFS_BREG + 1
:
            jsr         HFS_SCAN_MAP
            bcs         @done
            jsr         HFS_BM_FIND
            bcc         @found
@new:
            inc         HFS_BTOP                            ; A new one, all free
            bne         :+
            inc         HFS_BTOP + 1
:
            lda         HFS_BTOP
            sta         HFS_BREG
            lda         HFS_BTOP + 1
            sta         HFS_BREG + 1
            jsr         HFS_BM_CLEAR
            clc
            lda         HFS_BFREE
            adc         #HFS_REGION - 1
            sta         HFS_BFREE
            bcc         :+
            inc         HFS_BFREE + 1
            bne         :+
            inc         HFS_BFREE + 2
:
            jsr         HFS_BM_FIND
@found:
            pha                                             ; (.A = its first block in the region)
            ldx         HFS_PN
            jsr         HFS_BM_MARK
            sec
            lda         HFS_BFREE
            sbc         HFS_PN
            sta         HFS_BFREE
            lda         HFS_BFREE + 1
            sbc         #0
            sta         HFS_BFREE + 1
            lda         HFS_BFREE + 2
            sbc         #0
            sta         HFS_BFREE + 2
            lda         HFS_BREG + 1                        ; HFS_CL = the region * 128 + that
            lsr
            sta         HFS_CL + 2
            lda         HFS_BREG
            ror
            sta         HFS_CL + 1
            lda         #0
            ror
            sta         HFS_CL
            pla
            ora         HFS_CL
            sta         HFS_CL
@take:
            jsr         HFS_PLACE_PUT
            clc
@done:
            rts

; The file whose entry is at HFS_FP: its pieces: HFS_PCNT = (its size + PIECE_SIZE - 1) / PIECE_SIZE.  Modifies: .A, .X, .Y
HFS_PIECES:
            ldy         #HFS_E_SIZE
            lda         (HFS_FP),Y
            cmp         #1                                  ; (C = 1: not 0)
            iny
            lda         (HFS_FP),Y
            adc         #>(PIECE_SIZE - 1)
            sta         HFS_PCNT
            iny
            lda         (HFS_FP),Y
            adc         #0
            sta         HFS_PCNT + 1
            iny
            lda         (HFS_FP),Y
            adc         #0
            ror                                             ; (The carry: a 33rd bit)
            sta         HFS_PCNT + 2
            ror         HFS_PCNT + 1
            ror         HFS_PCNT
            ldx         #3
:
            lsr         HFS_PCNT + 2
            ror         HFS_PCNT + 1
            ror         HFS_PCNT
            dex
            bne         :-
            rts

; SD_POS = the map's block that has piece HFS_PI's entry, and HFS_OFS = the entry's place in it.  Modifies: .A
HFS_MAP_POS:
            stz         SD_POS
            stz         SD_POS + 1
            lda         HFS_PI
            asl
            lda         HFS_PI + 1
            rol
            sta         SD_POS + 2
            lda         HFS_PI + 2
            rol
            sta         SD_POS + 3
            stz         HFS_OFS + 1
            lda         HFS_PI
            asl
            asl
            rol         HFS_OFS + 1
            sta         HFS_OFS
            rts

; The map's block with piece HFS_PI's entry, SD_LBA, in the metadata buffer, HFS_PTR -> the entry: as it is, or all zeros
; if it has had none of the file's pieces yet (HFS_PCNT of them).  OUT: C = 0; or C = 1, .A = a disk error
HFS_MAP_BLOCK:
            jsr         HFS_META_SAME
            bcc         @at
            lda         HFS_PI                              ; (Its first piece's number: are there more than that?)
            and         #<~(HFS_REGION - 1)
            cmp         HFS_PCNT
            lda         HFS_PI + 1
            sbc         HFS_PCNT + 1
            lda         HFS_PI + 2
            sbc         HFS_PCNT + 2
            bcs         @new
            jsr         HFS_META_GET
            bcs         @done
@at:
            jsr         HFS_META_AT
            clc
@done:
            rts

@new:
            lda         HFS_OFS
            pha
            lda         HFS_OFS + 1
            pha
            jsr         HFS_META_NEW
            tax                                             ; (Pulls keep C)
            pla
            sta         HFS_OFS + 1
            pla
            sta         HFS_OFS
            txa
            bcc         @at
            rts

; The piece just written, number HFS_PNUM, in the file's map: its place, and its form.  Any the file hasn't, before it, are
; zeros.  Then its old blocks are free.  OUT: C = 0; or C = 1, .A = error
HFS_MAP_PUT:
            jsr         HFS_PIECES
            ldx         #2
:
            lda         HFS_PNUM,X
            sta         HFS_PI,X
            dex
            bpl         :-
            jsr         HFS_MAP_POS
            jsr         HFS_REACH
            bcc         :+
            rts
:
            ldx         #2                                  ; Those between: from the first the file hasn't
:
            lda         HFS_PCNT,X
            sta         HFS_PI,X
            dex
            bpl         :-
@gap:
            jsr         HFS_GAP_LEFT
            bcs         @put
            jsr         HFS_MAP_POS
            jsr         HFS_FILE_BLOCK
            bcc         @zeros
            cmp         #HFS_IN_HOLE                        ; (A hole's are zeros)
            bne         @error
            lda         HFS_PI
            ora         #HFS_REGION - 1
            sta         HFS_PI
            jsr         HFS_PI_NEXT
            bra         @gap

@zeros:
            jsr         HFS_MAP_BLOCK
            bcs         @error
@zero:
            lda         #0
            ldy         #3
:
            sta         (HFS_PTR),Y
            dey
            bpl         :-
            jsr         HFS_META_CHANGED
            jsr         HFS_PI_NEXT
            lda         HFS_PI
            and         #HFS_REGION - 1
            beq         @gap
            jsr         HFS_GAP_LEFT
            bcs         @put
            jsr         HFS_MAP_POS
            jsr         HFS_META_AT
            bra         @zero

@error:
            sec
            rts

@put:
            ldx         #2
:
            lda         HFS_PNUM,X
            sta         HFS_PI,X
            dex
            bpl         :-
            jsr         HFS_MAP_POS
            jsr         HFS_FILE_BLOCK
            bcs         @error
            jsr         HFS_MAP_BLOCK
            bcs         @error
            ldy         #3                                  ; The old one's, if it had one
:
            lda         (HFS_PTR),Y
            sta         HFS_PPOS,Y
            dey
            bpl         :-
            lda         HFS_PNUM
            cmp         HFS_PCNT
            lda         HFS_PNUM + 1
            sbc         HFS_PCNT + 1
            lda         HFS_PNUM + 2
            sbc         HFS_PCNT + 2
            bcc         :+
            stz         HFS_PPOS + 3
:
            jsr         HFS_PLACE_GET
            ldy         #2
:
            lda         HFS_CL,Y
            sta         (HFS_PTR),Y
            dey
            bpl         :-
            ldy         #3
            lda         TASK_INBOX + RQ_PERM
            sta         (HFS_PTR),Y
            jsr         HFS_META_CHANGED
            jsr         HFS_META_FLUSH
            bcs         @error
            lda         #$FF                                ; (The part that's kept for reading: made again)
            sta         HFS_PFID
            lda         HFS_BFID
            cmp         HFS_FID
            bne         @ok
            lda         HFS_PPOS + 3
            and         #PF_BLOCKS
            beq         @ok
            sta         HFS_PN
            clc
            adc         HFS_BFREE
            sta         HFS_BFREE
            bcc         :+
            inc         HFS_BFREE + 1
            bne         :+
            inc         HFS_BFREE + 2
:
            lda         HFS_PPOS                            ; Its region: the one that's known?
            asl
            rol         HFS_PPOS + 1
            rol         HFS_PPOS + 2
            lda         HFS_PPOS + 1
            cmp         HFS_BREG
            bne         @ok
            lda         HFS_PPOS + 2
            cmp         HFS_BREG + 1
            bne         @ok
            lda         HFS_PPOS
            and         #HFS_REGION - 1
            ldx         HFS_PN
            jsr         HFS_BM_UNMARK
@ok:
            jsr         HFS_START                           ; (HFS_PPOS: the piece's start again)
            clc
            rts

; Is HFS_PI at HFS_PNUM, or past it?  OUT: C = 1: it is
HFS_GAP_LEFT:
            lda         HFS_PI
            cmp         HFS_PNUM
            lda         HFS_PI + 1
            sbc         HFS_PNUM + 1
            lda         HFS_PI + 2
            sbc         HFS_PNUM + 2
            rts

HFS_PI_NEXT:
            inc         HFS_PI
            bne         :+
            inc         HFS_PI + 1
            bne         :+
            inc         HFS_PI + 2
:
            rts

; HFS_PPOS = the start of the piece the request's offset is in.  Modifies: .A
HFS_START:
            stz         HFS_PPOS
            lda         TASK_INBOX + RQ_OFFSET + 1
            and         #<~>(PIECE_SIZE - 1)
            sta         HFS_PPOS + 1
            lda         TASK_INBOX + RQ_OFFSET + 2
            sta         HFS_PPOS + 2
            lda         TASK_INBOX + RQ_OFFSET + 3
            sta         HFS_PPOS + 3
            rts

; The file at HFS_FP, with one piece at most and no map, gets one, in its first block, with that piece in it: moved from
; there first, if that's where it is.  OUT: C = 0; or C = 1, .A = error
HFS_MAP_MAKE:
            ldy         #HFS_E_PACK
            lda         (HFS_FP),Y
            sta         HFS_PI + 1                          ; (Its form)
            and         #PF_BLOCKS
            beq         @map
            sta         HFS_PI + 2                          ; (Its blocks)
            lda         HFS_PI + 1
            and         #PF_PLACE
            bne         @map
            stz         HFS_PI                              ; (The block being moved)
@copy:
            jsr         @eighth
            jsr         HFS_REACH
            bcc         :+
            jmp         @done
:
            lda         HFS_PI
            asl
            sta         SD_POS + 1
            jsr         HFS_PIECE_BLOCK
            bcc         :+
            jmp         @done
:
            ldy         #0                                  ; (By way of the block of zeros: finding where it goes may
            lda         SD_CACHE                            ;   take the block buffer)
            sta         HFS_PTR
            lda         SD_CACHE + 1
            sta         HFS_PTR + 1
:
            lda         (HFS_PTR),Y
            sta         HFS_ZEROS,Y
            iny
            bne         :-
            inc         HFS_PTR + 1
:
            lda         (HFS_PTR),Y
            sta         HFS_ZEROS + $100,Y
            iny
            bne         :-
            jsr         @eighth
            jsr         HFS_FILE_BLOCK
            bcs         @done
            MOVR        SD_BUF, HFS_ZBUF
            lda         HFS_CARD
            sta         SD_DEV
            jsr         SD_WRITE_BLOCK
            bcs         @done
            inc         HFS_PI
            lda         HFS_PI
            cmp         HFS_PI + 2
            bcc         @copy
            lda         HFS_PI + 1
            ora         #PF_PLACE & (8 << 1)
            sta         HFS_PI + 1
            jsr         @entry
            bcs         @done
@map:
            stz         SD_POS
            stz         SD_POS + 1
            stz         SD_POS + 2
            stz         SD_POS + 3
            jsr         HFS_REACH
            bcs         @done
            jsr         HFS_META_NEW
            bcs         @done
            lda         HFS_PI + 1
            and         #PF_PLACE
            lsr
            sta         HFS_MBUF
            lda         HFS_PI + 1
            and         #<~PF_PLACE
            sta         HFS_MBUF + 3
            jsr         HFS_META_FLUSH
            bcs         @done
            lda         #PF_MAP
            sta         HFS_PI + 1
            lda         #$FF
            sta         HFS_PFID
            sta         HFS_BFID
@entry:                                                     ; (The entry's form: on the disk)
            lda         HFS_PI + 1
            ldy         #HFS_E_PACK
            sta         (HFS_FP),Y
            jsr         HFS_ENT_PUT
            bcs         @done
            jmp         HFS_META_FLUSH

@eighth:                                                    ; (Where the block goes: 8 on)
            stz         SD_POS
            stz         SD_POS + 2
            stz         SD_POS + 3
            lda         HFS_PI
            ora         #8
            asl
            sta         SD_POS + 1
@done:
            rts

; ----------------------------------------------------------------------------
; A region's free blocks

; Region HFS_BREG's blocks that open file HFS_FID's pieces have, marked in HFS_BM ($FFFF: its last region's, and HFS_BREG =
; that); HFS_BTOP = its last region; HFS_BFREE = the free blocks of them all.  OUT: C = 0; or C = 1, .A = a disk error
HFS_SCAN_MAP:
            lda         #$FF
            sta         HFS_BFID
            stz         HFS_BANY
            lda         HFS_BREG
            and         HFS_BREG + 1
            inc         a
            bne         :+
            dec         HFS_BANY
            stz         HFS_BREG
            stz         HFS_BREG + 1
:
            jsr         HFS_BM_CLEAR
            stz         HFS_BTOP
            stz         HFS_BTOP + 1
            stz         HFS_BFREE                           ; (Those used, for now)
            stz         HFS_BFREE + 1
            stz         HFS_BFREE + 2
            jsr         HFS_PIECES
            stz         SD_POS
            stz         SD_POS + 1
            stz         SD_POS + 2
            stz         SD_POS + 3
@block:
            lda         HFS_PCNT
            ora         HFS_PCNT + 1
            ora         HFS_PCNT + 2
            bne         :+
            jmp         @end
:
            jsr         HFS_FILE_BLOCK
            bcs         :+
            jsr         HFS_LOAD
            bcc         @here
            rts
:
            cmp         #HFS_IN_HOLE                        ; (All zeros: none of its pieces are anywhere)
            bne         :+
            jmp         @next
:
            cmp         #HFS_EOF
            bne         :+
            jmp         @next
:
            sec
            rts

@here:
            MOVR        HFS_PTR, SD_CACHE
            ldx         #HFS_REGION                         ; Its pieces, or as many as are left
            lda         HFS_PCNT + 1
            ora         HFS_PCNT + 2
            bne         @entry
            lda         HFS_PCNT
            cmp         #HFS_REGION
            bcs         @entry
            tax
@entry:
            ldy         #3
            lda         (HFS_PTR),Y
            and         #PF_BLOCKS
            beq         @pass
            sta         HFS_BN
            clc
            adc         HFS_BFREE
            sta         HFS_BFREE
            bcc         :+
            inc         HFS_BFREE + 1
            bne         :+
            inc         HFS_BFREE + 2
:
            lda         (HFS_PTR)                           ; Its region
            asl
            ldy         #1
            lda         (HFS_PTR),Y
            rol
            sta         HFS_BR
            iny
            lda         (HFS_PTR),Y
            rol
            sta         HFS_BR + 1
            lda         HFS_BTOP                            ; The last so far?
            cmp         HFS_BR
            lda         HFS_BTOP + 1
            sbc         HFS_BR + 1
            bcs         :+
            lda         HFS_BR
            sta         HFS_BTOP
            lda         HFS_BR + 1
            sta         HFS_BTOP + 1
            bit         HFS_BANY
            bpl         :+
            sta         HFS_BREG + 1
            lda         HFS_BR
            sta         HFS_BREG
            phx
            jsr         HFS_BM_CLEAR
            plx
:
            lda         HFS_BR
            cmp         HFS_BREG
            bne         @pass
            lda         HFS_BR + 1
            cmp         HFS_BREG + 1
            bne         @pass
            phx
            lda         (HFS_PTR)
            and         #HFS_REGION - 1
            ldx         HFS_BN
            jsr         HFS_BM_MARK
            plx
@pass:
            clc
            lda         HFS_PTR
            adc         #4
            sta         HFS_PTR
            bcc         :+
            inc         HFS_PTR + 1
:
            dex
            beq         :+
            jmp         @entry
:
@next:
            sec                                             ; The next block of the map's
            lda         HFS_PCNT
            sbc         #HFS_REGION
            sta         HFS_PCNT
            lda         HFS_PCNT + 1
            sbc         #0
            sta         HFS_PCNT + 1
            lda         HFS_PCNT + 2
            sbc         #0
            sta         HFS_PCNT + 2
            bcc         @end
            inc         SD_POS + 2
            bne         :+
            inc         SD_POS + 3
:
            jmp         @block

@end:
            lda         HFS_BTOP + 1                        ; The free ones: (its last region + 1) * 127, less those
            lsr
            sta         HFS_PCNT + 2
            lda         HFS_BTOP
            ror
            sta         HFS_PCNT + 1
            lda         #0
            ror
            sta         HFS_PCNT
            clc
            lda         HFS_BFREE                           ; (128 * the last, + 127, - the last, - those used)
            adc         HFS_BTOP
            sta         HFS_BFREE
            lda         HFS_BFREE + 1
            adc         HFS_BTOP + 1
            sta         HFS_BFREE + 1
            bcc         :+
            inc         HFS_BFREE + 2
:
            sec
            lda         HFS_PCNT
            sbc         HFS_BFREE
            sta         HFS_BFREE
            lda         HFS_PCNT + 1
            sbc         HFS_BFREE + 1
            sta         HFS_BFREE + 1
            lda         HFS_PCNT + 2
            sbc         HFS_BFREE + 2
            sta         HFS_BFREE + 2
            clc
            lda         HFS_BFREE
            adc         #HFS_REGION - 1
            sta         HFS_BFREE
            lda         HFS_BFREE + 1
            adc         #0
            sta         HFS_BFREE + 1
            lda         HFS_BFREE + 2
            adc         #0
            sta         HFS_BFREE + 2
            lda         HFS_FID
            sta         HFS_BFID
            clc
            rts

; Has the file enough free blocks in its regions, one in eight, for a look at another?  OUT: C = 0: it has.  Modifies: .A
HFS_BM_ROOM:
            lda         HFS_BTOP                            ; (Not with one region: that's the one looked at)
            ora         HFS_BTOP + 1
            beq         @no
            lda         HFS_BFREE + 2                       ; HFS_BFREE / 16 > the last region's number?
            sta         HFS_PCNT + 2
            lda         HFS_BFREE + 1
            sta         HFS_PCNT + 1
            lda         HFS_BFREE
            ldx         #4
:
            lsr         HFS_PCNT + 2
            ror         HFS_PCNT + 1
            ror
            dex
            bne         :-
            sta         HFS_PCNT
            lda         HFS_BTOP
            cmp         HFS_PCNT
            lda         HFS_BTOP + 1
            sbc         HFS_PCNT + 1
            lda         #0
            sbc         HFS_PCNT + 2
            rts

@no:
            sec
            rts

; HFS_BM: all free, but the map's
HFS_BM_CLEAR:
            ldx         #HFS_REGION / 8 - 1
:
            stz         HFS_BM,X
            dex
            bpl         :-
            lda         #1
            sta         HFS_BM
            rts

; HFS_PN free blocks in a row in HFS_BM: the first there are.  OUT: C = 0: .A = the first of them; or C = 1: there are none
HFS_BM_FIND:
            stz         HFS_BI
@used:
            stz         HFS_BN
@bit:
            lda         HFS_BI
            bmi         @none                               ; (HFS_REGION)
            jsr         HFS_BM_BIT
            inc         HFS_BI
            and         HFS_BM,X
            bne         @used
            inc         HFS_BN
            lda         HFS_BN
            cmp         HFS_PN
            bne         @bit
            sec
            lda         HFS_BI
            sbc         HFS_PN
            clc
            rts

@none:
            sec
            rts

; .X blocks (one at least) from .A on taken in HFS_BM; HFS_BM_UNMARK: free again
HFS_BM_MARK:
            sta         HFS_BI
            stx         HFS_BN
:
            jsr         HFS_BM_BIT
            ora         HFS_BM,X
            sta         HFS_BM,X
            inc         HFS_BI
            bmi         :+                                  ; (A damaged map's may go past it)
            dec         HFS_BN
            bne         :-
:
            rts

HFS_BM_UNMARK:
            sta         HFS_BI
            stx         HFS_BN
:
            jsr         HFS_BM_BIT
            eor         #$FF
            and         HFS_BM,X
            sta         HFS_BM,X
            inc         HFS_BI
            bmi         :+
            dec         HFS_BN
            bne         :-
:
            rts

; Block HFS_BI's bit, .A, in byte HFS_BM + .X
HFS_BM_BIT:
            lda         HFS_BI
            and         #7
            tax
            lda         HFS_BITS,X
            pha
            lda         HFS_BI
            lsr
            lsr
            lsr
            tax
            pla
            rts

; ----------------------------------------------------------------------------
; Its length

; The file at HFS_FP (at HFS_LOC) made as long as the record says (HFS_WSTAT_LEN: not a longer one, which is the kernel's to
; write): its size; none of its pieces is written again (a reader stops at the end).  Then the clusters after the last
; region with a piece in it are freed.  OUT: C = 0; or C = 1, .A = error
HFS_PIECE_CUT:
            ldx         #$FF
            stx         HFS_PFID
            stx         HFS_BFID
            ldy         #HFS_E_SIZE                         ; Longer?  As it is?
            ldx         #0
            stz         HFS_T4
            sec
:
            lda         (HFS_FP),Y
            sbc         HFS_STAT + SR_LENGTH,X
            ora         HFS_T4                              ; (C kept)
            sta         HFS_T4
            iny
            inx
            txa
            eor         #4
            bne         :-
            bcs         :+
            jmp         @longer
:
            lda         HFS_T4
            bne         :+
            clc
            rts
:
            lda         HFS_STAT + SR_LENGTH
            ora         HFS_STAT + SR_LENGTH + 1
            ora         HFS_STAT + SR_LENGTH + 2
            ora         HFS_STAT + SR_LENGTH + 3
            bne         :+
            jmp         HFS_TRUNCATE
:
            jsr         HFS_CUT_SIZE
            bcc         :+
            jmp         @done
:
            ldy         #HFS_E_PACK
            lda         (HFS_FP),Y
            and         #PF_MAP
            bne         :+
            clc
            rts
:
            lda         #$FF
            sta         HFS_BREG
            sta         HFS_BREG + 1
            jsr         HFS_SCAN_MAP
            bcs         @done
            jsr         HFS_PIECES                          ; (Its map's last block may be after all of them)
            sec
            lda         HFS_PCNT
            sbc         #1
            sta         HFS_PI
            lda         HFS_PCNT + 1
            sbc         #0
            sta         HFS_PI + 1
            lda         HFS_PCNT + 2
            sbc         #0
            sta         HFS_PI + 2
            jsr         HFS_MAP_POS                         ; (SD_POS + 2: its region)
            lda         HFS_BTOP
            cmp         SD_POS + 2
            lda         HFS_BTOP + 1
            sbc         SD_POS + 3
            bcs         :+
            lda         SD_POS + 2
            sta         HFS_BTOP
            lda         SD_POS + 3
            sta         HFS_BTOP + 1
:
            clc                                             ; HFS_KEEP = the clusters to there: (that region + 1) * 128
            lda         HFS_BTOP                            ;   >> the shift
            adc         #1
            sta         HFS_KEEP + 1
            lda         HFS_BTOP + 1
            adc         #0
            sta         HFS_KEEP + 2
            stz         HFS_KEEP + 3
            rol         HFS_KEEP + 3
            stz         HFS_KEEP
            ldx         HFS_SHIFT
            inx                                             ; (* 256, so far)
:
            lsr         HFS_KEEP + 3
            ror         HFS_KEEP + 2
            ror         HFS_KEEP + 1
            ror         HFS_KEEP
            dex
            bne         :-
            lda         #$FF
            sta         HFS_BFID
            jmp         HFS_CUT_KEEP

@longer:
            lda         #E_INVAL
            sec
@done:
            rts

.assert     HFS_REGION = 128 .and HFS_BLOCK = 4 * HFS_REGION, error, "A region: the pieces a block of the map has"
