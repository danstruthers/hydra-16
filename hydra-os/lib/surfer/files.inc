; ****************************************************************************
; files.inc - a host's folders (docs/design/plans/BROWSE.md): a folder's files as a document, up from what's shown, and a copy of a file
; kept.  In code.inc's scope and bank
;
; A line of the list is a file's: its name, a link to it, its size and its date, in columns, in a ~pre (a ~table takes half as long
; again to lay out).  A folder's link ends in /. : its files too, whether it has an index.idml or not.

LIST_NAME       = 32                                        ; The columns a name has ...
LIST_LEAST      = 17                                        ;   (at least, on a narrow screen) ...
LIST_SIZE       = 10                                        ;   its size has ...
LIST_REST       = LIST_SIZE + 2 + 10 + 1                    ;   and all but the name: two spaces, the date, and one that stays empty

.bss
fl:         .res        256                                 ; A line as it's made ...
fl_n:       .res        1
fl_col:     .res        1                                   ;   and how many columns it has
fl_w:       .res        1                                   ; The columns a name has here
fl_on:      .res        1                                   ; <> 0: there's a line before it

.segment "RODATA2"
l_head:     .byte       "~h1{", 0
l_files:    .byte       "}~pre{", 0
l_above:    .byte       "~link(surf: ", $22, "../.", $22, "){../}", 0
l_link:     .byte       "~link(surf: ", $22, "./", 0        ; (./: a name can have a ! in it)
l_dot:      .byte       "/.", 0
l_text:     .byte       $22, "){", 0
l_top:      .byte       "This is the top: there's nothing above it", 0

.segment "CODE2"
; The string, one of this bank's, into the line
.macro FPUTS label
            ldx         #<label
            ldy         #>label
            jsr         fputs
.endmacro

