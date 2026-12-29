; ****************************************************************************
; events.inc - the ON events (docs/design/plans/EVENTS.md): ON TIMER, KEY, NOTE, INPUT and SIGNAL ... GOSUB, their ON,
; OFF and STOP, SIGNAL and EVENT$; the looks for them, their handlers' start and end, and SLEEP while there are any.
; The compiler's part is in the third bank, the rest in the first, the interpreter's.
;   An event is a place in a table (ev_kind and on): its kind, its number (a key's code, a note, a file's number),
; whether it's ON, how many times it has happened and not been handled, and its handler.  The signals sent and not
; handled yet are in a queue (sq_ev, sq_val: each its data).
;   The interpreter tests look after each jump it takes ($80: Ctrl-C has come, or there are events: ev_here).  With an
; event on, that asks for the tick count; at each new tick (or at once, ev_soon) it looks at the clock, and every
; EV_LOOK ticks at the keys and the files (ev_poll: FD_WAIT says if there's anything new, so nothing is read when there
; isn't).  A handler starts there (ev_enter): its mark on the value stack (VT_EVT: the way back, and the frame of the
; procedure that was running), and the frame the main program's while it runs.  Its RETURN finds the mark (ev_return).
;   No handler starts while another runs, in ON ERROR's handler, or in the middle of a PRINT # or a PRINT USING (a
; FUNCTION in it): the output, or the picture, would be the wrong one's.

