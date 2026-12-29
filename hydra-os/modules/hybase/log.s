; ****************************************************************************
; log.s - HyBase's first bank, its last part: NAME/log, what's changed (docs/design/plans/HYBASE.md, section 8).
;
; Each save adds a line for each record it changed: put TABLE KEY, or drop TABLE KEY (drop TABLE: all of it).  The lines are kept in a
; RAM bank, taken as a database's log is first opened and given back as its last closes, the last 8K of them.  Two counts of the bytes
; there have been, both going round at 65,536: those saved (lg_c), and with those of the change that's going on (lg_w), which are there
; if it's saved, and not if it's undone.  An open log has its own (f_pos).  One that's fallen behind by more than the bank, as it's
; written over, is told so, by the line lost (f_has, from 1: which byte of it is next), and goes on from what's saved then.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "hybase.inc"

RING        = $8000                                         ; The lines, in their bank
RING_SIZE   = $2000

.bss
lg_bank:    .res        DBS                                 ; Each database's bank (0: its log isn't open)
lg_c:       .res        DBS * 2
lg_w:       .res        DBS * 2
lg_over:    .res        DBS                                 ; <> 0: the change going on has more than the bank holds
lg_n:       .res        2                                   ; (log_ready: what there is to read)

.rodata
s_lost:     .byte       "lost", LF
LOST_N      = * - s_lost
s_put:      .byte       "put ", 0
s_dropped:  .byte       "drop ", 0

.code
; The fid, database db's log, has been opened: from what's saved now on.  OUT: C = 0; or C = 1, .A = E_NOMEM
log_open:
            ldx         db
            lda         lg_bank,X
            bne         @there
            lda         #1
            jsr         BANKS_ALLOC
            bcs         @nomem
            ldx         db
            sta         lg_bank,X
            lda         t_chg,X                             ; (What a transaction's changed already isn't in it)
            sta         lg_over,X
            txa
            asl
            tax
            stz         lg_c,X
            stz         lg_c + 1,X
            stz         lg_w,X
            stz         lg_w + 1,X
@there:
            jsr         log_place
            clc
            rts

@nomem:
            lda         #E_NOMEM
            sec
            rts

; The fid's place in database db's log: the end of what's saved.  Modifies .A, .X, .Y
log_place:
            jsr         f_pos_at
            lda         db
            asl
            tax
            lda         lg_c,X
            sta         f_pos,Y
            lda         lg_c + 1,X
            sta         f_pos + 1,Y
            rts

; The fid, which was a file of database db, is closed: the log's bank given back, if nobody has that open now.  Modifies all but db
log_close:
            ldx         db
            lda         lg_bank,X
            beq         @done
            ldx         #FIDS - 1
:
            jsr         is_log
            beq         @done
            dex
            bpl         :-
            ldy         db
            lda         lg_bank,Y
            ldx         #0
            pha
            txa
            sta         lg_bank,Y
            pla
            ldx         #1
            jmp         BANKS_FREE

@done:
            rts

; Is fid .X an open log of database db's?  OUT: Z = 1 yes.  Modifies .A
is_log:
            lda         f_refs,X
            beq         @no
            lda         f_log,X
            beq         @no
            lda         f_db,X
            cmp         db
            rts

@no:
            lda         #1
            rts

; Rec's record has been put in its table, or (log_drop) dropped.  Modifies all but db
log_put:
            lda         #<s_put
            ldx         #>s_put
            bra         log_rec

log_drop:
            lda         #<s_dropped
            ldx         #>s_dropped
log_rec:
            ldy         db
            pha
            lda         lg_bank,Y
            bne         :+
            pla
            rts
:
            pla
            jsr         log_puts
            lda         #<tb_name
            ldx         #>tb_name
            jsr         log_puts
            lda         #' '
            jsr         log_byte
            jsr         key_name
            ldx         elen
            stz         ename,X
            lda         #<ename
            ldx         #>ename
; The string at .A/.X, and the line's end
log_end:
            jsr         log_puts
            lda         #LF
            jsr         log_byte
; Whoever's behind by more than there is, now, has lost some
            jsr         log_ends
            ldx         #FIDS - 1
