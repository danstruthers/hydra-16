; ****************************************************************************
; t_kbwake - the screen's console waking a task by a key (consctl's wake), run as init with a Vera X: cons screen
; started, its window's keys raw and ringing a doorbell; then keys written to its /kbin, as kdev writes the
; keyboard's, while nothing's asked of the console (nobody reads there), a few ticks further apart each time: each
; rings the doorbell within 3 ticks, not at the console's next look at the time (20 ticks: SCR_NAP), and is there to
; read; two keys in one write ring it once; none after wake off.  Its report goes out on the serial port raw (#c/ser).

.include "hydra.inc"
.include "hw.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "testlib.inc"

            HYX2_PROGRAM "t_kbwake", main

KEYS        = 8                                             ; Keys written, one at a time ...
STEP        = 5                                             ;   each this many ticks later than the last after its read
RING        = 3                                             ; Ticks a ring may take

.zeropage
cn:         .res        1                                   ; #k/cons, read without waiting ...
ctl:        .res        1                                   ;   /consctl ...
kb:         .res        1                                   ;   and /kbin
sem:        .res        1                                   ; The doorbell
n:          .res        1                                   ; The key's number ...
late:       .res        1                                   ;   how many rang nothing in time ...
wrong:      .res        1                                   ;   and how many weren't there to read
nap:        .res        1

.bss
buf:        .res        16

.code

; Open path (a label) with mode.  OUT: .A = the fd, C
.macro OPEN_  path, mode
            LDR         r0, path
            lda         #mode
            jsr         OPEN
.endmacro

; Write len bytes at label to fd.  OUT: .A/.X, C
.macro WRITE_ fdv, label, len
            LDR         r0, label
            LDR         r1, len
            lda         fdv
            jsr         WRITE
.endmacro

; Read a byte from the window.  OUT: buf, .A/.X, C
.macro READ1
            LDR         r0, buf
            LDR         r1, 1
            lda         cn
            jsr         READ
.endmacro

main:
            stz         T_FAILS
            LDR         r0, s_ser                           ; Fds 0-2: the serial port, raw
            lda         #O_WRITE
            jsr         OPEN
            lda         #0
            jsr         DUP
            lda         #0
            jsr         DUP
            LDR         r0, s_mcons                         ; ---- cons screen, till its window's there
            LDR         r1, s_screen
            jsr         DRIVER_START
            EXPECT_OK   "DRIVER_START #m/cons screen"
            lda         #100                                ; (Five seconds at most)
            sta         n
@there:
            lda         #10
            ldx         #0
            jsr         SLEEP
            OPEN_       s_cons, O_READ | O_NONBLOCK
            sta         cn
            bcc         @is
            dec         n
            bne         @there
            sec
@is:
            EXPECT_OK   "OPEN #k/cons, not to wait"
            OPEN_       s_consctl, O_RDWR
            sta         ctl
            EXPECT_OK   "OPEN #k/consctl"
            OPEN_       s_kbin, O_WRITE
            sta         kb
            EXPECT_OK   "OPEN #k/kbin"
            lda         #0                                  ; ---- wake N
            ldx         #0
            jsr         SEM_NEW
            sta         sem
            EXPECT_OK   "SEM_NEW: a doorbell"
            WRITE_      ctl, s_rawon, 5
            EXPECT_OK   "consctl: rawon"
            lda         sem                                 ; (Below 10: the first made here)
            ora         #'0'
            sta         buf + 5
            ldx         #4
:
            lda         s_wake,X
            sta         buf,X
            dex
            bpl         :-
            WRITE_      ctl, buf, 6
            EXPECT_OK   "consctl: wake N (the doorbell)"
            stz         late
            stz         wrong
            stz         n
            lda         #40
            sta         nap
@key:
            lda         nap                                 ; ---- Each key: the console asleep on nothing asked ...
            ldx         #0
            jsr         SLEEP
            lda         n
            ora         #'a' & $F8                          ; (A grave accent, then a to g)
            sta         buf
            WRITE_      kb, buf, 1                          ;   as kdev writes it ...
            lda         sem
            ldx         #RING
            jsr         SEM_WAIT                            ;   rung in time?
            bcc         :+
            inc         late
            lda         sem                                 ; (Late: its ring taken when it comes)
            ldx         #100
            jsr         SEM_WAIT
:
            READ1                                           ;   and there
            bcs         @no
            cmp         #1
            bne         @no
            lda         n
            ora         #'a' & $F8
            cmp         buf
            beq         :+
@no:
            inc         wrong
:
            lda         nap
            clc
            adc         #STEP
            sta         nap
            inc         n
            lda         n
            cmp         #KEYS
            bne         @key
            lda         late
            EXPECT_A    0, "8 keys written to /kbin: each rang the doorbell within 3 ticks"
            lda         wrong
            EXPECT_A    0, "each there to read then"
            WRITE_      kb, s_two, 2                        ; ---- Two keys, one ring
            lda         sem
            ldx         #RING
            jsr         SEM_WAIT
            EXPECT_OK   "two keys in one write: rung"
            READ1
            lda         buf
            EXPECT_A    'y', "the first read"
            READ1
            lda         buf
            EXPECT_A    'z', "the second"
            lda         sem
            jsr         SEM_TRY
            EXPECT_ERR  E_AGAIN, "and rung once"
            WRITE_      ctl, s_off, 8                       ; ---- wake off
            EXPECT_OK   "consctl: wake off"
            WRITE_      kb, s_two, 1
            lda         sem
            ldx         #50
            jsr         SEM_WAIT
            EXPECT_ERR  E_AGAIN, "wake off: a key rings nothing"
            READ1
            lda         buf
            EXPECT_A    'y', "the key there all the same"
            DONE        "t_kbwake"

.rodata
s_ser:      .byte       "#c/ser", 0
s_mcons:    .byte       "#m/cons", 0
s_screen:   .byte       "screen", 0, 0
s_cons:     .byte       "#k/cons", 0
s_consctl:  .byte       "#k/consctl", 0
s_kbin:     .byte       "#k/kbin", 0
s_rawon:    .byte       "rawon"
s_wake:     .byte       "wake "
s_off:      .byte       "wake off"
s_two:      .byte       "yz"
