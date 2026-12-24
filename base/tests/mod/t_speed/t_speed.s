; ****************************************************************************
; t_speed - SPEED, run as init: this task's speed asked, set and put back, kept through far calls and a switch, and
; what it does (a loop's turns in 20 ticks); what it starts at its speed (SPAWN, EXEC), a child's own speed no other
; task's, and a driver fast whoever started it (t_late, started slow: its W is looked at by tests.js).  On a 1.8D board
; SPEED always answers SPEED_SLOW, and changes nothing.  Its children are itself, started with a letter:
;   "q"         end with SPEED_ASK's answer
;   "x"         EXEC t_speed "q"
;   "s"         SPEED_SLOW, a sleep (another task's turn), then end with SPEED_ASK's answer

.include "hydra.inc"
.include "hw.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "testlib.inc"

            HYX2_PROGRAM "t_speed", main

RUN_TICKS       = 20

.zeropage
fast:       .res        1                                   ; What's fast here: SPEED_FAST, or a 1.8D board's SPEED_SLOW
t0:         .res        1
nf:         .res        2                                   ; The loop's turns, fast ...
ns:         .res        2                                   ;   and slow
n:          .res        2

.bss
args:       .res        3

.code
main:
            lda         (r0)
            beq         parent
            jmp         child

parent:
            stz         T_FAILS
            ldx         #SPEED_FAST
            bit         BIOS_BOARD
            bmi         :+
            ldx         #SPEED_SLOW
:
            stx         fast

; ---- Asked, set, put back
            lda         #SPEED_ASK
            jsr         SPEED
            EXPECT_OK   "SPEED_ASK"
            lda         #SPEED_ASK
            jsr         SPEED
            eor         fast
            EXPECT_A    0, "init starts fast (a 1.8D board: slow, as ever)"
            jsr         count
            MOVR        nf, n
            lda         #SPEED_SLOW
            jsr         SPEED
            eor         fast
            EXPECT_A    0, "SPEED_SLOW: the speed it was"
            lda         #SPEED_ASK
            jsr         SPEED
            EXPECT_A    SPEED_SLOW, "then slow"
            jsr         count                               ; (TICKS, and a tick's switches)
            MOVR        ns, n
            LDR         r0, 0                               ; (A far call)
            jsr         NOTIFY
            lda         #2
            ldx         #0
            jsr         SLEEP
            lda         #3
            jsr         SPEED
            EXPECT_ERR  E_INVAL, "no such speed: E_INVAL"
            lda         #SPEED_ASK
            jsr         SPEED
            EXPECT_A    SPEED_SLOW, "still slow, after a far call, a sleep and an error"

; ---- What it starts
            lda         #'q'
            jsr         kid
            EXPECT_A    SPEED_SLOW, "a child of a slow task: slow"
            lda         #'x'
            jsr         kid
            EXPECT_A    SPEED_SLOW, "and a program it EXECs"
            LDR         r0, s_late
            stz         r1
            stz         r1 + 1
            jsr         DRIVER_START
            EXPECT_OK   "a driver started by a slow task"
            lda         #SPEED_FAST
            jsr         SPEED
            EXPECT_A    SPEED_SLOW, "SPEED_FAST: the speed it was"
            lda         #'q'
            jsr         kid
            eor         fast
            EXPECT_A    0, "a child of a fast task: fast"
            lda         #'s'
            jsr         kid
            EXPECT_A    SPEED_SLOW, "a child that sets itself slow"
            lda         #SPEED_ASK
            jsr         SPEED
            eor         fast
            EXPECT_A    0, "its parent's as it was"

; ---- What it does: nf more than 1.5 times ns, or (1.8D) not
            lsr         ns + 1                              ; (ns / 2 ...)
            ror         ns
            LDR         n, 0
            ldx         #3                                  ; (n = ns + ns / 2: 3 times it)
:
            clc
            lda         n
            adc         ns
            sta         n
            lda         n + 1
            adc         ns + 1
            sta         n + 1
            dex
            bne         :-
            ldx         #0
            lda         n
            cmp         nf
            lda         n + 1
            sbc         nf + 1
            bcs         :+                                  ; (No more than 1.5 times)
            inx
:
            txa                                             ; (1: twice as fast: right on a 2.0A)
            eor         fast
            EXPECT_A    1, "twice the turns in the same ticks fast as slow (a 1.8D board: the same)"
            DONE        "t_speed"

; A child with letter .A, waited for.  OUT: .A = its exit code
kid:
            sta         args
            stz         args + 1
            stz         args + 2
            LDR         r0, s_self
            LDR         r1, args
            lda         #0
            jsr         SPAWN
            stz         r0
            stz         r0 + 1
            lda         #$FF
            jsr         WAIT
            txa
            rts

; n = the turns of a loop in RUN_TICKS ticks, from a tick's start
count:
            LDR         n, 0
            jsr         TICKS
            sta         t0
:
            jsr         TICKS
            cmp         t0
            beq         :-
            sta         t0
@turn:
            inc         n
            bne         :+
            inc         n + 1
:
            jsr         TICKS
            sec
            sbc         t0
            cmp         #RUN_TICKS
            bcc         @turn
            rts

; ---- A child
child:
            cmp         #'x'
            beq         @exec
            cmp         #'s'
            bne         @ask
            lda         #SPEED_SLOW
            jsr         SPEED
            lda         #3
            ldx         #0
            jsr         SLEEP
@ask:
            lda         #SPEED_ASK
            jsr         SPEED
@end:
            stz         r0
            stz         r0 + 1
            jmp         EXITS

@exec:
            LDR         r0, s_self
            LDR         r1, s_q
            jsr         EXEC
            ora         #$E0
            bra         @end

.rodata
s_self:     .byte       "#m/t_speed", 0
s_late:     .byte       "#m/t_late", 0
s_q:        .byte       "q", 0, 0
