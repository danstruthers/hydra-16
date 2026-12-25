; ****************************************************************************
; t_fair - a server's callers take turns (SCALL, ST_BLOCKED: call.s), run as init.  A task that finds a server busy
; waits till the scheduler sees it free; a program that calls that server again as soon as its call is done used
; to have it nearly every time the scheduler looked, and the one that waited, waited for seconds.  Here it's certain:
; each read of #T/tick (t_srv's) goes on till past the next tick of the clock, so the server is busy at every tick.
; Read alone; beside a child that reads it again and again; beside two; beside one in the foreground (TASKFORE), which
; has eight ticks in nine; and each child has its turns too.  Its children are itself, started with an argument:
;   "l"         read #T/tick again and again for LOOP_T ticks: end with how many times (255 at most; 0: an error)

.include "hydra.inc"
.include "hw.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "testlib.inc"

            HYX2_PROGRAM "t_fair", main

READS           = 8                                         ; The reads the longest is taken of
LOOP_T          = 200                                       ; How long a child goes on (ticks: a second)

.zeropage
argp:       .res        2
fd:         .res        1                                   ; #T/tick
n:          .res        1
t0:         .res        1                                   ; A tick count (its low byte)
longest:    .res        1                                   ; The longest read (ticks)
calls:      .res        1                                   ; (A child's: its reads)
fewest:     .res        1                                   ; The fewer of the children's

.bss
buf:        .res        1

.code
main:
            MOVR        argp, r0
            LDR         r0, s_tick
            lda         #O_READ
            jsr         OPEN
            sta         fd
            lda         (argp)
            beq         parent
            jmp         child

parent:
            stz         T_FAILS
            lda         fd
            EXPECT_OK   "OPEN #T/tick"

            jsr         reads
            cmp         #3
            bcc         :+
            NOTOK       "read alone: 2 ticks at most"
            bra         @one
:           OK          "read alone: 2 ticks at most"

@one:
            jsr         spawn
            jsr         settle
            jsr         reads
            cmp         #5
            bcc         :+
            NOTOK       "beside a task that reads it again and again: 4 ticks at most"
            bra         @its
:           OK          "beside a task that reads it again and again: 4 ticks at most"
@its:
            jsr         wait_kid
            cmp         #100
            bcs         :+
            NOTOK       "that task had its turns: 100 reads in 200 ticks at least"
            bra         @two
:           OK          "that task had its turns: 100 reads in 200 ticks at least"

@two:
            jsr         spawn
            jsr         spawn
            jsr         settle
            jsr         reads
            cmp         #7
            bcc         :+
            NOTOK       "beside two of them: 6 ticks at most"
            bra         @theirs
:           OK          "beside two of them: 6 ticks at most"
@theirs:
            jsr         wait_kid
            sta         fewest
            jsr         wait_kid
            cmp         fewest
            bcs         :+
            sta         fewest
:
            lda         fewest
            cmp         #50
            bcs         :+
            NOTOK       "each of the two had its turns: 50 reads at least"
            bra         @fore
:           OK          "each of the two had its turns: 50 reads at least"
@fore:
            jsr         spawn
            ldx         #1
            jsr         TASKFORE
            jsr         settle                              ; (Nothing printed till that child's done: a line would
            jsr         reads                               ;   take as long as it goes on)
            sta         n
            jsr         wait_kid
            sta         fewest
            lda         n                                   ; (FORE_RUN ticks at most before each turn of ours, then a
            cmp         #FORE_RUN * 2 + 4                   ;   call to end, and ours)
            bcc         :+
            NOTOK       "beside one in the foreground: 19 ticks at most"
            bra         @fores
:           OK          "beside one in the foreground: 19 ticks at most"
@fores:
            lda         fewest
            cmp         #100
            bcs         :+
            NOTOK       "and it had its turns: 100 reads at least"
            bra         @done
:           OK          "and it had its turns: 100 reads at least"
@done:

            DONE        "t_fair"

; ---- The parent's helpers

; Read #T/tick READS times.  OUT: .A = the longest (ticks)
reads:
            stz         longest
            lda         #READS
            sta         n
@read:
            jsr         TICKS
            sta         t0
            jsr         read
            jsr         TICKS
            sec
            sbc         t0
            cmp         longest
            bcc         :+
            sta         longest
:
            dec         n
            bne         @read
            lda         longest
            rts

; Start a child ("l")
spawn:
            LDR         r0, s_self
            LDR         r1, s_loop
            lda         #0
            jmp         SPAWN

; A moment for the children to begin
settle:
            lda         #20
            ldx         #0
            jmp         SLEEP

; Wait for a child to end.  OUT: .A = its exit code
wait_kid:
            stz         r0
            stz         r0 + 1
            lda         #$FF
            jsr         WAIT
            txa
            rts

; Read #T/tick once: it's READ's answer
read:
            LDR         r0, buf
            LDR         r1, 1
            lda         fd
            jmp         READ

; ---- A child
child:
            stz         calls
            jsr         TICKS
            sta         t0
@loop:
            jsr         read
            bcs         @error
            inc         calls
            bne         :+
            dec         calls
:
            jsr         TICKS
            sec
            sbc         t0
            cmp         #LOOP_T
            bcc         @loop
            lda         calls
            bra         @end

@error:
            lda         #0
@end:
            stz         r0
            stz         r0 + 1
            jmp         EXITS

.rodata
s_self:     .byte       "#m/t_fair", 0
s_loop:     .byte       "l", 0, 0
s_tick:     .byte       "#T/tick", 0