; The folder hpath as a document: nfd.  C = 1: .A, why not
as_list:
            jsr         temp_make
            bcc         * + 3
            rts
            LDR         r0, hpath
            lda         #O_READ
            jsr         OPEN
            bcc         * + 5
            jmp         @bad
            sta         nfd
            jsr         tl_flush                            ; (Numbers and dates are made in the output's buffer)
            stz         fl_n
            stz         fl_on
            sec
            lda         cols
            sbc         #LIST_REST
            bcc         :+
            cmp         #LIST_LEAST
            bcs         :++
:
            lda         #LIST_LEAST
:
            cmp         #LIST_NAME
            bcc         :+
            lda         #LIST_NAME
:
            sta         fl_w
            FPUTS       l_head
            jsr         fl_out
            ldx         #0                                  ; Its heading: host/path, without its last / or /.
:
            lda         new,x
            beq         :+
            inx
            bra         :-
:
            lda         new - 1,x
            cmp         #'.'
            bne         :+
            dex
:
            cpx         #7                                  ; (file!/'s is /)
            bcc         :+
            dex
:
            lda         new,x
            pha
            phx
            stz         new,x
            ldx         #<(new + 5)
            ldy         #>(new + 5)
            jsr         oputq
            plx
            pla
            sta         new,x
            FPUTS       l_files
            LDR         p, new
            jsr         at_top
            bcc         @entry
            inc         fl_on
            FPUTS       l_above
@entry:
            LDR         r0, statbuf
            LDR         r1, SR_SIZE
            lda         nfd
            jsr         READ
            bcc         * + 5
            jmp         @close
            cmp         #SR_SIZE
            beq         * + 5
            jmp         @end
            lda         fl_on
            beq         :+
            lda         #LF
            jsr         fput
:
            lda         #1
            sta         fl_on
            FPUTS       l_link
            ldx         #0                                  ; Its name in the link's quotes
@quote:
            lda         statbuf + SR_NAME,x
            beq         @quoted
            cmp         #$22
            beq         :+
            cmp         #$5C
            bne         :++
:
            pha
            lda         #$5C
            jsr         fput
            pla
:
            jsr         fput
            inx
            bra         @quote
@quoted:
            lda         statbuf + SR_QTYPE
            bpl         :+
            FPUTS       l_dot
:
            FPUTS       l_text
            stz         fl_col
            ldx         #0                                  ; ... and as it's shown
@name:
            lda         statbuf + SR_NAME,x
            beq         @named
            cmp         #'~'
            beq         :+
            cmp         #'{'
            beq         :+
            cmp         #'}'
            bne         :++
:
            pha
            lda         #'~'
            jsr         fput
            dec         fl_col
            pla
:
            jsr         fput
            and         #$C0                                ; (A character's second byte, or third: no column)
            cmp         #$80
            bne         :+
            dec         fl_col
:
            inx
            bra         @name
@named:
            lda         statbuf + SR_QTYPE
            bpl         :+
            lda         #'/'
            jsr         fput
:
            lda         #'}'
            jsr         fput
            dec         fl_col
            stz         tl_t                                ; Its size, a file's, to the end of its columns
            lda         statbuf + SR_QTYPE
            bmi         :++
            ldx         #3
:
            lda         statbuf + SR_LENGTH,x
            sta         tl_num,x
            dex
            bpl         :-
            jsr         num_make
:
            sta         t1
            lda         statbuf + SR_QTYPE
            bpl         :+
            stz         t1
:
            clc
            lda         fl_w
            adc         #LIST_SIZE
            sec
            sbc         t1
            sta         t0
            cmp         fl_col                              ; (A name too long for its columns has the line to itself)
            beq         :+
            bcs         :++
:
            lda         #LF
            jsr         fput
            stz         fl_col
:
            lda         #' '
            jsr         fput
            lda         fl_col
            cmp         t0
            bcc         :-
            jsr         num_out
            lda         statbuf + SR_MTIME                  ; Its date, if it has one
            ora         statbuf + SR_MTIME + 1
            ora         statbuf + SR_MTIME + 2
            ora         statbuf + SR_MTIME + 3
            beq         @dated
            LDR         r0, statbuf + SR_MTIME
            jsr         tl_date
            stz         tl_olen
            lda         #' '
            jsr         fput
            jsr         fput
            ldx         #0
:
            lda         tl_out,x
            jsr         fput
            inx
            cpx         #10
            bne         :-
@dated:
            jsr         fl_out
            jmp         @entry
@end:
            lda         #'}'
            jsr         fput
            jsr         fl_out
            lda         nfd
            jsr         CLOSE
            jsr         oflush
            bcs         @bad
            lda         sfd
            sta         nfd
            jsr         rewind
            clc
            rts
@close:
            pha
            lda         nfd
            jsr         CLOSE
            pla
@bad:
            pha
            lda         sfd
            jsr         CLOSE
            pla
            sec
            rts

; .A into the line.  Keeps .A, .X, .Y
fput:
            phx
            ldx         fl_n
            sta         fl,x
            inc         fl_n
            inc         fl_col
            plx
            rts
; The string at .X/.Y into it
fputs:
            stx         p
            sty         p + 1
            ldy         #0
:
            lda         (p),y
            beq         :+
            jsr         fput
            iny
            bne         :-
:
            rts
; The line into the file that's made
fl_out:
            ldx         fl_n
            stz         fl,x
            stz         fl_n
            ldx         #<fl
            ldy         #>fl
            jmp         oputs

; tl_num's digits (tl_digits, tl_t of them).  OUT: .A = the characters it has, with its commas.  (The output's been flushed)
num_make:
            lda         #1
            jsr         tl_dec
            stz         tl_olen
            ldx         tl_t
            txa
            dec
:
            cmp         #3
            bcc         :+
            sbc         #3
            inx
            bra         :-
:
            txa
            rts
; They, with commas, into the line (none, if tl_t = 0)
num_out:
            ldy         #0
@digit:
            sty         t0
            sec
            lda         tl_t
            sbc         t0
            beq         @rts
            cpy         #0
            beq         @put
:
            sbc         #3
            beq         @comma
            bcs         :-
            bra         @put
@comma:
            lda         #','
            jsr         fput
@put:
            lda         tl_digits,y
            jsr         fput
            iny
            bra         @digit
@rts:
            rts

; Is the folder whose SURF is at p its host's top?  C = 0: yes
at_top:
            ldy         #5
            ldx         #0
@next:
            lda         (p),y
            beq         @end
            iny
            cmp         #'/'
            bne         @next
            inx
            bra         @next
@end:
            cpx         #2
            rts

