; ****************************************************************************
; t_pack - compressed streams (docs/design/plans/COMPRESS.md, step 1; kernel/pack.s), run as init with t_srv (#T): COMPRESS
; and O_COMPRESS.  A pipe packed at one end and unpacked at the other: what's written there at once, a part of it
; read and the rest waited for (READ_NOW, FD_WAIT); its end; the plain bytes after it; a stream the PC made, and one
; for the PC to read (tests.js's check); one that's no stream, cut short, damaged; more than a pipe holds, a note as it
; waits; buffers in the caller's own bank at $8000; the errors; no memory, and all of it given back; a child's stream of
; many thousand bytes in pieces of all sizes, in order; one whose child ends without ending it; two tasks at one
; stream.  Its children are itself, started with an argument, a letter:
;   "w"   TOTAL bytes (gen's) into fd 1, packed, 1 to 1,024 at a time; the end; then "tail" as it is
;   "s"   the same, 1 to 32 at a time
;   "x"   5 bytes into fd 1, packed, and it ends
;   "r"   a byte from fd 0: its exit code
;   "n"   10 ticks later, a note to its parent (init: task 1)

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "testlib.inc"

            HYX2_PROGRAM "t_pack", main

TOTAL       = 14000
RAM_BANK    = $00
WIN_LOW     = $7FF0                                         ; (A buffer across the window's start)
WIN         = $9000                                         ;   and one inside it, where the kernel's own bank goes

.zeropage
argp:       .res        2
rfd:        .res        1                                   ; A pipe's ends
rfd2:       .res        1
winbank:    .res        1
wfd:        .res        1
fd:         .res        1
res:        .res        2                                   ; A call's answer
bad:        .res        1
left:       .res        2
size:       .res        2
bank:       .res        1
seg:        .res        1
used:       .res        1                                   ; The shared banks in use at first
gens:       .res        8                                   ; gen's: the writer's (0), the reader's (4) ...
pick:       .res        2                                   ;   and rand's
notes:      .res        1
p:          .res        2

.bss
args:       .res        3
list:       .res        3
wbuf:       .res        1024
rbuf:       .res        1024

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
            sta         res
            stx         res + 1
.endmacro

.macro READ_ call, fdv, len
            LDR         r0, rbuf
            LDR         r1, len
            lda         fdv
            jsr         call
            sta         res
            stx         res + 1
.endmacro

.macro PACK_ fdv, ways
            lda         fdv
            ldx         #ways
            jsr         COMPRESS
.endmacro

.macro CLOSE_ fdv
            lda         fdv
            jsr         CLOSE
.endmacro

; FD_WAIT for rfd.  OUT: res, C
.macro WAIT_ ticks
            LDR         r0, list
            lda         #<(ticks)
            ldx         #>(ticks)
            jsr         FD_WAIT
            sta         res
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
            LDR         r0, handler
            jsr         NOTIFY
            jsr         SEGINFO
            stx         used

; ---- A pipe, packed and unpacked
            jsr         pipe
            PACK_       wfd, Z_WRITES
            EXPECT_OK   "a pipe's end packed"
            PACK_       rfd, Z_READS
            EXPECT_OK   "the other unpacked"
            jsr         SEGINFO
            txa
            sec
            sbc         used
            EXPECT_A    2, "a shared bank each"
            READ_       READ_NOW, rfd, 8
            EXPECT_ERR  E_AGAIN, "nothing written: E_AGAIN"
            WRITE_      wfd, s_abc, 3
            EXPECT_OK   "3 bytes written"
            lda         res
            EXPECT_A    3, "3, it says"
            READ_       READ_NOW, rfd, 2
            EXPECT_OK   "there at once"
            lda         res
            EXPECT_A    2, "2 asked for: 2"
            lda         rbuf + 1
            EXPECT_A    'b', "as they were"
            READ_       READ_NOW, rfd, 8
            lda         res
            EXPECT_A    1, "then the 1 left"
            lda         rbuf
            EXPECT_A    'c', "it"
            READ_       READ_NOW, rfd, 8
            EXPECT_ERR  E_AGAIN, "then E_AGAIN"
            WRITE_      wfd, s_abc, 0
            EXPECT_OK   "0 bytes written"
            READ_       READ_NOW, rfd, 8
            EXPECT_ERR  E_AGAIN, "are none"

; ---- FD_WAIT: what's come but not been read
            lda         #1
            sta         list
            lda         rfd
            sta         list + 1
            WAIT_       0
            WAIT_       2
            EXPECT_A    0, "FD_WAIT: nothing there"
            WRITE_      wfd, s_abc, 3
            WAIT_       200
            EXPECT_A    1, "a write ends it"
            READ_       READ_NOW, rfd, 1
            WAIT_       0
            WAIT_       200
            EXPECT_A    1, "a byte read of three: there's more, at once"
            READ_       READ_NOW, rfd, 8
            lda         res
            EXPECT_A    2, "the two"
            WAIT_       2
            EXPECT_A    0, "and it waits again"

; ---- Two writes, one read: both; the end; then the plain bytes
            WRITE_      wfd, s_abc, 3
            WRITE_      wfd, s_abc, 2
            READ_       READ, rfd, 100
            lda         res
            EXPECT_A    5, "two writes, one read of 100: the 5"
            lda         rbuf + 4
            EXPECT_A    'b', "to the last"
            PACK_       wfd, 0
            EXPECT_OK   "packed no more"
            WRITE_      wfd, s_plain, 5
            READ_       READ, rfd, 100
            EXPECT_OK   "the stream's end"
            lda         res
            EXPECT_A    0, "0"
            READ_       READ_NOW, rfd, 100
            lda         res
            EXPECT_A    0, "and again"
            WAIT_       0
            EXPECT_A    1, "FD_WAIT: something to read"
            PACK_       rfd, 0
            EXPECT_OK   "unpacked no more"
            READ_       READ_NOW, rfd, 100
            lda         res
            EXPECT_A    5, "what was written after it: all of it"
            lda         rbuf
            EXPECT_A    'p', "as it was written"
            jsr         SEGINFO
            txa
            sec
            sbc         used
            EXPECT_A    0, "both banks given back"

; ---- A stream the PC made
            PACK_       rfd, Z_READS
            WRITE_      wfd, known, KNOWN_LEN
            READ_       READ, rfd, 1000
            EXPECT_OK   "a stream the PC made"
            lda         res
            EXPECT_A    TEXT_LEN, "its length"
            jsr         istext
            EXPECT_A    0, "its bytes"
            READ_       READ, rfd, 1000
            lda         res
            EXPECT_A    0, "its end"
            PACK_       rfd, 0

; ---- One for the PC: its bytes in hex
            PACK_       wfd, Z_WRITES
            WRITE_      wfd, text, 60
            WRITE_      wfd, text + 60, TEXT_LEN - 60
            PACK_       wfd, 0
            READ_       READ, rfd, 1000
            jsr         showhex

; ---- Not a stream; cut short; damaged
            PACK_       rfd, Z_READS
            WRITE_      wfd, text, 20
            READ_       READ, rfd, 100
            EXPECT_ERR  E_INVAL, "not a stream: E_INVAL"
            READ_       READ, rfd, 100
            EXPECT_ERR  E_INVAL, "and again"
            PACK_       rfd, 0
            READ_       READ, rfd, 100
            lda         res
            EXPECT_A    16, "and what's after its first 4 bytes is there still"
            ldx         #0                                  ; (Its 30th byte's bit 4)
:
            lda         known,X
            sta         wbuf,X
            inx
            cpx         #KNOWN_LEN
            bne         :-
            lda         wbuf + 30
            eor         #$10
            sta         wbuf + 30
            PACK_       rfd, Z_READS
            WRITE_      wfd, wbuf, KNOWN_LEN
            READ_       READ, rfd, 100
            EXPECT_ERR  E_IO, "a bit of it wrong: E_IO"
            PACK_       rfd, 0
            READ_       READ, rfd, 100
            lda         res
            EXPECT_A    6, "(its end record left)"
            PACK_       rfd, Z_READS
            WRITE_      wfd, known, 40
            READ_       READ_NOW, rfd, 100
            EXPECT_ERR  E_AGAIN, "a part of a record: E_AGAIN"
            WRITE_      wfd, known + 40, KNOWN_LEN - 40 - 6
            READ_       READ_NOW, rfd, 100
            lda         res
            EXPECT_A    TEXT_LEN, "the rest of it: its bytes"
            CLOSE_      wfd
            READ_       READ, rfd, 100
            EXPECT_ERR  E_IO, "its writer gone, no end record: E_IO"
            CLOSE_      rfd
            jsr         pipe
            PACK_       rfd, Z_READS
            CLOSE_      wfd
            READ_       READ, rfd, 100
            EXPECT_OK   "nothing at all"
            lda         res
            EXPECT_A    0, "is an empty stream"
            CLOSE_      rfd

; ---- CLOSE ends one
            jsr         pipe
            PACK_       rfd, Z_READS
            PACK_       wfd, Z_WRITES
            WRITE_      wfd, s_abc, 3
            CLOSE_      wfd
            EXPECT_OK   "its writer closed"
            READ_       READ, rfd, 100
            lda         res
            EXPECT_A    3, "what it wrote"
            READ_       READ, rfd, 100
            EXPECT_OK   "and its end"
            lda         res
            EXPECT_A    0, "0"
            CLOSE_      rfd
            jsr         pipe
            PACK_       rfd, Z_READS
            PACK_       wfd, Z_WRITES
            CLOSE_      wfd
            READ_       READ, rfd, 100
            EXPECT_OK   "closed with nothing written: a stream"
            lda         res
            EXPECT_A    0, "with nothing in it"
            CLOSE_      rfd
            jsr         SEGINFO
            txa
            sec
            sbc         used
            EXPECT_A    0, "every bank given back"

; ---- More than the pipe holds: a note as it waits.  The bytes count as written; they go on at the next WRITE
            jsr         pipe
            PACK_       rfd, Z_READS
            PACK_       wfd, Z_WRITES
            jsr         newgens
            LDR         size, 1024
            jsr         fill
            stz         notes
            lda         #'n'
            jsr         spawn
            WRITE_      wfd, wbuf, 1024
            EXPECT_OK   "more than a pipe holds, a note as it waits"
            lda         res + 1
            EXPECT_A    >1024, "it's taken, all of it"
            lda         notes
            EXPECT_A    1, "(the note came)"
            jsr         wait_kid
            READ_       READ_NOW, rfd, 1024
            EXPECT_ERR  E_AGAIN, "a part of its record there"
            WRITE_      wfd, wbuf, 0
            EXPECT_OK   "a WRITE of none sends the rest"
            stz         bad
            LDR         left, 1024
            READ_       READ_NOW, rfd, 1024
            jsr         check
            lda         bad
            EXPECT_A    0, "and it's all there"
            lda         left
            ora         left + 1
            EXPECT_A    0, "every byte"
            CLOSE_      rfd
            CLOSE_      wfd

; ---- Buffers in this task's own bank at $8000, where the kernel's stream is as it works
            lda         #1
            jsr         BANKS_ALLOC
            sta         bank
            jsr         pipe
            PACK_       rfd, Z_READS
            PACK_       wfd, Z_WRITES
            lda         bank
            sta         RAM_BANK
            ldx         #0
:
            lda         text,X
            sta         WIN,X
            inx
            cpx         #TEXT_LEN
            bne         :-
            WRITE_      wfd, WIN, TEXT_LEN
            EXPECT_OK   "written from $9000"
            lda         RAM_BANK
            eor         bank
            EXPECT_A    0, "the bank there as it was"
            LDR         r0, WIN + $0EC0                     ; (Over a page's end)
            LDR         r1, 200
            lda         rfd
            jsr         READ
            EXPECT_A    TEXT_LEN, "read back into it"
            LDR         p, WIN + $0EC0
            jsr         same
            EXPECT_A    0, "as it was"
            WRITE_      wfd, WIN + $0EC0, TEXT_LEN
            LDR         r0, WIN_LOW
            LDR         r1, 200
            lda         rfd
            jsr         READ
            EXPECT_A    TEXT_LEN, "from there to a buffer over its start"
            LDR         p, WIN_LOW
            jsr         same
            EXPECT_A    0, "as it was"
            WRITE_      wfd, WIN_LOW, TEXT_LEN
            READ_       READ, rfd, 200
            jsr         istext
            EXPECT_A    0, "and back"
            stz         RAM_BANK
            lda         bank
            ldx         #1
            jsr         BANKS_FREE

; ---- The errors
            PACK_       wfd, 4
            EXPECT_ERR  E_INVAL, ".X = 4: E_INVAL"
            PACK_       #13, Z_READS
            EXPECT_ERR  E_BADF, "no such fd: E_BADF"
            PACK_       wfd, Z_READS
            EXPECT_ERR  E_BADF, "a write end's reads: E_BADF"
            PACK_       rfd, Z_READS | Z_WRITES
            EXPECT_ERR  E_BADF, "a read end's writes: E_BADF"
            READ_       READ, wfd, 1
            EXPECT_ERR  E_BADF, "a write end read: E_BADF"
            PACK_       wfd, Z_WRITES
            EXPECT_OK   "packed already: as it was"
            CLOSE_      rfd
            CLOSE_      wfd
            OPEN_       s_hello, O_READ | O_COMPRESS
            sta         fd
            EXPECT_OK   "O_COMPRESS, a plain text file"
            READ_       READ, fd, 20
            EXPECT_ERR  E_INVAL, "a READ of it: E_INVAL"
            stz         r0
            stz         r0 + 1
            stz         r1
            stz         r1 + 1
            lda         fd
            ldx         #0
            jsr         SEEK
            EXPECT_ERR  E_INVAL, "SEEK in it: E_INVAL"
            PACK_       fd, 0
            READ_       READ, fd, 20
            lda         res
            EXPECT_A    9, "without it: the file's 9 bytes left"
            CLOSE_      fd
            OPEN_       s_dir, O_READ | O_COMPRESS
            sta         fd
            EXPECT_OK   "O_COMPRESS, a directory"
            READ_       READ, fd, 3
            EXPECT_OK   "read as it is"
            PACK_       fd, Z_READS
            EXPECT_ERR  E_ISDIR, "COMPRESS of it: E_ISDIR"
            CLOSE_      fd

; ---- One shared bank left: a file both read and written packed wants two
            jsr         SEGINFO
            stx         size
            clc                                             ; (total - used - 1)
            sbc         size
            jsr         SEG_CREATE
            sta         seg
            EXPECT_OK   "all of the shared RAM but a bank taken"
            OPEN_       s_cons, O_RDWR | O_COMPRESS
            EXPECT_ERR  E_NOMEM, "O_RDWR, O_COMPRESS: E_NOMEM"
            OPEN_       s_cons, O_RDWR
            sta         fd
            eor         rfd
            EXPECT_A    0, "and its fd given back"
            PACK_       fd, Z_READS | Z_WRITES
            EXPECT_ERR  E_NOMEM, "COMPRESS, both: E_NOMEM"
            PACK_       fd, Z_WRITES
            EXPECT_OK   "one: there's a bank for it still"
            OPEN_       s_cons, O_RDWR
            sta         rfd2
            lda         RAM_BANK
            sta         winbank
            PACK_       rfd2, Z_WRITES
            EXPECT_ERR  E_NOMEM, "and another's: E_NOMEM, writing"
            lda         RAM_BANK
            eor         winbank
            EXPECT_A    0, "the caller's bank still in its window"
            PACK_       rfd2, Z_READS
            EXPECT_ERR  E_NOMEM, "E_NOMEM, reading"
            CLOSE_      rfd2
            CLOSE_      fd                                  ; (The console shows its stream: its magic and an end record)
            jsr         crlf
            lda         seg
            jsr         SEG_DETACH
            jsr         SEGINFO
            txa
            sec
            sbc         used
            EXPECT_A    0, "every bank given back"

; ---- A child's stream, TOTAL bytes in pieces of all sizes, read so too; then its plain bytes
            jsr         pipe
            PACK_       rfd, Z_READS
            lda         #'w'
            jsr         spawn
            CLOSE_      wfd
            jsr         newgens
            stz         bad
            LDR         left, TOTAL
@more:
            jsr         rand                                ; (1 to 1,024 of them)
            lda         pick
            sta         r1
            lda         pick + 1
            and         #3
            sta         r1 + 1
            inc         r1
            bne         :+
            inc         r1 + 1
:
            LDR         r0, rbuf
            lda         rfd
            jsr         READ
            sta         res
            stx         res + 1
            bcs         @failed
            ora         res + 1
            beq         @end
            jsr         check
            bra         @more
@failed:
            sta         bad
@end:
            lda         bad
            EXPECT_A    0, "a child's 14,000 bytes, in pieces of all sizes: as they were written"
            lda         left
            ora         left + 1
            EXPECT_A    0, "every one"
            PACK_       rfd, 0
            READ_       READ, rfd, 100
            lda         res
            EXPECT_A    4, "and the 4 it wrote after its stream"
            READ_       READ, rfd, 100
            lda         res
            EXPECT_A    0, "then the end"
            jsr         wait_kid
            CLOSE_      rfd

; ---- Again, small pieces, looked for one look at a time
            jsr         pipe
            PACK_       rfd, Z_READS
            lda         #'s'
            jsr         spawn
            CLOSE_      wfd
            jsr         newgens
            stz         bad
            LDR         left, TOTAL
            lda         rfd
            sta         list + 1
            WAIT_       0
@look:
            READ_       READ_NOW, rfd, 11
            bcc         @some
            cmp         #E_AGAIN
            bne         @lost
            WAIT_       200
            bcs         @lost
            bne         @look
            inc         bad                                 ; (A second with nothing: missed)
            bra         @look
@lost:
            inc         bad
            bra         @over
@some:
            ora         res + 1
            beq         @over
            jsr         check
            bra         @look
@over:
            lda         bad
            EXPECT_A    0, "14,000 bytes in small pieces, FD_WAIT and READ_NOW: as they were written"
            lda         left
            ora         left + 1
            EXPECT_A    0, "every one"
            jsr         wait_kid
            CLOSE_      rfd

; ---- A child that packs an fd it shares, and ends: so does its stream
            jsr         pipe
            PACK_       rfd, Z_READS
            lda         #'x'
            jsr         spawn
            jsr         wait_kid
            READ_       READ, rfd, 100
            lda         res
            EXPECT_A    5, "a child's 5 bytes, packed into an fd of this one's"
            READ_       READ, rfd, 100
            EXPECT_OK   "its end: it ended its stream"
            lda         res
            EXPECT_A    0, "0"
            PACK_       rfd, 0
            WRITE_      wfd, s_abc, 3
            READ_       READ, rfd, 100
            lda         res
            EXPECT_A    3, "and the fd's as it was: plain bytes"
            lda         rbuf
            EXPECT_A    'a', "(them)"

; ---- Two tasks at one stream: the one that waits has it
            PACK_       rfd, Z_READS
            PACK_       wfd, Z_WRITES
            lda         #'r'
            jsr         spawn
            lda         #10
            ldx         #0
            jsr         SLEEP
            READ_       READ_NOW, rfd, 100
            EXPECT_ERR  E_AGAIN, "a child waits in a READ of the stream: E_AGAIN"
            WRITE_      wfd, s_plain, 2
            jsr         wait_kid
            txa
            EXPECT_A    'p', "it has the first byte that comes"
            READ_       READ_NOW, rfd, 100
            lda         res
            EXPECT_A    1, "and this the next"
            lda         rbuf
            EXPECT_A    'l', "it"
            CLOSE_      rfd
            CLOSE_      wfd
            jsr         SEGINFO
            txa
            sec
            sbc         used
            EXPECT_A    0, "every bank given back"

; ---- The time it takes: this program's code into #n/null; through a pipe; a byte at a time.  (The marks go out as the
; serial line has them: it's quiet before each)
            OPEN_       s_null, O_WRITE
            sta         fd
            PACK_       fd, Z_WRITES
            lda         #100                                ; (What's been said till now all gone)
            ldx         #0
            jsr         SLEEP
            MARK        "<b0"
            jsr         quiet
            MARK        "b0>"
            jsr         quiet
            MARK        "<pack"
            jsr         quiet
            LDR         p, main
:
            MOVR        r0, p
            LDR         r1, 1024
            lda         fd
            jsr         WRITE
            clc
            lda         p + 1
            adc         #>1024
            sta         p + 1
            cmp         #>main + 4 * >1024
            bne         :-
            MARK        "pack>"
            CLOSE_      fd
            jsr         pipe
            PACK_       rfd, Z_READS
            PACK_       wfd, Z_WRITES
            jsr         quiet
            MARK        "<pipe"
            jsr         quiet
            LDR         p, main
:
            MOVR        r0, p
            LDR         r1, 512
            lda         wfd
            jsr         WRITE
            READ_       READ, rfd, 512
            inc         p + 1
            inc         p + 1
            lda         p + 1
            cmp         #>main + 4 * >1024
            bne         :-
            MARK        "pipe>"
            jsr         quiet
            MARK        "<small"
            jsr         quiet
            lda         #64
            sta         size
:
            WRITE_      wfd, s_abc, 1
            READ_       READ, rfd, 1
            dec         size
            bne         :-
            MARK        "small>"
            jsr         crlf
            DONE        "t_pack"

; ---- The parent's helpers

quiet:
            lda         #3
            ldx         #0
            jmp         SLEEP

pipe:
            jsr         PIPE
            sta         rfd
            stx         wfd
            rts

; Start this module as a child with the argument .A (a letter), its fds 0 and 1 the pipe's ends
spawn:
            sta         args
            stz         args + 1
            stz         args + 2
            lda         rfd
            ldx         #0
            jsr         DUP2
            lda         wfd
            ldx         #1
            jsr         DUP2
            LDR         r0, s_self
            LDR         r1, args
            lda         #0
            jsr         SPAWN
            lda         #2                                  ; (Its own again: the console)
            ldx         #1
            jsr         DUP2
            lda         #2
            ldx         #0
            jmp         DUP2

wait_kid:
            stz         r0
            stz         r0 + 1
            lda         #$FF
            jmp         WAIT

handler:
            inc         notes
            clc
            rts

; Is rbuf (same: what's at p) the text?  OUT: .A = 0: it is
istext:
            LDR         p, rbuf
same:
            ldy         #0
:
            lda         (p),Y
            cmp         text,Y
            bne         :+
            iny
            cpy         #TEXT_LEN
            bne         :-
            lda         #0
            rts
:
            lda         #1
            rts

; res bytes of rbuf: gen's?  bad and left changed
check:
            LDR         p, rbuf
@byte:
            lda         res
            ora         res + 1
            beq         @done
            ldx         #4
            jsr         gen
            cmp         (p)
            beq         :+
            lda         #1
            sta         bad
:
            inc         p
            bne         :+
            inc         p + 1
:
            lda         res
            bne         :+
            dec         res + 1
:
            dec         res
            lda         left
            bne         :+
            dec         left + 1
:
            dec         left
            bra         @byte
@done:
            rts

; "stream: " and res bytes of rbuf in hex, a line
showhex:
            LDR         r0, s_stream
            jsr         PUTS
            ldx         #0
:
            phx
            lda         rbuf,X
            jsr         PUTHEX
            plx
            inx
            cpx         res
            bne         :-
crlf:
            lda         #CR
            jsr         PUTC
            lda         #LF
            jmp         PUTC

; ---- What's written, and what's read: 64 bytes that repeat, 64 that don't, and so on

newgens:
            ldx         #9
:
            lda         g_first,X
            sta         gens,X
            dex
            bpl         :-
            rts

; size bytes into wbuf
fill:
            LDR         p, wbuf
            MOVR        res, size
@byte:
            ldx         #0
            jsr         gen
            sta         (p)
            inc         p
            bne         :+
            inc         p + 1
:
            lda         res
            bne         :+
            dec         res + 1
:
            dec         res
            lda         res
            ora         res + 1
            bne         @byte
            rts

; .A = the next byte of generator .X (0, 4: its count, its numbers).  Keeps .X
gen:
            inc         gens,X
            bne         :+
            inc         gens + 1,X
:
            lda         gens,X
            and         #$40
            bne         @rand
            lda         gens,X
            and         #$1F
            ora         #$40
            eor         gens + 1,X
            rts
@rand:                                                      ; (An LFSR, a step a byte)
            lsr         gens + 3,X
            ror         gens + 2,X
            lda         gens + 3,X
            bcc         :+
            eor         #$B4
            sta         gens + 3,X
:
            eor         gens + 2,X
            rts

; The sizes' numbers (pick): the next
rand:
            lsr         pick + 1
            ror         pick
            bcc         :+
            lda         pick + 1
            eor         #$B4
            sta         pick + 1
:
            rts

; ---- The children

child:
            lda         (argp)
            cmp         #'n'
            bne         :+
            lda         #10
            ldx         #0
            jsr         SLEEP
            lda         #1
            ldx         #17
            jsr         NOTE
            jmp         @exit
:
            cmp         #'r'
            bne         :+
            jmp         @read
:
            PACK_       #1, Z_WRITES
            jsr         newgens
            LDR         left, TOTAL
            lda         (argp)
            cmp         #'x'
            bne         :+
            jmp         @five
:
@piece:
            lda         left
            ora         left + 1
            beq         @over
            jsr         rand
            lda         pick
            ldx         pick + 1
            pha
            lda         (argp)
            cmp         #'w'
            beq         :+
            pla
            and         #31
            ldx         #0
            pha
:
            pla
            sta         size
            txa
            and         #3
            sta         size + 1
            inc         size
            bne         :+
            inc         size + 1
:
            lda         left                                ; (No more than are left)
            cmp         size
            lda         left + 1
            sbc         size + 1
            bcs         :+
            MOVR        size, left
:
            jsr         fill
            sec
            lda         left
            sbc         size
            sta         left
            lda         left + 1
            sbc         size + 1
            sta         left + 1
            LDR         r0, wbuf
            MOVR        r1, size
            lda         #1
            jsr         WRITE
            bcc         @piece
            bra         @exit
@over:
            PACK_       #1, 0
            lda         (argp)
            cmp         #'s'
            beq         @exit
            WRITE_      #1, s_tail, 4
            bra         @exit
@five:
            WRITE_      #1, s_plain, 5
@exit:
            stz         r0
            stz         r0 + 1
            lda         #0
            jmp         EXITS

@read:
            READ_       READ, #0, 1
            stz         r0
            stz         r0 + 1
            lda         rbuf
            jmp         EXITS

.rodata
s_cons:     .byte       "#c/cons", 0
s_null:     .byte       "#n/null", 0
s_self:     .byte       "#m/t_pack", 0
s_hello:    .byte       "#T/hello", 0
s_dir:      .byte       "#T/", 0
s_stream:   .byte       "stream: ", 0
s_abc:      .byte       "abc"
s_plain:    .byte       "plain"
s_tail:     .byte       "tail"
g_first:    .byte       0, 0, $11, $22, 0, 0, $11, $22, $33, $44
text:       .byte       "One fish, two fish, red fish, blue fish. This on"
            .byte       "e has a little star, this one has a little car.", LF
TEXT_LEN    = * - text
known:                                                      ; (tools/pack.js's, of it)
            .byte       $48, $5A, $50, $01, $60, $00, $45, $00, $F9, $0C, $FF, $4F, $6E, $65, $20, $66
            .byte       $69, $73, $68, $FB, $2C, $20, $74, $77, $6F, $03, $40, $72, $65, $BB, $64, $0D
            .byte       $40, $62, $6C, $75, $02, $30, $2E, $20, $FD, $54, $68, $69, $73, $20, $6F, $01
            .byte       $00, $68, $FF, $61, $73, $20, $61, $20, $6C, $69, $74, $FF, $74, $6C, $65, $20
            .byte       $73, $74, $61, $72, $3E, $08, $00, $2A, $F0, $03, $63, $61, $72, $2E, $0A, $00
            .byte       $00, $00, $00, $F1, $32
KNOWN_LEN   = * - known
