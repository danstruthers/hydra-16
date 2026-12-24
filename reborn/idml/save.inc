; ****************************************************************************
; save.inc - the document read, written out again (module idml; docs/design/plans/GRID.md, step 6): as IDML, with one element
; changed, for a page's code; as a list for hylang's read; or an element's text alone.  After idml.inc, common.inc and read.inc.
; What's written as IDML reads as the same document, but that a ~link, a ~form or an ~input with no id has one, auto-N, so that
; it can be asked for by it from then on.
;   save_find   r0 = an id: fm_el, the element that has it (an ~input with none: its name's); .A = SV_INPUT, SV_FORM or SV_OTHER
;   save_code   .A = n: fm_el, the nth ~code there is in a ~metadata
;   save        .A = an fd, .X = SV_*: written there

.pushseg
.bss
sv_fd:      .res        1
sv_how:     .res        1
sv_from:    .res        1                                   ; The new content's fd
sv_name:    .res        2                                   ; The attribute's name, and value (0: none)
sv_value:   .res        2
sv_pos:     .res        3
sv_tag:     .res        1
sv_stop:    .res        3                                   ; (Its end)
sv_over:    .res        3                                   ; (... kept)
sv_its:     .res        1                                   ; <> 0: the element that's to be changed
sv_head:    .res        1                                   ; <> 0: in an element's name and attributes ...
sv_any:     .res        1                                   ;   there's been an attribute ...
sv_id:      .res        1                                   ;   and it wants an id
sv_text:    .res        1                                   ; <> 0: (a list's) in a string
sv_raw:     .res        1                                   ; <> 0: code
sv_depth:   .res        1
sv_bad:     .res        1
sv_auto:    .res        2                                   ; The ids it's given
sv_md:      .res        3
sv_q:       .res        1                                   ; (How a character's written)
sv_n:       .res        1

SV_BUF      = CHUNK / 2                                     ; (The reader's chunk: what's written, and what's read)
.assert     SV_BUF .mod 256 = 0, error, "save.inc: the buffer isn't pages"
sv_buf      = rd_chunk

.code
sv_here:
            lda         lw_bank
            sta         sv_pos
            lda         lw_p
            sta         sv_pos + 1
            lda         lw_p + 1
            sta         sv_pos + 2
            rts
; On to the next bank, if a T_BANK's there; then where that is, sv_pos, and the token, .A, taken
sv_next:
            lda         lw_real
            sta         $00
            lda         (lw_p)
            cmp         #T_BANK
            bne         :+
            lda         lw_bank
            inc
            ldx         #0
            ldy         #$80
            jsr         lw_go
:
            jsr         sv_here
            jsr         lw_get
            cmp         #T_OPEN
            bne         :+
            jsr         lw_get
            sta         sv_tag
            jsr         lw_get
            sta         sv_stop
            jsr         lw_get
            sta         sv_stop + 1
            jsr         lw_get
            sta         sv_stop + 2
            lda         #T_OPEN
:
            rts
; A name or a value passed over
sv_skip:
            jsr         lw_get
            cmp         #T_LIT
            bne         :+
            jsr         lw_get
            bra         sv_skip
:
            cmp         #T_END
            bne         sv_skip
            rts

; r0's the same as what's at lw_p, small letters or capitals (as far as an id counts)?  C = 0: yes.  It's passed over
sv_same:
            ldy         #0
@next:
            jsr         lw_get
            cmp         #T_END
            beq         @end
            cpy         #IDS_LONG
            bcs         @next
            jsr         rd_lower
            sta         rd_c
            lda         (r0),y
            jsr         rd_lower
            cmp         rd_c
            bne         @no
            iny
            bra         @next
@end:
            cpy         #IDS_LONG
            bcs         @yes
            lda         (r0),y
            bne         @differs
            cpy         #1                                  ; (An empty one's none)
            bcc         @differs
@yes:
            clc
            rts
@no:
            jsr         sv_skip
@differs:
            sec
            rts

save_find:
            jsr         lw_begin
@next:
            jsr         sv_next
@have:
            cmp         #T_DONE
            beq         @none
            cmp         #T_LIT
            beq         @lit
            cmp         #T_OPEN
            bne         @next
            ldx         #2
:
            lda         sv_pos,x
            sta         fm_el,x
            dex
            bpl         :-
            lda         #1                                  ; (Bit 7: its name's the one)
            sta         sv_id
            lda         sv_tag
            cmp         #TAG_NAME
            bne         @attr
            jsr         sv_skip
@attr:
            jsr         sv_next
            cmp         #T_ATTR
            bne         @end
            jsr         sv_which
            beq         @other
            dex
            beq         @id
            lda         sv_tag
            cmp         #TAG_INPUT
            bne         @other
            jsr         sv_same
            bcs         @attr
            lda         sv_id
            beq         @attr                               ; (It has an id)
            lda         #$80
            sta         sv_id
            bra         @attr
@id:
            stz         sv_id
            jsr         sv_same
            bcs         @attr
@yes:
            lda         #SV_INPUT
            ldx         sv_tag
            cpx         #TAG_INPUT
            beq         :+
            lda         #SV_FORM
            cpx         #TAG_FORM
            beq         :+
            lda         #SV_OTHER
:
            clc
            rts
@other:
            jsr         sv_skip
            bra         @attr
@end:
            ldx         sv_id
            bmi         @yes
            bra         @have
@lit:
            jsr         lw_get
            bra         @next
@none:
            stz         fm_el + 2                           ; (SAVE changes nothing, then)
            sec
            rts
; The attribute's name passed over: .X = 1, it's id; 2, name; 0 (Z = 1), another
sv_which:
            ldx         #0
            ldy         #0
@next:
            jsr         lw_get
            cmp         #T_END
            beq         @end
            cpy         #0
            bne         :+
            ldx         #1
            cmp         #'i'
            beq         @ok
            ldx         #2
            cmp         #'n'
            beq         @ok
            ldx         #0
            bra         @ok
:
            cpy         #5
            bcs         @not
            cpx         #1
            bne         :+
            cmp         sv_sid,y
            beq         @ok
            bra         @not
:
            cpx         #2
            bne         @ok
            cmp         sv_sname,y
            beq         @ok
@not:
            ldx         #0
@ok:
            cpy         #255
            beq         @next
            iny
            bra         @next
@end:
            cpx         #1
            bne         :+
            cpy         #2
            bne         @no
:
            cpx         #2
            bne         :+
            cpy         #4
            bne         @no
:
            txa
            rts
@no:
            ldx         #0
            txa
            rts

save_code:
            sta         sv_n
            stz         sv_md
            stz         sv_md + 1
            stz         sv_md + 2
            jsr         lw_begin
@next:
            jsr         lw_token
            beq         @none
            cmp         #T_OPEN
            bne         @next
            lda         lw_tag
            cmp         #TAG_METADATA
            bne         @code
            ldx         #2
:
            lda         lw_end,x
            sta         sv_md,x
            dex
            bpl         :-
            bra         @next
@code:
            cmp         #TAG_CODE
            bne         @next
            lda         lw_end + 1                          ; (Does it end before the metadata does?)
            cmp         sv_md + 1
            lda         lw_end + 2
            sbc         sv_md + 2
            lda         lw_end
            sbc         sv_md
            bcs         @next
            dec         sv_n
            bpl         @next
            sec                                             ; (Its T_OPEN, just passed)
            lda         lw_p
            bne         :+
            ldx         lw_p + 1
            cpx         #$80
            bne         :+
            ldx         lw_bank                             ; (The last in its bank)
            dex
            stx         fm_el
            ldx         #$A0
            bra         :++
:
            ldx         lw_bank
            stx         fm_el
            ldx         lw_p + 1
:
            sbc         #OPEN_SIZE
            sta         fm_el + 1
            txa
            sbc         #0
            sta         fm_el + 2
            clc
            rts
@none:
            sec
            rts

; ---- What's written
sv_put:
            sta         (rd_in)
            inc         rd_in
            bne         :+
            inc         rd_in + 1
            pha
            lda         rd_in + 1
            cmp         #>(sv_buf + SV_BUF)
            bne         @pop
            phx
            phy
            jsr         sv_flush
            ply
            plx
@pop:
            pla
:
            rts
sv_flush:
            sec
            lda         rd_in
            sbc         #<sv_buf
            sta         r1
            lda         rd_in + 1
            sbc         #>sv_buf
            sta         r1 + 1
            ora         r1
            beq         @rts
            LDR         rd_in, sv_buf
            lda         sv_bad
            bne         @rts
            LDR         r0, sv_buf
            lda         sv_fd
            jsr         WRITE
            bcc         @rts
            sta         sv_bad
@rts:
            rts
; The string at .X/.Y, as it is; in a value: with a \ before each " and \
sv_puts:
            stz         sv_q
sv_str:
            stx         rd_t
            sty         rd_t + 1
            ldy         #0
:
            lda         (rd_t),y
            beq         :+
            jsr         sv_quote
            iny
            bne         :-
:
            rts
sv_quote:
            bit         sv_q
            bpl         sv_put
            cmp         #'"'
            beq         :+
            cmp         #$5C
            bne         sv_put
:
            pha
            lda         #$5C
            jsr         sv_put
            pla
            bra         sv_put

.macro PUT  c
            lda         #c
            jsr         sv_put
.endmacro
.macro PUTS label
            ldx         #<label
            ldy         #>label
            jsr         sv_puts
.endmacro

save:
            sta         sv_fd
            stx         sv_how
            sty         sv_from
            MOVR        sv_name, r0
            MOVR        sv_value, r1
            LDR         rd_in, sv_buf
            stz         sv_bad
            stz         sv_head
            stz         sv_text
            stz         sv_raw
            stz         sv_depth
            cpx         #SV_TEXT
            bne         :+
            jmp         sv_only
:
            jsr         lw_begin
            jsr         sv_list
            bcs         @next
            PUT         '{'
@next:
            jsr         sv_next
            cmp         #T_ATTR
            bne         :+
            jsr         sv_attr
            bra         @next
:
            pha
            lda         sv_head
            beq         :+
            jsr         sv_headed
            bcc         :+
            pla                                             ; (Its content was another's: on past that)
            bra         @next
:
            pla
            cmp         #T_OPEN
            bne         :+
            jsr         sv_open
            bra         @next
:
            cmp         #T_CLOSE
            bne         :+
            jsr         sv_close
            bra         @next
:
            cmp         #T_DONE
            beq         @done
            cmp         #T_LIT
            bne         :+
            jsr         lw_get
            sec
            sbc         #$40
:
            jsr         sv_char
            bra         @next
@done:
            jsr         sv_unquote
            jsr         sv_list
            bcs         :+
            PUT         '}'
:
sv_end:
            jsr         sv_flush
            lda         sv_bad
            cmp         #1
            rts
; C = 0: it's a list that's written
sv_list:
            lda         sv_how
            cmp         #SV_LIST
            beq         :+
            sec
            rts
:
            clc
            rts
sv_unquote:
            lda         sv_text
            beq         :+
            stz         sv_text
            PUT         '"'
:
            rts

; A character of text
sv_char:
            tax
            beq         @rts
            jsr         sv_list
            bcs         @idml
            lda         sv_text
            bne         :+
            inc         sv_text
            PUT         ' '
            PUT         '"'
:
            lda         #$80
            sta         sv_q
            txa
            jmp         sv_quote
@idml:
            lda         sv_raw
            bne         @as_is
            cpx         #'~'
            beq         @tilde
            cpx         #'{'
            beq         @tilde
            cpx         #'}'
            bne         @as_is
@tilde:
            PUT         '~'
@as_is:
            txa
            jmp         sv_put
@rts:
            rts

; An element's start
sv_open:
            jsr         sv_unquote
            jsr         sv_list
            bcs         :+
            PUT         ' '
            PUT         '{'
            PUT         ':'
            bra         @name
:
            PUT         '~'
@name:
            ldx         sv_tag
            cpx         #TAG_NAME
            bne         @known
:
            jsr         lw_get
            cmp         #T_END
            beq         @named
            jsr         sv_put
            bra         :-
@known:
            LDR         rd_t, rd_tags                       ; (Each: what it is, its name, a 0)
@tag:
            dex
            beq         @have
            ldy         #1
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
            bcc         @tag
            inc         rd_t + 1
            bra         @tag
@have:
            ldy         #1
:
            lda         (rd_t),y
            beq         @named
            jsr         sv_put
            iny
            bra         :-
@named:
            jsr         sv_list
            bcs         :+
            PUT         ' '
            PUT         '{'
:
            ldx         #2
:
            lda         sv_stop,x
            sta         sv_over,x
            dex
            bpl         :-
            stz         sv_any
            stz         sv_id
            stz         sv_its
            inc         sv_head
            lda         sv_tag
            cmp         #TAG_LINK
            beq         :+
            cmp         #TAG_FORM
            beq         :+
            cmp         #TAG_INPUT
            bne         :++
:
            inc         sv_id
:
            lda         sv_how
            cmp         #SV_LIST
            beq         @rts
            ldx         #2
:
            lda         sv_pos,x
            cmp         fm_el,x
            bne         @rts
            dex
            bpl         :-
            inc         sv_its
@rts:
            rts

; An attribute
sv_attr:
            ldx         #0
:
            jsr         lw_get
            cmp         #T_END
            beq         :+
            sta         rd_key,x
            cpx         #NAME_MAX
            beq         :-
            inx
            bra         :-
:
            stz         rd_key,x
            ldx         #<sv_sid
            ldy         #>sv_sid
            jsr         sv_key
            beq         @id
            lda         sv_tag
            cmp         #TAG_INPUT
            bne         :+
            ldx         #<sv_sname
            ldy         #>sv_sname
            jsr         sv_key
            bne         :+
@id:
            stz         sv_id
:
            lda         sv_its
            beq         @put
            lda         sv_how
            cmp         #SV_ATTR
            bne         @put
            ldx         sv_name
            ldy         sv_name + 1
            jsr         sv_key
            bne         @put
            jmp         sv_skip                             ; (Its new value goes last)
@put:
            jsr         sv_list
            bcs         @idml
            PUT         '{'
            PUT         ':'
            PUTS        rd_key
            PUT         ' '
            PUT         '"'
            jsr         sv_val
            PUT         '"'
            PUT         '}'
            rts
@idml:
            jsr         sv_comma
            PUTS        rd_key
            lda         lw_real                             ; (An empty value: the name alone)
            sta         $00
            lda         (lw_p)
            cmp         #T_END
            bne         :+
            jmp         lw_get
:
            jsr         sv_colon
            jsr         sv_val
            PUT         '"'
            rts
; Is rd_key the string at .X/.Y?  Z = 1: yes
sv_key:
            stx         rd_t
            sty         rd_t + 1
            ldy         #0
:
            lda         (rd_t),y
            cmp         rd_key,y
            bne         :+
            iny
            cmp         #0
            bne         :-
:
            rts
sv_comma:
            lda         sv_any
            bne         :+
            inc         sv_any
            PUT         '('
            rts
:
            PUT         ','
            PUT         ' '
            rts
sv_colon:
            PUT         ':'
            PUT         ' '
            PUT         '"'
            rts
sv_val:
            lda         #$80
            sta         sv_q
@next:
            jsr         lw_get
            cmp         #T_END
            beq         @rts
            cmp         #T_LIT
            bne         :+
            jsr         lw_get
            sec
            sbc         #$40
:
            jsr         sv_quote
            bra         @next
@rts:
            rts

; Its attributes are over.  C = 1: its content's been written, and passed over
sv_headed:
            stz         sv_head
            jsr         sv_list
            bcs         :+
            PUT         '}'
            clc
            rts
:
            lda         sv_its
            beq         @auto
            lda         sv_how
            cmp         #SV_ATTR
            bne         @auto
            lda         sv_value + 1
            beq         @auto
            jsr         sv_comma
            ldx         sv_name
            ldy         sv_name + 1
            jsr         sv_puts
            MOVR        rd_t, sv_value
            lda         (rd_t)
            beq         @auto
            jsr         sv_colon
            lda         #$80
            sta         sv_q
            ldx         sv_value
            ldy         sv_value + 1
            jsr         sv_str
            PUT         '"'
@auto:
            lda         sv_id
            beq         @close
            jsr         sv_comma
            PUTS        sv_sauto
            inc         sv_auto
            bne         :+
            inc         sv_auto + 1
:
            lda         sv_auto + 1
            jsr         sv_hex
            lda         sv_auto
            jsr         sv_hex
@close:
            lda         sv_any
            beq         :+
            PUT         ')'
:
            PUT         '{'
            stz         sv_raw
            lda         sv_tag
            cmp         #TAG_CODE
            bne         :+
            inc         sv_raw
:
            lda         sv_its
            beq         @on
            stz         sv_its
            lda         sv_how
            cmp         #SV_CONTENT
            bne         @on
            jsr         sv_flush
@copy:
            LDR         r0, sv_buf + SV_BUF
            LDR         r1, SV_BUF
            lda         sv_from
            jsr         READ
            bcs         @bad
            sta         r1
            stx         r1 + 1
            ora         r1 + 1
            beq         @copied
            LDR         r0, sv_buf + SV_BUF
            lda         sv_fd
            jsr         WRITE
            bcc         @copy
@bad:
            sta         sv_bad
@copied:
            stz         sv_raw
            PUT         '}'
            lda         sv_over
            ldx         sv_over + 1
            ldy         sv_over + 2
            jsr         lw_go
            sec
            rts
@on:
            clc
            rts
sv_hex:
            pha
            lsr
            lsr
            lsr
            lsr
            jsr         :+
            pla
            and         #$0F
:
            cmp         #10
            bcc         :+
            adc         #'a' - '0' - 11
:
            adc         #'0'
            jmp         sv_put
sv_close:
            jsr         sv_unquote
            stz         sv_raw
            PUT         '}'
            rts

; The text of the element fm_el alone
sv_only:
            lda         fm_el
            ldx         fm_el + 1
            ldy         fm_el + 2
            jsr         lw_go
@next:
            jsr         sv_next
            cmp         #T_OPEN
            bne         :+
            inc         sv_depth
            lda         sv_tag
            cmp         #TAG_NAME
            bne         @next
            jsr         sv_skip
            bra         @next
:
            cmp         #T_ATTR
            bne         :+
            jsr         sv_skip
            jsr         sv_skip
            bra         @next
:
            cmp         #T_CLOSE
            bne         :+
            dec         sv_depth
            bne         @next
            jmp         sv_end
:
            cmp         #T_DONE
            bne         :+
            jmp         sv_end
:
            cmp         #T_LIT
            bne         :+
            jsr         lw_get
            sec
            sbc         #$40
:
            jsr         sv_put
            bra         @next

.segment "RODATA"
sv_sid:     .byte       "id", 0
sv_sname:   .byte       "name", 0
sv_sauto:   .byte       "id: auto-", 0
.popseg
