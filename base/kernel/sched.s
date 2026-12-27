; ****************************************************************************
; sched.s - the scheduler, waiting and waking, sleeping, the tick (docs/design/reimplementation-from-scratch.md, §10.8).
;
; A task that isn't running keeps one frame on its own stack, whatever stopped it (an interrupt, YIELD, a wait):
;   U, Y, W, X, A, P, PCL, PCH          (top first; TK_SP is just below it)
; A switch saves the stack pointer, picks the next task, writes T, loads that task's stack pointer and unwinds
; its frame (K_SCHED_RESUME).  Round robin over tasks 1-15; the kernel task (0) runs only when nothing else can,
; and sleeps the CPU (its idle loop: reset.s), or when irq entries have queued notes to groups for it to post (then
; it takes its turn in the round).  Only ST_READY runs (TK_STATE: the state of the context on top of
; the task's stack, so a driver serving a call is ST_READY while the call runs, and can be switched out).
;
; Waiting is always the same: set ST_WAIT, YIELD, and when woken (WAKE: ST_READY), look again.  A wake for
; nothing costs a look.  Three waits the scheduler ends itself, as it looks for the next task: ST_SLEEP, once the
; time in the kernel task's table has come (so the tick's interrupt does no more than count); ST_BLOCKED, once
; the task it's waiting to call is free (so a call's end wakes nobody: but the caller that task's serving gives way
; as its call ends, for the one that waits); and ST_EVENT, once the event count of the server it's waiting on has
; changed (so an irq entry wakes its clients by adding 1 to a byte: file.s), or of one of several, or a time has come
; (FD_WAIT).  A task that's stopped (TF_STOPPED: /proc's ctl, TASKSTOP) is passed by whatever its state, till it's
; started again.
;
; The foreground (TF_FORE: TASKFORE, a program's for itself or the tasks it started): a task in it is picked
; before the round robin's whenever it can run, at the next switch (a tick at most), and a task serving its call
; with it.  Turns by the ticks: the foreground's FORE_RUN ticks at most, then the background's, the rest of a
; tick (its tasks by the round robin), so the others always have theirs.
; For a program whose answer runs through several tasks (a game's: the UI, its parser, its world) while others
; work in the background.  With none in it, the scheduler is the round robin alone, as it was.
;
; The candidates (K0_CANDLO/HI, 2026-11-21): the pick looks only at the tasks that may be in a state it runs or ends
; (ST_READY, ST_SLEEP, ST_BLOCKED, ST_EVENT), in the order it always looked at every task, so it picks as it did
; (a task out of the set is one its look would have passed by, changing nothing), for some 650 cycles a tick where
; it took some 1,240 with one program busy, the console waiting for a key and four drivers idle.  The set may hold
; more: a task goes in as it's switched out (it ran, whatever state it left in), as another task makes it ready
; (WAKE, a note, its start: CAND_SET), and leaves it only as a look finds it in none of those states and serving
; no call (a call's end puts back the state the task had before it, a wait the pick ends maybe).
; The known sleepers (K_SLP, K_SLPT, even3's, 2026-11-25): a task switched out asleep goes in a second set, the earliest
; of their times kept; till it comes the looks pass them by (a sleeper whose time's to come: its look would pass it
; by), some five of a pick's seven candidates with one program busy, 950 cycles a tick.  Its time come, the set's walked
; at the next pick, those whose time has come taken out (looked at as ever), the earliest of the rest found; a task
; another makes ready leaves it (CAND_SET).  docs/03-base/kernel.md, "The scheduler".

.include "kdefs.inc"

.segment "KFIX"

.assert     TF_STOPPED = $80, error, "The scheduler tests TF_STOPPED with bit"

; ****************************************************************************
; YIELD: let the other tasks run.  Keeps every register and flag (the frame has them)
K_YIELD:
            php
            sei
            pha
            phx
            tsx
            inc         $0104,X                             ; The return address + 1: RTI's way (S + 4 = PCL)
            bne         :+
            inc         $0105,X
:
            lda         W_REGISTER                          ; The rest of the frame: W, Y, U
            pha
            phy
            lda         U_REGISTER
            pha
            stz         TK_DUE

; Switch: IRQs off, this task's whole frame on its stack
K_SCHED_SWITCH:
            inc         TK_PREEMPT                          ; (In the scheduler: an interrupt in its windows
            cli                                             ;   mustn't start a switch of its own.  A moment for
            nop                                             ;   interrupts: the frame is whole)
            sei
            lda         W_REGISTER                          ; (The pick is on the resident page: the frame has this
            and         #W_SLOW                             ;   task's own, put back as it goes on)
            ora         #W_RES
            sta         W_REGISTER
            jsr         K_SCHED_PICK                        ; .A = the next task (bankcheck: resident)
            dec         TK_PREEMPT
            stz         TK_DUE                              ; (A switch that came due meanwhile: this one)
            tay
            tsx                                             ; (Saved only now: an interrupt in the scheduler's
            stx         TK_SP                               ;   windows uses TK_SP as its own)
            sty         T_REGISTER                          ; ---- The next task
            ldx         TK_SP
            txs
            lda         TK_NOTED                            ; A note for it, or its alarm on?  (notes.s)
            bne         K_SCHED_NOTED

; Unwind a frame: U and Y here, then W, X, A and RTI (common.s)
K_SCHED_RESUME:
            pla
            sta         U_REGISTER
            ply
            jmp         IRQ_EXIT

; A note pending (or its alarm on: has its time come?): taken now (the trampoline, in the task) if the task is in its own
; code: the resident page, its PC below $E000, and its handler isn't running (but for a kill); else when it is.  IN: .X =
; its stack.  (The kernel's code first: a task that waits with an alarm on comes this way each time, IRQs off)
K_SCHED_NOTED:
            lda         $0100 + FR_PCH,X
            cmp         #>BIOS_BASE
            bcs         K_SCHED_RESUME
            lda         $0100 + FR_W,X
            and         #W_PAGE
            cmp         #W_RES
            bne         K_SCHED_RESUME
            lda         TK_INNOTE
            beq         :+
            lda         #1 << NOTE_KILL
            and         TK_NOTES
            beq         K_SCHED_RESUME
:
            lda         $0100 + FR_W,X                      ; (The trampoline is in the resident page)
            sta         W_REGISTER
            jmp         K_NOTE_TRAMP                        ; (bankcheck: resident)

.segment "KCODE"

; (On the resident page: the switch puts it in)
; The next task to run.  The foreground first (TF_FORE: TASKFORE's), while there may be some (K0_FORES), in its turn
; (K0_FMODE 0: FORE_RUN ticks at most, from the tick it began, K0_FTICK; a pick with none of it able to run begins
; it again): the next foreground task after this one that can run (this one last), a task serving a call (SCALL) for
; a foreground caller counting as one.  The background's turn (K0_FMODE 1) is the rest of the tick it began in.
; Else the round robin: the next task that can run after its place (1-15, its place last), the foreground's passed
; by unless nobody else can run, that place this task unless the foreground's last pick was this one; else the
; kernel task (to idle).  A task can run when it's ST_READY, or it's waiting for what's come (a sleeper's time, a
; call's task free, an event: look's, which makes it ST_READY).  With no foreground task it's the round robin
; after this one alone, as it always was.  The round robin's place goes on round: so every task that can run has its
; turn, a foreground task busy or not.
;
; The looks go only to the candidates (K0_CANDLO/HI: every task in a state the pick runs or ends, ST_READY, ST_SLEEP,
; ST_BLOCKED or ST_EVENT, and maybe others), in the order they always went to every task: a task out of the set is
; one whose look would have passed it by and changed nothing.  A task goes in as it's switched out (here: it ran,
; whatever state it left in) and as another makes it ready (WAKE, a note, its start: CAND_SET); out as a look finds
; it in no candidate's state.  Whether any task is in the foreground at all (none: K0_FORES cleared) is the same
; (K_FMASK: TASKFORE puts a task in; fseen takes out one that's left it).
; T is this task's at every JSR, RTS and moment for interrupts (T chooses the stack page too); the kernel task's
; only between.  IN, OUT: IRQs off (a moment on between its looks).  OUT: .A = the task.  Modifies .X, .Y
K_SCHED_PICK:
            ldy         T_REGISTER                          ; .Y = this task, throughout
            ldx         TK_STATE                            ; (Its state as it's switched out)
            stz         T_REGISTER                          ; ---- The kernel task's
            lda         cand_lo,Y                           ; This task a candidate, maybe (it ran)
            tsb         K0_CANDLO
            lda         cand_hi,Y
            tsb         K0_CANDHI
            cpx         #ST_SLEEP                           ; Gone to sleep: a known sleeper, its time the earliest
            bne         @awake                              ;   if it's before theirs (its time - theirs < 0)
            lda         K_SLP
            ora         K_SLP + 1
            beq         @earliest
            lda         K_WAKE_LO,Y
            cmp         K_SLPT
            lda         K_WAKE_HI,Y
            sbc         K_SLPT + 1
            bpl         @slept
@earliest:
            lda         K_WAKE_LO,Y
            sta         K_SLPT
            lda         K_WAKE_HI,Y
            sta         K_SLPT + 1
@slept:
            lda         cand_lo,Y
            tsb         K_SLP
            lda         cand_hi,Y
            tsb         K_SLP + 1
            sty         T_REGISTER                          ; ---- This task
            cli                                             ; (A moment for interrupts)
            nop
            sei
            stz         T_REGISTER                          ; ---- The kernel task's
            bra         @known

@awake:                                                     ; Not asleep: not a known sleeper (a sleeper called,
            lda         cand_lo,Y                           ;   ST_READY as the call runs in it: call.s)
            trb         K_SLP
            lda         cand_hi,Y
            trb         K_SLP + 1
@known:
            lda         K_SLP                               ; The earliest's time come?  (Now - it >= 0)  Then
            ora         K_SLP + 1                           ;   those whose time has come aren't known sleepers
            beq         @place                              ;   any more (looked at as ever), and the earliest of
            lda         K0_TICKS                            ;   the rest found
            cmp         K_SLPT
            lda         K0_TICKS + 1
            sbc         K_SLPT + 1
            bmi         @place
            sty         T_REGISTER                          ; ---- This task (its JSR and RTS)
            cli                                             ; (A moment for interrupts)
            nop
            sei
            jsr         slp_walk
            stz         T_REGISTER                          ; ---- The kernel task's
@place:
            cpy         K0_FPICK                            ; (The round robin's place: this task, unless the
            beq         :+                                  ;   foreground picked it)
            sty         K0_RR
:
            lda         K0_FORES
            beq         @robin
            lda         K0_TICKS                            ; (Its turns by the ticks: .A = the tick now)
            ldx         K0_FMODE
            beq         @fturn
            cmp         K0_FTICK                            ; The background's turn: the rest of its tick
            beq         @robin
            stz         K0_FMODE                            ; (Over: the foreground's turn, from this tick)
            sta         K0_FTICK
            bra         @fpass

@fturn:                                                     ; The foreground's turn: FORE_RUN ticks at most
            sec
            sbc         K0_FTICK
            cmp         #FORE_RUN
            bcc         @fpass
            inc         K0_FMODE                            ; (Over: the background's turn, this tick)
            lda         K0_TICKS
            sta         K0_FTICK
@robin:                                                     ; The round robin's pick (T: the kernel task's)
            lda         #$FF
            sta         K0_FPICK
            ldx         K0_RR
            lda         K0_FORES                            ; The round's first time round: the foreground passed
            sty         T_REGISTER                          ; ---- This task
            beq         @all                                ;   by, if there may be any; then with it
            lda         #TF_STOPPED | TF_FORE
            jsr         round
            bcs         @found
            stz         T_REGISTER                          ; ---- The kernel task's
            ldx         K0_RR
            sty         T_REGISTER                          ; ---- This task
@all:
            lda         #TF_STOPPED
            jsr         round
            bcs         @found
            ldx         #KERNEL_TASK                        ; Nobody: the idle task
@found:
            txa
            rts

@fpass:                                                     ; The foreground's looks, after this task
            sty         T_REGISTER                          ; ---- This task
            tya
            tax
            lda         #0
            jsr         round
            bcc         @fnone
            cli                                             ; (A moment for interrupts)
            nop
            sei
            stz         T_REGISTER                          ; ---- The kernel task's: the foreground's pick
            stx         K0_FPICK
            sty         T_REGISTER                          ; ---- This task
            bra         @found

@fnone:
            jsr         fseen                               ; None in the foreground at all: none till TASKFORE
            stz         T_REGISTER                          ; ---- The kernel task's
            bne         :+
            stz         K0_FORES
:
            lda         K0_TICKS                            ; (None of it could run: its turn from this tick)
            sta         K0_FTICK
            bra         @robin

; A round of looks: the candidates after task .X, from .X + 1 to 15, then (the round robin's) the kernel task's place,
; then from 1 to .X; each by the round robin's look (.A: the flags it passes by) or the foreground's (.A = 0), till one
; can run.  The kernel task is in the round robin's only while it has notes queued to post (notes.s: K_NOTE_QUEUED,
; from its idle loop).  IN, OUT: T = this task (.Y), IRQs off (a moment on before each look).  OUT: C = 1, .X = the
; task; C = 0, none.  Keeps .Y
round:
            sta         TK_PICKS                            ; (The look: this task's, in its zero page)
            stz         T_REGISTER                          ; ---- The kernel task's
            stx         K_START                             ; (Bit 7: from 1 on, the second part)
            lda         #$FF                                ; (From .X + 1 to 15)
            sta         K_LIM
            sta         K_LIM + 1
            sty         T_REGISTER                          ; ---- This task
@next:
            cli                                             ; (A moment for interrupts)
            nop
            sei
            jsr         next
            bcs         @wrap
            cli                                             ; (A moment for interrupts, before each look)
            nop
            sei
            jsr         check
            bcc         @next
            rts

@wrap:                                                      ; Past 15 (or, the second time, past the start)
            cli                                             ; (A moment for interrupts)
            nop
            sei
            stz         T_REGISTER                          ; ---- The kernel task's
            ldx         K_START
            bmi         @no
            sty         T_REGISTER                          ; ---- This task
            lda         TK_PICKS                            ; The kernel task's place (the round robin's)
            stz         T_REGISTER                          ; ---- The kernel task's
            beq         :+
            lda         K0_NQ_ANY
            beq         :+
            ldx         #KERNEL_TASK
            sec
            bra         @back

:
            lda         above_lo,X                          ; From 1 to the start: not past it
            eor         #$FF
            sta         K_LIM
            lda         above_hi,X
            eor         #$FF
            sta         K_LIM + 1
            lda         #$80
            tsb         K_START
            ldx         #0
            sty         T_REGISTER                          ; ---- This task
            bra         @next

@no:
            clc
@back:
            sty         T_REGISTER                          ; ---- This task
            rts

; The next candidate after task .X, within K_LIM, as they are now (a WAKE in a moment for interrupts counts).  IN,
; OUT: T = this task (.Y).  OUT: C = 1, none; else C = 0, .X = it.  Modifies .A
; The known sleepers (K_SLP) are passed by while the earliest of their times hasn't come (K_SLPT): each is asleep,
; its time to come, so its look would pass it by and change nothing (even3's, 2026-11-25: some five of a pick's seven
; candidates as one task works and the rest wait, 950 cycles a tick)
next:
            stz         T_REGISTER                          ; ---- The kernel task's
            lda         K0_TICKS                            ; (Now - the earliest < 0: none's time come)
            cmp         K_SLPT
            lda         K0_TICKS + 1
            sbc         K_SLPT + 1
            bpl         @all
            lda         K_SLP
            eor         #$FF
            and         K0_CANDLO
            and         K_LIM
            and         above_lo,X
            bne         @lo
            lda         K_SLP + 1
            eor         #$FF
            and         K0_CANDHI
            bra         @hi
@all:
            lda         K0_CANDLO
            and         K_LIM
            and         above_lo,X
            bne         @lo
            lda         K0_CANDHI
@hi:
            and         K_LIM + 1
            and         above_hi,X
            beq         none
            tax
            lda         lsb8,X
            ora         #8
            bra         got
@lo:
            tax
            lda         lsb8,X
got:
            tax
            sty         T_REGISTER                          ; ---- This task
            clc
            rts

; The first task in the set K_M (bit = task).  IN, OUT: T = this task (.Y).  OUT: C = 1, none; else C = 0, .X =
; it.  Modifies .A
first:
            stz         T_REGISTER                          ; ---- The kernel task's
            ldx         K_M
            beq         :+
            lda         lsb8,X
            bra         got
:
            ldx         K_M + 1
            beq         none
            lda         lsb8,X
            ora         #8
            bra         got

none:
            sty         T_REGISTER                          ; ---- This task
            sec
            rts

; The known sleepers walked, the earliest's time come: those whose time has come taken out (looked at as ever), the
; earliest of the rest's time in K_SLPT (none: K_SLP empty).  IN, OUT: T = this task (.Y), IRQs off (a moment on after
; each).  Modifies .A, .X
slp_walk:
            stz         T_REGISTER                          ; ---- The kernel task's
            lda         K_SLP
            sta         K_M
            lda         K_SLP + 1
            sta         K_M + 1
            stz         K_SLPF
@next:
            sty         T_REGISTER                          ; ---- This task
            jsr         first
            bcs         @done
            stz         T_REGISTER                          ; ---- The kernel task's
            lda         cand_lo,X                           ; (Looked at)
            trb         K_M
            lda         cand_hi,X
            trb         K_M + 1
            lda         K0_TICKS                            ; Its time come?  (Now - its time >= 0)
            cmp         K_WAKE_LO,X
            lda         K0_TICKS + 1
            sbc         K_WAKE_HI,X
            bmi         @later
            lda         cand_lo,X                           ; Not a known sleeper: its look's
            trb         K_SLP
            lda         cand_hi,X
            trb         K_SLP + 1
            bra         @moment

@later:
            lda         K_SLPF                              ; The earliest yet?  (Its time - that one's < 0)
            beq         @new
            lda         K_WAKE_LO,X
            cmp         K_SLPN
            lda         K_WAKE_HI,X
            sbc         K_SLPN + 1
            bpl         @moment
@new:
            lda         K_WAKE_LO,X
            sta         K_SLPN
            lda         K_WAKE_HI,X
            sta         K_SLPN + 1
            inc         K_SLPF
@moment:
            sty         T_REGISTER                          ; ---- This task
            cli                                             ; (A moment for interrupts)
            nop
            sei
            bra         @next

@done:
            stz         T_REGISTER                          ; ---- The kernel task's
            lda         K_SLPN
            sta         K_SLPT
            lda         K_SLPN + 1
            sta         K_SLPT + 1
            sty         T_REGISTER                          ; ---- This task
            rts

; Is any task in the foreground (TF_FORE)?  The tasks in K_FMASK looked at, one that's left it taken out.  IN, OUT:
; T = this task (.Y), IRQs off.  OUT: Z = 0, there is.  Modifies .A, .X
fseen:
            cli                                             ; (A moment for interrupts)
            nop
            sei
            stz         T_REGISTER                          ; ---- The kernel task's
            lda         K_FMASK
            sta         K_M
            lda         K_FMASK + 1
            sta         K_M + 1
            sty         T_REGISTER                          ; ---- This task
            jsr         first
            bcs         @none
            stx         T_REGISTER                          ; ---- The task: a quick look
            lda         TK_FLAGS
            sty         T_REGISTER                          ; ---- This task
            and         #TF_FORE
            bne         @yes
            stz         T_REGISTER                          ; ---- The kernel task's: it's left it
            lda         cand_lo,X
            trb         K_FMASK
            lda         cand_hi,X
            trb         K_FMASK + 1
            sty         T_REGISTER                          ; ---- This task
            bra         fseen

@none:
            lda         #0
@yes:
            rts

.segment "KFIX"

; (The fixed page: with the tables of the tasks' bits, which every page uses)
; Task .X looked at by the round's look: the round robin's (TK_PICKS: the flags it passes by), or the foreground's
; (TK_PICKS = 0).  IN, OUT: T = this task (.Y).  OUT: C = 1, it's picked.  Keeps .X, .Y
check:
            lda         TK_PICKS
            bne         look

; The foreground's look: task .X, if it's in the foreground, or the server a foreground task called last (K0_FSRV,
; till a foreground task calls another: the work its call left it, the console's words painted, done with its
; caller's), or serving a call (SCALL, not BUSY_NOSERVE) for a caller that counts the same way, however many calls
; down (the console's words on the Vera's screen: the screen's driver, called by the console, called by a program in
; the foreground: 2026-12-27; one call down alone before, and the driver, a tick come in its call, waited for the
; background's turn); and it can run (look's, but if it's stopped).  IN, OUT: T = this task (.Y).  OUT: C = 1, it's
; picked.  Keeps .X, .Y
fore_ok:
            stx         T_REGISTER                          ; ---- The candidate
@up:
            lda         TK_FLAGS
            and         #TF_FORE
            bne         @look
            lda         T_REGISTER                          ; The server a foreground task called last?
            stz         T_REGISTER                          ; ---- The kernel task's
            cmp         K0_FSRV
            sta         T_REGISTER                          ; ---- The one looked at
            beq         @look
            lda         TK_BUSY                             ; Serving a call (not BUSY_NOSERVE) ...
            beq         @fno
            bmi         @fno
            lda         TK_INCALLER                         ;   ... (not the kernel task's)
            beq         @fno
            sta         T_REGISTER                          ; ---- Its caller
            lda         TK_STATE
            cmp         #ST_CALL                            ;   ... for a caller that's in it, or serves one that is?
            beq         @up
@fno:
            sty         T_REGISTER                          ; ---- This task
            clc
            rts

@look:
            lda         #TF_STOPPED
            bra         look

; Can task .X run?  Not if it has any of the flags .A (TF_STOPPED: it's stopped; TF_FORE: the round robin's first
; time round).  If it's ST_READY; or a sleeper whose time has come; or blocked on a call to a task that's free now;
; or waiting for an event count that's changed: then it's made ST_READY.  A task in none of those states (ST_FREE,
; ST_WAIT, ST_CALL, ST_IDLE, ST_NEW) leaves the candidates, unless it's serving a call.  IN: IRQs off.  OUT: C = 1,
; it can; T = this task (.Y).  Keeps .X, .Y
look:
            stx         T_REGISTER                          ; ---- The candidate: a quick look
            and         TK_FLAGS
            bne         @no
            lda         TK_STATE
            stz         T_REGISTER                          ; ---- The kernel task's
            cmp         #ST_READY
            beq         @yes
            cmp         #ST_SLEEP
            bcc         @drop                               ; (ST_FREE, ST_WAIT, ST_CALL, ST_IDLE, ST_NEW)
            beq         @sleeper
            cmp         #ST_BLOCKED
            beq         @blocked
            cmp         #ST_EVENT
            beq         @event
@drop:
            stx         T_REGISTER                          ; (Serving a call, waiting in it: a candidate still,
            lda         TK_BUSY                             ;   as the call's end puts back the state it had
            stz         T_REGISTER                          ;   before, a wait the pick ends maybe)
            beq         :+
            bpl         @no
:
            lda         cand_lo,X                           ; No candidate
            trb         K0_CANDLO
            lda         cand_hi,X
            trb         K0_CANDHI
@no:
            sty         T_REGISTER                          ; ---- This task
            clc
            rts

@sleeper:                                                   ; Has its time come?  (Now - its time >= 0)
            lda         K0_TICKS
            cmp         K_WAKE_LO,X
            lda         K0_TICKS + 1
            sbc         K_WAKE_HI,X
            bmi         @no
@ready:
            stx         T_REGISTER                          ; It can run: ready
            lda         #ST_READY
            sta         TK_STATE
@yes:
            sty         T_REGISTER                          ; ---- This task
            sec
            rts

@blocked:                                                   ; Is the task it's waiting to call free?  (Or gone:
            stx         T_REGISTER                          ;   its call finds out)
            lda         TK_BLOCKEDON
            sta         T_REGISTER
            lda         TK_BUSY
            beq         @ready
            lda         TK_INCALLER                         ; Busy: the caller it's serving gives way as its call ends
            sta         T_REGISTER                          ;   (call.s; it may not be the one this task found there:
            sta         TK_DUE                              ;   another got in first).  ---- That caller
            bra         @no

@event:                                                     ; Has its server's event count changed?  (Or the server
            stx         T_REGISTER                          ;   gone: it asks again, and finds out)
            lda         TK_EVTASK
            bmi         @several                            ; (FD_WAIT's)
            sta         T_REGISTER                          ; ---- The server
            lda         TK_STATE
            beq         @ready                              ; (ST_FREE)
            lda         TK_EVENT
            stx         T_REGISTER                          ; ---- The waiter
            cmp         TK_EVV
            bne         @ready
            bra         @no

@several:                                                   ; An FD_WAIT: has its time come (K_WAKE_LO/HI), or the event
            stz         T_REGISTER                          ;   count of one of its servers (TW_SRV: TK_EVTASK - $80
            sty         K0_PTHIS                            ;   of them) changed from what it was (TW_CNT), or has one
            lda         K0_TICKS                            ;   gone?  (---- The kernel task's: this task, the time)
            cmp         K_WAKE_LO,X
            lda         K0_TICKS + 1
            sbc         K_WAKE_HI,X
            sty         T_REGISTER                          ; ---- This task
            cli                                             ; (A moment for interrupts: the switch to it after this,
            nop                                             ;   its alarm on maybe, is long enough.  N kept)
            sei
            bpl         @ready
            txa
            tay                                             ; .Y = the waiter from here
            sty         T_REGISTER                          ; ---- The waiter
            lda         TK_EVTASK
            and         #$7F
            tax                                             ; .X = the servers still to look at
@server:
            stz         T_REGISTER                          ; ---- The kernel task's
            lda         K0_PTHIS
            sta         T_REGISTER                          ; ---- This task
            cli                                             ; (A moment for interrupts, before each server)
            nop
            sei
            dex
            bmi         @none
            sty         T_REGISTER                          ; ---- The waiter
            lda         TW_SRV,X
            sta         T_REGISTER                          ; ---- The server
            lda         TK_STATE
            beq         @come                               ; (ST_FREE)
            lda         TK_EVENT
            sty         T_REGISTER                          ; ---- The waiter
            cmp         TW_CNT,X
            beq         @server
@come:
            sty         T_REGISTER                          ; ---- The waiter: ready
            lda         #ST_READY
            sta         TK_STATE
            sec
            bra         @back

@none:
            clc
@back:                                                      ; .X = the waiter, .Y = this task again.  Keeps C
            tya
            tax
            stz         T_REGISTER                          ; ---- The kernel task's
            ldy         K0_PTHIS
            sty         T_REGISTER                          ; ---- This task
            rts

.segment "KFIXDATA"

; Each task's bit in a set of tasks (low byte, high byte: the kernel task's none: CAND_SET's too); the tasks after
; each (above_lo, above_hi); the lowest bit set in each byte (lsb8: a set's first task in one look, even3's)
cand_lo:    .byte       $00, $02, $04, $08, $10, $20, $40, $80, $00, $00, $00, $00, $00, $00, $00, $00
cand_hi:    .byte       $00, $00, $00, $00, $00, $00, $00, $00, $01, $02, $04, $08, $10, $20, $40, $80

.segment "KRODATA"

above_lo:   .byte       $FE, $FC, $F8, $F0, $E0, $C0, $80, $00, $00, $00, $00, $00, $00, $00, $00, $00
above_hi:   .byte       $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FE, $FC, $F8, $F0, $E0, $C0, $80, $00
lsb8:
            .byte       $00, $00, $01, $00, $02, $00, $01, $00, $03, $00, $01, $00, $02, $00, $01, $00
            .byte       $04, $00, $01, $00, $02, $00, $01, $00, $03, $00, $01, $00, $02, $00, $01, $00
            .byte       $05, $00, $01, $00, $02, $00, $01, $00, $03, $00, $01, $00, $02, $00, $01, $00
            .byte       $04, $00, $01, $00, $02, $00, $01, $00, $03, $00, $01, $00, $02, $00, $01, $00
            .byte       $06, $00, $01, $00, $02, $00, $01, $00, $03, $00, $01, $00, $02, $00, $01, $00
            .byte       $04, $00, $01, $00, $02, $00, $01, $00, $03, $00, $01, $00, $02, $00, $01, $00
            .byte       $05, $00, $01, $00, $02, $00, $01, $00, $03, $00, $01, $00, $02, $00, $01, $00
            .byte       $04, $00, $01, $00, $02, $00, $01, $00, $03, $00, $01, $00, $02, $00, $01, $00
            .byte       $07, $00, $01, $00, $02, $00, $01, $00, $03, $00, $01, $00, $02, $00, $01, $00
            .byte       $04, $00, $01, $00, $02, $00, $01, $00, $03, $00, $01, $00, $02, $00, $01, $00
            .byte       $05, $00, $01, $00, $02, $00, $01, $00, $03, $00, $01, $00, $02, $00, $01, $00
            .byte       $04, $00, $01, $00, $02, $00, $01, $00, $03, $00, $01, $00, $02, $00, $01, $00
            .byte       $06, $00, $01, $00, $02, $00, $01, $00, $03, $00, $01, $00, $02, $00, $01, $00
            .byte       $04, $00, $01, $00, $02, $00, $01, $00, $03, $00, $01, $00, $02, $00, $01, $00
            .byte       $05, $00, $01, $00, $02, $00, $01, $00, $03, $00, $01, $00, $02, $00, $01, $00
            .byte       $04, $00, $01, $00, $02, $00, $01, $00, $03, $00, $01, $00, $02, $00, $01, $00


.segment "KFIX"

; ****************************************************************************
; PREEMPT_OFF: hold the CPU (no task switch: interrupts go on).  They nest.  Keeps everything
K_PREEMPT_OFF:
            inc         TK_PREEMPT
            rts

; PREEMPT_ON: undo PREEMPT_OFF; a switch that came due meanwhile happens now.  Keeps everything
K_PREEMPT_ON:
            php
            sei
            pha
            lda         TK_PREEMPT
            beq         @done                               ; (Not holding it)
            dec         TK_PREEMPT
            bne         @done                               ; (Still nested)
            lda         TK_DUE
            beq         @done
            pla
            plp
            jmp         K_YIELD                             ; (It clears TK_DUE)

@done:
            pla
            plp
            rts

; ****************************************************************************
; PAUSE: wait until woken (WAKE); at once if a wake came since the last (TK_WOKEN: so a wake between asking for
; something and waiting for it isn't lost).  Keeps everything
K_PAUSE:
            php
            sei
            pha
            lda         TK_WOKEN
            bne         @woken
            lda         #ST_WAIT
            sta         TK_STATE
            pla
            jsr         K_YIELD
            pha
@woken:
            stz         TK_WOKEN
            pla
            plp
            rts

; WAKE: task .A, if it's waiting, can run; if it isn't, its next PAUSE won't wait (TK_WOKEN).  A task asleep in a
; timed wait (TF_TIMED: TPAUSE's) is waiting too.  From any task, or an irq entry.  Keeps everything
K_WAKE:
            php
            sei
            phx
            phy
            pha
            and         #TASKS - 1
            tax
            ldy         T_REGISTER
            stx         T_REGISTER                          ; A quick look
            lda         TK_STATE
            cmp         #ST_WAIT
            beq         @ready
            cmp         #ST_EVENT
            beq         @ready
            cmp         #ST_SLEEP
            bne         @not
            lda         TK_FLAGS                            ; (A timed wait's sleep)
            and         #TF_TIMED
            beq         @not
@ready:
            lda         #ST_READY
            sta         TK_STATE
            CAND_SET                                        ; (A candidate)
            bra         @back
@not:
            lda         #1
            sta         TK_WOKEN
@back:
            sty         T_REGISTER
            pla
            ply
            plx
            plp
            clc
            rts

; Wait till task .A's event count (TK_EVENT) isn't .X: a server's, as it took a request that answered E_AGAIN
; (file.s); or, .A = $80 + n, FD_WAIT's: one of n servers', or a time.  Or a WAKE, or a note.  At once if a wake or a
; note came since.  Modifies .A, .X, .Y
K_EVWAIT:
            php
            sei
            ldy         TK_WOKEN
            bne         @woken
            bit         TK_NOTED
            bmi         @woken
            sta         TK_EVTASK
            stx         TK_EVV
            lda         #ST_EVENT
            sta         TK_STATE
            jsr         K_YIELD                             ; (The scheduler looks at the count: K_SCHED_PICK)
@woken:
            stz         TK_WOKEN
            plp
            rts

; ****************************************************************************
; SPEED: this task's speed (W7).  A task's W is in its frame, so each has its own, with no work at a switch; it's here, in
; the fixed page, as a far call would put the old W back.  IN: .A = SPEED_FAST, SPEED_SLOW, or SPEED_ASK.  OUT: C = 0,
; .A = the speed it was; or C = 1, .A = E_INVAL.  Modifies .X.  A 1.8D board has only the slow one
.if BOARD = BOARD_20
SPD_SET         = W_SLOW                                    ; (Slow mode's bit ...
SPD_ONLY        = 0                                         ;   and what's always so)
.else
SPD_SET         = 0
SPD_ONLY        = W_SLOW
.endif

.segment "KFIX2"

K_SPEED:
            cmp         #SPEED_ASK + 1
            bcs         @inval
            tax
            lda         W_REGISTER
            pha
            cpx         #SPEED_ASK
            beq         @was
            and         #W_PAGE
            dex                                             ; (SPEED_SLOW: 0 now)
            bne         :+
            ora         #SPD_SET
:
            sta         W_REGISTER
@was:
            pla
            ora         #SPD_ONLY
            asl                                             ; (Its bit 7 to C, then .A)
            lda         #0
            rol
            rts                                             ; (C = 0)

@inval:
            FAIL        E_INVAL

.segment "KFIX"

; ****************************************************************************
; Time.  The tick count is the kernel task's (K0_TICKS: 32 bits), counted by its irq entry
; (irq.s: K_KIRQ)

; TICKS: .A/.X = the tick count.  Modifies .Y
K_TICKS:
            php
            sei
            ldy         T_REGISTER
            stz         T_REGISTER
            lda         K0_TICKS
            ldx         K0_TICKS + 1
            sty         T_REGISTER
            plp
            clc
            rts

; The tick count .A/.X ticks from now, in .A/.X.  Modifies .Y, K_PTR
K_SLEEP_AT:
            sta         K_PTR
            stx         K_PTR + 1
            jsr         K_TICKS
            clc
            adc         K_PTR
            pha
            txa
            adc         K_PTR + 1
            tax
            pla
            rts

; SLEEP: .A/.X = ticks (0-32767).  OUT: C = 0; or C = 1, .A = E_INTR (a note woke it early: taken on the way out)
K_SLEEP:
            jsr         K_SLEEP_AT                          ; (And on)

; SLEEP_UNTIL: .A/.X = the tick count to wake at (at most 32767 ahead; a time that's passed: at once).  Its wake
; time goes in the kernel task's table, and the scheduler makes it ready once the time has come
K_SLEEP_UNTIL:
            php
            sei
            ldy         T_REGISTER
            stz         T_REGISTER                          ; ---- The kernel task's: the wake time, and now
            sta         K_WAKE_LO,Y
            txa
            sta         K_WAKE_HI,Y
            lda         K0_TICKS                            ; Come already?  (Now - the time >= 0)
            cmp         K_WAKE_LO,Y
            lda         K0_TICKS + 1
            sbc         K_WAKE_HI,Y
            sty         T_REGISTER                          ; ---- Back
            bpl         @done
            lda         #ST_SLEEP
            sta         TK_STATE
            jsr         K_YIELD
            bit         TK_NOTED                            ; Woken early by a note: E_INTR, and the note
            bmi         @intr
@done:
            plp
            clc
            jmp         K_NOTE_CHECK                        ; (bankcheck: resident)

@intr:
            plp
            lda         #E_INTR
            sec
            jmp         K_NOTE_RETURN                       ; (bankcheck: resident)

; ****************************************************************************
.segment "KCODE_P2"

; TPAUSE: PAUSE till a time: wait until woken (WAKE), or till the wake time in the kernel task's table (K_WAKE_LO/HI,
; as SLEEP_UNTIL's: the caller's, set already); at once if a wake came since the last.  A sleep the scheduler ends at
; the time, and WAKE too (TF_TIMED: set and cleared by TSB and TRB, a byte others change too).  OUT: C = 1 if it's
; still before the time (woken).  Modifies .A, .Y.  On page 2, with its caller (sem.s: SEM_WAIT's)
K_TPAUSE:
            php
            sei
            lda         TK_WOKEN
            bne         @woken
            lda         #TF_TIMED
            tsb         TK_FLAGS
            lda         #ST_SLEEP
            sta         TK_STATE
            jsr         K_YIELD
@woken:
            stz         TK_WOKEN
            plp
            lda         #TF_TIMED
            trb         TK_FLAGS
            php
            sei
            ldy         T_REGISTER
            stz         T_REGISTER                          ; ---- The kernel task's: the wake time, and now
            lda         K0_TICKS
            cmp         K_WAKE_LO,Y
            lda         K0_TICKS + 1
            sbc         K_WAKE_HI,Y
            sty         T_REGISTER                          ; ---- Back
            plp
            cmp         #$80                                ; (Now - the time below 0: C = 1)
            rts
