; ****************************************************************************
; t_drvstart - DRIVER_START, run as init with t_late: a driver started after the boot, its device there as the call
; ends, its arguments; each way it fails (not there, not a driver, its init's error, too many arguments, no task),
; the task free again; a driver whose init goes on (SRV_NAP), and one whose init never ends

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "testlib.inc"

            HYX2_PROGRAM "t_drvstart", main

ST_IDLE         = 4             ; (The kernel's: TI_STATE, a driver between calls)

.zeropage
task:       .res        1
fd:         .res        1
n:          .res        1
t0:         .res        2

.bss
buf:        .res        64
info:       .res        TI_SIZE

.code

; DRIVER_START name with the arguments at label
.macro DSTART   name, label
            LDR         r0, name
            LDR         r1, label
            jsr         DRIVER_START
.endmacro

main:
            stz         T_FAILS
            ldx         #3                                  ; Fds 0-2: the console
:
            phx
            LDR         r0, s_cons
            lda         #O_RDWR
            jsr         OPEN
            plx
            dex
            bne         :-

; ---- Not started by the boot
            LDR         r0, s_largs
            lda         #O_READ
            jsr         OPEN
            EXPECT_ERR  E_NODEV, "the boot didn't start it: no #L"

; ---- The boot's: no arguments (kdev's, task E's)
            LDR         r0, s_kargs
            jsr         rdargs
            EXPECT_A    LF, "a driver of the boot's: no arguments"

; ---- Started, with no arguments
            LDR         r0, s_late
            stz         r1
            stz         r1 + 1
            jsr         DRIVER_START
            sta         task
            EXPECT_OK   "DRIVER_START, no arguments"
            LDR         r0, s_largs
            jsr         rdargs
            EXPECT_A    LF, "its device there at once, and its arguments none"
            jsr         taskinfo
            lda         info + TI_TYPE
            EXPECT_A    HT_DRIVER, "a driver"
            lda         info + TI_STATE
            EXPECT_A    ST_IDLE, "idle"
            lda         info + TI_PARENT
            EXPECT_A    $FF, "nobody's child"
            lda         info + TI_NAME + 2
            EXPECT_A    'l', "its name the module's"
            lda         task
            EXPECT_A    $0D, "in the highest free task"
            LDR         r0, buf
            lda         #$FF
            jsr         WAIT
            EXPECT_ERR  E_CHILD, "nothing for WAIT"

; ---- The same letter again: its init's error
            LDR         r0, s_late
            stz         r1
            stz         r1 + 1
            jsr         DRIVER_START
            EXPECT_ERR  E_EXIST, "again: SRV_REGISTER's error, the letter taken"
            lda         #$0C
            sta         task
            jsr         taskinfo
            lda         info + TI_STATE
            EXPECT_A    0, "its task free again"

; ---- A path's name, and arguments
            DSTART      s_mlate, a_ok
            sta         task
            EXPECT_OK   "#m/t_late, with arguments"
            LDR         r0, s_margs
            jsr         rdargs
            EXPECT_A    'o', "its arguments: the first"
            lda         buf + 2
            EXPECT_A    'M', "the second"
            lda         buf + 4
            EXPECT_A    'x', "the third"
            lda         buf + 7
            EXPECT_A    LF, "and no more"
            lda         task
            EXPECT_A    $0C, "the next task down"

; ---- Its errors
            LDR         r0, s_nosuch
            stz         r1
            stz         r1 + 1
            jsr         DRIVER_START
            EXPECT_ERR  E_NOENT, "a module that isn't there: E_NOENT"
            LDR         r0, s_prog
            stz         r1
            stz         r1 + 1
            jsr         DRIVER_START
            EXPECT_ERR  E_NOEXEC, "a program: E_NOEXEC"
            LDR         r0, s_long
            stz         r1
            stz         r1 + 1
            jsr         DRIVER_START
            EXPECT_ERR  E_NOENT, "a name that only starts like one's (more than 11 characters): E_NOENT"
            ldx         #0                                  ; (An argument of 200 characters)
            lda         #'a'
:
            sta         big,X
            inx
            cpx         #200
            bne         :-
            stz         big,X
            stz         big + 1,X
            DSTART      s_late, big
            EXPECT_ERR  E_TOOBIG, "too many arguments: E_TOOBIG"
            DSTART      s_late, a_fail
            EXPECT_ERR  E_NODEV, "its init failed: the init's error"
            LDR         r0, s_nargs
            lda         #O_READ
            jsr         OPEN
            EXPECT_ERR  E_NODEV, "and its letter gone"
            DSTART      s_late, a_zero
            EXPECT_ERR  E_NODEV, "its init failed with no error: E_NODEV"
            LDR         r0, buf
            lda         #$FF
            jsr         WAIT
            EXPECT_ERR  E_CHILD, "nothing for WAIT from those"

; ---- An init that goes on
            DSTART      s_late, a_nap
            EXPECT_OK   "an init that goes on (SRV_NAP): started"
            LDR         r0, s_nargs
            jsr         rdargs
            EXPECT_A    'n', "and it serves"
            LDR         r0, s_nnaps
            jsr         rdargs
            cmp         #1
            lda         #0
            rol
            EXPECT_A    1, "its short naps going on"
            jsr         TICKS                               ; Their beginnings, with calls to it all the while: a
            sta         t0                                  ;   call that gets in as one begins has its zero page, and
            stx         t0 + 1                              ;   must leave it its length
@naps:
            lda         #$FF
            sta         buf + 1
            LDR         r0, s_nnaps
            jsr         rdargs
            beq         @napped
            inc         n                                   ; (A little longer each time round, or the calls can keep
            ldx         n                                   ;   step with the tick, and the naps never end)
:
            dex
            bne         :-
            jsr         TICKS
            sec
            sbc         t0
            txa
            sbc         t0 + 1
            cmp         #8                                  ; (2048 ticks at most)
            bcc         @naps
@napped:
            lda         buf
            EXPECT_A    0, "called all the while: its naps all over"
            lda         buf + 1
            EXPECT_A    0, "and none shorter or longer than it should be"

; ---- An init that never ends: given up waiting for, 2 seconds on or so
            jsr         TICKS
            sta         t0
            stx         t0 + 1
            DSTART      s_late, a_hang
            sta         task
            EXPECT_OK   "an init that never ends: the call does"
            jsr         TICKS
            sec
            sbc         t0
            txa
            sbc         t0 + 1
            cmp         #3
            bcs         :+
            cmp         #1
            bcc         :+
            OK          "in 1.3 to 3.8 seconds"
            bra         :++
:
            NOTOK       "in 1.3 to 3.8 seconds"
:
            jsr         taskinfo
            lda         info + TI_PARENT
            EXPECT_A    $FF, "nobody's child"

; ---- No task: every one left taken
            stz         n
@fill:
            clc                                             ; (A letter each: 0, 1 ...)
            lda         n
            adc         #'0'
            sta         a_more + 2
            DSTART      s_late, a_more
            bcs         @full
            inc         n
            lda         n
            cmp         #16
            bne         @fill
@full:
            EXPECT_ERR  E_NOTASK, "no task free: E_NOTASK"
            lda         n
            EXPECT_A    8, "task 2 the last"

            DONE        "t_drvstart"

; The file at r0 read into buf.  OUT: .A = its first byte (an error: 0)
rdargs:
            stz         buf
            lda         #O_READ
            jsr         OPEN
            bcs         @none
            sta         fd
            LDR         r0, buf
            LDR         r1, 64
            lda         fd
            jsr         READ
            lda         fd
            jsr         CLOSE
@none:
            lda         buf
            rts

taskinfo:
            LDR         r0, info
            lda         task
            jmp         TASKINFO

.bss
big:        .res        202

.data
a_more:     .byte       "o", 0, "0", 0, 0

.rodata
s_cons:     .byte       "#c/cons", 0
s_late:     .byte       "t_late", 0
s_mlate:    .byte       "#m/t_late", 0
s_nosuch:   .byte       "nosuch", 0
s_prog:     .byte       "t_drvstart", 0
s_long:     .byte       "kdev567890123", 0
s_kargs:    .byte       "#p/14/args", 0
s_largs:    .byte       "#L/args", 0
s_margs:    .byte       "#M/args", 0
s_nargs:    .byte       "#N/args", 0
s_nnaps:    .byte       "#N/naps", 0
a_ok:       .byte       "o", 0, "M", 0, "xy", 0, 0
a_fail:     .byte       "f", 0, "N", 0, 0
a_zero:     .byte       "z", 0, 0
a_nap:      .byte       "n", 0, "N", 0, 0
a_hang:     .byte       "h", 0, "H", 0, 0
