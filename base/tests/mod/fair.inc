; ****************************************************************************
; fair.inc - for the tests that tasks take turns at one thing (t_fair: a server; t_semfair: a mutex), each having it
; till past the next tick of the clock, so that it's never free as the clock's tick has the scheduler look: a task
; that waited while another asked again at once waited for seconds.  A turn alone; beside a child that takes turn after
; turn; beside two; beside one in the foreground (TASKFORE), which has eight ticks in nine; and each child has its
; turns too.  The module, run as init, defines FAIR_NAME (its name) before this, and
;   fair_setup  what's needed first, in the parent and in each child (its answer: C, .A, the parent's first check)
;   turn        one turn: OUT: C = 1, an error
;   fair_more   the parent's own checks, after these
;   fair_child  a child of its own (args' letter: none of these)
; Its children are itself, started with an argument:
;   "l"         turn after turn for LOOP_T ticks: end with how many (255 at most; 0: an error)

READS           = 8                                         ; The turns the longest is taken of
LOOP_T          = 200                                       ; How long a child goes on (ticks: a second)

.zeropage
argp:       .res        2
n:          .res        1
t0:         .res        1                                   ; A tick count (its low byte)
longest:    .res        1                                   ; The longest turn (ticks)
calls:      .res        1                                   ; (A child's: its turns)
fewest:     .res        1                                   ; The fewer of the children's

.code
main:
            MOVR        argp, r0
            lda         (argp)
            beq         parent
            jsr         fair_setup
            lda         (argp)
            cmp         #'l'
            beq         :+
            jmp         fair_child
:
            jmp         child

parent:
            stz         T_FAILS
            jsr         fair_setup
            EXPECT_OK   "what's shared is there"

            jsr         turns
            cmp         #3
            bcc         :+
            NOTOK       "a turn alone: 2 ticks at most"
            bra         @one
:           OK          "a turn alone: 2 ticks at most"

@one:
            jsr         spawn
            jsr         settle
            jsr         turns
            cmp         #5
            bcc         :+
            NOTOK       "beside a task that asks again and again: 4 ticks at most"
            bra         @its
:           OK          "beside a task that asks again and again: 4 ticks at most"
@its:
            jsr         wait_kid
            cmp         #100
            bcs         :+
            NOTOK       "that task had its turns: 100 in 200 ticks at least"
            bra         @two
:           OK          "that task had its turns: 100 in 200 ticks at least"

@two:
            jsr         spawn
            jsr         spawn
            jsr         settle
            jsr         turns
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
            NOTOK       "each of the two had its turns: 50 at least"
            bra         @fore
:           OK          "each of the two had its turns: 50 at least"

@fore:
            jsr         spawn
            ldx         #1
            jsr         TASKFORE
            jsr         settle                              ; (Nothing printed till that child's done: a line would
            jsr         turns                               ;   take as long as it goes on)
            sta         n
            jsr         wait_kid
            sta         fewest
            lda         n                                   ; (FORE_RUN ticks at most before each turn of ours, then
            cmp         #FORE_RUN * 2 + 4                   ;   another's to end, and ours)
            bcc         :+
            NOTOK       "beside one in the foreground: 19 ticks at most"
            bra         @fores
:           OK          "beside one in the foreground: 19 ticks at most"
@fores:
            lda         fewest
            cmp         #90
            bcs         :+
            NOTOK       "and it had its turns: 90 at least"
            bra         @more
:           OK          "and it had its turns: 90 at least"
@more:
            jsr         fair_more
            DONE        FAIR_NAME

; ---- The parent's helpers

; READS turns.  OUT: .A = the longest (ticks)
turns:
            stz         longest
            lda         #READS
            sta         n
@turn:
            jsr         TICKS
            sta         t0
            jsr         turn
            jsr         TICKS
            sec
            sbc         t0
            cmp         longest
            bcc         :+
            sta         longest
:
            dec         n
            bne         @turn
            lda         longest
            rts

; Start a child: "l"; or its arguments at .A, .X (low, high)
spawn:
            lda         #<s_loop
            ldx         #>s_loop
spawn_args:
            sta         r1
            stx         r1 + 1
            LDR         r0, s_self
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

; ---- A child
child:
            stz         calls
            jsr         TICKS
            sta         t0
@loop:
            jsr         turn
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
            bra         end

@error:
            lda         #0
end:                                                        ; End with code .A
            stz         r0
            stz         r0 + 1
            jmp         EXITS

.rodata
s_self:     .byte       "#m/", FAIR_NAME, 0
s_loop:     .byte       "l", 0, 0
