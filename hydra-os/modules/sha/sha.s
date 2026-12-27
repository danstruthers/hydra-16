; ****************************************************************************
; sha - the sha library (spec/sha.def): SHA-256, and HMAC-SHA256, the same with a key.  A library module (HT_LIBRARY) of
; one bank of the paged ROM, run in its caller's task through XCALL.  It has no RAM of its own: its work is in the first
; 1K of a RAM bank its caller lends it (r13), at $8000 while it runs, and its registers are the call registers (r0-r8).
;   A block is 64 bytes, and all the time goes there (sha_block, about 62,000 cycles).  Most of what SHA-256 does is to
; turn words of 32 bits round, by six amounts, each to be done a bit at a time here.  So they're looked up: a byte of a
; word turned round and added up is that of four bytes, each in a table of its own (R1_0 ...), and the turns by whole
; bytes are in which byte is looked up where.  15 tables, 3.8K; without them it takes twice as long.
;   It takes the same time for any bytes: there's no branch on one, and no table over a page's end.

.include "hydra.inc"
.include "hyx2.inc"
.include "shalib.inc"

            HYX2_LIBRARY "sha", "HEADER", "ROM"
.include "sha_jt.inc"

BANKREG     = $00                                           ; The task's RAM bank register

; The call registers it uses
from        = r0                                            ; The caller's bytes (END's: the hash's place)
left        = r1                                            ;   and how many
t           = r2                                            ; (4) A word worked
u           = r4                                            ; (A byte)
char        = r4 + 1                                        ; The caller's byte
flags       = r5                                            ; SF_
own         = r5 + 1                                        ; The caller's RAM bank
bits        = r6                                            ; (5) The message's length

