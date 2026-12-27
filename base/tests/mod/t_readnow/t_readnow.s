; ****************************************************************************
; t_readnow - READ_NOW (docs/design/plans/EVENTS.md, step 3), run as init with t_srv (#T): a read that gives what's
; there now, or E_AGAIN, of a file opened to wait: a pipe empty, with a little in it, with more than one request takes,
; at its end; the fd still waits in a READ after it; another fd of the same channel too; a file that always has
; something, its offset moved on; an fd that's non-blocking already; each error; a pipe and a server waited for at
; once (FD_WAIT), the wait ended by the one and the other read without a wait; and a thousand bytes a busy child writes,
; each looked for so, in order, none lost.  Its children are itself, started with an argument: a letter, then a hex
; byte (hh), as t_child's:
;   "b" hh      hh ticks later, a byte into fd 1
;   "k" hh      hh ticks later, "kick" to #T/ctl
;   "c" hh      hh times 4 bytes into fd 1, counting up from 0

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "testlib.inc"

            HYX2_PROGRAM "t_readnow", main

.zeropage
argp:       .res        2
param:      .res        1
rfd:        .res        1                                   ; A pipe's ends
wfd:        .res        1
tfd:        .res        1                                   ; #T/wait
ctl:        .res        1                                   ; #T/ctl
fd:         .res        1
n:          .res        1
next:       .res        1                                   ; The byte that comes next
bad:        .res        1
got:        .res        2
t0:         .res        2
el:         .res        2                                   ; The ticks since
res:        .res        2                                   ; A call's answer (an EXPECT_OK changes .A)

.bss
args:       .res        5
list:       .res        5
buf:        .res        600

.code
.macro OPEN_ path, mode
            LDR         r0, path
            lda         #mode
            jsr         OPEN
.endmacro

.macro WRITE_ fdv, label, len
            LDR         r0, label
            LDR         r1, len
            lda         fdv
            jsr         WRITE
.endmacro

; READ or READ_NOW: len bytes at most from fdv into buf.  OUT: .A/.X and res, C
.macro READ_ call, fdv, len
            LDR         r0, buf
            LDR         r1, len
            lda         fdv
            jsr         call
            sta         res
            stx         res + 1
.endmacro

.macro WAIT_ ticks
            LDR         r0, list
            lda         #<(ticks)
            ldx         #>(ticks)
            jsr         FD_WAIT
            sta         res
.endmacro

.macro KID_ letter, hh
            lda         #letter
            ldx         #hh
            jsr         spawn
.endmacro

main:
            MOVR        argp, r0
            lda         (argp)
            beq         parent
            jmp         child

parent:
            stz         T_FAILS
            ldx         #3                                  ; Fds 0-2: the console
:
            phx
            OPEN_       s_cons, O_RDWR
            plx
            dex
            bne         :-
            jsr         PIPE
            sta         rfd
            stx         wfd
            EXPECT_OK   "a pipe"
            OPEN_       s_wait, O_READ
            sta         tfd
            OPEN_       s_ctl, O_RDWR
            sta         ctl
            EXPECT_OK   "#T's files"

; ---- A pipe's read end, opened as PIPE opens it: to wait
            jsr         since
            READ_       READ_NOW, rfd, 8
            jsr         elapsed
            EXPECT_ERR  E_AGAIN, "nothing in it: E_AGAIN"
            jsr         at_once
            EXPECT_A    1, "and at once"
            ; (More than one request's worth asked for, and the pipe full, new: the first request has it all, the
            ; second finds nothing: what there was, not E_AGAIN)
            WRITE_      wfd, buf, 512
            READ_       READ_NOW, rfd, 600
            EXPECT_OK   "a full pipe, 600 bytes asked for"
            lda         res
            EXPECT_A    <512, "512 of them (the low byte)"
            lda         res + 1
            EXPECT_A    >512, "(and the high)"
            WRITE_      wfd, s_abc, 3
            LDR         r0, buf                             ; (Its length, by either end: what's in it)
            lda         rfd
            jsr         FSTAT
            lda         buf + SR_LENGTH
            EXPECT_A    3, "a pipe's length: the 3 bytes in it"
            LDR         r0, buf
            lda         wfd
            jsr         FSTAT
            lda         buf + SR_LENGTH
            EXPECT_A    3, "and by its other end"
            READ_       READ_NOW, rfd, 8
            EXPECT_OK   "3 bytes in it, 8 asked for"
            lda         res
            EXPECT_A    3, "it gives the 3"
            lda         buf + 2
            EXPECT_A    'c', "as they were written"
            READ_       READ_NOW, rfd, 8
            EXPECT_ERR  E_AGAIN, "then E_AGAIN"
            WRITE_      wfd, s_abc, 3
            READ_       READ_NOW, rfd, 2
            lda         res
            EXPECT_A    2, "2 asked for: 2"
            READ_       READ_NOW, rfd, 2
            lda         buf
            EXPECT_A    'c', "and the third is kept"
            READ_       READ_NOW, rfd, 0
            EXPECT_OK   "none asked for"
            lda         res
            EXPECT_A    0, "none given"

; ---- The fd's as it was: a READ of it waits
            KID_        'b', 10
            jsr         since
            READ_       READ, rfd, 8
            jsr         elapsed
            EXPECT_OK   "a READ after it waits"
            lda         buf
            EXPECT_A    'b', "for the byte that comes 10 ticks later"
            jsr         at_once
            EXPECT_A    0, "and not at once"
            jsr         wait_kid
            lda         rfd                                 ; Another fd of its channel
            jsr         DUP
            sta         fd
            READ_       READ_NOW, fd, 8
            EXPECT_ERR  E_AGAIN, "a DUP of it: E_AGAIN"
            KID_        'b', 10
            READ_       READ, fd, 8
            EXPECT_OK   "and that waits in a READ too"
            jsr         wait_kid
            lda         fd
            jsr         CLOSE

; ---- A pipe and a server at once: the wait ended by the server, the pipe's read doesn't wait
            WRITE_      ctl, s_reset, 5
            lda         #2
            sta         list
            lda         rfd
            sta         list + 1
            lda         tfd
            sta         list + 3
            WAIT_       0
            KID_        'k', 5
            WAIT_       200
            EXPECT_A    1, "the pipe and #T waited for: a kick ends it"
            READ_       READ_NOW, rfd, 8
            EXPECT_ERR  E_AGAIN, "the pipe has nothing: E_AGAIN, not a wait"
            READ_       READ_NOW, tfd, 3
            lda         buf
            EXPECT_A    'o', "#T has"
            jsr         wait_kid

; ---- A file that always has something: its offset moves on, to its end
            OPEN_       s_hello, O_READ
            sta         fd
            READ_       READ_NOW, fd, 7
            lda         res
            EXPECT_A    7, "a text file: 7 bytes"
            READ_       READ_NOW, fd, 20
            lda         res
            EXPECT_A    6, "the 6 left"
            lda         buf
            EXPECT_A    'w', "from where the last ended"
            READ_       READ_NOW, fd, 20
            EXPECT_OK   "its end"
            lda         res
            EXPECT_A    0, "0"
            lda         fd
            jsr         CLOSE

; ---- An fd that doesn't wait anyway, and its errors
            WRITE_      ctl, s_reset, 5
            OPEN_       s_wait, O_READ | O_NONBLOCK
            sta         fd
            READ_       READ_NOW, fd, 3
            EXPECT_ERR  E_AGAIN, "an O_NONBLOCK fd: E_AGAIN"
            READ_       READ, fd, 3
            EXPECT_ERR  E_AGAIN, "and in a READ, still"
            lda         fd
            jsr         CLOSE
            READ_       READ_NOW, fd, 3
            EXPECT_ERR  E_BADF, "a closed fd: E_BADF"
            READ_       READ_NOW, wfd, 3
            EXPECT_ERR  E_BADF, "one open for writing: E_BADF"

; ---- A thousand bytes from a busy child, in order, none lost, its end after them
            KID_        'c', 250
            lda         wfd                                 ; (Its writer is the child alone)
            jsr         CLOSE
            lda         #1
            sta         list
            stz         next
            stz         bad
            stz         got
            stz         got + 1
            WAIT_       0
@more:
            READ_       READ_NOW, rfd, 7
            bcc         @some
            cmp         #E_AGAIN
            beq         :+
            inc         bad
            bra         @over
:
            WAIT_       200
            bcs         @over
            bne         @more
            inc         bad                                 ; (A second with nothing: a byte was missed)
            bra         @more
@some:
            cmp         #0
            beq         @over
            sta         n
            clc
            adc         got
            sta         got
            bcc         :+
            inc         got + 1
:
            ldx         #0
@byte:
            lda         buf,X
            cmp         next
            beq         :+
            inc         bad
:
            inc         next
            inx
            cpx         n
            bne         @byte
            bra         @more
@over:
            lda         bad
            EXPECT_A    0, "a thousand bytes looked for one look at a time: in order"
            lda         got
            EXPECT_A    <1000, "all of them (the low byte)"
            lda         got + 1
            EXPECT_A    >1000, "(and the high)"
            READ_       READ_NOW, rfd, 7
            EXPECT_OK   "its writers gone: the end"
            lda         res
            EXPECT_A    0, "0"
            jsr         wait_kid
            DONE        "t_readnow"

; ---- The parent's helpers

; Start this module as a child, with the argument .A (a letter) and .X (its hex byte), its fd 1 the pipe's write end
spawn:
            sta         args
            txa
            jsr         hexbyte
            stz         args + 3
            stz         args + 4
            lda         wfd
            ldx         #1
            jsr         DUP2
            LDR         r0, s_self
            LDR         r1, args
            lda         #0
            jsr         SPAWN
            lda         #2                                  ; (Its own again: the console)
            ldx         #1
            jmp         DUP2

wait_kid:
            stz         r0
            stz         r0 + 1
            lda         #$FF
            jmp         WAIT

since:
            jsr         TICKS
            sta         t0
            stx         t0 + 1
            rts

; The ticks since t0, in el.  Keeps .A and C
elapsed:
            php
            pha
            jsr         TICKS
            sec
            sbc         t0
            sta         el
            txa
            sbc         t0 + 1
            sta         el + 1
            pla
            plp
            rts

; .A = 1 if el is 2 ticks at most, else 0
at_once:
            lda         el + 1
            bne         :+
            lda         el
            cmp         #3
            bcs         :+
            lda         #1
            rts
:
            lda         #0
            rts

; args + 1 = .A in hex, two digits
hexbyte:
            pha
            lsr
            lsr
            lsr
            lsr
            jsr         @digit
            sta         args + 1
            pla
            and         #$0F
            jsr         @digit
            sta         args + 2
            rts
@digit:
            cmp         #10
            bcc         :+
            adc         #'A' - '0' - 11                     ; (C = 1)
:
            adc         #'0'
            rts

; ---- The children

child:
            ldy         #1
            jsr         @digit
            asl
            asl
            asl
            asl
            sta         param
            iny
            jsr         @digit
            ora         param
            sta         param
            lda         (argp)
            cmp         #'c'
            beq         @count
            lda         param
            ldx         #0
            jsr         SLEEP
            lda         (argp)
            cmp         #'k'
            beq         @kick
            WRITE_      #1, s_b, 1
            bra         @end
@kick:
            OPEN_       s_ctl, O_RDWR
            sta         ctl
            WRITE_      ctl, s_kick, 4
@end:
            stz         r0
            stz         r0 + 1
            lda         #0
            jmp         EXITS

@count:                                                     ; 4 bytes at a time, busy for a while between
            stz         next
@four:
            ldx         #0
:
            lda         next
            sta         buf,X
            inc         next
            inx
            cpx         #4
            bne         :-
            WRITE_      #1, buf, 4
            lda         param                               ; (0 to 63 turns of 8: any moment of a tick)
            asl
            eor         param
            and         #$3F
            tax
@busy:
            ldy         #8
:
            dey
            bne         :-
            dex
            bpl         @busy
            dec         param
            bne         @four
            bra         @end

@digit:
            lda         (argp),Y
            sec
            sbc         #'0'
            cmp         #10
            bcc         :+
            sbc         #'A' - '0' - 10
:
            rts

.rodata
s_cons:     .byte       "#c/cons", 0
s_self:     .byte       "#m/t_readnow", 0
s_wait:     .byte       "#T/wait", 0
s_ctl:      .byte       "#T/ctl", 0
s_hello:    .byte       "#T/hello", 0
s_abc:      .byte       "abc"
s_b:        .byte       "b"
s_reset:    .byte       "reset"
s_kick:     .byte       "kick"
