; ****************************************************************************
; t_pieces - compressed files (docs/design/plans/COMPRESS.md, step 2; kernel/pieces.s, HydraFS's hfs/packed.s), run as init,
; its card (0) made by the PC tool (tests.js: piecesCard), with some files twice, plain and compressed.  A compressed file
; read is its plain twin: from start to end, in pieces of all sizes, and from places anywhere in it; into a buffer in the
; caller's own bank; files of no bytes, 1, 4,096, 4,097, zeros; one of 800,000, whose map is in two parts; the ROM disk's.
; Its stat (its length, its mark); a shared bank from its first READ, given back at its close; an fd shared; no memory;
; what can't be done to it yet; COMPRESS and O_COMPRESS of it; a damaged piece, and the good ones beside it; the time a
; byte takes.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "testlib.inc"

            HYX2_PROGRAM "t_pieces", main

RAM_BANK    = $00
WIN_LOW     = $7FC0                                         ; (A buffer across the window's start)
MIX_SIZE    = 97000                                         ; (tests.js's)
FAR_SIZE    = 800000

.zeropage
fd:         .res        1                                   ; The plain one ...
fdz:        .res        1                                   ;   and the compressed
res:        .res        2                                   ; A READ's answer
resz:       .res        2
size:       .res        2                                   ; A READ's count
bad:        .res        1
turns:      .res        1
bank:       .res        1
seg:        .res        1
used:       .res        1                                   ; The shared banks in use at first
pick:       .res        2                                   ; rand's
p:          .res        2
q:          .res        2
top:        .res        1                                   ; seeks': the most an offset's third byte is

.bss
rec:        .res        SR_SIZE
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

main:
            stz         T_FAILS
            ldx         #3                                  ; Fds 0-2: the console
:
            phx
            OPEN_       s_cons, O_RDWR
            plx
            dex
            bne         :-
            LDR         pick, $ACE1

; ---- What it's like: its stat, its bank
            OPEN_       s_mix, O_READ, fd                   ; (The card started)
            EXPECT_OK   "the card, version 3"
            CLOSE_      fd
            jsr         SEGINFO
            stx         used
            LDR         r0, s_mixz
            LDR         r1, rec
            jsr         STAT
            EXPECT_OK   "STAT of a compressed file"
            lda         rec + SR_QTYPE
            EXPECT_A    QT_COMPRESS, "its qid type: QT_COMPRESS"
            lda         rec + SR_MODE + 1
            and         #DM_COMPRESS
            EXPECT_A    DM_COMPRESS, "its mode: DM_COMPRESS"
            lda         rec + SR_LENGTH
            eor         #<MIX_SIZE
            sta         bad
            lda         rec + SR_LENGTH + 1
            eor         #<(MIX_SIZE >> 8)
            ora         bad
            sta         bad
            lda         rec + SR_LENGTH + 2
            eor         #<(MIX_SIZE >> 16)
            ora         bad
            EXPECT_A    0, "its length: its own, unpacked"
            OPEN_       s_mixz, O_READ, fdz
            EXPECT_OK   "opened"
            USED_
            EXPECT_A    0, "no shared bank yet"
            READ_       resz, fdz, 10, bufz
            EXPECT_A    10, "10 bytes read"
            USED_
            EXPECT_A    1, "a shared bank now"
            CLOSE_      fdz
            EXPECT_OK   "closed"
            USED_
            EXPECT_A    0, "and given back"

; ---- From start to end, and from anywhere
            TWINS_      s_mix, s_mixz
            LDR         size, 512
            jsr         whole
            EXPECT_A    0, "97,000 bytes, 512 at a time: its twin's"
            jsr         rewind
            jsr         sizes
            EXPECT_A    0, "again, 1 to 2,048 at a time"
            lda         #1
            sta         top
            jsr         seeks
            EXPECT_A    0, "from 100 places, some past its end"
            LDR         r0, .loword(-5000)                  ; From its end
            LDR         r1, .hiword(-5000)
            lda         fdz
            ldx         #2
            jsr         SEEK
            ldx         r1
            stx         turns
            EXPECT_OK   "SEEK from its end"
            lda         turns
            EXPECT_A    <((MIX_SIZE - 5000) >> 16), "its place"
            LDR         r0, .loword(MIX_SIZE - 5000)
            LDR         r1, .hiword(MIX_SIZE - 5000)
            lda         fd
            ldx         #0
            jsr         SEEK
            LDR         size, 2048
            jsr         rest
            EXPECT_A    0, "read from there to its end"
            jsr         rewind                              ; An fd's copy: one offset, one bank
            lda         fdz
            jsr         DUP
            sta         turns
            EXPECT_OK   "DUP"
            READ_       resz, turns, 300, bufz
            READ_       resz, fdz, 300, bufz
            READ_       res, fd, 300, buf
            READ_       res, fd, 300, buf
            jsr         same
            EXPECT_A    0, "read by either: one offset"
            USED_
            EXPECT_A    1, "and one bank"
            CLOSE_      turns
            READ_       resz, fdz, 300, bufz
            READ_       res, fd, 300, buf
            jsr         same
            EXPECT_A    0, "one closed: the other still"

; ---- Into the caller's own bank, where the kernel's goes
            lda         #1
            jsr         BANKS_ALLOC
            sta         bank
            sta         RAM_BANK
            jsr         rewind
            READ_       res, fd, 700, buf
            READ_       resz, fdz, 700, WIN_LOW
            EXPECT_OK   "read into the bank window"
            lda         RAM_BANK
            eor         bank
            EXPECT_A    0, "the bank there as it was"
            LDR         q, WIN_LOW
            jsr         sameq
            EXPECT_A    0, "the same bytes"
            stz         RAM_BANK
            lda         bank
            ldx         #1
            jsr         BANKS_FREE
            CLOSE_      fd
            CLOSE_      fdz

; ---- Files of other sizes
            LDR         size, 2048
            TWINS_      s_k4, s_k4z
            jsr         whole
            EXPECT_A    0, "4,096 bytes: no map"
            jsr         close2
            TWINS_      s_k4b, s_k4bz
            jsr         whole
            EXPECT_A    0, "4,097: a map, two pieces"
            jsr         close2
            TWINS_      s_zeros, s_zerosz
            jsr         whole
            EXPECT_A    0, "20,000 zeros, on no block"
            jsr         close2
            TWINS_      s_noise, s_noisez
            jsr         whole
            EXPECT_A    0, "noise: its pieces as they are"
            jsr         close2
            OPEN_       s_onez, O_READ, fdz
            READ_       resz, fdz, 100, bufz
            EXPECT_A    1, "a byte"
            READ_       resz, fdz, 100, bufz
            EXPECT_A    0, "its end"
            CLOSE_      fdz
            OPEN_       s_emptyz, O_READ, fdz
            READ_       resz, fdz, 100, bufz
            EXPECT_OK   "none"
            lda         resz
            EXPECT_A    0, "its end at once"
            CLOSE_      fdz
            TWINS_      s_far, s_farz
            lda         #12
            sta         top
            jsr         seeks
            EXPECT_A    0, "800,000 bytes: from 100 places"
            LDR         r0, .loword(128 * 4096 - 3000)      ; (Its map's second part starts here)
            LDR         r1, .hiword(128 * 4096 - 3000)
            jsr         both
            READ_       res, fd, 2048, buf
            READ_       resz, fdz, 2048, bufz
            jsr         same
            sta         turns
            READ_       res, fd, 2048, buf
            READ_       resz, fdz, 2048, bufz
            jsr         same
            ora         turns
            EXPECT_A    0, "across its 128th piece's start"
            jsr         close2

; ---- The ROM disk's
            LDR         r0, s_x
            LDR         r1, s_rom
            lda         #MREPL
            ldx         #'f'
            jsr         MOUNT
            EXPECT_OK   "the ROM disk mounted"
            LDR         r0, s_romz
            LDR         r1, rec
            jsr         STAT
            lda         rec + SR_QTYPE
            EXPECT_A    QT_COMPRESS, "its file compressed"
            TWINS_      s_romtext, s_romz
            LDR         size, 512
            jsr         whole
            EXPECT_A    0, "the card's twin of it"
            jsr         close2

; ---- What can't be done to it yet, and what can
            OPEN_       s_mixz, O_RDWR
            EXPECT_ERR  E_PERM, "opened to be written: E_PERM"
            OPEN_       s_mixz, O_WRITE | O_TRUNC
            EXPECT_ERR  E_PERM, "O_TRUNC: E_PERM"
            LDR         r0, s_mixz
            lda         #O_WRITE
            ldx         #0
            jsr         CREATE
            EXPECT_ERR  E_PERM, "CREATE over it: E_PERM"
            jsr         norec
            stz         rec + SR_LENGTH
            stz         rec + SR_LENGTH + 1
            stz         rec + SR_LENGTH + 2
            stz         rec + SR_LENGTH + 3
            LDR         r0, s_mixz
            LDR         r1, rec
            jsr         WSTAT
            EXPECT_ERR  E_PERM, "a length: E_PERM"
            jsr         norec
            lda         #<$1B6                              ; (rw for all)
            sta         rec + SR_MODE
            lda         #>$1B6
            sta         rec + SR_MODE + 1
            LDR         r0, s_k4z
            LDR         r1, rec
            jsr         WSTAT
            EXPECT_OK   "its mode"
            LDR         size, 1000
            TWINS_      s_k4, s_k4z
            jsr         whole
            EXPECT_A    0, "compressed still"
            jsr         close2
            LDR         r0, s_zerosz
            jsr         REMOVE
            EXPECT_OK   "one removed"

; ---- COMPRESS, and O_COMPRESS
            TWINS_      s_k4b, s_k4bz
            CLOSE_      fdz
            OPEN_       s_k4bz, O_READ | O_COMPRESS, fdz
            EXPECT_OK   "O_COMPRESS"
            LDR         size, 512
            jsr         whole
            EXPECT_A    0, "as without it"
            lda         fdz
            ldx         #Z_READS
            jsr         COMPRESS
            EXPECT_OK   "COMPRESS: it is"
            lda         fdz
            ldx         #0
            jsr         COMPRESS
            EXPECT_ERR  E_INVAL, "not to be: E_INVAL"
            jsr         rewind
            jsr         whole
            EXPECT_A    0, "read again"
            jsr         close2

; ---- A damaged piece
            OPEN_       s_badz, O_READ, fdz
            READ_       resz, fdz, 100, bufz
            EXPECT_A    100, "its first piece's good"
            LDR         r0, 4096
            LDR         r1, 0
            lda         fdz
            ldx         #0
            jsr         SEEK
            READ_       resz, fdz, 100, bufz
            EXPECT_ERR  E_IO, "its second, damaged: E_IO"
            READ_       resz, fdz, 100, bufz
            EXPECT_ERR  E_IO, "again"
            LDR         r0, 4000
            LDR         r1, 0
            lda         fdz
            ldx         #0
            jsr         SEEK
            READ_       resz, fdz, 1000, bufz
            EXPECT_A    96, "up to it: the 96 before it"
            LDR         r0, 8192
            LDR         r1, 0
            lda         fdz
            ldx         #0
            jsr         SEEK
            READ_       resz, fdz, 100, bufz
            EXPECT_A    100, "its third's good"
            CLOSE_      fdz

; ---- No memory
            jsr         SEGINFO                             ; (total - used)
            stx         size
            sec
            sbc         size
            jsr         SEG_CREATE
            sta         seg
            EXPECT_OK   "all of the shared RAM taken"
            TWINS_      s_mix, s_mixz
            EXPECT_OK   "opened"
            READ_       resz, fdz, 100, bufz
            EXPECT_ERR  E_NOMEM, "read: E_NOMEM"
            lda         seg
            jsr         SEG_DETACH
            LDR         size, 2048
            jsr         whole
            EXPECT_A    0, "with room again: read"
            jsr         close2
            USED_
            EXPECT_A    0, "every bank given back"

; ---- The time it takes
            OPEN_       s_codez, O_READ, fdz
            READ_       resz, fdz, 2048, bufz               ; (Its first piece: the map in hand too)
            READ_       resz, fdz, 2048, bufz
            MARK        "<b0"
            MARK        "b0>"
            MARK        "<pz"
            lda         #32
            sta         turns
:
            READ_       resz, fdz, 512, bufz
            dec         turns
            bne         :-
            MARK        "pz>"
            jsr         crlf
            lda         resz + 1
            EXPECT_A    2, "16K read in 512s"
            CLOSE_      fdz

            DONE        "t_pieces"

; ---- The pieces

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

close2:
            CLOSE_      fd
            CLOSE_      fdz
            rts

; Both files read to their ends, size bytes at a time (sizes: 1 to 2,048, as rand says).  OUT: .A = 0: the same bytes
sizes:
            lda         #1
            bra         :+
whole:
rest:
            lda         #0
:
            sta         turns
            stz         bad
@next:
            lda         turns
            beq         :+
            jsr         rand
            sta         size
            lda         pick + 1
            and         #7
            sta         size + 1
            inc         size
            bne         :+
            inc         size + 1
:
            jsr         pair
            ora         bad
            sta         bad
            lda         resz
            ora         resz + 1
            bne         @next
            lda         bad
            rts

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

; 100 READs of 1 to 2,048 bytes from places up to (top + 1) * 64K.  OUT: .A = 0: the same bytes each time
seeks:
            lda         #100
            sta         turns
            stz         bad
@next:
            jsr         rand
            lda         pick
            pha
            lda         pick + 1
            pha
            jsr         rand
            lda         pick + 1
@under:
            cmp         top
            bcc         :+
            sbc         top
            bra         @under
:
            sta         r1
            stz         r1 + 1
            pla
            sta         r0 + 1
            pla
            sta         r0
            jsr         both
            jsr         rand
            lda         pick
            sta         size
            lda         pick + 1
            and         #7
            sta         size + 1
            inc         size
            bne         :+
            inc         size + 1
:
            jsr         pair
            ora         bad
            sta         bad
            dec         turns
            bne         @next
            lda         bad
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

crlf:
            LDR         r0, s_crlf
            jmp         PUTS

.rodata
s_cons:     .byte       "#c/cons", 0
s_crlf:     .byte       13, 10, 0
s_mix:      .byte       "#f/0/mix", 0
s_mixz:     .byte       "#f/0/mix.z", 0
s_k4:       .byte       "#f/0/k4", 0
s_k4z:      .byte       "#f/0/k4.z", 0
s_k4b:      .byte       "#f/0/k4b", 0
s_k4bz:     .byte       "#f/0/k4b.z", 0
s_zeros:    .byte       "#f/0/zeros", 0
s_zerosz:   .byte       "#f/0/zeros.z", 0
s_noise:    .byte       "#f/0/noise", 0
s_noisez:   .byte       "#f/0/noise.z", 0
s_onez:     .byte       "#f/0/one.z", 0
s_emptyz:   .byte       "#f/0/empty.z", 0
s_far:      .byte       "#f/0/far", 0
s_farz:     .byte       "#f/0/far.z", 0
s_codez:    .byte       "#f/0/code.z", 0
s_badz:     .byte       "#f/0/bad.z", 0
s_x:        .byte       "x", 0
s_rom:      .byte       "/rom", 0
s_romz:     .byte       "/rom/doc/text", 0
s_romtext:  .byte       "#f/0/romtext", 0
