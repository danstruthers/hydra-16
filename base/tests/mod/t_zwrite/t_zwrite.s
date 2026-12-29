; ****************************************************************************
; t_zwrite - compressed files written (docs/design/plans/COMPRESS.md, step 3; kernel/pieces.s, HydraFS's hfs/packed.s), run
; as init.  Card 0 (tests.js: zwriteCards) has a few files twice, plain and compressed.  The same is done to both, and they
; must stay the same: writes of all sizes anywhere, at the end and past it, lengths set, closed and opened again; one of
; 800,000 bytes, with two parts to its map; one with a far end.  Then: two fds on one file, and one bank; an append-only
; one; one emptied while another has it; directories whose files are compressed; a card made version 3; a full card; the
; time a byte takes.  The PC looks at the cards after.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "testlib.inc"

            HYX2_PROGRAM "t_zwrite", main

RAM_BANK    = $00
WIN_LOW     = $7FC0                                         ; (A buffer across the bank window's start)

.zeropage
fd:         .res        1                                   ; The plain one ...
fdz:        .res        1                                   ;   and the compressed
fd3:        .res        1
res:        .res        2                                   ; A READ's answer
resz:       .res        2
size:       .res        2                                   ; A READ's or a WRITE's count
at:         .res        4                                   ; Where in the files
len:        .res        4                                   ; How long they are
bad:        .res        1
what:       .res        1                                   ; The last op that went wrong
turns:      .res        1
bank:       .res        1
used:       .res        1                                   ; The shared banks in use at first
pick:       .res        2                                   ; rand's
p:          .res        2
q:          .res        2

.bss
rec:        .res        SR_SIZE
recz:       .res        SR_SIZE
buf:        .res        2048
bufz:       .res        2048

.code
.macro OPEN_ path, mode, to
            LDR         r0, path
            lda         #mode
            jsr         OPEN
.ifnblank to
            sta         to
.endif
.endmacro

.macro READ_ to, fdv, len, into
            LDR         r0, into
            LDR         r1, len
            lda         fdv
            jsr         READ
            sta         to
            stx         to + 1
.endmacro

.macro CLOSE_ fdv
            lda         fdv
            jsr         CLOSE
.endmacro

; A file and its compressed twin, opened
.macro TWINS_ plain, packed
            OPEN_       plain, O_READ, fd
            OPEN_       packed, O_READ, fdz
.endmacro

; The shared banks in use, over those at first: .A
.macro USED_
            jsr         SEGINFO
            txa
            sec
            sbc         used
.endmacro


.macro WRITE_ to, fdv, len, from
            LDR         r0, from
            LDR         r1, len
            lda         fdv
            jsr         WRITE
            sta         to
            stx         to + 1
.endmacro

.macro CREATE_ path, mode, kind, to
            LDR         r0, path
            lda         #mode
            ldx         #kind
            jsr         CREATE
            sta         to
.endmacro

.macro SEEK_ fdv, offset, from
            LDR         r0, .loword(offset)
            LDR         r1, .hiword(offset)
            lda         fdv
            ldx         #from
            jsr         SEEK
.endmacro

; Path's qid type: .A
.macro QTYPE_ path
            LDR         r0, path
            LDR         r1, recz
            jsr         STAT
            lda         recz + SR_QTYPE
.endmacro

main:
            stz         T_FAILS
            ldx         #3                                  ; Fds 0-2: the console
:
            phx
            OPEN_       s_cons, O_RDWR
            plx
            dex
            bne         :-
            OPEN_       s_seed, O_READ, fd                  ; (The card started; rand's, and how much is done to twins)
            READ_       res, fd, 3, buf
            CLOSE_      fd
            MOVR        pick, buf
            jsr         SEGINFO
            stx         used

; ---- One made, written, read
            CREATE_     s_newz, O_RDWR, DM_COMPRESS, fdz
            EXPECT_OK   "CREATE with DM_COMPRESS"
            WRITE_      resz, fdz, 10, s_hello
            EXPECT_A    10, "10 bytes written"
            QTYPE_      s_newz
            EXPECT_A    QT_COMPRESS, "it's compressed"
            lda         recz + SR_LENGTH
            EXPECT_A    10, "10 long, though they're still in its bank"
            SEEK_       fdz, 0, 0
            READ_       resz, fdz, 100, bufz
            EXPECT_A    10, "read back"
            lda         bufz + 9
            EXPECT_A    'j', "as written"
            OPEN_       s_newz, O_RDWR, fd                  ; Another fd: one bank, the same bytes
            READ_       res, fd, 100, buf
            EXPECT_A    10, "by another fd too"
            USED_
            EXPECT_A    1, "one bank for both"
            SEEK_       fd, 0, 2
            lda         r0
            EXPECT_A    10, "its end, from the other"
            WRITE_      res, fd, 3, s_hello
            SEEK_       fdz, 0, 0
            READ_       resz, fdz, 100, bufz
            EXPECT_A    13, "what the other wrote after it"
            SEEK_       fdz, 6000, 0                        ; (Another piece: the first goes to the card)
            WRITE_      resz, fdz, 5, s_hello
            SEEK_       fd, 0, 0
            READ_       res, fd, 2048, buf
            lda         res + 1
            EXPECT_A    8, "back to the first"
            lda         buf + 12
            EXPECT_A    'c', "as it was"
            lda         buf + 13
            EXPECT_A    0, "zeros after it"
            SEEK_       fd, 6000, 0
            READ_       res, fd, 100, buf
            EXPECT_A    5, "and the second"
            OPEN_       s_newz, O_WRITE | O_TRUNC, fd3
            EXPECT_OK   "O_TRUNC by a third"
            SEEK_       fdz, 0, 0
            READ_       resz, fdz, 100, bufz
            EXPECT_A    0, "the first sees it empty"
            WRITE_      res, fd3, 4, s_hello
            CLOSE_      fd3
            EXPECT_OK   "closed"
            CLOSE_      fd
            SEEK_       fdz, 0, 0
            READ_       resz, fdz, 100, bufz
            EXPECT_A    4, "and with what's written since"
            USED_
            EXPECT_A    1, "the bank still"
            CLOSE_      fdz
            USED_
            EXPECT_A    0, "and given back with the last"

; ---- The same done to a file and its twin
            stz         what
            CREATE_     s_p, O_RDWR, 0, fd
            CREATE_     s_z, O_RDWR, DM_COMPRESS, fdz
            stz         len
            stz         len + 1
            stz         len + 2
            stz         len + 3
            lda         buf + 2
            jsr         ops
            EXPECT_A    0, "200 things done to twins: the same"
            jsr         whole
            EXPECT_A    0, "and at the end"
            jsr         close2
            EXPECT_OK   "both closed"
            OPEN_       s_far, O_RDWR, fd                   ; The PC's, long: writes all over it
            OPEN_       s_farz, O_RDWR, fdz
            lda         #100
            sta         turns
            stz         bad
@far:
            jsr         farwrite
            dec         turns
            bne         @far
            lda         bad
            EXPECT_A    0, "100 writes in 800,000 bytes"
            jsr         whole
            EXPECT_A    0, "the same after them"
            jsr         close2
            USED_
            EXPECT_A    0, "every bank given back"

; ---- A far end: a hole's zeros on the way
            CREATE_     s_gap, O_RDWR, 0, fd
            CREATE_     s_gapz, O_RDWR, DM_COMPRESS, fdz
            WRITE_      res, fd, 5, s_hello
            WRITE_      resz, fdz, 5, s_hello
            SEEK_       fd, 2000000, 0
            SEEK_       fdz, 2000000, 0
            WRITE_      res, fd, 5, s_hello
            WRITE_      resz, fdz, 5, s_hello
            EXPECT_OK   "2,000,000 bytes on"
            SEEK_       fd, 700000, 0
            SEEK_       fdz, 700000, 0
            LDR         size, 2048
            jsr         fill
            jsr         wpair
            SEEK_       fd, 0, 0
            SEEK_       fdz, 0, 0
            LDR         size, 100
            jsr         pair
            sta         bad
            SEEK_       fd, 698000, 0
            SEEK_       fdz, 698000, 0
            LDR         size, 2048
            jsr         pair
            ora         bad
            sta         bad
            jsr         pair
            ora         bad
            sta         bad
            jsr         pair
            ora         bad
            sta         bad
            SEEK_       fd, 1999000, 0
            SEEK_       fdz, 1999000, 0
            jsr         pair
            ora         bad
            EXPECT_A    0, "the same at its parts"
            jsr         close2

; ---- From the bank window
            lda         #1
            jsr         BANKS_ALLOC
            sta         bank
            sta         RAM_BANK
            jsr         noise
            LDR         p, buf
            LDR         q, WIN_LOW
            ldx         #3
            ldy         #0
:
            lda         (p),Y
            sta         (q),Y
            iny
            bne         :-
            inc         p + 1
            inc         q + 1
            dex
            bne         :-
            CREATE_     s_newz, O_RDWR, DM_COMPRESS, fdz
            SEEK_       fdz, 4000, 0                        ; (Over two pieces)
            WRITE_      resz, fdz, 700, WIN_LOW
            EXPECT_OK   "written from the bank window"
            lda         RAM_BANK
            eor         bank
            EXPECT_A    0, "the bank there as it was"
            SEEK_       fdz, 4000, 0
            READ_       resz, fdz, 700, bufz
            CLOSE_      fdz
            stz         RAM_BANK
            lda         bank
            ldx         #1
            jsr         BANKS_FREE
            stz         bad
            ldy         #0
:
            lda         buf,Y
            cmp         bufz,Y
            bne         :+
            lda         buf + 700 - 256,Y
            cmp         bufz + 700 - 256,Y
            bne         :+
            iny
            bne         :-
            bra         :++
:
            inc         bad
:
            lda         bad
            EXPECT_A    0, "the same bytes"

; ---- Append-only
            CREATE_     s_appz, O_RDWR, DM_COMPRESS | DM_APPEND, fdz
            WRITE_      resz, fdz, 6, s_hello
            SEEK_       fdz, 0, 0
            WRITE_      resz, fdz, 4, s_hello + 6
            SEEK_       fdz, 0, 0
            READ_       resz, fdz, 100, bufz
            EXPECT_A    10, "append-only: at its end"
            lda         bufz + 9
            EXPECT_A    'j', "in order"
            CLOSE_      fdz

            CREATE_     s_newz, O_RDWR | O_COMPRESS, 0, fdz ; O_COMPRESS
            CLOSE_      fdz
            QTYPE_      s_newz
            EXPECT_A    QT_COMPRESS, "CREATE with O_COMPRESS: compressed"
            CREATE_     s_newz, O_RDWR, 0, fdz              ; (Written over: what it is)
            CLOSE_      fdz
            QTYPE_      s_newz
            EXPECT_A    QT_COMPRESS, "made again without: still"

; ---- Directories
            CREATE_     s_dir, O_READ, DM_DIR | DM_COMPRESS, fd
            EXPECT_OK   "a directory with DM_COMPRESS"
            CLOSE_      fd
            QTYPE_      s_dir
            EXPECT_A    QT_DIR, "its qid type: a directory's"
            lda         recz + SR_MODE + 1
            and         #<~1
            EXPECT_A    DM_DIR | DM_COMPRESS, "its mode: marked"
            CREATE_     s_dirf, O_RDWR, 0, fdz
            WRITE_      resz, fdz, 10, s_hello
            CLOSE_      fdz
            QTYPE_      s_dirf
            EXPECT_A    QT_COMPRESS, "a file made in it: compressed"
            CREATE_     s_dird, O_READ, DM_DIR, fd
            CLOSE_      fd
            QTYPE_      s_dird
            lda         recz + SR_MODE + 1
            and         #<~1
            EXPECT_A    DM_DIR | DM_COMPRESS, "a directory: marked"
            LDR         r0, s_dirf                          ; Moved nowhere, renamed: what it is
            jsr         norec
            LDR         p, s_other
            ldy         #0
:
            lda         (p),Y
            sta         rec,Y
            beq         :+
            iny
            bra         :-
:
            LDR         r0, s_dirf
            LDR         r1, rec
            jsr         WSTAT
            EXPECT_OK   "renamed"
            QTYPE_      s_diro
            EXPECT_A    QT_COMPRESS, "compressed still"
            CREATE_     s_plain, O_READ, DM_DIR, fd         ; A plain one's file, then marked
            CLOSE_      fd
            CREATE_     s_plainf, O_WRITE, 0, fd
            WRITE_      res, fd, 10, s_hello
            CLOSE_      fd
            jsr         norec
            LDR         rec + SR_MODE, (DM_DIR | DM_COMPRESS) << 8 | $B6
            LDR         r0, s_plain
            LDR         r1, rec
            jsr         WSTAT
            EXPECT_OK   "a directory marked"
            QTYPE_      s_plainf
            EXPECT_A    0, "the file there already: plain"
            OPEN_       s_plainf, O_READ, fd3               ; Made again while it's open: plain; then: compressed
            CREATE_     s_plainf, O_WRITE, 0, fd
            WRITE_      res, fd, 10, s_hello
            CLOSE_      fd
            CLOSE_      fd3
            QTYPE_      s_plainf
            EXPECT_A    0, "made again while another has it: plain"
            CREATE_     s_plainf, O_WRITE, 0, fd
            WRITE_      res, fd, 10, s_hello
            CLOSE_      fd
            QTYPE_      s_plainf
            EXPECT_A    QT_COMPRESS, "made again: compressed"
            jsr         norec
            LDR         rec + SR_MODE, DM_DIR << 8 | $B6
            LDR         r0, s_plain
            LDR         r1, rec
            jsr         WSTAT
            CREATE_     s_plaing, O_WRITE, 0, fd
            CLOSE_      fd
            QTYPE_      s_plaing
            EXPECT_A    0, "unmarked: a file made in it is plain"

; ---- A card of version 2: 3 with its first; and one with room for little
            CREATE_     s_c1, O_RDWR, DM_COMPRESS, fdz
            EXPECT_OK   "one on a card of version 2"
            WRITE_      resz, fdz, 10, s_hello
            CLOSE_      fdz
            CREATE_     s_c2, O_RDWR, DM_COMPRESS, fdz
            lda         #0                                  ; Noise till it's full
            sta         bad
            stz         turns
@more:
            LDR         size, 2048
            jsr         noise
            WRITE_      resz, fdz, 2048, buf
            bcs         @full
            dec         turns
            bne         @more
            inc         bad
@full:
            sta         what
            lda         bad
            EXPECT_A    0, "a card gets full"
            lda         what
            EXPECT_A    E_NOSPC, "WRITE: E_NOSPC"
            WRITE_      resz, fdz, 10, s_hello
            EXPECT_ERR  E_NOSPC, "and again"
            SEEK_       fdz, 0, 0
            READ_       resz, fdz, 2048, bufz
            lda         resz + 1
            EXPECT_A    8, "what's there is read"
            CLOSE_      fdz
            EXPECT_ERR  E_NOSPC, "and CLOSE"
            LDR         r0, s_c2
            jsr         REMOVE
            EXPECT_OK   "removed"
            CREATE_     s_c2, O_RDWR, DM_COMPRESS, fdz
            WRITE_      resz, fdz, 10, s_hello
            CLOSE_      fdz
            EXPECT_OK   "room again"
            USED_
            EXPECT_A    0, "every bank given back still"

; ---- The time it takes
            OPEN_       s_text, O_READ, fd
            MARK        "<b0"
            MARK        "b0>"
            MARK        "<rd"
            lda         #32
            sta         turns
:
            READ_       res, fd, 512, buf
            dec         turns
            bne         :-
            MARK        "rd>"
            SEEK_       fd, 0, 0
            CREATE_     s_newz, O_WRITE, DM_COMPRESS, fdz
            MARK        "<zw"
            lda         #32
            sta         turns
:
            READ_       res, fd, 512, buf
            WRITE_      resz, fdz, 512, buf
            dec         turns
            bne         :-
            CLOSE_      fdz
            MARK        "zw>"
            LDR         r0, s_crlf
            jsr         PUTS
            lda         resz + 1
            EXPECT_A    2, "16K written in 512s"

            DONE        "t_zwrite"

; ---- Twins

close2:
            CLOSE_      fd
            CLOSE_      fdz
            rts

; .A things done to both, picked by rand.  OUT: .A = 0: they were the same all the way; or what the first wrong one was, + 1
ops:
            sta         turns
            stz         what
@next:
            jsr         rand
            and         #15
            sta         bank
            asl
            tax
            stz         bad
            jsr         @go
            jsr         stats
            ora         bad
            beq         :+
            lda         what
            bne         :+
            ldx         bank
            inx
            stx         what
:
            lda         turns                               ; (All of them, now and then)
            and         #$1F
            bne         :+
            jsr         whole
            beq         :+
            lda         what
            bne         :+
            lda         #$80
            ora         bank
            sta         what
:
            dec         turns
            bne         @next
            lda         what
            rts

@go:
            jmp         (@vectors,X)

@vectors:   .word       @any, @any, @any, @any, @any, @any, @end, @end, @end, @past, @short, @long, @none, @again, @look, @any

@any:                                                       ; Somewhere in them (or in the first 32K: they grow)
            jsr         place
            jsr         both
@put:
            jsr         bytes
            jsr         fill
            jmp         wpair

@end:
            SEEK_       fd, 0, 2
            SEEK_       fdz, 0, 2
            bra         @put

@past:                                                      ; Past the end, by 0 to 16K
            jsr         rand
            lda         pick
            sta         r0
            lda         pick + 1
            and         #$3F
            sta         r0 + 1
            stz         r1
            stz         r1 + 1
            lda         r0
            pha
            lda         r0 + 1
            pha
            lda         fd
            ldx         #2
            jsr         SEEK
            pla
            sta         r0 + 1
            pla
            sta         r0
            stz         r1
            stz         r1 + 1
            lda         fdz
            ldx         #2
            jsr         SEEK
            bra         @put

@short:                                                     ; Shorter: anywhere in the first 32K, if they're that long
            jsr         stats
            jsr         place
            lda         rec + SR_LENGTH + 2
            ora         rec + SR_LENGTH + 3
            bne         @length
            lda         r0
            cmp         rec + SR_LENGTH
            lda         r0 + 1
            sbc         rec + SR_LENGTH + 1
            bcc         @length
            rts

@long:
            jsr         stats
            jsr         rand
            clc
            lda         rec + SR_LENGTH
            adc         pick
            sta         r0
            lda         pick + 1
            and         #$1F
            adc         rec + SR_LENGTH + 1
            sta         r0 + 1
            lda         rec + SR_LENGTH + 2
            adc         #0
            sta         r1
            stz         r1 + 1
@length:
            jsr         norec
            lda         r0
            sta         rec + SR_LENGTH
            lda         r0 + 1
            sta         rec + SR_LENGTH + 1
            lda         r1
            sta         rec + SR_LENGTH + 2
            stz         rec + SR_LENGTH + 3
            LDR         r0, rec
            lda         fd
            jsr         FWSTAT
            bcs         @wrong
            LDR         r0, rec
            lda         fdz
            jsr         FWSTAT
            bcs         @wrong
            rts

@wrong:
            inc         bad
            rts

@none:
            LDR         r1, 0
            LDR         r0, buf
            lda         fdz
            jsr         WRITE
            bcs         @wrong
            rts

@again:
            jsr         close2
            bcs         @wrong
            OPEN_       s_p, O_RDWR, fd
            OPEN_       s_z, O_RDWR, fdz
            bcs         @wrong
            rts

@look:
            jsr         place
            jsr         both
            jsr         bytes
            jsr         pair
            sta         bad
            rts

; A write of up to 2,048 bytes anywhere in the long twins
farwrite:
            jsr         rand
            lda         pick
            sta         r1
            pha
            jsr         rand
            pla
            and         #$0F
            cmp         #12
            bcc         :+
            lda         #5
:
            sta         r1
            stz         r1 + 1
            lda         pick
            sta         r0
            lda         pick + 1
            sta         r0 + 1
            jsr         both
            jsr         bytes
            jsr         fill
            jmp         wpair

; r0, r1 = a place in the first 32K
place:
            jsr         rand
            sta         r0
            lda         pick + 1
            and         #$7F
            sta         r0 + 1
            stz         r1
            stz         r1 + 1
            rts

; size = 1 to 2,048
bytes:
            jsr         rand
            sta         size
            lda         pick + 1
            and         #7
            sta         size + 1
            inc         size
            bne         :+
            inc         size + 1
:
            rts

; buf: zeros, noise, or some of this module's code: it packs a little (r0, r1 changed)
fill:
            jsr         rand
            and         #7
            beq         @zeros
            cmp         #1
            beq         noise
            lda         pick + 1
            and         #7
            ora         #$C0
            sta         p + 1
            lda         pick
            sta         p
            bra         :+
@zeros:
            LDR         p, zeros
:
            LDR         q, buf
            ldx         #8
            ldy         #0
:
            lda         (p),Y
            sta         (q),Y
            iny
            bne         :-
            lda         p + 1
            cmp         #>zeros
            beq         :+
            inc         p + 1
:
            inc         q + 1
            dex
            bne         :--
            rts

noise:
            LDR         q, buf
            ldx         #8
@page:
            phx
            ldy         #0
:
            ldx         #3
:
            lsr         pick + 1
            ror         pick
            bcc         :+
            lda         pick + 1
            eor         #$B4
            sta         pick + 1
:
            dex
            bne         :--
            lda         pick
            sta         (q),Y
            iny
            bne         :---
            inc         q + 1
            plx
            dex
            bne         @page
            rts

; buf's size bytes to both, where they are
wpair:
            LDR         r0, buf
            MOVR        r1, size
            lda         fd
            jsr         WRITE
            bcs         @error
            cmp         size
            bne         @error
            LDR         r0, buf
            MOVR        r1, size
            lda         fdz
            jsr         WRITE
            bcs         @error
            cmp         size
            bne         @error
            cpx         size + 1
            bne         @error
            rts

@error:
            inc         bad
            rts

; Both files' lengths (rec, recz).  OUT: .A = 0: the same
stats:
            LDR         r0, rec
            lda         fd
            jsr         FSTAT
            LDR         r0, recz
            lda         fdz
            jsr         FSTAT
            ldx         #3
:
            lda         rec + SR_LENGTH,X
            cmp         recz + SR_LENGTH,X
            bne         :+
            dex
            bpl         :-
            lda         #0
            rts
:
            lda         #1
            rts

; Both read from start to end.  OUT: .A = 0, Z = 1: the same bytes
whole:
            jsr         rewind
            LDR         size, 2048
            stz         len
@next:
            jsr         pair
            ora         len
            sta         len
            lda         resz
            ora         resz + 1
            bne         @next
            lda         len
            rts

; Both files' offsets to r0, r1; rewind: to 0
rewind:
            LDR         r0, 0
            LDR         r1, 0
both:
            lda         r0
            pha
            lda         r0 + 1
            pha
            lda         r1
            pha
            lda         r1 + 1
            pha
            lda         fd
            ldx         #0
            jsr         SEEK
            pla
            sta         r1 + 1
            pla
            sta         r1
            pla
            sta         r0 + 1
            pla
            sta         r0
            lda         fdz
            ldx         #0
            jmp         SEEK

; size bytes of each, from where they are.  OUT: .A = 0: the same
pair:
            LDR         r0, buf
            MOVR        r1, size
            lda         fd
            jsr         READ
            bcs         @error
            sta         res
            stx         res + 1
            LDR         r0, bufz
            MOVR        r1, size
            lda         fdz
            jsr         READ
            bcs         @error
            sta         resz
            stx         resz + 1
            bra         same

@error:
            stz         resz
            stz         resz + 1
            lda         #$EE
            rts

; res bytes at buf the resz at bufz (or at q)?  OUT: .A = 0: they are
same:
            LDR         q, bufz
sameq:
            LDR         p, buf
            lda         res
            cmp         resz
            bne         @no
            ldx         res + 1
            cpx         resz + 1
            bne         @no
            ldy         #0
            inx
@byte:
            cpy         res
            bne         :+
            cpx         #1
            beq         @yes
:
            lda         (p),Y
            cmp         (q),Y
            bne         @no
            iny
            bne         @byte
            inc         p + 1
            inc         q + 1
            dex
            bra         @byte

@yes:
            lda         #0
            rts

@no:
            lda         #1
            rts

rand:
            ldx         #11                                 ; (Bits that aren't the last call's)
:
            lsr         pick + 1
            ror         pick
            bcc         :+
            lda         pick + 1
            eor         #$B4
            sta         pick + 1
:
            dex
            bne         :--
            lda         pick
            rts

; rec: nothing to change
norec:
            ldx         #SR_SIZE - 1
            lda         #$FF
:
            sta         rec,X
            dex
            bpl         :-
            ldx         #31
:
            stz         rec + SR_NAME,X
            dex
            bpl         :-
            rts


.rodata
s_cons:     .byte       "#c/cons", 0
s_crlf:     .byte       13, 10, 0
s_hello:    .byte       "abcdefghij"
s_seed:     .byte       "#f/0/seed", 0
s_text:     .byte       "#f/0/text", 0
s_newz:     .byte       "#f/0/new.z", 0
s_p:        .byte       "#f/0/p", 0
s_z:        .byte       "#f/0/p.z", 0
s_far:      .byte       "#f/0/far", 0
s_farz:     .byte       "#f/0/far.z", 0
s_gap:      .byte       "#f/0/gap", 0
s_gapz:     .byte       "#f/0/gap.z", 0
s_appz:     .byte       "#f/0/app.z", 0
s_dir:      .byte       "#f/0/dir", 0
s_dirf:     .byte       "#f/0/dir/f", 0
s_diro:     .byte       "#f/0/dir/other", 0
s_dird:     .byte       "#f/0/dir/sub", 0
s_other:    .byte       "other", 0
s_plain:    .byte       "#f/0/plain", 0
s_plainf:   .byte       "#f/0/plain/f", 0
s_plaing:   .byte       "#f/0/plain/g", 0
s_c1:       .byte       "#f/1/a.z", 0
s_c2:       .byte       "#f/2/a.z", 0
            .align      256
zeros:      .res        256, 0
