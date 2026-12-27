; ****************************************************************************
; t_looks - IDML's looks (lib/idml/looks.inc) tried: a RAM program.
;   t_looks PREFIX     the documents PREFIX000, PREFIX001 ... till there's none: "== 000", then what's come of their looks, as
;                      tests/idml/looks-dump.dl writes danlang's: some names' looks, each with nothing so, and with four choices of
;                      what is ("b text=0100": its values, in hex, colours and shares as text); some colours ("c leaf 2e8b57 8
;                      29": what it is, the nearest of 16 and of 256); and the ~looks asked for ("w house.idml")
;   t_looks -t FILE    ten times, the first looks and the document's, and then each element's look: "new N add N of N elements N"

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"

            HYX2_PROGRAM "t_looks", main

.include "../../../lib/idml/idml.inc"
.include "../../../lib/idml/common.inc"
.include "../../../lib/idml/read.inc"
.include "../../../lib/idml/looks.inc"
.include "../../../lib/idml/look.inc"

.zeropage
sp_:        .res        2
.bss
path:       .res        80
plen:       .res        1
number:     .res        2
which:      .res        1
mask:       .res        1
prop:       .res        1
bits:       .res        2
nth:        .res        1
colour:     .res        2
kind:       .res        1
kept:       .res        3
elements:   .res        2
total:      .res        6
start:      .res        2
times:      .res        1

.code
main:
            jsr         tl_start
            jsr         tl_next_first
            lda         tl_flags
            beq         :+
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
            jsr         idml_read
            bcs         @wrong
            jsr         looks_new
            bcs         @wrong
            jsr         looks_add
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
            lda         #'!'
            jsr         tl_putc
            jsr         tl_space
            ldx         #0
:
            lda         id_msg,x
            beq         :+
            jsr         esc
            inx
            bra         :-
:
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

tl_next_first:
            lda         (tl_arg)
            bne         :+
            jmp         tl_badusage
:
            rts

; ---- What's come of them
dump:
            LDR         sp_, names
@name:
            stz         which
@state:
            MOVR        r0, sp_
            jsr         tl_puts
            jsr         copy
            ldx         rd_tag
            ldy         which
            lda         states,y
            pha
            txa
            plx
            jsr         looks_of
            jsr         props
            jsr         tl_nl
            inc         which
            lda         which
            cmp         #5
            bne         @state
            jsr         past
            bne         @name
            LDR         sp_, colours
@colour:
            jsr         colour_line
            jsr         past
            bne         @colour
            stz         nth
@wanted:
            lda         nth
            jsr         looks_wanted
            bcs         @rts
            lda         #'w'
            jsr         tl_putc
            jsr         tl_space
            ldx         #0
:
            lda         lw_val,x
            jsr         tl_putc
            inx
            cpx         lw_vlen
            bne         :-
            jsr         tl_nl
            inc         nth
            bra         @wanted
@rts:
            rts

; The word at sp_ into rd_name, and its tag; past it (Z = 1: no more)
copy:
            ldy         #0
:
            lda         (sp_),y
            sta         rd_name,y
            beq         :+
            iny
            bra         :-
:
            sty         rd_nlen
            jmp         rd_findtag
past:
            lda         (sp_)
            inc         sp_
            bne         :+
            inc         sp_ + 1
:
            cmp         #0
            bne         past
            lda         (sp_)
            rts

; " text=0100 ...": those lk_set has
props:
            stz         prop
            MOVR        bits, lk_set
            LDR         r0, lk_props
@prop:
            lsr         bits + 1
            ror         bits
            bcc         @no
            lda         r0                                  ; (tl_puts may not keep it)
            pha
            lda         r0 + 1
            pha
            jsr         tl_space
            jsr         tl_puts
            lda         #'='
            jsr         tl_putc
            jsr         value
            pla
            sta         r0 + 1
            pla
            sta         r0
@no:
            ldy         #0                                  ; (The next's name)
:
            lda         (r0),y
            beq         :+
            iny
            bra         :-
:
            tya
            sec
            adc         r0
            sta         r0
            bcc         :+
            inc         r0 + 1
:
            inc         prop
            lda         prop
            cmp         #LP_COUNT
            bne         @prop
            rts

value:
            ldx         prop
            ldy         lk_places,x
            cpx         #LP_INK
            beq         @colour
            cpx         #LP_PAPER
            beq         @colour
            cpx         #LP_EDGE
            beq         @edge
            cpx         #LP_SHARE
            beq         @share
@hex:
            lda         lk_v,y
            phx
            phy
            jsr         hex
            ply
            plx
            iny
            tya
            cmp         lk_places + 1,x
            bne         @hex
            rts
@edge:
            lda         lk_v,y
            phy
            jsr         hex
            ply
            iny
            lda         lk_v + 1,y
            cmp         #>CO_NONE
            beq         @rts
            jsr         tl_space
@colour:
            lda         lk_v,y
            ldx         lk_v + 1,y
            beq         number8
            cpx         #>CO_DEFAULT
            beq         @default
            sta         rd_t
            stx         rd_t + 1
            lda         lk_bank
            sta         $00
            lda         (rd_t)
            tax
            ldy         #1
:
            lda         (rd_t),y
            jsr         tl_putc
            iny
            dex
            bne         :-
@rts:
            rts
@default:
            LDR         r0, s_default
            jmp         tl_puts
@share:
            lda         lk_v,y
            sta         rd_t
            lda         lk_v + 1,y
            sta         rd_t + 1
            lda         lk_bank
            sta         $00
            lda         (rd_t)
            tax
            ldy         #1
@one:
            lda         (rd_t),y
            iny
            phx
            pha
            lda         (rd_t),y
            tax
            pla
            iny
            phy
            jsr         number16
            lda         #','
            jsr         tl_putc
            ply
            plx
            dex
            dex
            bne         @one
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

; "c leaf 2e8b57 8 29"
colour_line:
            lda         #'c'
            jsr         tl_putc
            jsr         tl_space
            MOVR        r0, sp_
            jsr         tl_puts
            jsr         tl_space
            ldy         #0                                  ; (Its value, as an attribute's)
:
            lda         (sp_),y
            beq         :+
            sta         lw_val,y
            iny
            bra         :-
:
            sty         lw_vlen
            jsr         lk_whole_word
            jsr         lk_colour
            txa
            pha
            tya
            tax
            pla
            jsr         looks_colour
            sta         kind
            ldx         #2
:
            lda         lc_rgb,x
            sta         kept,x
            dex
            bpl         :-
            lda         kind
            beq         @none
            lsr
            bcc         @rgb
            lda         lc_rgb
            jsr         number8
            bra         @near
@none:
            lda         #'-'
            jsr         tl_putc
            bra         @near
@rgb:
            ldx         #0
:
            lda         lc_rgb,x
            phx
            jsr         hex
            plx
            inx
            cpx         #3
            bne         :-
@near:
            ldx         #16
            jsr         @one
            ldx         #0
            jsr         @one
            jmp         tl_nl
@one:
            phx
            jsr         tl_space
            ldx         #2
:
            lda         kept,x
            sta         lc_rgb,x
            dex
            bpl         :-
            plx
            lda         kind
            jsr         looks_near
            bcs         * + 5
            jmp         number8
            lda         #'-'
            jmp         tl_putc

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
            jsr         idml_read
            ldx         #5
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
            jsr         looks_new
            LAP         total
            jsr         looks_add
            LAP         total + 2
            stz         elements
            stz         elements + 1
            stz         lw_rom
            jsr         lw_begin
@next:
            jsr         lw_token
            beq         @done
            cmp         #T_OPEN
            bne         @next
            inc         elements
            bne         :+
            inc         elements + 1
:
            lda         lw_tag
            cmp         #TAG_NAME
            beq         @next
            ldx         #LS_CHOSEN
            jsr         looks_of
            bra         @next
@done:
            LAP         total + 4
            dec         times
            beq         :+
            jmp         @again
:
            LDR         r0, s_new
            jsr         tl_puts
            lda         total
            ldx         total + 1
            jsr         number16
            LDR         r0, s_add
            jsr         tl_puts
            lda         total + 2
            ldx         total + 3
            jsr         number16
            LDR         r0, s_of
            jsr         tl_puts
            lda         total + 4
            ldx         total + 5
            jsr         number16
            LDR         r0, s_elements
            jsr         tl_puts
            lda         elements
            ldx         elements + 1
            jsr         number16
            jsr         tl_nl
            jmp         tl_end

.rodata
s_head:     .byte       "== ", 0
s_new:      .byte       "new ", 0
s_add:      .byte       " add ", 0
s_of:       .byte       " of ", 0
s_elements: .byte       " elements ", 0
s_default:  .byte       "default", 0
names:      .byte       "b", 0, "h1", 0, "link", 0, "list", 0, "steps", 0, "quote", 0, "table", 0, "x", 0, "y-1", 0, "c", 0, "input", 0, "code", 0, 0
states:     .byte       0, LS_NARROW, LS_VISITED | LS_CHOSEN, LS_PRESSED | LS_PLAIN, 31
colours:    .byte       "ink", 0, "accent", 0, "alarm", 0, "leaf", 0, "loop", 0, "twice", 0, "x", 0, "red", 0, "bright-white", 0, "default", 0
            .byte       "nosuch", 0, 0
tl_name:    .byte       "t_looks", 0
tl_flagset: .byte       "t", 0
tl_usage:   .byte       "t_looks PREFIX | -t FILE", 0

.include "toollib.s"