EV_MAX          = 24            ; Events asked for at once
SQ_MAX          = 16            ; Signals not handled yet, at most
KQ_MAX          = 63            ; Keys read and not taken yet, at most (the console keeps as many)
KB_MAX          = 8             ; (Keys read at a time)
EV_LOOK         = 4             ; Ticks from one look at the keys and the files to the next, while the program works
EV_NOW          = $80           ; ev_soon's bits: look at the next jump; at the keys and the files too
EV_POLL         = $40
EV_STOP         = 1             ; ev_state: 0 OFF, or STOP, or ON
EV_ON           = $80
NO_EVENT        = $FF           ; (ev_cur's, et_x's: none; ev_hi's: no handler)

.enum                                                       ; The kinds
EK_TIMER
EK_KEY
EK_NOTE
EK_INPUT
EK_SIGNAL
.endenum

.bss
ev_n:       .res        1                                   ; The table's places used
ev_kind:    .res        EV_MAX                              ; Each one's kind, number, state (EV_*), times it has happened,
ev_num:     .res        EV_MAX                              ;   and its handler, a code address
ev_state:   .res        EV_MAX
ev_pend:    .res        EV_MAX
ev_lo:      .res        EV_MAX
ev_hi:      .res        EV_MAX
ev_vals:                                                    ; Values the collector must know (gc.inc):
ev_data:    .res        VAL_SIZE                            ;   EVENT$
ev_val:     .res        EV_MAX * VAL_SIZE                   ;   the SIGNAL events' names
sq_val:     .res        SQ_MAX * VAL_SIZE                   ;   the signals' data
ev_vals_end:
.assert     ev_vals_end - ev_vals < 256 && VT_INT = 0, error
sq_n:       .res        1                                   ; The signals not handled yet: how many, each one's event
sq_ev:      .res        SQ_MAX
ev_on:      .res        1                                   ; The events with a handler, not OFF (0: none, no looks)
ev_keys:    .res        1                                   ; The keys among them
ev_cur:     .res        1                                   ; The event whose handler runs
ev_last:    .res        1                                   ; The last one handled (the next one after it first)
ev_soon:    .res        1
ev_tick:    .res        2                                   ; The tick of the last look; of the last at the keys and files
ev_polled:  .res        1
ev_fsl:     .res        1                                   ; (fsl, as the handler began)
ev_k:       .res        1                                   ; (A statement's event: its kind, its number)
ev_v:       .res        1
ev_q:       .res        1                                   ; (sq_next's)
ev_tmp:     .res        VAL_SIZE                            ; (SIGNAL's data)
et_x:       .res        1                                   ; The TIMER event's place, its ticks, those left, the tick
et_per:     .res        4                                   ;   they were counted at
et_left:    .res        4
et_last:    .res        2
ev_list:    .res        1 + 2 * (FMAX + 1)                  ; FD_WAIT's list; each one's file's slot (FMAX: the keys)
ev_ls:      .res        FMAX + 1
ev_cnt:     .res        FMAX + 1                            ; By slot: its server's count; <> 0: read to its end since
ev_dry:     .res        FMAX + 1
ev_s:       .res        1
kq:         .res        KQ_MAX                              ; The keys read and not taken yet: INKEY$'s, INPUT$'s and
                                                            ;   SLEEP's; a line read takes them from the console, which
                                                            ;   has them back first (con_cooked)
kq_n:       .res        1
ev_kb:      .res        KB_MAX
sl_end:     .res        1                                   ; SLEEP's: <> 0 no time; till a key too; the tick it's
sl_key:     .res        1                                   ;   counted to
sl_last:    .res        2

.code

; ---- The looks

; A jump taken, and look set: Ctrl-C (Break), or an event's handler; else on
ev_here:
            bit         intr
            bmi         @brk
            lda         ev_on
            bne         @on
            stz         look                                ; (Nothing to look for any more; Ctrl-C might have come now)
            bit         intr
            bmi         @brk
@next:
            jmp         next
@brk:
            jmp         brk_here
@on:
            jsr         ev_can
            bcs         @next
            jsr         TICKS
            ldy         ev_soon
            bne         :+
            cmp         ev_tick                             ; (The same tick: nothing new)
            beq         @next
:
            jsr         ev_look
            bcc         @next
            jmp         ev_enter

; May a handler start?  OUT: C = 0 yes
ev_can:
            lda         in_prog                             ; (Not at the prompt)
            beq         @no
            ldx         ev_cur                              ; (Another's running)
            inx
            bne         @no
            lda         eh_in                               ; (ON ERROR's)
            ora         us_len                              ; (PRINT USING, PRINT #)
            bne         @no
            lda         ofd
            cmp         #1
            bne         @no
            clc
            rts
@no:
            sec
            rts

; The clock looked at, the keys and the files if it's time to: an event to handle?  OUT: C = 1, .X its place
ev_look:
            jsr         ev_new
            jsr         sq_next                             ; (The signals first, then the others in turn)
            bcs         ev_have
; One of the others, the next after the last one handled first
ev_others:
            ldy         ev_n
            beq         @none
            ldx         ev_last
@each:
            inx
            cpx         ev_n
            bcc         :+
            ldx         #0
:
            jsr         ev_ready
            bcs         ev_have
            dey
            bne         @each
@none:
            clc
ev_have:
            rts

; What's new: the clock's, and the keys' and the files' if it's time to look
ev_new:
            jsr         ev_clock
            lda         ev_soon
            stz         ev_soon
            and         #EV_POLL
            bne         @poll
            sec
            lda         ev_tick
            sbc         ev_polled
            cmp         #EV_LOOK
            bcc         ev_have
@poll:
            jmp         ev_poll

; Has event .X something for its handler, and is it ON?  OUT: C = 1 yes.  Keeps .X, .Y
ev_ready:
            lda         ev_state,x
            bpl         @no
            lda         ev_hi,x
            cmp         #NO_EVENT
            beq         @no
            lda         ev_pend,x
            bne         @yes
            lda         ev_kind,x
            cmp         #EK_INPUT                           ; (A file: something read and not taken, or its end)
            bne         @no
            phy
            lda         ev_num,x
            jsr         ev_slot
            bcs         @notopen
            lda         f_end,y
            bne         @file
            lda         f_bpos,y
            cmp         f_blen,y
            bcs         @notopen
@file:
            ply
@yes:
            sec
            rts
@notopen:
            ply
@no:
            clc
            rts

; .Y = the slot of file number .A.  OUT: C = 1 not open.  Keeps .X
ev_slot:
            ldy         #FMAX - 1
:
            cmp         f_num,y
            beq         @yes
            dey
            bpl         :-
            sec
            rts
@yes:
            clc
            rts

; ev_tick = the tick now; the timer's ticks left counted down: none left, it has happened (once, however many turns
; were missed), and the next turn begins
ev_clock:
            jsr         TICKS
            sta         ev_tick
            stx         ev_tick + 1
            ldx         et_x
            inx
            beq         @done
            sec
            lda         ev_tick
            sbc         et_last
            sta         t0
            lda         ev_tick + 1
            sbc         et_last + 1
            sta         t0 + 1
            MOVW        et_last, ev_tick
            sec
            lda         et_left
            sbc         t0
            sta         et_left
            lda         et_left + 1
            sbc         t0 + 1
            sta         et_left + 1
            lda         et_left + 2
            sbc         #0
            sta         et_left + 2
            lda         et_left + 3
            sbc         #0
            sta         et_left + 3
            jsr         @over
            bcc         @done
            ldx         et_x
            lda         #1
            sta         ev_pend,x
            clc                                             ; (The next, from when this one was due)
            ldx         #0
            ldy         #4
:
            lda         et_left,x
            adc         et_per,x
            sta         et_left,x
            inx
            dey
            bne         :-
            jsr         @over                               ; (That's past too: from now)
            bcs         et_full
@done:
            rts
@over:                                                      ; (C = 1: 0 or below)
            lda         et_left + 3
            bmi         @yes
            ora         et_left + 2
            ora         et_left + 1
            ora         et_left
            beq         @yes
            clc
            rts
@yes:
            sec
            rts

; The timer's whole time left, from now
et_start:
            jsr         TICKS
            sta         et_last
            stx         et_last + 1
et_full:
            ldx         #3
:
            lda         et_per,x
            sta         et_left,x
            dex
            bpl         :-
            rts

; What's new at the keys (KEY's events, or SLEEP till a key) and the INPUT events' files: a key asked for counted, the
; rest to the keys' queue; each file's read buffer filled, if it's empty, with what's there
ev_poll:
            lda         ev_tick
            sta         ev_polled
            stz         ev_list
            ldy         #1
            lda         ev_keys
            ora         sl_key
            beq         @files
            lda         kraw                                ; (The keys raw: again, if an INPUT or a SHELL was meanwhile)
            bne         :+
            phy
            FARN        3, con_raw
            ply
            bcs         @files
:
            ldx         #FMAX
            lda         nbfd
            jsr         @add
@files:
            ldx         ev_n
@each:
            dex
            bmi         @have
            lda         ev_kind,x
            cmp         #EK_INPUT
            bne         @each
            lda         ev_state,x
            bpl         @each
            lda         ev_hi,x
            cmp         #NO_EVENT
            beq         @each
            phy
            lda         ev_num,x
            jsr         ev_slot
            tya
            ply
            bcs         @each
            phx
            tax
            lda         f_mode,x                            ; (Closed since, and opened to be written?)
            and         #FM_INPUT | FM_BINARY
            beq         :+
            lda         f_fd,x
            jsr         @add
:
            plx
            bra         @each
@have:
            lda         ev_list
            beq         @done
            lda         #0                                  ; (The counts first, then the reads: what comes between is
            tax                                             ;   seen at the next look)
            jsr         ev_wait
            ldx         ev_list
@read:
            dex
            bmi         @done
            phx
            ldy         ev_ls,x
            lda         ev_dry,y
            bne         @read1
            cpy         #FMAX
            bne         :+
            jsr         ev_rdkeys
            bra         @read1
:
            jsr         ev_fill
@read1:
            plx
            bra         @read
@done:
            rts
; fd .A, slot .X, added to the list (.Y: its next place)
@add:
            sta         ev_list,y
            iny
            lda         ev_cnt,x
            sta         ev_list,y
            iny
            txa
            ldx         ev_list
            sta         ev_ls,x
            inc         ev_list
            rts

; ev_list's files waited for, .A/.X ticks at most (FD_WAIT): something new, their counts kept, and all to be read again.
; Too many servers for it: they're all looked at, EV_LOOK ticks on
ev_wait:
            sta         t0
            stx         t0 + 1
            LDR         r0, ev_list
            lda         t0
            ldx         t0 + 1
            jsr         FD_WAIT
            bcs         @error
            cmp         #0
            beq         @done
            ldy         #0                                  ; (.X the place in the list, .Y in ev_ls)
            ldx         #0
@each:
            cpy         ev_list
            beq         @done
            lda         ev_list + 2,x
            phx
            ldx         ev_ls,y
            sta         ev_cnt,x
            stz         ev_dry,x
            plx
            inx
            inx
            iny
            bra         @each
@error:
            cmp         #E_INTR
            beq         @done
            ldx         #FMAX
:
            stz         ev_dry,x
            dex
            bpl         :-
            lda         t0
            ora         t0 + 1
            beq         @done
            lda         #EV_LOOK
            ldx         #0
            jmp         SLEEP
@done:
            rts

; The file in slot .Y: its buffer filled if it's empty, with what's there now.  Nothing: ev_dry.  An error is its end
ev_fill:
            lda         f_end,y
            bne         @done
            lda         f_bpos,y
            cmp         f_blen,y
            bcc         @done
            sty         ev_s
            tya
            asl         a
            asl         a
            asl         a
            asl         a
            asl         a
            clc
            adc         #<f_buf
            sta         r0
            lda         #>f_buf
            adc         #0
            sta         r0 + 1
            LDR         r1, FBSZ
            lda         f_fd,y
            jsr         READ_NOW
            ldx         ev_s
            bcs         @error
            stz         f_bpos,x
            sta         f_blen,x
            cmp         #0
            bne         @done
@end:
            lda         #1
            sta         f_end,x
@done:
            rts
@error:
            cmp         #E_AGAIN
            bne         @end
            lda         #1
            sta         ev_dry,x
            rts

; ---- The keys

; The keys there are, read: each asked for counted, the rest in kq (full: dropped).  None asked for: only the one that
; ends a SLEEP, those after it left with the console
ev_rdkeys:
            LDR         r0, ev_kb
            LDR         r1, KB_MAX
            lda         ev_keys
            bne         :+
            lda         kq_n
            bne         @rts
            inc         a
            sta         r1
:
            lda         nbfd
            jsr         READ
            bcs         @dry
            tay
            beq         @dry
            ldx         #0
@key:
            phx
            phy
            lda         ev_kb,x
            jsr         ev_trap
            bcc         :+
            ldx         kq_n
            cpx         #KQ_MAX
            bcs         :+
            sta         kq,x
            inc         kq_n
:
            ply
            plx
            inx
            dey
            bne         @key
            bra         ev_rdkeys
@dry:
            lda         #1
            sta         ev_dry + FMAX
@rts:
            rts

; Is key .A an event's, not OFF?  OUT: C = 0 yes: counted; C = 1 no, .A kept
ev_trap:
            ldx         ev_n
:
            dex
            bmi         @no
            cmp         ev_num,x
            bne         :-
            ldy         ev_kind,x
            cpy         #EK_KEY
            bne         :-
            ldy         ev_state,x
            beq         @no
            ldy         ev_hi,x
            iny
            beq         @no
            inc         ev_pend,x
            bne         :+
            dec         ev_pend,x
:
            lda         #EV_NOW
            tsb         ev_soon
            clc
            rts
@no:
            sec
            rts

; The next key INKEY$ sees (the console's raw).  OUT: C = 0, .A it; C = 1 none
ev_key:
            lda         kq_n
            bne         @take
            lda         ev_keys
            beq         @none
            jsr         ev_rdkeys
            lda         kq_n
            beq         @none
@take:
            lda         kq
            pha
            dec         kq_n
            ldx         #0
:
            cpx         kq_n
            beq         :+
            lda         kq + 1,x
            sta         kq,x
            inx
            bra         :-
:
            pla
            clc
            rts
@none:
            sec
            rts

; ---- The signals

; The first signal whose event is ON, and has a handler (else kept till it has).  OUT: C = 1, .X its event, ev_q its place in the queue
sq_next:
            ldy         #0
@each:
            cpy         sq_n
            bcs         @none
            ldx         sq_ev,y
            lda         ev_state,x
            bpl         @next
            lda         ev_hi,x
            cmp         #NO_EVENT
            bne         @yes
@next:
            iny
            bra         @each
@yes:
            sty         ev_q
            sec
            rts
@none:
            clc
            rts

; The signal at place .Y taken out of the queue
sq_drop:
            dec         sq_n
            ldx         mul5_lo,y
@each:
            cpy         sq_n
            bcs         @done
            lda         sq_ev + 1,y
            sta         sq_ev,y
            phy
            ldy         #VAL_SIZE
:
            lda         sq_val + VAL_SIZE,x
            sta         sq_val,x
            inx
            dey
            bne         :-
            ply
            iny
            bra         @each
@done:
            rts

; Event .X's signals taken out of the queue.  Keeps .X
sq_clear:
            ldy         sq_n
@each:
            dey
            bmi         @done
            txa
            cmp         sq_ev,y
            bne         @each
            phx
            phy
            jsr         sq_drop
            ply
            plx
            bra         @each
@done:
            rts

; ---- A handler's start and its end

; Event .X's handler started: its way back on the value stack, the frame the main program's
ev_enter:
            jsr         stack_room
            stx         ev_cur
            lda         ev_kind,x
            cmp         #EK_SIGNAL
            beq         @signal
            stx         ev_last
            cmp         #EK_INPUT
            beq         @mark
            dec         ev_pend,x                           ; (One of the times it happened; TIMER's: 1)
            bra         @mark
@signal:
            ldy         ev_q
            ldx         mul5_lo,y
            ldy         #0
:
            lda         sq_val,x
            sta         ev_data,y
            inx
            iny
            cpy         #VAL_SIZE
            bne         :-
            ldy         ev_q
            jsr         sq_drop
@mark:
            jsr         ip_get
            ldy         #1
            sta         (vsp),y
            txa
            iny
            sta         (vsp),y
            iny
            lda         frp
            sta         (vsp),y
            iny
            lda         frp + 1
            sta         (vsp),y
            lda         #VT_EVT
            sta         (vsp)
            jsr         vsp_up
            MOVW        frp, vsp
            lda         fsl                                 ; (A PUT #'s, its value's FUNCTION running)
            sta         ev_fsl
            ldx         ev_cur
            lda         ev_lo,x
            pha
            lda         ev_hi,x
            tax
            pla
            jsr         ip_set
            jmp         next

; RETURN in a handler (pop_gos's: its mark at (vt), taken off): back to where the program was; RETURN label: there, out
; of any procedure that was running.  The signals sent meanwhile are handled first, the rest at the next jump (so the
; program goes on, whatever's always ready).  Between two signals' handlers, one of the rest at each new tick: a handler
; that signals its own event again doesn't keep the timer and the keys out
ev_return:
            lda         ev_fsl
            sta         fsl
            lda         #EV_NOW
            ldx         ev_cur
            ldy         ev_kind,x
            sty         ev_k
            cpy         #EK_INPUT                           ; (A file's: is there more?)
            bne         :+
            ora         #EV_POLL
:
            tsb         ev_soon
            jsr         ev_none
            jsr         out_flush                           ; (What it printed: seen)
            lda         (ip)
            cmp         #OP_RETL
            beq         @label
            ldy         #3
            lda         (vt),y
            sta         frp
            iny
            lda         (vt),y
            sta         frp + 1
            ldy         #2
            lda         (vt),y
            tax
            dey
            lda         (vt),y
            jsr         ip_set
            bit         intr
            bmi         @brk
            jsr         ev_can
            bcs         @next
            jsr         sq_next
            bcc         @next
            lda         ev_k                                ; (Signal after signal: the others' turn?)
            cmp         #EK_SIGNAL
            bne         @enter
            jsr         TICKS
            cmp         ev_tick
            beq         @again
            jsr         ev_new
            jsr         ev_others
            bcs         @enter
@again:
            jsr         sq_next
            bcc         @next
@enter:
            jmp         ev_enter
@next:
            jmp         next
@brk:
            jmp         brk_here
@label:
            MOVW        frp, stk_base                       ; (The main program's stack: its GOSUBs' returns)
            MOVW        vt, stk_base
@gos:
            lda         vt
            cmp         vsp
            lda         vt + 1
            sbc         vsp + 1
            bcs         :+
            lda         (vt)
            cmp         #VT_GOS
            bne         :+
            jsr         vt_next
            bra         @gos
:
            MOVW        vsp, vt
            jmp         jump

; No handler running: EVENT$ ""
ev_none:
            lda         #NO_EVENT
            sta         ev_cur
            sta         ev_data + 3                         ; (NOBANK)
            lda         #VT_STR
            sta         ev_data
            rts

; ---- The statements

; ON kind GOSUB (EVON k a16): its number (TIMER: its ticks; SIGNAL: its name) taken off the stack; the handler, or $FFFF
; no more
op_evon:
            jsr         ev_arg
            lda         ev_k
            bne         @find
            FARN        3, pop_int32                        ; (TIMER's: 1 tick at least)
            lda         t0 + 3
            bmi         @bad
            ora         t0 + 2
            ora         t0 + 1
            ora         t0
            bne         @find
@bad:
            jmp         ev_func
@find:
            jsr         ev_find
            php
            ldy         #3
            lda         (ip),y
            cmp         #NO_EVENT
            beq         @none
            plp
            bcc         @have
            jsr         ev_make
            lda         ev_k                                ; (A SIGNAL's is ON from the start)
            cmp         #EK_SIGNAL
            bne         @have
            lda         #EV_ON
            sta         ev_state,x
@have:
            ldy         #2
            lda         (ip),y
            sta         ev_lo,x
            iny
            lda         (ip),y
            sta         ev_hi,x
            lda         ev_k
            bne         @end
            ldx         #3
:
            lda         t0,x
            sta         et_per,x
            dex
            bpl         :-
            jsr         et_start
            bra         @end
@none:
            plp
            bcs         @end
            lda         #NO_EVENT
            sta         ev_hi,x
            jsr         ev_off
@end:
            lda         #4
            bra         ev_done

; kind ON, OFF, STOP (EVST k s): its number, or its name, taken off the stack
op_evst:
            jsr         ev_arg
            ldy         #2
            lda         (ip),y
            beq         @off
            lda         ev_k
            cmp         #EK_INPUT                           ; (A file: open, and to be read)
            bne         @find
            lda         ev_v
            jsr         ev_slot
            bcc         :+
            jmp         ev_badfile
:
            lda         f_mode,y
            and         #FM_INPUT | FM_BINARY
            bne         :+
            jmp         ev_badmode
:
            lda         #0
            sta         ev_dry,y
            jsr         ev_iscons                           ; (The console's lines: not raw, as an INKEY$ left it)
            bcc         @find
            FARN        3, con_cooked
@find:
            jsr         ev_find
            bcc         :+
            jsr         ev_make
:
            lda         ev_k                                ; (TIMER's time begins as it comes on)
            ora         ev_state,x
            bne         :+
            phx
            jsr         et_start
            plx
:
            ldy         #2
            lda         (ip),y
            sta         ev_state,x
            bra         @end
@off:
            jsr         ev_find
            bcs         @end
            jsr         ev_off
@end:
            lda         #3

; A statement's end: SIGNAL's name dropped, what there is to look for counted; ip on past its .A bytes, and a look
ev_done:
            pha
            lda         ev_k
            cmp         #EK_SIGNAL
            bne         :+
            jsr         pop_vt
:
            jsr         ev_count
            lda         #EV_NOW | EV_POLL
            tsb         ev_soon
            pla
ev_past:
            clc
            adc         ip
            sta         ip
            bcc         look_next
            inc         ip + 1
; After a jump, or a statement events come from: look tested, then the next op
look_next:
            bit         look
            bmi         :+
            jmp         next
:
            jmp         ev_here

; LOOK: SLEEP's end
op_look:
            lda         #1
            bra         ev_past

; SIGNAL name$ [, data$] (SIGNAL n: how many): if there's an event of that name, not OFF, in the queue
op_signal:
            lda         #EK_SIGNAL
            sta         ev_k
            stz         ev_tmp + 3
            dec         ev_tmp + 3                          ; (NOBANK: "")
            lda         #VT_STR
            sta         ev_tmp
            ldy         #1
            lda         (ip),y
            dec         a
            beq         @find
            jsr         pop_vt
            ldy         #VAL_SIZE - 1
:
            lda         (vt),y
            sta         ev_tmp,y
            dey
            bpl         :-
@find:
            jsr         ev_find
            bcs         @end
            lda         ev_state,x
            beq         @end
            ldy         sq_n
            cpy         #SQ_MAX
            bcs         ev_full
            txa
            sta         sq_ev,y
            ldx         mul5_lo,y
            ldy         #0
:
            lda         ev_tmp,y
            sta         sq_val,x
            inx
            iny
            cpy         #VAL_SIZE
            bne         :-
            inc         sq_n
@end:
            jsr         pop_vt
            lda         #EV_NOW
            tsb         ev_soon
            lda         #2
            bra         ev_past

; The statements' errors
ev_badfile:
            lda         #ER_BADFILE
            bra         ev_err
ev_badmode:
            lda         #ER_MODE
            bra         ev_err
ev_full:
            lda         #ER_MEMORY
            bra         ev_err
ev_func:
            lda         #ER_FUNC
ev_err:
            ldx         #0
            jmp         err_entry

; ev_k = the statement's kind, ev_v = its number (taken off the stack), checked: a key's (QuickBASIC's number) made its
; code
ev_arg:
            ldy         #1
            lda         (ip),y
            sta         ev_k
            stz         ev_v
            beq         @done
            cmp         #EK_SIGNAL
            beq         @done
            jsr         pop_int16
            ldx         t0
            ldy         ev_k
            lda         t0 + 1
            bne         @bad
            cpy         #EK_NOTE
            beq         @note
            cpy         #EK_INPUT
            beq         @file
            txa                                             ; (1 to 10: F1 to F10; 11 to 14: the arrows; 30, 31: F11, F12)
            beq         ev_func
            cmp         #11
            bcc         @f
            cmp         #15
            bcc         @arrow
            cmp         #30
            bcc         ev_func
            cmp         #32
            bcs         ev_func
            adc         #KEY_F11 - 30
            bra         @have
@f:
            adc         #KEY_F1 - 1
            bra         @have
@arrow:
            lda         ev_arrows - 11,x
@have:
            sta         ev_v
@done:
            rts
@bad:
            cpy         #EK_INPUT
            bne         ev_func
            bra         ev_badfile
@file:
            txa
            beq         ev_badfile
            bra         @have
@note:                                                      ; (Ctrl-C, hangup, an alarm; the programs' own)
            txa
            cmp         #NOTE_INTERRUPT
            beq         @have
            cmp         #NOTE_HANGUP
            beq         @have
            cmp         #NOTE_ALARM
            beq         @have
            cmp         #NOTE_USER
            bcc         @no
            cmp         #32
            bcc         @have
@no:
            jmp         ev_func
ev_arrows:  .byte       KEY_UP, KEY_LEFT, KEY_RIGHT, KEY_DOWN

; .X = the place of the event ev_k, ev_v (SIGNAL's: its name, on top of the stack).  OUT: C = 1 none
ev_find:
            FARN        5, ev_search
            rts

.segment "CODE5"
; ev_find's: a SIGNAL's name's hash made ev_v first, so that few names are compared
ev_search:
            sec                                             ; (vu: the top value)
            lda         vsp
            sbc         #VAL_SIZE
            sta         vu
            lda         vsp + 1
            sbc         #0
            sta         vu + 1
            lda         ev_k
            cmp         #EK_SIGNAL
            bne         :+
            jsr         str_hash
            sta         ev_v
:
            ldx         ev_n
@each:
            dex
            bmi         @none
            lda         ev_num,x
            cmp         ev_v
            bne         @each
            lda         ev_kind,x
            cmp         ev_k
            bne         @each
            lda         ev_state,x                          ; (Its place free: ev_free)
            bne         :+
            lda         ev_hi,x
            cmp         #NO_EVENT
            beq         @each
:
            lda         ev_k
            cmp         #EK_SIGNAL
            bne         @yes
            phx
            stx         vt                                  ; (Its name, at ev_val + 5 * .X)
            txa
            asl         a
            asl         a
            adc         vt
            adc         #<ev_val
            sta         vt
            lda         #>ev_val
            adc         #0
            sta         vt + 1
            jsr         str_order
            plx
            lda         t4
            bne         @each
@yes:
            clc
            rts
@none:
            sec
            rts
.code

; Is event .X's place free: OFF, and no handler (GOSUB 0)?  OUT: Z = 1 yes
ev_free:
            lda         ev_state,x
            bne         :+
            lda         ev_hi,x
            cmp         #NO_EVENT
:
            rts

; vt = ev_val's value of event .X
ev_valp:
            clc
            lda         mul5_lo,x
            adc         #<ev_val
            sta         vt
            lda         #>ev_val
            adc         #0
            sta         vt + 1
            rts

; .X = a place for the event ev_k, ev_v (or the name on top), OFF, with no handler yet
ev_make:
            ldx         #0
@each:
            cpx         ev_n
            bcs         @new
            jsr         ev_free
            beq         @have
            inx
            bra         @each
@new:
            cpx         #EV_MAX
            bcc         :+
            jmp         ev_full
:
            lda         #NO_EVENT
            sta         ev_hi,x
            stz         ev_state,x
@have:
            stz         ev_pend,x
            lda         ev_v
            sta         ev_num,x
            lda         ev_k
            sta         ev_kind,x
            jsr         ev_valp
            lda         #VT_INT
            sta         (vt)
            lda         ev_k
            cmp         #EK_SIGNAL
            bne         @used
            jsr         top_vu
            ldy         #VAL_SIZE - 1
:
            lda         (vu),y
            sta         (vt),y
            dey
            bpl         :-
@used:
            cpx         ev_n                                ; (Counted last: a note looks at the table)
            bcc         :+
            inc         ev_n
:
            rts

; vu = the top value.  Keeps .X, .Y
top_vu:
            sec
            lda         vsp
            sbc         #VAL_SIZE
            sta         vu
            lda         vsp + 1
            sbc         #0
            sta         vu + 1
            rts

; Event .X OFF, what's happened forgotten
ev_off:
            stz         ev_state,x
            stz         ev_pend,x
            jmp         sq_clear

; ev_on, ev_keys and et_x counted again, and look set if there's any event
ev_count:
            stz         ev_on
            stz         ev_keys
            lda         #NO_EVENT
            sta         et_x
            ldx         ev_n
@each:
            dex
            bmi         @done
            lda         ev_state,x
            beq         @each
            lda         ev_hi,x
            cmp         #NO_EVENT
            beq         @each
            inc         ev_on
            lda         ev_kind,x
            bne         :+
            stx         et_x
            bra         @each
:
            cmp         #EK_KEY
            bne         @each
            inc         ev_keys
            bra         @each
@done:
            lda         ev_on
            beq         :+
            lda         #$80
            tsb         look
:
; The keys and the files read again at the next look, whatever their servers' counts say: a count's a byte, so one taken
; before a time with no looks (another program's; the keys', with none asked for) can have gone right round since, the
; same again with a key typed there: SLEEP missed it, till another came
ev_undry:
            ldx         #FMAX
:
            stz         ev_dry,x
            dex
            bpl         :-
            rts

; No events: a run's start and its end (the keys not taken yet are still there, for the prompt after it).  Its output
; the console's (an END in the middle of a PRINT #)
ev_reset:
            stz         ev_n
            stz         sq_n
            stz         ev_soon
            stz         ev_last
            stz         sl_key
            ldx         #ev_vals_end - ev_vals              ; (Values of 0: no strings for the collector)
:
            stz         ev_vals - 1,x
            dex
            bne         :-
            jsr         ev_count
            jsr         ev_none
; The output the console's again, if a PRINT #'s wasn't done
out_console:
            stz         us_len
            lda         ofd
            cmp         #1
            beq         :+
            FARN        3, st_fend
:
            rts

; Is slot .Y's file a console (its name's end: /dev/cons)?  OUT: C = 1 yes
ev_iscons:
            LDR         r0, lbuf
            lda         f_fd,y
            jsr         FD2PATH
            bcs         @no
            ldy         #$FF
:
            iny
            lda         lbuf,y
            bne         :-
            ldx         #4                                  ; (/cons)
@each:
            dey
            bmi         @no
            lda         lbuf,y
            cmp         @cons,x
            bne         @no
            dex
            bpl         @each
            sec
            rts
@no:
            clc
            rts
@cons:      .byte       "/cons"

; ---- SLEEP with events (st_sleep's, there being any): sl_t ticks waited (.A = 0), or till a key (.A = 1; but no key's
; read if the console's lines are an event), or till there's an event to handle (LOOK, after it, handles it), or Ctrl-C
ev_sleep:
            sta         sl_end
            sta         sl_key
            ldx         ev_n
@cons:
            dex
            bmi         @start
            lda         ev_kind,x
            cmp         #EK_INPUT
            bne         @cons
            lda         ev_state,x
            bpl         @cons
            lda         ev_num,x
            jsr         ev_slot
            bcs         @cons
            phx
            jsr         ev_iscons
            plx
            bcc         @cons
            stz         sl_key
@start:
            jsr         ev_undry
            jsr         TICKS
            sta         sl_last
            stx         sl_last + 1
@loop:
            bit         intr
            bmi         @end
            lda         #EV_POLL
            tsb         ev_soon
            jsr         ev_look
            bcc         @wait
            jsr         ev_can                              ; (In another's handler: it waits its turn)
            bcs         @wait
            lda         #EV_NOW
            tsb         ev_soon
@end:
            stz         sl_key
            rts
@wait:
            lda         sl_end
            beq         @time
            lda         sl_key
            beq         :+
            lda         kq_n                                ; (A key nobody asked for: taken)
            beq         :+
            jsr         ev_key
            bra         @end
:
            lda         #$FF                                ; (No end)
            sta         t4
            sta         t4 + 1
            lda         kstate                              ; (No console, and no event can end it: it doesn't wait)
            bpl         @timer
            lda         ev_on
            beq         @end
            jsr         ev_can
            bcs         @end
            bra         @timer
@time:
            sec                                             ; (sl_t less the ticks since)
            lda         ev_tick
            sbc         sl_last
            sta         t0
            lda         ev_tick + 1
            sbc         sl_last + 1
            sta         t0 + 1
            MOVW        sl_last, ev_tick
            sec
            lda         sl_t
            sbc         t0
            sta         sl_t
            lda         sl_t + 1
            sbc         t0 + 1
            sta         sl_t + 1
            lda         sl_t + 2
            sbc         #0
            sta         sl_t + 2
            lda         sl_t + 3
            sbc         #0
            sta         sl_t + 3
            bmi         @end
            ora         sl_t + 2
            ora         sl_t + 1
            ora         sl_t
            beq         @end
            MOVW        t4, sl_t
            lda         sl_t + 3
            ora         sl_t + 2
            beq         @timer
            lda         #$FF
            sta         t4 + 1
@timer:
            jsr         ev_can                              ; (The timer's next, if its handler could run)
            bcs         @go
            ldx         et_x
            inx
            beq         @go
            lda         ev_state - 1,x
            bpl         @go
            lda         et_left + 3
            ora         et_left + 2
            bne         @go
            lda         et_left
            cmp         t4
            lda         et_left + 1
            sbc         t4 + 1
            bcs         @go
            MOVW        t4, et_left
@go:
            lda         t4                                  ; (A second at most: a note that came just now, after it was
            cmp         #<(TICK_HZ + 1)                     ;   looked for, doesn't end the wait)
            lda         t4 + 1
            sbc         #>(TICK_HZ + 1)
            bcc         :+
            LDW         t4, TICK_HZ
:
            lda         t4
            ldx         t4 + 1
            jsr         ev_wait
            jmp         @loop

; ---- The compiler's part

.segment "CODE3"

; ON's events (stmt.inc's: the token after ON current), and ON ERROR: compiled.  OUT: C = 1 it's neither (ON n GOTO)
on_event:
            lda         #K_ERROR
            jsr         is_kw3
            bne         :+
            jsr         on_error
            clc
            rts
:
            lda         #K_TIMER
            jsr         is_kw3
            beq         @timer
            lda         #K_INPUT
            jsr         is_kw3
            beq         @input
            jsr         ev_name
            bcc         @have
            rts
@input:
            lda         #EK_INPUT
            bra         @have
@timer:
            lda         #EK_TIMER
@have:
            pha                                             ; (One of these names, but not name(...) GOSUB: a variable)
            lda         #'G'
            jsr         ev_ahead
            pla
            bcc         :+
            rts
:
            pha
            C2          lex_next
            pla
            pha
            jsr         ev_paren
            pla
            pha
            bne         :+
            jsr         ticks3
:
            lda         #K_GOSUB
            jsr         need_kw3
            lda         #OP_EVON
            ldx         #4
            C2          emit_op
            pla
            C2          emit
            jsr         num_zero3
            bcs         @none
            lda         cscope                              ; (A label of the main program's, in a SUB too)
            pha
            stz         cscope
            C2          label_operand
            pla
            sta         cscope
            clc
            rts
@none:
            lda         #$FF
            tax
            C2          emit_w
            C2          lex_next
            clc
            rts

; A statement that begins with KEY, NOTE or SIGNAL (stmt.inc's), if it's an event's: compiled.  OUT: C = 1 it isn't
; (a variable's, an array's, a SUB's of that name)
ev_stmt:
            jsr         ev_name
            bcc         :+
            rts
:
            pha
            C2          proc_find
            bcc         @no
            lda         #'O'                                ; (name(...) ON, OFF; STOP)
            jsr         ev_ahead
            bcc         @state
            lda         #'S'
            jsr         ev_ahead
            bcc         @state
            pla
            pha
            cmp         #EK_SIGNAL
            bne         @no
            cpx         #'='                                ; (SIGNAL = , SIGNAL(...) =)
            beq         @no
            pla
            C2          lex_next                            ; SIGNAL name$ [, data$]
            C2          expr_str
            lda         #1
            pha
            lda         #','
            jsr         is_op3
            bne         :+
            pla
            C2          lex_next
            C2          expr_str
            lda         #2
            pha
:
            lda         #OP_SIGNAL
            ldx         #2
            C2          emit_op
            pla
            C2          emit
            clc
            rts
@no:
            pla
            sec
            rts
@state:
            C2          lex_next
            pla
            pha
            jsr         ev_paren
            pla
            jsr         ev_state3
            clc
            rts

; INPUT(#n) ON ..., TIMER ON ... (their keyword read past)
cs_evinput:
            lda         #EK_INPUT
            jsr         ev_paren
            lda         #EK_INPUT
            bra         ev_state3
cs_timer:
            lda         #EK_TIMER
; ON, OFF or STOP: event kind .A's state
ev_state3:
            pha
            ldy         #EV_ON
            lda         #K_ON
            jsr         is_kw3
            beq         @have
            ldy         #0
            lda         #K_OFF
            jsr         is_kw3
            beq         @have
            ldy         #EV_STOP
            lda         #K_STOP
            jsr         is_kw3
            beq         @have
            jmp         syn3
@have:
            pla
            phy
            pha
            lda         #OP_EVST
            ldx         #3
            C2          emit_op
            pla
            C2          emit
            pla
            C2          emit
            C2          lex_next
            rts

; Event kind .A's (...): its number, or its name
ev_paren:
            pha
            lda         #'('
            jsr         need_op3
            pla
            cmp         #EK_SIGNAL
            beq         @name
            cmp         #EK_INPUT
            bne         :+
            jsr         opt_hash
:
            C2          expr_num
            bra         @close
@name:
            C2          expr_str
@close:
            lda         #')'
            jmp         need_op3

; Seconds on the stack made ticks (SLEEP's, TIMER's)
ticks3:
            lda         #OP_PUSHI32
            ldx         #5
            C2          emit_op
            lda         #<TICK_HZ
            ldx         #>TICK_HZ
            C2          emit_w
            lda         #0
            tax
            C2          emit_w
            lda         #OP_MUL
            ldx         #1
            C2          emit_op
            rts

; Is the token the name KEY, NOTE or SIGNAL?  OUT: C = 0, .A its kind
ev_name:
            lda         tk
            cmp         #TK_NAME
            bne         @no
            lda         tsuf
            bne         @no
            ldx         #0
@each:
            lda         ev_names,x                          ; (Each: its length, its letters, its kind)
            beq         @no
            cmp         tnl
            bne         @next
            tay
            phx
            ldy         #0
:
            inx
            lda         ev_names,x
            cmp         tname,y
            bne         @differs
            iny
            cpy         tnl
            bne         :-
            pla
            lda         ev_names + 1,x
            clc
            rts
@differs:
            plx
@next:
            txa
            sec                                             ; (Past it: its length, and 2)
            adc         ev_names,x
            inc         a
            tax
            bra         @each
@no:
            sec
            rts
ev_names:   .byte       3, "KEY", EK_KEY, 4, "NOTE", EK_NOTE, 6, "SIGNAL", EK_SIGNAL, 0

; The text after the current token: (...), then GOSUB (.A 'G'), ON or OFF ('O'), or STOP ('S')?  OUT: C = 0 yes; C = 1
; no, .X the character there (after the (...), if there's one)
ev_ahead:
            sta         c3_t
            stz         c3_lo                               ; (The parentheses open; whether there were any)
            stz         c3_hi
            ldy         #$FF
@ch:
            iny
            lda         (lp),y
            beq         @end
            cmp         #'"'
            beq         @string
            cmp         #'('
            beq         @open
            cmp         #')'
            beq         @close
            ldx         c3_lo
            bne         @ch
            cmp         #' '
            beq         @ch
@end:
            pha
            tax                                             ; (The word: its letters, in capitals)
            jsr         ev_letter
            cmp         c3_t
            bne         @no
            iny
            lda         (lp),y
            jsr         ev_letter
            sta         c3_len
            iny
            lda         (lp),y
            jsr         ev_letter
            sta         c3_kw
            lda         c3_hi
            beq         @no
            ldx         #0
@word:
            lda         ev_words,x
            beq         @no
            cmp         c3_t
            bne         :+
            lda         ev_words + 1,x
            cmp         c3_len
            bne         :+
            lda         ev_words + 2,x                      ; (ON: nothing after it)
            cmp         c3_kw
            beq         @yes
:
            inx
            inx
            inx
            bra         @word
@yes:
            pla
            clc
            rts
@no:
            plx
            sec
            rts
@open:
            inc         c3_lo
            inc         c3_hi
            bra         @ch
@close:
            lda         c3_lo
            beq         @closed
            dec         c3_lo
            bra         @ch
@closed:
            lda         #')'
            bra         @end
@string:
            iny
            lda         (lp),y
            beq         @end
            cmp         #'"'
            bne         @string
            jmp         @ch
; .A in capitals, a letter; anything else 1.  Keeps .X, .Y
ev_letter:
            and         #$DF
            cmp         #'A'
            bcc         :+
            cmp         #'Z' + 1
            bcc         :++
:
            lda         #1
:
            rts
ev_words:   .byte       "GOS", "ON", 1, "OFF", "STO", 0
