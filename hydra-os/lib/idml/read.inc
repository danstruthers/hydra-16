; ****************************************************************************
; read.inc - IDML's reader (docs/design/idml.md): a document's text, from an open file, into RAM banks of the task's as
; tokens, in the document's order, in one pass.  It reads what danlang's lib/idml.dl does (idml-read), and gives the
; same elements, paragraphs and errors (tests/idml).  After idml.inc and common.inc.  The text isn't kept, and has no longest.
;   idml_read   .A = an fd, at the document's start.  OUT: C = 0, the document in id_bank's banks (id_banks of them,
;               BANKS_ALLOC's, kept for the next document; rd_out and id_cur where it ends); or C = 1, .A = E_INVAL,
;               the document wrong: id_msg says it ("line 2: ~p{ isn't closed"); or a call's error (E_NOMEM: no bank
;               left)
; The tokens, from $8000 of the first bank, each bank's $9FFF followed by the next's $8000:
;   8-255               a character of text (CR LF is LF)
;   T_LIT, c + $40      a character under 8
;   T_OPEN, tag, end    an element's start: tag its name's number (TAG_*), or TAG_NAME, its name after end, to a T_END;
;                       end, 3 bytes, where it's over, past its T_CLOSE: the bank (id_bank's index) and the address.
;                       T_OPEN, tag and end are always in one bank
;   T_ATTR, name, T_END, value, T_END      an attribute of the element just begun
;   T_CLOSE             an element's end
;   T_BANK              the rest of the bank isn't used: on in the next (it may be the bank's last byte itself)
;   T_DONE              the document's end
; How: a level for each element open (lv_*, LEVELS at most: past that, the error "nested too deep"), kept on a stack of
; its own.  In a holder (a document, a list ...) loose text is made paragraphs as it comes: one's begun at the first
; character that isn't a space, and what's to be left out of its end (its spaces, or a line that turned out to have
; nothing in it) is taken back from the tokens.

