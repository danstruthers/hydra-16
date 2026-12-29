; ****************************************************************************
; events.s - HyForth's events (/lib/forth/events.fl: lib events): what happens, and what's to be done then
; (docs/design/plans/EVENTS.md).  hylang's events.hl in Forth's way: the same model, its names where Forth has none.
;
; An event has a source (any cell: a fileid, an address, a number of the program's), a name (a number: event: makes
; one) and its data, a cell.  Those that happen are kept in order, and run-events gives each to the words asked for it:
;   on-event ( xt source event -- )   xt ( source data -- ) called when source's event comes; source true: any source's
;   off-event ( source event -- )     its words no longer
;   signal ( data source event -- )   it has happened
;   after ( xt ms -- timer ), every ( xt ms -- timer )    xt ( -- ) called once that long from now (to the tick, 5 ms;
;                                     65,535 ms at most), or again and again (once for the turns a slow one missed)
;   cancel ( timer -- )               not any more
;   run-events ( -- )                 till nothing can come (nothing signalled, no timer, no key or note asked for), or
;                                     stop-events; run-events-for ( ms -- ): so long at most (true: no limit)
;   await-event ( ms source event -- data true | 0 false )    the same, till that event has come, and been given to its
;                                     words; false, it hasn't.  Inside another's, it ends first
;   clear-events ( -- )               all undone
; Sources that signal themselves, while they're asked for:
;   keys ev-press                     a key: its data what key gives
;   a file's id, ev-ready             something to read there (a pipe, a device, sh-open's), read into ev-buf already: its
;                                     data how many bytes, 128 at most; 0 at its end (or at an error), the last time.
;                                     ev-buf is the next one's as soon as another event's word runs
;   a note's number, ev-note          the note (1 Ctrl-C, 3 hangup, 16-31 a program's own; true: any).  One nobody's
;                                     asked for does what it always does (on-note's word, the program's, has it).  Ctrl-C
;                                     is an event only while the program waits: during a word it's THROW -28, and so is a
;                                     second while the first is still in the queue.  A note there's no room for is lost
; A word's THROW is signalled as its source's ev-error (a timer's: the timer), its data the code, if that's asked for
; (error-event: the event it was called for, ev-time a timer's); if not, or if it's -28, it's run-events' own.  What a
; word leaves on the stack is dropped.  One that's no longer in the dictionary (a MARKER's) isn't called.
;   Everything has its turn: what's signalled goes in rounds (what's in the queue now, in order), and between two, at a new
; tick, a timer whose time has come, a key or a file has one; of these, a timer and one of the others in turn.  So a word
; that signals its own event again (work done a little at a time) keeps nothing else out, nor does a key held down.
;   Times are kept as what's left of each, less the ticks gone since they were last looked at, a 16-bit count: a
; program that doesn't look for 327 seconds finds its timers late, by their own time at most.

.include "forthlib.inc"

EV_PRESS    = 1                                             ; The events' numbers ...
EV_READY    = 2
EV_NOTE     = 3
EV_ERROR    = 4
EV_TIME     = 5
EV_OWN      = 16                                            ;   and the first of event:'s

