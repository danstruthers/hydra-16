; ****************************************************************************
; word.s - words expanded into lists (in the arena), globbing, and patterns.
;   expand:       a word node -> a list (glob markers still in its text's words)
;   expand_list:  a word list -> one list, globbed (a word with markers: the names it matches, sorted; none: the
;                 word itself, its markers made characters again)
;   expand_one:   a word -> a list, its markers made characters (a subject, a name, a redirection's file)
;   match:        a pattern (markers: * ? [...]) against a string
; Concatenation (^): two lists of the same length pair up; one of one word joins each of the other's; anything else
; is an error.  `{cmd}'s output is split at spaces, tabs and new lines.

.include "rc.inc"

.zeropage
wn:         .res        2                                   ; A node
wa:         .res        2                                   ; A list ...
wb:         .res        2                                   ;   another
wc:         .res        2                                   ; A chain's first cell ...
wd:         .res        2                                   ;   and its last
we:         .res        2                                   ; A word in a list
ws:         .res        2                                   ; (sort's: the least so far)
mp_p:       .res        2                                   ; match's: the pattern ...
mp_s:       .res        2                                   ;   and the string

.bss
wl:         .res        2                                   ; A word's number in its list (nth), a count (concat)
mpl:        .res        1                                   ;   their lengths
msl:        .res        1
mi:         .res        1                                   ;   where in each
mj:         .res        1
mstar:      .res        1                                   ;   the last * (its place, + 1; 0: none) ...
mstars:     .res        1                                   ;   and the string's place then
wk:         .res        2                                   ; (subscript's: the number of the word it's at)
kc:         .res        1                                   ; klass's: the character ...
kn:         .res        1                                   ;   1: ~ (not) ...
kf:         .res        1                                   ;   found ...
klo:        .res        1                                   ;   and a range's ends
khi:        .res        1
wbuf:       .res        WORD_MAX + 1                        ; A word being made

.code

; we = the word after it, in its list (.A/.X too)
we_next:
            lda         we
            ldx         we + 1
            jsr         list_next
            sta         we
            stx         we + 1
            rts

; p1 = the text of the word at we, .A its length
we_text:
            clc
            lda         we
            adc         #1
            sta         p1
            lda         we + 1
            adc         #0
            sta         p1 + 1
            lda         (we)
            rts

; ****************************************************************************
; The word node at .A/.X expanded.  OUT: .A/.X = its list
expand:
            sta         wn
            stx         wn + 1
            lda         (wn)
            asl
            tax
            jmp         (exp_vec - 2,X)

; W_LIT: its text, a word
x_lit:
            ldy         #1
            lda         (wn),Y
            pha
            clc
            lda         wn
            adc         #2
            sta         p1
            lda         wn + 1
            adc         #0
            sta         p1 + 1
            pla
            jmp         list_alloc_word

; W_VAR: the variable's list ($n: $*'s nth), or its subscripts' words
x_var:
            jsr         var_list                            ; wa: its list
            ldy         #3
            lda         (wn),Y
            tax
            iny
            lda         (wn),Y
            bne         :+
            cpx         #0
            bne         :+
            lda         wa
            ldx         wa + 1
            rts
:
            sta         sub_hi                              ; Subscripts: each a number, or n-m
            stx         sub_lo
            PUSHW       wa
            lda         sub_lo
            ldx         sub_hi
            jsr         expand_one_list                     ; (Their words, plain)
            sta         wb
            stx         wb + 1
            PULLW       wa
            jsr         list_start
            pha
            phx
@sub:
            lda         (wb)
            cmp         #LIST_END
            beq         @end
            jsr         subscript                           ; (Its words appended)
            lda         wb
            ldx         wb + 1
            jsr         list_next
            sta         wb
            stx         wb + 1
            bra         @sub

@end:
            jsr         list_end
            plx
            pla
            rts

; W_COUNT: how many words the variable has, as a word
x_count:
            jsr         var_list
            lda         wa
            ldx         wa + 1
            jsr         list_count
            sta         num
            stx         num + 1
            jmp         num_word

; W_FLAT: the variable's words, one word (spaces between them)
x_flat:
            jsr         var_list
            lda         wa
            ldx         wa + 1
            jmp         list_flat

; W_CAT: the two lists joined
x_cat:
            ldy         #1
            jsr         sub_expand
            PUSHW       wa                                  ; (wa: the left's)
            ldy         #3
            jsr         sub_expand
            MOVR        wb, wa
            PULLW       wa
            jmp         concat

; W_LIST: its words' lists, one after another
x_list:
            ldy         #1
            lda         (wn),Y
            tax
            iny
            lda         (wn),Y
            pha
            txa
            plx
            jmp         expand_raw_list

; W_BQ: the command's output, split
x_bq:
            lda         wn
            ldx         wn + 1
            jsr         run_capture                         ; (exec.s: wa = its output, num its length)
            jmp         split_ifs

; Node wn's word at offset .Y expanded: wa = its list (wn kept)
sub_expand:
            PUSHW       wn
            lda         (wn),Y
            tax
            iny
            lda         (wn),Y
            pha
            txa
            plx
            jsr         expand
            sta         wa
            stx         wa + 1
            PULLW       wn
            rts

; wa = the list of the variable node wn names (a name of digits: $*'s word)
var_list:
            PUSHW       wn
            ldy         #1                                  ; The name: a W_LIT
            lda         (wn),Y
            sta         p0
            iny
            lda         (wn),Y
            sta         p0 + 1
            ldy         #1
            lda         (p0),Y                              ; (Its length)
            sta         sub_lo
            clc
            lda         p0
            adc         #2
            sta         p1
            lda         p0 + 1
            adc         #0
            sta         p1 + 1
            lda         sub_lo
            jsr         digits_of                           ; A number?  $*'s word ($0: a variable of its own)
            bcs         @named
            lda         num
            ora         num + 1
            beq         @named
            LDR         p1, s_star
            lda         #1
            jsr         var_get
            sta         wa
            stx         wa + 1
            PULLW       wn
            jsr         pick
            sta         wa
            stx         wa + 1
            rts

@named:
            lda         sub_lo
            jsr         var_get
            jsr         list_dup                            ; (A copy: the variable may change meanwhile)
            sta         wa
            stx         wa + 1
            PULLW       wn
            rts

; The list .A/.X copied into the arena.  OUT: .A/.X
list_dup:
            sta         we
            stx         we + 1
            jsr         list_start
            pha
            phx
@word:
            lda         (we)
            cmp         #LIST_END
            beq         @end
            jsr         we_text
            jsr         list_append_word
            jsr         we_next
            bra         @word

@end:
            jsr         list_end
            plx
            pla
            rts

; C = 0, num = the number if the .A bytes at p1 are all digits (and some)
digits_of:
            stz         num
            stz         num + 1
            tax
            beq         @no
            ldy         #0
:
            lda         (p1),Y
            jsr         num_digit
            bcs         @no
            iny
            dex
            bne         :-
            clc
            rts

@no:
            sec
            rts

; num = num * 10 + the digit .A.  OUT: C = 0; or C = 1: it isn't one (num as it was).  Keeps .X, .Y
num_digit:
            sec
            sbc         #'0'
            cmp         #10
            bcs         @done
            pha
            lda         num + 1
            pha
            lda         num                                 ; (* 4, and itself, * 2)
            asl
            rol         num + 1
            asl
            rol         num + 1
            clc
            adc         num
            sta         num
            pla
            adc         num + 1
            sta         num + 1
            asl         num
            rol         num + 1
            clc
            pla
            adc         num
            sta         num
            bcc         @done
            inc         num + 1
            clc
@done:
            rts

; A list of the word number num (1 on) of the list wa: one word, or none.  OUT: .A/.X
pick:
            MOVR        wl, num
            jsr         list_start
            pha
            phx
            jsr         nth                                 ; (p1, .A: it; C = 1: none)
            bcs         @end
            jsr         list_append_word
@end:
            jsr         list_end
            plx
            pla
            rts

; Word wl (1 on; it's changed) of list wa: we it, p1 its text, .A its length.  OUT: C = 0; or C = 1: there isn't one
nth:
            MOVR        we, wa
            lda         wl
            ora         wl + 1
            beq         @none
@word:
            lda         (we)
            cmp         #LIST_END
            beq         @none
            lda         wl
            bne         :+
            dec         wl + 1
:
            dec         wl
            lda         wl
            ora         wl + 1
            beq         @this
            jsr         we_next
            bra         @word

@this:
            jsr         we_text
            clc
            rts

@none:
            sec
            rts

; Subscript wb (a word: n, or n-m) of list wa: its words appended to the list at the arena's top
subscript:
            lda         (wb)
            sta         mpl                                 ; (Its length)
            ldy         #0                                  ; n, then - and m (or the last: n-)
            jsr         sub_num
            MOVR        wl, num
            MOVR        wk, num
            cpy         mpl                                 ; (n: n-n)
            beq         @range
            iny
            lda         (wb),Y
            cmp         #'-'
            bne         @bad
            jsr         sub_num
            cpy         mpl
            bne         @bad
            lda         num                                 ; (n-: to the end)
            ora         num + 1
            bne         @range
            dec         num
            dec         num + 1
@range:                                                     ; Words wk to num
            lda         num
            cmp         wk
            lda         num + 1
            sbc         wk + 1
            bcc         @done
            jsr         nth
            bcs         @done
@word:
            jsr         list_append_word
            lda         wk
            cmp         num
            bne         :+
            lda         wk + 1
            cmp         num + 1
            beq         @done
:
            inc         wk
            bne         :+
            inc         wk + 1
:
            jsr         we_next
            lda         (we)
            cmp         #LIST_END
            beq         @done
            jsr         we_text
            bra         @word

@bad:
            lda         #<s_sub
            ldx         #>s_sub
            jmp         rc_error_ax

@done:
            rts

; Subscript wb's number from byte .Y + 1: num (.Y past it)
sub_num:
            stz         num
            stz         num + 1
@digit:
            cpy         mpl
            beq         @done
            iny
            lda         (wb),Y
            jsr         num_digit
            bcc         @digit
            dey
@done:
            rts

; num as a word in decimal: a list of one.  OUT: .A/.X
num_word:
            LDR         p1, wbuf
            jsr         rc_number                           ; (rc.s: wbuf = its digits, .A their count)
            jmp         list_alloc_word

; The list .A/.X as one word, spaces between its words.  OUT: .A/.X = a list of one
list_flat:
            sta         we
            stx         we + 1
            ldx         #0
@word:
            lda         (we)
            cmp         #LIST_END
            beq         @end
            tay
            cpx         #0                                  ; (A space before all but the first)
            beq         :+
            lda         #' '
            jsr         wput
:
            tya
            beq         @next
            ldy         #1
:
            lda         (we),Y
            jsr         wput
            tya
            cmp         (we)
            iny
            bcc         :-
@next:
            phx
            jsr         we_next
            plx
            bra         @word

@end:
            LDR         p1, wbuf
            txa
            jmp         list_alloc_word

; .A into wbuf at .X (WORD_MAX at most: an error past it).  Keeps .Y
wput:
            cpx         #WORD_MAX
            bcs         long
            sta         wbuf,X
            inx
            rts

; A word too long: the command ended (rc_error)
long:
            lda         #<s_wlong
            ldx         #>s_wlong
            jmp         rc_error_ax

; The lists wa and wb joined (^).  OUT: .A/.X
concat:
            lda         wa
            ldx         wa + 1
            jsr         list_count
            sta         num
            stx         num + 1
            lda         wb
            ldx         wb + 1
            jsr         list_count
            sta         wl
            stx         wl + 1
            lda         num
            ora         num + 1
            beq         @null
            lda         wl
            ora         wl + 1
            beq         @null
            jsr         list_start
            pha
            phx
            lda         num
            cmp         wl
            bne         :+
            lda         num + 1
            cmp         wl + 1
            beq         @pairs
:
            lda         num
            dec         a
            ora         num + 1
            beq         @left1
            lda         wl
            dec         a
            ora         wl + 1
            beq         @right1
            lda         #<s_mismatch
            ldx         #>s_mismatch
            jmp         rc_error_ax

@null:
            lda         #<s_null
            ldx         #>s_null
            jmp         rc_error_ax

@pairs:                                                     ; Each with its pair
            MOVR        we, wb
:
            lda         (wa)
            cmp         #LIST_END
            beq         @end
            jsr         join2
            lda         wa
            ldx         wa + 1
            jsr         list_next
            sta         wa
            stx         wa + 1
            jsr         we_next
            bra         :-

@left1:                                                     ; wa's one before each of wb's
            MOVR        we, wb
:
            lda         (we)
            cmp         #LIST_END
            beq         @end
            jsr         join2
            jsr         we_next
            bra         :-

@right1:                                                    ; Each of wa's before wb's one
            MOVR        we, wb
:
            lda         (wa)
            cmp         #LIST_END
            beq         @end
            jsr         join2
            lda         wa
            ldx         wa + 1
            jsr         list_next
            sta         wa
            stx         wa + 1
            bra         :-

@end:
            jsr         list_end
            plx
            pla
            rts

; wa's word then we's, one word appended to the list at the arena's top
join2:
            ldx         #0
            lda         (wa)
            beq         @second
            ldy         #1
:
            lda         (wa),Y
            jsr         wput
            tya
            cmp         (wa)
            iny
            bcc         :-
@second:
            lda         (we)
            beq         @done
            ldy         #1
:
            lda         (we),Y
            jsr         wput
            tya
            cmp         (we)
            iny
            bcc         :-
@done:
            LDR         p1, wbuf
            txa
            jmp         list_append_word

; ****************************************************************************
; Lists of words

; The word list at .A/.X expanded, globbed: one list.  OUT: .A/.X
expand_list:
            sec
            bra         xlist

; The same, not globbed (its markers kept)
expand_raw_list:
            clc
xlist:
            sta         sub_lo                              ; (The list, a moment)
            stx         sub_hi
            jsr         arena_mark                          ; (Where the arena is now: arena_keep's.  C kept)
            pha
            phx
            php                                             ; (C: glob)
            PUSHW       wc
            PUSHW       wd
            PUSHW       wn
            lda         sub_lo
            sta         wn
            lda         sub_hi
            sta         wn + 1
            stz         wc
            stz         wc + 1
@word:
            lda         wn
            ora         wn + 1
            beq         @done
            PUSHW       wn
            ldy         #2                                  ; Its word, expanded
            lda         (wn),Y
            tax
            iny
            lda         (wn),Y
            pha
            txa
            plx
            jsr         expand
            sta         wa
            stx         wa + 1
            PULLW       wn
            tsx                                             ; (Glob?  The flags, under the 6 pushed)
            lda         $0107,X
            and         #$01
            beq         :+
            PUSHW       wn
            lda         wa
            ldx         wa + 1
            jsr         glob_list
            sta         wa
            stx         wa + 1
            PULLW       wn
:
            jsr         chain_add
            ldy         #0                                  ; The next
            lda         (wn),Y
            tax
            iny
            lda         (wn),Y
            stx         wn
            sta         wn + 1
            bra         @word

@done:
            jsr         chain_join
            sta         wa
            stx         wa + 1
            PULLW       wn
            PULLW       wd
            PULLW       wc
            plp
            PULLW       p0
            lda         xjoined                             ; Lists joined: what they were made from isn't needed, so
            beq         :+                                  ;   the one list goes in its place (room for the program's
            MOVR        we, wa                              ;   arguments, a copy of it: args_block's)
            MOVR        wa, p0
            jsr         arena_keep
:
            lda         wa
            ldx         wa + 1
            rts

; The arena's last bytes, from we up to its top, moved down to p0, and the arena's top to their end.  Modifies .A, we, p0
arena_keep:
            lda         we
            cmp         ap
            lda         we + 1
            sbc         ap + 1
            bcs         @moved
            lda         (we)
            sta         (p0)
            inc         we
            bne         :+
            inc         we + 1
:
            inc         p0
            bne         arena_keep
            inc         p0 + 1
            bra         arena_keep

@moved:
            MOVR        ap, p0
            rts

; A list wa added to the chain wc ... wd (a cell: +0 the next, +2 the list)
chain_add:
            lda         #4
            ldx         #0
            jsr         arena_alloc
            sta         p0
            stx         p0 + 1
            ldy         #0
            tya
            sta         (p0),Y
            iny
            sta         (p0),Y
            iny
            lda         wa
            sta         (p0),Y
            iny
            lda         wa + 1
            sta         (p0),Y
            lda         wc
            ora         wc + 1
            bne         :+
            MOVR        wc, p0
            bra         :++
:
            ldy         #0
            lda         p0
            sta         (wd),Y
            iny
            lda         p0 + 1
            sta         (wd),Y
:
            MOVR        wd, p0
            rts

; The chain wc's lists, one list, the arena's last (a lone one: itself, and xjoined = 0).  OUT: .A/.X
chain_join:
            stz         xjoined
            lda         wc
            ora         wc + 1
            beq         :+
            ldy         #1
            lda         (wc),Y
            ora         (wc)
            bne         :+
            ldy         #3
            lda         (wc),Y
            tax
            dey
            lda         (wc),Y
            rts
:
            jsr         list_start
            pha
            phx
            stz         p2                                  ; (Nothing yet: room for the end; the words copied
            stz         p2 + 1                              ;   one by one after the cells)
@cell:
            lda         wc
            ora         wc + 1
            beq         @end
            ldy         #2
            lda         (wc),Y
            sta         we
            iny
            lda         (wc),Y
            sta         we + 1
@word:
            lda         (we)
            cmp         #LIST_END
            beq         @next
            jsr         we_text
            jsr         list_append_word
            jsr         we_next
            bra         @word

@next:
            ldy         #0
            lda         (wc),Y
            tax
            iny
            lda         (wc),Y
            stx         wc
            sta         wc + 1
            bra         @cell

@end:
            jsr         list_end
            inc         xjoined
            plx
            pla
            rts

; The word node .A/.X expanded, its markers made characters.  OUT: .A/.X
expand_one:
            jsr         expand
            bra         glob_strip

; The word list .A/.X expanded, its markers made characters.  OUT: .A/.X
expand_one_list:
            jsr         expand_raw_list
            bra         glob_strip

; The list .A/.X with its markers made characters again (in place).  OUT: .A/.X (the same)
glob_strip:
            sta         we
            stx         we + 1
            pha
            phx
@word:
            lda         (we)
            cmp         #LIST_END
            beq         @done
            tax
            beq         @next
            ldy         #1
:
            lda         (we),Y
            jsr         unmark
            sta         (we),Y
            iny
            dex
            bne         :-
@next:
            jsr         we_next
            bra         @word

@done:
            plx
            pla
            rts

; .A: a marker made its character again
unmark:
            cmp         #G_STAR
            bne         :+
            lda         #'*'
            rts
:
            cmp         #G_QUERY
            bne         :+
            lda         #'?'
            rts
:
            cmp         #G_BRACKET
            bne         :+
            lda         #'['
:
            rts

; ****************************************************************************
; Globbing

; The list .A/.X globbed: a word with markers, the names it matches (none: itself, unmarked).  OUT: .A/.X
glob_list:
            sta         wa
            stx         wa + 1
            MOVR        we, wa                              ; Any markers?  (None: the list as it is)
@look:
            lda         (we)
            cmp         #LIST_END
            beq         @plain
            tax
            beq         @nextw
            ldy         #1
:
            lda         (we),Y
            cmp         #G_BRACKET + 1
            bcc         @globbed
            iny
            dex
            bne         :-
@nextw:
            jsr         we_next
            bra         @look

@plain:
            lda         wa
            ldx         wa + 1
            rts

@globbed:
            PUSHW       wc
            PUSHW       wd
            stz         wc
            stz         wc + 1
@word:
            lda         (wa)
            cmp         #LIST_END
            beq         @join
            PUSHW       wa
            jsr         glob_word                           ; (wa: its list)
            jsr         chain_add
            PULLW       wa
            lda         wa
            ldx         wa + 1
            jsr         list_next
            sta         wa
            stx         wa + 1
            bra         @word

@join:
            jsr         chain_join
            sta         wa
            stx         wa + 1
            PULLW       wd
            PULLW       wc
            lda         wa
            ldx         wa + 1
            rts

; The word at wa globbed: wa = the names it matches, sorted (none: the word itself, unmarked).  A part at a time (to a
; /): each path so far, in a list (one, empty, at first), with that part after it, or, if it has markers, with each name
; it matches in the path's directory.  One directory is open at once, and a list as long as the arena has room for
glob_word:
            lda         (wa)                                ; Markers in it?
            tay
            beq         @plain
:
            lda         (wa),Y
            cmp         #G_BRACKET + 1
            bcc         @glob
            dey
            bne         :-
@plain:                                                     ; None: as it is
            MOVR        we, wa
            jsr         we_text
            jsr         list_alloc_word
@wa:
            sta         wa
            stx         wa + 1
            rts

@glob:
            jsr         arena_mark
            sta         gstart
            stx         gstart + 1
            stz         gany
            lda         #0
            jsr         list_alloc_word
            sta         we
            stx         we + 1
            ldy         #1
@part:                                                      ; This part: from gpi to gpe (its /, or the word's end)
            sty         gpi
            stz         gmark
@ch:
            tya
            dec         a
            cmp         (wa)
            beq         @pend
            lda         (wa),Y
            cmp         #'/'
            beq         @pend
            cmp         #G_BRACKET + 1
            bcs         :+
            inc         gmark
:
            iny
            bra         @ch

@pend:
            sty         gpe
            jsr         list_start                          ; Each path with it: a new list
            pha
            phx
@path:
            lda         (we)
            cmp         #LIST_END
            beq         @paths
            tay                                             ; (wbuf the path, .X its length)
            tax
            beq         :++
:
            lda         (we),Y
            sta         wbuf - 1,Y
            dey
            bne         :-
:
            lda         gmark
            beq         :+
            jsr         glob_dir
            bra         :++
:
            jsr         glob_plain
:
            jsr         we_next
            bra         @path

@paths:
            jsr         list_end
            plx
            pla
            sta         we
            stx         we + 1
            lda         gmark
            tsb         gany
            ldy         gpe                                 ; The next part, if there's one (a / at the end: that's all)
            tya
            dec         a
            cmp         (wa)
            beq         @end
            iny
            lda         gpe
            cmp         (wa)
            beq         @end
            jmp         @part

@end:
            lda         (we)
            cmp         #LIST_END
            bne         :+
            jsr         @plain                              ; None: the word itself, unmarked
            jsr         glob_strip
            jmp         @wa
:
            jsr         sort                                ; Sorted, and the arena's room for it alone kept
            sta         we
            stx         we + 1
            MOVR        p0, gstart
            jsr         arena_keep
            lda         gstart
            ldx         gstart + 1
            jmp         @wa

; The path in wbuf (.X bytes) with a part without markers after it, onto the list: if the path is names found, only if
; there's such a file
glob_plain:
            ldy         gpi
:
            cpy         gpe
            beq         :+
            lda         (wa),Y
            jsr         wput
            iny
            bra         :-
:
            lda         gany
            beq         glob_add
            phx
            stz         wbuf,X
            LDR         r0, wbuf
            LDR         r1, gbuf
            jsr         STAT
            plx
            bcc         glob_add
            rts

; Wbuf (.X bytes), and the / after the part if it has one, onto the list
glob_add:
            lda         gpe
            dec         a
            cmp         (wa)
            beq         :+
            lda         #'/'
            jsr         wput
:
            LDR         p1, wbuf
            txa
            jmp         list_append_word

; The names in the directory wbuf (.X bytes; none: .) that the part's markers match, each after it, onto the list.  Not a
; directory, or not there: none.  A READ that fails, or that a note ends, is an error, not some of the names
glob_dir:
            stx         gpre
            txa
            bne         :+
            lda         #'.'
            sta         wbuf
            inx
:
            stz         wbuf,X
            LDR         r0, wbuf
            lda         #O_READ
            jsr         OPEN
            bcs         @none
            jsr         high_tmp                            ; (An error closes it: rc_abort)
            sta         gfd
            LDR         r0, gbuf                            ; (An ordinary file's bytes aren't records)
            lda         gfd
            jsr         FSTAT
            bcs         @close
            lda         gbuf + SR_QTYPE
            bmi         @read
@close:
            lda         gfd
            jmp         high_close

@none:
            cmp         #E_INTR
            bne         @rts
@error:
            LDR         r0, gbuf
            jsr         ERRSTR
            LDR         r0, gbuf
            jmp         rc_error

@rts:
            rts

@read:
            LDR         r0, gbuf
            LDR         r1, GBUF_SIZE
            lda         gfd
            jsr         READ
            bcs         @error
            asl                                             ; (.A/.X / 64: its records)
            rol
            rol
            and         #$03
            sta         gn
            txa
            asl
            asl
            ora         gn
            sta         gn
            beq         @close
            LDR         ws, gbuf
@record:
            lda         gpe                                 ; A / after the part: a directory's name
            dec         a
            cmp         (wa)
            beq         :+
            ldy         #SR_QTYPE
            lda         (ws),Y
            bpl         @next
:
            MOVR        p0, ws
            MOVR        mp_s, ws
            jsr         str_len
            sta         msl
            clc
            lda         wa
            adc         gpi
            sta         mp_p
            lda         wa + 1
            adc         #0
            sta         mp_p + 1
            sec
            lda         gpe
            sbc         gpi
            sta         mpl
            jsr         match_ps
            bcs         @next
            ldx         gpre
            ldy         #0
:
            lda         (ws),Y
            beq         :+
            jsr         wput
            iny
            bra         :-
:
            jsr         glob_add
@next:
            clc
            lda         ws
            adc         #SR_SIZE
            sta         ws
            bcc         :+
            inc         ws + 1
:
            dec         gn
            bne         @record
            jmp         @read

; The list we sorted (its words, by their bytes), in a new list (its own words' first bytes 0 then).  OUT: .A/.X
sort:
            jsr         list_start
            pha
            phx
@pick:                                                      ; The least of those not taken yet (a taken one's
            lda         we                                  ;   first byte: 0)
            sta         wb
            lda         we + 1
            sta         wb + 1
            stz         ws + 1                              ; (ws: the least so far; 0: none)
            stz         ws
@scan:
            lda         (wb)
            cmp         #LIST_END
            beq         @take
            ldy         #1
            lda         (wb),Y
            beq         @skip
            lda         ws + 1
            beq         @less
            jsr         wless                               ; wb before ws?
            bcs         @skip
@less:
            MOVR        ws, wb
@skip:
            lda         (wb)                                ; (Past it)
            sec
            adc         wb
            sta         wb
            bcc         @scan
            inc         wb + 1
            bra         @scan

@take:
            lda         ws + 1                              ; (All of them taken)
            beq         @end
            clc
            lda         ws
            adc         #1
            sta         p1
            lda         ws + 1
            adc         #0
            sta         p1 + 1
            lda         (ws)
            jsr         list_append_word
            lda         #0
            ldy         #1
            sta         (ws),Y
            bra         @pick

@end:
            jsr         list_end
            plx
            pla
            rts

; C = 0 if word wb sorts before word ws
wless:
            ldy         #1
@byte:
            tya
            dec         a
            cmp         (wb)
            beq         @wend
            cmp         (ws)
            beq         @no                                 ; (ws ended first)
            lda         (wb),Y
            cmp         (ws),Y
            bcc         @yes
            bne         @no
            iny
            bra         @byte

@wend:
            cmp         (ws)
            beq         @no                                 ; (The same)
@yes:
            clc
            rts

@no:
            sec
            rts

; ****************************************************************************
; Patterns

; The pattern (.A bytes at p1: markers its * ? [) against the string (.X bytes at p2).  OUT: C = 0: it matches
match:
            sta         mpl
            stx         msl
            MOVR        mp_p, p1
            MOVR        mp_s, p2
; The same, with mp_p, mp_s, mpl and msl set
match_ps:
            stz         mi
            stz         mj
            stz         mstar
@loop:
            ldy         mi
            cpy         mpl
            beq         @pend
            lda         (mp_p),Y
            cmp         #G_STAR
            bne         @one
            iny                                             ; *: from here on, any length
            sty         mi
            sty         mstar
            lda         mj
            sta         mstars
            bra         @loop

@one:
            ldy         mj                                  ; One character
            cpy         msl
            beq         @back
            cmp         #G_QUERY
            beq         @adv
            cmp         #G_BRACKET
            beq         @class
            cmp         (mp_s),Y
            bne         @back
@adv:
            inc         mi
            inc         mj
            bra         @loop

@class:
            jsr         klass                               ; (mi past it; C = 0: the character's in it)
            bcs         @back
            inc         mj
            bra         @loop

@pend:
            lda         mj                                  ; The pattern's end: the string's too?
            cmp         msl
            beq         @yes
@back:
            lda         mstar                               ; After the last *: one more of the string
            beq         @no
            sta         mi
            inc         mstars
            lda         mstars
            sta         mj
            cmp         msl
            beq         @loop
            bcc         @loop
@no:
            sec
            rts

@yes:
            clc
            rts

; [...] at pattern byte mi (its [): is string byte mj in it?  (~ first: not in it; a-b: a range.)  OUT: mi past the
; ]; C = 0: in it
klass:
            ldy         mj
            lda         (mp_s),Y
            sta         kc
            ldy         mi
            iny
            stz         kn
            stz         kf
            cpy         mpl
            beq         @bad
            lda         (mp_p),Y
            cmp         #'~'
            bne         @item
            inc         kn
            iny
@item:
            cpy         mpl
            beq         @bad
            lda         (mp_p),Y
            cmp         #']'
            beq         @end
            sta         klo
            sta         khi
            iny
            cpy         mpl
            beq         @bad
            lda         (mp_p),Y
            cmp         #'-'
            bne         @test
            iny
            cpy         mpl
            beq         @bad
            lda         (mp_p),Y
            sta         khi
            iny
@test:
            lda         kc
            cmp         klo
            bcc         @item
            lda         khi
            cmp         kc
            bcc         @item
            inc         kf
            bra         @item

@end:
            iny
            sty         mi
            lda         kf
            beq         :+
            lda         #1
:
            eor         kn
            beq         @out
            clc
            rts

@out:
            sec
            rts

@bad:
            lda         #<s_class
            ldx         #>s_class
            jmp         rc_error_ax

; ****************************************************************************
; `{cmd}'s output (wa: num bytes) split at spaces, tabs and new lines: a list.  OUT: .A/.X
split_ifs:
            jsr         list_start
            pha
            phx
@word:
            jsr         @skip
            lda         num
            ora         num + 1
            beq         @end
            ldy         #0                                  ; Its length: to a space, or the end
:
            lda         num + 1
            bne         :+
            cpy         num
            beq         @got
:
            lda         (wa),Y
            jsr         ifs
            bcc         @got
            iny
            cpy         #WORD_MAX
            bne         :--
@got:
            sty         wl
            MOVR        p1, wa
            tya
            jsr         list_append_word
            lda         wl
            jsr         @past
            bra         @word

@end:
            jsr         list_end
            plx
            pla
            rts

@skip:                                                      ; Past spaces
            lda         num
            ora         num + 1
            beq         :+
            lda         (wa)
            jsr         ifs
            bcs         :+
            lda         #1
            jsr         @past
            bra         @skip
:
            rts

@past:                                                      ; .A bytes past: wa on, num less
            pha
            clc
            adc         wa
            sta         wa
            bcc         :+
            inc         wa + 1
:
            pla
            sta         wl
            sec
            lda         num
            sbc         wl
            sta         num
            bcs         :+
            dec         num + 1
:
            rts

; C = 0 if .A is a space, a tab or a new line
ifs:
            cmp         #' '
            beq         :+
            cmp         #9
            beq         :+
            cmp         #LF
            beq         :+
            sec
            rts
:
            clc
            rts

.bss
sub_lo:     .res        1                                   ; (A word's pointer, or a length, a moment)
sub_hi:     .res        1
xjoined:    .res        1                                   ; chain_join's: <> 0: it made a list
GBUF_SIZE   = 512           ; A directory's records read at a time (8)
gbuf:       .res        GBUF_SIZE                           ;   (and a stat record, and an error's text)
gn:         .res        1                                   ; Those left
gfd:        .res        1                                   ; The directory's fd
gstart:     .res        2                                   ; The arena as globbing a word starts
gpre:       .res        1                                   ; A path so far: its length
gpi:        .res        1                                   ; A part's start in the word (1 on) ...
gpe:        .res        1                                   ;   and end ...
gmark:      .res        1                                   ;   and how many markers it has (0: none)
gany:       .res        1                                   ; <> 0: a part before had some

.rodata
exp_vec:    .word       x_lit, x_var, x_count, x_flat, x_cat, x_list, x_bq
s_wlong:    .byte       "word too long", 0
s_null:     .byte       "null list", 0
s_mismatch: .byte       "mismatched lists", 0
s_sub:      .byte       "bad subscript", 0
s_class:    .byte       "bad [ pattern", 0
