; ****************************************************************************
; t_alarm - ALARM (docs/design/plans/SCOPES.md, step 7b), run as init with t_child and t_late: the note :alarm at its
; time, in a loop that makes no call, and in one that only sleeps; one alarm in place of another, and none; no wait
; ended by one that comes meanwhile, nor by one that's on; another note beside it; the tick count's turns (its low 16
; bits, its low 24); a time long past; the default (a child's end, 142); gone after an EXEC; its errors; what one that's
; on costs.

.include "hydra.inc"
.include "hw.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "testlib.inc"

            HYX2_PROGRAM "t_alarm", main

.zeropage
got:        .res        1                                   ; The alarms the handler's had ...
other:      .res        1                                   ;   and the last other note
t0:         .res        2
t1:         .res        2
n:          .res        2
fd:         .res        1

.bss
msg:        .res        32
fds:        .res        3                                   ; (FD_WAIT's list: one file)

.code

.macro ALARMT   ticks
            lda         #<(ticks)
            ldx         #>(ticks)
            jsr         ALARM
.endmacro

.macro SLEEPT   ticks
            lda         #<(ticks)
            ldx         #>(ticks)
            jsr         SLEEP
.endmacro

; The tick count set by the harness (tests.js: the alarm test's TICKS_SET), as it sees ~ and the letter on the serial port
; (given ample time to)
.macro TICKSET  letter
            MARK        letter
            jsr         busy
            jsr         busy                                ; (Half the time each on a 2.0A board)
.endmacro

main:
            stz         T_FAILS
            stz         got
            ldx         #3                                  ; Fds 0-2: the console (not the pipe's)
:
            phx
            LDR         r0, s_cons
            lda         #O_RDWR
            jsr         OPEN
            plx
            dex
            bne         :-
            LDR         r0, handler
            jsr         NOTIFY

; ---- At its time
            ALARMT      0
            php
            sta         n
            stx         n + 1
            plp
            EXPECT_OK   "ALARM 0, none on"
            lda         n
            ora         n + 1
            EXPECT_A    0, "and there was none: 0"
            jsr         now
            ALARMT      20
            jsr         spin
            jsr         took
            jsr         near20
            EXPECT_A    1, "a loop that makes no call: the note 20 ticks on (to 22)"
            lda         got
            EXPECT_A    1, "one of them"
            ldx         #60
            jsr         idle
            lda         got
            EXPECT_A    1, "and no more after it"

            stz         got
            jsr         now
            ALARMT      20
:
            SLEEPT      1                                   ; (Never in its own code as the tick comes)
            lda         got
            beq         :-
            jsr         took
            jsr         near20
            EXPECT_A    1, "a loop that only sleeps: the same"

; ---- One in place of another; none
            stz         got
            ALARMT      200
            jsr         now
            ALARMT      20
            cpx         #0
            bne         @left
            cmp         #198
            bcc         @left
            lda         #1
@left:
            EXPECT_A    1, "one in place of another: the ticks that were left of it"
            jsr         spin
            jsr         took
            jsr         near20
            EXPECT_A    1, "the second's time"
            ldx         #250
            jsr         idle
            lda         got
            EXPECT_A    1, "and not the first's"
            stz         got
            ALARMT      10
            ALARMT      0
            cmp         #11
            bcs         :+
            cmp         #8
            bcc         :+
            lda         #1
:
            EXPECT_A    1, "ALARM 0: what was left"
            ldx         #30
            jsr         idle
            lda         got
            EXPECT_A    0, "and it doesn't come"

; ---- The waits
            jsr         now
            ALARMT      5
            SLEEPT      20
            jsr         took
            EXPECT_OK   "a SLEEP it comes in isn't ended by it"
            jsr         near20
            EXPECT_A    1, "(its whole time)"
            lda         got
            EXPECT_A    1, "and the handler has it as the call ends"

            stz         got                                 ; SEM_WAIT
            lda         #0
            ldx         #0
            jsr         SEM_NEW
            sta         fd
            jsr         now
            ALARMT      5
            lda         fd
            ldx         #20
            jsr         SEM_WAIT
            jsr         took
            EXPECT_ERR  E_AGAIN, "SEM_WAIT: its time, not the alarm's"
            jsr         near20
            EXPECT_A    1, "(its whole time)"
            lda         fd
            jsr         SEM_FREE
            lda         got
            EXPECT_A    1, "and the handler has it"

            stz         got                                 ; WAIT
            ALARMT      5
            LDR         r0, s_child
            LDR         r1, s_s14
            lda         #0
            jsr         SPAWN
            pha
            LDR         r0, msg
            pla
            jsr         WAIT
            EXPECT_OK   "WAIT for a child that takes longer"
            lda         got
            EXPECT_A    1, "and the handler has it"

            stz         got                                 ; FD_WAIT (a pipe: a look, for its count, then the wait)
            jsr         PIPE
            sta         fds + 1
            lda         #1
            sta         fds
            LDR         r0, fds
            lda         #0
            tax
            jsr         FD_WAIT
            jsr         now
            ALARMT      5
            LDR         r0, fds
            lda         #20
            ldx         #0
            jsr         FD_WAIT
            jsr         took
            EXPECT_A    0, "FD_WAIT: its time, nothing to read"
            jsr         near20
            EXPECT_A    1, "(its whole time)"
            lda         got
            EXPECT_A    1, "and the handler has it"

            stz         got                                 ; One on through waits, not yet come: none ended
            ALARMT      1000
            jsr         now
            SLEEPT      20
            jsr         took
            EXPECT_OK   "a SLEEP with one on that hasn't come"
            jsr         near20
            EXPECT_A    1, "(its whole time)"
            lda         got
            EXPECT_A    0, "and no note"

; ---- Another note beside it
            stz         other
            lda         #1
            ldx         #17
            jsr         NOTE
            lda         other
            EXPECT_A    17, "another note, one on: the handler has it"
            lda         got
            EXPECT_A    0, "and no alarm"
            jsr         now
            ALARMT      0
            cpx         #>900
            bcc         :+
            lda         #1
:
            EXPECT_A    1, "and the alarm still on"

; ---- The tick count's turns
            stz         got
            TICKSET     "~a"                                ; ($0000FFC0)
            jsr         now
            ALARMT      100
            jsr         spin
            jsr         took
            jsr         near100
            EXPECT_A    1, "over the turn of the count's low 16 bits"
            stz         got
            TICKSET     "~b"                                ; ($00FFFFC0)
            jsr         now
            ALARMT      100
            jsr         spin
            jsr         took
            jsr         near100
            EXPECT_A    1, "over the turn of its low 24"
            stz         got
            TICKSET     "~c"                                ; ($00012345)
            ALARMT      32767
            TICKSET     "~d"                                ; (40,000 on)
            ldx         #3
            jsr         idle
            lda         got
            EXPECT_A    1, "a time long past (40,000 ticks) as it's looked at"
            stz         got
            ALARMT      32767
            ldx         #3
            jsr         idle
            lda         got
            EXPECT_A    0, "and the longest there is, not come"

; ---- The errors
            ALARMT      32768
            EXPECT_ERR  E_INVAL, "ALARM 32768: E_INVAL"
            ALARMT      0
            cpx         #>32700
            bcc         :+
            lda         #1
:
            EXPECT_A    1, "and the one there was is still on"

; ---- The default; EXEC
            LDR         r0, s_child
            LDR         r1, s_a5
            lda         #0
            jsr         SPAWN
            pha
            LDR         r0, msg
            pla
            jsr         WAIT
            txa
            EXPECT_A    142, "with no handler: the end, 142"
            lda         msg
            EXPECT_A    'a', "and the message alarm"
            LDR         r0, s_child
            LDR         r1, s_aexec
            lda         #0
            jsr         SPAWN
            pha
            LDR         r0, msg
            pla
            jsr         WAIT
            txa
            EXPECT_A    0, "an EXEC with one on: gone, the new program ends by itself"

; ---- What it costs (the words out first)
            SLEEPT      200
            MARK        "<off"
            jsr         busy
            MARK        "off>"
            ALARMT      30000
            SLEEPT      200
            MARK        "<on"
            jsr         busy
            MARK        "on>"
            ALARMT      0
            OK          "(its cost: two loops timed)"
            DONE        "t_alarm"

; This task's note handler
handler:
            cmp         #NOTE_ALARM
            bne         :+
            inc         got
            clc
            rts
:
            sta         other
            clc
            rts

; t0 = the tick count now
now:
            jsr         TICKS
            sta         t0
            stx         t0 + 1
            rts

; t1 = the ticks since now.  Keeps .A, .X and the flags
took:
            php
            pha
            phx
            jsr         TICKS
            sec
            sbc         t0
            sta         t1
            txa
            sbc         t0 + 1
            sta         t1 + 1
            plx
            pla
            plp
            rts

; .A = 1 if t1 is 20 to 22 (near100: 100 to 102), else it
near100:
            sec
            lda         t1
            sbc         #80
            sta         t1
            bcs         near20
            dec         t1 + 1
near20:
            lda         t1 + 1
            bne         @no
            lda         t1
            cmp         #20
            bcc         @no
            cmp         #23
            bcs         @no
            lda         #1
            rts
@no:
            lda         t1
            rts

; A loop that makes no call, till the handler's had an alarm (or some 2 s)
spin:
            stz         n
            stz         n + 1
@loop:
            ldx         #20
:
            lda         got
            bne         @rts
            dex
            bne         :-
            inc         n
            bne         @loop
            inc         n + 1
            lda         n + 1
            cmp         #150
            bcc         @loop
@rts:
            rts

; .X ticks (about) with no call but TICKS
idle:
            stx         n
            jsr         TICKS
            sta         n + 1
:
            jsr         TICKS
            sec
            sbc         n + 1
            cmp         n
            bcc         :-
            rts

; Some 40 ticks' work
busy:
            ldy         #0
            ldx         #0
:
            nop
            nop
            nop
            dex
            bne         :-
            dey
            bne         :-
            rts

.rodata
s_cons:     .byte       "#c/cons", 0
s_child:    .byte       "#m/t_child", 0
s_s14:      .byte       "s14", 0, 0
s_a5:       .byte       "a05", 0, 0
s_aexec:    .byte       "A05", 0, 0
