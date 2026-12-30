; ****************************************************************************
; pieces.s - compressed files (BIOS ROM page 11: far calls; docs/design/plans/COMPRESS.md): those whose server answered the
; open with QT_COMPRESS.  Their READs and WRITEs come here from file.s through pack.s (K_Z_RW), which maps and locks the
; file's bank.
;   A file is in pieces of PIECE_SIZE bytes, each packed on its own.  The bank has a piece at a time: its bytes unpacked at
; RING, from its packed ones at ZP_BUF.  The server says where each is and how it's kept (RF_PACKED: layout.inc), and never
; packs or unpacks.
;   A file has one bank, from its first READ or WRITE on, whichever fds and tasks have it open (K_Z_JOIN_K): so each sees
; what the others wrote, as with any file.  A channel's in K_CH_ZIN, for both ways.
;   A WRITE changes the piece in the bank (ZS_DIRTY); it's packed and goes to the server when another piece is wanted, when
; a channel closes, and at a WRITE of no bytes (p_flush).  So a file written in small bytes is packed once in 4K; and what
; was written since is lost if the power goes, as a card's last block is.  Nothing more is needed then (no bank: the piece
; is packed in this one), so only the disk can refuse it.  If it does, that piece is lost: every WRITE says so from then on,
; till one of no bytes, or a writer's CLOSE, has (ZS_WERR).  A note that comes as it goes to a slow server (/pc) loses
; nothing: it's still to be written.
;   A server that takes plain READs and WRITEs too (QT_EITHER: /pc's, whose files are ordinary ones, their pieces packed for the
; line alone) is read and written so if there's no memory for a bank, or if the program wants a stream there (COMPRESS).  Its files
; may change under it: at the end of one a READ asks how long it is now, and one from its start gets that piece again (a program
; that looks at a file over and over).

.include "kdefs.inc"
.include "pack.inc"
.include "packer.inc"

PIECE_LOW       = >(PIECE_SIZE - 1)                         ; An offset's second byte: the place in its piece
.assert     <PIECE_SIZE = 0 .and (>RING & PIECE_LOW) = 0 .and <RING = 0 .and <ZP_BUF = 0, error, "pieces.s: a place in a piece"
.assert     PF_PACKED = $80, error, "pieces.s: a form's top bit"

.segment "KCODE_P11"

; ****************************************************************************
; The bank

; Channel F_CH's first READ or WRITE, if it's a compressed file's: its bank: the one the file has already (another
; channel's), or a new one.  The request loaded, and still so after.  OUT: C = 0, .A <> 0: it's a compressed file's; or C = 1,
; .A = E_NOMEM, or its server's error, or 0: there's no memory, and it's a plain file's from now on
p_first:
            FARCALL     f_pieces
            cmp         #0
            bne         :+
            clc
            rts
:
            ldx         F_CH
            ldy         T_REGISTER
            php
            sei
            K0_GET      {K_CH_ZIN,X}
            plp
            cmp         #0
            beq         :+
            clc
            rts
:
            lda         TA_REQ + RQ_FLAGS
            pha
            KCALL_FAR   K_SHB_NEW_K
            bcc         :+
            jmp         @nomem
:
            ldx         RAM_BANK
            phx
            ldx         U_REGISTER
            phx
            pha
            jsr         p_map
            ldx         #ZS_CLEAR - 1
:
            stz         ZS,X
            dex
            bpl         :-
            sta         ZS_FILE                             ; (Its ID: SEG_IDS at least)
            jsr         p_stat                              ; Which file it is, how long
            bcs         @fail
            pla
            pha
            ldx         F_CH
            KCALL_FAR   K_Z_JOIN_K
            tax
            pla
            stx         K_TMP
            cmp         K_TMP                               ; The one it has now isn't this one: this one back
            beq         @joined
            KCALL_FAR   K_SHB_FREE_K
@joined:
            pla
            sta         U_REGISTER
            pla
            sta         RAM_BANK
            FARCALL     f_chload
            pla
            sta         TA_REQ + RQ_FLAGS
            lda         #1
            clc
            rts

@fail:
            tax
            pla
            phx
            KCALL_FAR   K_SHB_FREE_K
            plx
            pla
            sta         U_REGISTER
            pla
            sta         RAM_BANK
            txa
@none:
            ply                                             ; (The flags)
            sec
            rts

