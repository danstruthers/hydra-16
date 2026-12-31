; ****************************************************************************
; test expression - is it so?  The status says: none if it is, "false" if it isn't, so it's rc's if's and while's
; condition: if(test -f notes) cat notes.  An expression:
;   -e name         it's there                          -d name     it's a directory
;   -f name         it's there, and isn't one           -s name     it has something in it (its length isn't 0)
;   -w name         it's there, and can be written
;   -z word         the word is empty                   -n word, word   it isn't
;   a = b, a != b   two words, the same or not
;   a -eq b         two whole numbers (32 bits, with a sign), equal; -ne -lt -le -gt -ge: not equal, less, less or
;                   equal, greater, greater or equal
;   a -nt b, a -ot b    file a changed later (newer) or earlier (older) than b; one that isn't there is the oldest
;   ! e, e1 -a e2, e1 -o e2, ( e )      not; and, or (and first); one in another (rc: '(' and ')')
; None at all isn't so; nor is a question with nothing after it (rc's $x, empty), but -z.  What isn't an expression: the
; usage, "usage"; a number that isn't one is said, "bad number".
;   A word with one of the two-sided operators after it, and another word after that, is compared, whatever it is; so
; test $x = -f is a question about two words.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"

            HYX2_PROGRAM "test", main

DEPTH_MAX       = 12            ; ( )s and !s, one in another, at most

; The one-sided operators, by their places in one_sided (-e 0) ...
Q_D             = 1
Q_F             = 2
Q_S             = 3
Q_W             = 4
Q_Z             = 5
Q_N             = 6

; ... and the two-sided, in operators (= 0, != 1): the numbers' from O_EQ, the files' from O_NT
O_EQ            = 2
O_NT            = 8

; How two compare
L_LESS          = $01
L_SAME          = $02
L_MORE          = $04

.zeropage
a1:         .res        2                                   ; A two-sided operator's words
a2:         .res        2

.bss
depth:      .res        1
op:         .res        1                                   ; An operator: its number
va:         .res        4                                   ; Its numbers, or its files' times
vb:         .res        4
st:         .res        SR_SIZE

.code
main:
            TL_OPEN
            MOVR        tl_arg, r0                          ; (Its words are the expression's: no options)
            stz         tl_flags
            stz         tl_code
            stz         tl_olen
            stz         depth
            lda         (tl_arg)
            beq         @false                              ; (None)
            jsr         either
            php
            lda         (tl_arg)
            bne         bad                                 ; (Something past it)
            plp
            bcc         @false
            jmp         tl_end

@false:
            LDR         r0, s_false
            lda         #1
            jmp         EXITS

bad:
            jmp         tl_badusage

; e [-o e]...  OUT (each of these): C = 1 if it's so; tl_arg past it
either:
            jsr         both
@more:
            php
            lda         #'o'
            jsr         joined
            bne         @done
            jsr         tl_next
            jsr         both
            pla                                             ; (The first's flags: its C or the second's)
            bcs         :+
            lsr         a
:
            bra         @more

@done:
            plp
            rts

; e [-a e]...
both:
            jsr         one
@more:
            php
            lda         #'a'
            jsr         joined
            bne         @done
            jsr         tl_next
            jsr         one
            pla
            bcc         :+
            lsr         a
:
            bra         @more

@done:
            plp
            rts

; Z = 1 if the word is - and the letter .A
joined:
            tax
            lda         (tl_arg)
            cmp         #'-'
            bne         @done
            txa
            ldy         #1
            cmp         (tl_arg),Y
            bne         @done
            iny
            lda         (tl_arg),Y
@done:
            rts

; One: a ( ), a !, a file's or a word's question, two words compared, or a word
one:
            lda         (tl_arg)
            bne         :+
            jmp         bad

:
            jsr         compared                            ; Two words with an operator between: that, first
            bcc         :+
            jmp         compare

:
            ldy         #1
            lda         (tl_arg),Y                          ; (Of one character?)
            bne         @long
            lda         (tl_arg)
            cmp         #'!'
            beq         @not
            cmp         #'('
            beq         @paren
@word:
            lda         (tl_arg)                            ; A word: it isn't empty
            jsr         tl_next
            sec
            rts

@long:
            lda         (tl_arg)                            ; -x word?
            cmp         #'-'
            bne         @word
            iny
            lda         (tl_arg),Y
            bne         @word
            dey
            lda         (tl_arg),Y
            ldx         #one_sided_end - one_sided - 1
:
            cmp         one_sided,X
            beq         @file
            dex
            bpl         :-
            bra         @word

@file:
            stx         op
            jsr         tl_next
            beq         @alone                              ; (Nothing after it)
            MOVR        a1, tl_arg
            jsr         tl_next
            jmp         asked

@alone:
            lda         op                                  ; What rc makes of -e $x with nothing in x: only -z is
            cmp         #Q_Z                                ;   so of nothing
            beq         :+
            clc
:
            rts                                             ; (C = 1 from cmp: the same)

@not:
            jsr         deeper
            jsr         tl_next
            jsr         one
            dec         depth
            lda         #0                                  ; (C the other way)
            rol         a
            eor         #1
            lsr         a
            rts

@paren:
            jsr         deeper
            jsr         tl_next
            jsr         either
            php
            lda         (tl_arg)                            ; Its )
            cmp         #')'
            bne         @bad
            ldy         #1
            lda         (tl_arg),Y
            bne         @bad
            jsr         tl_next
            dec         depth
            plp
            rts