@fid:
            jsr         is_log
            bne         @next
            txa
            asl
            asl
            tay
            jsr         log_far
            bcc         @next
            lda         f_has,X                             ; (It's being told already)
            bne         @next
            inc         f_has,X
@next:
            dex
            bpl         @fid
            rts

; The table in tb_* has been dropped
log_table:
            ldy         db
            lda         lg_bank,Y
            beq         :+
            lda         #<s_dropped
            ldx         #>s_dropped
            jsr         log_puts
            lda         #<tb_name
            ldx         #>tb_name
            bra         log_end
:
            rts

; r0 = database db's lg_w.  Modifies .A, .Y
log_ends:
            lda         db
            asl
            tay
            lda         lg_w,Y
            sta         r0
            lda         lg_w + 1,Y
            sta         r0 + 1
            rts

log_puts:
            sta         s
            stx         s + 1
            ldy         #0
:
            lda         (s),Y
            beq         :+
            jsr         log_byte
            iny
            bra         :-
:
            rts

; Byte .A at the end of database db's log.  Keeps .X, .Y
log_byte:
            phx
            phy
            pha
            ldx         db
            lda         lg_over,X
            bne         @no
            jsr         log_ends
            tya
            tax
            sec                                             ; Has the change filled it?
            lda         r0
            sbc         lg_c,X
            lda         r0 + 1
            sbc         lg_c + 1,X
            cmp         #>RING_SIZE
            bcs         @over
            inc         lg_w,X
            bne         :+
            inc         lg_w + 1,X
:
            lda         r0 + 1
            and         #>(RING_SIZE - 1)
            ora         #>RING
            sta         r0 + 1
            ldy         db
            lda         lg_bank,Y
            sta         $00
            pla
            sta         (r0)
            ply
            plx
            rts

@over:
            ldx         db
            inc         lg_over,X
@no:
            pla
            ply
            plx
            rts

; Database db's change is saved: its lines are the log's.  Modifies .A, .X, .Y
log_saved:
            ldx         db
            lda         lg_bank,X
            beq         @done
            lda         lg_over,X
            bne         @over
            txa
            asl
            tax
            lda         lg_w,X
            cmp         lg_c,X
            bne         :+
            lda         lg_w + 1,X
            cmp         lg_c + 1,X
            beq         @done
:
            lda         lg_w,X
            sta         lg_c,X
            lda         lg_w + 1,X
            sta         lg_c + 1,X
            inc         TASK_EVENT
@done:
            rts

@over: ; (Too many for it: they've all lost some)
            ldx         #FIDS - 1
@fid:
            jsr         is_log
            bne         :+
            lda         f_has,X
            bne         :+
            inc         f_has,X
:
            dex
            bpl         @fid
            inc         TASK_EVENT
; It's undone: they aren't
log_undone:
            ldx         db
            stz         lg_over,X
            txa
            asl
            tax
            lda         lg_c,X
            sta         lg_w,X
            lda         lg_c + 1,X
            sta         lg_w + 1,X
            rts

; Whoever reads a line reads on past its end, and seeks back to it: the fid's place back to where its read is from, if that's before
; its last one's end.  What was there may be written over by now: lost, then.  Modifies .A, .X, .Y, r0, t1, t2
log_back:
            ldx         fid
            lda         f_has,X
            bne         @done
            jsr         f_pos_at
            sec
            lda         f_end,Y
            sbc         TASK_INBOX + RQ_OFFSET
            sta         t1
            lda         f_end + 1,Y
            sbc         TASK_INBOX + RQ_OFFSET + 1
            sta         t2
            lda         f_end + 2,Y
            sbc         TASK_INBOX + RQ_OFFSET + 2
            bne         @done
            lda         f_end + 3,Y
            sbc         TASK_INBOX + RQ_OFFSET + 3
            bne         @done
            sec
            lda         f_pos,Y
            sbc         t1
            sta         f_pos,Y
            lda         f_pos + 1,Y
            sbc         t2
            sta         f_pos + 1,Y
            jsr         log_ends
            jsr         f_pos_at
            jsr         log_far
            bcc         @done
            inc         f_has,X
@done:
            rts

; Is the place of fid .X (.Y = 4 * it) further behind r0 than the bank holds?  OUT: C = 1 yes.  Modifies .A, t1
log_far:
            sec
            lda         r0
            sbc         f_pos,Y
            sta         t1
            lda         r0 + 1
            sbc         f_pos + 1,Y
            cmp         #>RING_SIZE
            bne         :+
            lda         t1                                  ; (Just as far isn't)
            cmp         #1
:
            rts

; Lg_n = the bytes the fid can read of database db's log.  OUT: Z = 1: none.  Modifies .A, .X, .Y
log_ready:
            ldx         fid
            lda         f_has,X
            beq         :+
            sta         t1
            lda         #LOST_N + 1
            sec
            sbc         t1
            sta         lg_n
            stz         lg_n + 1
            rts                                             ; (<> 0)
:
            jsr         f_pos_at
            lda         db
            asl
            tax
            sec
            lda         lg_c,X
            sbc         f_pos,Y
            sta         lg_n
            lda         lg_c + 1,X
            sbc         f_pos + 1,Y
            sta         lg_n + 1
            ora         lg_n
            rts

; R_READ of a log: what there is, PAGE_SIZE at most.  OUT: C = 0; or C = 1, .A = E_AGAIN: nothing yet (a save adds 1 to the event count)
log_read:
            jsr         log_back
            jsr         log_ready
            bne         :+
            lda         #E_AGAIN
            sec
            rts
:
            lda         lg_n + 1                            ; r2 = as much of it as is asked for
            cmp         #>PAGE_SIZE
            bcc         :+
            LDR         lg_n, PAGE_SIZE
:
            MOVR        r2, lg_n
            lda         TASK_INBOX + RQ_COUNT
            cmp         r2
            lda         TASK_INBOX + RQ_COUNT + 1
            sbc         r2 + 1
            bcs         :+
            MOVR        r2, TASK_INBOX + RQ_COUNT
:
            MOVR        TASK_INBOX + RQ_DONE, r2
            lda         r2 + 1
            ora         r2
            bne         :+
            jmp         @ok                                 ; (Nothing asked for)
:
            MOVR        r1, TASK_INBOX + RQ_BUF
            ldx         fid
            lda         f_has,X
            beq         :+
            jmp         @lost
:
            lda         #NONE                               ; By way of win: it may go over the bank's end
            sta         w_fid
            jsr         f_pos_at
            ldx         db
            lda         lg_bank,X
            sta         $00
            lda         f_pos,Y
            sta         s
            lda         f_pos + 1,Y
            and         #>(RING_SIZE - 1)
            ora         #>RING
            sta         s + 1
            LDR         d, win
            MOVR        left, r2
@byte:
            lda         (s)
            sta         (d)
            inc         d
            bne         :+
            inc         d + 1
:
            inc         s
            bne         :+
            inc         s + 1
            lda         s + 1
            cmp         #>(RING + RING_SIZE)
            bne         :+
            lda         #>RING
            sta         s + 1
:
            lda         left
            bne         :+
            dec         left + 1
:
            dec         left
            lda         left
            ora         left + 1
            bne         @byte
            clc
            lda         f_pos,Y
            adc         r2
            sta         f_pos,Y
            lda         f_pos + 1,Y
            adc         r2 + 1
            sta         f_pos + 1,Y
            LDR         r0, win
@send:
            jsr         CLIENT_WRITE
@ok:
            jsr         f_pos_at                            ; Where its next read will likely be
            clc
            lda         TASK_INBOX + RQ_OFFSET
            adc         TASK_INBOX + RQ_DONE
            sta         f_end,Y
            lda         TASK_INBOX + RQ_OFFSET + 1
            adc         TASK_INBOX + RQ_DONE + 1
            sta         f_end + 1,Y
            lda         TASK_INBOX + RQ_OFFSET + 2
            adc         #0
            sta         f_end + 2,Y
            lda         TASK_INBOX + RQ_OFFSET + 3
            adc         #0
            sta         f_end + 3,Y
            clc
            rts

@lost:
            clc                                             ; (r2 is 5 at most)
            adc         #<(s_lost - 1)
            sta         r0
            lda         #>(s_lost - 1)
            adc         #0
            sta         r0 + 1
            clc
            lda         f_has,X
            adc         r2
            cmp         #LOST_N + 1
            bcc         :+
            lda         #0
:
            sta         f_has,X
            bne         @send
            jsr         log_place                           ; (All of it: on from here)
            bra         @send

; The length st gives for a log: the end of what's ready, as an ask's is
log_len:
            jsr         log_ready
            jsr         f_pos_at
            clc
            lda         f_end,Y
            adc         lg_n
            sta         st + SR_LENGTH
            lda         f_end + 1,Y
            adc         lg_n + 1
            sta         st + SR_LENGTH + 1
            lda         f_end + 2,Y
            adc         #0
            sta         st + SR_LENGTH + 2
            lda         f_end + 3,Y
            adc         #0
            sta         st + SR_LENGTH + 3
            rts
