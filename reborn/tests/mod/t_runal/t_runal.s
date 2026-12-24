; ****************************************************************************
; t_runal - ALARM and RUN (docs/design/plans/SCOPES.md, step 7b), run as init with a card (tests.js: runalarm): the
; caller's alarm waits while a program runs in its task (tests/ram/t_alprog), and comes once it has ended; the program's
; own ends the program, and is nobody else's; one it leaves on is gone with it.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "testlib.inc"

            HYX2_PROGRAM "t_runal", main

.zeropage
got:        .res        1                                   ; The alarms the handler's had
start:      .res        1

.code
; RUN t_alprog with the arguments at label.  OUT: as RUN's
.macro PROG     label
            LDR         r0, s_prog
            LDR         r1, label
            lda         #0
            jsr         RUN
.endmacro

.macro ALARMT   ticks
            lda         #<(ticks)
            ldx         #>(ticks)
            jsr         ALARM
.endmacro

main:
            stz         T_FAILS
            LDR         r0, s_hroot                         ; The namespace: the card at /sd
            LDR         r1, s_root
            lda         #MREPL
            jsr         BIND
            stz         r0
            stz         r0 + 1
            LDR         r1, s_sd
            ldx         #'f'
            lda         #MREPL
            jsr         MOUNT
            stz         got
            LDR         r0, handler
            jsr         NOTIFY
            PROG        s_s                                 ; (Loaded: the runs after it start at once)
            EXPECT_OK   "RUN"

            jsr         TICKS
            sta         start
            ALARMT      5
            PROG        s_s
            pha
            php
            jsr         TICKS
            sec
            sbc         start
            sta         start
            plp
            pla
            EXPECT_OK   "RUN with an alarm on, a program that takes longer"
            lda         start
            cmp         #20
            lda         #0
            rol
            EXPECT_A    1, "the program's whole time"
            lda         got
            EXPECT_A    1, "then the caller's handler has it"

            stz         got
            PROG        s_a
            EXPECT_A    142, "a program's own alarm ends it: 142"
            PROG        s_a
            lda         (r0)
            EXPECT_A    'a', "and its message alarm"
            lda         got
            EXPECT_A    0, "and the caller hasn't it"

            ALARMT      1000
            PROG        s_a
            EXPECT_A    142, "a program's own with the caller's on"
            ALARMT      0
            cpx         #>900
            lda         #0
            rol
            EXPECT_A    1, "the caller's still on after it"
            lda         got
            EXPECT_A    0, "and not come"

            PROG        s_l
            EXPECT_OK   "a program that leaves one on"
            jsr         TICKS
            sta         start
:
            jsr         TICKS
            sec
            sbc         start
            cmp         #30
            bcc         :-
            lda         got
            EXPECT_A    0, "gone with it"
            ALARMT      0
            EXPECT_A    0, "none on"
            DONE        "t_runal"

handler:
            cmp         #NOTE_ALARM
            bne         :+
            inc         got
:
            clc
            rts

.rodata
s_hroot:    .byte       "#/", 0
s_root:     .byte       "/", 0
s_sd:       .byte       "/sd", 0
s_prog:     .byte       "/sd/0/t_alprog", 0
s_s:        .byte       "s", 0, 0
s_a:        .byte       "a", 0, 0
s_l:        .byte       "l", 0, 0
