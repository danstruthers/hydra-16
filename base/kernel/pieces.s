; ****************************************************************************
; pieces.s - compressed files (BIOS ROM page 11: far calls; docs/design/plans/COMPRESS.md): those whose server answered the
; open with QT_COMPRESS.  Its READs come here from file.s through pack.s (K_Z_RW), which has the codec, and finds, maps
; and locks the channel's bank.
;   A file is in pieces of PIECE_SIZE bytes, each packed on its own.  The bank has a piece at a time: its bytes unpacked at
; RING, from its packed ones at ZP_BUF.  The server says where each is and how it's kept (RF_PACKED: layout.inc), and never
; packs or unpacks.

.include "kdefs.inc"
.include "pack.inc"

PIECE_LOW       = >(PIECE_SIZE - 1)                         ; An offset's second byte: the place in its piece
.assert     <PIECE_SIZE = 0 .and (>RING & PIECE_LOW) = 0 .and <ZP_BUF = 0, error, "pieces.s: a place in a piece"
.assert     PF_PACKED = $80, error, "pieces.s: a form's top bit"

.segment "KCODE_P11"

; A READ of the file on channel F_CH, its bank mapped and locked, its request loaded: ZS_LEFT bytes at most from the
; request's offset to ZS_BUF, and the channel's offset on.  OUT: C = 0; or C = 1, .A = the error (ZS_TOTAL: what was read
; before it)
z_pread:
            ldx         #3
:
            lda         TA_REQ + RQ_OFFSET,X
            sta         ZS_OFS,X
            dex
            bpl         :-
@more:
            lda         ZS_LEFT
            ora         ZS_LEFT + 1
            bne         :+
            jmp         @end
:
            lda         ZS_PLEN                             ; The piece it's in: here already?
            ora         ZS_PLEN + 1
            beq         @get
            lda         ZS_OFS + 1
            and         #<~PIECE_LOW
            cmp         ZS_PLACE
            bne         @get
            lda         ZS_OFS + 2
            cmp         ZS_PLACE + 1
            bne         @get
            lda         ZS_OFS + 3
            cmp         ZS_PLACE + 2
            beq         @have
@get:
            jsr         p_get
            bcs         @over
@have:
            lda         ZS_OFS                              ; ZS_N = the piece's from here on (none: the file's end) ...
            sta         K_PTR
            lda         ZS_OFS + 1
            and         #PIECE_LOW
            sta         K_PTR + 1
            sec
            lda         ZS_PLEN
            sbc         K_PTR
            sta         ZS_N
            tax
            lda         ZS_PLEN + 1
            sbc         K_PTR + 1
            sta         ZS_N + 1
            bcc         @end
            ora         ZS_N
            beq         @end
            cpx         ZS_LEFT                             ;   as many as are wanted
            lda         ZS_N + 1
            sbc         ZS_LEFT + 1
            bcc         :+
            lda         ZS_LEFT
            sta         ZS_N
            lda         ZS_LEFT + 1
            sta         ZS_N + 1
:
            lda         K_PTR + 1
            ora         #>RING
            sta         K_PTR + 1
            FARCALL     z_given
            clc
            lda         ZS_OFS
            adc         ZS_N
            sta         ZS_OFS
            lda         ZS_OFS + 1
            adc         ZS_N + 1
            sta         ZS_OFS + 1
            bcc         :+
            inc         ZS_OFS + 2
            bne         :+
            inc         ZS_OFS + 3
:
            jmp         @more

@end:
            clc
@over:                                                      ; The channel's offset: where it got to
            php
            pha
            ldx         #3
:
            lda         ZS_OFS,X
            sta         TA_REQ + RQ_OFFSET,X
            dex
            bpl         :-
            FARCALL     f_setoff
            pla
            plp
            rts