@nomem:
            pha
            jsr         p_either
            beq         :+
            pla
            jsr         p_plain
            pla
            sta         TA_REQ + RQ_FLAGS
            lda         #0
            sec
            rts
:
            pla
            bra         @none

; Does channel F_CH's server take plain READs and WRITEs too (QT_EITHER)?  OUT: Z = 0: it does.  Modifies .A, .X, .Y
p_either:
            ldx         F_CH
            ldy         T_REGISTER
            php
            sei
            K0_GET      {K_CH_QTYPE,X}
            plp
            and         #QT_EITHER
            rts

; Channel F_CH's file is a plain one from now on
p_plain:
            ldx         F_CH
            ldy         T_REGISTER
            php
            sei
            stz         T_REGISTER                          ; ---- The kernel task's
            lda         K_CH_QTYPE,X
            and         #<~(QT_COMPRESS | QT_EITHER)
            sta         K_CH_QTYPE,X
            lda         K_CH_MODE,X
            and         #<~(CHZ_IN | CHZ_OUT)
            sta         K_CH_MODE,X
            sty         T_REGISTER                          ; ---- Back
            plp
            rts

; For COMPRESS (pack.s): is channel F_CH, its request loaded, a compressed file's, whose bytes are unpacked already?  One whose
; server takes them plain too is a plain one from now on, what was written gone to it: the stream's on that.  OUT: C = 0,
; .A <> 0, Z = 0: it is; or C = 1, .A = the error
K_Z_ASIS:
            FARCALL     f_pieces
            cmp         #0
            beq         @no
            jsr         p_either
            bne         :+
            lda         #1
            clc
            rts
:
            ldx         F_CH                                ; (A bank it has given up)
            ldy         T_REGISTER
            php
            sei
            K0_GET      {K_CH_ZIN,X}
            plp
            cmp         #0
            beq         :+
            jsr         p_enter
            bcs         @done
            jsr         p_close
            bcs         @done
:
            jsr         p_plain
            FARCALL     f_chload
@no:
            lda         #0
            clc
@done:
            rts

; Shared bank .A at $8000.  Keeps .A, .X, .Y
p_map:
            pha
            lsr
            lsr
            lsr
            lsr
            sta         U_REGISTER
            pla
            pha
            and         #$0F
            ora         #SHARED_BANK
            sta         RAM_BANK
            pla
            rts

; What channel F_CH's file is, from its server (its bank mapped): ZS_ID, ZS_SIZE, ZS_APPEND.  OUT: C = 0; or C = 1, .A = the
; error
p_stat:
            lda         #RF_PACKED | RF_NONBLOCK
            trb         TA_REQ + RQ_FLAGS
            lda         #R_STAT
            sta         TA_REQ + RQ_TYPE
            stz         TA_REQ + RQ_BUF
            lda         #>ZP_BUF
            sta         TA_REQ + RQ_BUF + 1
            lda         #SR_SIZE
            sta         TA_REQ + RQ_COUNT
            stz         TA_REQ + RQ_COUNT + 1
            FARCALL     f_send
            bcs         @done
            ldx         #3
:
            lda         ZP_BUF + SR_QPATH,X
            sta         ZS_ID + 2,X
            lda         ZP_BUF + SR_LENGTH,X
            sta         ZS_SIZE,X
            dex
            bpl         :-
            lda         ZP_BUF + SR_DEV
            sta         ZS_ID
            lda         ZP_BUF + SR_INST
            sta         ZS_ID + 1
            lda         ZP_BUF + SR_MODE + 1
            and         #DM_APPEND
            sta         ZS_APPEND
            clc
@done:
            rts

