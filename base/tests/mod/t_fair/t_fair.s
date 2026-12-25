; ****************************************************************************
; t_fair - a server's callers take turns (SCALL, ST_BLOCKED: call.s), run as init.  A task that finds a server busy
; waits till the scheduler sees it free; a program that calls that server again as soon as its call is done used
; to have it nearly every time the scheduler looked, and the one that waited, waited for seconds.  Here it's certain
; (fair.inc's checks): a turn is a read of #T/tick (t_srv's), which goes on till past the next tick of the clock, so
; the server is busy at every tick.

.include "hydra.inc"
.include "hw.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "testlib.inc"

.define     FAIR_NAME   "t_fair"

            HYX2_PROGRAM FAIR_NAME, main

.include "fair.inc"

.zeropage
fd:         .res        1                                   ; #T/tick

.bss
buf:        .res        1

.code
fair_setup:
            LDR         r0, s_tick
            lda         #O_READ
            jsr         OPEN
            sta         fd
fair_more:
            rts

turn:
            LDR         r0, buf
            LDR         r1, 1
            lda         fd
            jmp         READ

fair_child:                                                 ; (None of its own)
            lda         #$EE
            jmp         end

.rodata
s_tick:     .byte       "#T/tick", 0