; The work, in the RAM bank: the state a to h and the message's words, each in four planes (the bytes of one place, least
; first), so that a word is had by its number in .X.  The state's words go along two rows, a's and e's: a round adds one
; to each, and b, c, d (f, g, h) are those before it
A0          = $8000                                         ; (68 each: none over a page's end)
A1          = $8044
A2          = $8088
outer       = $80CC                                         ; (32) HMAC's: the state its second hash begins from
n           = $80EC                                         ; The bytes in block (64: not worked yet)
keyed       = $80ED                                         ; Its bit 7: a key's
blocks      = $80EE                                         ; (3) The blocks worked
A3          = $8100
E0          = $8144
E1          = $8188
E2          = $8200
E3          = $8244
hash        = $8288                                         ; (32) The hash so far: eight words, each its least byte first
block       = $82A8                                         ; (64) The bytes to work next
W0          = $8300                                         ; (64 each)
W1          = $8340
W2          = $8380
W3          = $83C0
.assert     W3 + 64 = $8000 + SHA_RAM, error, "sha.s: its work isn't SHA_RAM bytes"

.code

; ---- The entries

; INIT (spec/sha.def)
sha_init:
            jsr         enter
            jsr         start
            bra         leave

; The caller's bank kept, and the work's at $8000
enter:
            sta         flags
            lda         BANKREG
            sta         own
            lda         r13
            sta         BANKREG
            rts

; ADD
sha_add:
            jsr         enter
            jsr         more
leave:
            lda         own
            sta         BANKREG
            rts

; KEY: HMAC's two hashes begin with a block each of the key, all its bits turned over by $36 in one and $5C in the other.
; The second's is worked now, and its state kept (outer).  A key longer than a block is its hash
sha_key:
            jsr         enter
            jsr         start
            jsr         more
            ldx         n
            lda         blocks
            beq         :+                                  ; (A block at most: not worked yet)
            jsr         finish
            jsr         to_block
:
            cpx         #64                                 ; The rest of it 0
            beq         :+
            stz         block,x
            inx
            bra         :-
:
            lda         #$5C
            jsr         turn
            jsr         sha_begin
            jsr         sha_block
            ldx         #31
:
            lda         hash,x
            sta         outer,x
            dex
            bpl         :-
            lda         #$5C ^ $36
            jsr         turn
            jsr         start
            lda         #64
            sta         n
            lda         #$80
            sta         keyed
            bra         leave

; END
sha_end:
            jsr         enter
            jsr         finish
            bit         keyed
            bpl         @give
            jsr         to_block                            ; HMAC: that hash hashed, after the key's other block
            stx         n
            ldx         #31
:
            lda         outer,x
            sta         hash,x
            dex
            bpl         :-
            lda         #1
            sta         blocks
            stz         blocks + 1
            stz         blocks + 2
            jsr         finish
@give:
            ldy         #31
:
            tya                                             ; (Each word's most byte first)
            eor         #3
            tax
            lda         hash,x
            ldx         own
            stx         BANKREG
            sta         (from),y
            ldx         r13
            stx         BANKREG
            dey
            bpl         :-
            jmp         leave

; ---- The bytes to blocks

; A hash begun
start:
            stz         n
            stz         keyed
            stz         blocks
            stz         blocks + 1
            stz         blocks + 2
sha_begin:
            ldx         #31
:
            lda         begin,x
            sta         hash,x
            dex
            bpl         :-
            rts

; block's bytes each turned over by .A.  Keeps nothing
turn:
            sta         u
            ldx         #63
:
            lda         block,x
            eor         u
            sta         block,x
            dex
            bpl         :-
            rts

; The hash, 32 bytes, to block.  OUT: .X = 32
to_block:
            ldy         #0
:
            tya
            eor         #3
            tax
            lda         hash,x
            sta         block,y
            iny
            cpy         #32
            bne         :-
            ldx         #32
            rts

; The caller's bytes (left of them, at from) to block, each block worked as there's more than fills it
more:
            lda         left
            ora         left + 1
            beq         @rts
            lda         left                                ; (Its two bytes each counted down to 0)
            beq         :+
            inc         left + 1
:
            ldx         n
            ldy         #0
@byte:
            lda         own
            sta         BANKREG
            lda         (from),y
            sta         char
            lda         r13
            sta         BANKREG
            cpx         #64
            bne         :+
            jsr         work
:
            lda         char
            bmi         @high
@put:
            sta         block,x
            inx
            iny
            bne         :+
            inc         from + 1
:
            dec         left
            bne         @byte
            dec         left + 1
            bne         @byte
            stx         n
@rts:
            rts

@high:
            lda         flags                               ; A character past 127: UTF-8's two bytes
            lsr
            lda         char
            bcc         @put
            asl
            rol
            rol
            and         #3
            ora         #$C0
            sta         block,x
            inx
            cpx         #64
            bne         :+
            jsr         work
:
            lda         char
            and         #$3F
            ora         #$80
            bra         @put

; block worked.  OUT: .X = 0.  Keeps .Y
work:
            phy
            jsr         sha_block
            ply
            ldx         #0
            rts

; The message's end: a bit of 1, 0s, and its length in bits, eight bytes, to a block's end.  OUT: hash
finish:
            ldx         n
            cpx         #64
            bne         :+
            jsr         work
:
            txa                                             ; bits = 512 * blocks + 8 * n
            asl
            asl
            asl
            sta         bits
            txa
            lsr
            lsr
            lsr
            lsr
            lsr
            lsr                                             ; (n's bit 5, in C)
            lda         blocks
            rol
            sta         bits + 1
            lda         blocks + 1
            rol
            sta         bits + 2
            lda         blocks + 2
            rol
            sta         bits + 3
            lda         #0
            rol
            sta         bits + 4
            lda         #$80
            bra         @pad
@zero:
            lda         #0
@pad:
            cpx         #64                                 ; (No room for the length: a block more)
            bne         :+
            pha
            jsr         work
            pla
:
            sta         block,x
            inx
            cpx         #56
            bne         @zero
            stz         block + 56
            stz         block + 57
            stz         block + 58
            ldx         #4
            ldy         #0
:
            lda         bits,x
            sta         block + 59,y
            iny
            dex
            bpl         :-
            jmp         sha_block

; ---- A block

; op on a byte of a word: row ("A", "E", "W" or "K") its planes, k which byte (4: the first again), of its place from .X
.macro AT op, row, k, of
            op          .ident (.sprintf ("%s%d", row, (k) .mod 4)) + of,x
.endmacro

; .A = a byte of a word turned round and added up: the tables' of its four bytes.  k: which byte; row: "A", "E" or "W"; of:
; its word's place from .X; t0-t3: the tables of the byte in that place of the answer, the next above it ...
.macro TURNED k, row, of, t0, t1, t2, t3
            AT          ldy, row, k, of
            lda         t0,y
            AT          ldy, row, k + 1, of
            eor         t1,y
            AT          ldy, row, k + 2, of
            eor         t2,y
            AT          ldy, row, k + 3, of
            eor         t3,y
.endmacro

; block worked into hash (blocks one more).  Modifies .A, .X, .Y, t, u
sha_block:
            inc         blocks
            bne         :+
            inc         blocks + 1
            bne         :+
            inc         blocks + 2
:
            ldx         #0                                  ; The first 16 words: the block's, most byte first
            ldy         #0
@word:
            lda         block,y
            sta         W3,x
            lda         block + 1,y
            sta         W2,x
            lda         block + 2,y
            sta         W1,x
            lda         block + 3,y
            sta         W0,x
            iny
            iny
            iny
            iny
            inx
            cpx         #16
            bne         @word

; The others: W[x] = s1 (W[x - 2]) + W[x - 7] + s0 (W[x - 15]) + W[x - 16].  s1 is the word turned right 17 and 19 and moved
; right 10; s0, 7, 18 and 3: what's moved off the end doesn't come round, so the bytes at the top are apart
@more:
            clc
            ldy         W1 - 2,x                            ; (s1)
            lda         S1_1,y
            ldy         W2 - 2,x
            eor         S1_2,y
            ldy         W3 - 2,x
            eor         S1_3,y
            adc         W0 - 7,x
            sta         t
            ldy         W2 - 2,x
            lda         S1_1,y
            ldy         W3 - 2,x
            eor         S1_2,y
            ldy         W0 - 2,x
            eor         S1_3,y
            adc         W1 - 7,x
            sta         t + 1
            ldy         W3 - 2,x
            lda         S1_1,y
            ldy         W0 - 2,x
            eor         S1_2R,y
            ldy         W1 - 2,x
            eor         S1_3,y
            adc         W2 - 7,x
            sta         t + 2
            ldy         W1 - 2,x
            lda         S1_2R,y
            ldy         W2 - 2,x
            eor         S1_3,y
            adc         W3 - 7,x
            sta         t + 3
            clc
.repeat 4, k
    .if k < 3
            TURNED      k, "W", -15, S0_0, S0_1, S0_2, S0_3
    .else
            TURNED      k, "W", -15, S0_0, S0_1R, S0_2, S0_3
    .endif
            adc         t + k
            sta         t + k
.endrepeat
            clc
.repeat 4, k
            AT          lda, "W", k, -16
            adc         t + k
            AT          sta, "W", k, 0
.endrepeat
            inx
            cpx         #64
            beq         :+
            jmp         @more
:

.repeat 4, i                                                ; a to h: the hash so far
    .repeat 4, k
            lda         hash + 4 * i + k
            sta         .ident (.sprintf ("%s%d", "A", k)) + 3 - i
            lda         hash + 16 + 4 * i + k
            sta         .ident (.sprintf ("%s%d", "E", k)) + 3 - i
    .endrepeat
.endrepeat

; The 64 rounds: at .X, d to a are A's words .X to .X + 3 and h to e E's.
;   t = h + S1 (e) + (g ^ (e & (f ^ g))) + K + W; the new e = d + t; the new a = t + S0 (a) + (b ^ ((a ^ b) & (b ^ c)))
            ldx         #0
@round:
            clc
.repeat 4, k
            TURNED      k, "E", 3, R1_0, R1_1, R1_2, R1_3
            AT          adc, "E", k, 0
            sta         t + k
.endrepeat
            clc
.repeat 4, k
            AT          lda, "E", k, 2
            AT          eor, "E", k, 1
            AT          and, "E", k, 3
            AT          eor, "E", k, 1
            adc         t + k
            sta         t + k
.endrepeat
            clc
.repeat 4, k
            AT          lda, "K", k, 0
            adc         t + k
            sta         t + k
.endrepeat
            clc
.repeat 4, k
            AT          lda, "W", k, 0
            adc         t + k
            sta         t + k
.endrepeat
            clc
.repeat 4, k
            AT          lda, "A", k, 0
            adc         t + k
            AT          sta, "E", k, 4
.endrepeat
            clc
.repeat 4, k
            TURNED      k, "A", 3, R0_0, R0_1, R0_2, R0_3
            adc         t + k
            sta         t + k
.endrepeat
            clc
.repeat 4, k
            AT          lda, "A", k, 3
            AT          eor, "A", k, 2
            sta         u
            AT          lda, "A", k, 2
            AT          eor, "A", k, 1
            and         u
            AT          eor, "A", k, 2
            adc         t + k
            AT          sta, "A", k, 4
.endrepeat
            inx
            cpx         #64
            beq         :+
            jmp         @round
:

.repeat 4, i                                                ; a to h added to the hash so far
            clc
    .repeat 4, k
            lda         hash + 4 * i + k
            adc         .ident (.sprintf ("%s%d", "A", k)) + 67 - i
            sta         hash + 4 * i + k
    .endrepeat
            clc
    .repeat 4, k
            lda         hash + 16 + 4 * i + k
            adc         .ident (.sprintf ("%s%d", "E", k)) + 67 - i
            sta         hash + 16 + 4 * i + k
    .endrepeat
.endrepeat
            rts

; ---- The tables (each on a page of its own)
.rodata

; The rounds' numbers (the primes' cube roots' fractions), a plane at a time
.macro KS i, k0, k1, k2, k3, k4, k5, k6, k7
            .byte       <((k0) >> (8 * i)), <((k1) >> (8 * i)), <((k2) >> (8 * i)), <((k3) >> (8 * i))
            .byte       <((k4) >> (8 * i)), <((k5) >> (8 * i)), <((k6) >> (8 * i)), <((k7) >> (8 * i))
.endmacro
.macro ROUNDS
.repeat 4, i
    .ident  (.sprintf ("K%d", i)):
            KS          i, $428A2F98, $71374491, $B5C0FBCF, $E9B5DBA5, $3956C25B, $59F111F1, $923F82A4, $AB1C5ED5
            KS          i, $D807AA98, $12835B01, $243185BE, $550C7DC3, $72BE5D74, $80DEB1FE, $9BDC06A7, $C19BF174
            KS          i, $E49B69C1, $EFBE4786, $0FC19DC6, $240CA1CC, $2DE92C6F, $4A7484AA, $5CB0A9DC, $76F988DA
            KS          i, $983E5152, $A831C66D, $B00327C8, $BF597FC7, $C6E00BF3, $D5A79147, $06CA6351, $14292967
            KS          i, $27B70A85, $2E1B2138, $4D2C6DFC, $53380D13, $650A7354, $766A0ABB, $81C2C92E, $92722C85
            KS          i, $A2BFE8A1, $A81A664B, $C24B8B70, $C76C51A3, $D192E819, $D6990624, $F40E3585, $106AA070
            KS          i, $19A4C116, $1E376C08, $2748774C, $34B0BCB5, $391C0CB3, $4ED8AA4A, $5B9CCA4F, $682E6FF3
            KS          i, $748F82EE, $78A5636F, $84C87814, $8CC70208, $90BEFFFA, $A4506CEB, $BEF9A3F7, $C67178F2
.endrepeat
.endmacro
            ROUNDS

; A table: what each byte b gives
.macro TABLE name, what
name:
    .repeat 256, b
            .byte       <(what)
    .endrepeat
.endmacro
            TABLE       R1_0, {(b >> 6) ^ (b << 7)}         ; S1, turned right 6, 11 and 25: the byte in that place ...
            TABLE       R1_1, {(b << 2) ^ (b >> 3)}         ;   the next above it ...
            TABLE       R1_2, {b << 5}
            TABLE       R1_3, {b >> 1}
            TABLE       R0_0, {b >> 2}                      ; S0, 2, 13 and 22
            TABLE       R0_1, {(b << 6) ^ (b >> 5)}
            TABLE       R0_2, {(b << 3) ^ (b >> 6)}
            TABLE       R0_3, {b << 2}
            TABLE       S0_0, {(b >> 7) ^ (b >> 3)}         ; s0, 7 and 18, and moved right 3 ...
            TABLE       S0_1, {(b << 1) ^ (b << 5)}
            TABLE       S0_1R, {b << 1}                     ;   (the word's first byte, come round)
S0_2        = R0_0
            TABLE       S0_3, {b << 6}
S1_1        = R0_0                                          ; s1, 17 and 19, and moved right 10
            TABLE       S1_2, {(b >> 1) ^ (b >> 3) ^ (b << 6)}
            TABLE       S1_2R, {(b >> 1) ^ (b >> 3)}
            TABLE       S1_3, {(b << 7) ^ (b << 5)}

; What a hash begins from (the primes' square roots' fractions)
begin:      .dword      $6A09E667, $BB67AE85, $3C6EF372, $A54FF53A, $510E527F, $9B05688C, $1F83D9AB, $5BE0CD19