; The piece byte ZS_OFS is in, at RING: its blocks from the server, one at a time, and unpacked; or as they are; or zeros.
; OUT: C = 0: ZS_PLACE, ZS_PLEN (0: it's past the file's end); or C = 1, .A = the error (E_IO: it's damaged)
p_get:
            stz         ZS_PLEN                             ; (None there till it's whole)
            stz         ZS_PLEN + 1
            lda         #RF_PACKED
            tsb         TA_REQ + RQ_FLAGS
            lda         #R_READ
            sta         TA_REQ + RQ_TYPE
            stz         TA_REQ + RQ_OFFSET
            lda         ZS_OFS + 1
            and         #<~PIECE_LOW
            sta         ZS_PLACE
            sta         TA_REQ + RQ_OFFSET + 1
            lda         ZS_OFS + 2
            sta         ZS_PLACE + 1
            sta         TA_REQ + RQ_OFFSET + 2
            lda         ZS_OFS + 3
            sta         ZS_PLACE + 2
            sta         TA_REQ + RQ_OFFSET + 3
            stz         TA_REQ + RQ_BUF
            lda         #>ZP_BUF
            sta         TA_REQ + RQ_BUF + 1
            stz         ZS_GOT                              ; (The pages that have come)
@block:
            stz         TA_REQ + RQ_COUNT
            lda         #>512
            sta         TA_REQ + RQ_COUNT + 1
            stz         TA_REQ + RQ_DONE
            stz         TA_REQ + RQ_DONE + 1
            FARCALL     f_send
            bcc         :+
            rts
:
            lda         TA_REQ + RQ_COUNT                   ; Its length: past the file's end?
            ora         TA_REQ + RQ_COUNT + 1
            bne         :+
            clc
            rts
:
            lda         TA_REQ + RQ_COUNT + 1
            cmp         #>PIECE_SIZE + 1
            bcc         :+
            jmp         @bad
:
            lda         TA_REQ + RQ_PERM                    ; Its form: its pages, 16 at most, 14 if it's packed
            and         #PF_BLOCKS
            asl
            sta         ZS_WANT
            beq         @zeros
            ldx         #>PIECE_SIZE + 1
            bit         TA_REQ + RQ_PERM
            bpl         :+
            ldx         #>(PIECE_SIZE - 512) + 1
:
            cpx         ZS_WANT
            bcc         @bad
            beq         @bad
            lda         TA_REQ + RQ_DONE                    ; (A whole block came)
            bne         @bad
            lda         TA_REQ + RQ_DONE + 1
            cmp         #>512
            bne         @bad
            lda         ZS_GOT                              ; The first, and not packed: to RING, and the rest there
            bne         @next
            bit         TA_REQ + RQ_PERM
            bmi         @next
            lda         #>RING
            sta         TA_REQ + RQ_BUF + 1
            ldy         #0
:
            lda         ZP_BUF,Y
            sta         RING,Y
            lda         ZP_BUF + $100,Y
            sta         RING + $100,Y
            iny
            bne         :-
@next:
            lda         #>512
            clc
            adc         TA_REQ + RQ_BUF + 1
            sta         TA_REQ + RQ_BUF + 1
            inc         TA_REQ + RQ_OFFSET + 1
            inc         TA_REQ + RQ_OFFSET + 1
            inc         ZS_GOT
            inc         ZS_GOT
            lda         ZS_GOT
            cmp         ZS_WANT
            bcs         :+
            jmp         @block
:
            bit         TA_REQ + RQ_PERM
            bpl         @plain
            FARCALL     z_unpiece
            bcs         @bad
            bra         @there

@bad:
            lda         #E_IO
            sec
            rts

@zeros:
            stz         K_PTR
            lda         #>RING
            sta         K_PTR + 1
            ldx         #>PIECE_SIZE
            lda         #0
            tay
:
            sta         (K_PTR),Y
            iny
            bne         :-
            inc         K_PTR + 1
            dex
            bne         :-
            bra         @there

@plain:                                                     ; (Are there as many as its length?)
            lda         TA_REQ + RQ_COUNT
            cmp         #1
            lda         TA_REQ + RQ_COUNT + 1
            adc         #0
            cmp         ZS_WANT
            beq         @there
            bcs         @bad
@there:
            lda         TA_REQ + RQ_COUNT
            sta         ZS_PLEN
            lda         TA_REQ + RQ_COUNT + 1
            sta         ZS_PLEN + 1
            clc
            rts
