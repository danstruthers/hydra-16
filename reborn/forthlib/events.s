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
;   a note's number, ev-note          the note (1 Ctrl-C, 3 hangup, 16-31 a program's own; true: any).  One nobody's
;                                     asked for does what it always does (on-note's word, the program's, has it).  Ctrl-C
;                                     is an event only while the program waits: during a word it's THROW -28, and so is a
;                                     second while the first is still in the queue.  A note there's no room for is lost
; A word's THROW is signalled as its source's ev-error (a timer's: the timer), its data the code, if that's asked for
; (error-event: the event it was called for, ev-time a timer's); if not, or if it's -28, it's run-events' own.  What a
; word leaves on the stack is dropped.  One that's no longer in the dictionary (a MARKER's) isn't called.
;   Times are kept as what's left of each, less the ticks gone since they were last looked at, a 16-bit count: a
; program that doesn't look for 327 seconds finds its timers late, by their own time at most.

.include "forthlib.inc"

EV_PRESS    = 1                                             ; The events' numbers (2: ev-ready, to come) ...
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
NAP         = TICK_HZ                                       ; The most ticks to sleep at once
STACK_MIN   = $60                                           ; The 6502's stack pointer a run may begin at, at least

.assert tmp2 = tmp + 2 && tmp3 = tmp + 4, error, "events.s: tmp, tmp2 and tmp3 aren't together"

.data
heard:      .byte       1, 0, 0                             ; FD_WAIT's list: one file, KEY?'s, and its server's count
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
no_keys:    .res        1                                   ; Bit 7: no key's asked for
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
            jmp         hook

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

; As what's asked for has changed.  Keeps .X
hook:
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
            jmp         hook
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
            jsr         hook
            jmp         throw

; ( -- ): one event after another, till it's over
steps:
            lda         stopped
            bne         @over
            ldy         rn
            lda         tb + TB_FLAGS - 8,y
            and         #RUN_GOT
            bne         @over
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
            beq         @idle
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
            bpl         steps
            jsr         look
            jsr         left
            bcs         steps
@over:
            rts

@idle:                                                      ; Nothing signalled: a key?
            lda         #EV_PRESS
            sta         tmp
            stz         tmp + 1
            lda         #<tb
            sta         tmp2
            lda         #>tb
            sta         tmp2 + 1
            jsr         asked
            ror         no_keys
            bmi         @time
            jsr         keyq
            lda         dlo,x
            inx
            tay
            beq         @time
            jsr         key
            lda         dlo,x
            sta         g + 4
            stz         g + 5
            inx
            lda         #EV_PRESS
            sta         g
            stz         g + 1
            lda         #<tb
            sta         g + 2
            lda         #>tb
            sta         g + 3
            stz         g + 6
            stz         g + 7
            bra         @give

@time:                                                      ; A timer's time?
            jsr         flush
            jsr         look
            lda         #NAP
            sta         cnt
            lda         tt_n
            beq         @none
            lda         tt + TT_LEFT + 1
            bmi         @timer
            bne         @wait
            lda         tt + TT_LEFT
            beq         @timer
            cmp         #NAP
            bcs         @wait
            sta         cnt
            bra         @wait
@timer:
            jsr         timed
            bra         @given
@none:                                                      ; No timer: can anything come?
            bit         no_keys
            bpl         @wait
            lda         hooked
            beq         @over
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
            bmi         @awake
            stx         xsave
            bit         no_keys
            bmi         @sleep
            lda         kq_fd                               ; A key's asked for: or till something has happened at
            bmi         @blind                              ;   the console since this last looked (FD_WAIT: its
            sta         heard + 1                           ;   count is from before the look above, so a key since
            LDR         r0, heard                           ;   then isn't missed; and what's happened may be
            lda         cnt                                 ;   another's: the next look says)
            ldx         #0
            jsr         FD_WAIT
            bra         @woken
@blind:                                                     ; (No console to be had: a look each tick)
            lda         #1
            bra         :+
@sleep:
            lda         cnt
:
            ldx         #0
            jsr         SLEEP
@woken:
            ldx         xsave
@awake:
            jmp         steps
@end:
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
