; ****************************************************************************
; pack.s - compressed streams, and the codec (BIOS ROM page 10: far calls; docs/design/plans/COMPRESS.md).  (Files: pieces.s)
;
; A channel can have its bytes packed as they're written and unpacked as they're read: OPEN's and CREATE's
; O_COMPRESS, or COMPRESS on an fd that's open.  K_CH_MODE has a bit for each way (CHZ_IN, CHZ_OUT), and file.s sends
; the channel's READs and WRITEs here.  Each way has a bank of the shared RAM (K_CH_ZIN, K_CH_ZOUT: its ID), so that
; whichever task has the channel finds it; the call maps it at $8000 while it works, the caller's own bank and U put
; back after.
;
; A stream is Z_MAGIC, then records, and an end record (the plain length 0).  A record:
;   0  2   its bytes, plain (1-Z_PIECE)
;   2  2   its bytes, packed; bit 15: they're the plain ones (packing them didn't make them fewer)
;   4  2   a CRC-16 (CCITT) of the whole stream so far: each record's first 4 bytes and its packed bytes, from $FFFF on
;   6      the packed bytes
; Each WRITE is a record or more, sent as the call ends: nothing's kept back.  Both ends keep the last 4K of plain
; bytes in a ring at $8000, and a record never runs past the ring's end.
;   The packed bytes: a byte of flags for each eight items, the first item's bit 7.  1: a plain byte.  0: a match, 2
; bytes or 3: its place in the ring (12 bits: its low byte, then its high 4 in the next byte's low 4), its length less 3
; in the high 4; 15 there: a third byte, the length less 18.  A match's place is where it is, not how far back.
;
; A read that has some of a record waits for the rest in the bank, so READ_NOW and a note lose nothing.  The packer's
; table has the last place each of 1,024 hashes of three bytes was seen.
;
; A compressed file (QT_COMPRESS in what its server answered the open with: HydraFS's) is in pieces of 4K instead, each
; packed on its own, so its READs go anywhere in it (pieces.s).  It has a bank from its first READ on (not its open: a STAT
; opens it too).
;   Its zero page: r2-r13, kept in the bank as it packs and unpacks (the kernel's own callers of READ have some in use).

.include "kdefs.inc"
.include "pack.inc"

ip              = r2                                        ; The packer's and the unpacker's: in ...
op              = r3                                        ;   out ...
mp              = r4                                        ;   a match ...
hl              = r5                                        ;   the table's low bytes, a page of them ...
hh              = r6                                        ;   and its high ...
fp              = r7                                        ;   the flags' place ...
end             = r8                                        ;   the end ...
lim             = r9                                        ;   the last place three bytes start, + 1 ...
flags           = r10                                       ;   the flags ...
len             = r10 + 1                                   ;   a length ...
max             = r11                                       ;   the most it can be ...
tmp             = r11 + 1

.segment "KCODE_P10"

; ****************************************************************************
; A channel's READ or WRITE

; A READ or WRITE of packed channel F_CH (file.s: f_rw, the request loaded).  IN: .A = R_READ or R_WRITE; r0, r1, the
; caller's.  OUT: READ's and WRITE's
K_Z_RW:
            pha
            cmp         #R_READ
            bne         :+
            jsr         z_first
            bcs         @fail
            lda         #R_READ
:
            jsr         z_enter
            bcs         @fail
            lda         r0
            sta         ZS_BUF
            lda         r0 + 1
            sta         ZS_BUF + 1
            lda         r1
            sta         ZS_LEFT
            lda         r1 + 1
            sta         ZS_LEFT + 1
            stz         ZS_TOTAL
            stz         ZS_TOTAL + 1
            pla
            cmp         #R_WRITE
            beq         @write
            lda         ZS_FILE
            bne         @pieces
            jsr         z_read
            jmp         z_leave

@pieces:
            FARCALL     z_pread
            bcs         :+
            jsr         z_done
            jmp         z_leave
:
            jsr         z_error
            jmp         z_leave

@write:
            jsr         z_write
            jmp         z_leave

@fail:
            plx
            sec
            rts

; Channel F_CH's first READ, if it's a compressed file's: a bank for it (none was needed till now).  OUT: C = 0; or C = 1,
; .A = E_NOMEM
z_first:
            jsr         z_bank
            bne         @ok
            FARCALL     f_pieces
            cmp         #0
            beq         @ok                                 ; (A stream's that has ended: z_enter says so)
            KCALL_FAR   K_SHB_NEW_K
            bcs         @done
            pha
            lda         #2
            jsr         z_start
            pla
            sta         K_TMP
            ldx         F_CH
            ldy         T_REGISTER
            php
            sei
            K0_GET      {K_CH_ZIN,X}
            bne         @lost
            lda         K_TMP
            K0_PUT      {K_CH_ZIN,X}
            plp
@ok:
            clc
@done:
            rts

@lost:                                                      ; (Another task's first READ of it: the bank's that one's)
            plp
            lda         K_TMP
            KCALL_FAR   K_SHB_FREE_K
            clc
            rts

; Channel F_CH's bank for a READ (.A = R_READ) or a WRITE at $8000, and locked, once no other task has it.  OUT: C = 0;
; or C = 1, .A = E_BADF (it's packed no more), E_INTR, E_AGAIN.  z_leave after
z_enter:
            sta         TA_REQ + RQ_TYPE
            stz         K_CNT                               ; (<> 0: it waited)
@look:
            lda         RAM_BANK                            ; (The caller's, to be put back)
            sta         K_TMP
            lda         U_REGISTER
            sta         K_TMP2
            lda         TA_REQ + RQ_TYPE
            jsr         z_index
            ldy         T_REGISTER
            php                                             ; (Found and locked as one: it can't be given back, and
            sei                                             ;   be another's, between)
            K0_GET      {K_CH_ZIN,X}
            tax
            beq         @badf
            lsr
            lsr
            lsr
            lsr
            sta         U_REGISTER
            txa
            and         #$0F
            ora         #SHARED_BANK
            sta         RAM_BANK
            lda         ZS_LOCK
            bne         @busy
            tya
            and         #TASKS - 1
            inc         a
            sta         ZS_LOCK
            plp
            lda         K_TMP
            sta         ZS_UBANK
            lda         K_TMP2
            sta         ZS_UU
            lda         K_CNT                               ; It waited: the offset may have moved
            beq         :+
            lda         TA_REQ + RQ_FLAGS
            pha
            FARCALL     f_chload
            pla
            sta         TA_REQ + RQ_FLAGS
:
            clc
            rts

@busy:
            lda         K_TMP2
            sta         U_REGISTER
            lda         K_TMP
            sta         RAM_BANK
            plp
            lda         TA_REQ + RQ_FLAGS
            and         #RF_NONBLOCK
            bne         @again
            lda         #1                                  ; (Seldom: two tasks reading one stream)
            ldx         #0
            FARCALL     K_SLEEP
            bit         TK_NOTED
            bmi         @intr
            lda         #1
            sta         K_CNT
            jmp         @look

@badf:
            plp
            FAIL        E_BADF

@again:
            FAIL        E_AGAIN

@intr:
            FAIL        E_INTR

; The end of a call: the lock off, the caller's bank back.  Keeps .A, .X, C.  (The bank and U looked at first: with the
; lock off, the next task's go there)
z_leave:
            pha
            lda         ZS_UU
            ldy         ZS_UBANK
            stz         ZS_LOCK
            sta         U_REGISTER
            sty         RAM_BANK
            pla
            rts

; .X = channel F_CH's place in K_CH_ZIN, or (.A = R_WRITE) in K_CH_ZOUT, which follows it.  Modifies .A
z_index:
            cmp         #R_WRITE
            bne         :+
            lda         #K_CH_ZOUT - K_CH_ZIN
            bra         :++
:
            lda         #0
:
            clc
            adc         F_CH
            tax
            rts

.assert     K_CH_ZOUT - K_CH_ZIN + CH_MAX <= 256, error, "pack.s: z_index"

; .A = channel F_CH's bank for request .A (R_READ, R_WRITE).  OUT: Z = 1: it has none.  Modifies .X, .Y
z_bank:
            jsr         z_index
            ldy         T_REGISTER
            php
            sei
            K0_GET      {K_CH_ZIN,X}
            plp
            cmp         #0
            rts

; Shared bank .A at $8000.  Keeps .X, .Y
z_map:
            pha
            lsr
            lsr
            lsr
            lsr
            sta         U_REGISTER
            pla
            and         #$0F
            ora         #SHARED_BANK
            sta         RAM_BANK
            rts

; Has the stream in shared bank .A anything a READ would have at once, whatever its server says (FD_WAIT: file.s)?
; OUT: .A = 1, or 0
K_Z_READY:
            ldx         RAM_BANK
            ldy         U_REGISTER
            jsr         z_map
            lda         ZS_HAVE
            ora         ZS_HAVE + 1
            ora         ZS_ERR
            beq         :+
            lda         #1
:
            stx         RAM_BANK
            sty         U_REGISTER
            rts

; ****************************************************************************
; Reading

; ZS_LEFT bytes at most to ZS_BUF.  It waits for the first (unless it's not to); then what there is
z_read:
            lda         ZS_LEFT
            ora         ZS_LEFT + 1
            bne         :+
            jmp         z_done
:
            lda         ZS_HAVE
            ora         ZS_HAVE + 1
            beq         @more
            ldx         ZS_HAVE                             ; As many as there are, or as are wanted
            lda         ZS_HAVE + 1
            cpx         ZS_LEFT
            sbc         ZS_LEFT + 1
            ldx         ZS_HAVE
            lda         ZS_HAVE + 1
            bcc         :+
            ldx         ZS_LEFT
            lda         ZS_LEFT + 1
:
            stx         ZS_N
            sta         ZS_N + 1
            lda         ZS_AT
            sta         K_PTR
            lda         ZS_AT + 1
            sta         K_PTR + 1
            lda         ZS_BUF
            sta         K_PTR2
            lda         ZS_BUF + 1
            sta         K_PTR2 + 1
            jsr         z_give
            clc
            lda         ZS_AT
            adc         ZS_N
            sta         ZS_AT
            lda         ZS_AT + 1
            adc         ZS_N + 1
            sta         ZS_AT + 1
            sec
            lda         ZS_HAVE
            sbc         ZS_N
            sta         ZS_HAVE
            lda         ZS_HAVE + 1
            sbc         ZS_N + 1
            sta         ZS_HAVE + 1
            jsr         z_moved
            bra         z_read

@more:
            lda         ZS_TOTAL                            ; Some already: the rest only if it's there now
            ora         ZS_TOTAL + 1
            tax
            lda         ZS_ERR
            bne         @over
            txa
            beq         :+
            lda         #RF_NONBLOCK
            tsb         TA_REQ + RQ_FLAGS
:
            jsr         z_fill
            bcs         :+
            jmp         z_read
:
            bra         z_error

@over:                                                      ; The end, or what stopped it: once it's all been read
            cpx         #0
            bne         z_done
            cmp         #Z_END
            beq         z_done
            sec
            rts

; For a file's READ (pieces.s): ZS_N bytes at K_PTR to the caller's, and all that goes on with them
z_given:
            lda         ZS_BUF
            sta         K_PTR2
            lda         ZS_BUF + 1
            sta         K_PTR2 + 1
            jsr         z_give
            jmp         z_moved

; An error .A: but what was moved, if anything was
z_error:
            tax
            lda         ZS_TOTAL
            ora         ZS_TOTAL + 1
            bne         z_done
            txa
            sec
            rts

z_done:
            lda         ZS_TOTAL
            ldx         ZS_TOTAL + 1
            clc
            rts

; ZS_N done: the buffer, the total and what's left
z_moved:
            clc
            lda         ZS_BUF
            adc         ZS_N
            sta         ZS_BUF
            lda         ZS_BUF + 1
            adc         ZS_N + 1
            sta         ZS_BUF + 1
            clc
            lda         ZS_TOTAL
            adc         ZS_N
            sta         ZS_TOTAL
            lda         ZS_TOTAL + 1
            adc         ZS_N + 1
            sta         ZS_TOTAL + 1
            sec
            lda         ZS_LEFT
            sbc         ZS_N
            sta         ZS_LEFT
            lda         ZS_LEFT + 1
            sbc         ZS_N + 1
            sta         ZS_LEFT + 1
            rts

; More of the stream, till a record's been unpacked (ZS_HAVE), or it's over (ZS_ERR).  Never past what's wanted: what
; comes after the stream's end is the next reader's.  OUT: C = 0; or C = 1, .A = READ's error (what came is kept)
z_fill:
            ldx         ZS_PHASE                            ; Where it goes: the header's own place, or the buffer
            clc
            lda         z_places,X
            adc         ZS_GOT
            sta         TA_REQ + RQ_BUF
            lda         z_placesh,X
            adc         ZS_GOT + 1
            sta         TA_REQ + RQ_BUF + 1
            sec
            lda         ZS_WANT
            sbc         ZS_GOT
            sta         F_LEFT
            lda         ZS_WANT + 1
            sbc         ZS_GOT + 1
            sta         F_LEFT + 1
            lda         #R_READ
            FARCALL     f_raw
            bcs         z_fdone
            cmp         #0
            bne         z_some
            cpx         #0
            bne         z_some
            lda         ZS_PHASE                            ; The end, with no end record: none at all is an empty
            ora         ZS_GOT                              ;   stream, else it was cut short
            ora         ZS_GOT + 1
            beq         :+
            jmp         z_bad
:
            lda         #Z_END
z_over:
            sta         ZS_ERR
            clc
z_fdone:
            rts

z_some:
            clc
            adc         ZS_GOT
            sta         ZS_GOT
            txa
            adc         ZS_GOT + 1
            sta         ZS_GOT + 1
            lda         ZS_GOT
            cmp         ZS_WANT
            lda         ZS_GOT + 1
            sbc         ZS_WANT + 1
            bcc         z_fill
            stz         ZS_GOT
            stz         ZS_GOT + 1
            ldx         ZS_PHASE
            beq         @magic
            dex
            beq         @header
            jmp         z_record

@magic:
            ldx         #Z_MAGICS - 1
:
            lda         ZS_HDR,X
            cmp         z_magic,X
            bne         @other
            dex
            bpl         :-
@next:                                                      ; A header next
            lda         #1
            sta         ZS_PHASE
            lda         #Z_HEADER
            sta         ZS_WANT
            stz         ZS_WANT + 1
            jmp         z_fill

@other:                                                     ; (Not a stream at all)
            lda         #E_INVAL
            bra         z_over

@header:
            lda         #<ZS_HDR                            ; Its lengths into the CRC
            ldx         #>ZS_HDR
            jsr         z_crc4
            lda         ZS_HDR                              ; The end?
            ora         ZS_HDR + 1
            beq         @last
            lda         #<Z_PIECE                           ; Both lengths good?
            cmp         ZS_HDR
            lda         #>Z_PIECE
            sbc         ZS_HDR + 1
            bcc         z_bad
            clc
            lda         ZS_POS                              ; (Past the ring's end: no)
            adc         ZS_HDR
            tax
            lda         ZS_POS + 1
            adc         ZS_HDR + 1
            cpx         #<(RING_END + 1)
            sbc         #>(RING_END + 1)
            bcs         z_bad
            lda         ZS_HDR + 3
            and         #<~Z_RAW
            sta         ZS_WANT + 1
            ldx         ZS_HDR + 2
            stx         ZS_WANT
            ora         ZS_WANT
            beq         z_bad
            lda         ZS_HDR                              ; (Never more than the plain ones)
            cmp         ZS_WANT
            lda         ZS_HDR + 1
            sbc         ZS_WANT + 1
            bcc         z_bad
            bit         ZS_HDR + 3                          ; (Plain ones: just as many)
            bpl         :+
            lda         ZS_HDR
            cmp         ZS_WANT
            bne         z_bad
            lda         ZS_HDR + 1
            cmp         ZS_WANT + 1
            bne         z_bad
:
            lda         #2
            sta         ZS_PHASE
            jmp         z_fill

@last:
            jsr         z_crcok
            bne         z_bad
            lda         #Z_END
            jmp         z_over

z_bad:                                                      ; (Damaged, or cut short)
            lda         #E_IO
            jmp         z_over

; A record's packed bytes are all in Z_BUF: checked, and unpacked into the ring.  OUT: C = 0
z_record:
            lda         #<Z_BUF
            sta         K_PTR
            lda         #>Z_BUF
            sta         K_PTR + 1
            jsr         z_crcwant
            jsr         z_crcok
            bne         z_bad
            lda         ZS_POS
            sta         ZS_AT
            sta         K_PTR2
            clc
            adc         ZS_HDR
            sta         ZS_LAST
            lda         ZS_POS + 1
            sta         ZS_AT + 1
            sta         K_PTR2 + 1
            adc         ZS_HDR + 1
            sta         ZS_LAST + 1
            bit         ZS_HDR + 3                          ; (Bit 7: Z_RAW)
            bpl         @packed
            lda         #<Z_BUF
            sta         K_PTR
            lda         #>Z_BUF
            sta         K_PTR + 1
            lda         ZS_WANT
            sta         K_CNT
            ldx         ZS_WANT + 1
            jsr         z_copy
            bra         @there

@packed:
            jsr         z_keep
            jsr         z_unpack
            lda         op                                  ; Just so many bytes, from just so many?
            cmp         ZS_LAST
            bne         @odd
            lda         op + 1
            cmp         ZS_LAST + 1
            bne         @odd
            sec
            lda         ip
            sbc         #<Z_BUF
            cmp         ZS_WANT
            bne         @odd
            lda         ip + 1
            sbc         #>Z_BUF
            cmp         ZS_WANT + 1
            bne         @odd
            jsr         z_unkeep
@there:
            lda         ZS_HDR
            sta         ZS_HAVE
            sta         ZS_N
            lda         ZS_HDR + 1
            sta         ZS_HAVE + 1
            sta         ZS_N + 1
            jsr         z_advance
            lda         #1
            sta         ZS_PHASE
            lda         #Z_HEADER
            sta         ZS_WANT
            stz         ZS_WANT + 1
            clc
            rts

@odd:
            jsr         z_unkeep
            jmp         z_bad

; ZS_POS on by ZS_N, back to the ring's start at its end
z_advance:
            clc
            lda         ZS_POS
            adc         ZS_N
            sta         ZS_POS
            lda         ZS_POS + 1
            adc         ZS_N + 1
            cmp         #>RING_END
            bne         :+
            lda         #>RING
:
            sta         ZS_POS + 1
            rts

; ****************************************************************************
; Writing

; ZS_LEFT bytes from ZS_BUF, a record at a time, each sent.  A wait that a note ends, or that's not to be, with a record
; packed: it's written, as far as the caller goes; the rest of it goes at the next WRITE, or the end
z_write:
            jsr         z_send                              ; (What's left of the last)
            bcc         :+
            jmp         z_error
:
@piece:
            lda         ZS_LEFT
            ora         ZS_LEFT + 1
            bne         :+
            jmp         z_done
:
            sec                                             ; Z_PIECE at most, nor past the ring's end, nor more
            lda         #<RING_END                          ;   than there is
            sbc         ZS_POS
            tax
            lda         #>RING_END
            sbc         ZS_POS + 1
            cmp         #>Z_PIECE
            bcc         :+
            ldx         #<Z_PIECE
            lda         #>Z_PIECE
:
            stx         ZS_N
            sta         ZS_N + 1
            cpx         ZS_LEFT
            sbc         ZS_LEFT + 1
            bcc         :+
            ldx         ZS_LEFT
            stx         ZS_N
            lda         ZS_LEFT + 1
            sta         ZS_N + 1
:
            lda         ZS_BUF                              ; Into the ring
            sta         K_PTR
            lda         ZS_BUF + 1
            sta         K_PTR + 1
            lda         ZS_POS
            sta         K_PTR2
            lda         ZS_POS + 1
            sta         K_PTR2 + 1
            jsr         z_take
            jsr         z_build
            jsr         z_send
            bcs         @error
            jsr         z_moved
            bra         @piece

@error:
            cmp         #E_AGAIN
            beq         :+
            cmp         #E_INTR
            bne         z_errorw
:
            jsr         z_moved
            bra         z_donew

z_errorw:
            jmp         z_error

z_donew:
            jmp         z_done

; The ring's ZS_N bytes at ZS_POS packed, a record in Z_BUF to be sent; ZS_POS on
z_build:
            jsr         z_keep
            lda         ZS_POS
            sta         ip
            clc
            adc         ZS_N
            sta         end
            lda         ZS_POS + 1
            sta         ip + 1
            adc         ZS_N + 1
            sta         end + 1
            jsr         z_pack
            sec                                             ; Fewer?
            lda         op
            sbc         #<Z_OUTP
            sta         Z_OUTH + 2
            tax
            lda         op + 1
            sbc         #>Z_OUTP
            sta         Z_OUTH + 3
            cpx         ZS_N
            sbc         ZS_N + 1
            php
            jsr         z_unkeep
            plp
            bcc         @packed
            lda         ZS_POS                              ; No: as they are
            sta         K_PTR
            lda         ZS_POS + 1
            sta         K_PTR + 1
            lda         #<Z_OUTP
            sta         K_PTR2
            lda         #>Z_OUTP
            sta         K_PTR2 + 1
            lda         ZS_N
            sta         K_CNT
            sta         Z_OUTH + 2
            ldx         ZS_N + 1
            txa
            ora         #Z_RAW
            sta         Z_OUTH + 3
            jsr         z_copy
@packed:
            lda         ZS_N
            sta         Z_OUTH
            lda         ZS_N + 1
            sta         Z_OUTH + 1
            jsr         z_advance
; The record at Z_OUTH, its lengths and its bytes there: its CRC, and it's to be sent (the magic before the first)
z_seal:
            lda         #<Z_OUTH
            ldx         #>Z_OUTH
            jsr         z_crc4
            lda         #<Z_OUTP
            sta         K_PTR
            lda         #>Z_OUTP
            sta         K_PTR + 1
            lda         Z_OUTH + 2
            sta         ZS_WANT
            lda         Z_OUTH + 3
            and         #<~Z_RAW
            sta         ZS_WANT + 1
            jsr         z_crcwant
            lda         ZS_CRC
            sta         Z_OUTH + 4
            lda         ZS_CRC + 1
            sta         Z_OUTH + 5
            lda         #<Z_OUTH                            ; What's to go: the header and the bytes ...
            ldx         #Z_HEADER
            ldy         ZS_FIRST
            beq         :+
            stz         ZS_FIRST
            lda         #<Z_BUF                             ;   and the magic
            ldx         #Z_HEADER + Z_MAGICS
:
            sta         ZS_NEXT
            lda         #>Z_BUF
            sta         ZS_NEXT + 1
            txa
            clc
            adc         ZS_WANT
            sta         ZS_PEND
            lda         ZS_WANT + 1
            adc         #0
            sta         ZS_PEND + 1
            rts

.assert     >Z_BUF = >Z_OUTH, error, "pack.s: z_seal"

; What's packed sent.  OUT: C = 0: all of it; or C = 1, .A = the error (the rest is kept)
z_send:
            lda         ZS_PEND
            ora         ZS_PEND + 1
            beq         @sent
            lda         ZS_NEXT
            sta         TA_REQ + RQ_BUF
            lda         ZS_NEXT + 1
            sta         TA_REQ + RQ_BUF + 1
            lda         ZS_PEND
            sta         F_LEFT
            lda         ZS_PEND + 1
            sta         F_LEFT + 1
            lda         #R_WRITE
            FARCALL     f_raw
            bcs         @done
            sta         K_TMP
            stx         K_TMP2
            ora         K_TMP2
            beq         @none
            clc
            lda         ZS_NEXT
            adc         K_TMP
            sta         ZS_NEXT
            lda         ZS_NEXT + 1
            adc         K_TMP2
            sta         ZS_NEXT + 1
            sec
            lda         ZS_PEND
            sbc         K_TMP
            sta         ZS_PEND
            lda         ZS_PEND + 1
            sbc         K_TMP2
            sta         ZS_PEND + 1
            bra         z_send

@none:                                                      ; (A server that takes nothing)
            FAIL        E_IO

@sent:
            clc
@done:
            rts

; ****************************************************************************
; Starting and ending

; COMPRESS: an open fd's bytes unpacked as they're read (.X bit 0: Z_READS), packed as they're written (bit 1:
; Z_WRITES); 0: no more, a stream written ended.  IN: .A = the fd.  OUT: C = 0; or C = 1, .A = E_BADF, E_ISDIR,
; E_INVAL, E_NOMEM, or the end's WRITE's error
K_COMPRESS:
            cpx         #Z_READS + Z_WRITES + 1
            bcc         :+
            jmp         @inval
:
            stx         F_CHUNK
            FARCALL     f_fd
            bcs         @done
            FARCALL     f_chload
            lda         F_CHUNK
            beq         @off
            lda         TA_REQ + RQ_MODE                    ; Open for it?
            and         #O_RW_MASK
            tax
            lda         F_CHUNK
            and         z_not,X
            bne         @badf
            FARCALL     f_pieces                            ; (A compressed file: it's unpacked already)
            cmp         #0
            clc
            bne         @done
            lda         F_CHUNK
            jsr         K_Z_ON
            bcs         @done
            ldx         F_CH                                ; This program's doing: the stream ends when it does
            ldy         T_REGISTER
            tya
            and         #TASKS - 1
            php
            sei
            K0_PUT      {K_CH_ZOWN,X}
            lda         TK_RBANK
            K0_PUT      {K_CH_ZRUN,X}
            plp
            clc
            rts

@off:
            FARCALL     f_pieces
            cmp         #0
            bne         @inval
            jsr         K_Z_OFF
@done:
            rts

@inval:
            FAIL        E_INVAL

@badf:
            FAIL        E_BADF

; Channel F_CH packed, the ways .A (Z_READS, Z_WRITES) that it isn't yet.  OUT: C = 0; or C = 1, .A = E_ISDIR, E_NOMEM (then
; neither's begun).  Modifies F_CHUNK
K_Z_ON:
            sta         F_CHUNK
            ldx         F_CH
            ldy         T_REGISTER
            php
            sei
            K0_GET      {K_CH_QTYPE,X}
            plp
            and         #QT_DIR
            beq         :+
            jmp         @isdir
:
            lda         F_CHUNK
            and         #Z_READS
            beq         @writes
            lda         #R_READ
            jsr         z_bank
            bne         @writes
            KCALL_FAR   K_SHB_NEW_K
            bcs         @done
            pha
            lda         #0
            jsr         z_start
            pla
            ldx         F_CH
            ldy         T_REGISTER
            php
            sei
            K0_PUT      {K_CH_ZIN,X}
            plp
            lda         #CHZ_IN
            jsr         z_mode
@writes:
            lda         F_CHUNK
            and         #Z_WRITES
            beq         @ok
            lda         #R_WRITE
            jsr         z_bank
            bne         @ok
            KCALL_FAR   K_SHB_NEW_K
            bcs         @undo
            pha
            lda         #1
            jsr         z_start
            pla
            ldx         F_CH
            ldy         T_REGISTER
            php
            sei
            K0_PUT      {K_CH_ZOUT,X}
            plp
            lda         #CHZ_OUT
            jsr         z_mode
@ok:
            clc
@done:
            rts

@undo:
            pha
            lda         F_CHUNK
            and         #Z_READS
            beq         :+
            lda         #R_READ
            jsr         z_enter
            bcs         :+
            lda         #R_READ
            jsr         z_quit
            pla
            sec
            rts

@isdir:
            FAIL        E_ISDIR

; Channel F_CH's mode with bit .A too
z_mode:
            ldx         F_CH
            ldy         T_REGISTER
            php
            sei
            stz         T_REGISTER                          ; ---- The kernel task's
            ora         K_CH_MODE,X
            sta         K_CH_MODE,X
            sty         T_REGISTER                          ; ---- Back
            plp
            rts

; A stream's bank made new, or a file's.  IN: its ID on the stack (the caller's pha); .A = 0: coming, 1: going, 2: a file's
z_start:
            sta         K_TMP
            tsx                                             ; (Its ID: the caller's pha)
            lda         $0103,X
            ldx         RAM_BANK
            ldy         U_REGISTER
            jsr         z_map
            phx
            ldx         #ZS_CLEAR - 1
:
            stz         ZS,X
            dex
            bpl         :-
            lda         #>RING
            sta         ZS_POS + 1
            lda         #$FF
            sta         ZS_CRC
            sta         ZS_CRC + 1
            lda         #Z_MAGICS
            sta         ZS_WANT
            lda         K_TMP
            beq         @done
            cmp         #2
            bne         :+
            sta         ZS_FILE
            bra         @done
:
            sta         ZS_FIRST
            ldx         #Z_MAGICS - 1
:
            lda         z_magic,X
            sta         Z_BUF,X
            dex
            bpl         :-
            inx                                             ; An empty table
:
            stz         Z_HIGHS,X
            stz         Z_HIGHS + $100,X
            stz         Z_HIGHS + $200,X
            stz         Z_HIGHS + $300,X
            inx
            bne         :-
@done:
            pla
            sta         RAM_BANK
            sty         U_REGISTER
            rts

; Channel F_CH packed no more, its request loaded (f_chload): a stream going ended (what's kept, then the end record), the
; banks given back.  OUT: C = 0; or C = 1, .A = the error (its end isn't there: a reader says so)
K_Z_OFF:
            lda         #RF_NONBLOCK                        ; (It waits, whatever the fd does)
            trb         TA_REQ + RQ_FLAGS
            lda         #R_WRITE
            jsr         z_bank
            beq         @reads
            lda         #R_WRITE
            jsr         z_enter
            bcs         @done
            jsr         z_send
            bcs         @sent
            stz         Z_OUTH                              ; The end record
            stz         Z_OUTH + 1
            stz         Z_OUTH + 2
            stz         Z_OUTH + 3
            jsr         z_seal
            jsr         z_send
@sent:
            php
            pha
            lda         #R_WRITE
            jsr         z_quit
            jsr         @reads
            pla
            plp
            rts

@reads:
            lda         #R_READ
            jsr         z_bank
            beq         @none
            lda         #R_READ
            jsr         z_enter
            bcs         @done
            lda         #R_READ
            jmp         z_quit

@none:
            clc
@done:
            rts

; A program's end, its fd's channel F_CH shared with others: a stream this program began (COMPRESS) ends here, not one of
; the program's it runs in the place of.  (file.s: K_CLOSE_ALL)
K_Z_DROP:
            ldx         F_CH
            ldy         T_REGISTER
            php
            sei
            K0_GET      {K_CH_ZOWN,X}
            sta         K_TMP
            K0_GET      {K_CH_ZRUN,X}
            plp
            cmp         TK_RBANK
            bne         @done
            tya
            and         #TASKS - 1
            cmp         K_TMP
            bne         @done
            FARCALL     f_chload
            jmp         K_Z_OFF
@done:
            rts

; A call on channel F_CH's bank for .A (R_READ, R_WRITE) over (z_leave), and the bank given back: that way's packed no
; more.  (The channel's rid of it first: a task waiting for the lock finds none.)  OUT: C = 0
z_quit:
            ldy         #<~CHZ_IN
            cmp         #R_WRITE
            bne         :+
            ldy         #<~CHZ_OUT
:
            sty         K_TMP
            jsr         z_index
            ldy         T_REGISTER
            php
            sei
            stz         T_REGISTER                          ; ---- The kernel task's
            lda         K_CH_ZIN,X
            stz         K_CH_ZIN,X
            sty         T_REGISTER                          ; ---- Back
            plp
            pha
            ldx         F_CH
            lda         K_TMP
            php
            sei
            stz         T_REGISTER                          ; ---- The kernel task's
            and         K_CH_MODE,X
            sta         K_CH_MODE,X
            sty         T_REGISTER                          ; ---- Back
            plp
            pla
            jsr         z_leave
            KCALL_FAR   K_SHB_FREE_K
            clc
            rts

; ****************************************************************************
; Moving bytes

; r2-r13 kept in the bank, and back
z_keep:
            ldx         #Z_REGS - 1
:
            lda         r2,X
            sta         ZS_KEEP,X
            dex
            bpl         :-
            rts

z_unkeep:
            ldx         #Z_REGS - 1
:
            lda         ZS_KEEP,X
            sta         r2,X
            dex
            bpl         :-
            rts

; ZS_N bytes from the ring (K_PTR) to the caller's (K_PTR2); z_take: from the caller's (K_PTR) to the ring (K_PTR2).
; The caller's may be in its own bank at $8000, where the ring is now: then a byte at a time, each in its bank
z_give:
            lda         K_PTR2 + 1
            ldy         K_PTR2
            jsr         z_window
            bcc         z_plain
            jsr         z_banks
@byte:
            lda         (K_PTR),Y
            ldx         K_A
            stx         RAM_BANK
            ldx         K_X
            stx         U_REGISTER
            sta         (K_PTR2),Y
            jsr         z_step
            bne         @byte
            rts

z_take:
            lda         K_PTR + 1
            ldy         K_PTR
            jsr         z_window
            bcc         z_plain
            jsr         z_banks
@byte:
            ldx         K_A
            stx         RAM_BANK
            ldx         K_X
            stx         U_REGISTER
            lda         (K_PTR),Y
            ldx         K_TMP
            stx         RAM_BANK
            ldx         K_TMP2
            stx         U_REGISTER
            sta         (K_PTR2),Y
            jsr         z_step
            bne         @byte
            rts

z_plain:
            lda         ZS_N
            sta         K_CNT
            ldx         ZS_N + 1
; .X/K_CNT bytes from K_PTR to K_PTR2 (.X: the count's high byte)
z_copy:
            ldy         #0
            cpx         #0
            beq         @rest
@page:
            lda         (K_PTR),Y
            sta         (K_PTR2),Y
            iny
            bne         @page
            inc         K_PTR + 1
            inc         K_PTR2 + 1
            dex
            bne         @page
@rest:
            ldx         K_CNT
            beq         @done
:
            lda         (K_PTR),Y
            sta         (K_PTR2),Y
            iny
            dex
            bne         :-
@done:
            rts

; Do the ZS_N bytes at .A (high), .Y (low) touch the bank window ($8000-$9FFF)?  OUT: C = 1: they do
z_window:
            cmp         #>(BANK_WINDOW + BANK_SIZE)
            bcs         @no
            cmp         #>BANK_WINDOW
            bcs         @done
            pha                                             ; (Below it: their last byte)
            tya
            clc
            adc         ZS_N
            tay
            pla
            adc         ZS_N + 1
            cpy         #1
            sbc         #0
            cmp         #>BANK_WINDOW
            rts

@no:
            clc
@done:
            rts

; For the bytes one at a time: K_A, K_X = the caller's bank and U; K_TMP, K_TMP2 = this one's; K_CNT = the count, its
; high byte one up unless the low is 0; .Y = 0
z_banks:
            lda         RAM_BANK
            sta         K_TMP
            lda         U_REGISTER
            and         #$0F
            sta         K_TMP2
            lda         ZS_UBANK
            sta         K_A
            lda         ZS_UU
            sta         K_X
            ldx         ZS_N + 1
            lda         ZS_N
            sta         K_CNT
            beq         :+
            inx
:
            stx         K_CNT + 1
            ldy         #0
            rts

; The next byte, this bank in.  OUT: Z = 1: that was the last
z_step:
            ldx         K_TMP
            stx         RAM_BANK
            ldx         K_TMP2
            stx         U_REGISTER
            iny
            bne         :+
            inc         K_PTR + 1
            inc         K_PTR2 + 1
:
            dec         K_CNT
            bne         :+
            dec         K_CNT + 1
:
            rts

; ****************************************************************************
; The CRC

; 4 bytes at .A/.X into ZS_CRC
z_crc4:
            sta         K_PTR
            stx         K_PTR + 1
            lda         #4
            ldx         #0
            bra         z_crc

; ZS_WANT bytes at K_PTR into ZS_CRC
z_crcwant:
            lda         ZS_WANT
            ldx         ZS_WANT + 1
z_crc:
            cmp         #0                                  ; (The count's high byte one up, unless the low is 0)
            beq         :+
            inx
:
            cpx         #0
            beq         @done
            sta         K_CNT
            stx         K_CNT + 1
            ldy         ZS_CRC
            sty         K_TMP
            lda         ZS_CRC + 1
            sta         K_TMP2
            ldy         #0
@byte:
            lda         (K_PTR),Y
            eor         K_TMP2
            tax
            lda         K_TMP
            eor         z_crchi,X
            sta         K_TMP2
            lda         z_crclo,X
            sta         K_TMP
            iny
            bne         :+
            inc         K_PTR + 1
:
            dec         K_CNT
            bne         @byte
            dec         K_CNT + 1
            bne         @byte
            lda         K_TMP
            sta         ZS_CRC
            lda         K_TMP2
            sta         ZS_CRC + 1
@done:
            rts

; Is the CRC the header's?  OUT: Z = 1: it is
z_crcok:
            lda         ZS_CRC
            cmp         ZS_HDR + 4
            bne         :+
            lda         ZS_CRC + 1
            cmp         ZS_HDR + 5
:
            rts

; ****************************************************************************
; The codec

; The ring's bytes from ip to end packed at Z_OUTP.  OUT: op past them.  A match's bytes aren't put in the table: quicker,
; and little lost
z_pack:
            lda         #<Z_OUTP
            sta         op
            lda         #>Z_OUTP
            sta         op + 1
            stz         hl
            stz         hh
            sec
            lda         end
            sbc         #2
            sta         lim
            lda         end + 1
            sbc         #0
            sta         lim + 1
@group:                                                     ; Eight items: their flags' place
            lda         op
            sta         fp
            lda         op + 1
            sta         fp + 1
            inc         op
            bne         :+
            inc         op + 1
:
            lda         #1                                  ; (Falls out after eight)
            sta         flags
@item:
            lda         ip
            cmp         lim
            lda         ip + 1
            sbc         lim + 1
            bcc         :+
            jmp         @tail
:
            ldy         #1                                  ; A hash of the next three bytes: 8 bits in .Y, 2 the page
            lda         (ip),Y
            asl
            asl
            asl
            eor         (ip)
            sta         tmp
            iny
            lda         (ip),Y
            tax
            lda         z_scramble,X
            eor         tmp
            tay
            lda         (ip)
            lsr
            lsr
            eor         tmp
            and         #3
            ora         #>Z_LOWS
            sta         hl + 1
            eor         #>Z_LOWS ^ >Z_HIGHS
            sta         hh + 1
            lda         (hl),Y                              ; The last place like it, and this one there
            sta         mp
            lda         ip
            sta         (hl),Y
            lda         (hh),Y
            sta         mp + 1
            lda         ip + 1
            sta         (hh),Y
            lda         mp + 1
            beq         @plain
            lda         (mp)                                ; The same three?
            cmp         (ip)
            bne         @plain
            ldy         #1
            lda         (mp),Y
            cmp         (ip),Y
            bne         @plain
            iny
            lda         (mp),Y
            cmp         (ip),Y
            beq         @match
@plain:
            lda         (ip)
            sta         (op)
            inc         op
            bne         :+
            inc         op + 1
:
            inc         ip
            bne         :+
            inc         ip + 1
:
            sec
            rol         flags
            bcs         @full
            jmp         @item

@full:
            lda         flags
            sta         (fp)
            jmp         @group

@match:                                                     ; As long as what's left, 255 at most
            sec
            lda         end
            sbc         ip
            tax
            lda         end + 1
            sbc         ip + 1
            beq         :+
            ldx         #255
:
            stx         max
            lda         mp                                  ; Before here: good.  After it, it's from the last time
            cmp         ip                                  ;   round: not in the bytes still to come (the other end
            lda         mp + 1                              ;   hasn't them), nor past the ring's end
            sbc         ip + 1
            bcc         @before
            lda         mp
            cmp         end
            lda         mp + 1
            sbc         end + 1
            bcc         @plain
            lda         mp + 1
            cmp         #>RING_END - 1
            bne         @before
            lda         mp                                  ; (In its last page: 256 - it, at most)
            beq         @before
            eor         #$FF
            inc         a
            cmp         #3
            bcc         @plain
            cmp         max
            bcs         @before
            sta         max
@before:
            ldy         #3
@more:
            cpy         max
            beq         @end
            lda         (mp),Y
            cmp         (ip),Y
            bne         @end
            iny
            cpy         max
            beq         @end
            lda         (mp),Y
            cmp         (ip),Y
            bne         @end
            iny
            bra         @more

@end:
            sty         len
            lda         mp
            sta         (op)
            lda         mp + 1
            and         #$0F
            sta         tmp
            tya
            ldy         #1
            cmp         #18
            bcs         @long
            sbc         #2                                  ; (C = 0: less 3)
            asl
            asl
            asl
            asl
            ora         tmp
            sta         (op),Y
            lda         #2
            bra         @out

@long:
            sbc         #18
            iny
            sta         (op),Y
            dey
            lda         tmp
            ora         #$F0
            sta         (op),Y
            lda         #3
@out:
            clc
            adc         op
            sta         op
            bcc         :+
            inc         op + 1
:
            clc
            lda         ip
            adc         len
            sta         ip
            bcc         :+
            inc         ip + 1
:
            asl         flags
            bcs         :+
            jmp         @item
:
            jmp         @full

@tail:                                                      ; The last two at most: plain
            lda         ip
            cmp         end
            lda         ip + 1
            sbc         end + 1
            bcs         :+
            jmp         @plain
:
            lda         flags                               ; The last flags, at the top of their byte
            cmp         #1
            beq         @none
:
            asl
            bcc         :-
            sta         (fp)
            rts

@none:                                                      ; (No item: no flags)
            lda         fp
            sta         op
            lda         fp + 1
            sta         op + 1
            rts

; A file's piece (pieces.s): its packed bytes at ZP_BUF unpacked into the ring, RQ_COUNT bytes.  OUT: C = 0; or C = 1: they
; don't make just so many
z_unpiece:
            jsr         z_keep
            lda         #>RING
            sta         ZS_POS + 1
            stz         ZS_POS
            clc
            adc         TA_REQ + RQ_COUNT + 1
            sta         ZS_LAST + 1
            lda         TA_REQ + RQ_COUNT
            sta         ZS_LAST
            stz         ip
            lda         #>ZP_BUF
            sta         ip + 1
            jsr         z_unpackat
            lda         op
            eor         ZS_LAST
            sta         K_TMP
            lda         op + 1
            eor         ZS_LAST + 1
            ora         K_TMP
            cmp         #1                                  ; (C = 1: not 0)
            php
            jsr         z_unkeep
            plp
            rts

; The packed bytes at Z_BUF unpacked into the ring from ZS_POS to ZS_LAST.  OUT: ip, op past them.  Whatever they are, it
; stops, and writes nothing past Z_LOWS + 272 (in a stream coming, there's nothing there)
z_unpack:
            lda         #<Z_BUF
            sta         ip
            lda         #>Z_BUF
            sta         ip + 1
z_unpackat:                                                 ; (Or those at ip)
            lda         ZS_POS
            sta         op
            lda         ZS_POS + 1
            sta         op + 1
            lda         ZS_LAST
            sta         end
            lda         ZS_LAST + 1
            sta         end + 1
@group:
            lda         (ip)
            inc         ip
            bne         :+
            inc         ip + 1
:
            sec
            rol
            sta         flags
            bcc         @match
@plain:
            lda         (ip)
            sta         (op)
            inc         ip
            bne         :+
            inc         ip + 1
:
            inc         op
            bne         @next
            inc         op + 1
@next:
            lda         op                                  ; (The last group's may be fewer than eight)
            cmp         end
            lda         op + 1
            sbc         end + 1
            bcs         @done
            asl         flags
            beq         @group
            bcs         @plain
@match:
            lda         (ip)
            sta         mp
            ldy         #1
            lda         (ip),Y
            tax
            and         #$0F
            ora         #>RING
            sta         mp + 1
            txa
            lsr
            lsr
            lsr
            lsr
            clc
            adc         #3
            cmp         #18
            bne         :+
            iny
            clc
            adc         (ip),Y                              ; (18 + 237 at most: z_pack's 255)
:
            sta         len
            iny
            tya
            clc
            adc         ip
            sta         ip
            bcc         :+
            inc         ip + 1
:
            ldy         #0
            lsr         len                                 ; Two at a time, an odd one first
            bcc         :+
            lda         (mp),Y
            sta         (op),Y
            iny
:
            ldx         len
            beq         @copied
:
            lda         (mp),Y
            sta         (op),Y
            iny
            lda         (mp),Y
            sta         (op),Y
            iny
            dex
            bne         :-
@copied:
            tya
            clc
            adc         op
            sta         op
            bcc         @next
            inc         op + 1
            bra         @next

@done:
            rts

.assert     <Z_BUF = 0 .and <RING = 0 .and <Z_LOWS = 0 .and <Z_HIGHS = 0 .and (>RING & $0F) = 0, error, "pack.s: the ring and the table"

.segment "KRODATA_P10"
z_magic:    .byte       "HZP", 1                            ; (1: its form)
z_places:   .byte       <ZS_HDR, <ZS_HDR, <Z_BUF            ; Where what comes goes, by ZS_PHASE
z_placesh:  .byte       >ZS_HDR, >ZS_HDR, >Z_BUF
z_not:      .byte       Z_WRITES, Z_READS, 0, 3             ; What an open mode can't do

z_scramble:
.repeat     256, i
            .byte       <((i * 157) ^ (i / 4))
.endrepeat

; The CRC's tables: x^16 + x^12 + x^5 + 1, the top bit first
.macro CRC_ENTRY i, high
            .local      c
            c0 .set     i * 256
            .repeat     8
            .if         c0 & $8000
            c0 .set     ((c0 * 2) & $FFFF) ^ $1021
            .else
            c0 .set     (c0 * 2) & $FFFF
            .endif
            .endrepeat
            .if         high
            .byte       >c0
            .else
            .byte       <c0
            .endif
.endmacro
z_crchi:
.repeat     256, i
            CRC_ENTRY   i, 1
.endrepeat
z_crclo:
.repeat     256, i
            CRC_ENTRY   i, 0
.endrepeat
