; ****************************************************************************
; t_sha - the sha library (modules/sha), run as init: the standards' examples (FIPS 180-4's, RFC 4231's, whose keys are
; short and long), then messages of every length from 0 to MOST, each added in two parts, and to KEYED with a key too.  It
; says each hash (h and its 64 digits), and the test (tests.js, sha) compares them with Node's.  Each call is made as a program
; makes it: the library found by its name, a bank of this task's lent it; the bank at $8000 has to be as it was.

.include "hydra.inc"
.include "hw.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "shalib.inc"
.include "testlib.inc"

            HYX2_PROGRAM "t_sha", main

MOST        = 200                                           ; (tests.js's too)
KEYED       = 131
LONG        = 4096                                          ; (The time's: so many characters)
DATA        = $8000                                         ; The messages: in a RAM bank of this task's

.zeropage
sha_mod:    .res        1                                   ; The library's bank (paged ROM)
sha_bank:   .res        1                                   ; The RAM bank lent it
data:       .res        1                                   ; The messages'
entry:      .res        1
len:        .res        1
part:       .res        1
eg:         .res        2                                   ; An example, in egs
flags:      .res        1

.bss
me:         .res        ME_SIZE
hash:       .res        SHA_SIZE
line:       .res        2 * SHA_SIZE + 4
text:       .res        256                                 ; (An example's: the library can't see this module's ROM)

.code
main:
            stz         T_FAILS
            LDR         r0, s_cons                          ; fds 0-2: the console
            lda         #O_RDWR
            jsr         OPEN
            lda         #0
            jsr         DUP
            lda         #0
            jsr         DUP
            stz         entry                               ; sha, in the module directory
@find:
            LDR         r0, me
            lda         entry
            jsr         MODINFO
            bcs         @none
            ldx         #0
:
            lda         me + ME_NAME,x
            cmp         s_lib,x
            bne         @next
            inx
            cmp         #0
            bne         :-
            lda         me + ME_TYPE
            EXPECT_A    HT_LIBRARY, "sha: in the module directory, a library"
            lda         me + ME_BANK
            sta         sha_mod
            bra         @found
@next:
            inc         entry
            bra         @find
@none:
            NOTOK       "sha: in the module directory"
            jmp         @done

@found:
            LDR         r0, s_serctl                        ; (475 lines of 67 characters to say: the port at its quickest)
            lda         #O_WRITE
            jsr         OPEN
            EXPECT_OK   "#c/serctl"
            LDR         r0, s_quick
            LDR         r1, 7
            jsr         WRITE
            EXPECT_OK   "b115200"
            lda         #2
            jsr         BANKS_ALLOC
            EXPECT_OK   "BANKS_ALLOC 2"
            sta         sha_bank
            ina
            sta         data
            sta         RAM_BANK
            LDR         r0, DATA                            ; The messages' bytes: byte i is 73 * i + 41, a page and more
            ldy         #0
            ldx         #>LONG
            lda         #41
:
            sta         (r0),y
            clc
            adc         #73
            iny
            bne         :-
            inc         r0 + 1
            dex
            bne         :-

; The examples: a key (its length 0: none) and a message, each its address and length
            LDR         eg, egs
@eg:
            ldy         #2
            lda         (eg),y
            beq         @plain
            iny
            jsr         arg
            lda         #0
            SHACALL     SHA_KEY
            bra         @msg
@plain:
            SHACALL     SHA_INIT
@msg:
            ldy         #7
            jsr         arg
            lda         #0
            SHACALL     SHA_ADD
            jsr         say
            clc
            lda         eg
            adc         #8
            sta         eg
            bcc         :+
            inc         eg + 1
:
            ldy         #5                                  ; (The end: a message at 0)
            lda         (eg),y
            bne         @eg

; Every length: plain; with a key of as many bytes; and that again, the bytes characters
            stz         len
@len:
            SHACALL     SHA_INIT
            stz         flags
            jsr         message
            lda         len
            cmp         #KEYED + 1
            bcs         :+
            jsr         key
            jsr         message
            lda         #SF_TEXT
            sta         flags
            jsr         key
            jsr         message
:
            inc         len
            lda         len
            cmp         #MOST + 1
            bne         @len

            lda         RAM_BANK
            cmp         data
            beq         :+
            NOTOK       "the bank at $8000 as it was"
            bra         @time
:
            OK          "the bank at $8000 as it was"
@time:
            lda         #100                                ; (The lines still queued sent first, and the console closed:
            ldx         #0                                  ; the marks then go straight to the port, on time)
            jsr         SLEEP
            lda         #0
            jsr         CLOSE
            lda         #1
            jsr         CLOSE
            lda         #2
            jsr         CLOSE
            MARK        "<sha"
            SHACALL     SHA_INIT
            LDR         r0, DATA
            LDR         r1, LONG
            lda         #0
            SHACALL     SHA_ADD
            LDR         r0, hash
            SHACALL     SHA_END
            MARK        "sha>"
            SAY         ""
@done:
            DONE        "t_sha"

; r0, r1 = the example's bytes, copied to text, and their length, whose high byte is at .Y (0)
arg:
            lda         (eg),y
            sta         r1 + 1
            dey
            lda         (eg),y
            sta         r1
            dey
            lda         (eg),y
            sta         r0 + 1
            dey
            lda         (eg),y
            sta         r0
            ldy         #0
:
            lda         (r0),y
            sta         text,y
            iny
            cpy         r1
            bne         :-
            LDR         r0, text
            rts

; A keyed hash begun: its key the last len bytes of the messages' first page
key:
            sec
            lda         #0
            sbc         len
            sta         r0
            lda         #>DATA
            adc         #0                                  ; (len 0: the next page, and none of it)
            sta         r0 + 1
            lda         len
            sta         r1
            stz         r1 + 1
            lda         flags
            SHACALL     SHA_KEY
            rts

; The message's len bytes added, a third of them and the rest, and the hash said
message:
            ldx         #0
            lda         len
:
            cmp         #3
            bcc         :+
            sbc         #3
            inx
            bra         :-
:
            stx         part
            LDR         r0, DATA
            stx         r1
            stz         r1 + 1
            lda         flags
            SHACALL     SHA_ADD
            lda         part
            sta         r0
            lda         #>DATA
            sta         r0 + 1
            sec
            lda         len
            sbc         part
            sta         r1
            stz         r1 + 1
            lda         flags
            SHACALL     SHA_ADD

; The hash ended, and said
say:
            LDR         r0, hash
            SHACALL     SHA_END
            lda         #'h'
            sta         line
            lda         #' '
            sta         line + 1
            ldx         #0
            ldy         #2
:
            lda         hash,x
            lsr
            lsr
            lsr
            lsr
            jsr         digit
            lda         hash,x
            and         #$0F
            jsr         digit
            inx
            cpx         #SHA_SIZE
            bne         :-
            lda         #10
            sta         line,y
            lda         #0
            sta         line + 1,y
            LDR         r0, line
            jmp         PUTS

digit:
            phx
            tax
            lda         digits,x
            plx
            sta         line,y
            iny
            rts

.rodata
s_lib:      .byte       "sha", 0
s_cons:     .byte       "#c/cons", 0
s_serctl:   .byte       "#c/serctl", 0
s_quick:    .byte       "b115200"
digits:     .byte       "0123456789ABCDEF"

; (tests.js's SHA_EGS has the same, in the same order)
.macro EG key, klen, msg, mlen
            .word       key, klen, msg, mlen
.endmacro
egs:
            EG          0, 0, m_abc, 3
            EG          0, 0, m_abc, 0
            EG          0, 0, m_448, 56
            EG          0, 0, m_896, 112
            EG          k_1, 20, m_1, 8
            EG          k_2, 4, m_2, 28
            EG          k_aa, 20, m_dd, 50
            EG          k_4, 25, m_cd, 50
            EG          k_aa, 131, m_6, 54
            EG          k_aa, 131, m_7, 152
            EG          0, 0, 0, 0

m_abc:      .byte       "abc"
m_448:      .byte       "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq"
m_896:      .byte       "abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmnhijklmnoijklmnopjklmnopqklmnopqrlmnopqrsmnopqrstnopqrstu"
k_1:        .res        20, $0B
m_1:        .byte       "Hi There"
k_2:        .byte       "Jefe"
m_2:        .byte       "what do ya want for nothing?"
k_aa:       .res        131, $AA
m_dd:       .res        50, $DD
k_4:
.repeat 25, i
            .byte       i + 1
.endrepeat
m_cd:       .res        50, $CD
m_6:        .byte       "Test Using Larger Than Block-Size Key - Hash Key First"
m_7:        .byte       "This is a test using a larger than block-size key and a larger than block-size data. "
            .byte       "The key needs to be hashed before being used by the HMAC algorithm."