; tb: what's asked for, 8 bytes each: the words' first, in the order they were asked for, then the runs' (run-events'
; and await-event's, each inside the one before): the event, the source, then
TB_EV       = 0
TB_SRC      = 2                                             ; (A run's that has come: its data)
TB_XT       = 4                                             ; A word's xt and its number (never the same twice) ...
TB_ID       = 6
TB_LEFT     = 4                                             ;   or a run's ticks left, the 6502's stack pointer as it
TB_S        = 6                                             ;   began, and its flags
TB_FLAGS    = 7
TB_MAX      = 24 * 8                                        ; (24 words, 7 runs)
TB_RUNS     = TB_MAX
RUN_LIMIT   = $80                                           ; Its flags: it has a limit ...
RUN_WAIT    = $40                                           ;   it waits for its event ...
RUN_GOT     = $01                                           ;   which has come
; qt: the events signalled, a ring of 8 bytes each: the event, its source, its data, and (ev-error's) error-event's
; tt: the timers, the soonest first, 8 bytes each:
TT_LEFT     = 0                                             ; The ticks left (0 or less: its time has come) ...
TT_PER      = 2                                             ;   its period (0: once) ...
TT_XT       = 4                                             ;   and as tb's
TT_ID       = 6
TT_MAX      = 16 * 8
RD_MAX      = 15                                            ; What's read, at most: the keys and files (FD_WAIT's 16)
RD_KEYS     = $FF                                           ; (rd_id's, the keys')
RD_DRY      = $80                                           ; Its state: nothing there when its count was taken ...
RD_END      = $40                                           ;   its end's come (or an error)
BUF_SIZE    = 128
NAP         = TICK_HZ                                       ; The most ticks to sleep at once
STACK_MIN   = $60                                           ; The 6502's stack pointer a run may begin at, at least

.assert tmp2 = tmp + 2 && tmp3 = tmp + 4, error, "events.s: tmp, tmp2 and tmp3 aren't together"

.data
rd_n:       .byte       0                                   ; What's read: how many ...
tb_n:       .byte       0                                   ; The words' end in tb ...
rn:         .byte       TB_RUNS                             ;   and the runs'
last_n:     .word       $00FF                               ; The last number given (a word's, a timer's: $0100 on)
ev_next:    .word       EV_OWN                              ; event:'s next

.bss
tb:         .res        256
qt:         .res        256
qh:         .res        1                                   ; The queue's first, and its end (the same: empty)
qn:         .res        1
tt:         .res        TT_MAX + 8                          ; (8 more: t_cut reads past its end)
tt_n:       .res        1                                   ; The timers' end
g:          .res        8                                   ; The event being given, as qt's
from:       .res        2                                   ; q_put's: error-event's
t:          .res        8                                   ; A timer, going in or taken out
xt:         .res        2                                   ; call's: the word
last:       .res        2                                   ; The tick count the times left are from ...
gone:       .res        2                                   ;   and the ticks since
stopped:    .res        1                                   ; <> 0: stop-events
broke:      .res        1                                   ; <> 0: a Ctrl-C is in the queue
hooked:     .res        1                                   ; <> 0: a note's asked for, note_xt ours ...
note_old:   .res        2                                   ;   and what it was
rd_id:      .res        RD_MAX                              ; What's read, as tb asks for it (src_list): each one's fileid,
rd_st:      .res        RD_MAX                              ;   its state, its server's count
rd_cnt:     .res        RD_MAX
rd_keep:    .res        RD_MAX                              ; (src_list's: still asked for)
rd_last:    .res        1                                   ; The one that had its turn last, and how many are left to try
rd_c:       .res        1
heard:      .res        1 + 2 * RD_MAX                      ; FD_WAIT's list
blind:      .res        1                                   ; (hear's: <> 0, one that can't be waited for)
round:      .res        1                                   ; The queue's end as this round began
busy:       .res        1                                   ; Bit 7: there's more in the queue (no waiting)
timer_was:  .res        1                                   ; <> 0: a timer had the last turn of the timers, keys, files
ev_buf:     .res        BUF_SIZE
.code

; ---- The names

            HEADER      "event:", 0
eventc:                                                     ; ( "name" -- ): name a constant, an event of its own
            lda         ev_next
            ldy         ev_next + 1
            PUSHAY
            inc         ev_next
            bne         :+
            inc         ev_next + 1
:
            jmp         constant

            HEADER      "keys", 0
keys:                                                       ; ( -- source ): the keys' (an address: like no other)
            CONSTCODE   tb

            HEADER      "ev-press", 0
evpress:
            CONSTCODE   EV_PRESS

            HEADER      "ev-ready", 0
evready:
            CONSTCODE   EV_READY

            HEADER      "ev-buf", 0
evbuf:                                                      ; ( -- c-addr ): where a file's bytes are, in its word
            CONSTCODE   ev_buf

            HEADER      "ev-note", 0
evnote:
            CONSTCODE   EV_NOTE

            HEADER      "ev-error", 0
everror:
            CONSTCODE   EV_ERROR

            HEADER      "ev-time", 0
evtime:
            CONSTCODE   EV_TIME

            HEADER      "error-event", 0
errorevent:                                                 ; ( -- event ): in an ev-error's word, the event whose
            lda         g + 6                               ;   word it was that THREW
            ldy         g + 7
            PUSHAY
            rts

; ---- What's asked for

            HEADER      "on-event", 0
onevent:                                                    ; ( xt source event -- )
            jsr         take_se
            ldy         tb_n
            cpy         #TB_MAX
            bcs         full
            jsr         new_number
            sta         tb + TB_ID + 1,y
            lda         last_n
            sta         tb + TB_ID,y
            lda         dlo,x
            sta         tb + TB_XT,y
            lda         dhi,x
            sta         tb + TB_XT + 1,y
            inx
            jsr         put_se
            tya
            clc
            adc         #8
            sta         tb_n
            jsr         hook
            lda         tmp                                 ; (A file that had ended: read again)
            cmp         #EV_READY
            bne         @done
            ldy         rd_n
@file:
            dey
            bmi         @done
            lda         rd_id,y
            cmp         tmp2
            bne         @file
            lda         #0
            sta         rd_st,y
@done:
            rts

full:
            lda         #E_NOMEM
            jmp         throw_os

            HEADER      "off-event", 0
offevent:                                                   ; ( source event -- )
            jsr         take_se
            phx
            ldy         #0
            ldx         #0                                  ; (The ones kept, moved down)
@rec:
            cpy         tb_n
            bcs         @end
            jsr         same_ev
            bne         @keep
            jsr         same_src
            bne         @keep
            jsr         y_8
            bra         @rec
@keep:
            lda         #8
            sta         cnt
:
            lda         tb,y
            sta         tb,x
            iny
            inx
            dec         cnt
            bne         :-
            bra         @rec
@end:
            stx         tb_n
            plx
            jmp         hook

            HEADER      "clear-events", 0
clearevents:                                                ; ( -- )
            stz         tb_n
            stz         qh
            stz         qn
            stz         tt_n
            stz         broke
            jmp         hook

            HEADER      "stop-events", 0
stopevents:                                                 ; ( -- )
            lda         #1
            sta         stopped
            rts

; ( source event -- ): tmp the event, tmp2 the source
take_se:
            lda         dlo,x
            sta         tmp
            lda         dhi,x
            sta         tmp + 1
            lda         dlo + 1,x
            sta         tmp2
            lda         dhi + 1,x
            sta         tmp2 + 1
            inx
            inx
            rts

; They're put in tb at .Y
put_se:
            lda         tmp
            sta         tb + TB_EV,y
            lda         tmp + 1
            sta         tb + TB_EV + 1,y
            lda         tmp2
            sta         tb + TB_SRC,y
            lda         tmp2 + 1
            sta         tb + TB_SRC + 1,y
            rts

; Is tb's at .Y for event tmp?  For source tmp2 itself?  OUT: Z = 1 yes
same_ev:
            lda         tb + TB_EV,y
            cmp         tmp
            bne         :+
            lda         tb + TB_EV + 1,y
            cmp         tmp + 1
:
            rts
same_src:
            lda         tb + TB_SRC,y
            cmp         tmp2
            bne         :+
            lda         tb + TB_SRC + 1,y
            cmp         tmp2 + 1
:
            rts

; Does tb's at .Y take event tmp from source tmp2 (its own, or any)?  OUT: Z = 1 yes
takes:
            jsr         same_ev
            bne         :+
            jsr         same_src
            beq         :+
            lda         tb + TB_SRC,y
            and         tb + TB_SRC + 1,y
            cmp         #$FF
:
            rts

y_8:
            tya
            clc
            adc         #8
            tay
            rts

; A number no word or timer has: last_n, .A its high byte (never 0).  Keeps .Y
new_number:
            inc         last_n
            bne         :+
            inc         last_n + 1
            bne         :+
            inc         last_n + 1
:
            lda         last_n + 1
            rts

; Is event tmp from source tmp2 asked for, by a word or a wait?  OUT: C = 0 yes.  Keeps .X, tmp, tmp2, tmp3
asked:
            ldy         #0
@word:
            cpy         tb_n
            bcs         @runs
            jsr         takes
            beq         @yes
            jsr         y_8
            bra         @word
@runs:
            ldy         #TB_RUNS
@run:
            cpy         rn
            bcs         @no
            lda         tb + TB_FLAGS,y
            and         #RUN_WAIT
            beq         :+
            jsr         takes
            beq         @yes
:
            jsr         y_8
            bra         @run
@yes:
            clc
@no:
            rts

; ---- Notes: while one's asked for, on-note's word is ours (note_xt), and the program's own (note_old) has those that
; aren't.  The core calls it at the next word interpreted or loop step; a run's loop does, too

; As what's asked for has changed.  Keeps .X, tmp, tmp2
hook:
            jsr         src_list
            ldy         #0
@word:
            cpy         tb_n
            bcs         @runs
            jsr         note_ev
            beq         @want
            jsr         y_8
            bra         @word
@runs:
            ldy         #TB_RUNS
@run:
            cpy         rn
            bcs         @none
            jsr         note_ev
            beq         @want
            jsr         y_8
            bra         @run
@want:
            lda         hooked
            bne         @done
            inc         hooked
            lda         note_xt
            sta         note_old
            lda         note_xt + 1
            sta         note_old + 1
            lda         #<take_note
            sta         note_xt
            lda         #>take_note
            sta         note_xt + 1
@done:
            rts
@none:
            lda         hooked
            beq         @done
            stz         hooked
            lda         note_xt                             ; (Unless the program has called on-note since)
            cmp         #<take_note
            bne         @done
            lda         note_xt + 1
            cmp         #>take_note
            bne         @done
            lda         note_old
            sta         note_xt
            lda         note_old + 1
            sta         note_xt + 1
            rts
note_ev:                                                    ; (Is tb's at .Y for ev-note?  Z = 1 yes)
            lda         tb + TB_EV,y
            eor         #EV_NOTE
            ora         tb + TB_EV + 1,y
            rts

take_note:                                                  ; ( n -- flag ): on-note's word
            lda         dlo,x
            jsr         note_se
            bcs         @old
            jsr         q_put0
            jmp         true_tos
@old:
            lda         note_old + 1
            beq         :+
            jmp         (note_old)
:
            jmp         zero_tos

; tmp, tmp2 = ev-note, from note .A; tmp3 = 0.  OUT: C = 0: it's asked for
note_se:
            sta         tmp2
            stz         tmp2 + 1
            lda         #EV_NOTE
            sta         tmp
            stz         tmp + 1
            stz         tmp3
            stz         tmp3 + 1
            jmp         asked

; ---- What's happened

            HEADER      "signal", 0
signal:                                                     ; ( data source event -- )
            jsr         take_se
            lda         dlo,x
            sta         tmp3
            lda         dhi,x
            sta         tmp3 + 1
            inx
            jsr         q_put0
            bcc         :+
            jmp         full
:
            rts

; Event tmp from source tmp2, its data tmp3 (and from), at the queue's end.  OUT: C = 1, no room.  Keeps .X
q_put0:
            stz         from
            stz         from + 1
q_put:
            lda         qn
            tay
            clc
            adc         #8
            cmp         qh
            beq         @full
            sta         qn
            lda         tmp
            sta         qt,y
            lda         tmp + 1
            sta         qt + 1,y
            lda         tmp2
            sta         qt + 2,y
            lda         tmp2 + 1
            sta         qt + 3,y
            lda         tmp3
            sta         qt + 4,y
            lda         tmp3 + 1
            sta         qt + 5,y
            lda         from
            sta         qt + 6,y
            lda         from + 1
            sta         qt + 7,y
            clc
            rts
@full:
            sec
            rts

; Event g given: to the runs that wait for it, then to the words that ask for it now, in order, but one that another
; of them has just taken away.  Their numbers wait on the 6502's stack, the first on top, under them a 0
give:
            lda         g
            sta         tmp
            lda         g + 1
            sta         tmp + 1
            lda         g + 2
            sta         tmp2
            lda         g + 3
            sta         tmp2 + 1
            ldy         #TB_RUNS
@run:
            cpy         rn
            bcs         @words
            lda         tb + TB_FLAGS,y
            and         #RUN_WAIT
            beq         :+
            jsr         takes
            bne         :+
            lda         tb + TB_FLAGS,y
            eor         #RUN_WAIT | RUN_GOT
            sta         tb + TB_FLAGS,y
            lda         g + 4
            sta         tb + TB_SRC,y
            lda         g + 5
            sta         tb + TB_SRC + 1,y
:
            jsr         y_8
            bra         @run
@words:
            lda         #0
            pha
            ldy         tb_n
@word:
            tya
            beq         @call
            sec
            sbc         #8
            tay
            jsr         takes
            bne         @word
            lda         tb + TB_ID,y
            pha
            lda         tb + TB_ID + 1,y
            pha
            bra         @word
@call:
            pla
            beq         @done
            sta         tmp3 + 1
            pla
            sta         tmp3
            ldy         #0
@find:
            cpy         tb_n
            bcs         @call                               ; (Taken away)
            lda         tb + TB_ID,y
            cmp         tmp3
            bne         :+
            lda         tb + TB_ID + 1,y
            cmp         tmp3 + 1
            beq         @found
:
            jsr         y_8
            bra         @find
@found:
            lda         tb + TB_XT,y
            sta         xt
            lda         tb + TB_XT + 1,y
            sta         xt + 1
            sec
            jsr         call
            bra         @call
@done:
            rts

; The word xt called, given g's source and data if C = 1; g and the data stack's depth as they were after it.  Its
; THROW: signalled, if its source's ev-error is asked for, else THROWn again.  One not in the dictionary now: not called
call:
            php
            lda         xt + 1
            cmp         #$A0                                ; (The core's)
            bcs         @there
            lda         xt
            cmp         here
            lda         xt + 1
            sbc         here + 1
            bcc         @there
            plp
            rts
@there:
            plp
            txa
            pha
            ldy         #7
:
            lda         g,y
            pha
            dey
            bpl         :-
            bcc         :+
            lda         g + 2
            ldy         g + 3
            PUSHAY
            lda         g + 4
            ldy         g + 5
            PUSHAY
:
            lda         xt
            ldy         xt + 1
            PUSHAY
            jsr         catch
            lda         dlo,x
            sta         tmp3
            lda         dhi,x
            sta         tmp3 + 1
            ldy         #0
:
            pla
            sta         g,y
            iny
            cpy         #8
            bne         :-
            plx
            lda         tmp3
            ora         tmp3 + 1
            bne         :+
            rts
:
            lda         tmp3                                ; Its THROW, tmp3: Ctrl-C's is nobody's event
            cmp         #<-28
            bne         :+
            lda         tmp3 + 1
            cmp         #>-28
            beq         @throw
:
            lda         g                                   ; (An error in an error's word isn't another)
            eor         #EV_ERROR
            ora         g + 1
            beq         @throw
            lda         #EV_ERROR
            sta         tmp
            stz         tmp + 1
            lda         g + 2
            sta         tmp2
            lda         g + 3
            sta         tmp2 + 1
            jsr         asked
            bcs         @throw
            lda         g
            sta         from
            lda         g + 1
            sta         from + 1
            jsr         q_put
            bcs         @throw
            stz         err_noted                           ; (Its place isn't QUIT's to show)
            stz         throw_named
            rts
@throw:
            lda         tmp3
            ldy         tmp3 + 1
            PUSHAY
            jmp         throw

; ---- Time

            HEADER      "after", 0
after:                                                      ; ( xt ms -- timer )
            jsr         ms_ticks
            stz         t + TT_PER
            stz         t + TT_PER + 1
            bra         timer

            HEADER      "every", 0
every:                                                      ; ( xt ms -- timer )
            jsr         ms_ticks
            lda         tmp3
            ora         tmp3 + 1
            bne         :+
            inc         tmp3                                ; (A tick at least)
:
            lda         tmp3
            sta         t + TT_PER
            lda         tmp3 + 1
            sta         t + TT_PER + 1
timer:
            jsr         look
            lda         tmp3
            sta         t + TT_LEFT
            lda         tmp3 + 1
            sta         t + TT_LEFT + 1
            lda         dlo,x
            sta         t + TT_XT
            lda         dhi,x
            sta         t + TT_XT + 1
            jsr         new_number
            sta         t + TT_ID + 1
            sta         dhi,x
            lda         last_n
            sta         t + TT_ID
            sta         dlo,x
            jsr         t_put
            bcc         :+
            jmp         full
:
            rts

            HEADER      "cancel", 0
cancel:                                                     ; ( timer -- )
            ldy         #0
@timer:
            cpy         tt_n
            bcs         @done
            lda         tt + TT_ID,y
            cmp         dlo,x
            bne         :+
            lda         tt + TT_ID + 1,y
            cmp         dhi,x
            beq         @cut
:
            jsr         y_8
            bra         @timer
@cut:
            jsr         t_cut
@done:
            inx
            rts

; ( ms -- ): tmp3 = as many ticks as take that long at least
ms_ticks:
            lda         dlo,x
            sta         tmp3
            lda         dhi,x
            sta         tmp3 + 1
            inx
            lda         #0
            ldy         #16
@bit:
            asl         tmp3
            rol         tmp3 + 1
            rol         a
            cmp         #1000 / TICK_HZ
            bcc         :+
            sbc         #1000 / TICK_HZ
            inc         tmp3
:
            dey
            bne         @bit
            tay                                             ; (What's over: a tick more)
            beq         :+
            inc         tmp3
            bne         :+
            inc         tmp3 + 1
:
            rts

; Timer t put among them, after those that come before it or with it.  OUT: C = 1, no room.  Keeps .X
t_put:
            ldy         tt_n
            cpy         #TT_MAX
            bcs         @done
@before:
            tya
            beq         @here
            sec                                             ; (Later than t?  Then up it goes)
            lda         t + TT_LEFT
            sbc         tt + TT_LEFT - 8,y
            lda         t + TT_LEFT + 1
            sbc         tt + TT_LEFT + 1 - 8,y
            bvc         :+
            eor         #$80
:
            bpl         @here
            lda         #8
            sta         cnt
:
            dey
            lda         tt,y
            sta         tt + 8,y
            dec         cnt
            bne         :-
            bra         @before
@here:
            phx
            ldx         #0
:
            lda         t,x
            sta         tt,y
            iny
            inx
            cpx         #8
            bne         :-
            plx
            lda         tt_n
            clc
            adc         #8
            sta         tt_n
            clc
@done:
            rts

; The timer at .Y taken out
t_cut:
            cpy         tt_n
            bcs         :+
            lda         tt + 8,y
            sta         tt,y
            iny
            bra         t_cut
:
            lda         tt_n
            sec
            sbc         #8
            sta         tt_n
            rts

; The ticks since the last look taken off what's left of each timer, and of each run with a limit.  Keeps .X, tmp,
; tmp2, tmp3
look:
            stx         xsave
            jsr         TICKS
            sec
            tay
            sbc         last
            sta         gone
            txa
            sbc         last + 1
            sta         gone + 1
            sty         last
            stx         last + 1
            ldx         xsave
            lda         gone + 1                            ; (More than a signed number holds: more than any has left)
            bpl         :+
            lda         #$7F
            sta         gone + 1
:
            ora         gone
            beq         @done
            lda         #<tt
            sta         w3
            lda         #>tt
            sta         w3 + 1
            ldy         #TT_LEFT
@timer:
            cpy         tt_n
            bcs         @runs
            jsr         @less
            bra         @timer
@runs:
            lda         #<tb
            sta         w3
            lda         #>tb
            sta         w3 + 1
            ldy         #TB_RUNS
@run:
            cpy         rn
            bcs         @done
            lda         tb + TB_FLAGS,y                     ; (One without a limit has nothing left to take from)
            bpl         :+
            iny
            iny
            iny
            iny
            jsr         @less
            dey
            dey
            dey
            dey
            bra         @run
:
            jsr         y_8
            bra         @run
@done:
            rts

@less:                                                      ; ((w3),y less gone, $8000 at least; .Y on 8)
            sec
            lda         (w3),y
            sbc         gone
            sta         (w3),y
            iny
            lda         (w3),y
            sbc         gone + 1
            bvc         :+
            lda         #$80
:
            sta         (w3),y
            tya
            clc
            adc         #7
            tay
            rts

; ---- Running them

            HEADER      "run-events", 0
runevents:                                                  ; ( -- )
            lda         #0
            bra         run_a

            HEADER      "run-events-for", 0
runeventsfor:                                               ; ( ms -- )
            jsr         limit
run_a:
            stz         tmp
            stz         tmp + 1
            jsr         run_begin
            jmp         run

            HEADER      "await-event", 0
awaitevent:                                                 ; ( ms source event -- data true | 0 false )
            jsr         take_se
            jsr         limit
            ora         #RUN_WAIT
            jsr         run_begin
            jsr         run
            ldy         rn                                  ; (Its place in tb, still as it was)
            lda         tb + TB_FLAGS,y
            and         #RUN_GOT
            beq         @none
            lda         tb + TB_SRC,y
            pha
            lda         tb + TB_SRC + 1,y
            tay
            pla
            PUSHAY
            dex
            jmp         true_tos
@none:
            dex
            jsr         zero_tos
            dex
            jmp         zero_tos

; ( ms -- ): tmp3 = its ticks, .A = RUN_LIMIT; or .A = 0, no limit (ms true)
limit:
            lda         dlo,x
            and         dhi,x
            inc
            php
            jsr         ms_ticks
            plp
            beq         :+
            lda         #RUN_LIMIT
            rts
:
            lda         #0
            rts

; A run begun: .A its flags, tmp and tmp2 what it waits for, tmp3 its ticks.  Those left behind by a QUIT (begun at
; this depth of the 6502's stack, or a deeper one) are gone; the first there is starts with nothing stopped
run_begin:
            pha
            jsr         look
            stx         xsave
            tsx
            cpx         #STACK_MIN
            bcc         @deep
            stx         cnt
            ldx         xsave
@old:
            ldy         rn
            cpy         #TB_RUNS
            beq         @first
            lda         cnt
            cmp         tb + TB_S - 8,y
            bcc         @in
            tya
            sec
            sbc         #8
            sta         rn
            phy
            jsr         hook                                ; (It might have waited for a note, a file)
            ply
            bra         @old
@first:
            stz         stopped
@in:
            cpy         #<(TB_RUNS + 7 * 8)
            beq         @deep_x
            jsr         put_se
            lda         tmp3
            sta         tb + TB_LEFT,y
            lda         tmp3 + 1
            sta         tb + TB_LEFT + 1,y
            lda         cnt
            sta         tb + TB_S,y
            pla
            sta         tb + TB_FLAGS,y
            tya
            clc
            adc         #8
            sta         rn
            lda         tb + TB_FLAGS,y                     ; (Only a wait asks for something)
            and         #RUN_WAIT
            beq         :+
            jmp         hook
:
            rts
@deep:
            ldx         xsave
@deep_x:
            lda         #<-5
            jmp         throw_a

; The run begun last, to its end; its THROW its caller's
run:
            lda         #<steps
            ldy         #>steps
            PUSHAY
            jsr         catch
            lda         rn
            sec
            sbc         #8
            sta         rn
            tay
            lda         tb + TB_FLAGS,y
            and         #RUN_WAIT | RUN_GOT
            beq         :+
            jsr         hook
:
            jmp         throw

; ( -- ): one event after another, till it's over
steps:
            lda         stopped
            beq         :+
            rts
:
            ldy         rn
            lda         tb + TB_FLAGS - 8,y
            and         #RUN_GOT
            beq         :+
            rts
:
            bit         intr                                ; A note?
            bpl         @queue
            bvs         @break
            jsr         intr_check                          ; (take_note, or the program's on-note word, or the end)
            bra         @queue
@break:                                                     ; Ctrl-C: asked for, and none in the queue
            lda         broke
            bne         :+
            lda         #NOTE_INTERRUPT
            jsr         note_se
            bcs         :+
            jsr         q_put0
            bcc         @broke
:
            jmp         intr_throw
@broke:
            inc         broke
            lda         #$C0                                ; (Another note may wait behind it)
            trb         intr
            lda         note_pend
            beq         @queue
            lda         #$80
            tsb         intr
@queue:
            ldy         qh
            cpy         qn
            bne         :+
            jmp         @idle
:
            cpy         round                               ; (The round over, and a new tick: the others' turn)
            bne         @take
            lda         qn
            sta         round
            stx         xsave
            jsr         TICKS
            ldx         xsave
            cmp         last
            beq         @again
            lda         #$80
            sta         busy
            jsr         look
            stz         cnt
            jsr         hear
            bra         @others
@again:
            ldy         qh
@take:
            phx
            ldx         #0
:
            lda         qt,y
            sta         g,x
            iny
            inx
            cpx         #8
            bne         :-
            plx
            sty         qh
            lda         g                                   ; (Ctrl-C's: the next may wait in the queue)
            cmp         #EV_NOTE
            bne         @give
            lda         g + 2
            cmp         #NOTE_INTERRUPT
            bne         @give
            stz         broke
@give:
            jsr         give
@given:                                                     ; Its time over?
            ldy         rn
            lda         tb + TB_FLAGS - 8,y
            bpl         :+
            jsr         look
            jsr         left
            bcc         @over
:
            jmp         steps
@over:
            rts

@idle:                                                      ; Nothing signalled
            stz         busy
            sty         round
@others:                                                    ; A timer's turn, or a key's, a file's
            lda         timer_was
            bne         @read
            lda         tt_n
            beq         @read
            jsr         look
            jsr         due
            bcs         @timer
@read:
            stz         timer_was
            jsr         read_one
            bcc         :+
            jmp         @give
:
            jsr         flush
            jsr         look
            lda         #NAP
            sta         cnt
            lda         tt_n
            beq         @none
            jsr         due
            bcs         @timer
            bit         busy
            bmi         @more
            lda         tt + TT_LEFT + 1
            bne         @wait
            lda         tt + TT_LEFT
            cmp         #NAP
            bcs         @wait
            sta         cnt
            bra         @wait
@timer:
            inc         timer_was
            jsr         timed
            jmp         @given
@more:
            jmp         @again
@none:                                                      ; No timer: can anything come?
            bit         busy
            bmi         @more
            lda         hooked
            bne         @wait
            ldy         rd_n
:
            dey
            bmi         @end
            lda         rd_st,y
            cmp         #RD_END
            beq         :-
@wait:                                                      ; Asleep (cnt ticks at most) till something may have
            ldy         rn
            lda         tb + TB_FLAGS - 8,y
            bpl         :+
            jsr         left
            bcc         @end
            lda         tb + TB_LEFT + 1 - 8,y
            bne         :+
            lda         tb + TB_LEFT - 8,y
            cmp         cnt
            bcs         :+
            sta         cnt
:
            bit         intr                                ; (One that's just come: not slept over)
            bmi         :+
            jsr         hear
:
            jmp         steps
@end:
            rts

; Has the first timer's time come?  OUT: C = 1 yes.  (There is one)
due:
            lda         tt + TT_LEFT + 1
            bmi         @yes
            ora         tt + TT_LEFT
            beq         @yes
            clc
            rts
@yes:
            sec
            rts

; ---- What's read: the keys and the files.  Each is read (READ_NOW) till there's nothing there, then waited for with
; FD_WAIT, whose counts are from before the reads: what comes since ends the wait

; rd's list as tb asks for it now: those there already as they were, the new ones to be read.  Keeps .X, tmp, tmp2
src_list:
            phx
            ldx         rd_n
@clear:
            dex
            bmi         :+
            stz         rd_keep,x
            bra         @clear
:
            ldy         #0
@word:
            cpy         tb_n
            bcs         @runs
            jsr         @want
            jsr         y_8
            bra         @word
@runs:
            ldy         #TB_RUNS
@run:
            cpy         rn
            bcs         @cut
            lda         tb + TB_FLAGS,y
            and         #RUN_WAIT
            beq         :+
            jsr         @want
:
            jsr         y_8
            bra         @run
@cut:
            ldx         #0                                  ; (The rest moved down)
            ldy         #0
@each:
            cpx         rd_n
            bcs         @end
            lda         rd_keep,x
            beq         :+
            lda         rd_id,x
            sta         rd_id,y
            lda         rd_st,x
            sta         rd_st,y
            lda         rd_cnt,x
            sta         rd_cnt,y
            iny
:
            inx
            bra         @each
@end:
            sty         rd_n
            plx
@no:
            rts
@want:                                                      ; (tb's at .Y: one that's read?  Keeps .Y)
            lda         tb + TB_EV + 1,y
            bne         @no
            lda         tb + TB_EV,y
            cmp         #EV_PRESS
            beq         @press
            cmp         #EV_READY
            bne         @no
            lda         tb + TB_SRC + 1,y                   ; (Any file's: those there are)
            bne         @no
            lda         tb + TB_SRC,y
            bra         @have
@press:
            lda         tb + TB_SRC,y
            and         tb + TB_SRC + 1,y
            cmp         #$FF
            beq         @have
            lda         tb + TB_SRC,y
            cmp         #<tb
            bne         @no
            lda         tb + TB_SRC + 1,y
            cmp         #>tb
            bne         @no
            lda         #RD_KEYS
@have:
            ldx         rd_n
:
            dex
            bmi         @new
            cmp         rd_id,x
            bne         :-
            inc         rd_keep,x
            rts
@new:
            ldx         rd_n
            cpx         #RD_MAX
            bcs         @no
            sta         rd_id,x
            stz         rd_st,x
            stz         rd_cnt,x
            lda         #1
            sta         rd_keep,x
            inc         rd_n
            rts

; Something read, the next after the last one's first: its event g.  OUT: C = 1 yes.  Keeps .X
read_one:
            ldy         rd_n
            sty         rd_c
@each:
            dec         rd_c
            bmi         @none
            ldy         rd_last
            iny
            cpy         rd_n
            bcc         :+
            ldy         #0
:
            sty         rd_last
            lda         rd_st,y
            bne         @each
            lda         rd_id,y
            cmp         #RD_KEYS
            beq         @keys
            LDR         r0, ev_buf
            LDR         r1, BUF_SIZE
            lda         rd_id,y
            stx         xsave
            jsr         READ_NOW
            ldx         xsave
            bcs         @error
            cmp         #0
            beq         @end
@file:
            sta         g + 4
            stz         g + 5
            ldy         rd_last
            lda         rd_id,y
            sta         g + 2
            stz         g + 3
            lda         #EV_READY
            bra         @have
@error:
            cmp         #E_INTR                             ; (A note: read again, when it's been seen to)
            beq         @none
            cmp         #E_AGAIN
            beq         @dry
@end:
            ldy         rd_last
            lda         #RD_END
            sta         rd_st,y
            lda         #0
            bra         @file
@dry:
            ldy         rd_last
            lda         #RD_DRY
            sta         rd_st,y
            bra         @each
@none:
            clc
            rts
@keys:
            jsr         keyq
            lda         dlo,x
            inx
            tay
            beq         @dry
            jsr         key
            lda         dlo,x
            sta         g + 4
            stz         g + 5
            inx
            lda         #<tb
            sta         g + 2
            lda         #>tb
            sta         g + 3
            lda         #EV_PRESS
@have:
            sta         g
            stz         g + 1
            stz         g + 6
            stz         g + 7
            sec
            rts

; cnt ticks at most (0: only a look), till something has happened where any of rd's are: they're to be read again (what's
; happened may be another's: the read says).  Keeps .X
hear:
            stx         xsave
            stz         blind
            ldy         #0
            ldx         #0
@put:
            cpy         rd_n
            bcs         @go
            lda         rd_st,y
            cmp         #RD_END
            beq         @next
            lda         rd_id,y
            cmp         #RD_KEYS
            bne         :+
            lda         kq_fd
            bpl         :+
            inc         blind                               ; (No console to be had: a look each tick)
            bra         @next
:
            sta         heard + 1,x
            lda         rd_cnt,y
            sta         heard + 2,x
            inx
            inx
@next:
            iny
            bra         @put
@go:
            lda         blind
            beq         :+
            lda         cnt
            beq         :+
            lda         #1
            sta         cnt
:
            txa
            lsr
            sta         heard
            beq         @sleep
            LDR         r0, heard
            lda         cnt
            ldx         #0
            jsr         FD_WAIT
            bcc         @woken
            cmp         #E_INTR
            beq         @done
            inc         blind                               ; (More servers than it can wait for: the same)
            lda         cnt
            beq         @fresh
            lda         #1
            sta         cnt
@sleep:
            lda         cnt
            beq         @slept
            ldx         #0
            jsr         SLEEP
@slept:
            lda         blind
            beq         @done
            bra         @fresh
@woken:
            ora         blind
            beq         @done
@fresh:                                                     ; Their counts, and nobody dry
            ldy         #0
            ldx         #0
@each:
            cpy         rd_n
            bcs         @done
            lda         rd_st,y
            cmp         #RD_END
            beq         @skip
            lda         #0
            sta         rd_st,y
            lda         rd_id,y
            cmp         #RD_KEYS
            bne         :+
            lda         kq_fd
            bmi         @skip
:
            lda         heard + 2,x
            sta         rd_cnt,y
            inx
            inx
@skip:
            iny
            bra         @each
@done:
            ldx         xsave
            rts

; Has the run any of its time left?  OUT: C = 1 yes; .Y = rn
left:
            ldy         rn
            lda         tb + TB_LEFT + 1 - 8,y
            bmi         :+
            ora         tb + TB_LEFT - 8,y
            cmp         #1
            rts
:
            clc
            rts

; The first timer's word called: one that comes again put back first, its next turn from this one's time (or now, if
; that's past)
timed:
            ldy         #7
:
            lda         tt,y
            sta         t,y
            dey
            bpl         :-
            iny
            jsr         t_cut
            lda         t + TT_PER
            ora         t + TT_PER + 1
            beq         @once
            clc
            lda         t + TT_LEFT
            adc         t + TT_PER
            sta         t + TT_LEFT
            lda         t + TT_LEFT + 1
            adc         t + TT_PER + 1
            sta         t + TT_LEFT + 1
            bpl         :+
            stz         t + TT_LEFT
            stz         t + TT_LEFT + 1
:
            jsr         t_put
@once:
            lda         t + TT_XT
            sta         xt
            lda         t + TT_XT + 1
            sta         xt + 1
            lda         #EV_TIME
            sta         g
            stz         g + 1
            lda         t + TT_ID
            sta         g + 2
            lda         t + TT_ID + 1
            sta         g + 3
            clc
            jmp         call
