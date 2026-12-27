; ****************************************************************************
; t_idml - IDML's reader (lib/idml/read.inc) tried: a RAM program.
;   t_idml PREFIX      the documents PREFIX000, PREFIX001 ... till there's none: "== 000", then its elements, a line each:
;                      "<name", " attribute=value", "\"text", ">" (a character under 32 or past 126, or a \, as \ and two hex
;                      digits), as tests/idml/dump.dl writes danlang's; or "! what's wrong"
;   t_idml -t FILE     it's read ten times: "ticks N banks N end XXXX"

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"

            HYX2_PROGRAM "t_idml", main

.include "../../../lib/idml/idml.inc"
.include "../../../lib/idml/common.inc"
.include "../../../lib/idml/read.inc"

.zeropage
dp:         .res        2
.bss
path:       .res        80
plen:       .res        1
number:     .res        2
intext:     .res        1
start:      .res        2
times:      .res        1
dbank:      .res        1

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

; ---- The tokens, as lines
dump:
            stz         intext
            ldx         #0
            jsr         bank
@token:
            jsr         next
            cmp         #8
            bcs         @char
            cmp         #T_LIT
            beq         @lit
            pha                                             ; (No more text)
            lda         intext
            beq         :+
            jsr         tl_nl
            stz         intext
:
            pla
            beq         @done
            cmp         #T_OPEN
            beq         @open
            cmp         #T_ATTR
            beq         @attr
            cmp         #T_BANK
            beq         @bank
            lda         #'>'
            jsr         tl_putc
            jsr         tl_nl
            bra         @token
@done:
            rts
@lit:
            jsr         next
            sec
            sbc         #$40
@char:
            ldx         intext
            bne         :+
            inc         intext
            pha
            lda         #'"'
            jsr         tl_putc
            pla
:
            jsr         esc
            bra         @token
@bank:
            lda         dp                                  ; (The bank's last byte: next is there already)
            bne         :+
            lda         dp + 1
            cmp         #$80
            beq         @token
:
            ldx         dbank
            inx
            jsr         bank
            bra         @token
@attr:
            jsr         tl_space
            jsr         field
            lda         #'='
            jsr         tl_putc
            jsr         field
            jsr         tl_nl
            bra         @token
@open:
            lda         #'<'
            jsr         tl_putc
            jsr         next
            pha
            jsr         next                                ; (Its end: tried below)
            jsr         next
            jsr         next
            pla
            cmp         #TAG_NAME
            beq         @named
            tax
            LDR         rd_t, rd_tags
@skip:
            ldy         #1
            dex
            beq         @name
:
            lda         (rd_t),y
            beq         :+
            iny
            bra         :-
:
            tya
            sec
            adc         rd_t
            sta         rd_t
            bcc         @skip
            inc         rd_t + 1
            bra         @skip
@name:
            lda         (rd_t),y
            beq         @named2
            jsr         tl_putc
            iny
            bra         @name
@named:
            jsr         field
@named2:
            jsr         tl_nl
            jmp         @token

; A name or a value, to its T_END
field:
            jsr         next
            cmp         #T_END
            beq         @rts
            cmp         #T_LIT
            bne         :+
            jsr         next
            sec
            sbc         #$40
:
            jsr         esc
            bra         field
@rts:
            rts

; The next byte of the tokens
next:
            lda         (dp)
            inc         dp
            bne         @rts
            inc         dp + 1
            ldx         dp + 1
            cpx         #$A0
            bcc         @rts
            pha
            ldx         dbank
            inx
            jsr         bank
            pla
@rts:
            cmp         #0
            rts
bank:
            stx         dbank
            lda         id_bank,x
            sta         $00
            stz         dp
            lda         #$80
            sta         dp + 1
            rts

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
timed:
            jsr         TICKS
            sta         start
            stx         start + 1
            lda         #10
            sta         times
@again:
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
            pha
            jsr         idml_read
            bcc         :+
            LDR         r0, id_msg
            jsr         tl_warn
:
            pla
            jsr         CLOSE
            dec         times
            bne         @again
            jsr         TICKS
            sec
            sbc         start
            sta         tl_num
            txa
            sbc         start + 1
            sta         tl_num + 1
            LDR         r0, s_ticks
            jsr         say
            lda         id_cur
            inc
            sta         tl_num
            stz         tl_num + 1
            LDR         r0, s_banks
            jsr         say
            LDR         r0, s_end
            jsr         tl_puts
            lda         rd_out + 1
            jsr         hex
            lda         rd_out
            jsr         hex
            jsr         tl_nl
            jmp         tl_end
say:
            stz         tl_num + 2
            stz         tl_num + 3
            jsr         tl_puts
            lda         #1
            jmp         tl_dec

.rodata
s_head:     .byte       "== ", 0
s_ticks:    .byte       "ticks ", 0
s_banks:    .byte       " banks ", 0
s_end:      .byte       " end ", 0
tl_name:    .byte       "t_idml", 0
tl_flagset: .byte       "t", 0
tl_usage:   .byte       "t_idml PREFIX | -t FILE", 0

.include "toollib.s"