; The key u: the files of the folder what's shown is in, or of the one above, if it's a folder's files that are
k_files:
            ldx         #0
            lda         islist
            beq         @go
            LDR         p, cur
            jsr         at_top
            bcs         :+
            LDR         p, l_top
            bra         say_here
:
            lda         #'.'
            sta         raw
            sta         raw + 1
            lda         #'/'
            sta         raw + 2
            ldx         #3
@go:
            lda         #'.'
            sta         raw,x
            inx
            stz         raw,x
            stx         raw_n
            jmp         visit_raw
; The string at p, one of this bank's, said
say_here:
            jsr         here
            jmp         say
; ... where the first bank can read it: r0
here:
            ldy         #0
:
            lda         (p),y
            sta         fl,y
            beq         :+
            iny
            bne         :-
:
            LDR         r0, fl
            rts

; ---- A copy of a file kept (the key s): of what can't be shown, once that's been said; of what's chosen, a link; or of the page.
; Only its reader asks for one: a page can't, nor can its code

.segment "RODATA2"
l_offer:    .byte       "; s keeps a copy", 0
l_kept:     .byte       "Kept: ", 0
l_comma:    .byte       ", ", 0
l_bytes:    .byte       " bytes", 0
l_answer:   .byte       "A form's answer can't be kept", 0
.if .not DRAWN
l_nolink:   .byte       "It isn't a link", 0
l_picture:  .byte       ": a picture, ", 0
l_by:       .byte       " by ", 0
l_surf:     .byte       ", which surf shows", 0
l_bmx:      .byte       ".bmx"
.endif

.segment "CODE2"
; new can't be shown: said, and a copy of it offered
no_show:
            jsr         keep_new
            lda         #1
            sta         offer
            jsr         say_new
            LDR         r0, new
            jsr         say_add
.if .not DRAWN
            jsr         picture
            bcc         @said
.endif
            LDR         r0, s_cant
            jsr         say_add
@said:
            LDR         p, l_offer
add_end:                                                    ; (The string at p, and that's all that's said)
            jsr         here
            jsr         say_add
            jmp         say_end

; The key
k_keep:
            lda         offer
            bne         @name
            lda         ch_n
            beq         @page
            lda         IDML_CHOSEN
            sta         rec
            ldx         IDML_CHOSEN + 1
            stx         rec + 1
            beq         @page
            jsr         keep_link
            bcc         @name
            tax                                             ; (0: it isn't a link)
            bne         @rts
@page:
            jsr         keep_page
            bcs         @rts
@name:                                                      ; What it's called there, to begin with
            ldx         #0
@slash:
            txa
            tay
:
            lda         keep_s,x
            beq         :+
            inx
            cmp         #'/'
            bne         :-
            bra         @slash
:
            lda         keep_s,y
            beq         @folder
            cmp         #'.'
            bne         :+
            lda         keep_s + 1,y
            beq         @folder
:
            ldx         #0
:
            lda         keep_s,y
            sta         ask,x
            beq         :+
            iny
            inx
            bra         :-
:
            stx         ask_n
            lda         #'s'
            sta         asking
@rts:
            rts
@folder:
            COPYS       new, keep_s
            lda         #E_ISDIR
            jmp         say_why

; What rec links to, for keep_s.  C = 1: .A = 0, it links to nothing; else that's been said
keep_link:
            jsr         link_raw
            lda         #0
            bcs         keep_rts
            jsr         parse
            stz         bypage
            lda         #1
            bcs         keep_rts
keep_new:
            COPYS       keep_s, new
            clc
keep_rts:
            rts
; The page.  C = 1: it can't be (said)
keep_page:
            LDR         p, l_answer
            lda         answer
            beq         * + 5
            jmp         say_here
            COPYS       keep_s, cur
            clc
            rts

; ask, the file's name.  If there's one, its reader's asked again (a script isn't)
keep_to:
            lda         ask
            beq         keep_rts
            COPYS       keep_f, ask
            LDR         r0, keep_f
            LDR         r1, statbuf
            jsr         STAT
            bcc         :+
            jmp         keep_copy
