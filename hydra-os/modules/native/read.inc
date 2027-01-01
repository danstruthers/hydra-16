; ****************************************************************************
; read.inc - the files' text made tokens (native.inc), its names made symbols; and the tokens read back.  native.s has it

r_p             = l             ; The text read: the next byte ...
r_end           = l + 2         ;   and its end ...
r_ch            = l + 4         ;   the character it's at ...
r_eof           = l + 5         ;   <> 0: there's none
r_line          = l + 6         ; Its line
r_open          = l + 8         ; The brackets open
r_n             = l + 9         ; A word's letters, how many ...
r_base          = l + 10        ;   and, a number: its base ...
r_neg           = l + 11        ;   <> 0: below 0
r_at            = l + 12        ; A string's line
INBUF           = nodes         ; (The tree's not begun)
INSIZE          = 4096

.bss
r_fd:       .res        1
op_mark:    .res        MAXOPEN                             ; Each bracket open, and its line
op_lo:      .res        MAXOPEN
op_hi:      .res        MAXOPEN
wsym:       .res        S_TEXT                              ; A word (like a symbol, for a message to name) ...
wbuf:       .res        MAXNAME + 1                         ;   its letters
sym_if:     .res        2                                   ; The symbols ?( =( and :( are
sym_set:    .res        2
sym_def:    .res        2
mc1:        .res        1                                   ; A message's characters
mc2:        .res        1

.code
; The next character.  OUT: .A and r_ch it, C = 1 at the end (r_eof).  Keeps .X, .Y
adv:
            lda         r_p
            cmp         r_end
            bne         :+
            lda         r_p + 1
            cmp         r_end + 1
            beq         @more
:
            lda         (r_p)
            sta         r_ch
            inc         r_p
            bne         :+
            inc         r_p + 1
:
            clc
            rts
@more:
            lda         r_eof
            bne         @end
            phx
            phy
            LDR         r0, INBUF
            LDR         r1, INSIZE
            lda         r_fd
            jsr         READ
            bcc         :+
            jmp         cant_read
:
            pha
            LDR         r_p, INBUF
            clc
            pla
            adc         #<INBUF
            sta         r_end
            txa
            adc         #>INBUF
            sta         r_end + 1
            ply
            plx
            lda         r_end
            cmp         r_p
            bne         adv
            lda         r_end + 1
            cmp         r_p + 1
            bne         adv
            inc         r_eof
@end:
            stz         r_ch
            sec
            rts
; A text begun: r_fd's
r_start:
            LDR         r_p, INBUF
            MOVR        r_end, r_p
            stz         r_eof
            rts

; A token more: .A its kind (TK_*), tv its value, at the line r_line.  Keeps .X
tput:
            ora         r_line + 1
            ldy         #1
            sta         (tp),y
            lda         r_line
            sta         (tp)
            iny
            lda         tv
            sta         (tp),y
            iny
            lda         tv + 1
            sta         (tp),y
            clc
            lda         tp
            adc         #4
            sta         tp
            bcc         @rts
            inc         tp + 1
            lda         tp + 1
            cmp         #$A0
            beq         tbank
@rts:
            rts
; Another bank of them
tbank:
            phx
            ldx         ntb
            cpx         #48
            bcs         no_room
            jsr         bank
            sta         tbanks,x
            sta         $00
            inc         ntb
            LDR         tp, $8000
            plx
            rts
; A RAM bank.  OUT: .A.  Keeps .X
bank:
            phx
            lda         #1
            jsr         BANKS_ALLOC
            plx
            bcs         no_room
            rts
no_room:
            jmp         cant_room

; The next token, its kind in tk and .A, its value in tv, its line in tl.  look: the same, and it's still the next.  Keep .X
next:
            jsr         look
            clc
            lda         tp
            adc         #4
            sta         tp
            bcc         @done
            inc         tp + 1
            lda         tp + 1
            cmp         #$A0
            bne         @done
            lda         #$80
            sta         tp + 1
            inc         tb
@done:
            lda         tk
            rts
look:
            ldy         tb
            lda         tbanks,y
            sta         $00
            lda         (tp)
            sta         tl
            ldy         #1
            lda         (tp),y
            and         #$3F
            sta         tl + 1
            lda         (tp),y
            and         #$C0
            sta         tk
            iny
            lda         (tp),y
            sta         tv
            iny
            lda         (tp),y
            sta         tv + 1
            lda         wbank
            sta         $00
            lda         tk
            rts
; On past names and numbers, to the next that's neither
to_mark:
            ldy         tb
            lda         tbanks,y
            sta         $00
            ldy         #1
@look:
            lda         (tp),y
            and         #$C0
            beq         @here
            clc
            lda         tp
            adc         #4
            sta         tp
            bcc         @look
            inc         tp + 1
            lda         tp + 1
            cmp         #$A0
            bne         @look
            lda         #$80
            sta         tp + 1
            inc         tb
            bra         to_mark
@here:
            lda         wbank
            sta         $00
            rts
; Where the next one is, kept at p1, and back there
tell:
            lda         tp
            sta         (p1)
            ldy         #1
            lda         tp + 1
            sta         (p1),y
            iny
            lda         tb
            sta         (p1),y
            rts
seek:
            lda         (p1)
            sta         tp
            ldy         #1
            lda         (p1),y
            sta         tp + 1
            iny
            lda         (p1),y
            sta         tb
            rts

; The text of r_fd made tokens, its number in file
tokens:
            ldx         ntb
            lda         tbanks - 1,x
            sta         $00
            lda         #1
            sta         r_line
            stz         r_line + 1
            stz         r_open
            lda         #TM_FILE
            sta         tv
            lda         file
            sta         tv + 1
            lda         #TK_MARK
            jsr         tput
r_next:                                                     ; i++, and the next
            jsr         adv
r_loop:
            lda         r_ch
            bmi         @word
            bne         :+
            ldy         r_eof
            bne         @end
:
            tay
            ldx         r_class,y
            jmp         (@to,x)
@to:        .word       @word, r_next, @line, @note, @open, @shut, r_string, r_char, @prefix
@word:
            jmp         r_word
@line:
            jsr         newline
            bra         r_next
@note:                                                      ; ; on to the line's end
            jsr         adv
            bcs         @end
            cmp         #LF
            bne         @note
            bra         @line
@open:
            jsr         r_opens
            bra         r_next
@shut:
            ldy         r_open
            bne         :+
            sta         mc1
            lda         #M_NONEOPEN
            jmp         r_no
:
            dey
            sty         r_open
            cmp         op_mark,y
            beq         :+
            sta         mc1
            lda         op_mark,y
            sta         mc2
            lda         #M_WRONGSHUT
            jmp         r_no
:
            lda         #')'
            jsr         r_mark
            bra         r_next
@prefix:
            tax
            jsr         adv                                 ; (Its bracket?)
            tay
            bmi         @noprefix
            lda         r_class,y
            cmp         #RC_OPEN
            bne         @noprefix
            jmp         r_prefix
@noprefix:
            jmp         r_notprefix
@end:
            ldy         r_open
            beq         :+
            dey
            lda         op_lo,y
            sta         r_line
            lda         op_hi,y
            sta         r_line + 1
            lda         op_mark,y                           ; (What closes it is what's kept)
            jsr         opener
            sta         mc1
            lda         #M_UNSHUT
            jmp         r_no
:
            rts

; ( { or [ (.A): a token, and it's open
r_opens:
            ldy         r_open
            cpy         #MAXOPEN
            bcs         r_deep
            pha
            cmp         #'('
            bne         :+
            dec                                             ; (What closes it: ) is one on, } and ] two)
:
            inc
            inc
            sta         op_mark,y
            lda         r_line
            sta         op_lo,y
            lda         r_line + 1
            sta         op_hi,y
            inc         r_open
            pla
; A token that's only a mark: .A
r_mark:
            sta         tv
            lda         #TK_MARK
            jmp         tput
r_deep:
            lda         #M_NEST
            jmp         r_no
; What's closed by .A
opener:
            cmp         #')'
            bne         :+
            lda         #'('
            rts
:
            dec
            dec
            rts

newline:
            inc         r_line
            bne         :+
            inc         r_line + 1
            lda         r_line + 1
            cmp         #>(MAXLINE + 1)
            bcs         @long
:
            rts
@long:
            lda         #<MAXLINE
            sta         r_line
            lda         #>MAXLINE
            sta         r_line + 1
            lda         #M_LINES
r_no:                                                       ; A mistake in the text, at its line
            tax
            MOVR        mline, r_line
            txa
            jmp         no_0

; "...": only that it's one, where it ends
r_string:
            MOVR        r_at, r_line
@next:
            jsr         adv
            bcs         @open
            cmp         #'"'
            beq         @end
            cmp         #'\'
            bne         :+
            jsr         adv
:
            cmp         #LF
            bne         @next
            jsr         newline
            bra         @next
@end:
            lda         #'"'
            jsr         r_mark
            jmp         r_next
@open:
            MOVR        r_line, r_at
            lda         #M_STRING
            bra         r_no
; \a, \space: only that it's one
r_char:
            jsr         adv
            jsr         adv
:
            jsr         r_ends
            bcs         :+
            jsr         adv
            bra         :-
:
            lda         #'\'
            jsr         r_mark
            jmp         r_loop

; ?( =( :( are (if, (set and (def.  .X: the first, r_ch the bracket
r_prefix:
            phx
            lda         r_ch
            jsr         r_opens
            plx
            ldy         #sym_if - sym_if
            cpx         #'?'
            beq         :+
            ldy         #sym_set - sym_if
            cpx         #'='
            beq         :+
            ldy         #sym_def - sym_if
:
            lda         sym_if,y
            sta         tv
            lda         sym_if + 1,y
            sta         tv + 1
            lda         #TK_NAME
            jsr         tput
            jmp         r_next

; Is r_ch what ends a word?  OUT: C = 1 if so.  Keeps .X
r_ends:
            lda         r_ch
            bmi         @no
            beq         @zero
            tay
            lda         r_class,y
            cmp         #RC_PREFIX
            beq         @no
            cmp         #RC_CHAR
            beq         @no
            cmp         #1                                  ; (Any other)
            rts
@zero:
            lda         r_eof
            cmp         #1
            rts
@no:
            clc
            rts

; A word: a number, or a name.  r_notprefix: its first character's .X, and r_ch the next
r_word:
            ldx         #0
            bra         w_more
r_notprefix:
            stx         wbuf
            ldx         #1
w_more:
            jsr         r_ends
            bcs         w_end
            lda         r_ch
            cmp         #'A'
            bcc         :+
            cmp         #'Z' + 1
            bcs         :+
            ora         #$20
:
            cpx         #MAXNAME
            bcs         @long
            sta         wbuf,x
            inx
@on:
            jsr         adv
            bra         w_more
@long:
            ldx         #MAXNAME + 1
            bra         @on
w_end:
            stx         r_n
            stx         wsym + S_LEN
            cpx         #1                                  ; #( @{ .( ~( : hylang's, and not here
            bne         @whole
            lda         r_ch
            tay
            bmi         @whole
            lda         r_class,y
            cmp         #RC_OPEN
            bne         @whole
            lda         wbuf
            cmp         #'#'
            beq         :+
            cmp         #'@'
            beq         :+
            cmp         #'.'
            beq         :+
            cmp         #'~'
            bne         @whole
:
            sta         mc1
            lda         r_ch
            sta         mc2
            lda         #M_PREFIX
            jmp         r_no
@whole:
            cpx         #MAXNAME + 1
            bcc         :+
            lda         #M_NAME
            jmp         r_no
:
            jsr         number
            bcs         @name
            jsr         tput
            jmp         r_loop
@name:
            LDR         p2, wbuf
            lda         r_n
            jsr         intern
            STAX        tv
            lda         #TK_NAME
            jsr         tput
            jmp         r_loop

; The word as a number.  OUT: C = 1 if it's a name; else tv its value, .A TK_NUM or TK_NEG.  One that's no good: said
number:
            stz         r_neg
            lda         #10
            sta         r_base
            ldx         #0
            lda         wbuf
            cmp         #'#'
            beq         n_base
            cmp         #'-'
            beq         :+
            cmp         #'+'
            bne         :++
:
            inx
            cmp         #'-'
            bne         :+
            dec         r_neg
:
            cpx         r_n
            beq         n_name
            lda         wbuf,x
            jsr         n_digit
            bcs         n_name
            lda         r_n                                 ; (1+ and 1- are names)
            cmp         #2
            jne         n_go
            cpx         #0
            jne         n_go
            lda         wbuf
            cmp         #'1'
            bne         n_go
            lda         wbuf + 1
            cmp         #'+'
            beq         n_name
            cmp         #'-'
            bne         n_go
n_name:
            sec
            rts
; #x #b #o #d, or #16r: another base, and a - after it
n_base:
            inx
            cpx         r_n
            beq         n_name
            lda         wbuf + 1
            ldy         #16
            cmp         #'x'
            beq         @base
            ldy         #2
            cmp         #'b'
            beq         @base
            ldy         #8
            cmp         #'o'
            beq         @base
            ldy         #10
            cmp         #'d'
            beq         @base
            stz         t0
:
            lda         wbuf,x
            jsr         n_digit
            bcs         @r
            sta         t1
            lda         t0
            cmp         #10                                 ; (Past 99: no base)
            bcs         @big
            asl
            asl
            adc         t0
            asl
            adc         t1
            .byte       $2C                                 ; (bit: the lda skipped)
@big:
            lda         #99
            sta         t0
            inx
            cpx         r_n
            bne         :-
            bra         n_name
@r:
            cpx         #1
            beq         n_name
            cmp         #'r'
            bne         n_name
            ldy         t0
@base:
            inx
            sty         r_base
            cpx         r_n
            beq         n_bad
            cpy         #2
            bcc         n_bad
            cpy         #37
            bcs         n_bad
            lda         wbuf,x
            cmp         #'-'
            bne         n_go
            dec         r_neg
            inx
            cpx         r_n
            beq         n_bad
n_go:
            stz         tv
            stz         tv + 1
@digit:
            lda         wbuf,x
            cmp         #'_'
            beq         @on
            jsr         n_digit
            bcc         :+
            sbc         #'a' - 10                           ; (C = 1)
            bcc         n_bad
            cmp         #10
            bcc         n_bad
:
            cmp         r_base
            bcs         n_bad
            sta         t0                                  ; tv = tv * r_base + it
            stz         t1
            ldy         r_base
@times:
            clc
            lda         t0
            adc         tv
            sta         t0
            lda         t1
            adc         tv + 1
            sta         t1
            bcs         n_bad
            dey
            bne         @times
            sta         tv + 1
            lda         t0
            sta         tv
@on:
            inx
            cpx         r_n
            bne         @digit
            lda         #TK_NUM
            bit         r_neg
            bpl         @ok
            ldy         tv
            bne         :+
            ldy         tv + 1
            beq         @ok
:
            sec
            lda         #0
            sbc         tv
            sta         tv
            lda         #0
            sbc         tv + 1
            sta         tv + 1
            bpl         n_bad                               ; (Below -32768)
            lda         #TK_NEG
@ok:
            clc
            rts
n_bad:
            LDR         mn, wsym
            lda         #M_NUMBER
            jmp         r_no
; .A: a digit?  OUT: C = 0 and .A 0 to 9; else C = 1 and .A as it was
n_digit:
            cmp         #'0'
            bcc         @no
            cmp         #'9' + 1
            bcs         @rts
            and         #$0F
            clc
@rts:
            rts
@no:
            sec
            rts

; A name's symbol: p2 its letters, .A how many.  Made, if it's new.  OUT: .A, .X and p1 it.  Modifies: t0-t2
intern:
            sta         t0
            tay
            lda         #0
:
            dey
            bmi         :+
            asl
            adc         #0
            eor         (p2),y
            bra         :-
:
            asl                                             ; (128 of them)
            tax
            lda         hashes,x
            sta         p1
            lda         hashes + 1,x
            sta         p1 + 1
@next:
            lda         p1 + 1
            beq         @new
            ldy         #S_LEN
            lda         (p1),y
            cmp         t0
            bne         @not
            sta         t1
            ldy         #0
:
            lda         (p2),y
            phy
            sta         t2
            tya
            clc
            adc         #S_TEXT
            tay
            lda         (p1),y
            ply
            cmp         t2
            bne         @not
            iny
            cpy         t1
            bne         :-
            LDAX        p1
            rts
@not:
            ldy         #1
            lda         (p1),y
            tay
            lda         (p1)
            sta         p1
            sty         p1 + 1
            bra         @next
@new:
            clc                                             ; Room for it?
            lda         namend
            sta         p1
            adc         t0
            tay
            lda         namend + 1
            sta         p1 + 1
            adc         #0
            pha
            tya
            clc
            adc         #S_TEXT
            tay
            pla
            adc         #0
            cpy         #<(nametab + NAMEROOM + 1)
            pha
            sbc         #>(nametab + NAMEROOM + 1)
            pla
            bcs         @full
            sty         namend
            sta         namend + 1
            lda         hashes,x
            sta         (p1)
            ldy         #1
            lda         hashes + 1,x
            sta         (p1),y
            lda         p1
            sta         hashes,x
            lda         p1 + 1
            sta         hashes + 1,x
            lda         #0
:
            iny
            sta         (p1),y
            cpy         #S_VAR - 1
            bne         :-
            iny
            lda         #$FF
            sta         (p1),y
            iny
            lda         t0
            sta         (p1),y
            clc                                             ; Its letters, by p2 with .Y as p1 has it
            lda         p2
            sbc         #S_TEXT - 1
            sta         p2
            bcs         :+
            dec         p2 + 1
:
            clc
            lda         t0
            adc         #S_TEXT
            sta         t1
            iny
:
            lda         (p2),y
            sta         (p1),y
            iny
            cpy         t1
            bne         :-
            LDAX        p1
            rts
@full:
            lda         #M_NAMES
            jmp         r_no

; The language's words made symbols, each with its number (tree.inc's words), and ?( =( :('s
words_in:
            ldx         #0
:
            stz         hashes,x
            inx
            bne         :-
            LDR         namend, nametab
            LDR         np, words
            stz         r_base                              ; (Its number)
@word:
            lda         (np)
            beq         @done
            inc         r_base
            pha
            inc         np
            bne         :+
            inc         np + 1
:
            MOVR        p2, np
            clc
            pla
            pha
            adc         np
            sta         np
            bcc         :+
            inc         np + 1
:
            pla
            jsr         intern
            ldy         #S_WORD
            lda         r_base
            sta         (p1),y
            ldy         #sym_if - sym_if
            cmp         #W_IF
            beq         @keep
            ldy         #sym_set - sym_if
            cmp         #W_SET
            beq         @keep
            ldy         #sym_def - sym_if
            cmp         #W_DEF
            bne         @word
@keep:
            lda         p1
            sta         sym_if,y
            lda         p1 + 1
            sta         sym_if + 1,y
            bra         @word
@done:
            rts

; What each character is to the reader
.rodata
RC_OPEN         = 8
RC_CHAR         = 14
RC_PREFIX       = 16
r_class:
.repeat 128, i
  .if i = LF
            .byte       4
  .elseif i = ' ' .or (i >= 9 .and i <= 13)
            .byte       2
  .elseif i = ';'
            .byte       6
  .elseif i = '(' .or i = '{' .or i = '['
            .byte       RC_OPEN
  .elseif i = ')' .or i = '}' .or i = ']'
            .byte       10
  .elseif i = '"'
            .byte       12
  .elseif i = '\'
            .byte       RC_CHAR
  .elseif i = '?' .or i = '=' .or i = ':'
            .byte       RC_PREFIX
  .else
            .byte       0
  .endif
.endrepeat
.code
