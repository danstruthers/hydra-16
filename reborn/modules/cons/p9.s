; ****************************************************************************
; p9 - the console driver's 9P line, in its third bank (CODE3; the rest: cons.s, vt.s): 9P2000 messages in frames
; between the console's bytes (docs/design/plans/9P.md), for the PC to mount the Hydra's files.  The PC tool's
; bridge (sim/lib/p9bridge.js) sends a T-message in a frame of type P9_T (cons.s's /pc frames: PC_MARK, the type,
; the tag, the payload's length (2), the payload, a CRC-16; PC_MARK and PC_ESC stuffed), and exportfs, reading
; /dev/ser9p (#c/ser9p), gets it; what exportfs writes there, its R-message, goes back in a frame with the T's tag.
;   One T-message at a time, held (p9_st) from when its frame is whole till exportfs has written its answer; that
; answer is kept (p9_kept), and the same frame again (its tag and CRC: the bridge didn't get the answer whole) is
; answered from it, not done twice.  The same frame again while it's still being answered: a P9_T_WAIT frame, so the
; bridge waits on (exportfs may be waiting for something: a read of /dev/wnew, of a pipe).  A frame that came
; damaged (its CRC): a P9_T_NAK frame with its tag, and the bridge sends it again.  With no exportfs (/dev/ser9p not
; open) the frames are dropped, as a Hydra from before 9P drops them, and the bridge says so.
;   /dev/ser9p: open by one at a time (a second open: E_BUSY; a dup counts); a read gets the T-message held, as much
; as it asks (exportfs reads its size first, then the rest, as it would from a stream), or waits (E_AGAIN) for one;
; a write is the answer, one whole R-message (its size its count, P9_MAX at most: else E_INVAL), and only to a
; T-message read.  Closed, the T-message held is dropped.
;   cons.s takes the frames' bytes out of the receive ring (distribute, pc_rx: a frame of type P9_T is p9_rx's, byte
; by byte), and sends the frames out after each request (pump: p9_pump), each frame whole before the next, /pc's or
; 9P's, so their bytes never mix on the line.

.include "hydra.inc"
.include "hw.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "cons.inc"
.include "serial.inc"                                       ; (tx_put and tx_free here too)

P9_ST_HELD      = 1             ; p9_st: a T-message held, for exportfs to read ...
P9_ST_TAKEN     = 2             ;   read, its answer being made
P9_RX_SIZE      = 4 + P9_MAX + 2 ; A frame: its header, its payload, its CRC
P9_S_LEN        = 6             ; A frame with no payload (P9_T_NAK, P9_T_WAIT): its header and CRC
PC_GONE         = TICK_HZ / 2   ; A frame from the PC whose next byte comes this long after its last was cut short

.bss
p9_rxbuf:   .res        P9_RX_SIZE                          ; The frame come in: the T-message held
p9_txbuf:   .res        P9_RX_SIZE                          ; The answer's frame (kept, to send again)
p9_sbuf:    .res        P9_S_LEN                            ; A P9_T_NAK's or P9_T_WAIT's frame
p9_hdr:     .res        4                                   ; The frame coming in's header (its type, tag, length) ...
p9_hcrc:    .res        2                                   ;   and its last two bytes (its CRC, once it's whole)
p9_tag:     .res        1                                   ; The T-message held: its frame's tag ...
p9_crc:     .res        2                                   ;   and CRC ...
p9_mlen:    .res        1                                   ;   its bytes ...
p9_rdi:     .res        1                                   ;   and how much of it has been read
p9_ktag:    .res        1                                   ; The answer kept: its T-message's frame's tag and CRC
p9_kcrc:    .res        2
p9_txlen:   .res        1                                   ; The answer's frame's bytes (with its CRC)
p9_len:     .res        1                                   ; The frame going out: its bytes ...
p9_txi:     .res        1                                   ;   the next of them into the send ring ...
p9_txe:     .res        1                                   ;   a byte to send as it is first (PC_MARK; an escaped
                                                            ;   one's second), or 0
p9_k:       .res        1                                   ; (The CRC's count ...
p9_crcv:    .res        2                                   ;   and the CRC)
pc_rxq:     .res        2                                   ; A frame coming in (/pc's or 9P's): the tick its last
                                                            ;   byte came at (pc_aged's) ...
pc_rxw:     .res        2                                   ;   and now
                                                            ; (p9_st, p9_open, p9_kept, p9_sq, p9_rq, p9_txon: cons.s's,
                                                            ;   0 at init with /pc's)

.segment "CODE3"
; ****************************************************************************
; distribute's: a byte of a frame coming in (/pc's or 9P's), or a PC_MARK, looked at before pc_rx has it.  A frame
; whose last byte came PC_GONE ticks ago or more was cut short (the PC tool stopped part-way: a reply, a 9P message,
; with no request out to notice; or a byte lost): it's dropped, and this byte is taken afresh, a key unless it's a
; PC_MARK.  The time kept.  (The ticks' low 16 bits: a gap of a multiple of 65536 ticks, 5.5 minutes, and under
; PC_GONE more isn't seen; the PC tool's first bytes drop the frame anyway.)  IN: .A = the byte.  OUT: C = 0, pc_rx's;
; C = 1, a key.  Keeps .A.  Modifies .X, .Y
pc_aged:
            pha
            jsr         TICKS
            sta         pc_rxw
            stx         pc_rxw + 1
            lda         pc_rxs                              ; (A frame starts: its time)
            beq         @stamp
            lda         pc_rxw                              ; Its last byte PC_GONE ago or more?
            sec
            sbc         pc_rxq
            tay
            lda         pc_rxw + 1
            sbc         pc_rxq + 1
            bne         @cut
            cpy         #PC_GONE
            bcc         @stamp                              ; (No: on)
@cut:
            stz         pc_rxs                              ; Cut short: dropped
            pla
            pha
            cmp         #PC_MARK                            ; (Another frame: pc_rx's)
            beq         @stamp
            pla                                             ; (A key)
            sec
            rts
@stamp:
            lda         pc_rxw
            sta         pc_rxq
            lda         pc_rxw + 1
            sta         pc_rxq + 1
            pla
            clc
            rts

; distribute's (pc_rx's): a byte of a frame of type P9_T, its type the first (pc_rxi: its place, after PC_MARK).  The
; frame's kept in p9_rxbuf, unless a T-message's held: then only its header and CRC are looked at (the same frame
; again?).  When it's whole, p9_whole.  IN: .A = the byte.  OUT: C = 0.  Modifies .A, .X, .Y
p9_rx:
            ldx         pc_rxi
            inc         pc_rxi
            ldy         p9_st                               ; (A T-message held: not kept)
            bne         :+
            sta         p9_rxbuf,X
:
            cpx         #4
            bcs         @body
            sta         p9_hdr,X
            cpx         #3
            beq         @high
            bcc         @more
@body:
            ldy         p9_hcrc + 1                         ; (Its last two bytes: the CRC, once it's whole)
            sty         p9_hcrc
            sta         p9_hcrc + 1
            inx                                             ; All of it?
            cpx         pc_rxl
            bne         @more
            stz         pc_rxs                              ; It's whole
            jmp         p9_whole

@high:                                                      ; Its payload's length: a 9P message's, 7 to P9_MAX, or
            cmp         #0                                  ;   it's not one (dropped)
            bne         @drop
            lda         p9_hdr + 2
            cmp         #7
            bcc         @drop
            cmp         #P9_MAX + 1
            bcs         @drop
            adc         #4 + 2                              ; (C = 0) All of it: the header, payload and CRC
            sta         pc_rxl
@more:
            clc
            rts

@drop:
            stz         pc_rxs
            clc
            rts

; A frame of type P9_T, whole.  A T-message held: the same frame again (its tag and CRC) is answered P9_T_WAIT, any
; other dropped (the bridge sends one at a time).  Else: damaged, P9_T_NAK; the frame of the answer kept, that
; answer again; with nobody reading /dev/ser9p, dropped; a new T-message (its size the payload's), held, and
; exportfs's read wakes.  OUT: C = 0
p9_whole:
            lda         p9_st
            beq         @new
            lda         p9_hdr + 1                          ; The one held again?
            cmp         p9_tag
            bne         @done
            lda         p9_hcrc
            cmp         p9_crc
            bne         @done
            lda         p9_hcrc + 1
            cmp         p9_crc + 1
            bne         @done
            lda         #P9_T_WAIT
            jmp         p9_small

@new:
            ldx         p9_hdr + 2                          ; Its CRC
            inx
            inx
            inx
            inx
            LDR         p, p9_rxbuf
            jsr         p9_crc_of
            lda         p9_hcrc
            cmp         p9_crcv
            bne         @damaged
            lda         p9_hcrc + 1
            cmp         p9_crcv + 1
            bne         @damaged
            lda         p9_kept                             ; The frame of the answer kept?
            beq         @take
            lda         p9_hdr + 1
            cmp         p9_ktag
            bne         @take
            lda         p9_hcrc
            cmp         p9_kcrc
            bne         @take
            lda         p9_hcrc + 1
            cmp         p9_kcrc + 1
            bne         @take
            lda         #1                                  ; Its answer again
            sta         p9_rq
@done:
            clc
            rts

@damaged:
            lda         #P9_T_NAK
            bra         p9_small

@take:
            lda         p9_open                             ; (Nobody reading: dropped)
            beq         @done
            lda         p9_rxbuf + 4                        ; (Its size not the payload's: not a 9P message)
            cmp         p9_hdr + 2
            bne         @done
            lda         p9_rxbuf + 5
            ora         p9_rxbuf + 6
            ora         p9_rxbuf + 7
            bne         @done
            lda         p9_hdr + 1                          ; Held: the answer kept till now isn't wanted again
            sta         p9_tag
            lda         p9_hdr + 2
            sta         p9_mlen
            lda         p9_hcrc
            sta         p9_crc
            lda         p9_hcrc + 1
            sta         p9_crc + 1
            stz         p9_rdi
            stz         p9_kept
            lda         #P9_ST_HELD
            sta         p9_st
            inc         TASK_EVENT                          ; (exportfs's read)
            clc
            rts

; A frame of type .A, no payload, the tag the frame come in's (p9_hdr's): out next (p9_sbuf, p9_sq).  OUT: C = 0
p9_small:
            sta         p9_sbuf
            lda         p9_hdr + 1
            sta         p9_sbuf + 1
            stz         p9_sbuf + 2
            stz         p9_sbuf + 3
            LDR         p, p9_sbuf
            ldx         #4
            jsr         p9_crc_of
            lda         p9_crcv
            sta         p9_sbuf + 4
            lda         p9_crcv + 1
            sta         p9_sbuf + 5
            lda         #1
            sta         p9_sq
            clc
            rts

; p9_crcv = the CRC-16 (CCITT, $1021 from $FFFF: pcproto.js's) of .X bytes (1-255) at p (then just after them).
; Modifies .A, .X, .Y
p9_crc_of:
            stx         p9_k
            lda         #$FF
            sta         p9_crcv
            sta         p9_crcv + 1
@byte:
            lda         (p)                                 ; (Greg Cook's, a byte at a time, no table: as pc_crc_of)
            eor         p9_crcv + 1
            sta         p9_crcv + 1
            lsr
            lsr
            lsr
            lsr
            tax
            asl
            eor         p9_crcv
            sta         p9_crcv
            txa
            eor         p9_crcv + 1
            sta         p9_crcv + 1
            asl
            asl
            asl
            tax
            asl
            asl
            eor         p9_crcv + 1
            tay
            txa
            rol
            eor         p9_crcv
            sta         p9_crcv + 1
            sty         p9_crcv
            inc         p
            bne         :+
            inc         p + 1
:
            dec         p9_k
            bne         @byte
            rts

; ****************************************************************************
; pump's: the frame going out (p9_txon), into the send ring as it has room, PC_MARK first, then its bytes, PC_MARK,
; PC_ESC, XON and XOFF stuffed (PC_ESC, then the byte ^ $20), as pc_pump's; then the next, a P9_T_NAK or P9_T_WAIT
; first, then an answer.  Called with no /pc frame going out.  OUT: C = 1: not all out yet.  Modifies .A, .X, .Y
p9_pump:
            ldx         p9_txon                             ; (Its bytes: p, cons.s's scratch, set each time)
            beq         :+
            LDR         p, p9_sbuf
            dex
            beq         @send
            LDR         p, p9_txbuf
            bra         @send
:
            lda         p9_sq                               ; The next: a frame with no payload ...
            beq         :+
            stz         p9_sq
            LDR         p, p9_sbuf
            ldx         #1
            lda         #P9_S_LEN
            bra         @start
:
            lda         p9_rq                               ;   or an answer
            beq         @done
            stz         p9_rq
            LDR         p, p9_txbuf
            ldx         #2
            lda         p9_txlen
@start:
            sta         p9_len
            stx         p9_txon                             ; (1: p9_sbuf's, 2: the answer's)
            stz         p9_txi
            lda         #PC_MARK
            sta         p9_txe
@send:
            lda         p9_txe                              ; A byte as it is first (PC_MARK, or an escaped one's
            beq         @next                               ;   second)?
            jsr         tx_free
            beq         @full
            lda         p9_txe
            stz         p9_txe
            jsr         tx_put
@next:
            ldy         p9_txi                              ; The frame's next byte
            cpy         p9_len
            bcs         @end                                ; (All of it out)
            jsr         tx_free
            beq         @full
            ldy         p9_txi
            inc         p9_txi
            lda         (p),Y
            cmp         #PC_MARK
            beq         :+
            cmp         #XON
            beq         :+
            cmp         #XOFF
            beq         :+
            cmp         #PC_ESC
            bne         @put
:
            eor         #$20
            sta         p9_txe
            lda         #PC_ESC
@put:
            jsr         tx_put
            bra         @send

@end:
            stz         p9_txon
            jmp         p9_pump                             ; (The next, if there's one)

@done:
            clc
            rts

@full:
            sec
            rts

; ****************************************************************************
; /dev/ser9p (#c/ser9p, SK_DATA: cons.s's h_ser9p): a request.  IN: .A = it, .X = the fid.  OUT: C = 0; or C = 1,
; .A = the error
p9_serve:
            cmp         #R_READ
            beq         p9_read
            cmp         #R_WRITE
            bne         :+
            jmp         p9_write
:
            cmp         #R_DUP
            beq         @dup
            cmp         #R_CLUNK
            beq         @clunk
            cmp         #R_OPEN
            bne         @done
            lda         p9_open                             ; One at a time
            beq         @dup
            lda         #E_BUSY
            sec
            rts

@dup:
            inc         p9_open
@done:
            clc
            rts

@clunk:
            lda         p9_open
            beq         @done
            dec         p9_open
            bne         @done
            stz         p9_st                               ; Its last: the T-message held dropped
            clc
            rts

; A read: the T-message held, from where the last read left it, as much as is asked (else E_AGAIN: none yet, or its
; answer still to come); all of it read, its answer is to come
p9_read:
            lda         p9_st
            cmp         #P9_ST_HELD
            beq         :+
            lda         #E_AGAIN
            sec
            rts
:
            sec                                             ; Its bytes left
            lda         p9_mlen
            sbc         p9_rdi
            ldx         TASK_INBOX + RQ_COUNT + 1           ;   no more than asked
            bne         :+
            cmp         TASK_INBOX + RQ_COUNT
            bcc         :+
            lda         TASK_INBOX + RQ_COUNT
:
            sta         r2
            stz         r2 + 1
            sta         TASK_INBOX + RQ_DONE
            stz         TASK_INBOX + RQ_DONE + 1
            clc
            adc         p9_rdi
            pha
            clc                                             ; From p9_rxbuf + 4 + where it was
            lda         #<(p9_rxbuf + 4)
            adc         p9_rdi
            sta         r0
            lda         #>(p9_rxbuf + 4)
            adc         #0
            sta         r0 + 1
            MOVR        r1, TASK_INBOX + RQ_BUF
            jsr         CLIENT_WRITE
            pla
            sta         p9_rdi
            cmp         p9_mlen
            bne         :+
            lda         #P9_ST_TAKEN
            sta         p9_st
:
            clc
            rts

; A write: the answer to the T-message read, one R-message whole (its size its count, 7 to P9_MAX), out in a frame
; with the T-message's tag, and kept
p9_write:
            lda         p9_st                               ; (No T-message: no answer)
            bne         :+
@inval:
            lda         #E_INVAL
            sec
            rts
:
            lda         p9_txon                             ; (The last answer still going out: wait)
            lsr
            ora         p9_rq
            beq         :+
            lda         #E_AGAIN
            sec
            rts
:
            lda         TASK_INBOX + RQ_COUNT + 1
            bne         @inval
            lda         TASK_INBOX + RQ_COUNT
            cmp         #7
            bcc         @inval
            cmp         #P9_MAX + 1
            bcs         @inval
            sta         r2
            stz         r2 + 1
            LDR         r0, p9_txbuf + 4
            MOVR        r1, TASK_INBOX + RQ_BUF
            jsr         CLIENT_READ
            lda         TASK_INBOX + RQ_COUNT               ; Its size its count?
            cmp         p9_txbuf + 4
            bne         @inval
            lda         p9_txbuf + 5
            ora         p9_txbuf + 6
            ora         p9_txbuf + 7
            bne         @inval
            lda         #P9_T                               ; The frame: its header, its CRC
            sta         p9_txbuf
            lda         p9_tag
            sta         p9_txbuf + 1
            sta         p9_ktag
            lda         TASK_INBOX + RQ_COUNT
            sta         p9_txbuf + 2
            sta         TASK_INBOX + RQ_DONE
            stz         p9_txbuf + 3
            stz         TASK_INBOX + RQ_DONE + 1
            clc
            adc         #4
            tax
            LDR         p, p9_txbuf
            jsr         p9_crc_of
            ldy         #0
            lda         p9_crcv
            sta         (p),Y
            iny
            lda         p9_crcv + 1
            sta         (p),Y
            clc
            lda         TASK_INBOX + RQ_COUNT
            adc         #4 + 2
            sta         p9_txlen
            lda         p9_crc                              ; Kept, for the same frame again
            sta         p9_kcrc
            lda         p9_crc + 1
            sta         p9_kcrc + 1
            lda         #1
            sta         p9_kept
            sta         p9_rq                               ; (Out: pump's p9_pump)
            stz         p9_st
            clc
            rts

            SER_TX_RING
