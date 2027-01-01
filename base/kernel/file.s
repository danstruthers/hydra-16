; ****************************************************************************
; file.s - files (BIOS ROM page 4: far calls; docs/design/reimplementation-from-scratch.md, §12).
;
; An fd (TA_FD, in the task's OS area) names a channel, in the kernel task: its server's task and device letter,
; the server's fid, its mode and qid type, its offset, and how many fds name it (K_CH_*).  A request is a block in
; the client's TA_REQ (RQ_*: appendix B) and, for a name, its TA_PATH; the call SCALLs the server, whose serve
; entry takes them (SRV_TAKE), answers in registers (C, .A) and puts what it returns (a new fid, the count done)
; back (SRV_REPLY).  Data moves between the client's buffer and the server's memory by kcopy (CLIENT_READ,
; CLIENT_WRITE), with the client waiting in its call: kcopy's safe partner.
;
; Blocking, the same everywhere: a server never waits inside a request.  With nothing for it yet, it answers
; E_AGAIN; the call waits till the server's event count changes from what it was as the server took the request
; (or a WAKE: a wait mask's), and asks again, or answers E_AGAIN itself for a non-blocking fd.  A note ends the wait:
; the server gets R_FLUSH, the call E_INTR.  READ asks at most IO_UNIT at a time, and goes on till the count is
; done, the end of the file, or a short count; WRITE till the count is done.
;
; The channels' fields are read and written with quick looks (the offset after each request; a count of fds
; with an inc or a dec, IRQs off); a channel is taken, and a device found, in KCALLs.
;
; A name is made whole and clean here (the current directory before a relative one; ".", "..", "//"), then found in
; the namespace (ns.s, page 6): its candidates, tried in turn till one is there (a member whose device is gone,
; E_NODEV, is passed over as one without the name: a RAM disk stopped leaves /bin's union working).  A channel
; opened on a mount point with more members than one is a union directory: a READ reads the members in turn.

.include "kdefs.inc"

.segment "KCODE_P4"

; ****************************************************************************
; Opening and closing

; OPEN: open a file.  IN: r0 = its path; .A = the mode (O_*).  OUT: .A = an fd; or C = 1, .A = E_NOENT, E_NODEV,
; E_NAMETOOLONG, E_MFILE (no fd free), E_NFILE (no channel free), or the server's error
K_OPEN:
            ldx         #R_OPEN
            stz         TA_REQ + RQ_PERM
            bra         f_open

; CREATE: make a file, or a directory, and open it.  IN: r0 = its path; .A = the mode; .X = its mode's high byte
; (DM_DIR: a directory; DM_COMPRESS: O_COMPRESS in .A makes it so too).  OUT: as OPEN's
K_CREATE:
            stx         TA_REQ + RQ_PERM
            tax                                             ; (A disk that can have it makes a compressed file; any
            and         #O_COMPRESS                         ;   other's is a stream)
            tsb         TA_REQ + RQ_PERM
            txa
            ldx         #R_CREATE
f_open:
            stx         TA_REQ + RQ_TYPE
            and         #<~(CHZ_IN | CHZ_OUT)               ; (The kernel's own)
            sta         TA_REQ + RQ_MODE
            jsr         f_flags
            lda         TA_REQ + RQ_FLAGS                   ; (As the caller has it)
            sta         F_CHUNK
            jsr         f_name                              ; Its candidates
            bcs         @out
            jsr         f_newfd                             ; An fd ...
            bcs         @out
            KCALL_FAR   K_CH_NEW_K                          ; ... and a channel
            bcc         :+
@out:
            rts
:
            sta         F_CH
@cand:                                                      ; Each candidate, till one opens (a CREATE has one)
            ldx         #0
            lda         TA_REQ + RQ_TYPE
            cmp         #R_CREATE
            bne         :+
            inx
:
            txa
            jsr         f_cand
            bcc         :+
            jmp         @undo
:
            txa                                             ; Bound with MCOMPRESS: as if with O_COMPRESS
            and         #MCOMPRESS
            beq         :++
            ldx         TA_REQ + RQ_TYPE
            cpx         #R_CREATE
            bne         :+
            tsb         TA_REQ + RQ_PERM
:
            lda         #RF_COMPRESS
:
            ora         F_CHUNK
            sta         TA_REQ + RQ_FLAGS
            jsr         f_zero
            jsr         f_send
            bcc         @opened
            jsr         f_pass                              ; (Not in that member, or its device gone: the next)
            bcc         @cand
            jmp         @undo

@opened:
            lda         TA_REQ + RQ_PERM                    ; A compressed file, in pieces: its READs and WRITEs are
            bmi         :+                                  ;   pack.s's
            and         #QT_COMPRESS
            beq         :+
            lda         #CHZ_IN | CHZ_OUT
            tsb         TA_REQ + RQ_MODE
:
            jsr         f_chset                             ; The channel: what the server answered
            lda         F_EXACT                             ; A mount point with more members than one: a union
            beq         :+                                  ;   directory, its members read in turn (but not if its
            lda         F_NMEM                              ;   first is a file: it's that file)
            cmp         #2
            bcc         :+
            lda         TA_REQ + RQ_PERM
            bpl         :+
            lda         F_CH
            KCALL_FAR   K_NS_UNION_K
:
            ldx         F_FD
            lda         F_CH
            sta         TA_FD,X
            lda         TA_REQ + RQ_PERM
            bmi         @open
            and         #QT_COMPRESS
            bne         @pieces
            lda         TA_REQ + RQ_FLAGS                   ; O_COMPRESS: its bytes packed (pack.s), but a directory's,
            and         #RF_COMPRESS                        ;   and a file's that are already
            beq         @open
            jsr         f_stream
            bcs         @unpacked
            lda         F_CHUNK
            inc         a                                   ; (O_READ, O_WRITE, O_RDWR: Z_READS, Z_WRITES, both)
            FARCALL     K_Z_ON
            bcs         @unpacked
            bra         @open

@pieces:                                                    ; A compressed file: emptied?  What others have of it isn't so
            lda         TA_REQ + RQ_TYPE
            cmp         #R_CREATE
            beq         :+
            lda         TA_REQ + RQ_MODE
            and         #O_TRUNC
            beq         @open
:
            FARCALL     K_Z_CUT
            bcs         @unpacked
@open:
            lda         F_FD
            clc
@done:
            rts

@unpacked:                                                  ; (No bank for it, or it can't be: closed again)
            pha
            lda         F_FD
            jsr         K_CLOSE
            pla
            sec
            rts

.assert     DM_COMPRESS = O_COMPRESS, error, "K_CREATE: O_COMPRESS is DM_COMPRESS"
.assert     Z_READS = O_READ + 1 .and Z_WRITES = O_WRITE + 1 .and (Z_READS | Z_WRITES) = O_RDWR + 1, error, "f_open: K_Z_ON's .A"
.assert     QT_DIR = $80, error, "f_open: a directory's bit"
.assert     MCOMPRESS = DM_COMPRESS, error, "f_open: a CREATE's"

@undo:                                                      ; (The channel back: no fd names it)
            jsr         f_chfree
            sec
            rts

; Can channel F_CH's file, just opened (TA_REQ has its mode), be a stream?  Not a file with something in it, to be written
; and not emptied: a stream is from its start on, over what's there (and an append's seek to its end can't be).  OUT:
; F_CHUNK = O_READ, O_WRITE or O_RDWR; C = 0; or C = 1, .A = E_INVAL
f_stream:
            lda         TA_REQ + RQ_MODE
            and         #O_RW_MASK
            sta         F_CHUNK
            beq         @ok                                 ; (O_READ)
            lda         TA_REQ + RQ_TYPE
            cmp         #R_CREATE
            beq         @ok
            lda         TA_REQ + RQ_MODE
            and         #O_TRUNC
            bne         @ok
            jsr         f_chload
            jsr         f_length
            bcs         @ok                                 ; (It has none to say)
            lda         TA_PATH + SR_LENGTH
            ora         TA_PATH + SR_LENGTH + 1
            ora         TA_PATH + SR_LENGTH + 2
            ora         TA_PATH + SR_LENGTH + 3
            beq         @ok
            FAIL        E_INVAL

@ok:
            clc
            rts

; Channel F_CH free again (no fd names it).  Keeps .A
f_chfree:
            pha
            ldx         F_CH
            ldy         T_REGISTER
            php
            sei
            stz         T_REGISTER
            stz         K_CH_REFS,X
            sty         T_REGISTER
            plp
            pla
            rts

; PIPE: a pipe (#|): two fds, .A to read from and .X to write to.  OUT: or C = 1, .A = E_NODEV (no #|), E_MFILE,
; E_NFILE, or the server's error
K_PIPE:
            lda         #<f_s_pipe
            sta         r0
            lda         #>f_s_pipe
            sta         r0 + 1
            lda         #O_READ                             ; The read end: a new pipe
            jsr         K_OPEN
            bcs         @done
            pha                                             ; (Its fd)
            jsr         f_fd
            jsr         f_chload                            ; (Its server and fid)
            jsr         f_newfd                             ; The write end: an fd ...
            bcs         @undo
            KCALL_FAR   K_CH_NEW_K                          ;   a channel ...
            bcs         @undo
            sta         F_CH
            lda         #R_DUP                              ;   and the pipe's other end (its server's R_DUP)
            sta         TA_REQ + RQ_TYPE
            lda         #O_WRITE
            sta         TA_REQ + RQ_MODE
            jsr         f_flags
            jsr         f_send
            bcs         @free
            jsr         f_chset
            ldx         F_FD
            lda         F_CH
            sta         TA_FD,X
            pla                                             ; (The read end's fd)
            clc
@done:
            rts

@free:
            jsr         f_chfree
@undo:                                                      ; (The read end closed: the error kept)
            plx
            pha
            txa
            jsr         K_CLOSE
            pla
            sec
            rts

; CLOSE: close an fd.  IN: .A = the fd.  OUT: C = 0; or C = 1, .A = E_BADF, or the server's error: something written
; to the file was lost (its last block, its length).  The fd is closed whatever's answered.  The last fd to close its
; channel clunks the server's fid, and gets the error
K_CLOSE:
            jsr         f_fd
            bcc         :+
            rts
:
            ldx         F_FD
            lda         #$FF
            sta         TA_FD,X
f_release:                                                  ; (Channel F_CH: one fd fewer)
            ldx         F_CH
            ldy         T_REGISTER
            php
            sei
            stz         T_REGISTER
            lda         K_CH_REFS,X
            dec         a
            beq         :+                                  ; (The last fd: the count stays 1 till the clunk's
            sta         K_CH_REFS,X                         ;   done, below)
:
            sty         T_REGISTER
            plp
            cmp         #0
            bne         @kept
            jsr         f_chload                            ; The last: the server forgets the fid
            lda         TA_REQ + RQ_MODE                    ; A compressed stream's end first
            and         #CHZ_IN | CHZ_OUT
            beq         :+
            FARCALL     K_Z_OFF
            bcs         :+
            lda         #0
:
            sta         F_CHUNK                             ; (Its error, or 0)
            lda         #R_CLUNK
            sta         TA_REQ + RQ_TYPE
            lda         F_SRV
            cmp         #TASKS                              ; (Its server has ended: nothing to tell)
            bcc         :+
            clc
            bra         :++
:
            jsr         f_send
:
            pha                                             ; (Its answer, kept)
            php
            lda         F_CH                                ; (A union directory's namespace: one user fewer)
            KCALL_FAR   K_NS_UREL_K
            jsr         f_chfree                            ; Free only now.  (A count of 0 is a free channel,
                                                            ;   K_CH_NEW_K's for another task's OPEN, and this
                                                            ;   task may be switched out before f_chload: the
                                                            ;   clunk was that channel's then, and this one's
                                                            ;   never sent, a pipe's reader waiting for ever)
            plp
            pla                                             ; (C kept)
            bcs         :+
            ldx         F_CHUNK
            beq         :+
            txa
            sec
:
            rts

@kept:
            clc
            rts

; Every fd closed (a task's end: K_EXITS)
K_CLOSE_ALL:
            ldx         #FD_MAX - 1
@fd:
            phx
            txa
            jsr         f_fd
            bcs         @next
            ldx         F_CH                                ; A compressed stream: ended, if this task began it
            ldy         T_REGISTER
            php
            sei
            K0_GET      {K_CH_MODE,X}
            plp
            and         #CHZ_IN | CHZ_OUT
            beq         :+
            FARCALL     K_Z_DROP
:
            plx
            phx
            txa
            jsr         K_CLOSE
@next:
            plx
            dex
            bpl         @fd
            rts

; DUP: another fd for the same channel (the same offset).  IN: .A = an fd.  OUT: .A = the new fd (the lowest
; free); or C = 1, .A = E_BADF, E_MFILE
K_DUP:
            jsr         f_fd
            bcs         @done
            jsr         f_newfd
            bcs         @done
            jsr         f_share
            lda         F_FD
            clc
@done:
            rts

; DUP2: fd .X for the same channel as fd .A (closed first if it's open).  OUT: C = 0; or C = 1, .A = E_BADF
K_DUP2:
            cpx         #FD_MAX
            bcs         @badf
            phx
            jsr         f_fd
            plx
            bcs         @done
            cpx         F_FD
            beq         @same
            lda         F_CH
            pha
            phx
            txa
            jsr         K_CLOSE                             ; (If it's open)
            plx
            stx         F_FD
            pla
            sta         F_CH
            jsr         f_share
@same:
            clc
@done:
            rts

@badf:
            FAIL        E_BADF

; ****************************************************************************
; Reading and writing

; READ: .A = an fd; r0 = a buffer; r1 = a count.  OUT: .A/.X = the count read (0: the end of the file); or C = 1,
; .A = E_BADF, E_AGAIN (non-blocking, nothing yet), E_INTR (a note), or the server's error
K_READ:
            ldx         #R_READ
            bra         f_rw

; READ_NOW: READ, of what's there now: E_AGAIN rather than a wait, whatever the fd's mode
K_READ_NOW:
            ldx         #R_READ | FR_NOW
            bra         f_rw

; WRITE: .A = an fd; r0 = the data; r1 = its count.  OUT: .A/.X = the count written; or C = 1, as READ's
K_WRITE:
            ldx         #R_WRITE
FR_NOW          = $80                                       ; f_rw's .X: the request, and this: not to wait

f_rw:
            stx         F_CHUNK                             ; (The request, a moment)
            jsr         f_fd
            bcc         :+
            rts
:
            jsr         f_chload
            lda         F_CHUNK
            bpl         :+
            and         #<~FR_NOW                           ; (READ_NOW's: non-blocking, this once)
            sta         F_CHUNK
            lda         #RF_NONBLOCK
            sta         TA_REQ + RQ_FLAGS
:
            lda         TA_REQ + RQ_MODE                    ; Open for it?  (Reads: O_READ or O_RDWR; writes:
            and         #O_RW_MASK                          ;   O_WRITE or O_RDWR)
            ldx         F_CHUNK
            cpx         #R_READ
            bne         :+
            cmp         #O_WRITE
            beq         @notopen
            bra         @open
:
            cmp         #O_READ
            bne         @open
@notopen:
            lda         #E_BADF
            sec
            rts

@open:
            lda         #CHZ_IN                             ; A compressed stream's?  (pack.s)
            cpx         #R_READ
            beq         :+
            lda         #CHZ_OUT
:
            and         TA_REQ + RQ_MODE
            beq         @plain
            phx
            txa
            FARCALL     K_Z_RW
            ply                                             ; (Not .X: it has the count's high byte)
            bcs         :+
            rts
:
            cmp         #0                                  ; (0: no memory for its bank, and its server takes it plain:
            beq         :+                                  ;   it's a file as any other from now on)
            rts
:
            tya
            tax                                             ; R_READ or R_WRITE again
@plain:
            lda         r1                                  ; The count, the buffer
            sta         F_LEFT
            lda         r1 + 1
            sta         F_LEFT + 1
            lda         r0
            sta         TA_REQ + RQ_BUF
            lda         r0 + 1
            sta         TA_REQ + RQ_BUF + 1
            txa
; The bytes themselves, whatever the channel's mode (pack.s calls it too): F_LEFT of them, at RQ_BUF.  IN: .A = R_READ or
; R_WRITE, the rest of the request loaded.  OUT: as READ's and WRITE's
f_raw:
            sta         TA_REQ + RQ_TYPE
            stz         F_TOTAL
            stz         F_TOTAL + 1
@chunk:
            lda         F_LEFT                              ; At most IO_UNIT at a time
            ora         F_LEFT + 1
            beq         @done
            lda         F_LEFT
            sta         F_CHUNK
            lda         F_LEFT + 1
            sta         F_CHUNK + 1
            cmp         #>IO_UNIT
            bcc         :+
            lda         #<IO_UNIT
            sta         F_CHUNK
            lda         #>IO_UNIT
            sta         F_CHUNK + 1
:
            lda         F_CHUNK
            sta         TA_REQ + RQ_COUNT
            lda         F_CHUNK + 1
            sta         TA_REQ + RQ_COUNT + 1
            stz         TA_REQ + RQ_DONE
            stz         TA_REQ + RQ_DONE + 1
            jsr         f_send
            bcs         @error
            jsr         f_moved                             ; The offset, the buffer, the counts on
            lda         TA_REQ + RQ_DONE                    ; Nothing: the end (of the file, or of what's there)
            ora         TA_REQ + RQ_DONE + 1
            beq         @eof
            lda         TA_REQ + RQ_TYPE                    ; A short read: that's all for now (a short write:
            cmp         #R_WRITE                            ;   the rest, in the next request)
            beq         @chunk
            lda         TA_REQ + RQ_DONE
            cmp         F_CHUNK
            lda         TA_REQ + RQ_DONE + 1
            sbc         F_CHUNK + 1
            bcc         @done
            jmp         @chunk

@eof:                                                       ; The end: but a union directory's member's is the next
            lda         TA_REQ + RQ_TYPE                    ;   member's start
            cmp         #R_READ
            bne         @done
            jsr         f_unext
            bcs         @done
            jmp         @chunk

@done:
            lda         F_TOTAL
            ldx         F_TOTAL + 1
            clc
            rts

@error:                                                     ; An error after some was moved: what was moved
            pha
            lda         F_TOTAL
            ora         F_TOTAL + 1
            beq         :+
            pla
            bra         @done
:
            pla
            sec
            rts

@badf:
            FAIL        E_BADF

; Channel F_CH at the end of what it's reading: if it's a union directory, its next member opened in its place, from
; its start (a member that isn't there, or isn't a directory, as a card's file called bin: the one after it).  OUT: C = 0:
; read on; C = 1: the end (the channel still at its last member's, so another READ says so too)
f_unext:
            lda         F_SRV                               ; (The member it's at: its server, its fid)
            pha
            lda         TA_REQ + RQ_FID
            pha
@next:
            lda         F_CH
            KCALL_FAR   K_NS_UNEXT_K                        ; (The next member's name: TA_PATH, RQ_DEV, RQ_SPEC)
            bcs         @end
            sta         F_SRV
            lda         #R_OPEN                             ; (In the channel's mode: RQ_MODE, as loaded)
            sta         TA_REQ + RQ_TYPE
            stz         TA_REQ + RQ_PERM
            jsr         f_zero
            jsr         f_send
            bcc         @opened
            cmp         #E_NOENT                            ; (Not in that member, or its device gone: the next)
            beq         @next
            cmp         #E_NODEV
            beq         @next
            lda         #$FF                                ; (Its server's error: the channel's dead, as the next
            sta         F_SRV                               ;   READ says)
            bra         @new

@opened:
            lda         TA_REQ + RQ_PERM
            bmi         @new
            lda         #R_CLUNK                            ; (Not a directory)
            sta         TA_REQ + RQ_TYPE
            jsr         f_send
            bra         @next

@new:
            jsr         f_chset
            pla                                             ; The one before's fid forgotten
            sta         TA_REQ + RQ_FID
            pla
            sta         F_SRV
            lda         #R_CLUNK
            sta         TA_REQ + RQ_TYPE
            jsr         f_send
            jsr         f_chload
            lda         #R_READ
            sta         TA_REQ + RQ_TYPE
            ldx         F_SRV
            cpx         #$FF                                ; (C = 1: dead)
            rts

@end:
            pla
            pla
            sec
            rts

; The request's offset and count: 0
f_zero:
            ldx         #3
:
            stz         TA_REQ + RQ_OFFSET,X
            dex
            bpl         :-
            stz         TA_REQ + RQ_COUNT
            stz         TA_REQ + RQ_COUNT + 1
            rts

; RQ_DONE moved: the offset (the request's, and the channel's), the buffer, the total and the count left on
f_moved:
            clc
            lda         TA_REQ + RQ_OFFSET
            adc         TA_REQ + RQ_DONE
            sta         TA_REQ + RQ_OFFSET
            lda         TA_REQ + RQ_OFFSET + 1
            adc         TA_REQ + RQ_DONE + 1
            sta         TA_REQ + RQ_OFFSET + 1
            bcc         :+
            inc         TA_REQ + RQ_OFFSET + 2
            bne         :+
            inc         TA_REQ + RQ_OFFSET + 3
:
            jsr         f_setoff
            clc
            lda         TA_REQ + RQ_BUF
            adc         TA_REQ + RQ_DONE
            sta         TA_REQ + RQ_BUF
            lda         TA_REQ + RQ_BUF + 1
            adc         TA_REQ + RQ_DONE + 1
            sta         TA_REQ + RQ_BUF + 1
            clc
            lda         F_TOTAL
            adc         TA_REQ + RQ_DONE
            sta         F_TOTAL
            lda         F_TOTAL + 1
            adc         TA_REQ + RQ_DONE + 1
            sta         F_TOTAL + 1
            sec
            lda         F_LEFT
            sbc         TA_REQ + RQ_DONE
            sta         F_LEFT
            lda         F_LEFT + 1
            sbc         TA_REQ + RQ_DONE + 1
            sta         F_LEFT + 1
            bcs         :+
            stz         F_LEFT                              ; (More than asked: none left)
            stz         F_LEFT + 1
:
            rts

; The file of the request loaded (f_chload): its length, from its stat, in TA_PATH (no name goes with it) at SR_LENGTH.
; OUT: C = 0; or C = 1, .A = the error
f_length:
            lda         #<TA_PATH
            sta         TA_REQ + RQ_BUF
            lda         #>TA_PATH
            sta         TA_REQ + RQ_BUF + 1
            lda         #SR_SIZE
            sta         TA_REQ + RQ_COUNT
            stz         TA_REQ + RQ_COUNT + 1
            lda         #R_STAT
            sta         TA_REQ + RQ_TYPE
            jmp         f_send

; SEEK: move an fd's offset.  IN: .A = the fd; r0, r1 = the offset (low word, high word: signed); .X = from where:
; 0 the start, 1 the offset now, 2 the end.  OUT: r0, r1 = the new offset; or C = 1, .A = E_BADF, E_INVAL (a union
; directory's too: its offset is in the member it's at)
K_SEEK:
            cpx         #3
            bcc         :+
            jmp         @inval
:
            stx         F_CHUNK
            jsr         f_fd
            bcc         :+
            jmp         @done
:
            jsr         f_chload
            ldx         F_CH                                ; (Not in a union directory: the kernel task's channels)
            ldy         T_REGISTER
            php
            sei
            stz         T_REGISTER
            lda         K_CH_UFROM,X
            sty         T_REGISTER
            plp
            inc         a
            beq         :+
            jmp         @inval
:
            lda         TA_REQ + RQ_MODE                    ; (Not in a compressed stream; in a compressed file, yes)
            and         #CHZ_IN | CHZ_OUT
            beq         :++
            jsr         f_pieces
            bne         :+
            jmp         @inval
:
            lda         F_CHUNK                             ; (From its end: the kernel knows it, if it can have a bank)
            cmp         #2
            bne         :+
            FARCALL     K_Z_SIZE
            bcc         @add
:
            ldx         F_CHUNK
            beq         @set
            dex
            beq         @add                                ; (From the offset: RQ_OFFSET, as loaded)
            jsr         f_length                            ; From the end
            bcs         @done
            ldx         #3
:
            lda         TA_PATH + SR_LENGTH,X
            sta         TA_REQ + RQ_OFFSET,X
            dex
            bpl         :-
@add:
            clc
            lda         TA_REQ + RQ_OFFSET
            adc         r0
            sta         r0
            lda         TA_REQ + RQ_OFFSET + 1
            adc         r0 + 1
            sta         r0 + 1
            lda         TA_REQ + RQ_OFFSET + 2
            adc         r1
            sta         r1
            lda         TA_REQ + RQ_OFFSET + 3
            adc         r1 + 1
            sta         r1 + 1
@set:
            lda         r1 + 1                              ; (Before the start: no)
            bmi         @inval
            lda         r0
            sta         TA_REQ + RQ_OFFSET
            lda         r0 + 1
            sta         TA_REQ + RQ_OFFSET + 1
            lda         r1
            sta         TA_REQ + RQ_OFFSET + 2
            lda         r1 + 1
            sta         TA_REQ + RQ_OFFSET + 3
            jsr         f_setoff
            clc
@done:
            rts

@inval:
            FAIL        E_INVAL

; ****************************************************************************
; Waiting for several files at once

; FD_WAIT: wait till something has happened at one of several files' servers, or a time.  IN: r0 = a list: how many
; files (0-FD_MAX), then for each its fd and a count, its server's event count as the caller last had it; .A/.X = the
; most ticks to wait (0: only look; bit 15 set: no limit).  OUT: C = 0 and .A = 1, a count wasn't its server's (the list
; has the new ones), or a server has gone; .A = 0, the time came; or C = 1, .A = E_BADF, E_INVAL (more files, or more
; servers than TW_MAX), E_INTR (a note: taken on the way out).
; The counts are looked at here, then the servers and their counts now go where the scheduler can look at them
; (TW_SRV, TW_CNT: sched.s), the time in the kernel task's table, and the task waits as a read does (K_EVWAIT); once
; it's woken, whatever by, the look here says what for.  So nothing between the caller's count and the wait is missed
FW_TICKS        = TA_REQ                                    ; (2) The ticks to wait (its scratch: no request is made)
FW_ALWAYS       = TA_REQ + 2                                ; Bit 7: no limit
FW_NEW          = TA_REQ + 3                                ; 1: a count wasn't its server's
FW_N            = TA_REQ + 4                                ; The servers in TW_SRV
FW_LEFT         = TA_REQ + 5                                ; The files still to look at
FW_CNT          = TA_REQ + 6                                ; A server's count

K_FD_WAIT:
            sta         FW_TICKS
            stx         FW_TICKS + 1
            stx         FW_ALWAYS
            jsr         fw_look
            bcs         @looked
            bne         @looked                             ; (.A = 1)
            lda         FW_TICKS
            ora         FW_TICKS + 1
            bne         @timed
@looked:                                                    ; (Only a look: .A = 0, C = 0)
            rts

@timed:
            bit         FW_ALWAYS
            bpl         @until
            lda         #$FF                                ; (No limit: the longest time there can be, over and over)
            sta         FW_TICKS
            lda         #$7F
            sta         FW_TICKS + 1
@until:                                                     ; Its time: now and the ticks
            FARCALL     K_TICKS
            clc
            adc         FW_TICKS
            pha
            txa
            adc         FW_TICKS + 1
            tax
            pla
            ldy         T_REGISTER
            php
            sei
            stz         T_REGISTER                          ; ---- The kernel task's
            sta         K_WAKE_LO,Y
            txa
            sta         K_WAKE_HI,Y
            sty         T_REGISTER                          ; ---- Back
            plp
@wait:
            lda         FW_N
            ora         #$80
            FARCALL     K_EVWAIT                            ; (.X, one server's count: not looked at)
            jsr         fw_look
            bcs         @done
            bne         @done                               ; (.A = 1)
            bit         TK_NOTED
            bmi         @intr
            ldy         T_REGISTER                          ; Its time?  (Now - it >= 0)
            php
            sei
            stz         T_REGISTER                          ; ---- The kernel task's
            lda         K0_TICKS
            cmp         K_WAKE_LO,Y
            lda         K0_TICKS + 1
            sbc         K_WAKE_HI,Y
            sty         T_REGISTER                          ; ---- Back
            plp
            asl
            bcs         @wait                               ; (Not yet: woken for something else)
            bit         FW_ALWAYS
            bmi         @until
            lda         #0
            clc
@done:
            rts

@intr:
            FAIL        E_INTR

; A look at list r0's files: each one's count, if it isn't its server's now, made so; and their servers and counts
; into TW_SRV and TW_CNT, FW_N of them.  OUT: C = 0, .A (and Z) = FW_NEW: 1 if a count wasn't its server's, or a server
; has gone; or C = 1, .A = E_BADF, E_INVAL
fw_look:
            stz         FW_NEW
            stz         FW_N
            lda         (r0)
            cmp         #FD_MAX + 1
            bcs         @inval
            sta         FW_LEFT
            ldy         #1
@file:
            lda         FW_LEFT
            bne         :+
            jmp         @end
:
            dec         FW_LEFT
            lda         (r0),Y                              ; Its channel, in .X
            iny
            cmp         #FD_MAX
            bcs         @badf
            tax
            lda         TA_FD,X
            cmp         #CH_MAX
            bcs         @badf
            tax
            phy
            ldy         T_REGISTER
            php
            sei
            stz         T_REGISTER                          ; ---- The kernel task's: its server, in .X ...
            lda         K_CH_ZIN,X                          ; (A compressed stream's may have some unpacked)
            bne         @packed
@srv:
            lda         K_CH_SRV,X
            cmp         #TASKS
            bcs         @gone
            tax
            stx         T_REGISTER                          ; ---- ... and the server's: its count, in .A
            lda         TK_EVENT
            sty         T_REGISTER                          ; ---- Back
            plp
            ply
            cmp         (r0),Y
            beq         :+
            sta         (r0),Y
            pha
            lda         #1
            sta         FW_NEW
            pla
:
            iny
            sta         FW_CNT
            txa                                             ; The server into TW_SRV, if it isn't there
            ldx         #0
@have:
            cpx         FW_N
            beq         @add
            cmp         TW_SRV,X
            beq         @file
            inx
            bra         @have

@badf:
            FAIL        E_BADF

@inval:
            FAIL        E_INVAL

@add:
            cpx         #TW_MAX
            bcs         @inval
            sta         TW_SRV,X
            lda         FW_CNT
            sta         TW_CNT,X
            inc         FW_N
            bra         @file

@packed:                                                    ; (.A: its bank)
            sty         T_REGISTER                          ; ---- Back
            plp
            phx
            FARCALL     K_Z_READY
            tsb         FW_NEW                              ; (Ready, whatever the server's count)
            plx
            ldy         T_REGISTER
            php
            sei
            stz         T_REGISTER                          ; ---- The kernel task's
            bra         @srv

@gone:                                                      ; (Its server has ended: a read of it says so)
            sty         T_REGISTER                          ; ---- Back
            plp
            ply
            iny
            lda         #1
            sta         FW_NEW
            jmp         @file

@end:
            lda         FW_NEW
            clc
            rts

; ****************************************************************************
; Stat

; FSTAT: an fd's stat record.  IN: .A = the fd; r0 = a buffer (SR_SIZE bytes).  OUT: C = 0; or C = 1, .A = E_BADF,
; or the server's error
K_FSTAT:
            ldx         #R_STAT
f_fstat:
            stx         F_CHUNK
            jsr         f_fd
            bcs         @done
            jsr         f_pieces
            bne         @pieces
@send:
            jsr         f_chload
            lda         F_CHUNK
            sta         TA_REQ + RQ_TYPE
            lda         r0
            sta         TA_REQ + RQ_BUF
            lda         r0 + 1
            sta         TA_REQ + RQ_BUF + 1
            lda         #SR_SIZE
            sta         TA_REQ + RQ_COUNT
            stz         TA_REQ + RQ_COUNT + 1
            jmp         f_send
@done:
            rts

@pieces:                                                    ; A compressed file: its length as written so far ...
            lda         F_CHUNK
            cmp         #R_WSTAT
            beq         :+
            jsr         @send
            bcs         @done
            FARCALL     K_Z_STAT
            rts
:
            ldy         #SR_LENGTH                          ;   or a new one, if the record has one (not $FFFFFFFF)
            lda         #$FF
            sta         K_TMP
:
            lda         (r0),Y
            sta         TA_PATH,Y
            and         K_TMP
            sta         K_TMP
            iny
            cpy         #SR_LENGTH + 4
            bcc         :-
            inc         K_TMP
            beq         @send
            jsr         f_chload
            FARCALL     K_Z_LEN
            bcs         @done
            jsr         @send
            bcs         @done
            FARCALL     K_Z_CUT
            rts

; FWSTAT: change an fd's file (its name, its mode) from a stat record.  IN: .A = the fd; r0 = the record.
; OUT: as FSTAT's
K_FWSTAT:
            ldx         #R_WSTAT
            jmp         f_fstat

; STAT: a file's stat record, by name.  IN: r0 = the path; r1 = a buffer (SR_SIZE bytes).  OUT: as OPEN's errors,
; or FSTAT's
K_STAT:
            ldx         #R_STAT
f_stat:
            stx         F_TOTAL                             ; (The request, a moment)
            lda         r1
            pha
            lda         r1 + 1
            pha
            lda         #O_READ
            jsr         K_OPEN
            plx
            stx         r0 + 1                              ; (r0: the buffer, for FSTAT)
            plx
            stx         r0
            bcs         @done
            pha
            ldx         F_TOTAL
            jsr         f_fstat
            plx                                             ; (The fd)
            bcs         @failed
            txa
            jmp         K_CLOSE

@failed:                                                    ; (Its error, whatever CLOSE's)
            pha
            txa
            jsr         K_CLOSE
            pla
            sec
@done:
            rts

; WSTAT: change a file from a stat record, by name.  IN: r0 = the path; r1 = the record.  OUT: as STAT's, or CLOSE's
; error (the zeros of a file made longer)
K_WSTAT:
            ldx         #R_WSTAT
            bra         f_stat

; REMOVE: remove a file (or an empty directory).  IN: r0 = the path.  OUT: C = 0; or C = 1, as OPEN's errors, or
; the server's
K_REMOVE:
            lda         #R_REMOVE
            sta         TA_REQ + RQ_TYPE
            stz         TA_REQ + RQ_MODE
            jsr         f_flags
            jsr         f_name
            bcs         @done
@cand:                                                      ; Each candidate, till one has it
            lda         #0
            jsr         f_cand
            bcs         @done
            jsr         f_send
            bcc         @done
            jsr         f_pass                              ; (Not in that member, or its device gone: the next)
            bcc         @cand
@done:
            rts

; ****************************************************************************
; The pieces

; Send TA_REQ to the server, F_SRV, and wait for its answer: E_AGAIN means wait and ask again (or, non-blocking,
; give E_AGAIN back): till the server's event count changes from what it was as it took the request (RQ_EVENT), or
; a WAKE (a wait mask's); a note ends it (R_FLUSH to the server, E_INTR).  OUT: C = 0; or C = 1, .A = the error
f_send:
            ldx         T_REGISTER                          ; The client: this task, its U, its note group
            stx         TA_REQ + RQ_CLIENT
            lda         U_REGISTER
            sta         TA_REQ + RQ_U
            php
            sei
            stz         T_REGISTER
            lda         K_NGROUP,X
            stx         T_REGISTER
            plp
            sta         TA_REQ + RQ_GROUP
@ask:
            ldy         F_SRV
            cpy         #TASKS
            bcs         @nodev                              ; (Its server has ended)
            cpy         T_REGISTER
            beq         @busy                               ; (A server isn't its own client)
            stz         TK_WOKEN                            ; (A wake from here on: its wait won't wait)
            lda         TA_REQ + RQ_TYPE
            FARCALL     K_SCALL
            bcc         @done
            cmp         #E_AGAIN
            bne         @fail
            lda         TA_REQ + RQ_FLAGS
            and         #RF_NONBLOCK
            bne         @again
            bit         TK_NOTED
            bmi         @intr
            lda         F_SRV
            ldx         TA_REQ + RQ_EVENT
            FARCALL     K_EVWAIT
            bit         TK_NOTED
            bpl         @ask
@intr:
            lda         #R_FLUSH                            ; A note: the server forgets this client
            sta         TA_REQ + RQ_TYPE
            ldy         F_SRV
            FARCALL     K_SCALL
            lda         #E_INTR
            sec
            rts

@again:
            lda         #E_AGAIN
@fail:
            sec
@done:
            rts

@nodev:
            FAIL        E_NODEV

@busy:
            FAIL        E_BUSY

; RQ_FLAGS from the mode in RQ_MODE
f_flags:
            stz         TA_REQ + RQ_FLAGS
            lda         TA_REQ + RQ_MODE
            and         #O_NONBLOCK
            beq         :+
            lda         #RF_NONBLOCK
            sta         TA_REQ + RQ_FLAGS
:
            lda         #O_COMPRESS                         ; (The kernel's work: no server sees it as a mode)
            trb         TA_REQ + RQ_MODE
            beq         :+
            lda         #RF_COMPRESS
            tsb         TA_REQ + RQ_FLAGS
:
            rts

; The name at r0 (in this task's view), made whole and clean (f_path), and found in the namespace (ns.s): its
; candidates come from f_cand.  OUT: F_NMEM = how many, F_EXACT <> 0 if it's a mount point itself; or C = 1, .A =
; E_NOENT, E_NAMETOOLONG
f_name:
            stz         F_GONE
            jsr         f_path
            bcs         @done
            lda         F_ROOT                              ; (Its length)
            KCALL_FAR   K_NS_FIND_K
            bcs         @done
            sta         F_NMEM
            stx         F_EXACT
@done:
            rts

; The name's next candidate: its server (F_SRV), its path in it (TA_PATH, RQ_NAMELEN), its device and spec
; (RQ_DEV, RQ_SPEC).  IN: .A = 0, or 1 for a CREATE's (one only).  OUT: .X = its flags (MCREATE, MCOMPRESS); or C = 1, .A =
; E_NOENT (no more), E_NODEV, E_NAMETOOLONG
f_cand:
            KCALL_FAR   K_NS_NEXT_K
            bcs         :+
            sta         F_SRV
            rts
:
            cmp         #E_NOENT                            ; (No more: E_NODEV if every member that answered had
            bne         :+                                  ;   its device gone)
            ldx         F_GONE
            cpx         #2
            bne         :+
            lda         #E_NODEV
:
            sec
            rts

; A candidate's error .A: C = 0 if it's one to pass over (E_NOENT: the name isn't in it; E_NODEV: its device is
; gone, as a RAM disk stopped), noted in F_GONE; else C = 1 (.A kept)
f_pass:
            cmp         #E_NOENT
            beq         @not
            cmp         #E_NODEV
            beq         @gone
            sec
            rts

@gone:
            lda         #2
            bra         @note

@not:
            lda         #1
@note:
            tsb         F_GONE
            clc
            rts

; The name at r0 into TA_PATH, whole and clean: a # name as it is; an absolute one; a relative one after the current
; directory (the kernel's: ns.s).  Then cleaned (f_clean).  OUT: C = 0, F_ROOT = its length; or C = 1, .A = E_NOENT
; (empty), E_NAMETOOLONG
f_path:
            ldx         #0
            lda         (r0)
            beq         @noent
            cmp         #'/'
            beq         @name
            cmp         #'#'
            beq         @name
            KCALL_FAR   K_NS_CWDPATH_K                      ; Relative: the directory, a /, then it
            cmp         #PATH_MAX
            bcs         @long
            tax
            lda         #'/'
            sta         TA_PATH,X
            inx
@name:
            ldy         #0
:
            cpx         #PATH_MAX + 1
            bcs         @long
            lda         (r0),Y
            sta         TA_PATH,X
            beq         f_clean
            iny
            inx
            bra         :-

@long:
            FAIL        E_NAMETOOLONG

@noent:
            FAIL        E_NOENT

; TA_PATH cleaned in place, from its root (/, or #x and its spec, as Plan 9's #I1: #c2 is the console's window 2): no
; empty elements, no ".", and ".." taking the element before it (never the root).  OUT: C = 0, F_ROOT = its length; or
; C = 1, .A = E_NOENT (a # with no device letter, or a spec longer than 8)
f_clean:
            ldx         #1                                  ; (.X: where the next byte goes; .Y: the next one read)
            lda         TA_PATH
            cmp         #'#'
            bne         @root
            lda         TA_PATH + 1                         ; #x, its spec, then nothing or a /
            beq         @noent
            inx
:
            lda         TA_PATH,X
            beq         @root
            cmp         #'/'
            beq         @root
            inx
            cpx         #2 + 8 + 1
            bcc         :-
            bra         @noent

@root:
            stx         F_ROOT
            txa
            tay
@element:                                                   ; The start of an element, past its /s
            lda         TA_PATH,Y
            beq         @end
            cmp         #'/'
            bne         @name
            iny
            bra         @element

@name:
            cmp         #'.'                                ; "." or ".."?
            bne         @copy
            lda         TA_PATH + 1,Y
            beq         @dot
            cmp         #'/'
            beq         @dot
            cmp         #'.'
            bne         @copy
            lda         TA_PATH + 2,Y
            beq         @dotdot
            cmp         #'/'
            bne         @copy
@dotdot:                                                    ; "..": back over the element before it (to its /, which
            iny                                             ;   the next element's own takes the place of), but not
            iny                                             ;   past the root
:
            cpx         F_ROOT
            beq         @element
            dex
            lda         TA_PATH,X
            cmp         #'/'
            bne         :-
            bra         @element

@dot:
            iny
            bra         @element

@noent:
            FAIL        E_NOENT

@copy:                                                      ; An element: a / before it (but right after the root's /)
            lda         TA_PATH - 1,X
            cmp         #'/'
            beq         :+
            lda         #'/'
            sta         TA_PATH,X
            inx
:
            lda         TA_PATH,Y
            beq         @end
            cmp         #'/'
            beq         @element
            sta         TA_PATH,X
            inx
            iny
            bra         :-

@end:
            stz         TA_PATH,X
            stx         F_ROOT
            clc
            rts

; F_FD = the lowest free fd.  OUT: C = 0; or C = 1, .A = E_MFILE
f_newfd:
            ldx         #0
:
            lda         TA_FD,X
            cmp         #CH_MAX
            bcs         :+
            inx
            cpx         #FD_MAX
            bne         :-
            FAIL        E_MFILE
:
            stx         F_FD
            clc
            rts

; Fd .A open?  OUT: F_FD = it, F_CH = its channel; or C = 1, .A = E_BADF.  Modifies .X
f_fd:
            cmp         #FD_MAX
            bcs         @badf
            sta         F_FD
            tax
            lda         TA_FD,X
            cmp         #CH_MAX
            bcs         @badf
            sta         F_CH
            clc
            rts

@badf:
            FAIL        E_BADF

; Fd F_FD names channel F_CH too: one fd more
f_share:
            ldx         F_FD
            lda         F_CH
            sta         TA_FD,X
            tax
            ldy         T_REGISTER
            php
            sei
            stz         T_REGISTER
            inc         K_CH_REFS,X
            sty         T_REGISTER
            plp
            rts

; Channel F_CH into the request: its server (F_SRV), device, fid, mode (and RQ_FLAGS), offset
f_chload:
            ldx         F_CH
            ldy         T_REGISTER
            php
            sei
            stz         T_REGISTER                          ; ---- The kernel task's channels
            lda         K_CH_SRV,X
            sty         T_REGISTER
            sta         F_SRV
            stz         T_REGISTER
            lda         K_CH_DEV,X
            sty         T_REGISTER
            sta         TA_REQ + RQ_DEV
            stz         T_REGISTER
            lda         K_CH_FID,X
            sty         T_REGISTER
            sta         TA_REQ + RQ_FID
            stz         T_REGISTER
            lda         K_CH_MODE,X
            sty         T_REGISTER
            sta         TA_REQ + RQ_MODE
            plp
            php
            sei
            stz         T_REGISTER
            lda         K_CH_OFF0,X
            sty         T_REGISTER
            sta         TA_REQ + RQ_OFFSET
            stz         T_REGISTER
            lda         K_CH_OFF1,X
            sty         T_REGISTER
            sta         TA_REQ + RQ_OFFSET + 1
            stz         T_REGISTER
            lda         K_CH_OFF2,X
            sty         T_REGISTER
            sta         TA_REQ + RQ_OFFSET + 2
            stz         T_REGISTER
            lda         K_CH_OFF3,X
            sty         T_REGISTER
            sta         TA_REQ + RQ_OFFSET + 3
            plp
            jmp         f_flags

; Is channel F_CH a compressed file's (QT_COMPRESS)?  OUT: Z = 0: it is.  Modifies .A, .X, .Y
f_pieces:
            ldx         F_CH
            ldy         T_REGISTER
            php
            sei
            K0_GET      {K_CH_QTYPE,X}
            plp
            and         #QT_COMPRESS
            rts

; The request's offset into channel F_CH
f_setoff:
            ldx         F_CH
            ldy         T_REGISTER
            php
            sei
            lda         TA_REQ + RQ_OFFSET
            stz         T_REGISTER
            sta         K_CH_OFF0,X
            sty         T_REGISTER
            lda         TA_REQ + RQ_OFFSET + 1
            stz         T_REGISTER
            sta         K_CH_OFF1,X
            sty         T_REGISTER
            lda         TA_REQ + RQ_OFFSET + 2
            stz         T_REGISTER
            sta         K_CH_OFF2,X
            sty         T_REGISTER
            lda         TA_REQ + RQ_OFFSET + 3
            stz         T_REGISTER
            sta         K_CH_OFF3,X
            sty         T_REGISTER
            plp
            rts

; A new channel F_CH, from the server's answer: its server, device, fid, mode, qid type; offset 0
f_chset:
            ldx         F_CH
            ldy         T_REGISTER
            php
            sei
            lda         F_SRV
            stz         T_REGISTER                          ; ---- The kernel task's channels
            sta         K_CH_SRV,X
            sty         T_REGISTER
            lda         TA_REQ + RQ_DEV
            stz         T_REGISTER
            sta         K_CH_DEV,X
            sty         T_REGISTER
            lda         TA_REQ + RQ_FID
            stz         T_REGISTER
            sta         K_CH_FID,X
            sty         T_REGISTER
            lda         TA_REQ + RQ_MODE
            stz         T_REGISTER
            sta         K_CH_MODE,X
            sty         T_REGISTER
            lda         TA_REQ + RQ_PERM                    ; (Out: its qid type)
            stz         T_REGISTER
            sta         K_CH_QTYPE,X
            sty         T_REGISTER
            plp
            ldx         #3
:
            stz         TA_REQ + RQ_OFFSET,X
            dex
            bpl         :-
            jmp         f_setoff

; ****************************************************************************
; Names: the current directory, and the namespace (its tables: ns.s, page 6)

; CHDIR: change the current directory.  IN: r0 = its path.  OUT: C = 0; or C = 1, .A = E_NOTDIR, or as OPEN's
K_CHDIR:
            jsr         f_name
            bcs         @done
            jsr         f_probe
            bcs         @done
            and         #QT_DIR
            beq         @notdir
            KCALL_FAR   K_NS_CWD_K                          ; (Its name, whole and clean: the kernel's copy)
@done:
            rts

@notdir:
            FAIL        E_NOTDIR

; GETCWD: the current directory.  IN: r0 = a buffer (PATH_MAX + 1 bytes).  OUT: .A = its length
K_GETCWD:
            KCALL_FAR   K_NS_GETCWD_K
            rts

; BIND's, MOUNT's and UNMOUNT's failures with one, two or three bytes on the stack: dropped, .A and C kept
f_fail3:
            ply
f_fail2:
            ply
f_fail1:
            ply
            sec
            rts

; BIND: new at old.  IN: r0 = new; r1 = old; .A = the flags: MREPL (in place of what's at old), MBEFORE or MAFTER
; (a union: new first, or last), and MCREATE (a CREATE in the union comes to new), MCOMPRESS (what's opened by a name
; there is O_COMPRESS's: f_open).  New is what it is now: a mount point itself is all of its union's members, anything
; else the first of its candidates that's there, and compressed if that's what its name was.  OUT: C = 0;
; or C = 1, .A = E_NOENT (new isn't there), E_INVAL (old isn't absolute), E_NSFULL (the namespace tables are full)
K_BIND:
            pha                                             ; (The flags, and old)
            jsr         f_anchor
            pla
            pha
            lda         r1
            pha
            lda         r1 + 1
            pha
            jsr         f_name                              ; New
            bcs         f_fail3
            ldx         #1                                  ; (.X: the union, or the candidate)
            lda         F_EXACT
            bne         :+
            jsr         f_probe
            bcs         f_fail3
            ldx         #0
:
            pla                                             ; Old
            sta         r0 + 1
            pla
            sta         r0
            phx
            jsr         f_path
            bcs         f_fail2
            plx
            pla
            cpx         #0
            bne         :+
            ora         F_NMEM                              ; (f_probe's)
:
            KCALL_FAR   K_NS_BIND_K
            rts

; MOUNT: a device's server at old.  IN: .X = the device letter; r0 = its spec (8 characters at most), or 0; r1 =
; old; .A = the flags (as BIND's).  OUT: as BIND's, and E_NODEV
K_MOUNT:
            pha
            phx
            jsr         f_anchor
            ldy         #0                                  ; The spec, into TA_SCRATCH, zero-padded
            lda         r0
            ora         r0 + 1
            beq         @pad
:
            lda         (r0),Y
            beq         @pad
            sta         TA_SCRATCH,Y
            iny
            cpy         #8
            bcc         :-
            lda         (r0),Y
            beq         @old
            lda         #E_NAMETOOLONG
            bra         @fail

@pad:
            lda         #0
:
            cpy         #8
            bcs         @old
            sta         TA_SCRATCH,Y
            iny
            bra         :-

@old:
            lda         r1                                  ; Old
            sta         r0
            lda         r1 + 1
            sta         r0 + 1
            jsr         f_path
            bcs         @fail
            plx
            pla
            KCALL_FAR   K_NS_MOUNT_K
            rts

@fail:
            jmp         f_fail2

; UNMOUNT: what's at old gone: all of it (r0 = 0), or new's member there (r0 = new).  IN: r0 = new, or 0; r1 = old,
; or 0: everything, an empty namespace of the caller's own (Plan 9's newns starts from one).  OUT: C = 0; or C = 1, .A = E_NOENT (not
; there), E_INVAL, E_NSFULL
K_UNMOUNT:
            lda         r1
            ora         r1 + 1
            bne         :+
            KCALL_FAR   K_NS_CLEAR_K
            rts
:
            lda         r1                                  ; (Old)
            pha
            lda         r1 + 1
            pha
            ldx         #0                                  ; (.X: all, or the candidate)
            lda         r0
            ora         r0 + 1
            beq         :+
            jsr         f_name
            bcs         @fail2
            jsr         f_probe
            bcs         @fail2
            ldx         #1
:
            pla                                             ; Old
            sta         r0 + 1
            pla
            sta         r0
            phx
            jsr         f_path
            bcs         @fail1
            plx
            KCALL_FAR   K_NS_UNMOUNT_K
            rts

@fail2:
            jmp         f_fail2

@fail1:
            jmp         f_fail1

; Before a union's first bind at old (MBEFORE, MAFTER): what's there now, if it's there and isn't a mount point
; itself, its first member, as in Plan 9 (a union has what was at old).  IN: .A = the flags; r1 = old.  Keeps r0,
; r1 (any error: nothing done)
f_anchor:
            and         #MORDER
            beq         @done
            lda         r0
            pha
            lda         r0 + 1
            pha
            lda         r1
            sta         r0
            lda         r1 + 1
            sta         r0 + 1
            jsr         f_name
            bcs         @back
            lda         F_EXACT
            bne         @back
            jsr         f_probe                             ; (There?)
            bcs         @back
            jsr         f_path                              ; Old again, for the bind
            bcs         @back
            lda         #MREPL
            ldx         #0
            KCALL_FAR   K_NS_BIND_K
@back:
            pla
            sta         r0 + 1
            pla
            sta         r0
@done:
            rts

; The name f_name found: its first candidate that opens (for reading), and the open undone; the candidate stays
; the kernel's (K_CAND: BIND's new), F_NMEM = its flags' MCOMPRESS.  OUT: C = 0, .A = its qid type; or C = 1,
; .A = the error (E_NOENT: none)
f_probe:
            lda         #R_OPEN
            sta         TA_REQ + RQ_TYPE
            lda         #O_READ
            sta         TA_REQ + RQ_MODE
            stz         TA_REQ + RQ_PERM
            jsr         f_flags
@cand:
            lda         #0
            jsr         f_cand
            bcs         @done
            txa
            and         #MCOMPRESS
            sta         F_NMEM
            jsr         f_zero
            jsr         f_send
            bcc         @found
            jsr         f_pass                              ; (Not in that member, or its device gone: the next)
            bcc         @cand
@done:
            rts

@found:
            lda         TA_REQ + RQ_PERM                    ; (Its qid type)
            pha
            lda         #R_CLUNK
            sta         TA_REQ + RQ_TYPE
            jsr         f_send
            pla
            clc
            rts

; ****************************************************************************
; The servers' calls

; SRV_REGISTER: serve a device letter (its requests come to this task's serve entry).  IN: .A = the letter.
; OUT: C = 0; or C = 1, .A = E_INVAL (not a letter: a space, #, or past ~), E_EXIST (another task's), E_NOMEM
K_SRV_REGISTER:
            KCALL_FAR   K_SRV_REGISTER_K
            rts

; SRV_TAKE: the request this task is serving (its client's TA_REQ) into its TA_INBOX, and for one with a name
; (R_OPEN, R_CREATE, R_REMOVE) the name into its TA_PATH; and this task's event count, as it is before the server
; looks at anything (RQ_EVENT: a client answered E_AGAIN waits for it to change).  At the start of the serve entry.
; OUT: .A = the request (R_*), .Y = the client
K_SRV_TAKE:
            lda         TK_INCALLER                         ; (The client: the task whose call this is)
            sta         K_TASK
            lda         #<TA_INBOX
            sta         K_PTR
            lda         #>TA_INBOX
            sta         K_PTR + 1
            lda         #<TA_REQ
            sta         K_PTR2
            lda         #>TA_REQ
            sta         K_PTR2 + 1
            lda         #RQ_SIZE
            sta         K_CNT
            stz         K_CNT + 1
            lda         K_TASK
            sec
            FARCALL     K_KCOPY
            lda         TK_INCALLER
            sta         TA_INBOX + RQ_CLIENT
            lda         TA_INBOX + RQ_TYPE                  ; A name with it?
            cmp         #R_OPEN
            beq         @name
            cmp         #R_CREATE
            beq         @name
            cmp         #R_REMOVE
            bne         @done
@name:
            lda         #<TA_PATH
            sta         K_PTR
            sta         K_PTR2
            lda         #>TA_PATH
            sta         K_PTR + 1
            sta         K_PTR2 + 1
            ldx         TA_INBOX + RQ_NAMELEN
            cpx         #PATH_MAX + 1
            bcc         :+
            ldx         #PATH_MAX
:
            inx
            stx         K_CNT
            stz         K_CNT + 1
            lda         TA_INBOX + RQ_CLIENT
            sec
            FARCALL     K_KCOPY
            stz         TA_PATH + PATH_MAX
@done:
            lda         TK_EVENT
            sta         TA_INBOX + RQ_EVENT
            lda         TA_INBOX + RQ_TYPE
            ldy         TA_INBOX + RQ_CLIENT
            clc
            rts

; SRV_REPLY: what the request returns (RQ_FID, RQ_DONE, RQ_PERM in TA_INBOX; RQ_COUNT too, RF_PACKED's), and RQ_EVENT,
; back in the client's TA_REQ.  At the end of the serve entry.  Keeps .A and C
K_SRV_REPLY:
            php
            pha
            ldx         TA_INBOX + RQ_CLIENT
            ldy         T_REGISTER
            sei
            lda         TA_INBOX + RQ_FID
            QL_PUT      TA_REQ + RQ_FID
            lda         TA_INBOX + RQ_DONE
            QL_PUT      TA_REQ + RQ_DONE
            lda         TA_INBOX + RQ_DONE + 1
            QL_PUT      TA_REQ + RQ_DONE + 1
            lda         TA_INBOX + RQ_PERM
            QL_PUT      TA_REQ + RQ_PERM
            lda         TA_INBOX + RQ_EVENT
            QL_PUT      TA_REQ + RQ_EVENT
            lda         TA_INBOX + RQ_FLAGS
            and         #RF_PACKED
            beq         :+
            lda         TA_INBOX + RQ_COUNT
            QL_PUT      TA_REQ + RQ_COUNT
            lda         TA_INBOX + RQ_COUNT + 1
            QL_PUT      TA_REQ + RQ_COUNT + 1
:
            pla
            plp
            rts

; CLIENT_READ: bytes from the client of the request being served.  IN: r0 = here; r1 = there (in the client's
; view); r2 = the count.  OUT: C = 0
K_CLIENT_READ:
            sec
            bra         f_client

; CLIENT_WRITE: bytes to the client.  IN: r0 = here (the data); r1 = there; r2 = the count.  OUT: C = 0
K_CLIENT_WRITE:
            clc
f_client:
            php
            lda         r0
            sta         K_PTR
            lda         r0 + 1
            sta         K_PTR + 1
            lda         r1
            sta         K_PTR2
            lda         r1 + 1
            sta         K_PTR2 + 1
            lda         r2
            sta         K_CNT
            lda         r2 + 1
            sta         K_CNT + 1
            lda         TA_INBOX + RQ_CLIENT
            plp
            FARCALL     K_KCOPY
            clc
            rts

; ****************************************************************************
; In the kernel task (KCALLs; .Y = the caller)

; A free channel, its fd count 1.  OUT: .A = it; or C = 1, .A = E_NFILE
K_CH_NEW_K:
            ldx         #CH_MAX - 1
:
            lda         K_CH_REFS,X
            beq         :+
            dex
            bpl         :-
            FAIL        E_NFILE
:
            lda         #1
            sta         K_CH_REFS,X
            lda         #$FF
            sta         K_CH_SRV,X
            sta         K_CH_UFROM,X                        ; (Not a union directory)
            sta         K_CH_ZOWN,X
            txa                                             ; Its name: the caller's being resolved (K_RES: the
            jsr         f_chname                            ;   name OPEN or CREATE was given, whole and clean)
            stz         K_PTR2                              ; (<K_RES = 0)
            tya
            lsr
            ror         K_PTR2
            clc
            adc         #>K_RES
            sta         K_PTR2 + 1
            ldy         #0                                  ; (To its 0: SPAWN makes a channel, and every cycle
:                                                           ;   counts there)
            lda         (K_PTR2),Y
            sta         (K_PTR),Y
            beq         :+
            iny
            cpy         #PATH_MAX + 1
            bcc         :-
:
            txa
            clc
            rts

; K_PTR = channel .A's name (K_CH_NAME + 128 * it), in the kernel task.  Keeps .X, .Y
f_chname:
            stz         K_PTR                               ; (<K_CH_NAME = 0)
            lsr
            ror         K_PTR
            clc
            adc         #>K_CH_NAME
            sta         K_PTR + 1
            rts

.assert     <K_RES = 0, error, "K_CH_NEW_K: K_RES is page-aligned"

; Device letter .A's server.  OUT: .A = its task; or C = 1, .A = E_NODEV
K_DEV_FIND_K:
            ldx         #DEV_MAX - 1
:
            cmp         K_DEV_LETTER,X
            beq         :+
            dex
            bpl         :-
            FAIL        E_NODEV
:
            lda         K_DEV_TASK,X
            clc
            rts

; Letter .A for task .Y (SRV_REGISTER)
K_SRV_REGISTER_K:
            sty         K0_TMP                              ; (The caller)
            cmp         #'!'                                ; (Printable, not #)
            bcc         @inval
            cmp         #'~' + 1
            bcs         @inval
            cmp         #'#'
            beq         @inval
            ldx         #DEV_MAX - 1                        ; Already someone's?
:
            cmp         K_DEV_LETTER,X
            beq         @taken
            dex
            bpl         :-
            ldx         #DEV_MAX - 1                        ; A free entry
:
            ldy         K_DEV_LETTER,X
            beq         @free
            dex
            bpl         :-
            FAIL        E_NOMEM

@taken:
            lda         K0_TMP
            cmp         K_DEV_TASK,X
            bne         @exist
            clc                                             ; (Its own already)
            rts

@free:
            sta         K_DEV_LETTER,X
            lda         K0_TMP
            sta         K_DEV_TASK,X
            clc
            rts

@inval:
            FAIL        E_INVAL

@exist:
            FAIL        E_EXIST

; Task .Y has ended: its device letters free, the channels it served dead (FARCALL from K_EXIT_K).  Keeps .Y
K_FILE_EXIT:
            ldx         #DEV_MAX - 1
@dev:
            tya
            cmp         K_DEV_TASK,X
            bne         :+
            lda         K_DEV_LETTER,X
            beq         :+
            stz         K_DEV_LETTER,X
:
            dex
            bpl         @dev
            ldx         #CH_MAX - 1
@ch:
            lda         K_CH_REFS,X
            beq         :+
            tya
            cmp         K_CH_SRV,X
            bne         :+
            lda         #$FF
            sta         K_CH_SRV,X
:
            dex
            bpl         @ch
            rts

; A child's fds: the parent's that SPAWN's map names (the parent's TA_SCRATCH + SP_MAP: its fd for each of the
; child's, $FF for none), the channels' fds counted (FARCALL from K_SPAWN_K: .X = the child, K0_TMP3 = the parent)
K_FD_INHERIT:
            stx         K0_TMP
            ldy         #FD_MAX - 1
@fd:
            ldx         K0_TMP3                             ; The parent's fd for it, and that fd's channel ...
            php
            sei
            stx         T_REGISTER
            lda         TA_SCRATCH + SP_MAP,Y
            cmp         #FD_MAX
            bcc         :+
            lda         #$FF                                ; (None: no channel)
            bra         :++
:
            tax
            lda         TA_FD,X
:
            stz         T_REGISTER
            plp
            cmp         #CH_MAX
            bcs         @next
            tax
            inc         K_CH_REFS,X
            ldx         K0_TMP                              ; ... the child's
            php
            sei
            stx         T_REGISTER
            sta         TA_FD,Y
            stz         T_REGISTER
            plp
@next:
            dey
            bpl         @fd
            ldx         K0_TMP
            rts

.segment "KRODATA_P4"
f_s_pipe:   .byte       "#|/pipe", 0
