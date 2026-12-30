; ****************************************************************************
; asm.s - HyForth's assembler words (/lib/forth/asm.fl: lib asm): code and ;code, each with its lines to end-code
; (Forth 2012's Programming-Tools names), in as's language (ca65's), assembled by the asm library (its TEXT: the
; assembler the as program and BASIC's ASM blocks are) into a word's code, laid where a colon definition's goes: a
; code bank (the dictionary with code-banks off), its xt a stub as a colon definition's is.
;   A line is ca65's: an instruction, a label (name:, @name:, :), a constant (name = 5), a directive (.byte ...); a
; comment after ; or \.  The labels are the word's own (each code word is a source of its own).  A Forth word is
; named in braces, {name}, as an operand or in one (lda {best}+1, .word {cand}): a constant or a literal its
; number; a CREATEd word or a variable its body's address; a value (2value) its cell's; any other word its xt (jsr
; {dup} calls it); but as the whole operand of a jsr or jmp, a word whose code is in the same code bank as this one
; its code's address (no stub: as a colon definition calls one).  A name that isn't a word: THROW -13.
;   The code: the data stack's low bytes at dlo,x ($22,x), its high bytes at dhi,x ($42,x), the top at .X (dex
; pushes, inx pops); .X kept but for that; w ($62/$63) to tmp3 ($6C/$6D) scratch, free inside a word (a Forth word
; it calls may change them); r0-r15 too (a system call changes them); $7B-$7F the program's own (forth never uses
; them); the 65C02's stack the return stack; its code's bank is at $8000 while it runs (so it can't select another).
; An rts is laid after its last line (so code that runs off its end returns).  ;code in a defining word: its
; children's code, run with their body's address pushed (DOES>'s way).
;   The library keeps a RAM bank for the lines (each its number, its text with the braces' names put as numbers,
; zero-terminated), which TEXT reads; TEXT keeps forth's RAM in ASM_RAM ($5000-$7DFF, where the dictionary may be)
; while it runs and puts it back.  An error in a line: THROW -2, "line N: what" (the assembler's), after the file and
; line end-code was on.

.include "forthlib.inc"
.include "asmlib.inc"

LINE_OUT        = 250           ; A line's text, at most (TEXT's)
SRC_ROOM        = BANK_WINDOW + BANK_SIZE - LINE_OUT - 6 ; A line starts below this (its number, text, 0 and the end fit)

.bss
asm_mod:    .res        1                                   ; The asm library's module (its paged ROM bank)
src_bank:   .res        1                                   ; The lines' bank ...
src_at:     .res        2                                   ;   where the next goes
cw_bank:    .res        1                                   ; The bank selected as code began (put back)
li_len:     .res        1                                   ; A line: its text's length (from p1) ...
li_in:      .res        1                                   ;   the next character's index ...
li_out:     .res        1                                   ;   the text made so far (wbuf's) ...
li_q:       .res        1                                   ;   the quote it's in (0: none) ...
li_end:     .res        1                                   ;   the index end-code starts at (li_len: none) ...
li_name:    .res        1                                   ;   a {name}'s start ...
li_found:   .res        1                                   ;   and 1 if it had end-code
img_bank:   .res        1                                   ; The code made: its bank ...
img_len:    .res        2                                   ;   its bytes' length ...
img_zero:   .res        2                                   ;   and the zeros after them (its .bss)
xt_stub:    .res        1                                   ; (xt_value's: <> 0, the word's code is in a code bank: the
                                                            ;   bank)
ai_info:    .res        ME_SIZE                             ; (MODINFO's ...
ai_idx:     .res        1                                   ;   and its entry)
.code

; Its start: the asm library found (MODINFO: the module "asm"), else THROW -21 (unsupported); the lines' bank
lib_init:
            stz         ai_idx
@find:
            LDR         r0, ai_info
            lda         ai_idx
            stx         xsave
            jsr         MODINFO
            ldx         xsave
            bcs         @none
            inc         ai_idx
            lda         ai_info + ME_TYPE
            cmp         #HT_LIBRARY
            bne         @find
            ldy         #0
:
            lda         s_asm,y
            cmp         ai_info + ME_NAME,y
            bne         @find
            iny
            cmp         #0
            bne         :-
            lda         ai_info + ME_BANK
            sta         asm_mod
            lda         #1
            stx         xsave
            jsr         BANKS_ALLOC
            ldx         xsave
            bcs         @none
            sta         src_bank
            rts
@none:
            lda         #<-21
            jmp         throw_a
s_asm:      .byte       "asm", 0

            HEADER      "code", 0
code:                                                       ; ( "name" -- ): a code word, its lines to end-code
            lda         #F_HIDDEN
            jsr         make_hdr
            jsr         code_begin
            jsr         skip_paren
            bra         cw_body

; A ( comment after code's name (its stack's) skipped, as ( does.  Keeps .X
skip_paren:
            jsr         src_rest
            lda         tmp + 1
            bne         @no
            ldy         #0
:
            cpy         tmp
            bcs         @no
            lda         (w),y
            cmp         #' '
            bne         :+
            iny
            bra         :-
:
            cmp         #'('
            bne         @no
            iny
            cpy         tmp
            bcs         :+
            lda         (w),y
            cmp         #' ' + 1
            bcs         @no
:
            tya
            clc
            adc         to_in
            sta         to_in
            bcc         :+
            inc         to_in + 1
:
            jmp         paren
@no:
            rts

            HEADERC     ";code", F_IMMEDIATE
semicode:                                                   ; In a defining word: its children's code, its lines to
            jsr         does                                ;   end-code (DOES>'s, the body pushed)
            bra         cw_body

            HEADER      "end-code", 0
endcode:                                                    ; (code's and ;code's end: alone, THROW -22)
            lda         #<-22
            jmp         throw_a

; The lines to end-code: the rest of this one, then those after it (the shell's second prompt before each, at the
; console), each made a line of the source in the lines' bank; then assembled, and laid at HERE; then ;'s end
cw_body:
            lda         #$FF                                ; (Compiling, meanwhile: the second prompt)
            sta         state
            sta         state + 1
            lda         #<BANK_WINDOW
            sta         src_at
            lda         #>BANK_WINDOW
            sta         src_at + 1
            jsr         cw_line
            bcs         cw_end
@more:
            lda         interactive
            beq         :+
            jsr         shell_prompt
:
            jsr         cw_refill
            bcs         @eof
            jsr         cw_line
            bcc         @more
            bra         cw_end
@eof:
            LDR         w, s_noend
            bra         cw_fail
s_noend:    .byte       S_NOEND_LEN, "end-code missing"
S_NOEND_LEN = * - s_noend - 1

; THROW -2, the counted string at w its message
cw_fail:
            lda         w
            sta         abort_msg
            lda         w + 1
            sta         abort_msg + 1
            lda         #<-2
            jmp         throw_a

; The source's next line (REFILL's: a block's next block, stdin's or a file's next line; a string has none).  OUT:
; C = 1 at its end
cw_refill:
            lda         src_blk
            ora         src_blk + 1
            beq         @src
            inc         src_blk
            bne         :+
            inc         src_blk + 1
:
            stz         to_in
            stz         to_in + 1
            lda         #0
            jmp         blk_call
@src:
            lda         src_id + 1
            bmi         @none
            jmp         refill_src
@none:
            sec
            rts

; The end: the source assembled, origin HERE, and its code laid there (the image's bytes, its .bss's zeros); then
; ;'s rts and end.  An error: its message
cw_end:
            lda         src_at                              ; The source's end ($FFFF)
            sta         p2
            lda         src_at + 1
            sta         p2 + 1
            lda         src_bank
            ldy         RAM_BANK
            sta         RAM_BANK
            lda         #$FF
            sta         (p2)
            phy
            ldy         #1
            sta         (p2),y
            ply
            sty         RAM_BANK
            LDR         r0, BANK_WINDOW                     ; TEXT: the source, its bank; the origin; the message's
            lda         src_bank                            ;   buffer (wbuf: forth's, below ASM_RAM); what's kept of
            sta         r1                                  ;   ASM_RAM: the dictionary's (to its HERE, or all of it
            stz         r1 + 1                              ;   with a heap)
            lda         here
            sta         r2
            lda         here + 1
            sta         r2 + 1
            LDR         r3, wbuf
            lda         #$FF
            sta         r4
            sta         r4 + 1
            lda         heap_lo + 1
            cmp         #>DICT_END
            bcc         @call
            lda         here
            ldy         here + 1
            bit         cmode
            bpl         :+
            lda         dhere
            ldy         dhere + 1
:
            sta         r4
            sty         r4 + 1
@call:
            stx         xsave
            ASMCALL     ASM_TEXT
            ldx         xsave
            bcc         :+
            jmp         cw_asmerr
:
            sta         img_bank
            lda         r4
            sta         img_len
            lda         r4 + 1
            sta         img_len + 1
            sec                                             ; (Its .bss: what's past its bytes to its BSS's end)
            lda         r5
            sbc         r2
            sta         tmp
            lda         r5 + 1
            sbc         r2 + 1
            sta         tmp + 1
            sec
            lda         tmp
            sbc         img_len
            sta         img_zero
            lda         tmp + 1
            sbc         img_len + 1
            sta         img_zero + 1
            bcs         :+
            stz         img_zero
            stz         img_zero + 1
:
            clc                                             ; Room for it and the rts: the last byte's page below
            lda         here                                ;   the bank's end, or the heap's page
            adc         img_len
            sta         tmp
            lda         here + 1
            adc         img_len + 1
            sta         tmp + 1
            clc
            lda         tmp
            adc         img_zero
            lda         tmp + 1
            adc         img_zero + 1
            bcs         @full
            ldy         #>(BANK_WINDOW + BANK_SIZE)
            bit         cmode
            bmi         :+
            ldy         heap_lo + 1
:
            sty         tmp
            cmp         tmp
            bcc         @lay
@full:
            jsr         img_free
            lda         #<-8
            jmp         throw_a
@lay:
            lda         RAM_BANK
            sta         cw_bank
            LDR         p2, BANK_WINDOW
@byte:
            lda         img_len
            ora         img_len + 1
            beq         @zeros
            lda         img_bank
            sta         RAM_BANK
            lda         (p2)
            jsr         ccomma_a
            inc         p2
            bne         :+
            inc         p2 + 1
:
            lda         img_len
            bne         :+
            dec         img_len + 1
:
            dec         img_len
            bra         @byte
@zeros:
            lda         img_zero
            ora         img_zero + 1
            beq         @laid
            lda         #0
            jsr         ccomma_a
            lda         img_zero
            bne         :+
            dec         img_zero + 1
:
            dec         img_zero
            bra         @zeros
@laid:
            lda         cw_bank
            sta         RAM_BANK
            jsr         img_free
            jmp         semicolon

; The image's bank given back
img_free:
            lda         img_bank
            stx         xsave
            ldx         #1
            jsr         BANKS_FREE
            ldx         xsave
            rts

; The assembler's message (wbuf: ":12: what", its name "") as a counted string at wbuf, "line 12: what", THROWn
cw_asmerr:
            ldy         #0                                  ; Its length
:
            lda         wbuf,y
            beq         :+
            iny
            bne         :-
:
            sty         tmp                                 ; (tmp: its length; tmp + 1: 1 if it starts with ":")
            stz         tmp + 1
            lda         wbuf
            cmp         #':'
            bne         :+
            inc         tmp + 1
:
            lda         #1                                  ; Moved up past its count (and "line ", in the ":"'s
            ldy         tmp + 1                             ;   place: 5)
            beq         :+
            lda         #5
:
            sta         tmp2 + 1
            ldy         tmp
@move:
            cpy         tmp + 1
            beq         @moved
            dey
            sty         tmp2
            lda         wbuf,y
            pha
            tya
            clc
            adc         tmp2 + 1
            tay
            pla
            sta         wbuf,y
            ldy         tmp2
            bra         @move
@moved:
            lda         tmp                                 ; Its count: as long, or 4 more with "line "
            ldy         tmp + 1
            beq         @count
            ldy         #5
:
            lda         s_lineof - 1,y
            sta         wbuf,y
            dey
            bne         :-
            lda         tmp
            clc
            adc         #4
@count:
            sta         wbuf
            LDR         w, wbuf
            jmp         cw_fail
s_lineof:     .byte       "line "

; ---- A line: the source's from >IN; end-code in it ends the lines (>IN past it).  Its text (up to end-code) made a
; line of the source, unless it's blank.  OUT: C = 1 if it had end-code
cw_line:
            jsr         src_rest                            ; p1, li_len: the text; >IN past it
            lda         w
            sta         p1
            lda         w + 1
            sta         p1 + 1
            lda         tmp + 1
            beq         :+
            lda         #255
            sta         tmp
:
            lda         tmp
            sta         li_len
            jsr         find_end
            lda         li_end                              ; >IN past end-code (8 characters), or the line
            cmp         li_len
            beq         @all
            clc
            adc         #8
            bra         @in
@all:
            lda         src_len
            sec
            sbc         to_in
@in:
            clc
            adc         to_in
            sta         to_in
            bcc         :+
            inc         to_in + 1
:
            stz         li_found                            ; (end-code: li_found 1)
            lda         li_end
            cmp         li_len
            beq         :+
            inc         li_found
:
            sta         li_len
            jsr         rewrite
            lda         li_out                              ; (Blank: not made a line)
            beq         @done
            lda         src_at + 1                          ; Room for it?
            cmp         #>SRC_ROOM
            bcc         @room
            bne         @long
            lda         src_at
            cmp         #<SRC_ROOM
            bcc         @room
@long:
            LDR         w, s_long
            jmp         cw_fail
@room:
            lda         src_at                              ; Its number, its text, its 0
            sta         p2
            lda         src_at + 1
            sta         p2 + 1
            lda         RAM_BANK
            pha
            lda         src_bank
            sta         RAM_BANK
            lda         src_line
            sta         (p2)
            ldy         #1
            lda         src_line + 1
            sta         (p2),y
            ldy         #0
:
            cpy         li_out
            beq         :+
            lda         wbuf,y
            iny
            iny
            sta         (p2),y
            dey
            bra         :-
:
            iny
            iny
            lda         #0
            sta         (p2),y
            pla
            sta         RAM_BANK
            tya
            sec
            adc         src_at
            sta         src_at
            bcc         @done
            inc         src_at + 1
@done:
            lda         li_found                            ; (C = 1: end-code)
            lsr
            rts
s_long:     .byte       S_LONG_LEN, "code too long"
S_LONG_LEN = * - s_long - 1

; li_end = where end-code is in the text (a word of its own, in either case, outside quotes and before a comment);
; li_len if it isn't.  Keeps .X
find_end:
            ldy         #0
            stz         li_q
@ch:
            sty         li_end
            cpy         li_len
            bcs         @done
            lda         (p1),y
            ldy         li_q                                ; (In quotes: to the same quote)
            beq         @out
            cmp         li_q
            bne         @next
            stz         li_q
            bra         @next
@out:
            cmp         #'"'
            beq         @quote
            cmp         #$27
            beq         @quote
            cmp         #';'
            beq         @none
            cmp         #$5C
            bne         :+
            jsr         blank_next
            bcs         @none
:
            ldy         li_end                              ; (A word's start: the line's, or after a blank)
            beq         @word
            dey
            lda         (p1),y
            cmp         #' ' + 1
            bcs         @next
@word:
            ldy         li_end                              ; end-code, then a blank or the end?
            stx         xsave                               ; (.X: s_endcode's index meanwhile)
            ldx         #0
@cmp:
            cpy         li_len
            bcs         @not
            lda         (p1),y
            ora         #$20
            cmp         s_endcode,x
            bne         @not
            iny
            inx
            cpx         #8
            bne         @cmp
            ldx         xsave
            cpy         li_len
            beq         @done
            lda         (p1),y
            cmp         #' ' + 1
            bcc         @done
            bra         @next
@not:
            ldx         xsave
            bra         @next
@quote:
            sta         li_q
@next:
            ldy         li_end
            iny
            bra         @ch
@none:
            lda         li_len
            sta         li_end
@done:
            rts
s_endcode:  .byte       "end-code"

; C = 1 if the character after li_end's (a \) is a blank, or the text's end
blank_next:
            ldy         li_end
            iny
            cpy         li_len
            bcs         @yes
            lda         (p1),y
            cmp         #' ' + 1
            bcc         @yes
            clc
            rts
@yes:
            sec
            rts

; The text (p1, li_len characters) made a line of the source, in wbuf (li_out characters): its comment left out,
; each {name} its number ($hhhh); a blank line (or a comment alone): li_out 0.  Too long: THROW -18
rewrite:
            stz         li_in
            stz         li_out
            stz         li_q
@ch:
            ldy         li_in
            cpy         li_len
            bcc         :+
            jmp         @end
:
            lda         (p1),y
            inc         li_in
            ldy         li_q
            beq         @out
            cmp         li_q
            bne         @put
            stz         li_q
            bra         @put
@out:
            cmp         #'"'
            beq         @quote
            cmp         #$27
            beq         @quote
            cmp         #';'
            beq         @end
            cmp         #$5C
            bne         :+
            ldy         li_in
            dey
            sty         li_end
            jsr         blank_next
            bcs         @end
            lda         #$5C
            bra         @put
:
            cmp         #'{'
            beq         @name
            cmp         #9
            bne         @put
            lda         #' '
            bra         @put
@quote:
            sta         li_q
@put:
            jsr         put_a
            bra         @ch
@name:
            jsr         brace
            bra         @ch
@end:
            ldy         li_out                              ; Blanks at the end left out; none but blanks: 0
:
            cpy         #0
            beq         :+
            lda         wbuf - 1,y
            cmp         #' '
            bne         :+
            dey
            bra         :-
:
            sty         li_out
            rts

; .A to the text made.  Keeps .X
put_a:
            ldy         li_out
            cpy         #LINE_OUT
            bcs         @long
            sta         wbuf,y
            inc         li_out
            rts
@long:
            lda         #<-18
            jmp         throw_a

; A {name} (li_in past its {): the word found, its number put as $hhhh.  None: THROW -13; no }: THROW -2
brace:
            ldy         li_in                               ; Its name: past blanks, to the }, less blanks
:
            cpy         li_len
            bcs         @open0
            lda         (p1),y
            cmp         #' '
            bne         :+
            iny
            bra         :-
:
            sty         li_name
:
            cpy         li_len
            bcs         @open0
            lda         (p1),y
            cmp         #'}'
            beq         :+
            iny
            bra         :-
:
            phy                                             ; (The } 's index)
:
            cpy         li_name
            beq         :+
            dey
            lda         (p1),y
            cmp         #' '
            beq         :-
            iny
:
            tya                                             ; ( c-addr u ) of the name
            sec
            sbc         li_name
            beq         @empty
            pha
            clc
            lda         p1
            adc         li_name
            ldy         p1 + 1
            bcc         :+
            iny
:
            PUSHAY
            pla
            ldy         #0
            PUSHAY
            pla                                             ; (Past the })
            inc
            sta         li_in
            jsr         find_name
            bcc         :+
            jmp         throw_undef
:
            inx
            inx
            bra         @found
@open0:
            jmp         @open
@found:
            jsr         hdr_xt                              ; w2: its xt
            jsr         xt_value                            ; tmp3: its number
            lda         xt_stub                             ; A word in this code's bank, the whole operand of a
            beq         @put                                ;   jsr or jmp: its code's address
            cmp         cbank
            bne         @put
            bit         cmode
            bpl         @put
            jsr         jsr_only
            bcs         @put
            ldy         #4
            lda         (w2),y
            sta         tmp3
            iny
            lda         (w2),y
            sta         tmp3 + 1
@put:
            lda         #'$'
            jsr         put_a
            lda         tmp3 + 1
            jsr         put_hex
            lda         tmp3
            jmp         put_hex
@open:
            LDR         w, s_open
            jmp         cw_fail
@empty:
            pla
            lda         #<-16
            jmp         throw_a
s_open:     .byte       S_OPEN_LEN, "} missing"
S_OPEN_LEN = * - s_open - 1

; .A as two hex digits, to the text made
put_hex:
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
            adc         #'A' - 10 - 1
            jmp         put_a
:
            adc         #'0'
            jmp         put_a

; Is the {name} (li_in past it) the whole operand of a jsr or jmp: the text made ends in jsr or jmp (and blanks),
; with a blank, a : or nothing before it, and nothing but blanks (or a comment) after it?  OUT: C = 0 yes
jsr_only:
            ldy         li_in                               ; After it
:
            cpy         li_len
            bcs         @before
            lda         (p1),y
            iny
            cmp         #' '
            beq         :-
            cmp         #';'
            beq         @before
            cmp         #$5C
            bne         @no
@before:
            ldy         li_out                              ; Before it: blanks, then jsr or jmp
:
            cpy         #3
            bcc         @no
            lda         wbuf - 1,y
            cmp         #' '
            bne         :+
            dey
            bra         :-
:
            lda         wbuf - 3,y
            ora         #$20
            cmp         #'j'
            bne         @no
            lda         wbuf - 2,y
            ora         #$20
            cmp         #'s'
            beq         :+
            cmp         #'m'
            bne         @no
            lda         wbuf - 1,y
            ora         #$20
            cmp         #'p'
            bne         @no
            bra         @start
:
            lda         wbuf - 1,y
            ora         #$20
            cmp         #'r'
            bne         @no
@start:
            cpy         #3                                  ; (jsr or jmp a word of its own)
            beq         @yes
            lda         wbuf - 4,y
            cmp         #' '
            beq         @yes
            cmp         #':'
            bne         @no
@yes:
            clc
            rts
@no:
            sec
            rts

; tmp3 = the number a {name} stands for, the word whose xt is w2: a literal's (a constant's: its code a literal and
; rts), a CREATEd word's (a variable's) or a value's body (its code jsr dovar, dovalue or do2value: the address after
; it), else the xt.  xt_stub = the bank of a word whose code is in a code bank (its xt a stub: jsr far_enter, the
; bank, the code's address), else 0
xt_value:
            stz         xt_stub
            lda         w2
            sta         tmp3
            lda         w2 + 1
            sta         tmp3 + 1
            lda         (w2)
            cmp         #OP_DEX
            beq         @lit
            cmp         #JSR_OP
            bne         @done
            ldy         #1                                  ; jsr: to what (tmp)?
            lda         (w2),y
            sta         tmp
            iny
            lda         (w2),y
            sta         tmp + 1
            lda         tmp
            cmp         #<far_enter
            bne         @body0
            lda         tmp + 1
            cmp         #>far_enter
            bne         @body0
            ldy         #3                                  ; (A stub: its bank)
            lda         (w2),y
            sta         xt_stub
            rts
@body0:
            ldy         #0
@body:
            lda         tmp
            cmp         bodies,y
            bne         :+
            lda         tmp + 1
            cmp         bodies + 1,y
            beq         @isbody
:
            iny
            iny
            cpy         #BODIES_LEN
            bne         @body
            rts
@isbody:
            clc
            lda         w2
            adc         #3
            sta         tmp3
            lda         w2 + 1
            adc         #0
            sta         tmp3 + 1
@done:
            rts
@lit:
            ldy         #9                                  ; dex, lda #lo, sta dlo,x, lda #hi, sta dhi,x, rts?
@lc:
            cpy         #6                                  ; (6 and 2: the number's bytes)
            beq         @skip
            cpy         #2
            beq         @skip
            lda         (w2),y
            cmp         lit_code,y
            bne         @done
@skip:
            dey
            bpl         @lc
            ldy         #2
            lda         (w2),y
            sta         tmp3
            ldy         #6
            lda         (w2),y
            sta         tmp3 + 1
            rts

lit_code:   .byte       OP_DEX, OP_LDA_IMM, 0, OP_STA_ZPX, dlo, OP_LDA_IMM, 0, OP_STA_ZPX, dhi, RTS_OP
bodies:     .word       dovar, dovalue, do2value
BODIES_LEN  = * - bodies