; In the kernel task: channel .X gets shared bank .A, made for its file (ZS_ID), or the one the file has: another channel's.
; OUT: .A = the one it has; C = 0
K_Z_JOIN_K:
            sta         K_TASK
            stx         K_TMP2
            lda         K_CH_ZIN,X                          ; (Another task's first of this channel came before)
            bne         @done
            ldx         RAM_BANK
            phx
            ldx         U_REGISTER
            phx
            lda         K_TASK
            jsr         p_map
            ldx         #5
:
            lda         ZS_ID,X
            sta         K_PTR,X
            dex
            bpl         :-
            jsr         p_find
            bcc         :+
            lda         K_TASK
            jsr         p_map
:
            inc         ZS_USERS
            ldx         K_TMP2
            sta         K_CH_ZIN,X
            ply
            sty         U_REGISTER
            ply
            sty         RAM_BANK
@done:
            clc
            rts

; In the kernel task: the file whose ZS_ID is at the caller's K_PTR (6 bytes): has it a bank?  OUT: C = 0, and there: its
; length (4), as those who write it have it; or C = 1
K_Z_FIND_K:
            tya
            tax
            ldy         T_REGISTER
            php
            sei
            QL_GET      K_PTR
            sta         K_PTR
            QL_GET      K_PTR + 1
            sta         K_PTR + 1
            QL_GET      K_PTR + 2
            sta         K_PTR + 2
            QL_GET      K_PTR + 3
            sta         K_PTR + 3
            QL_GET      K_PTR + 4
            sta         K_PTR + 4
            QL_GET      K_PTR + 5
            sta         K_PTR + 5
            plp
            stx         K_TASK
            ldx         RAM_BANK
            phx
            ldx         U_REGISTER
            phx
            jsr         p_find
            bcs         :++
            ldx         #3
:
            lda         ZS_SIZE,X
            sta         K_PTR,X
            dex
            bpl         :-
:
            plx
            stx         U_REGISTER
            plx
            stx         RAM_BANK
            bcs         @done
            ldx         K_TASK
            ldy         T_REGISTER
            php
            sei
            lda         K_PTR
            QL_PUT      K_PTR
            lda         K_PTR + 1
            QL_PUT      K_PTR + 1
            lda         K_PTR + 2
            QL_PUT      K_PTR + 2
            lda         K_PTR + 3
            QL_PUT      K_PTR + 3
            plp
            clc
@done:
            rts

; In the kernel task: the bank of the file whose ZS_ID is at K_PTR.  OUT: C = 0: .A = its ID, and it's at $8000; or C = 1
p_find:
            ldy         #CH_MAX - 1
@channel:
            lda         K_CH_REFS,Y
            beq         @next
            lda         K_CH_QTYPE,Y
            and         #QT_COMPRESS
            beq         @next
            lda         K_CH_ZIN,Y
            beq         @next
            jsr         p_map
            ldx         #5
:
            lda         ZS_ID,X
            cmp         K_PTR,X
            bne         @next
            dex
            bpl         :-
            lda         K_CH_ZIN,Y
            clc
            rts

@next:
            dey
            bpl         @channel
            sec
            rts

.assert     K_PTR2 = K_PTR + 2 .and K_CNT = K_PTR + 4, error, "K_Z_JOIN_K: six bytes from K_PTR"

; In the kernel task: channel .X has no bank any more.  OUT: .A = its ID, if no other has it; or 0; C = 0
K_Z_PART_K:
            lda         K_CH_ZIN,X
            stz         K_CH_ZIN,X
            ldx         RAM_BANK
            ldy         U_REGISTER
            jsr         p_map
            dec         ZS_USERS
            beq         :+
            lda         #0
:
            stx         RAM_BANK
            sty         U_REGISTER
            clc
            rts

; Channel F_CH, its bank mapped and locked, is about to close: what's changed goes to the server, and it has no bank any more
; (nor has anything, if it was the last).  OUT: C = 0; or C = 1, .A = the error: something written was lost (a writer's)
p_close:
            jsr         p_flush
            lda         TA_REQ + RQ_MODE
            and         #O_RW_MASK                          ; (O_READ: 0)
            beq         :+
            lda         ZS_WERR
            stz         ZS_WERR
            bne         :+
            lda         ZS_DIRTY                            ; (E_INTR: a note came as it went)
:
            pha
            ldx         F_CH
            KCALL_FAR   K_Z_PART_K
            FARCALL     z_leave
            cmp         #0
            beq         :+
            KCALL_FAR   K_SHB_FREE_K
:
            pla
            cmp         #1                                  ; (C = 1: an error)
            rts

.assert     O_READ = 0, error, "p_close: a reader"

; ****************************************************************************
; Reading and writing

; A READ of the file on channel F_CH, its bank mapped and locked, its request loaded: ZS_LEFT bytes at most from the
; request's offset to ZS_BUF, and the channel's offset on.  OUT: C = 0; or C = 1, .A = the error (ZS_TOTAL: what was read
; before it)
z_pread:
            lda         #RF_NONBLOCK                        ; (It waits, whatever the fd does: a piece takes many requests)
            trb         TA_REQ + RQ_FLAGS
            jsr         p_offset
            lda         ZS_OFS
            ora         ZS_OFS + 1
            ora         ZS_OFS + 2
            ora         ZS_OFS + 3
            ora         ZS_DIRTY
            bne         @more
            jsr         p_either                            ; From the start again: as it is now
            beq         @more
            stz         ZS_PLEN
            stz         ZS_PLEN + 1
@more:
            lda         ZS_LEFT
            ora         ZS_LEFT + 1
            beq         p_end
            jsr         p_here
            bcc         @have
            jsr         p_flush                             ; (An error's the writer's)
            jsr         p_get
            bcs         p_over
@have:
            jsr         p_left                              ; The piece's from here on (none: the file's end) ...
            bcs         @some
            lda         ZS_TOTAL                            ; Its end: unless its server's may have grown since
            ora         ZS_TOTAL + 1
            ora         ZS_DIRTY
            bne         p_end
            jsr         p_either
            beq         p_end
            jsr         p_stat
            bcs         p_over
            jsr         p_past
            bcs         p_end
            jsr         p_get
            bcs         p_over
            jsr         p_left
            bcc         p_end
@some:
            ldx         ZS_N
            jsr         p_most                              ;   as many as are wanted
            lda         ZS_AT
            sta         K_PTR
            lda         ZS_AT + 1
            ora         #>RING
            sta         K_PTR + 1
            FARCALL     z_given
            jsr         p_on
            bra         @more

p_end:
            clc
p_over:                                                     ; The channel's offset: where it got to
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

; A WRITE of the file on channel F_CH, its bank mapped and locked, its request loaded: ZS_LEFT bytes from ZS_BUF at the
; request's offset (an append-only file's end); none: what's changed goes to the server now, and an error's done with.  OUT: as
; z_pread's
z_pwrite:
            lda         #RF_NONBLOCK
            trb         TA_REQ + RQ_FLAGS
            lda         ZS_LEFT
            ora         ZS_LEFT + 1
            bne         @some
            lda         ZS_WERR                             ; (A piece was lost: said once here, and then it's done with)
            stz         ZS_WERR
            bne         @lost
            jsr         p_flush
            bcc         @done
            cmp         #E_INTR                             ; (It's there still)
            beq         @lost
            stz         ZS_WERR
@lost:
            sec
@done:
            rts

@some:
            lda         ZS_WERR                             ; (Said till a writer closes, or writes no bytes)
            bne         @lost
            jsr         p_offset
            lda         ZS_APPEND
            beq         :++
            ldx         #3
:
            lda         ZS_SIZE,X
            sta         ZS_OFS,X
            dex
            bpl         :-
:
            jsr         p_put
            bra         p_over

; ZS_LEFT bytes from ZS_BUF into the file at ZS_OFS.  OUT: C = 0; or C = 1, .A = the error
p_put:
            lda         ZS_LEFT
            ora         ZS_LEFT + 1
            bne         :+
            clc
            rts
:
            jsr         p_here
            bcc         :+
            jsr         p_want
            bcc         :+
            rts
:
            jsr         p_at
            lda         ZS_AT                               ; Zeros from the piece's end to here, if it's shorter
            ldx         ZS_AT + 1
            jsr         p_zeros
            sec                                             ; ZS_N = what's left of a piece from here on, or of the bytes
            lda         #<PIECE_SIZE
            sbc         ZS_AT
            sta         ZS_N
            tax
            lda         #>PIECE_SIZE
            sbc         ZS_AT + 1
            sta         ZS_N + 1
            jsr         p_most
            lda         ZS_BUF
            sta         K_PTR
            lda         ZS_BUF + 1
            sta         K_PTR + 1
            lda         ZS_AT
            sta         K_PTR2
            lda         ZS_AT + 1
            ora         #>RING
            sta         K_PTR2 + 1
            FARCALL     z_take
            FARCALL     z_moved
            lda         #1
            sta         ZS_DIRTY
            clc                                             ; The piece as long as that, at least; and the file
            lda         ZS_AT
            adc         ZS_N
            tax
            lda         ZS_AT + 1
            adc         ZS_N + 1
            cpx         ZS_PLEN
            pha
            sbc         ZS_PLEN + 1
            pla
            bcc         :+
            stx         ZS_PLEN
            sta         ZS_PLEN + 1
:
            jsr         p_on
            jsr         p_past
            bcs         :+
            jmp         p_put
:
            ldx         #3
:
            lda         ZS_OFS,X
            sta         ZS_SIZE,X
            dex
            bpl         :-
            jmp         p_put

; ZS_OFS = the request's offset
p_offset:
            ldx         #3
:
            lda         TA_REQ + RQ_OFFSET,X
            sta         ZS_OFS,X
            dex
            bpl         :-
            rts

; ZS_AT = the place in its piece byte ZS_OFS is at
p_at:
            lda         ZS_OFS
            sta         ZS_AT
            lda         ZS_OFS + 1
            and         #PIECE_LOW
            sta         ZS_AT + 1
            rts

; ZS_N = the bytes of the piece in the ring from byte ZS_OFS on.  OUT: C = 1: there are some
p_left:
            jsr         p_at
            sec
            lda         ZS_PLEN
            sbc         ZS_AT
            sta         ZS_N
            lda         ZS_PLEN + 1
            sbc         ZS_AT + 1
            sta         ZS_N + 1
            bcc         :+
            ora         ZS_N
            cmp         #1
:
            rts

; ZS_OFS on by ZS_N
p_on:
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
            rts

; ZS_N (.X, its low byte) = ZS_LEFT, if that's less
p_most:
            cpx         ZS_LEFT
            lda         ZS_N + 1
            sbc         ZS_LEFT + 1
            bcc         :+
            lda         ZS_LEFT
            sta         ZS_N
            lda         ZS_LEFT + 1
            sta         ZS_N + 1
:
            rts

; Is ZS_OFS at the file's end, or past it?  OUT: C = 1: it is
p_past:
            lda         ZS_OFS
            cmp         ZS_SIZE
            lda         ZS_OFS + 1
            sbc         ZS_SIZE + 1
            lda         ZS_OFS + 2
            sbc         ZS_SIZE + 2
            lda         ZS_OFS + 3
            sbc         ZS_SIZE + 3
            rts

; Is the piece byte ZS_OFS is in the one in the ring?  OUT: C = 0: it is
p_here:
            lda         ZS_PLEN
            ora         ZS_PLEN + 1
            beq         @no
            lda         ZS_OFS + 1
            and         #<~PIECE_LOW
            cmp         ZS_PLACE
            bne         @no
            lda         ZS_OFS + 2
            cmp         ZS_PLACE + 1
            bne         @no
            lda         ZS_OFS + 3
            cmp         ZS_PLACE + 2
            bne         @no
            clc
            rts

@no:
            sec
            rts

; ZS_PLACE = the piece byte ZS_OFS is in
p_place:
            lda         ZS_OFS + 1
            and         #<~PIECE_LOW
            sta         ZS_PLACE
            lda         ZS_OFS + 2
            sta         ZS_PLACE + 1
            lda         ZS_OFS + 3
            sta         ZS_PLACE + 2
            rts

; Zeros in the piece from its end to .X/.A (its low byte), if it's shorter, and it's that long
p_zeros:
            sta         K_CNT
            stx         K_CNT + 1
            lda         ZS_PLEN
            sta         K_PTR
            cmp         K_CNT
            lda         ZS_PLEN + 1
            tay
            sbc         K_CNT + 1
            bcs         @done
            tya
            ora         #>RING
            sta         K_PTR + 1
            lda         K_CNT
            sta         ZS_PLEN
            lda         K_CNT + 1
            sta         ZS_PLEN + 1
            sec                                             ; (How many: its high byte one up, unless the low is 0)
            lda         K_CNT
            sbc         K_PTR
            sta         K_CNT
            tax
            tya
            eor         #$FF
            adc         K_CNT + 1
            cpx         #0
            beq         :+
            inc         a
:
            sta         K_CNT + 1
            lda         #0
            tay
:
            sta         (K_PTR),Y
            iny
            bne         :+
            inc         K_PTR + 1
:
            dex
            bne         :--
            dec         K_CNT + 1
            bne         :--
@done:
            rts

; The piece byte ZS_OFS is in, in the ring to be written: the file's, or a new one, empty (ZS_PLEN = 0), if it's past the
; file's end, or about to be written whole.  The last one filled up with zeros first, if this is after it.  OUT: C = 0; or
; C = 1, .A = the error
p_want:
            jsr         p_flush
            bcc         :+
            jmp         @done
:
            lda         #0                                  ; Does it start at the end, or past it?
            cmp         ZS_SIZE
            lda         ZS_OFS + 1
            and         #<~PIECE_LOW
            sbc         ZS_SIZE + 1
            lda         ZS_OFS + 2
            sbc         ZS_SIZE + 2
            lda         ZS_OFS + 3
            sbc         ZS_SIZE + 3
            bcs         @past
            lda         ZS_OFS + 1                          ; No: all of it to be written over?
            and         #PIECE_LOW
            ora         ZS_OFS
            bne         :+
            lda         ZS_LEFT + 1
            cmp         #>PIECE_SIZE
            bcs         @new
:
            jmp         p_get

@past:
            lda         ZS_SIZE + 1                         ; Yes: is the last one full?
            and         #PIECE_LOW
            ora         ZS_SIZE
            beq         @new
            ldx         #3                                  ; No: zeros to its end
:
            lda         ZS_OFS,X
            pha
            lda         ZS_SIZE,X
            sta         ZS_OFS,X
            dex
            bpl         :-
            jsr         p_here
            bcc         :+
            jsr         p_get
            bcs         @back
:
            lda         #<PIECE_SIZE
            ldx         #>PIECE_SIZE
            jsr         p_zeros
            lda         #1
            sta         ZS_DIRTY
            stz         ZS_SIZE
            clc
            lda         ZS_PLACE
            adc         #>PIECE_SIZE
            sta         ZS_SIZE + 1
            lda         ZS_PLACE + 1
            adc         #0
            sta         ZS_SIZE + 2
            lda         ZS_PLACE + 2
            adc         #0
            sta         ZS_SIZE + 3
            jsr         p_flush
@back:
            tay                                             ; (C kept)
            ldx         #<-4
:
            pla
            sta         ZS_OFS - $FC,X
            inx
            bne         :-
            tya
            bcs         @done
@new:
            jsr         p_place
            stz         ZS_PLEN
            stz         ZS_PLEN + 1
            clc
@done:
            rts

; What's changed in the piece in the ring to the server: packed, if that's fewer blocks, and these fit after the ring; or as
; it is; or none, if it's all zeros.  OUT: C = 0; or C = 1, .A = the error: the piece is lost, and the file as the server
; has it
p_flush:
            lda         ZS_DIRTY
            bne         :+
            clc
            rts
:
            stz         ZS_DIRTY
            lda         ZS_PLEN                             ; Zeros after it, to its block's end; ZS_WANT = its pages,
            pha                                             ;   two a block
            cmp         #1
            lda         ZS_PLEN + 1
            pha
            adc         #1
            and         #<~1
            sta         ZS_WANT
            tax
            lda         #0
            jsr         p_zeros
            pla
            sta         ZS_PLEN + 1
            pla
            sta         ZS_PLEN
            stz         K_PTR                               ; All zeros?
            lda         #>RING
            sta         K_PTR + 1
            ldx         ZS_WANT
            ldy         #0
:
            lda         (K_PTR),Y
            bne         @some
            iny
            bne         :-
            inc         K_PTR + 1
            dex
            bne         :-
            stz         ZS_WANT
            lda         #0
            tay
            jmp         @send

@some:
            FARCALL     z_keep
            stz         ip
            lda         #>RING
            sta         ip + 1
            clc
            adc         ZS_PLEN + 1
            sta         end + 1
            lda         ZS_PLEN
            sta         end
            jsr         p_pack
            lda         op
            sta         ZS_N
            lda         op + 1
            sta         ZS_N + 1
            FARCALL     z_unkeep
            bcs         @plain
            lda         ZS_N                                ; Its pages: fewer than as it is?
            cmp         #1
            lda         ZS_N + 1
            adc         #1
            and         #<~1
            sec
            sbc         #>ZP_BUF
            cmp         ZS_WANT
            bcs         @plain
            cmp         #>ZP_MOST + 1
            bcs         @plain
            sta         ZS_WANT
            lda         ZS_N                                ; (Zeros to its last block's end)
            sta         K_PTR
            lda         ZS_N + 1
            sta         K_PTR + 1
@pad:
            lda         K_PTR
            bne         :+
            lda         K_PTR + 1
            lsr
            bcc         @padded
:
            lda         #0
            sta         (K_PTR)
            inc         K_PTR
            bne         @pad
            inc         K_PTR + 1
            bra         @pad

@padded:
            lda         ZS_WANT
            lsr
            ora         #PF_PACKED
            ldy         #>ZP_BUF
            bra         @send

@plain:
            lda         ZS_WANT
            lsr
            ldy         #>RING
@send:
            sta         ZS_FORM
            stz         TA_REQ + RQ_BUF
            sty         TA_REQ + RQ_BUF + 1
            lda         #RF_PACKED
            tsb         TA_REQ + RQ_FLAGS
            stz         TA_REQ + RQ_OFFSET
            ldx         #2
:
            lda         ZS_PLACE,X
            sta         TA_REQ + RQ_OFFSET + 1,X
            dex
            bpl         :-
            stz         ZS_GOT                              ; (The pages gone)
@block:                                                     ; A block a request; one with none, if it has none
            lda         #R_WRITE
            sta         TA_REQ + RQ_TYPE
            lda         ZS_FORM
            sta         TA_REQ + RQ_PERM
            lda         ZS_PLEN
            sta         TA_REQ + RQ_COUNT
            lda         ZS_PLEN + 1
            sta         TA_REQ + RQ_COUNT + 1
            stz         TA_REQ + RQ_DONE
            stz         TA_REQ + RQ_DONE + 1
            FARCALL     f_send
            bcs         @lost
            lda         ZS_WANT                             ; (A piece of zeros: that was it)
            beq         @sent
            lda         TA_REQ + RQ_DONE                    ; (0: the block, whole)
            ora         TA_REQ + RQ_DONE + 1
            bne         :+
            lda         #>512
            sta         TA_REQ + RQ_DONE + 1
:
            jsr         p_step
            bcc         @block
            inc         ZS_GOT
            inc         ZS_GOT
            lda         ZS_GOT
            cmp         ZS_WANT
            bcc         @block
@sent:
            lda         #RF_PACKED
            trb         TA_REQ + RQ_FLAGS
            clc
            rts

@lost:
            cmp         #E_INTR                             ; A note: it's as it was, to go again
            bne         :+
            sta         ZS_DIRTY
            lda         #RF_PACKED
            trb         TA_REQ + RQ_FLAGS
            lda         #E_INTR
            sec
            rts
:
            sta         ZS_WERR
            stz         ZS_PLEN
            stz         ZS_PLEN + 1
            jsr         p_stat
            lda         ZS_WERR
            sec
            rts

.assert     <ZP_MOST = 0 .and (>ZP_BUF & 1) = 0, error, "p_flush: the packed bytes' pages"

; The request's buffer and offset on by the bytes it did (RQ_DONE).  OUT: C = 1: to a block's end
p_step:
            clc
            lda         TA_REQ + RQ_OFFSET
            adc         TA_REQ + RQ_DONE
            sta         TA_REQ + RQ_OFFSET
            lda         TA_REQ + RQ_OFFSET + 1
            adc         TA_REQ + RQ_DONE + 1
            sta         TA_REQ + RQ_OFFSET + 1
            clc
            lda         TA_REQ + RQ_BUF
            adc         TA_REQ + RQ_DONE
            sta         TA_REQ + RQ_BUF
            lda         TA_REQ + RQ_BUF + 1
            adc         TA_REQ + RQ_DONE + 1
            sta         TA_REQ + RQ_BUF + 1
            and         #>(512 - 1)
            ora         TA_REQ + RQ_BUF
            eor         #$FF                                ; (0: C = 1)
            cmp         #$FF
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
            jsr         p_place
            stz         TA_REQ + RQ_OFFSET
            ldx         #2
:
            lda         ZS_PLACE,X
            sta         TA_REQ + RQ_OFFSET + 1,X
            dex
            bpl         :-
            stz         TA_REQ + RQ_BUF
            lda         #>ZP_BUF
            sta         TA_REQ + RQ_BUF + 1
            stz         ZS_GOT                              ; (The pages that have come)
@block:
            sec                                             ; (The block's bytes still to come)
            lda         #<512
            sbc         TA_REQ + RQ_BUF
            sta         TA_REQ + RQ_COUNT
            lda         TA_REQ + RQ_BUF + 1
            and         #>(512 - 1)
            eor         #$FF
            adc         #>512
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
            lda         TA_REQ + RQ_DONE                    ; (Some of a block, or all of it)
            ora         TA_REQ + RQ_DONE + 1
            beq         @bad
            jsr         p_step
            bcc         @block
            lda         ZS_GOT                              ; The first, and not packed: to RING, and the rest there
            bne         @next
            bit         TA_REQ + RQ_PERM
            bmi         @next
            lda         #>(RING + 512)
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

@plain:                                                     ; (Are there as many as its length?  More: it was cut short)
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

; ****************************************************************************
; Its length

; For a file made another length (R_WSTAT: file.s), its request loaded, the length at TA_PATH + SR_LENGTH: what's changed
; goes to the server first; and a longer one is written to there: a 0 at its end, so zeros all the way.  OUT: C = 0: the
; server has at least that; or C = 1, .A = the error
K_Z_LEN:
            jsr         p_enter
            bcs         @none
            jsr         p_flush
            bcs         @leave
            lda         ZS_SIZE
            cmp         TA_PATH + SR_LENGTH
            lda         ZS_SIZE + 1
            sbc         TA_PATH + SR_LENGTH + 1
            lda         ZS_SIZE + 2
            sbc         TA_PATH + SR_LENGTH + 2
            lda         ZS_SIZE + 3
            sbc         TA_PATH + SR_LENGTH + 3
            lda         #0
            bcs         @ok
            sec
            lda         TA_PATH + SR_LENGTH
            sbc         #1
            sta         ZS_OFS
            lda         TA_PATH + SR_LENGTH + 1
            sbc         #0
            sta         ZS_OFS + 1
            lda         TA_PATH + SR_LENGTH + 2
            sbc         #0
            sta         ZS_OFS + 2
            lda         TA_PATH + SR_LENGTH + 3
            sbc         #0
            sta         ZS_OFS + 3
            stz         TA_PATH
            lda         #<TA_PATH
            sta         ZS_BUF
            lda         #>TA_PATH
            sta         ZS_BUF + 1
            lda         #1
            sta         ZS_LEFT
            stz         ZS_LEFT + 1
            jsr         p_put
            bcs         @leave
            jsr         p_flush
            bra         @leave

@ok:
            clc
@leave:
            FARCALL     z_leave
            rts

@none:
            cmp         #1                                  ; (0: a plain file's now, its server's to do)
            rts

; For a file just cut short, or emptied (R_WSTAT, O_TRUNC, CREATE: file.s), its request loaded: what the bank has of it isn't
; so any more.  OUT: C = 0; or C = 1, .A = the error
K_Z_CUT:
            jsr         p_enter
            bcs         @done
            stz         ZS_DIRTY
            stz         ZS_PLEN
            stz         ZS_PLEN + 1
            jsr         p_stat
            FARCALL     z_leave
            rts
@done:
            cmp         #1                                  ; (0: a plain file's now)
            rts

; For SEEK from the end (file.s): the request's offset = the file's length, what's still in the bank too.  OUT: C = 0; or
; C = 1, .A = the error
K_Z_SIZE:
            jsr         p_enter
            bcs         @done
            ldx         #3
:
            lda         ZS_SIZE,X
            sta         TA_REQ + RQ_OFFSET,X
            dex
            bpl         :-
            FARCALL     z_leave
            clc
@done:
            rts

; For a stat record just read (file.s), a compressed file's, at r0: its length = the file's, if it has a bank: what's still
; there too.  OUT: C = 0
K_Z_STAT:
            ldy         #SR_DEV
            lda         (r0),Y
            sta         K_PTR
            iny
            lda         (r0),Y
            sta         K_PTR + 1
            ldy         #SR_QPATH
            ldx         #0
:
            lda         (r0),Y
            sta         K_PTR + 2,X
            iny
            inx
            cpx         #4
            bcc         :-
            KCALL_FAR   K_Z_FIND_K
            bcs         @none
            ldy         #SR_LENGTH
            ldx         #0
:
            lda         K_PTR,X
            sta         (r0),Y
            iny
            inx
            cpx         #4
            bcc         :-
@none:
            clc
            rts

.assert     SR_INST = SR_DEV + 1, error, "K_Z_STAT: the file's ZS_ID"

; Channel F_CH's file's bank mapped and locked (z_leave after).  OUT: C = 0; or C = 1, .A = the error
p_enter:
            jsr         p_first
            bcs         :+
            lda         #R_READ                             ; (A file's: K_CH_ZIN's, both ways)
            FARCALL     z_enter
:
            rts

; ****************************************************************************
; The ring's bytes from ip to end packed at ZP_BUF, on their own.  OUT: C = 0: op past them; or C = 1: they'd take more than
; ZP_MOST
p_pack:
            PACKER      1

.segment "KRODATA_P11"
            SCRAMBLE
