; ****************************************************************************
; events.inc - the events' core (docs/design/plans/EVENTNATIVE.md), for /lib/hylang/events.hl, in hylang's second bank: what's signalled,
; whose turn it is, which handlers an event has, and the timers in their order.  The library calls the handlers itself, in hylang, as
; (events.next run value) tells it to, so no frame of the evaluator's is here, and pause, freeze and Ctrl-C know nothing of it.
;   A table (new-events' hash) has its state in a cell of 16 words (ER_*), and a run of it (events.run's hash) one of 8 (EU_*): each hangs on
; its hash's second word, which only a proxy uses, so the collector marks it, a program doesn't see it, and a hash made like it (a
; clone's, one thawed) has none: a new one's made for a table, and a run without one is over.  These cells, the queue's conses, the
; handlers' and the timers' lists' are changed in place: nobody else has them, but as (events.get table word) gives them.
;   Each built-in makes what cells it needs before it changes anything, so one that finds no room leaves all as it was.
;   Times are ticks, 30 bits, in two words of 15 as fixnums (bit 0 set, so two compare as they are): their low 16 bits the kernel's tick
; count's.  A timer is {high low again fire f id}: when, how long till it comes again ({high . low}, or NIL), and what events.next
; gives.  An event is {source data event default}; a handler {f}'s source and f, {source f}, in its event's list, {event handler ...}.

ER_ON           = 0             ; (A table's words) The handlers: a list for each event
ER_QUEUE        = 1             ; What's signalled, in order, and its last cons (NIL: to be looked for)
ER_LAST         = 2
ER_NOW          = 3             ; This round's, still to be given
ER_TIMERS       = 4             ; The timers, the soonest first
ER_LO           = 5             ; The time when it was last looked at: its ticks, and the clock's seconds then (15 bits)
ER_HI           = 6
ER_SEC          = 7
ER_BUSY         = 8             ; T: a round's been given with nothing waited for since
ER_STOP         = 9             ; T: stopped
ER_TICK         = 10            ; The tick of the last look, between two rounds, at what's to be read
ER_SOURCES      = 11            ; What's asked for that's to be read (:keys, streams), and the notes that are
ER_ASKED        = 12
ER_CHANGES      = 13            ; How often a handler's been put on or taken away
ER_READY        = 14            ; The events of what the last look found, still to be given
ER_LOOK         = 15            ; What looks, and waits: (f run ticks)

EU_TABLE        = 0             ; (A run's) Its table
EU_LEFT         = 1             ; The event's handlers still to be looked at, and the event (NIL: none)
EU_EVENT        = 2
EU_FLAGS        = 3             ; EF_*
EU_CHANGES      = 4             ; ER_CHANGES, as the event began
EU_LO           = 5             ; When it's to end (EF_LIMIT)
EU_HI           = 6

EF_ANY          = $02           ; The event has had a handler
EF_MORE         = $04           ;   one whose value was T: its default too
EF_LIMIT        = $08           ; It ends at a time
EF_STEP         = $10           ;   but for its first step
EF_LOOKED       = $20           ; Between two rounds (or with a timer due): what's to be read has been looked at ...
EF_TIMED        = $40           ;   and the timers
EN_MOST         = 16000         ; (Ticks waited at most: the tick count turns over in 65536; and with a note asked for, as one
EN_MOSTN        = 200           ;   just before the wait doesn't end it)
EN_LOOKS        = 4             ; (Ticks between two looks, while there's always something signalled)
EN_TURN         = 656                                       ; (A turn of the tick count, in half seconds)

; (Its scratch: lists.inc's; and VR0-VR7, which are the reader's and the walks', and no built-in of this bank's: they're roots, so what's there
;  while a cell's made is a value, or a time, odd as a fixnum is)
en_r            = l_scope       ; The table's words' cell, and the run's
en_u            = l_scope2
en_s            = l_from        ; An event's source, and its name
en_e            = l_to
.assert en_e = en_s + 2, lderror, "events.inc: en_same's two"
en_only         = l_found                                   ; <> 0: that one's an atom, equal to itself alone (and en_e's, 2 after)
.assert l_pb = l_found + 2, lderror, "events.inc: en_only's two"
en_c            = VR1           ; A cons, the one before it, and what it has
en_p            = l_step
en_n            = VR0
en_h            = VR2        ; A handler
en_lo           = VR6         ; Now
en_hi           = VR5
en_dl           = VR3       ; A time to come, and a time between two
en_dh           = VR4
en_nl           = l_lb
en_nh           = VR7
en_fl           = l_i           ; The run's flags

.segment "CODE2"

; .A, .X = the table's word .Y, the run's; and .A, .X put there
en_rget:
            lda         en_r
            ldx         en_r + 1
            jmp         cell_get
en_uget:
            lda         en_u
            ldx         en_u + 1
            jmp         cell_get
en_rclear:
            lda         #0
            tax
en_rput:
            pha
            MOVW        hv, en_r
            pla
            jmp         cell_set
en_uput:
            pha
            MOVW        hv, en_u
            pla
            jmp         cell_set

; .A, .X = what hangs on the hash .A, .X (NIL: nothing).  OUT: C = 1 if it isn't a hash
en_behind:
            pha
            jsr         kind_of
            cmp         #PK_HASH
            bne         @not
            pla
            ldy         #H_REAL
            jsr         cell_get
            clc
            rts
@not:
            pla
            sec
            rts

; en_r = the cell of the table argument 0, or .A, .X; made, if it has none.  One that isn't a table, or no room: back to who called the
; built-in, not here
en_table0:
            jsr         l_arg0
            lda         ex
            ldx         ex + 1
en_table:
            sta         et
            stx         et + 1
            jsr         en_behind
            bcs         @not
            sta         en_r
            stx         en_r + 1
            cpx         #IMM_PAGES
            bcc         @make
            lda         pk,x
            cmp         #PK_FRAME32
            bne         @not
            rts
@make:
            lda         #PK_FRAME32
            jsr         cell_alloc
            bcs         @nomem
            MOVW        en_r, hv
            ldx         #en_zeros_n - 1                     ; (Its numbers 0)
            lda         #<FIX(0)
@zero:
            ldy         en_zeros,x
            sta         (hp),y
            dex
            bpl         @zero
            MOVW        hv, et
            lda         en_r
            ldx         en_r + 1
            ldy         #H_REAL
            jmp         cell_set
@not:
            pla
            pla
            LDAX        s_entable
            jmp         l_error
@nomem:
            pla
            pla
            sec
            rts

; eu = a cons of ex (en_consx), or .A, .X, and eu.  OUT: C = 1 if there's no room
en_consx:
            lda         ex
            ldx         ex + 1
en_cons:
            sta         et
            stx         et + 1
            lda         #PK_QCONS
            jsr         make2
            bcs         :+
            MOVW        eu, hv
:
            rts

; .A, .X = the cdr of en_c; en_n on by one (.Z: at its end; .A, .X as they're l_car's)
en_cdr:
            lda         en_c
            ldx         en_c + 1
            jmp         l_cdr
en_nnext:
            lda         en_n
            ldx         en_n + 1
            jsr         l_cdr
            sta         en_n
            stx         en_n + 1
            cpx         #0
            rts

; ---- What's kept

; (events.get table word): a table's word (a run's table, given one); (events.set table word x): x there (a list, its conses).  The library's own
bl_enget:
            jsr         l_arg0
            lda         ex
            ldx         ex + 1
            jsr         en_behind
            bcs         @table
            ldy         pk,x
            cpy         #PK_FRAME16
            bne         @table
            ldy         #EU_TABLE                           ; (A run's: its table)
            jsr         cell_get
            bra         @is
@table:
            jsr         en_table0
            jsr         en_word
            jsr         en_rget
@is:
            sta         ex
            stx         ex + 1
            clc
            rts
bl_enset:
            jsr         en_table0
            jsr         en_word
            phy
            jsr         l_arg2
            lda         ex
            ldx         ex + 1
            jsr         q_conses
            bcc         :+
            lda         ex
            ldx         ex + 1
:
            ply
            jsr         en_rput
            cpy         #ER_ON                               ; (Other handlers: those of an event being given are looked for again)
            bne         :+
            jsr         en_changed
:
            cpy         #ER_QUEUE
            bne         en_nil
            ldy         #ER_LAST
            jsr         en_rclear
en_nil:
            stz         ex
            stz         ex + 1
            clc
            rts

; .Y = the word the argument 1 says
en_word:
            ldy         #2
            lda         (argp),y
            lsr
            and         #$0F
            tay
            rts

; ---- What's signalled

; (events.signal table source event [data [default]]): at the queue's end
bl_ensignal:
            jsr         en_table0
            stz         eu
            stz         eu + 1
            lda         cn
            cmp         #5
            bcc         @event
            ldy         #8
            jsr         l_arg
            lda         ex
            ora         ex + 1
            beq         @event
            jsr         en_consx
            bcc         * + 5
            jmp         @rts
@event:
            ldy         #4
            jsr         l_arg
            jsr         en_consx
            bcs         @rts
            stz         ex
            stz         ex + 1
            lda         cn
            cmp         #4
            bcc         :+
            ldy         #6
            jsr         l_arg
:
            jsr         en_consx
            bcs         @rts
            jsr         l_arg1
            jsr         en_consx
            bcs         @rts
            lda         eu
            ldx         eu + 1
            stz         eu
            stz         eu + 1
            jsr         en_cons
            bcs         @rts
            ldy         #ER_QUEUE
            jsr         en_rget
            sta         en_c
            stx         en_c + 1
            txa
            bne         @end
            ldy         #ER_QUEUE                           ; (The first)
            jsr         @put
            bra         @last
@end:
            ldy         #ER_LAST
            jsr         en_rget
            cpx         #0
            bne         @link
@look:
            lda         en_c                                ; (Its last: looked for)
            ldx         en_c + 1
            jsr         l_cdr
            cpx         #0
            beq         @found
            sta         en_c
            stx         en_c + 1
            bra         @look
@found:
            lda         en_c
            ldx         en_c + 1
@link:
            sta         hv
            stx         hv + 1
            lda         eu
            ldx         eu + 1
            ldy         #1
            jsr         cell_set
@last:
            ldy         #ER_LAST
            jsr         @put
            jmp         en_nil
@put:
            lda         eu
            ldx         eu + 1
            jmp         en_rput
@rts:
            rts

; ---- The handlers

; Is .A, .X the event's source (.Y = 0: en_s), or its name (.Y = 2: en_e)?  OUT: C = 1 if they're equal.  An atom is itself alone, and so
; are two small numbers: only what's left is compared
en_same:
            cmp         en_s,y
            bne         @other
            pha
            txa
            cmp         en_s + 1,y
            beq         @same
            pla
@other:
            sta         q_a
            lda         en_only,y
            bne         @no
            lda         q_a
            stx         q_a + 1
            jsr         kind_of
            sta         en_nl
            lda         en_s,y
            sta         q_b
            ldx         en_s + 1,y
            stx         q_b + 1
            jsr         kind_of
            cmp         en_nl
            bne         @compare
            cmp         #PK_FIXNUM
            beq         @no
@compare:
            jmp         q_equal
@same:
            pla
            sec
            rts
@no:
            clc
            rts

; .A, .X = the event's source (.Y = 0), or its name (.Y = 2)
en_is:
            sta         en_s,y
            pha
            txa
            sta         en_s + 1,y
            pla
            jsr         kind_of
            eor         #PK_ATOM
            beq         :+
            lda         #$FF
:
            eor         #$FF
            sta         en_only,y
            rts

; The handlers of the event en_e.  OUT: C = 1: en_n its list ({event handler ...}), en_c the cons that has it, en_p the one before (0:
; none); C = 0 if there are none
en_find:
            stz         en_p + 1
            ldy         #ER_ON
            jsr         en_rget
@item:
            sta         en_c
            stx         en_c + 1
            txa
            beq         @none
            lda         en_c
            jsr         l_car
            jsr         q_conses                            ; (One written in a function has its scope)
            sta         en_n
            stx         en_n + 1
            jsr         l_car
            ldy         #2
            jsr         en_same
            bcs         @rts
            MOVW        en_p, en_c
            jsr         en_cdr
            bra         @item
@none:
            clc
@rts:
            rts

; en_s, en_e = the arguments 1 and 2: a source, an event
en_args:
            jsr         l_arg1
            jsr         @ex
            jsr         l_arg2
            ldy         #2
            bra         @is
@ex:
            ldy         #0
@is:
            lda         ex
            ldx         ex + 1
            jmp         en_is

; One more change
en_changed:
            ldy         #ER_CHANGES
            jsr         en_rget
            clc
            adc         #2
            bcc         :+
            inx
:
            jmp         en_rput

; (events.with table source event f): f put on, after the event's others: its handler, {source f}, which is itself alone
bl_enwith:
            jsr         en_table0
            jsr         en_args
            stz         eu
            stz         eu + 1
            ldy         #6
            jsr         l_arg
            jsr         en_consx
            bcc         * + 5
            jmp         @rts
            jsr         l_arg1
            jsr         en_consx
            bcc         * + 5
            jmp         @rts
            MOVW        ex, eu
            jsr         en_find
            bcc         @new
            jsr         lb_begin                            ; (Its list made again, with one more: what's being given has the old)
@item:
            lda         en_n
            ldx         en_n + 1
            jsr         l_car
            sta         et
            stx         et + 1
            jsr         lb_add
            bcs         @rts
            jsr         en_nnext
            bne         @item
            MOVW        et, ex
            jsr         lb_add
            bcs         @rts
            jsr         en_relist
            bra         @done
@new:
            stz         eu
            stz         eu + 1
            jsr         en_consx
            bcs         @rts
            lda         en_e
            ldx         en_e + 1
            jsr         en_cons
            bcs         @rts
            MOVW        cf, eu
            ldy         #ER_ON
            jsr         en_rget
            sta         eu
            stx         eu + 1
            lda         cf
            ldx         cf + 1
            jsr         en_cons
            bcs         @rts
            lda         eu
            ldx         eu + 1
            ldy         #ER_ON
            jsr         en_rput
@done:
            jsr         en_changed
            clc
@rts:
            rts

; cf, a list, in en_c's cons
en_relist:
            MOVW        hv, en_c
            lda         cf
            ldx         cf + 1
            ldy         #0
            jmp         cell_set

; .A, .X after en_p's cons; or, there being none, the table's word .Y
en_after:
            pha
            lda         en_p + 1
            bne         :+
            pla
            jmp         en_rput
:
            sta         hv + 1
            lda         en_p
            sta         hv
            pla
            ldy         #1
            jmp         cell_set

; (events.without table source event which): the event's handlers for that source taken away: all (which NIL), those of a function, or one
; (what events.with gave)
bl_enwithout:
            jsr         en_table0
            jsr         en_args
            jsr         en_find
            bcs         :+
            jmp         en_nil
:
            jsr         lb_begin
@next:
            jsr         en_nnext
            beq         @made
            lda         en_n
            jsr         l_car
            sta         en_h
            stx         en_h + 1
            jsr         l_car
            ldy         #0
            jsr         en_same
            bcc         @keep
            ldy         #6
            jsr         l_arg                               ; (ex: which)
            ldx         ex + 1
            lda         ex
            bne         :+
            txa
            beq         @next
            lda         ex
:
            cmp         en_h
            bne         :+
            cpx         en_h + 1
            beq         @next
:
            sta         q_b
            stx         q_b + 1
            jsr         list_kind
            cmp         #0
            bne         @keep                               ; (Another handler)
            lda         en_h
            ldx         en_h + 1
            jsr         l_cdr
            jsr         l_car
            sta         q_a
            stx         q_a + 1
            jsr         q_equal
            bcs         @next
@keep:
            MOVW        et, en_h
            jsr         lb_add
            bcc         @next
            rts
@made:
            lda         cf + 1
            beq         @none
            MOVW        eu, cf
            lda         en_e
            ldx         en_e + 1
            jsr         en_cons
            bcs         @rts
            MOVW        cf, eu
            jsr         en_relist
            bra         @done
@none:
            lda         en_c                                ; (No handler left: nor its list)
            ldx         en_c + 1
            jsr         l_cdr
            ldy         #ER_ON
            jsr         en_after
@done:
            jsr         en_changed
            jmp         en_nil
@rts:
            rts

; ---- Time

; en_hi, en_lo = now
en_clock:
            jsr         TICKS
            asl
            ora         #1
            sta         en_lo
            txa
            rol
            sta         en_lo + 1
            lda         #0
            rol
            asl
            sta         en_nl                               ; (The count's bit 15, its place in en_hi)
            ldy         #ER_LO
            jsr         en_rget
            sta         en_dl
            stx         en_dl + 1
            iny
            jsr         en_rget
            sta         en_dh
            stx         en_dh + 1
            stx         en_hi + 1
            and         #$FD
            ora         en_nl
            sta         en_hi
            jsr         en_past
            bcs         @turns
            lda         #4                                  ; (The count's turned over)
            jsr         en_later
; (A gap longer than a turn, 327.68 s: the clock's seconds say how many.  In half seconds: those gone by, a half turn's more, less the
; count's own, 128 ticks for each, near enough for a gap of 9 hours)
@turns:
            jsr         TIME
            lda         r0
            asl
            ora         #1
            sta         nc
            lda         r0 + 1
            rol
            sta         nc + 1
            ldy         #ER_SEC
            jsr         en_rget
            sta         nd
            stx         nd + 1
            lda         nc
            ldx         nc + 1
            jsr         en_rput
            sec
            lda         nc
            sbc         nd
            tax
            lda         nc + 1
            sbc         nd + 1
            tay
            sec
            lda         en_lo
            sbc         en_dl
            lda         en_lo + 1
            sbc         en_dl + 1
            sta         nc
            lda         en_hi
            sbc         en_dh
            lsr
            sta         nc + 1
            clc
            txa
            adc         #<EN_TURN / 2
            tax
            tya
            adc         #>EN_TURN / 2
            tay
            sec
            txa
            sbc         nc
            tax
            tya
            sbc         nc + 1
@turn:
            cpx         #<EN_TURN
            sbc         #>EN_TURN
            bcc         @on
            pha
            txa
            sbc         #<EN_TURN
            tax
            lda         #4
            jsr         en_later
            pla
            bra         @turn
@on:
            lda         en_lo
            ldx         en_lo + 1
            ldy         #ER_LO
            jsr         en_rput
            lda         en_hi
            ldx         en_hi + 1
            iny
            jmp         en_rput
en_later:
            clc
            adc         en_hi
            sta         en_hi
            bcc         :+
            inc         en_hi + 1
:
            rts

; C = 1 if now's at en_dh, en_dl, or past it
en_past:
            lda         en_lo
            cmp         en_dl
            lda         en_lo + 1
            sbc         en_dl + 1
            lda         en_hi
            sbc         en_dh
            lda         en_hi + 1
            sbc         en_dh + 1
            rts

; en_nh, en_nl = the ticks in the arguments at .Y (high, low: 14 bits each)
en_ticks:
            lda         (argp),y
            sta         en_nh
            iny
            lda         (argp),y
            lsr
            sta         en_nh + 1
            ror         en_nh
            iny
            lda         (argp),y
            sta         en_nl
            iny
            lda         en_nh                               ; (The high part's lowest bit is the low one's highest)
            lsr
            lda         #0
            ror
            ora         (argp),y
            sta         en_nl + 1
            lda         en_nh
            ora         #1
            sta         en_nh
            rts

; en_dh, en_dl = now, and so many ticks (en_nh, en_nl); or that time, and so many (en_add)
en_then:
            MOVW        en_dl, en_lo
            MOVW        en_dh, en_hi
en_add:
            lda         en_nl
            dec         a
            clc
            adc         en_dl
            sta         en_dl
            lda         en_nl + 1
            adc         en_dl + 1
            sta         en_dl + 1
            lda         en_nh
            bcs         :+                                  ; (A tick of the high part is 2; and + 1 with the carry)
            dec         a
:
            adc         en_dh
            sta         en_dh
            lda         en_nh + 1
            adc         en_dh + 1
            sta         en_dh + 1
            rts

; en_dh, en_dl = the time of the timer .A, .X.  OUT: .A, .X = its third cons
en_when:
            pha
            phx
            jsr         l_car
            sta         en_dh
            stx         en_dh + 1
            plx
            pla
            jsr         l_cdr
            pha
            phx
            jsr         l_car
            sta         en_dl
            stx         en_dl + 1
            plx
            pla
            jmp         l_cdr

; (events.time table high low again what...): a timer, so many ticks from now (high * 16384 + low): what events.next gives for it
bl_entime:
            jsr         en_table0
            jsr         en_clock
            ldy         #2
            jsr         en_ticks
            jsr         en_then
            stz         cf
            stz         cf + 1
            ldy         #6
            jsr         l_arg
            lda         ex
            ora         ex + 1
            beq         :+
            MOVW        eu, en_nl
            lda         en_nh
            ldx         en_nh + 1
            jsr         en_cons
            bcs         @rts
            MOVW        cf, eu
:
            stz         eu
            stz         eu + 1
            lda         cn
            asl
            tay
@arg:
            dey
            dey
            phy
            jsr         l_arg
            jsr         en_consx
            ply
            bcs         @rts
            cpy         #10
            bcs         @arg
            lda         cf
            ldx         cf + 1
            jsr         en_cons
            bcs         @rts
            jsr         en_insert
            bcs         @rts
            jmp         en_nil
@rts:
            rts

; A timer of en_dh, en_dl and eu (its third cons) put in its place: after those as soon.  OUT: C = 1 if there's no room
en_insert:
            lda         en_dl
            ldx         en_dl + 1
            jsr         en_cons
            bcc         * + 5
            jmp         @rts
            lda         en_dh
            ldx         en_dh + 1
            jsr         en_cons
            bcc         * + 5
            jmp         @rts
            lda         eu
            ldx         eu + 1
            jsr         en_cons                             ; (Its cons in the timers' list, its rest put below)
            bcc         * + 5
            jmp         @rts
            MOVW        en_nl, en_dl                        ; (Its time)
            MOVW        en_nh, en_dh
            stz         en_p + 1
            ldy         #ER_TIMERS
            jsr         en_rget
@item:
            sta         en_c
            stx         en_c + 1
            txa
            beq         @here
            lda         en_c
            jsr         l_car
            jsr         en_when
            lda         en_nl
            cmp         en_dl
            lda         en_nl + 1
            sbc         en_dl + 1
            lda         en_nh
            sbc         en_dh
            lda         en_nh + 1
            sbc         en_dh + 1
            bcc         @here                               ; (That one's later)
            MOVW        en_p, en_c
            jsr         en_cdr
            bra         @item
@here:
            MOVW        hv, eu
            lda         en_c
            ldx         en_c + 1
            ldy         #1
            jsr         cell_set
            lda         eu
            ldx         eu + 1
            ldy         #ER_TIMERS
            jsr         en_after
            clc
@rts:
            rts

; ---- A run

; (events.run table look [high low]): a run of a table begun, for so many ticks at most: what events.next goes on with
bl_enrun:
            jsr         en_table0
            ldy         #ER_BUSY
            jsr         en_rclear
            ldy         #ER_STOP
            jsr         en_rclear
            ldy         #ER_READY
            jsr         en_rclear
            jsr         l_arg1
            lda         ex
            ldx         ex + 1
            ldy         #ER_LOOK
            jsr         en_rput
            lda         #1
            sta         en_fl
            lda         cn
            cmp         #4
            bcc         :+
            jsr         en_clock
            ldy         #4
            jsr         en_ticks
            jsr         en_then
            lda         #1 | EF_LIMIT
            sta         en_fl
:
            lda         #PK_FRAME16
            jsr         cell_alloc
            bcs         @rts
            MOVW        cf, hv
            MOVW        en_u, hv
            jsr         l_arg0
            lda         ex
            ldx         ex + 1
            ldy         #EU_TABLE
            jsr         en_uput
            jsr         en_flags
            lda         en_fl
            and         #EF_LIMIT
            beq         :+
            lda         en_dl
            ldx         en_dl + 1
            ldy         #EU_LO
            jsr         en_uput
            lda         en_dh
            ldx         en_dh + 1
            iny
            jsr         en_uput
:
            lda         #PK_HASH
            jsr         cell_alloc
            bcs         @rts
            ldy         #2 * H_COUNT
            lda         #<FIX(0)
            sta         (hp),y
            MOVW        ex, hv
            lda         cf
            ldx         cf + 1
            ldy         #H_REAL
            jsr         cell_set
            clc
@rts:
            rts

; The run's flags put back
en_flags:
            lda         en_fl
            ldx         #0
            ldy         #EU_FLAGS
            jmp         en_uput

; The first of the table's list .Y taken off it: cr.  OUT: C = 0 if there's none
en_pop:
            jsr         en_rget
            sta         en_c
            stx         en_c + 1
            txa
            beq         @none
            lda         en_c
            jsr         l_car
            sta         cr
            stx         cr + 1
            jsr         en_cdr
            jsr         en_rput
            sec
            rts
@none:
            clc
            rts

; (events.next run value): what's to be called now, {f source data event ...}, for (f source data); value is what the last one gave (NIL at
; first).  NIL: the run's over
bl_ennext:
            jsr         l_arg0
            lda         ex
            ldx         ex + 1
            jsr         en_behind
            bcs         @over
            ldy         pk,x
            cpy         #PK_FRAME16
            beq         :+
@over:
            jmp         en_nil
:
            sta         en_u
            stx         en_u + 1
            ldy         #EU_TABLE
            jsr         en_uget
            jsr         en_table
            ldy         #EU_FLAGS
            jsr         en_uget
            sta         en_fl
            ldy         #EU_LEFT
            jsr         en_uget
            sta         cf
            stx         cf + 1
            iny
            jsr         en_uget
            sta         cr
            stx         cr + 1
            txa
            bne         :+
            jmp         @next
:
            ldy         #2                                  ; (A handler's value: T?)
            lda         (argp),y
            cmp         #<T_VAL
            bne         :+
            iny
            lda         (argp),y
            bne         :+
            lda         en_fl
            ora         #EF_MORE
            sta         en_fl
:
            lda         cr
            ldx         cr + 1
            jsr         l_car
            ldy         #0
            jsr         en_is
; The event cr's next handler, of those left (cf)
@handler:
            lda         cf
            ldx         cf + 1
            beq         @default
            jsr         l_car
            sta         en_h
            stx         en_h + 1
            lda         cf
            ldx         cf + 1
            jsr         l_cdr
            sta         cf
            stx         cf + 1
            lda         en_h
            ldx         en_h + 1
            jsr         l_car
            cpx         #>T_VAL                             ; (T: any source's)
            bne         :+
            cmp         #<T_VAL
            beq         @take
:
            ldy         #0
            jsr         en_same
            bcc         @handler
@take:
            jsr         en_there
            bcc         @handler
            lda         en_fl
            ora         #EF_ANY
            sta         en_fl
            lda         en_h
            ldx         en_h + 1
            jsr         l_cdr
            jsr         l_car
            jsr         @cons
            bcs         @rts
; ex to be called: the run as it is then
@save:
            jsr         en_flags
            lda         cf
            ldx         cf + 1
            ldy         #EU_LEFT
            jsr         en_uput
            lda         cr
            ldx         cr + 1
            iny
            jsr         en_uput
            clc
@rts:
            rts
@cons:
            pha
            MOVW        eu, cr
            pla
            jsr         en_cons
            bcs         :+
            MOVW        ex, eu
:
            rts
; What's done unless a handler did it (or if one said T)
@default:
            lda         en_fl
            and         #EF_ANY | EF_MORE
            cmp         #EF_ANY
            beq         @next
            lda         cr
            ldx         cr + 1
            jsr         l_cdr
            jsr         l_cdr
            jsr         l_cdr
            cpx         #0
            beq         @next
            jsr         l_car
            jsr         @cons
            bcs         @rts
            stz         cr
            stz         cr + 1
            bra         @save
; The next event: what the last look found, this round's, a new round's; or a timer's; or what there is to wait for
@next:
            stz         cf
            stz         cf + 1
            stz         cr
            stz         cr + 1
            bit         intr                                ; (Ctrl-C: many may go by that nobody's asked for)
            bpl         :+
            jmp         l_stop
:
            ldy         #ER_STOP
            jsr         en_rget
            cmp         #0
            bne         @end
            lda         en_fl
            and         #EF_LIMIT | EF_STEP
            cmp         #EF_LIMIT | EF_STEP
            bne         :+
            jsr         en_left
            bcs         @end
:
            lda         en_fl
            and         #<~(EF_ANY | EF_MORE)
            ora         #EF_STEP
            sta         en_fl
            ldy         #ER_READY
            jsr         en_pop
            bcs         @event
            ldy         #ER_NOW
            jsr         en_pop
            bcs         @event
            ldy         #ER_QUEUE
            jsr         en_rget
            cpx         #0
            bne         @queued
            jmp         @idle
@end:
            jmp         en_nil
@queued:
            ldy         #ER_BUSY
            jsr         en_rget
            cmp         #0
            beq         @round
            jsr         en_turn
            bcs         @rts2
            lda         ex + 1
            beq         * + 5
            jmp         @save
@round:
            lda         en_fl
            and         #<~(EF_LOOKED | EF_TIMED)
            sta         en_fl
            lda         #<T_VAL
            ldx         #>T_VAL
            ldy         #ER_BUSY
            jsr         en_rput
            ldy         #ER_QUEUE
            jsr         en_rget
            ldy         #ER_NOW
            jsr         en_rput
            ldy         #ER_QUEUE
            jsr         en_rclear
            iny
            jsr         en_rclear
            ldy         #ER_NOW
            jsr         en_pop
@event:
            lda         cr
            ldx         cr + 1
            jsr         q_conses                            ; (One the library made in hylang: its scope off)
            sta         cr
            stx         cr + 1
            jsr         l_car
            ldy         #0
            jsr         en_is
            jsr         en_name
            jsr         en_find
            bcc         :+
            lda         en_n
            ldx         en_n + 1
            jsr         l_cdr
            sta         cf
            stx         cf + 1
:
            ldy         #ER_CHANGES
            jsr         en_rget
            ldy         #EU_CHANGES
            jsr         en_uput
            jmp         @handler
@rts2:
            rts
; Nothing signalled: a timer whose time has come (what's to be read first, so that neither keeps the other waiting), or a wait
@idle:
            ldy         #ER_BUSY
            jsr         en_rclear
            LDAX        FIX(EN_MOST)
            sta         en_n
            stx         en_n + 1
            ldy         #ER_ASKED
            jsr         en_rget
            stx         en_h
            txa
            beq         :+
            LDAX        FIX(EN_MOSTN)
            sta         en_n
            stx         en_n + 1
:
            ldy         #ER_TIMERS
            jsr         en_rget
            cpx         #0
            bne         @timers
            ldy         #ER_SOURCES
            jsr         en_rget
            txa
            ora         en_h
            bne         * + 5
            jmp         @end                                    ; (Nothing can come)
            bra         @wait
@past:
            jmp         @next
@timers:
            jsr         en_due
            bcs         @due
            jsr         en_until
@wait:
            lda         en_fl
            and         #<~EF_LOOKED
            sta         en_fl
            and         #EF_LIMIT
            beq         @look
            jsr         en_left
            bcc         :+
            ldy         #ER_SOURCES
            jsr         en_rget
            txa
            beq         @past                               ; (Its time's over: a look alone, if there's what to look at)
            lda         #<FIX(0)
            sta         en_n
            stz         en_n + 1
            bra         @look
:
            jsr         en_until
@look:
            jsr         en_look
            bcs         @rts2
            jmp         @save
@due:
            lda         en_fl
            eor         #EF_LOOKED
            sta         en_fl
            and         #EF_LOOKED
            beq         @timer
            ldy         #ER_SOURCES
            jsr         en_rget
            cpx         #0
            beq         :+
            lda         #<FIX(0)
            sta         en_n
            stz         en_n + 1
            bra         @look
:
            lda         en_fl
            eor         #EF_LOOKED
            sta         en_fl
@timer:
            jsr         en_timer
            bcc         * + 5
            jmp         @rts2
            jmp         @save

; Between two rounds, what else there is has its turn: what's to be read (every EN_LOOKS ticks, as a look is slow), then a timer whose time
; has come.  OUT: ex = what's to be called for it, or NIL; C = 1 if there's no room
en_turn:
            stz         ex
            stz         ex + 1
            lda         en_fl
            and         #EF_LOOKED
            bne         @looked
            lda         en_fl
            ora         #EF_LOOKED
            sta         en_fl
            ldy         #ER_SOURCES
            jsr         en_rget
            cpx         #0
            beq         @looked
            jsr         TICKS
            asl
            ora         #1
            sta         en_n
            txa
            rol
            sta         en_n + 1
            ldy         #ER_TICK
            jsr         en_rget
            sta         en_nl
            stx         en_nl + 1
            lda         en_n
            sec
            sbc         en_nl
            tax
            lda         en_n + 1
            sbc         en_nl + 1
            bne         :+
            cpx         #2 * EN_LOOKS
            bcc         @looked
:
            lda         en_n
            ldx         en_n + 1
            jsr         en_rput
            lda         #<FIX(0)
            sta         en_n
            stz         en_n + 1
            jmp         en_look
@looked:
            lda         en_fl
            and         #EF_TIMED
            bne         @none
            lda         en_fl
            ora         #EF_TIMED
            sta         en_fl
            ldy         #ER_TIMERS
            jsr         en_rget
            cpx         #0
            beq         @none
            jsr         en_due
            bcs         en_timer
@none:
            clc
            rts

; ex = the first timer's {fire f id} (en_due has looked at it: en_c its cons, en_h its third cons, en_d* its time); the timer taken off,
; or put in again for its next time (now, if that's gone by).  OUT: C = 1 if there's no room
en_timer:
            lda         en_h
            ldx         en_h + 1
            jsr         l_cdr
            sta         ex
            stx         ex + 1
            lda         en_h
            ldx         en_h + 1
            jsr         l_car
            cpx         #0
            beq         @off
            pha
            phx
            jsr         l_car
            sta         en_nh
            stx         en_nh + 1
            plx
            pla
            jsr         l_cdr
            sta         en_nl
            stx         en_nl + 1
            jsr         en_add
            jsr         en_past
            bcc         :+
            MOVW        en_dl, en_lo
            MOVW        en_dh, en_hi
:
            MOVW        eu, en_h
            MOVW        en_s, en_c                          ; (The one it was: it's the first still, as the new one's after it)
            jsr         en_insert
            bcs         @rts
            MOVW        en_c, en_s
@off:
            jsr         en_cdr
            ldy         #ER_TIMERS
            jsr         en_rput
            clc
@rts:
            rts

; The first timer, .A, .X the timers' first cons: en_c it, en_h its third cons, en_d* its time.  OUT: C = 1 if it's come
en_due:
            sta         en_c
            stx         en_c + 1
            jsr         en_clock
            lda         en_c
            ldx         en_c + 1
            jsr         l_car
            jsr         en_when
            sta         en_h
            stx         en_h + 1
            jmp         en_past

; en_d* = when the run's to end; now, too.  OUT: C = 1 if it's come
en_left:
            jsr         en_clock
            ldy         #EU_LO
            jsr         en_uget
            sta         en_dl
            stx         en_dl + 1
            iny
            jsr         en_uget
            sta         en_dh
            stx         en_dh + 1
            jmp         en_past

; en_n (a fixnum) no more than the ticks from now to en_d* (which is later)
en_until:
            lda         en_dl
            sec
            sbc         en_lo
            sta         en_nl
            lda         en_dl + 1
            sbc         en_lo + 1
            sta         en_nl + 1
            lda         en_dh
            sbc         en_hi
            tax
            lda         en_dh + 1
            sbc         en_hi + 1
            bne         @rts                                ; (Two units of the high part, or more: later than en_n)
            cpx         #2                                  ; (1: the low part's borrow)
            bcs         @rts
            lda         en_nl                               ; (Even: the two's lowest bits gone)
            cmp         en_n
            lda         en_nl + 1
            sbc         en_n + 1
            bcs         @rts
            lda         en_nl
            ora         #1
            sta         en_n
            lda         en_nl + 1
            sta         en_n + 1
@rts:
            rts

; ex = {look run ticks}: look and wait, en_n ticks at most.  OUT: C = 1 if there's no room
en_look:
            stz         eu
            stz         eu + 1
            lda         en_n
            ldx         en_n + 1
            jsr         en_cons
            bcs         @rts
            jsr         l_arg0
            jsr         en_consx
            bcs         @rts
            ldy         #ER_LOOK
            jsr         en_rget
            jsr         en_cons
            bcs         @rts
            MOVW        ex, eu
@rts:
            rts

; en_e = the event cr's name
en_name:
            lda         cr
            ldx         cr + 1
            jsr         l_cdr
            jsr         l_cdr
            jsr         l_car
            ldy         #2
            jmp         en_is

; Is the handler en_h still there, if any's been put on or taken away since the event began?  OUT: C = 1 if it is
en_there:
            ldy         #EU_CHANGES
            jsr         en_uget
            sta         en_n
            stx         en_n + 1
            ldy         #ER_CHANGES
            jsr         en_rget
            cmp         en_n
            bne         @look
            cpx         en_n + 1
            beq         @rts                                ; (C = 1)
@look:
            jsr         en_name
            jsr         en_find
            bcc         @rts
@item:
            jsr         en_nnext
            beq         @gone
            jsr         l_car
            cmp         en_h
            bne         @item
            cpx         en_h + 1
            bne         @item
@rts:
            rts
@gone:
            clc
            rts

.segment "RODATA2"
s_entable:  .byte       "That isn't an events table (new-events)", 0
en_zeros:   .byte       2 * ER_LO, 2 * ER_HI, 2 * ER_SEC, 2 * ER_TICK, 2 * ER_CHANGES
en_zeros_n      = * - en_zeros