@bad:
            jmp         bad

; One deeper: past DEPTH_MAX, no expression
deeper:
            inc         depth
            lda         depth
            cmp         #DEPTH_MAX + 1
            bcs         :+
            rts

:
            jmp         bad

; A question about a file or a word (op) at a1
asked:
            lda         op
            cmp         #Q_Z
            bne         :+
            lda         (a1)                                ; -z: it's empty
            cmp         #1
            bra         flip

:
            cmp         #Q_N
            bne         :+
            lda         (a1)                                ; -n: it isn't
            cmp         #1
            rts

:
            MOVR        r0, a1
            jsr         stat
            bcs         @no                                 ; (Not there: none of the rest)
            ldx         op
            beq         @yes                                ; (-e)
            cpx         #Q_S
            beq         @some
            cpx         #Q_W
            beq         @write
            lda         st + SR_QTYPE                       ; -d, -f
            and         #QT_DIR
            cpx         #Q_D
            beq         :+
            eor         #QT_DIR
:
            asl         a
            rts

@some:
            lda         st + SR_LENGTH
            ora         st + SR_LENGTH + 1
            ora         st + SR_LENGTH + 2
            ora         st + SR_LENGTH + 3
            cmp         #1
            rts

@write:
            lda         st + SR_MODE                        ; (Its w's: the three are alike)
            and         #%00000010
            cmp         #1
            rts

@yes:
            sec
            rts

@no:
            clc
            rts

; C the other way
flip:
            lda         #0
            rol         a
            eor         #1
            lsr         a
            rts

; The stat record of the file at r0, in st.  OUT: C = 1: not there
stat:
            LDR         r1, st
            jmp         STAT

; Is the word after this one a two-sided operator, with a word after it?  OUT: C = 1 yes: a1 and a2 the words, op the
; operator, tl_arg at the second; C = 0 no: tl_arg as it was
compared:
            MOVR        a1, tl_arg
            jsr         tl_next
            beq         @no
            jsr         two_sided
            bcs         @no
            sta         op
            MOVR        a2, tl_arg
            jsr         tl_next
            beq         @no
            MOVR        a2, tl_arg
            sec
            rts

@no:
            MOVR        tl_arg, a1
            clc
            rts

; The operator tl_arg is: .A its number, C = 0; none: C = 1
two_sided:
            ldx         #0                                  ; (.X: in the list of them)
            stz         tl_t
@op:
            ldy         #0
:
            lda         operators,X
            cmp         (tl_arg),Y
            bne         @next
            inx
            iny
            cmp         #0
            bne         :-
            lda         tl_t
            clc
            rts

@next:
            lda         operators,X                         ; (Past its 0)
            beq         :+
            inx
            bra         @next
:
            inx
            inc         tl_t
            lda         operators,X
            bne         @op
            sec
            rts

; The words a1 and a2 compared, by op; tl_arg on past them
compare:
            jsr         tl_next
            lda         op
            cmp         #O_EQ
            bcs         @numbers
            ldy         #$FF                                ; = and !=
:
            iny
            lda         (a1),Y
            cmp         (a2),Y
            bne         @differ
            cmp         #0
            bne         :-
            lda         op                                  ; (The same: so for =, 0)
            cmp         #1
            jmp         flip

@differ:
            lda         op
            cmp         #1
            rts

@numbers:
            cmp         #O_NT
            bcs         @times
            MOVR        r0, a1
            jsr         number
            ldx         #3
:
            lda         tl_num,X
            sta         va,X
            dex
            bpl         :-
            MOVR        r0, a2
            jsr         number
            ldx         #3
:
            lda         tl_num,X
            sta         vb,X
            dex
            bpl         :-
            lda         va + 3                              ; (So that a number below 0 is less than one that isn't)
            eor         #$80
            sta         va + 3
            lda         vb + 3
            eor         #$80
            sta         vb + 3
            jsr         order
            ldx         op                                  ; Which of less, equal, greater it asks for
            and         wants - O_EQ,X
            cmp         #1
            rts

@times:
            MOVR        r0, a1                              ; Files: their times (none: before any)
            jsr         when
            ldx         #3
:
            lda         vb,X
            sta         va,X
            dex
            bpl         :-
            MOVR        r0, a2
            jsr         when
            jsr         order
            ldx         op
            and         wants - O_EQ,X
            cmp         #1
            rts

; .A = L_LESS, L_SAME or L_MORE: va to vb (4 bytes, without a sign)
order:
            ldx         #3
:
            lda         va,X
            cmp         vb,X
            bne         :+
            dex
            bpl         :-
            lda         #L_SAME
            rts

:
            lda         #L_LESS
            bcc         :+
            lda         #L_MORE
:
            rts

; vb = the time the file at r0 changed, and 1 (0: it isn't there)
when:
            jsr         stat
            ldx         #3
            bcs         @none
            ldx         #0
            ldy         #4
            sec
:
            lda         st + SR_MTIME,X
            adc         #0
            sta         vb,X
            inx
            dey
            bne         :-
            rts

@none:
            stz         vb,X
            dex
            bpl         @none
            rts

; tl_num = the number at r0, with a sign or without.  It isn't one: said, and the end
number:
            MOVR        a1, r0
            stz         st                                  ; (st: its sign)
            lda         (r0)
            cmp         #'-'
            bne         :+
            sta         st
            inc         r0
            bne         :+
            inc         r0 + 1
:
            jsr         tl_atoi
            bcs         @bad
            lda         st
            beq         :++
            ldx         #0
            ldy         #4
            sec
:
            lda         #0
            sbc         tl_num,X
            sta         tl_num,X
            inx
            dey
            bne         :-
:
            rts

@bad:
            MOVR        r0, a1
            jsr         tl_prefix                           ; "test: WORD: not a number"
            LDR         r0, s_notnum
            jsr         tl_puts2
            LDR         r0, s_badnum
            lda         #1
            jmp         EXITS

.rodata
one_sided:  .byte       "edfswzn"                           ; (Q_*, in turn)
one_sided_end:
operators:  .byte       "=", 0, "!=", 0, "-eq", 0, "-ne", 0, "-lt", 0, "-le", 0, "-gt", 0, "-ge", 0, "-nt", 0, "-ot", 0, 0
wants:      .byte       L_SAME, L_LESS | L_MORE, L_LESS, L_LESS | L_SAME, L_MORE, L_MORE | L_SAME, L_MORE, L_LESS
s_false:    .byte       "false", 0
s_notnum:   .byte       ": not a number", LF, 0
s_badnum:   .byte       "bad number", 0
tl_name:    .byte       "test", 0
tl_flagset: .byte       0
tl_usage:   .byte       "test expression", 0

.include "toollib.s"
