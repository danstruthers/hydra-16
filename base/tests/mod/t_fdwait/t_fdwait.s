; ****************************************************************************
; t_fdwait - FD_WAIT (docs/design/plans/EVENTS.md, step 2), run as init with t_srv (#T) and t_late: a look; a time;
; a byte in a pipe, one that came just before the wait, a wait with no limit; two servers at once, and which of them
; it was; a note; each error; the limits (16 files, 4 servers); no files at all; a server that ends; and a thousand
; kicks at odd moments, not one of them missed.  Its children are itself, started with an argument: a letter, then a
; hex byte (hh), as t_child's:
;   "b" hh      hh ticks later, a byte into fd 1
;   "k" hh      hh ticks later, "kick" to #T/ctl
;   "n" hh      hh ticks later, note 16 to its parent
;   "w"         FD_WAIT on #T/wait, no limit: end with its .A ($E0 + the error, if one)
;   "s" hh      hh times: a kick ("event"), up to half a tick after the last was taken (a byte from fd 0); busy till then,
;               so it takes the CPU from its parent at any moment, one between a look and a wait too

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "testlib.inc"

            HYX2_PROGRAM "t_fdwait", main

ST_EVENT        = 8                                         ; TASKINFO's state
SERVERS         = 4                                         ; The most servers a wait may have

.zeropage
argp:       .res        2
param:      .res        1
kid:        .res        1
rfd:        .res        1                                   ; A pipe's ends
wfd:        .res        1
tfd:        .res        1                                   ; #T/wait
ctl:        .res        1                                   ; #T/ctl
noted:      .res        1                                   ; The note the handler had
n:          .res        1
round:      .res        1
waits:      .res        2                                   ; The waits an event ended
late:       .res        1                                   ; (The waits whose time came: none should)
t0:         .res        2
el:         .res        2                                   ; The ticks since
c0:         .res        1                                   ; A count, kept
c1:         .res        1
res:        .res        1                                   ; A call's answer (an EXPECT_OK changes .A)

.bss
args:       .res        5
info:       .res        TI_SIZE
list:       .res        1 + 2 * 17
buf:        .res        8

.code
; FD_WAIT on list, ticks at most.  OUT: .A and res, C
.macro WAIT_ ticks
            LDR         r0, list
            lda         #<(ticks)
            ldx         #>(ticks)
            jsr         FD_WAIT
            sta         res
.endmacro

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

; Read len bytes at most from fdv into buf.  OUT: .A/.X, C
.macro READ_ fdv, len
            LDR         r0, buf
            LDR         r1, len
            lda         fdv
            jsr         READ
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
            OPEN_       s_wait, O_READ | O_NONBLOCK
            sta         tfd
            OPEN_       s_ctl, O_RDWR
            sta         ctl
            EXPECT_OK   "#T's files"

; ---- A look
            jsr         one_pipe
            WAIT_       0                                   ; (The counts: whatever they are)
            EXPECT_OK   "a look: the counts taken"
            jsr         since
            WAIT_       0
            jsr         elapsed
            EXPECT_OK   "another"
            lda         res
            EXPECT_A    0, "nothing's happened since"
            lda         el
            cmp         #2
            lda         #0
            rol
            EXPECT_A    0, "and at once"
            lda         list + 2                            ; A count that isn't the server's: it's put right
            sta         c0
            inc         list + 2
            WAIT_       0
            EXPECT_A    1, "a count that isn't its server's: something's happened"
            lda         list + 2
            eor         c0
            EXPECT_A    0, "and the list has the server's"

; ---- A time
            jsr         since
            WAIT_       20
            jsr         elapsed
            EXPECT_OK   "20 ticks, and nothing comes"
            lda         res
            EXPECT_A    0, "the time came"
            lda         #20
            jsr         within
            EXPECT_A    1, "after 20 ticks"
            jsr         since
            WAIT_       300
            jsr         elapsed
            EXPECT_A    0, "300 ticks: the time came"
            lda         el
            sec
            sbc         #<300
            sta         el
            lda         el + 1
            sbc         #>300
            sta         el + 1
            lda         #0
            jsr         within
            EXPECT_A    1, "after 300 ticks"

; ---- A byte in a pipe
            jsr         one_pipe
            KID_        'b', 10                             ; (Its fd 1: the pipe's write end, a moment)
            WAIT_       0                                   ; (The counts now: starting it may have changed them)
            jsr         since
            WAIT_       200
            jsr         elapsed
            EXPECT_OK   "a byte 10 ticks later"
            lda         res
            EXPECT_A    1, "it ends the wait"
            lda         #5
            jsr         within_10
            EXPECT_A    1, "as it comes, not at the time"
            READ_       rfd, 1
            lda         buf
            EXPECT_A    'b', "and it's there"
            jsr         wait_kid

            WAIT_       0
            WRITE_      wfd, s_b, 1                         ; One that comes after the look, before the wait
            jsr         since
            WAIT_       200
            jsr         elapsed
            EXPECT_A    1, "a byte that came just before the wait"
            lda         #0
            jsr         within
            EXPECT_A    1, "ends it at once"
            READ_       rfd, 1

; ---- No limit (a child's wait: it uses no CPU meanwhile)
            WRITE_      ctl, s_reset, 5
            KID_        'w', 0
            jsr         settle
            LDR         r0, info
            lda         kid
            jsr         TASKINFO
            lda         info + TI_STATE
            EXPECT_A    ST_EVENT, "a child's wait with no limit (its state: event)"
            WRITE_      ctl, s_kick, 4
            jsr         wait_kid
            EXPECT_A    1, "a kick ends it"

; ---- Two servers at once
            WRITE_      ctl, s_reset, 5
            jsr         two
            WAIT_       0
            jsr         keep_counts
            KID_        'k', 5
            jsr         look_again
            WAIT_       200
            EXPECT_A    1, "two servers: the second's"
            lda         list + 4
            cmp         c1
            jsr         changed
            EXPECT_A    1, "its count is new"
            READ_       tfd, 3
            lda         buf
            EXPECT_A    'o', "and it's there"
            jsr         wait_kid

            jsr         look_again
            WRITE_      wfd, s_b, 1
            WAIT_       200
            EXPECT_A    1, "the first's"
            lda         list + 4
            cmp         c1
            jsr         changed
            EXPECT_A    0, "the second's count is as it was"
            READ_       rfd, 1

; ---- A note ends it
            LDR         r0, handler
            jsr         NOTIFY
            stz         noted
            jsr         one_pipe
            KID_        'n', 5
            WAIT_       0
            jsr         since
            WAIT_       200
            jsr         elapsed
            EXPECT_ERR  E_INTR, "a note: E_INTR"
            lda         noted
            EXPECT_A    16, "its handler has run"
            lda         #0
            jsr         within_10
            EXPECT_A    1, "as it came"
            jsr         wait_kid

; ---- No files: a time, or a note
            stz         list
            jsr         since
            WAIT_       10
            jsr         elapsed
            EXPECT_OK   "no files at all"
            lda         res
            EXPECT_A    0, "the time came"
            lda         #10
            jsr         within
            EXPECT_A    1, "after 10 ticks"
            stz         noted
            KID_        'n', 5
            WAIT_       $FFFF
            EXPECT_ERR  E_INTR, "no files, no limit: a note ends it"
            jsr         wait_kid

; ---- Its errors
            lda         #1
            sta         list
            lda         #13                                 ; (Not open)
            sta         list + 1
            WAIT_       10
            EXPECT_ERR  E_BADF, "an fd that isn't open: E_BADF"
            lda         #200
            sta         list + 1
            WAIT_       10
            EXPECT_ERR  E_BADF, "no such fd: E_BADF"
            jsr         many
            lda         #17
            sta         list
            WAIT_       0
            EXPECT_ERR  E_INVAL, "17 files: E_INVAL"
            jsr         many
            WAIT_       0
            EXPECT_OK   "16 files (one 16 times)"

            jsr         two                                 ; The pipe's, #T, the console's; #L, #M
            lda         #0
            sta         list + 5
            lda         #'L'
            jsr         start_late
            EXPECT_OK   "#L"
            lda         res
            sta         list + 7
            lda         #SERVERS
            sta         list
            WAIT_       0
            EXPECT_OK   "4 servers"
            lda         #'M'
            jsr         start_late
            EXPECT_OK   "#M"
            lda         res
            sta         list + 9
            lda         #SERVERS + 1
            sta         list
            WAIT_       0
            EXPECT_ERR  E_INVAL, "5 servers: E_INVAL"

; ---- A server that ends
            jsr         quiet                               ; (The words out first: they'd take some of its 20 ticks)
            lda         #'N'
            jsr         start_late
            EXPECT_OK   "#N, which ends 20 ticks later"
            lda         res
            sta         list + 1
            lda         #1
            sta         list
            WAIT_       0
            jsr         since
            WAIT_       200
            jsr         elapsed
            EXPECT_A    1, "a server's end: something's happened"
            lda         #5
            jsr         within_20
            EXPECT_A    1, "as it ended"
            READ_       {list + 1}, 1
            EXPECT_ERR  E_NODEV, "a read says what"
            WAIT_       200
            EXPECT_A    1, "and it's said again, at once"

; ---- A thousand kicks at odd moments, told by the event count alone ("event"), from a busy child that waits for each
; to be taken (a byte in the pipe, its fd 0): each ends a wait, or comes before it.  One missed, and the wait would go
; on till its time (it's 1 then too: the look as it ends finds the kick), so each wait is timed
            WRITE_      ctl, s_reset, 5
            stz         late
            stz         waits
            stz         waits + 1
            lda         #4
            sta         round
            lda         #1
            sta         list
            lda         tfd
            sta         list + 1
            WAIT_       0
@round:
            lda         #250
            sta         n
            KID_        's', 250
@kick:
            lda         tfd                                 ; Has it come?
            jsr         rewind
            READ_       tfd, 3
            bcc         @come
            jsr         since
            WAIT_       100
            jsr         elapsed
            bcs         @late
            inc         waits
            bne         :+
            inc         waits + 1
:
            lda         res
            beq         @late
            lda         el
            cmp         #50
            bcc         @kick
@late:
            inc         late
@come:
            WRITE_      ctl, s_reset, 5                     ; (Taken: the child's next may come)
            WRITE_      wfd, s_b, 1
            dec         n
            bne         @kick
            jsr         wait_kid
            dec         round
            beq         :+
            jmp         @round
:
            lda         late
            EXPECT_A    0, "a thousand kicks at odd moments, and none missed"
            lda         waits + 1                           ; (It did wait: 512 times or more)
            cmp         #2
            lda         #0
            rol
            EXPECT_A    1, "and most waited for"

; ---- What it takes
            jsr         one_pipe
            WAIT_       0
            jsr         quiet
            MARK        "<look1"
            jsr         looks
            php
            MARK        "look1>"
            jsr         CRLF_
            plp
            EXPECT_OK   "(the looks timed)"
            jsr         two
            lda         #0
            sta         list + 5
            lda         #SERVERS
            sta         list
            OPEN_       s_largs, O_READ
            sta         list + 7
            WAIT_       0
            jsr         quiet
            MARK        "<look4"
            jsr         looks
            php
            MARK        "look4>"
            jsr         CRLF_
            plp
            EXPECT_OK   "(and those at four)"
            DONE        "t_fdwait"

; ---- The parent's helpers

looks:                                                      ; 1,000 looks (longer than the marks take to go out)
            lda         #4
            sta         late
@round:
            lda         #250
            sta         n
:
            WAIT_       0
            dec         n
            bne         :-
            dec         late
            bne         @round
            lda         res
            rts

CRLF_:
            lda         #CR
            jsr         PUTC
            lda         #LF
            jmp         PUTC

; The list: the pipe's read end
one_pipe:
            lda         #1
            sta         list
            lda         rfd
            sta         list + 1
            rts

; The pipe's, and #T/wait
two:
            lda         #2
            sta         list
            lda         rfd
            sta         list + 1
            lda         tfd
            sta         list + 3
            rts

; 16 times the pipe's (and room for one more)
many:
            lda         #16
            sta         list
            ldx         #32
:
            lda         rfd
            sta         list + 1,X
            dex
            dex
            bpl         :-
            rts

; A look, and its counts kept
look_again:
            WAIT_       0
keep_counts:
            lda         list + 2
            sta         c0
            lda         list + 4
            sta         c1
            rts

changed:                                                    ; .A = 1 if Z = 0
            beq         :+
            lda         #1
            rts
:
            lda         #0
            rts

; t_late started for letter .A, which "e", for N, ends 20 ticks after; its /args opened.  OUT: .A = the fd, C
start_late:
            sta         a_late + 2
            sta         s_xargs + 1
            ldx         #'o'
            cmp         #'N'
            bne         :+
            ldx         #'e'
:
            stx         a_late
            LDR         r0, s_late
            LDR         r1, a_late
            jsr         DRIVER_START
            bcs         :+
            OPEN_       s_xargs, O_READ
            sta         res
:
            rts

; Fd .A back at its start
rewind:
            ldx         #0
            stz         r0
            stz         r0 + 1
            stz         r1
            stz         r1 + 1
            jmp         SEEK

; Start this module as a child, with the argument .A (a letter) and .X (its hex byte); its fd 1 the pipe's write end
; ("b"'s), or its fd 0 the read end ("s"'s)
spawn:
            sta         args
            txa
            jsr         hexbyte
            stz         args + 3
            stz         args + 4
            lda         args
            cmp         #'b'
            bne         :+
            lda         wfd
            ldx         #1
            jsr         DUP2
:
            lda         args
            cmp         #'s'
            bne         :+
            lda         rfd
            ldx         #0
            jsr         DUP2
:
            LDR         r0, s_self
            LDR         r1, args
            lda         #0
            jsr         SPAWN
            sta         kid
            lda         #2                                  ; (Its own again: the console)
            ldx         #0
            jsr         DUP2
            lda         #2
            ldx         #1
            jmp         DUP2

; Wait for a child to end (a note's E_INTR passed over).  OUT: .A = its exit code
wait_kid:
            stz         r0
            stz         r0 + 1
            lda         #$FF
            jsr         WAIT
            txa
            rts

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

; .A = 1 if el is .A to .A + 3 (+ 10, + 20), else 0
within:
            ldx         #3
            bra         in_x
within_10:
            ldx         #13
            bra         in_x
within_20:
            ldx         #23
in_x:
            sta         c0
            stx         c1
            lda         el + 1
            bne         @no
            lda         el
            sec
            sbc         c0
            bcc         @no
            cmp         c1
            beq         @yes
            bcs         @no
@yes:
            lda         #1
            rts
@no:
            lda         #0
            rts

; The console's words so far gone out (so a mark goes out as it's made)
quiet:
            lda         #100
            bra         :+

settle:
            lda         #4
:
            ldx         #0
            jmp         SLEEP

; The note handler: the note kept, and on
handler:
            sta         noted
            clc
            rts

; .A as two hex digits at args + 1
hexbyte:
            pha
            lsr
            lsr
            lsr
            lsr
            jsr         @digit
            sta         args + 1
            pla
            jsr         @digit
            sta         args + 2
            rts

@digit:
            and         #$0F
            cmp         #10
            bcc         :+
            adc         #'a' - '0' - 10 - 1                 ; (C = 1)
:
            adc         #'0'
            rts

; ---- A child: its letter, then its hex byte
child:
            ldy         #1
            jsr         hex
            sta         param
            lda         (argp)
            cmp         #'w'
            beq         c_wait
            cmp         #'s'
            bne         :+
            jmp         c_soak
:
            lda         param                               ; The rest: so many ticks later
            ldx         #0
            jsr         SLEEP
            lda         (argp)
            cmp         #'b'
            beq         c_byte
            cmp         #'k'
            beq         c_kick
            jsr         GETPPID                             ; "n"
            ldx         #16
            jsr         NOTE
            lda         #0
            bra         end

c_byte:
            LDR         r0, s_b
            LDR         r1, 1
            lda         #1
            jsr         WRITE
            lda         #0
            bra         end

c_kick:
            jsr         open_ctl
            jsr         kick
            lda         #0
            bra         end

c_wait:
            OPEN_       s_wait, O_READ
            sta         list + 1
            lda         #1
            sta         list
            WAIT_       0
            WAIT_       $FFFF
            bcc         end
error:
            ora         #$E0
end:
            stz         r0
            stz         r0 + 1
            jmp         EXITS

c_soak:
            jsr         open_ctl
@kick:
            lda         param                               ; (Up to half a tick, in no order)
            asl
            asl
            asl
            adc         param
            asl
            asl
            adc         param
            tay
:
            ldx         #12
:
            dex
            bne         :-
            dey
            bne         :--
            WRITE_      ctl, s_event, 5
            READ_       0, 1
            dec         param
            bne         @kick
            lda         #0
            jmp         end

open_ctl:
            OPEN_       s_ctl, O_WRITE
            sta         ctl
            rts

kick:
            WRITE_      ctl, s_kick, 4
            rts

; .A = the hex byte at (argp),Y (0: none)
hex:
            jsr         @digit
            bcs         @none
            asl
            asl
            asl
            asl
            sta         param
            iny
            jsr         @digit
            bcs         @none
            ora         param
            rts

@none:
            lda         #0
            rts

@digit:
            lda         (argp),Y
            sec
            sbc         #'0'
            bcc         @not
            cmp         #10
            bcc         @done
            sbc         #'a' - '0' - 10
            cmp         #16
            bcs         @not
@done:
            clc
            rts

@not:
            sec
            rts

.data
a_late:     .byte       "o", 0, "L", 0, 0                   ; (t_late's arguments: what it does, its letter)
s_xargs:    .byte       "#L/args", 0

.rodata
s_self:     .byte       "#m/t_fdwait", 0
s_late:     .byte       "t_late", 0
s_cons:     .byte       "#c/cons", 0
s_wait:     .byte       "#T/wait", 0
s_ctl:      .byte       "#T/ctl", 0
s_largs:    .byte       "#L/args", 0
s_kick:     .byte       "kick"
s_event:    .byte       "event"
s_reset:    .byte       "reset"
s_b:        .byte       "b"