:
            lda         #E_ISDIR
            ldx         statbuf + SR_QTYPE
            bmi         keep_why
            lda         #E_EXIST
            ldx         script
            bne         keep_why
            lda         #'y'
            sta         asking
            stz         ask
            stz         ask_n
            rts
; keep_f: the error .A
keep_why:
            pha
            jsr         say_new
            LDR         r0, keep_f
            jsr         say_add
            pla
            jmp         say_more_why
; It has been: said
kept_it:
            stz         offer
            jsr         say_new
            LDR         p, l_kept
            jsr         here
            jsr         say_add
            LDR         r0, keep_f
            jsr         say_add
            ldx         #3
:
            lda         keep_n,x
            sta         tl_num,x
            dex
            bpl         :-
            LDR         p, l_comma
            jsr         say_num
            LDR         p, l_bytes
            jmp         add_end

; The string at p, one of this bank's, and tl_num, to what's being said
say_num:
            jsr         here
            jsr         say_add
            jsr         tl_flush
            stz         fl_n
            jsr         num_make
            jsr         num_out
            ldx         fl_n
            stz         fl,x
            LDR         r0, fl
            jmp         say_add

.if .not DRAWN
; Is new a picture, by its name and its beginning?  C = 0: yes, and its size is said; C = 1: no
picture:
            ldx         #$FF
:
            inx
            lda         new,x
            bne         :-
            ldy         #3
:
            dex
            lda         new,x
            jsr         lower
            cmp         l_bmx,y
            bne         @no
            dey
            bpl         :-
            LDR         r0, hpath
            lda         #O_READ
            jsr         OPEN
            bcs         @rts
            pha
            LDR         r0, ob
            LDR         r1, 10
            pla
            pha
            jsr         READ
            tay
            pla
            php
            phy
            jsr         CLOSE
            ply
            plp
            bcs         @rts
            cpy         #10
            bne         @no
            ldx         #2                                  ; (BMX: pic.inc)
:
            lda         ob,x
            eor         l_bmx + 1,x
            and         #$DF
            bne         @no
            dex
            bpl         :-
            LDR         p, l_picture
            ldx         #6
            jsr         @size
            LDR         p, l_by
            ldx         #8
            jsr         @size
            LDR         p, l_surf
            jsr         here
            jsr         say_add
            clc
            rts
@no:
            sec
@rts:
            rts
@size:
            lda         ob,x
            sta         tl_num
            lda         ob + 1,x
            sta         tl_num + 1
            stz         tl_num + 2
            stz         tl_num + 3
            jmp         say_num

; A script's: raw is "FILE", or "N FILE", of the Nth thing, a link
keep_line:
            stz         n
            ldx         #0
@digit:
            lda         raw,x
            sec
            sbc         #'0'
            cmp         #10
            bcs         @end
            sta         t0
            lda         n                                   ; (Past 255: 0, and there's none)
            cmp         #26
            bcc         :+
            lda         #0
:
            asl
            asl
            adc         n
            asl
            adc         t0
            bcc         :+
            lda         #0
:
            sta         n
            inx
            bra         @digit
@end:
            cpx         #0
            beq         @page
            lda         raw,x
            cmp         #' '
            bne         @page
            stz         raw,x
:
            inx
            lda         raw,x
            cmp         #' '
            beq         :-
            jsr         @name
            bcs         @rts
            lda         n
            beq         @none
            jsr         pick
            bcs         @none
            jsr         keep_link
            bcc         @to
            tax
            bne         @rts
            LDR         p, l_nolink
            jmp         say_here
@none:
            jsr         say_new
            LDR         r0, s_theres
            jsr         say_add
            LDR         r0, raw
            jsr         say_add
            LDR         r0, s_onpage
            jsr         say_add
            jmp         say_end
@page:
            ldx         #0
            jsr         @name
            bcs         @rts
            lda         offer
            bne         @to
            jsr         keep_page
            bcs         @rts
@to:
            jmp         keep_to
@name:                                                      ; raw from .X on, to ask.  C = 1: it's too long (said)
            ldy         #0
:
            lda         raw,x
            sta         ask,y
            beq         :+
            inx
            iny
            cpy         #VAL_MAX + 1
            bne         :-
            LDR         r0, s_long
            jmp         say
:
            clc
@rts:
            rts
.endif
