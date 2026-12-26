; ****************************************************************************
; sem.s - semaphores (docs/design/reimplementation-from-scratch.md, §21: kept from the old system, in the kernel task).
;
; A semaphore is a count and the tasks waiting for it, in the kernel task's tables (K_SEM_*: layout.inc), so every
; task sees the same ones, by number (0 to SEM_MAX - 1).  SEM_ACQUIRE takes one of the count, or waits (using no
; CPU) till SEM_RELEASE gives one back; SEM_TRY takes one or answers E_AGAIN; SEM_WAIT waits a while at most (a
; timed sleep, TPAUSE: the time, a release or a note ends it; then E_AGAIN).  A mutex (SEM_MUTEX) is a semaphore
; of 1 with a holder: only the task that took it gives it back, and it can't take it twice (E_BUSY).
;   Each call is a KCALL, so the tables need no locks.  A wait is the kernel's usual one: the task's bit in the
; semaphore's waiters, PAUSE, then a look again.  The tasks that wait take turns: one given back while any waits goes
; to the next of them (by its number, after the last it went to), which has it from then on (K_SEM_GIVEN, and a
; mutex's holder), and is woken (WAKE) to find it; the count stays 0.  So a task that gives one back and asks again
; at once waits behind them.  (A release used to wake them all, the first to run taking it: the giver, asking again
; before they ran, had it nearly every time, and they waited for seconds.)  A note ends a wait with E_INTR (the task
; no longer a waiter); one given to it just then is given back, or on to the next.  When a task ends (K_SEM_EXIT,
; from K_EXIT_K), the semaphores it made are freed, and the mutexes it holds and one it was given just then given
; back.  Those waiting for one that's freed wake to E_INVAL.  A counting semaphore it took one of stays one down:
; nothing says who took what.

.include "kdefs.inc"

.segment "KCODE_P2"

.assert     SEM_MAX = TASKS, error, "The boot sets the semaphores up in its loop over the tasks"

; ****************************************************************************
; The calls (in the calling task), each a KCALL

; SEM_NEW: a semaphore.  IN: .A = its count (0-255); .X = 0, or SEM_MUTEX.  OUT: .A = the semaphore; or C = 1,
; .A = E_NOMEM (none free)
K_SEM_NEW:
            KCALL_FAR   K_SEM_NEW_K
            rts

; SEM_ACQUIRE: take one of semaphore .A, waiting till there's one.  OUT: C = 0; or C = 1, .A = E_INVAL (not a
; semaphore, or freed meanwhile), E_BUSY (a mutex this task holds), E_INTR (a note came: the far call's stub takes
; it on the way out)
K_SEM_ACQUIRE:
            pha                                             ; The semaphore, on the stack throughout
