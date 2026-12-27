; ****************************************************************************
; t_layout - the IDML libraries (spec/idml.def: idml and layout) tried, as a program uses them: a RAM program.
;   t_layout PREFIX    the documents PREFIX000, PREFIX001 ... till there's none: "== 000", then each laid out four ways, as
;                      tests/idml/layout-dump.dl writes danlang's: 40 columns wide, 70 with numbers, 17, and 40 with a chosen, b pressed,
;                      no colours and the links to /v followed.  "- 40", then a line for each row, its runs: "0:text", with
;                      {attributes ink paper} if they aren't the page's, and #id if it can be acted on; "a link #b 3 2", what can be, in
;                      order, its row and column; and "p a 0", the rows of the ids a to f
;                      After the last, "free", or "not free" if the libraries' RAM banks didn't all come back
;   t_layout -t FILE [WIDTH]   ten times: "look N layout N rows N banks N" (its looks; laid out, 80 columns or WIDTH; its runs' banks)
;   t_layout -f FILE   its title; it laid out 40 columns wide with the program's own values in its inputs (IDML_VALUES): "Ann" and an
;                      e acute in a text, and each check the other way about; and for what can be acted on, its form: "1 in /to:
;                      name= big=on (hidden) x=7", each input's name and value ((hidden): it has no record), or "1 -", in none
;   t_layout -w PREFIX as PREFIX alone, but each document is written out (SAVE) to /ram/t_w, and that's the one laid out
;   t_layout -s FILE N FILE as SAVE writes it: a list; with N's content in the element x; with x's attribute surf another, and with
;                      none; then x's text, and the document's code

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"
.include "idmllib.inc"

            HYX2_PROGRAM "t_layout", main

.zeropage
sp_:        .res        2
tp_:        .res        2
cp_:        .res        2
.bss
path:       .res        80
plen:       .res        1
number:     .res        2
view:       .res        1
row:        .res        2
nth:        .res        2
o_n:        .res        1                                   ; The run that's being made of runs alike: its text ...
o_x:        .res        1
o_style:    .res        1
o_act:      .res        2
o_any:      .res        1
o_text:     .res        256
total:      .res        4
start:      .res        2
times:      .res        1
wfd:        .res        1
banks:      .res        1                                   ; The RAM banks there were
ink:        .res        2
paper:      .res        2
act:        .res        2
tbank:      .res        1                                   ; A run's text's RAM bank

.code
main:
            jsr         tl_start
            jsr         most
            sta         banks
            jsr         idml_open
            bcc         :+
            pha
            LDR         r0, tl_name
            pla
            jsr         tl_err
            jmp         tl_end
:
            jsr         tl_next_first
            lda         tl_flags
            beq         :+
            bit         #4
            bne         :+
            bit         #8
            beq         * + 5
            jmp         saves
            and         #2
            beq         * + 5
            jmp         forms
            jmp         timed
:
            ldy         #0
:
            lda         (tl_arg),y
            sta         path,y
            beq         :+
            iny
            bra         :-
:
            sty         plen
            stz         number
            stz         number + 1
@doc:
            ldy         plen                                ; (Its three digits)
            lda         number + 1
            ora         #'0'
            sta         path,y
            lda         number
            lsr
            lsr
            lsr
            lsr
            ora         #'0'
            sta         path + 1,y
            lda         number
            and         #$0F
            ora         #'0'
            sta         path + 2,y
            lda         #0
            sta         path + 3,y
            LDR         r0, path
            lda         #O_READ
            jsr         OPEN
            bcc         :+
            jsr         freed
            jmp         tl_end
:
            pha
            LDR         r0, s_head
            jsr         tl_puts
            clc
            lda         #<path
            adc         plen
            sta         r0
            lda         #>path
            adc         #0
            sta         r0 + 1
            jsr         tl_puts
            jsr         tl_nl
            pla
            pha
            IDMLCALL    IDML_READ
            bcs         @wrong
            jsr         again
            bcs         @wrong
            IDMLCALL    IDML_LOOKS_NEW
            bcs         @wrong
            IDMLCALL    IDML_LOOKS_ADD
            LAYOUTCALL  LAYOUT_NEW
            jsr         dump
            bra         @next
@wrong:
            cmp         #E_INVAL
            beq         :+
            pha
            LDR         r0, path
            pla
            jsr         tl_err
            bra         @next
:
            MOVR        sp_, r0
            lda         #'!'
            jsr         tl_putc
            jsr         tl_space
            jsr         text
            jsr         tl_nl
@next:
            pla
            jsr         CLOSE
            sed
            clc
            lda         number
            adc         #1
            sta         number
            lda         number + 1
            adc         #0
            sta         number + 1
            cld
            jmp         @doc

; -w: the document written, and read again
again:
            lda         tl_flags
            and         #4
            clc
            bne         :+
            rts
:
            LDR         r0, s_tw
            lda         #O_RDWR
            ldx         #0
            jsr         CREATE
            bcc         :+
            LDR         r0, s_tw
            lda         #O_RDWR | O_TRUNC
            jsr         OPEN
            bcs         @rts
:
            sta         wfd
            LDR         r0, s_nosuch                        ; (There's none of that id: nothing's changed)
            IDMLCALL    IDML_FIND
            lda         wfd
            ldx         #SV_CONTENT
            IDMLCALL    IDML_SAVE
            bcs         @close
            stz         r0
            stz         r0 + 1
            stz         r1
            stz         r1 + 1
            lda         wfd
            ldx         #0
            jsr         SEEK
            lda         wfd
            IDMLCALL    IDML_READ
@close:
            php
            pha
            lda         wfd
            jsr         CLOSE
            pla
            plp
@rts:
            rts

; -s
saves:
            MOVR        r0, tl_arg
            lda         #O_READ
            jsr         OPEN
            bcc         * + 5
            jmp         @bad
            IDMLCALL    IDML_READ
            bcc         * + 5
            jmp         @bad
            jsr         tl_flush
            ldx         #SV_LIST
            jsr         @save
            LDR         r0, s_x
            IDMLCALL    IDML_FIND
            bcc         * + 5
            jmp         @bad
            jsr         number8
            jsr         tl_nl
            jsr         tl_flush
            jsr         tl_next
            MOVR        r0, tl_arg
            lda         #O_READ
            jsr         OPEN
            bcs         @bad
            tay
            ldx         #SV_CONTENT
            jsr         @save
            LDR         r0, s_surf
            LDR         r1, s_new
            ldx         #SV_ATTR
            jsr         @save
            LDR         r0, s_surf
            stz         r1
            stz         r1 + 1
            ldx         #SV_ATTR
            jsr         @save
            ldx         #SV_TEXT
            jsr         @save
            stz         nth
@code:
            lda         nth
            IDMLCALL    IDML_CODE
            bcs         @end
            ldx         #SV_TEXT
            jsr         @save
            inc         nth
            bra         @code
@end:
            jmp         tl_end
@bad:
            pha
            LDR         r0, tl_name
            pla
            jsr         tl_err
            jmp         tl_end
@save:
            lda         #1
            IDMLCALL    IDML_SAVE
            jsr         tl_nl
            jmp         tl_flush

tl_next_first:
            lda         (tl_arg)
            bne         :+
            jmp         tl_badusage
:
            rts

; The text at sp_, odd characters in hex, letters as they are
text:
            lda         (sp_)
            beq         :++
            jsr         esc
            inc         sp_
            bne         :+
            inc         sp_ + 1
:
            bra         text
:
            rts

; "free": every RAM bank the libraries took is free again (as many as there were are to be had, in one piece)
freed:
            lda         IDML_BANKS                          ; (They have some)
            beq         @not
            IDMLCALL    IDML_FREE
            lda         IDML_BANKS
            ora         IDML_TEXTS
            ora         IDML_IDS
            ora         IDML_LOOKS
            bne         @not
            jsr         most
            cmp         banks
            bne         @not
            LDR         r0, s_free
            bra         @say
@not:
            LDR         r0, s_notfree
@say:
            jsr         tl_puts
            jmp         tl_nl
; The most RAM banks to be had at once: .A
most:
            lda         #48
@try:
            pha
            jsr         BANKS_ALLOC
            bcc         @have
            pla
            dec
            bne         @try
            rts
@have:
            plx
            phx
            jsr         BANKS_FREE
            pla
            rts

; ---- What's come of it
dump:
            stz         view
@view:
            ldx         view
            lda         widths,x
            sta         IDML_WIDTH
            lda         numbers,x
            sta         IDML_NUMBERS
            stz         IDML_PLAIN
            stz         IDML_VISITED
            stz         IDML_VISITED + 1
            cpx         #3
            bne         :++
            lda         #1
            sta         IDML_PLAIN
            LDR         IDML_VISITED, followed
            stz         IDML_VISITED + 2
            LDR         r0, s_a
            LAYOUTCALL  LAYOUT_ID
            bcs         :+
            sta         IDML_CHOSEN
            stx         IDML_CHOSEN + 1
:
            LDR         r0, s_b
            LAYOUTCALL  LAYOUT_ID
            bcs         :+
            jsr         record
            ldy         #IR_PRESSED
            lda         #1
            sta         (sp_),y
:
            lda         #'-'
            jsr         tl_putc
            jsr         tl_space
            lda         IDML_WIDTH
            jsr         number8
            jsr         tl_nl
            LDR         sp_, $5AA5                          ; (Its zero page is its own, after a call and in followed)
            lda         #$3C
            sta         $00
            LAYOUTCALL  LAYOUT_DO
            bcc         :+
            rts
:
            jsr         own
            beq         :+
            LDR         r0, s_notown
            jsr         tl_puts
:
            jsr         rows
            jsr         actions
            jsr         places
            inc         view
            lda         view
            cmp         #4
            beq         :+
            jmp         @view
:
            rts
; Are sp_ and $00 as they were?  Z = 1: yes
own:
            lda         sp_
            cmp         #$A5
            bne         :+
            lda         sp_ + 1
            cmp         #$5A
            bne         :+
            lda         $00
            cmp         #$3C
:
            rts
; The record .A/.X at sp_, its RAM bank in place
record:
            sta         sp_
            stx         sp_ + 1
            lda         IDML_IDS
            sta         $00
            rts
; Is the link to the SURF at r0, .A characters, followed?
followed:
            cmp         #2
            bne         @no
            jsr         own
            bne         @no
            lda         (r0)
            cmp         #'/'
            bne         @no
            ldy         #1
            lda         (r0),y
            cmp         #'v'
            bne         @no
            LDR         sp_, 0                              ; (And it may use it: put back)
            LDR         sp_, $5AA5
            clc
            rts
@no:
            sec
            rts

rows:
            stz         row
            stz         row + 1
@row:
            lda         row
            cmp         IDML_ROWS
            bne         :+
            lda         row + 1
            cmp         IDML_ROWS + 1
            bne         :+
            rts
:
            stz         o_n
            stz         o_any
            lda         row
            ldx         row + 1
            LAYOUTCALL  LAYOUT_ROW
@run:
            bcc         * + 5
            jmp         @end
            sta         tbank
            MOVR        tp_, r0
            lda         IDML_LEN
            beq         @next
            lda         o_n
            beq         @new
            clc                                             ; (On from the last, and like it?)
            adc         o_x
            cmp         IDML_X
            bne         @other
            lda         IDML_STYLE
            cmp         o_style
            bne         @other
            lda         IDML_ACT
            cmp         o_act
            bne         @other
            lda         IDML_ACT + 1
            cmp         o_act + 1
            beq         @more
@other:
            jsr         out
@new:
            stz         o_n
            lda         IDML_X
            sta         o_x
            lda         IDML_STYLE
            sta         o_style
            MOVR        o_act, IDML_ACT
@more:
            lda         tbank
            sta         $00
            ldy         #0
            ldx         o_n
:
            lda         (tp_),y
            sta         o_text,x
            inx
            iny
            cpy         IDML_LEN
            bne         :-
            stx         o_n
@next:
            LAYOUTCALL  LAYOUT_NEXT
            jmp         @run
@end:
            jsr         out
            jsr         tl_nl
            inc         row
            beq         * + 5
            jmp         @row
            inc         row + 1
            jmp         @row
; "0:text{01 ink paper}#a"
out:
            lda         o_n
            bne         :+
            rts
:
            lda         o_any
            beq         :+
            jsr         tl_space
:
            inc         o_any
            lda         o_x
            jsr         number8
            lda         #':'
            jsr         tl_putc
            ldx         #0
:
            lda         o_text,x
            jsr         esc
            inx
            cpx         o_n
            bne         :-
            lda         o_style
            beq         @name
            lda         #'{'
            jsr         tl_putc
            lda         o_style
            LAYOUTCALL  LAYOUT_STYLE
            MOVR        ink, r1
            MOVR        paper, r2
            lda         r0 + 1
            beq         :+
            lda         #'L'
            jsr         tl_putc
            bra         :++
:
            lda         r0
            jsr         hex
:
            lda         ink
            ldy         ink + 1
            jsr         colour
            lda         paper
            ldy         paper + 1
            jsr         colour
            lda         #'}'
            jsr         tl_putc
@name:
            lda         o_act
            ldx         o_act + 1
            beq         out_rts
; "#a", the record .A/.X's
name:
            sta         act
            stx         act + 1
            jsr         record
            ldy         #IR_ANON
            lda         (sp_),y
            pha
            lda         #'#'
            jsr         tl_putc
            pla
            bne         out_auto
            LDR         r0, s_id
            jsr         attribute
            bcc         :+
            LDR         r0, s_name                          ; (An input's)
            jsr         attribute
            bcs         out_rts
:
            MOVR        sp_, r0
            ldy         #64                                 ; (As much of it as counts, in small letters)
@char:
            lda         (sp_)
            beq         out_rts
            cmp         #'A'
            bcc         :+
            cmp         #'Z' + 1
            bcs         :+
            ora         #$20
:
            phy
            jsr         esc
            ply
            inc         sp_
            bne         :+
            inc         sp_ + 1
:
            dey
            bra         @char
out_rts:
            rts
attribute:
            lda         act
            ldx         act + 1
            LAYOUTCALL  LAYOUT_ATTR
            rts
out_auto:
            LDR         r0, s_auto
            jmp         tl_puts
; " accent": .A/.Y
colour:
            sta         cp_
            sty         cp_ + 1
            jsr         tl_space
            ldx         cp_ + 1
            bne         :+
            lda         cp_
            jmp         number8
:
            cpx         #>CO_DEFAULT
            beq         @default
            lda         IDML_LOOKS
            sta         $00
            lda         (cp_)
            tax
            ldy         #1
:
            lda         (cp_),y
            jsr         tl_putc
            iny
            dex
            bne         :-
            rts
@default:
            LDR         r0, s_default
            jmp         tl_puts

; "a link #b 3 2"
actions:
            stz         nth
            stz         nth + 1
@next:
            inc         nth
            bne         :+
            inc         nth + 1
:
            lda         nth
            ldx         nth + 1
            LAYOUTCALL  LAYOUT_ACT
            bcc         * + 5
            jmp         @rts
            sta         sp_
            stx         sp_ + 1
            jsr         where
            bcs         @next
            lda         #'a'
            jsr         tl_putc
            jsr         tl_space
            lda         IDML_IDS
            sta         $00
            ldy         #IR_KIND
            lda         (sp_),y
            asl
            tax
            lda         kinds - 2,x
            sta         r0
            lda         kinds - 1,x
            sta         r0 + 1
            jsr         tl_puts
            jsr         tl_space
            lda         sp_
            pha
            ldx         sp_ + 1
            phx
            jsr         name
            plx
            pla
            sta         sp_
            stx         sp_ + 1
            jsr         tl_space
            jsr         where
            lda         row
            ldx         row + 1
            jsr         number16
            jsr         tl_space
            lda         row                                 ; (Its column: that of the first of its runs there)
            ldx         row + 1
            LAYOUTCALL  LAYOUT_ROW
:
            bcs         @nl
            lda         IDML_ACT
            cmp         sp_
            bne         :+
            lda         IDML_ACT + 1
            cmp         sp_ + 1
            beq         @column
:
            LAYOUTCALL  LAYOUT_NEXT
            bra         :--
@column:
            lda         IDML_X
            jsr         number8
@nl:
            jsr         tl_nl
            jmp         @next
@rts:
            rts
; The record at sp_'s row: C = 1: none
where:
            lda         IDML_IDS
            sta         $00
            ldy         #IR_ROW
            lda         (sp_),y
            sta         row
            iny
            lda         (sp_),y
            sta         row + 1
            cmp         #$FF
            rts

; "p a 0"
places:
            lda         #'a'
            sta         s_place
@next:
            LDR         r0, s_place
            LAYOUTCALL  LAYOUT_ID
            bcs         @on
            sta         sp_
            stx         sp_ + 1
            jsr         where
            bcs         @on
            lda         #'p'
            jsr         tl_putc
            jsr         tl_space
            lda         s_place
            jsr         tl_putc
            jsr         tl_space
            lda         row
            ldx         row + 1
            jsr         number16
            jsr         tl_nl
@on:
            inc         s_place
            lda         s_place
            cmp         #'g'
            bne         @next
            rts

number8:
            ldx         #0
number16:
            sta         tl_num
            stx         tl_num + 1
            stz         tl_num + 2
            stz         tl_num + 3
            lda         #1
            jmp         tl_dec

; .A as it is, or \ and its hex.  Keeps .X, .Y
esc:
            cmp         #'\'
            beq         @hex
            cmp         #' '
            bcc         @hex
            cmp         #127
            bcs         @hex
            jmp         tl_putc
@hex:
            pha
            lda         #'\'
            jsr         tl_putc
            pla
; .A in hex
hex:
            pha
            lsr
            lsr
            lsr
            lsr
            jsr         @digit
            pla
            and         #$0F
@digit:
            cmp         #10
            bcc         :+
            adc         #'a' - '0' - 11
:
            adc         #'0'
            jmp         tl_putc

; ---- What's in its inputs, and its forms
forms:
            MOVR        r0, tl_arg
            lda         #O_READ
            jsr         OPEN
            bcc         * + 5
            jmp         @bad
            IDMLCALL    IDML_READ
            bcc         * + 5
            jmp         @bad
            IDMLCALL    IDML_LOOKS_NEW
            IDMLCALL    IDML_LOOKS_ADD
            LAYOUTCALL  LAYOUT_NEW
            LAYOUTCALL  LAYOUT_TITLE
            bcs         :+
            jsr         tl_puts
            jsr         tl_nl
:
            lda         #40
            sta         IDML_WIDTH
            stz         IDML_NUMBERS
            LDR         IDML_VALUES, inside
            stz         IDML_VALUES + 2
            LAYOUTCALL  LAYOUT_DO
            jsr         rows
            stz         nth
            stz         nth + 1
@next:
            inc         nth
            lda         nth
            ldx         #0
            LAYOUTCALL  LAYOUT_ACT
            bcs         @end
            pha
            phx
            lda         nth
            jsr         number8
            jsr         tl_space
            plx
            pla
            LAYOUTCALL  LAYOUT_FORM
            bcc         @form
            lda         #'-'
            jsr         tl_putc
            jsr         tl_nl
            bra         @next
@bad:
            pha
            LDR         r0, tl_name
            pla
            jsr         tl_err
@end:
            jmp         tl_end
@form:
            LDR         r0, s_in
            jsr         tl_puts
            LDR         r0, s_surf
            jsr         field
@field:
            LAYOUTCALL  LAYOUT_FIELD
            bcs         @nl
            cpx         #0
            bne         :+
            LDR         r0, s_hidden
            jsr         tl_puts
:
            jsr         tl_space
            LDR         r0, s_name
            jsr         field
            lda         #'='
            jsr         tl_putc
            LDR         r0, s_value
            jsr         field
            bra         @field
@nl:
            jsr         tl_nl
            jmp         @next
field:
            ldx         #0
            LAYOUTCALL  LAYOUT_ATTR
            bcs         :+
            jmp         tl_puts
:
            rts
inside:
            jsr         record
            ldy         #IR_KIND
            lda         (sp_),y
            cmp         #IK_TEXT
            beq         @text
            LDR         r0, s_none
            ldy         #3                                  ; (By its number: odd, not ticked)
            lda         (sp_),y
            lsr
            bcs         :+
            LDR         r0, s_name
:
            clc
            rts
@text:
            LDR         r0, s_ann
            clc
            rts

; ---- Its time
.macro LAP  sum
            jsr         TICKS
            sta         r0
            stx         r0 + 1
            sec
            sbc         start
            tay
            txa
            sbc         start + 1
            tax
            tya
            clc
            adc         sum
            sta         sum
            txa
            adc         sum + 1
            sta         sum + 1
            MOVR        start, r0
.endmacro
timed:
            MOVR        r0, tl_arg
            lda         #O_READ
            jsr         OPEN
            bcc         :+
            pha
            MOVR        r0, tl_arg
            pla
            jsr         tl_err
            jmp         tl_end
:
            IDMLCALL    IDML_READ
            bcc         :+
            pha
            LDR         r0, tl_name
            pla
            jsr         tl_err
            jmp         tl_end
:
            lda         #80
            sta         IDML_WIDTH
            jsr         tl_next
            beq         :+
            MOVR        r0, tl_arg
            jsr         tl_atoi
            bcs         :+
            lda         tl_num
            sta         IDML_WIDTH
:
            ldx         #3
:
            stz         total,x
            dex
            bpl         :-
            lda         #10
            sta         times
            jsr         TICKS
            sta         start
            stx         start + 1
@again:
            IDMLCALL    IDML_LOOKS_NEW
            IDMLCALL    IDML_LOOKS_ADD
            LAYOUTCALL  LAYOUT_NEW
            LAP         total
            LAYOUTCALL  LAYOUT_DO
            LAP         total + 2
            dec         times
            beq         :+
            jmp         @again
:
            LDR         r0, s_look
            jsr         tl_puts
            lda         total
            ldx         total + 1
            jsr         number16
            LDR         r0, s_laid
            jsr         tl_puts
            lda         total + 2
            ldx         total + 3
            jsr         number16
            LDR         r0, s_rows
            jsr         tl_puts
            lda         IDML_ROWS
            ldx         IDML_ROWS + 1
            jsr         number16
            LDR         r0, s_banks
            jsr         tl_puts
            lda         IDML_TEXTS
            jsr         number8
            jsr         tl_nl
            jmp         tl_end

.rodata
s_head:     .byte       "== ", 0
s_look:     .byte       "look ", 0
s_laid:     .byte       " layout ", 0
s_rows:     .byte       " rows ", 0
s_banks:    .byte       " banks ", 0
s_default:  .byte       "default", 0
s_auto:     .byte       "auto", 0
s_free:     .byte       "free", 0
s_notfree:  .byte       "not free", 0
s_notown:   .byte       "its zero page or bank changed", LF, 0
s_tw:       .byte       "/ram/t_w"
s_nosuch:   .byte       0
s_x:        .byte       "X", 0
s_new:      .byte       "a", $22, "b", $5C, 0
s_in:       .byte       "in ", 0
s_surf:     .byte       "surf", 0
s_value:    .byte       "value", 0
s_hidden:   .byte       " (hidden)", 0
s_ann:      .byte       "Ann ", $E9
s_none:     .byte       0
s_id:       .byte       "id", 0
s_name:     .byte       "name", 0
s_a:        .byte       "a", 0
s_b:        .byte       "b", 0
s_link:     .byte       "link", 0
s_text:     .byte       "text", 0
s_check:    .byte       "check", 0
s_button:   .byte       "button", 0
s_press:    .byte       "press", 0
kinds:      .addr       s_link, s_text, s_check, s_button, s_press
widths:     .byte       40, 70, 17, 40
numbers:    .byte       0, 1, 0, 1
tl_name:    .byte       "t_layout", 0
tl_flagset: .byte       "tfws", 0
tl_usage:   .byte       "t_layout PREFIX | -t FILE [WIDTH] | -f FILE", 0
.data
s_place:    .byte       "a", 0

.include "toollib.s"
.include "idmllib.s"
