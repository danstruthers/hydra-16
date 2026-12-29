; ****************************************************************************
; HydraFS's compressed files (in hfs.s: the storage driver's second bank): docs/design/plans/COMPRESS.md.  The kernel
; packs and unpacks (kernel/pack.s); here is only where each piece is.
;   A compressed file (HFS_M_PACKED) is in pieces of PIECE_SIZE bytes (the last may have fewer), each packed on its own,
; or as it is if that takes no more blocks.  A piece's form (PF_*) is a byte: whether it's packed, and its blocks: 0,
; none: its bytes are all zeros.  The entry's size is the file's own, unpacked, and its extents are its clusters'.
;   One piece at most: it's from the file's first block on, and HFS_E_PACK is its form.  More: HFS_E_PACK is PF_MAP, and
; every 128th block of the file, from its first, is the map's (or empty), never a piece's: block 128 k has the entries of
; pieces 128 k to 128 k + 127, 4 bytes each: the piece's first block in the file (3 bytes), then its form.  A piece's
; blocks are in a row, and never on both sides of one of the map's.  (So a piece's entry is found with no search; and as
; a piece takes a block at least, the map's block 128 k is among the file's by the time piece 128 k is.)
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
            stz         HFS_CL                              ; The one it has
            stz         HFS_CL + 1
            stz         HFS_CL + 2
            ldx         SD_POS + 1
            bne         @bad
            ldx         SD_POS + 2
            bne         @bad
            ldx         SD_POS + 3
            bne         @bad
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
            jsr         HFS_PIECE_BLOCK
            ldx         #3                                  ; (C kept)
:
            ldy         HFS_PPOS,X
            sty         SD_POS,X
            dex
            bpl         :-
            bcs         @fail
            lda         SD_POS + 3                          ; Its 16 pieces' entries: 64 bytes, from 64 * (n / 16 mod 8)
            sta         HFS_PWIN + 1
            lda         SD_POS + 2
            sta         HFS_PWIN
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

.assert     PIECE_SIZE = 4096 .and HFS_PMAP_SIZE = 64 .and HFS_BLOCK = 512, error, "HFS_PIECE_AT: the map's places"