.pushseg
; ---- What a character is, in text
CK_WORD     = 0                                             ; (Text)
CK_CTRL     = 2                                             ; Under 8 (or the chunk's end)
CK_SPACE    = 4
CK_LINE     = 6
CK_ODD      = 8                                             ; \v \f \r: a space to a line with nothing in it, no other way
CK_OPEN     = 10
CK_CLOSE    = 12
CK_TILDE    = 14

.segment "RODATA"
rd_kind:
.repeat 256, i
.if i < 8
            .byte       CK_CTRL
.elseif i = ' ' || i = 9
            .byte       CK_SPACE
.elseif i = 10
            .byte       CK_LINE
.elseif i = 11 || i = 12 || i = 13
            .byte       CK_ODD
.elseif i = '{'
            .byte       CK_OPEN
.elseif i = '}'
            .byte       CK_CLOSE
.elseif i = '~'
            .byte       CK_TILDE
.else
            .byte       CK_WORD
.endif
.endrepeat
rd_do:      .addr       ct_word, ct_ctrl, ct_space, ct_newline, ct_odd, ct_brace, ct_end, ct_tilde

; What's wrong, in words
rs_line:    .byte       "line ", 0
rs_is:      .byte       ": ~", 0
rs_unclosed: .byte      " isn't closed", 0
rs_attr:    .byte       "'s attribute '", 0
rs_noname:  .byte       "' isn't a name", 0
rs_deep:    .byte       " is nested too deep", 0

.code
; ---- The file
; The next byte on, past the one at rd_in.  Keeps .A, .X, .Y
.macro RD_NEXT
            inc         rd_in
            bne         * + 4                               ; (No label: a cheap one's scope would end)
            inc         rd_in + 1
.endmacro

; The next character: .A, taken, and C = 0; or C = 1, the end.  Keeps .X, .Y
rd_get:
            lda         (rd_in)
            beq         @zero
@have:
            RD_NEXT
            cmp         #LF
            beq         @line
            clc
            rts
@line:
            inc         rd_line
            bne         :+
            inc         rd_line + 1
:
            clc
            rts
@zero:
            jsr         rd_fill
            bcc         @have
            rts

; ... seen, not taken: .A, or C = 1, the end.  Keeps .X, .Y
rd_peek:
            lda         (rd_in)
            beq         rd_fill
            clc
            rts

; At a 0: C = 0, it's the document's own (or there's more now), .A the character at rd_in; C = 1, the end.  Keeps .X, .Y
rd_fill:
            lda         rd_in
            cmp         rd_end
            bne         @own
            lda         rd_in + 1
            cmp         rd_end + 1
            bne         @own
            phx
            phy
            jsr         rd_more
            ply
            plx
            lda         (rd_in)
            rts
@own:
            lda         #0
            clc
            rts

; Another chunk, its CR LFs made LFs.  OUT: C = 1, there's no more
rd_more:
            LDR         rd_in, rd_chunk
            LDR         r0, rd_chunk
            lda         rd_crlast                           ; (A CR the last one ended with is its first)
            beq         :+
            lda         #CR
            sta         rd_chunk
            LDR         r0, rd_chunk + 1
:
            LDR         r1, CHUNK
            lda         rd_fd
            jsr         READ
            bcc         :+
            jmp         rd_fail
:
            sta         rd_end
            stx         rd_end + 1
            ora         rd_end + 1
            bne         @some
            lda         rd_crlast                           ; (No more: but that CR)
            stz         rd_crlast
            beq         :+
            lda         #<(rd_chunk + 1)
            ldx         #>(rd_chunk + 1)
            jmp         rd_ends
:
            lda         #<rd_chunk
            ldx         #>rd_chunk
            jsr         rd_ends
            sec
            rts
@some:
            clc                                             ; (Its end)
            lda         rd_end
            adc         #<rd_chunk
            sta         rd_t
            lda         rd_end + 1
            adc         #>rd_chunk
            sta         rd_t + 1
            lda         rd_crlast
            beq         :+
            stz         rd_crlast
            inc         rd_t
            bne         :+
            inc         rd_t + 1
:
            lda         rd_t                                ; (A CR last: with the next)
            bne         :+
            dec         rd_t + 1
:
            dec         rd_t
            lda         (rd_t)
            cmp         #CR
            bne         :+
            inc         rd_crlast
            bra         @ends
:
            inc         rd_t
            bne         @ends
            inc         rd_t + 1
@ends:
            lda         rd_t
            ldx         rd_t + 1
            jsr         rd_ends
            lda         rd_in                               ; (That CR alone: on)
            cmp         rd_end
            bne         :+
            lda         rd_in + 1
            cmp         rd_end + 1
            bne         * + 5
            jmp         rd_more
:
            ldx         #0                                  ; Is there a CR in it?
            ldy         #0
            LDR         rd_t, rd_chunk
@look:
            lda         (rd_t),y
            beq         @zero
            cmp         #CR
            beq         @cr
@on:
            iny
            bne         @look
            inc         rd_t + 1
            bra         @look
@zero:
            tya                                             ; (Its end, or a 0 of its own?)
            clc
            adc         rd_t
            tax
            lda         rd_t + 1
            adc         #0
            cpx         rd_end
            bne         @nul
            cmp         rd_end + 1
            bne         @nul
            clc
            rts
@nul:
            lda         #0
            bra         @on
@cr:
            tya                                             ; The rest moved down, without them
            clc
            adc         rd_t
            sta         rd_t
            sta         r0
            lda         rd_t + 1
            adc         #0
            sta         rd_t + 1
            sta         r0 + 1
            ldy         #1
@move:
            lda         rd_t
            cmp         rd_end
            bne         :+
            lda         rd_t + 1
            cmp         rd_end + 1
            beq         @moved
:
            lda         (rd_t)
            cmp         #CR
            bne         :+
            lda         (rd_t),y                            ; (The last isn't one: there's a next)
            cmp         #LF
            beq         @skip
            lda         #CR
:
            sta         (r0)
            inc         r0
            bne         @skip
            inc         r0 + 1
@skip:
            inc         rd_t
            bne         @move
            inc         rd_t + 1
            bra         @move
@moved:
            lda         r0
            ldx         r0 + 1
; The chunk's end is .A/.X: a 0 there.  OUT: C = 0
rd_ends:
            sta         rd_end
            stx         rd_end + 1
            sta         r0
            stx         r0 + 1
            lda         #0
            sta         (r0)
            clc
            rts

; ---- The tokens
; .A a token's byte, or a character of 8 or more.  Keeps .A, .X, .Y
rd_put:
            sta         (rd_out)
            inc         rd_out
            beq         :+
            rts
:
            inc         rd_out + 1
            pha
            lda         rd_out + 1
            cmp         #$A0
            bcs         :+
            pla
            rts
:
            phx
            phy
            jsr         rd_bank
            ply
            plx
            pla
            rts

; .A any character.  Keeps .X, .Y
rd_putc:
            cmp         #8
            bcs         rd_put
            pha
            lda         #T_LIT
            jsr         rd_put
            pla
            clc
            adc         #$40
            bra         rd_put

; The next bank, one more taken if it has to be
rd_bank:
            ldx         id_cur
            inx
            cpx         id_banks
            bcc         @have
            cpx         #ID_BANKS
            lda         #E_NOMEM
            bcs         @fail
            lda         #1
            jsr         BANKS_ALLOC
            bcs         @fail
            ldx         id_banks
            sta         id_bank,x
            inc         id_banks
@have:
            stx         id_cur
            lda         id_bank,x
            sta         $00
            stz         rd_out
            lda         #$80
            sta         rd_out + 1
            rts
@fail:
            jmp         rd_fail

; Where rd_out is, into a place's 3 bytes; and back there
.macro RD_MARK place
            lda         id_cur
            sta         place
            lda         rd_out
            sta         place + 1
            lda         rd_out + 1
            sta         place + 2
.endmacro
.macro RD_BACK place
            ldx         place
            stx         id_cur
            lda         id_bank,x
            sta         $00
            lda         place + 1
            sta         rd_out
            lda         place + 2
            sta         rd_out + 1
.endmacro

; Room in the bank for a T_OPEN whole
rd_room:
            lda         rd_out + 1
            cmp         #$9F
            bne         @rts
            lda         rd_out
            cmp         #<($A000 - OPEN_SIZE)
            bcc         @rts
            lda         #T_BANK
            sta         (rd_out)
            jmp         rd_bank
@rts:
            rts

; T_OPEN, the tag .A, and room for its end
rd_open:
            pha
            lda         #T_OPEN
            jsr         rd_put
            pla
            jsr         rd_put
            jsr         rd_put
            jsr         rd_put
            jmp         rd_put

; T_CLOSE, and its place put in the T_OPEN at the place .X (of zero page)
rd_close:
            lda         #T_CLOSE
            jsr         rd_put
            lda         1,x
            sta         rd_t
            lda         2,x
            sta         rd_t + 1
            ldy         0,x
            lda         id_bank,y
            sta         $00
            ldy         #2
            lda         id_cur
            sta         (rd_t),y
            iny
            lda         rd_out
            sta         (rd_t),y
            iny
            lda         rd_out + 1
            sta         (rd_t),y
            ldx         id_cur
            lda         id_bank,x
            sta         $00
            rts

; ---- Paragraphs, in a holder
; One's begun, unless one is; its text has something in it (rd_real) or only odd spaces so far
rd_real:
            lda         lv_para
            bne         :+
            jsr         rd_para
:
            stz         lv_state
            rts
rd_para:
            jsr         rd_room
            RD_MARK     lv_p
            lda         #TAG_P
            jsr         rd_open
            lda         #1
            sta         lv_para
            rts

; The one that's open is over: the spaces at its end taken back, or all of it if there's nothing in it.  (rd_unpara: its
; end is where rd_out is)
rd_endpara:
            lda         lv_para
            beq         rd_noend
            lda         lv_state
            lsr
            bcs         rd_nopara
            and         #ST_SPACE >> 1
            beq         rd_unpara
            RD_BACK     lv_last
rd_unpara:
            ldx         #lv_p
            jsr         rd_close
            bra         rd_noend
rd_nopara:
            RD_BACK     lv_p
rd_noend:
            stz         lv_para
            lda         #ST_NEW
            sta         lv_state
            rts

; ---- A document
idml_read:
            sta         rd_fd
            lda         rd_sbank
            bne         :+
            jsr         ib_onebank
            bcc         @bank
            rts
@bank:
            sta         rd_sbank
:
            tsx
            stx         rd_s
            stz         id_msg
            stz         rd_crlast
            LDR         rd_in, rd_chunk
            lda         #<rd_chunk
            ldx         #>rd_chunk
            jsr         rd_ends
            lda         #1
            sta         rd_line
            stz         rd_line + 1
            stz         rd_level
            LDR         rd_sp, $8000
            lda         #$FF                                ; (The bank before the first)
            sta         id_cur
            jsr         rd_bank
            ldx         #LV_SIZE - 1
:
            stz         lv,x
            dex
            bpl         :-
            lda         #ST_NEW
            sta         lv_state
            lda         #TG_HOLDER
            sta         lv_holder
            bra         content

; ---- Text and elements, a character at a time
ct_word:
            tya
            ldx         lv_state
            bne         ct_first
ct_put:
            sta         (rd_out)
            inc         rd_out
            beq         ct_page
ct_next:
            inc         rd_in
            beq         ct_inpage
content:
            lda         (rd_in)
            tay
            ldx         rd_kind,y
            beq         ct_word
            jmp         (rd_do,x)
ct_inpage:
            inc         rd_in + 1
            bra         content
ct_page:
            dec         rd_out                              ; (Put again, the long way)
            jsr         rd_put
            bra         ct_next
ct_first:
            jsr         ct_real
            bra         ct_put

; The holder's text has something in it, .A.  Keeps .A
ct_real:
            pha
            jsr         rd_real
            pla
            rts

; .A, a character of text that isn't a space
ct_char:
            ldx         lv_state
            beq         :+
            jsr         ct_real
:
            jmp         rd_putc

ct_ctrl:
            tya
            bne         @char
            jsr         rd_fill
            bcc         :+
            jmp         ct_eof
:
            tay                                             ; (The chunk's first; or the document's own 0)
            bne         content
@char:
            tya
            jsr         ct_char
            bra         ct_next

ct_space:
            lda         lv_holder
            beq         @put
            lda         lv_para                             ; (None at a paragraph's start)
            beq         ct_next
            lda         lv_state
            bit         #ST_SPACE
            bne         @put
            ora         #ST_SPACE
            sta         lv_state
            RD_MARK     lv_last
@put:
            tya
            jsr         rd_put
            bra         ct_next

ct_newline:
            inc         rd_line
            bne         :+
            inc         rd_line + 1
:
            lda         lv_holder
            beq         @put
            lda         lv_para
            beq         @new
            lda         lv_state
            bit         #ST_LINE
            bne         @blank
            bit         #ST_SPACE
            bne         :+
            RD_MARK     lv_last
:
            ldx         #2                                  ; (Its end, if the next line has nothing in it)
:
            lda         lv_last,x
            sta         lv_nl,x
            dex
            bpl         :-
            lda         lv_state
            ora         #ST_SPACE | ST_LINE
            sta         lv_state
@put:
            lda         #LF
            jsr         rd_put
@next:
            jmp         ct_next
@blank:                                                     ; (The line before had nothing in it: the paragraph's over)
            lsr
            bcs         @none
            RD_BACK     lv_nl
            jsr         rd_unpara
            bra         @new
@none:
            jsr         rd_nopara
@new:                                                       ; (None's open, at a line's start)
            lda         #ST_NEW | ST_LINE
            sta         lv_state
            bra         @next

ct_odd:
            tya
            jsr         ct_oddc
            jmp         ct_next
; An odd space, .A: it begins a paragraph, but it's nothing in one
ct_oddc:
            pha
            lda         lv_holder
            beq         @put
            lda         lv_para
            bne         :+
            jsr         rd_para                             ; (lv_state still says none's begun)
:
            lda         #ST_SPACE
            trb         lv_state
@put:
            pla
            jmp         rd_put

ct_brace:
            inc         lv_depth
            bne         :+
            inc         lv_depth + 1
:
            lda         #'{'
@char:
            jsr         ct_char
            jmp         ct_next
ct_end:
            lda         lv_depth
            ora         lv_depth + 1
            beq         @over
            lda         lv_depth
            bne         :+
            dec         lv_depth + 1
:
            dec         lv_depth
@text:
            lda         #'}'
            jsr         ct_char
            jmp         ct_next
@over:
            lda         rd_level                            ; (The document's own is text)
            beq         @text
            RD_NEXT
            jsr         level_end
            jmp         content

; The end: the document's, or an element isn't closed
ct_eof:
            lda         rd_level
            bne         @unclosed
            jsr         rd_endpara
            lda         #T_DONE
            sta         (rd_out)
            clc
            rts
@unclosed:
            lda         lv_line
            sta         rd_eline
            lda         lv_line + 1
            sta         rd_eline + 1
            jsr         level_name
            lda         #'{'
            jmp         rd_unclosed

; ---- ~: a character that would mean something, an element, or itself
ct_tilde:
            lda         rd_line
            sta         rd_eline
            lda         rd_line + 1
            sta         rd_eline + 1
            RD_NEXT
            jsr         rd_peek
            bcs         @alone
            cmp         #'~'
            beq         @itself
            cmp         #'{'
            beq         @itself
            cmp         #'}'
            beq         @itself
            stz         rd_nlen
@name:
            jsr         rd_peek
            bcs         @text
            jsr         rd_namec
            bcs         @after
            ldx         rd_nlen
            cpx         #NAME_MAX
            bcs         @text
            sta         rd_name,x
            inc         rd_nlen
            RD_NEXT
            bra         @name
@itself:
            RD_NEXT
            jsr         ct_char
            jmp         content
@after:
            cmp         #'('
            beq         @element
            cmp         #'{'
            beq         @element
@text:                                                      ; (Not one: the ~, and what there was of a name)
            lda         #'~'
            jsr         ct_char
            ldx         #0
:
            cpx         rd_nlen
            beq         @content
            lda         rd_name,x
            jsr         rd_put
            inx
            bra         :-
@alone:
            lda         #'~'
            jsr         ct_char
@content:
            jmp         content
@element:
            lda         rd_nlen
            beq         @text
            lda         rd_name
            cmp         #'A'                                ; (A letter first)
            bcc         @text
            jsr         element
            jmp         content

; .A a name's character: C = 0; or C = 1.  Keeps .A, .X, .Y
rd_namec:
            cmp         #'-'
            beq         @yes
            cmp         #'0'
            bcc         @no
            cmp         #'9' + 1
            bcc         @rts
            cmp         #'A'
            bcc         @no
            cmp         #'Z' + 1
            bcc         @rts
            cmp         #'a'
            bcc         @no
            cmp         #'z' + 1
@rts:
            rts
@no:
            sec
            rts
@yes:
            clc
            rts

; ---- An element: its name in rd_name, its ( or { next
element:
            ldx         rd_nlen
            stz         rd_name,x
:
            lda         rd_name - 1,x
            jsr         rd_lower
            sta         rd_name - 1,x
            dex
            bne         :-
            jsr         rd_findtag
            lda         lv_holder                           ; (In a holder: the paragraph over, or on with it)
            beq         @open
            lda         rd_flags
            lsr
            bcs         :+
            jsr         rd_real
            bra         @open
:
            jsr         rd_endpara
@open:
            jsr         rd_room
            RD_MARK     rd_epos
            lda         rd_tag
            jsr         rd_open
            lda         rd_tag
            cmp         #TAG_NAME
            bne         @attrs
            ldx         #0
:
            lda         rd_name,x
            beq         :+
            jsr         rd_put
            inx
            bra         :-
:
            lda         #T_END
            jsr         rd_put
@attrs:
            jsr         rd_peek                             ; (It's there)
            cmp         #'('
            bne         @content
            RD_NEXT
            jsr         attributes
            jsr         rd_peek
            bcs         @empty
            cmp         #'{'
            bne         @empty
@content:
            RD_NEXT
            lda         rd_flags
            and         #TG_CODE
            beq         level_new
            jsr         code
@empty:
            ldx         #2
:
            lda         rd_epos,x
            sta         rd_zpos,x
            dex
            bpl         :-
            ldx         #rd_zpos
            jmp         rd_close

; Its content: a level of its own
level_new:
            lda         rd_level
            cmp         #LEVELS
            bcc         :+
            jsr         msg_line
            LDR         rd_t, rs_deep
            jsr         msg_str
            jmp         rd_wrong
:
            inc         rd_level
            lda         rd_sbank
            sta         $00
            ldy         #LV_SIZE - 1
:
            lda         lv,y
            sta         (rd_sp),y
            dey
            bpl         :-
            clc
            lda         rd_sp
            adc         #LV_SIZE
            sta         rd_sp
            bcc         :+
            inc         rd_sp + 1
:
            ldx         id_cur
            lda         id_bank,x
            sta         $00
            lda         rd_flags
            and         #TG_HOLDER
            sta         lv_holder
            beq         :+
            lda         #ST_NEW
:
            sta         lv_state
            stz         lv_para
            stz         lv_depth
            stz         lv_depth + 1
            lda         rd_eline
            sta         lv_line
            lda         rd_eline + 1
            sta         lv_line + 1
            ldx         #2
:
            lda         rd_epos,x
            sta         lv_open,x
            dex
            bpl         :-
            rts

; It's over: on with the one it's in
level_end:
            jsr         rd_endpara
            ldx         #lv_open
            jsr         rd_close
            dec         rd_level
            sec
            lda         rd_sp
            sbc         #LV_SIZE
            sta         rd_sp
            bcs         :+
            dec         rd_sp + 1
:
            lda         rd_sbank
            sta         $00
            ldy         #LV_SIZE - 1
:
            lda         (rd_sp),y
            sta         lv,y
            dey
            bpl         :-
            ldx         id_cur
            lda         id_bank,x
            sta         $00
            rts

; ---- Attributes, from after the ( to past the )
attributes:
            stz         rd_kany
@attr:
            stz         rd_klen                             ; Its name, to one of : = , )
            stz         rd_kn
            stz         rd_kbad
@key:
            jsr         rd_get
            bcc         :+
@unclosed:
            lda         #'('
            jmp         rd_unclosed
:
            cmp         #':'
            beq         @valued
            cmp         #'='
            beq         @valued
            cmp         #','
            beq         @bare
            cmp         #')'
            beq         @bare
            jsr         rd_white
            bne         :+
            ldx         rd_kn                               ; (No spaces before it)
            beq         @key
            bra         @keep
:
            jsr         rd_lower
            jsr         @store
            lda         rd_kn
            sta         rd_klen
            bra         @key
@keep:
            jsr         @store
            bra         @key
@store:
            ldx         rd_kn
            cpx         #NAME_MAX
            bcs         :+
            sta         rd_key,x
            inc         rd_kn
            rts
:
            lda         #1
            sta         rd_kbad
            rts

@bare:
            pha
            jsr         @begin
            pla
            bra         @done
@valued:
            jsr         @begin
@lead:                                                      ; (The spaces before its value)
            jsr         rd_peek
            bcs         @unclosed
            jsr         rd_space3
            bne         :+
            jsr         rd_get
            bra         @lead
:
            cmp         #'"'
            bne         @plain
            RD_NEXT
            jsr         quoted
            bcs         @unclosed
            stx         rd_vany
@trail:
            jsr         rd_peek
            bcs         @unclosed
            jsr         rd_space3
            bne         :+
            jsr         rd_get
            bra         @trail
:
            jsr         rd_get
            bra         @done
@plain:
            jsr         plain
            bcc         * + 5
            jmp         @unclosed

; What ended it: .A
@done:
            sta         rd_c
            ldx         rd_klen
            bne         @named
            cmp         #')'                                ; (Nothing at all: no attributes)
            bne         @bad
            lda         rd_vany
            ora         rd_kany
            bne         @bad
            RD_BACK     rd_kpos
            rts
@named:
            lda         rd_kbad
            bne         @bad
            lda         rd_c
            cmp         #','
            beq         :+
            cmp         #')'
            bne         @bad
:
            lda         #T_END
            jsr         rd_put
            lda         #1
            sta         rd_kany
            lda         rd_c
            cmp         #','
            bne         :+
            jmp         @attr
:
            rts
@bad:
            jmp         rd_badattr

; T_ATTR and its name, for its value to follow
@begin:
            RD_MARK     rd_kpos
            stz         rd_vany
            ldx         #0                                  ; (Spaces in it: not a name)
@one:
            cpx         rd_klen
            bcs         :+
            lda         rd_key,x
            jsr         rd_namec
            inx
            bcc         @one
            lda         #1
            sta         rd_kbad
:
            lda         #T_ATTR
            jsr         rd_put
            ldx         #0
:
            cpx         rd_klen
            bcs         :+
            lda         rd_key,x
            jsr         rd_putc
            inx
            bra         :-
:
            lda         #T_END
            jmp         rd_put

; Z = 1: .A is a space, of any kind; rd_space3: a space, a tab or a new line.  Keep .A, .X, .Y
rd_white:
            cmp         #CR
            beq         rd_isspace
            cmp         #$0B
            beq         rd_isspace
            cmp         #$0C
            beq         rd_isspace
rd_space3:
            cmp         #' '
            beq         rd_isspace
            cmp         #TAB
            beq         rd_isspace
            cmp         #LF
rd_isspace:
            rts

; A value as it is, to a , or ), less the spaces round it.  OUT: .A = what ended it; C = 1: the end
plain:
            stz         rd_vsp
@char:
            jsr         rd_get
            bcs         @rts
            cmp         #','
            beq         @end
            cmp         #')'
            beq         @end
            jsr         rd_white
            beq         @space
            stz         rd_vsp
            ldx         #1
            stx         rd_vany
@put:
            jsr         rd_putc
            bra         @char
@space:
            ldx         rd_vany
            beq         @char
            ldx         rd_vsp
            bne         @put
            inc         rd_vsp
            pha
            RD_MARK     rd_vlast
            pla
            bra         @put
@end:
            ldx         rd_vsp
            beq         :+
            pha
            RD_BACK     rd_vlast
            pla
:
            clc
@rts:
            rts

; One in quotes, from after the first: its \'s characters themselves.  OUT: .X = 0: it's empty; C = 1: the end
quoted:
            ldx         #0
            jsr         rd_peek
            bcs         @rts
            cmp         #'"'
            bne         @char
            RD_NEXT
            jsr         rd_peek
            bcs         @empty
            cmp         #'"'
            beq         @three
@empty:
            ldx         #0
            clc
            rts
@char:
            jsr         rd_get
            bcs         @rts
            cmp         #'"'
            beq         @end
            cmp         #'\'
            bne         :+
            jsr         rd_get
            bcs         @rts
:
            jsr         rd_putc
            ldx         #1
            bra         @char
@end:
            clc
@rts:
            rts
@three:                                                     ; ("""...""": the first two and the last two are its own)
            RD_NEXT
            jsr         rd_put
            jsr         rd_put
@from:
            ldx         #0
@next:
            jsr         rd_get
            bcs         @rts
            cmp         #'"'
            beq         @quote
            cmp         #'\'
            bne         @other
            jsr         rd_get
            bcs         @rts
            ldx         #0
            cmp         #'"'
            beq         @quote
@other:
            jsr         rd_putc
            bra         @from
@quote:
            inx
            cpx         #3
            beq         @end
            jsr         rd_put
            bra         @next

; ---- Code, from after the { to past its own }: strings, characters (\}) and comments may hold others
code:
            stz         rd_cdepth
            stz         rd_cdepth + 1
@next:
            jsr         rd_get
            bcs         @unclosed
            cmp         #'}'
            beq         @close
            cmp         #'{'
            beq         @open
            cmp         #'"'
            beq         @string
            cmp         #';'
            beq         @comment
            cmp         #'\'
            beq         @escape
@put:
            jsr         rd_putc
            bra         @next
@escape:
            jsr         rd_put
            jsr         rd_get
            bcc         @put
@unclosed:
            lda         #'{'
            jmp         rd_unclosed
@comment:
            jsr         rd_putc
            jsr         rd_get
            bcs         @unclosed
            cmp         #LF
            bne         @comment
            bra         @put
@open:
            inc         rd_cdepth
            bne         @put
            inc         rd_cdepth + 1
            bra         @put
@close:
            lda         rd_cdepth
            bne         :+
            lda         rd_cdepth + 1
            beq         @done
            dec         rd_cdepth + 1
:
            dec         rd_cdepth
            lda         #'}'
            bra         @put
@done:
            rts
@string:
            jsr         rd_put
            jsr         rd_peek
            bcs         @unclosed
            cmp         #'"'
            bne         @char
            RD_NEXT
            jsr         rd_put
            jsr         rd_peek
            bcs         @unclosed
            cmp         #'"'
            bne         @next
            RD_NEXT
            jsr         rd_put
@from:
            ldx         #0
@three:
            jsr         rd_get
            bcs         @unclosed
            jsr         rd_putc
            cmp         #'"'
            bne         @from
            inx
            cpx         #3
            bne         @three
            jmp         @next
@char:
            jsr         rd_get
            bcs         @unclosed
            cmp         #'"'
            bne         * + 5
            jmp         @put
            cmp         #'\'
            bne         :+
            jsr         rd_put
            jsr         rd_get
            bcc         * + 5
            jmp         @unclosed
:
            jsr         rd_putc
            bra         @char

; ---- What's wrong, in id_msg
; The element isn't closed: its line (rd_eline), its name (rd_name), and its bracket, .A
rd_unclosed:
            pha
            jsr         msg_line
            pla
            jsr         msg_char
            LDR         rd_t, rs_unclosed
            jsr         msg_str
            bra         rd_wrong
rd_badattr:
            jsr         msg_line
            LDR         rd_t, rs_attr
            jsr         msg_str
            ldx         #0
:
            cpx         rd_klen
            bcs         :+
            lda         rd_key,x
            jsr         msg_char
            inx
            bra         :-
:
            LDR         rd_t, rs_noname
            jsr         msg_str
rd_wrong:
            lda         #E_INVAL
; Out of it all, with the error .A
rd_fail:
            ldx         rd_s
            txs
            sec
            rts

; "line N: ~name"
msg_line:
            stz         rd_mi
            LDR         rd_t, rs_line
            jsr         msg_str
            ldx         #0                                  ; (The line, less each power of ten)
            stz         rd_q
@digit:
            lda         #'0'
            sta         rd_c
@less:
            sec
            lda         rd_eline
            sbc         rd_tens,x
            tay
            lda         rd_eline + 1
            sbc         rd_tens + 1,x
            bcc         :+
            sta         rd_eline + 1
            sty         rd_eline
            inc         rd_c
            bra         @less
:
            lda         rd_c
            cmp         #'0'
            bne         :+
            ldy         rd_q
            beq         @zero
:
            inc         rd_q
            jsr         msg_char
@zero:
            inx
            inx
            cpx         #10
            bne         @digit
            LDR         rd_t, rs_is
            jsr         msg_str
            LDR         rd_t, rd_name
; The string at rd_t; the character .A.  Keep .X
msg_str:
            ldy         #0
:
            lda         (rd_t),y
            beq         :+
            jsr         msg_char
            iny
            bra         :-
:
            rts
msg_char:
            phx
            ldx         rd_mi
            cpx         #159
            bcs         :+
            sta         id_msg,x
            stz         id_msg + 1,x
            inc         rd_mi
:
            plx
            rts

; The level's element's name, into rd_name
level_name:
            ldx         lv_open
            lda         id_bank,x
            sta         $00
            stx         id_cur
            ldy         #1
            lda         (lv_open + 1),y
            cmp         #TAG_NAME
            beq         @own
            tax
            LDR         rd_t, rd_tags
@skip:
            ldy         #1
            dex
            beq         @copy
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
@copy:
            lda         (rd_t),y
            sta         rd_name - 1,y
            beq         @rts
            iny
            bra         @copy
@own:
            clc
            lda         lv_open + 1
            adc         #OPEN_SIZE
            sta         rd_out
            lda         lv_open + 2
            adc         #0
            sta         rd_out + 1
            ldx         #0
@char:
            lda         rd_out + 1                          ; (Its next bank)
            cmp         #$A0
            bcc         :+
            phx
            jsr         rd_bank
            plx
:
            lda         (rd_out)
            cmp         #T_END
            beq         :+
            sta         rd_name,x
            inx
            inc         rd_out
            bne         @char
            inc         rd_out + 1
            bra         @char
:
            stz         rd_name,x
@rts:
            rts

.rodata
rd_tens:    .word       10000, 1000, 100, 10, 1
.popseg