@take:
            stz         TK_WOKEN                            ; (A release from here on: the wait won't wait)
            pla
            pha
            ldx         #1                                  ; (None to take: this task a waiter)
            KCALL_FAR   K_SEM_TAKE_K
            bcc         @done
            cmp         #E_AGAIN
            sec
            bne         @done                               ; (E_INVAL, E_BUSY)
            bit         TK_NOTED
            bmi         @intr
            FARCALL     K_PAUSE                             ; Till a release wakes it (or a note)
            bit         TK_NOTED
            bpl         @take
@intr:
            pla                                             ; A note: no longer a waiter
            KCALL_FAR   K_SEM_UNWAIT_K
            lda         #E_INTR
            sec
            rts

@done:
            plx                                             ; (Keeps .A and C)
            rts

; SEM_TRY: take one of semaphore .A, if there's one.  OUT: C = 0; or C = 1, .A = E_INVAL, E_BUSY, E_AGAIN (none)
K_SEM_TRY:
            ldx         #0
            KCALL_FAR   K_SEM_TAKE_K
            rts

; SEM_WAIT: take one of semaphore .A, waiting till there's one, or .X ticks at most (0: SEM_TRY).  SEM_ACQUIRE's wait,
; but a timed one (TPAUSE: the task asleep till its wake time, which a release or a note ends sooner); the time come,
; one more look, then no longer a waiter.  OUT: C = 0; or C = 1, .A = E_AGAIN (the time came, none taken), E_INVAL,
; E_BUSY, E_INTR (a note came: the far call's stub takes it on the way out)
K_SEM_WAIT:
            pha                                             ; The semaphore, on the stack throughout
            txa
            bne         @timed
            jmp         @last                               ; (0 ticks: a look, no more)
@timed:
            php
            sei
            ldy         T_REGISTER
            stz         T_REGISTER                          ; ---- The kernel task's: the wake time, now + .X
            clc
            adc         K0_TICKS
            sta         K_WAKE_LO,Y
            lda         K0_TICKS + 1
            adc         #0
            sta         K_WAKE_HI,Y
            sty         T_REGISTER                          ; ---- Back
            plp
@take:
            stz         TK_WOKEN                            ; (A release from here on: the wait won't wait)
            pla
            pha
            ldx         #1                                  ; (None to take: this task a waiter)
            KCALL_FAR   K_SEM_TAKE_K
            bcs         @none
            plx                                             ; Taken
            rts

@none:
            cmp         #E_AGAIN
            beq         @wait
            plx                                             ; (E_INVAL, E_BUSY: .A and C kept)
            sec
            rts

@wait:
            bit         TK_NOTED
            bmi         @intr
            jsr         K_TPAUSE                            ; Till a release wakes it, a note, or the time
            bcc         @time
            bit         TK_NOTED
            bmi         @intr
            jmp         @take

@intr:
            pla                                             ; A note: no longer a waiter
            KCALL_FAR   K_SEM_UNWAIT_K
            lda         #E_INTR
            sec
            rts

@time:
            pla                                             ; The time: no longer a waiter, and a last look
            pha
            KCALL_FAR   K_SEM_UNWAIT_K
@last:
            pla
            ldx         #0
            KCALL_FAR   K_SEM_TAKE_K
            rts

; SEM_RELEASE: give one back to semaphore .A: to the next task that waits for it, or to its count.  OUT: C = 0; or
; C = 1, .A = E_INVAL, E_PERM (a mutex this task doesn't hold), E_RANGE (its count is 255)
K_SEM_RELEASE:
            KCALL_FAR   K_SEM_RELEASE_K
            rts

; SEM_FREE: free semaphore .A; its waiters wake (to E_INVAL).  OUT: C = 0; or C = 1, .A = E_INVAL
K_SEM_FREE:
            KCALL_FAR   K_SEM_FREE_K
            rts

; ---- In the kernel task (KCALLs): .Y = the calling task

K_SEM_NEW_K:
            sta         K0_TMP                              ; Its count
            txa
            and         #SEM_MUTEX
            sta         K0_TMP3                             ; Its flags
            beq         :+
            lda         #1                                  ; (A mutex: 1)
            sta         K0_TMP
:
            ldx         #0                                  ; A free one, from the lowest
@find:
            lda         K_SEM_MAKER,X
            bmi         @found                              ; ($FF: free)
            inx
            cpx         #SEM_MAX
            bne         @find
            FAIL        E_NOMEM

@found:
            tya
            sta         K_SEM_MAKER,X
            lda         K0_TMP
            sta         K_SEM_COUNT,X
            lda         K0_TMP3
            sta         K_SEM_FLAGS,X
            lda         #$FF
            sta         K_SEM_HOLDER,X
            stz         K_SEM_WAITLO,X
            stz         K_SEM_WAITHI,X
            stz         K_SEM_LAST,X
            txa
            clc
            rts

; Take one of semaphore .A: the one the task was given as it waited; or one of the count.  If there's none and .X <> 0,
; the task joins its waiters (it waits itself: SEM_ACQUIRE).  OUT: C = 0; or C = 1, .A = E_INVAL, E_BUSY, E_AGAIN
; (none)
K_SEM_TAKE_K:
            stx         K0_TMP3
            jsr         s_sem
            bcs         @inval
            txa                                             ; Given to it already (a mutex: it's the holder)?
            cmp         K_SEM_GIVEN,Y
            bne         :+
            lda         #$FF
            sta         K_SEM_GIVEN,Y
            clc
            rts
:
            tya                                             ; (A mutex this task holds already?)
            cmp         K_SEM_HOLDER,X
            beq         @busy
            lda         K_SEM_COUNT,X
            beq         @none
            dec         K_SEM_COUNT,X
            lda         K_SEM_FLAGS,X
            and         #SEM_MUTEX
            beq         :+
            tya
            sta         K_SEM_HOLDER,X                      ; (A mutex: its holder)
:
            clc
            rts

@none:
            lda         K0_TMP3
            beq         @again
            jsr         s_join
@again:
            FAIL        E_AGAIN

@inval:
            FAIL        E_INVAL

@busy:
            FAIL        E_BUSY

; The task no longer waiting for semaphore .A (a note ended its wait, or its time came); one it was given meanwhile is
; given back.  OUT: C = 0
K_SEM_UNWAIT_K:
            jsr         s_sem
            bcs         @done                               ; (Freed meanwhile: no waiters)
            jsr         s_leave
            txa
            cmp         K_SEM_GIVEN,Y
            bne         @done
            jsr         s_back
@done:
            clc
            rts

K_SEM_RELEASE_K:
            jsr         s_sem
            bcs         @inval
            lda         K_SEM_FLAGS,X
            and         #SEM_MUTEX
            beq         @count
            tya                                             ; A mutex: this task its holder?
            cmp         K_SEM_HOLDER,X
            bne         @perm
@count:
            lda         K_SEM_COUNT,X
            inc         a
            beq         @range
            jsr         s_give
            clc
            rts

@inval:
            FAIL        E_INVAL

@perm:
            FAIL        E_PERM

@range:
            FAIL        E_RANGE

K_SEM_FREE_K:
            jsr         s_sem
            bcs         @inval
            jsr         s_free
            clc
            rts

@inval:
            FAIL        E_INVAL

; A task's end (K_EXIT_K, FARCALL): task .Y's semaphores freed, the mutexes it holds given back, and one it was given
; that it hasn't found yet; and it no longer a waiter.  Keeps K0_TMP (K_EXIT_K's)
K_SEM_EXIT:
            ldx         #SEM_MAX - 1
@sem:
            lda         K_SEM_MAKER,X
            bmi         @next                               ; (Free)
            jsr         s_leave
            tya
            cmp         K_SEM_MAKER,X
            bne         :+
            jsr         s_free                              ; Its own
            bra         @next
:
            cmp         K_SEM_HOLDER,X                      ; A mutex it holds, or was given
            beq         @back
            txa                                             ; One of a count, given to it
            cmp         K_SEM_GIVEN,Y
            bne         @next
@back:
            jsr         s_back
@next:
            dex
            bpl         @sem
            rts

; ---- The helpers (in the kernel task)

; What task .Y has of semaphore .X (one it was given, a mutex it holds) given back: to the next that waits for it, or to
; its count.  Keeps .X, .Y.  Modifies .A
s_back:
            txa
            cmp         K_SEM_GIVEN,Y                       ; (Not another it was given, while it holds this one)
            bne         :+
            lda         #$FF
            sta         K_SEM_GIVEN,Y
:
            phy
            jsr         s_give
            ply
            rts

; One given back to semaphore .X: to the next task that waits for it, after the last it went to: it has it from now on,
; and it's woken to find it.  Or, with none waiting, to the count.  Keeps .X.  Modifies .A, .Y
s_give:
            lda         #$FF
            sta         K_SEM_HOLDER,X                      ; (A mutex: nobody's, a moment)
            lda         K_SEM_WAITLO,X
            ora         K_SEM_WAITHI,X
            bne         :+
            inc         K_SEM_COUNT,X
            rts
:
            ldy         K_SEM_LAST,X                        ; .Y = the task
@next:
            iny
            tya
            and         #TASKS - 1
            tay
            jsr         s_bit                               ; Does it wait for it?
            bcs         @high
            and         K_SEM_WAITLO,X
            bra         :+
@high:
            and         K_SEM_WAITHI,X
:
            beq         @next
            jsr         s_leave                             ; It's its own
            txa
            sta         K_SEM_GIVEN,Y
            tya
            sta         K_SEM_LAST,X
            lda         K_SEM_FLAGS,X
            and         #SEM_MUTEX
            beq         :+
            tya
            sta         K_SEM_HOLDER,X
:
            tya
            FARCALL     K_WAKE
            rts

; Semaphore .X freed: nobody's, none given of it (a new one can have its number), its waiters woken to find it gone.
; Keeps .X, .Y.  Modifies .A, K_PTR
s_free:
            phy
            lda         #$FF
            sta         K_SEM_MAKER,X
            ldy         #TASKS - 1
@given:
            txa
            cmp         K_SEM_GIVEN,Y
            bne         :+
            lda         #$FF
            sta         K_SEM_GIVEN,Y
:
            dey
            bpl         @given
            jsr         s_wake
            ply
            rts

; Semaphore .A in use?  OUT: C = 0, .X = it; or C = 1.  Keeps .Y
s_sem:
            cmp         #SEM_MAX
            bcs         @no
            tax
            lda         K_SEM_MAKER,X
            bmi         @no
            clc
            rts

@no:
            sec
            rts

; Task .Y's bit among the waiters.  OUT: .A = it; C = 1, in K_SEM_WAITHI (tasks 8-15).  Keeps .X, .Y
s_bit:
            phy
            tya
            and         #7
            tay
            lda         S_BIT8,Y
            ply
            cpy         #8
            rts

; Task .Y one of semaphore .X's waiters.  Keeps .X, .Y.  Modifies .A
s_join:
            jsr         s_bit
            bcs         :+
            ora         K_SEM_WAITLO,X
            sta         K_SEM_WAITLO,X
            rts
:
            ora         K_SEM_WAITHI,X
            sta         K_SEM_WAITHI,X
            rts

; Task .Y no longer one of semaphore .X's waiters.  Keeps .X, .Y.  Modifies .A
s_leave:
            jsr         s_bit
            eor         #$FF
            bcs         :+
            and         K_SEM_WAITLO,X
            sta         K_SEM_WAITLO,X
            rts
:
            and         K_SEM_WAITHI,X
            sta         K_SEM_WAITHI,X
            rts

; Semaphore .X's waiters woken (WAKE: each looks again), and none now.  Keeps .X.  Modifies .A, .Y, K_PTR
s_wake:
            lda         K_SEM_WAITLO,X
            sta         K_PTR
            lda         K_SEM_WAITHI,X
            sta         K_PTR + 1
            stz         K_SEM_WAITLO,X
            stz         K_SEM_WAITHI,X
            ldy         #0                                  ; .Y = the task
@task:
            lda         K_PTR                               ; (None left?)
            ora         K_PTR + 1
            beq         @done
            lsr         K_PTR + 1
            ror         K_PTR
            bcc         @next
            tya
            FARCALL     K_WAKE                              ; (Keeps .A, .X, .Y)
@next:
            iny
            bra         @task

@done:
            rts

.segment "KRODATA_P2"

S_BIT8:     .byte       $01, $02, $04, $08, $10, $20, $40, $80
