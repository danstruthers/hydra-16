; ****************************************************************************
; t_semfair - the tasks waiting for a semaphore take turns (sem.s), run as init.  A release used to wake them all, the
; first to run taking it: a program that took a mutex again as soon as it gave it back had it each time, and the
; one that waited, waited for seconds; and of two waiting for a count, the same one had each that was given.  A mutex
; first (fair.inc's checks): a turn takes it, keeps it till past the next tick of the clock, and gives it back.
; Then a count of 0 that two children wait for, given GIVES of them one by one: each has its share.  A child:
;   "c"         SEM_ACQUIRE of the count, again and again till it's freed (E_INVAL): end with how many it had

.include "hydra.inc"
.include "hw.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "testlib.inc"

.define     FAIR_NAME   "t_semfair"

            HYX2_PROGRAM FAIR_NAME, main

.include "fair.inc"

MUTEX           = 0                                         ; The semaphores, as the parent makes them (the first two)
COUNT           = 1
GIVES           = 40

.bss
tick:       .res        1                                   ; The tick a turn began in

.code
fair_setup:
            lda         (argp)                              ; (The parent makes them: a child has them there)
            bne         @there
            lda         #1
            ldx         #SEM_MUTEX
            jsr         SEM_NEW
            bcs         @end
            lda         #0
            ldx         #0
            jsr         SEM_NEW
            bcs         @end
            cmp         #COUNT
            bne         @end                                ; (C = 1: not the numbers they're known by)
@there:
            clc
@end:
            rts

turn:
            lda         #MUTEX
            jsr         SEM_ACQUIRE
            bcs         @end
            jsr         TICKS                               ; Till past the next tick ...
            sta         tick
:
            jsr         TICKS
            cmp         tick
            beq         :-
            ldx         #8                                  ;   ... and 10,000 cycles more
            ldy         #0
:
            dey
            bne         :-
            dex
            bne         :-
            lda         #MUTEX
            jmp         SEM_RELEASE
@end:
            rts

; ---- A count two tasks wait for: each has its share of what's given
fair_more:
            lda         #<s_count
            ldx         #>s_count
            jsr         spawn_args
            lda         #<s_count
            ldx         #>s_count
            jsr         spawn_args
            jsr         settle
            lda         #GIVES
            sta         n
@give:
            lda         #COUNT
            jsr         SEM_RELEASE
            lda         #2                                  ; (Time for the one that has it to wait again)
            ldx         #0
            jsr         SLEEP
            dec         n
            bne         @give
            lda         #COUNT
            jsr         SEM_FREE
            jsr         wait_kid
            sta         n
            jsr         wait_kid
            sta         fewest
            clc
            adc         n
            EXPECT_A    GIVES, "a count given 40 times: the two that wait for it have them all"
            lda         fewest
            cmp         n
            bcc         :+
            lda         n
:
            EXPECT_A    GIVES / 2, "and each has half"
            rts

fair_child:
            stz         calls
@loop:
            lda         #COUNT
            jsr         SEM_ACQUIRE
            bcs         @done
            inc         calls
            bra         @loop

@done:
            lda         calls
            jmp         end

.rodata
s_count:    .byte       "c", 0, 0
