; ****************************************************************************
; man [name ...] - each command's entry of the Technical Reference (its chapter 2): how it's used, what it does, how it
; ends.  No name: all of them, a line each.  man -k word: those whose name or line has the word in it, large and small
; letters the same.  At a console the text's folded to the window's width and shown a screen at a time, as more does
; it (a key for the next, q to stop); else (a pipe, a file) it's folded to 79 characters.
;   The text is /lib/man/commands, which the build makes of the book (tools/mantext.js, where its form is): the pairs its
; texts are packed with (256 bytes), an index, "NAME OFFSET SUMMARY" a line, an empty line, then each entry's text, a 0
; after it.  Its lines are whole paragraphs.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"

            HYX2_PROGRAM "man", main

F_K             = $01           ; -k
FOLD            = 79            ; The width, when it isn't a console's
NAMES           = 13            ; The index's lines: the names' width
PAIRS           = 256           ; The pairs: two bytes for each byte from $80 on
STACK           = 32            ; Pairs in pairs, at most (mantext.js's DEPTH)

.zeropage
want:       .res        2                                   ; The name wanted (find), or -k's word
text:       .res        2                                   ; A line's summary

.bss
width:      .res        1                                   ; Characters a line ...
page:       .res        1                                   ;   and lines a screen (0: all at once)
cons:       .res        1                                   ; The console's fd
lines:      .res        1                                   ; The lines on this screen
col:        .res        1                                   ; Folding: the characters on this line ...
hang:       .res        1                                   ;   where one that's folded goes on ...
spaces:     .res        1                                   ;   spaces not yet written ...
wlen:       .res        1                                   ;   the word after them: its length ...
first:      .res        1                                   ;   and <> 0: nothing on the line yet
some:       .res        1                                   ; <> 0: -k found one, or one has been shown
waiting:    .res        1                                   ; Unpacking: the bytes still to come of a pair ...
stack:      .res        STACK                               ;   and them
pairs:      .res        PAIRS
word:       .res        256
line:       .res        256                                 ; A line of the index (or the key typed at --more--)
st:         .res        SR_SIZE

.code
main:
            jsr         tl_start
            and         #F_K                                ; -k: one word
            beq         @open
            jsr         tl_count
            cmp         #1
            beq         @open
            jmp         tl_badusage

@open:
            LDR         r0, s_file
            MOVR        tl_iname, r0
            jsr         tl_inopen
            bcc         :+
            pha
            LDR         r0, s_file
            pla
            jsr         tl_err
            jmp         tl_end

:
            ldx         #0                                  ; The pairs
:
            jsr         tl_getc
            sta         pairs,X
            inx
            bne         :-
            jsr         screen
            stz         some
            stz         lines
            jsr         fresh
            MOVR        want, tl_arg
            lda         tl_flags
            and         #F_K
            bne         index
            lda         (tl_arg)
            beq         index
@name:
            MOVR        want, tl_arg
            jsr         find
            bcs         @none
            lda         some                                ; (An empty line between two)
            beq         :+
            lda         #LF
            jsr         fold
:
            inc         some
            jsr         entry
            bra         @next

@none:
            MOVR        r0, tl_arg                          ; "man: NAME: no entry"
            jsr         tl_prefix
            LDR         r0, s_none
            jsr         tl_puts2
            lda         #1
            sta         tl_code
@next:
            jsr         tl_next
            bne         @name
            jmp         tl_end

; The index's lines, all of them, or -k's
index:
            jsr         getline
            bcs         @end
            lda         tl_flags
            and         #F_K
            beq         @show
            LDR         r0, line                            ; (In its name, or its summary?)
            jsr         has
            bcs         @show
            MOVR        r0, text
            jsr         has
            bcc         index
@show:
            inc         some
            LDR         r0, line                            ; The name, spaces, and its summary: folded under itself
            jsr         folds
@pad:
            lda         #' '
            jsr         fold
            clc
            lda         col
            adc         spaces
            cmp         #NAMES
            bcc         @pad
            lda         #TAB
            jsr         fold
            MOVR        r0, text
            jsr         folds
            lda         #LF
            jsr         fold
            bra         index

@end:
            lda         some
            bne         :+
            LDR         r0, s_nomatch
            lda         #1
            jmp         EXITS

:
            jmp         tl_end

; The next line of the index: its name at line (0-ended), tl_num its text's offset, text its summary (0-ended).  OUT:
; C = 1: no more
getline:
            ldx         #0
@byte:
            jsr         tl_getc
            bcs         @done
            cmp         #LF
            beq         @end
            sta         line,X
            inx
            bne         @byte
            dex                                             ; (Longer than any is: cut)
            bra         @byte

@end:
            stz         line,X
            cpx         #1                                  ; (Empty: the index's end)
            bcc         @none
            ldy         #0
            jsr         @part
            jsr         @place                              ; (r0 = the offset's digits)
            MOVR        text, r0
            jsr         @part
            jsr         @place
            lda         r0                                  ; (text = the summary, r0 the digits again)
            ldx         r0 + 1
            pha
            MOVR        r0, text
            pla
            sta         text
            stx         text + 1
            jsr         tl_atoi
            clc
@done:
            rts

@none:
            sec
            rts

; The next space from line's .Y on made a 0, and .Y past it
@part:
            lda         line,Y
            beq         :+
            iny
            cmp         #' '
            bne         @part
            lda         #0
            sta         line - 1,Y
:
            rts

; r0 = line + .Y
@place:
            tya
            clc
            adc         #<line
            sta         r0
            lda         #>line
            adc         #0
            sta         r0 + 1
            rts

; The entry named want in the index.  OUT: C = 0: the input at its text; or C = 1: there's none
find:
            stz         tl_num                              ; From the index's start
            lda         #>PAIRS
            sta         tl_num + 1
            stz         tl_num + 2
            stz         tl_num + 3
            jsr         seek
@line:
            jsr         getline
            bcs         @none
            ldy         #$FF
:
            iny
            lda         line,Y
            cmp         (want),Y
            bne         @line
            cmp         #0
            bne         :-
            bra         seek

@none:
            rts

; The input at tl_num
seek:
            MOVR        r0, tl_num
            MOVR        r1, tl_num + 2
            ldx         #0
            lda         tl_ifd
            jsr         SEEK
            stz         tl_ipos
            stz         tl_ilen
            clc
            rts

; The entry the input's at, shown
entry:
            stz         waiting
@next:
            ldx         waiting                             ; The rest of a pair, or the next byte
            beq         :+
            dec         waiting
            lda         stack - 1,X
            bra         @byte
:
            jsr         tl_getc
            bcs         @done
            cmp         #0
            beq         @done
@byte:
            cmp         #$80                                ; A pair?  Its first now, its second later
            bcc         @show
            tay
            asl         a
            tax
            lda         pairs,X
            beq         @itself
            pha
            lda         pairs + 1,X
            ldx         waiting
            sta         stack,X
            inc         waiting
            pla
            bra         @byte

@itself:
            tya
@show:
            jsr         fold
            bra         @next

@done:
            rts

; C = 1 if the string at r0 has the word want in it, large and small letters the same
has:
            ldy         #0
@at:
            lda         (want),Y
            beq         @yes
            jsr         small
            sta         tl_t
            lda         (r0),Y
            beq         @no                                 ; (Its end first)
            jsr         small
            iny
            cmp         tl_t
            beq         @at
            inc         r0                                  ; (From the next character)
            bne         has
            inc         r0 + 1
            bra         has

@yes:
            sec
            rts

@no:
            clc
            rts

; .A a small letter, if it was a large one
small:
            cmp         #'A'
            bcc         :+
            cmp         #'Z' + 1
            bcs         :+
            ora         #$20
:
            rts

; ****************************************************************************
; The text, folded

; Nothing on the line yet
fresh:
            stz         col
            stz         hang
            stz         spaces
            stz         wlen
            lda         #1
            sta         first
            rts

; The string at r0
folds:
            ldy         #0
:
            lda         (r0),Y
            beq         :+
            jsr         fold
            iny
            bne         :-
:
            rts

; .A: a character of a word, a space, a tab (where the rest of the line goes on) or the line's end.  Keeps .X, .Y, r0
fold:
            phx
            phy
            cmp         #LF
            beq         @line
            cmp         #TAB
            beq         @tab
            cmp         #' '
            beq         @space
            ldx         wlen
            sta         word,X
            inx
            stx         wlen
            bne         @done
            dec         wlen                                ; (A word of 256: in two)
            jsr         putword
            bra         @done

@space:
            jsr         putword
            inc         spaces
            bra         @done

@tab:
            jsr         putword
            jsr         gap
            lda         col
            sta         hang
            stz         first
            bra         @done

@line:
            jsr         putword
            jsr         newline
            jsr         fresh
@done:
            ply
            plx
            rts

; The word, on this line if there's room for it, else on the next
putword:
            lda         wlen
            beq         @done
            lda         first                               ; (The first on its line: those after it under it)
            beq         :+
            lda         spaces
            sta         hang
            stz         first
:
            clc
            lda         col
            adc         spaces
            bcs         @fold
            adc         wlen
            bcs         @fold
            cmp         width
            bcc         @put
            beq         @put
@fold:
            lda         hang                                ; (It wouldn't fit there either: here)
            cmp         col
            bcs         @put
            sta         spaces
            jsr         newline
@put:
            jsr         gap
            ldx         #0
:
            lda         word,X
            jsr         tl_putc
            inc         col
            inx
            cpx         wlen
            bne         :-
            stz         wlen
@done:
            rts

; The spaces before a word
gap:
            lda         spaces
            beq         :+
            dec         spaces
            inc         col
            jsr         tl_space
            bra         gap

:
            rts

; A new line: a screenful, and it waits
newline:
            stz         col
            jsr         tl_nl
            lda         page
            beq         @more
            inc         lines
            cmp         lines
            beq         :+
@more:
            rts

:
            stz         lines
            jsr         tl_flush
            LDR         r0, s_more
            LDR         r1, 8
            lda         cons
            jsr         WRITE
            LDR         r0, s_consctl                       ; A key as it comes (raw till consctl's closed)
            lda         #O_WRITE
            jsr         OPEN
            bcs         @quit
            pha
            LDR         r0, s_rawon
            LDR         r1, 5
            pla
            pha
            jsr         WRITE
            stz         line
            LDR         r0, line
            LDR         r1, 1
            lda         cons
            jsr         READ
            bcc         :+
            stz         line                                ; (A note: no more)
:
            LDR         r0, s_wipe                          ; (--more-- wiped off)
            LDR         r1, 4
            lda         cons
            jsr         WRITE
            pla
            jsr         CLOSE
            lda         line
            beq         @quit
            ora         #$20
            cmp         #'q'
            beq         @quit
@done:
            rts

@quit:
            stz         tl_olen
            jmp         tl_end

; ****************************************************************************
; The screen: width and page, and cons open, if the output's a console

screen:
            lda         #FOLD
            sta         width
            stz         page
            LDR         r0, st
            lda         #1
            jsr         FSTAT
            bcs         @no
            lda         st + SR_DEV                         ; (A window's cons, or a console driver's)
            cmp         #'c'
            beq         :+
            cmp         #'k'
            bne         @no
:
            ldx         #3
:
            lda         st + SR_NAME,X
            cmp         s_cons + 5,X
            bne         @no
            dex
            bpl         :-
            bra         @size

@no:
            rts

@size:
            LDR         r0, s_consctl                       ; Its size: consctl's line "size C R"
            lda         #O_READ
            jsr         OPEN
            bcs         @done
            pha
            LDR         r0, line
            LDR         r1, 255
            pla
            pha
            jsr         READ
            tax
            bcc         :+
            ldx         #0
:
            stz         line,X
            pla
            jsr         CLOSE
            ldy         #0
@find:
            ldx         #0                                  ; (A line that starts "size "?)
:
            lda         line,Y
            beq         @done
            iny
            cmp         s_size,X
            bne         @skip
            inx
            cpx         #5
            bne         :-
            jsr         number
            cmp         #20                                 ; (Fewer than any window has: not a size)
            bcc         @done
            dec         a                                   ; (The last left free: no terminal folds it itself)
            sta         width
            jsr         number
            cmp         #3
            bcc         @done
            dec         a                                   ; (A line for --more--)
            sta         page
            LDR         r0, s_cons
            lda         #O_RDWR
            jsr         OPEN
            sta         cons
            bcc         @done
            stz         page
@done:
            rts

@skip:
            cmp         #LF                                 ; (On to the next line)
            beq         @find
            lda         line,Y
            beq         @done
            iny
            bra         @skip

; .A = the number at line + .Y (254 at most), .Y past it and what ends it
number:
            stz         tl_t
@digit:
            lda         line,Y
            beq         @done
            iny
            sec
            sbc         #'0'
            cmp         #10
            bcs         @done
            pha
            lda         tl_t                                ; * 10
            asl         a
            asl         a
            adc         tl_t
            asl         a
            sta         tl_t
            pla
            adc         tl_t
            sta         tl_t
            bra         @digit

@done:
            lda         tl_t
            rts

.rodata
s_file:     .byte       "/lib/man/commands", 0
s_cons:     .byte       "/dev/cons", 0
s_consctl:  .byte       "/dev/consctl", 0
s_size:     .byte       "size "
s_more:     .byte       "--more--"
s_rawon:    .byte       "rawon"
s_wipe:     .byte       CR, $1B, "[K"
s_none:     .byte       ": no entry", LF, 0
s_nomatch:  .byte       "no matches", 0
tl_name:    .byte       "man", 0
tl_flagset: .byte       "k", 0
tl_usage:   .byte       "man [name ...] | man -k word", 0

.include "toollib.s"
