; ****************************************************************************
; code.inc - a page's code, and its reader's own (surfer.hl): the browser's side (docs/design/plans/GRID.md, step 6)
;
; They're hylang, and run in a task of its own: hylang /rom/lib/hylang/page.hl, which says what it's told and what it asks.
; It's started for a page with ~code, or if there's a /sram/grid/surfer.hl, and kept from page to page.  Two pipes:
;   efd: lines, a call of page.hl's each, in a queue (b_q) till it asks for some with an N: a chunk for each, which a
;        pipe has room for, so nothing here ever waits to write
;   rfd: what it wants: a length, a new line, and that many bytes, put together in b_in: a letter, its page's number and what
;        goes with it.  It's read as it comes (code_pump), a buffer at a time, between two keys
; It's waited for only where its reader's own code has been asked (hk_wait), and no longer than HOOK_WAIT, or till Ctrl-C.
; Nothing it says is taken on trust: a page's code can't write to the pipe itself, but what it says goes through it.
; What's told it is a call it will make, so a page's texts go only in quotes (qquote), and never as names.
; The document as the code has made it is a file of /ram, mfd: each change writes it all again with an element changed (SAVE),
; and that's read.

HOOK_WAIT       = 5000                                      ; Ticks: 25 s (hylang takes 10 to start, at 3.58 MHz)
IDLE_WAIT       = 8000                                      ; (A script's: 40 s)
LEAVE_WAIT      = 200                                       ; A second for a page's code to have done with what it was at
CODES_MAX       = 8                                         ; The ~code a page can have
TEXT_MAX        = 250                                       ; An attribute's new value
IN_MAX          = $1FF0

EV_PRESS        = 1                                         ; mask: the events a page's code asks for (page.hl's p.bits)
EV_FOLLOW       = 2
EV_SUBMIT       = 4
EV_CHANGE       = 8
EV_EDIT         = 16
EV_CHOOSE       = 32
EV_LEAVE        = 64
EV_SCROLL       = 128
EV_RESIZE       = 1                                         ; (mask + 1)
EV_KEYS         = 2
EV_FIRST        = EV_PRESS | EV_SUBMIT | EV_CHANGE          ; ... and till it has said (a link's gone to: it isn't waited for)
HK_START        = 1                                         ; hooks: and its reader's (p.hooks)
HK_OPEN         = 2
HK_FAILED       = 4
HK_LOOKS        = 8
HK_KEY          = 16
HK_END          = 32
HK_FIRST        = HK_START | HK_OPEN | HK_FAILED | HK_LOOKS

DO_LINK         = 1                                         ; What's to be done, if the code says so (pd_kind, todo)
DO_TOGGLE       = 2
DO_SUBMIT       = 3
DO_GO           = 4                                         ;   (the code's go, and its reader's)
DO_OWN          = 5

.zeropage
qw:         .res        2                                   ; The queue: where it's written, and read
qr:         .res        2

.bss
tsk:        .res        1                                   ; hylang's task, or 0
efd:        .res        1
rfd:        .res        1
surfer:     .res        1                                   ; <> 0: there's a surfer.hl
begun:      .res        1                                   ; <> 0: it has asked for something (it's started)
heard:      .res        1                                   ; <> 0: it has said something that may show, since the page was drawn
credit:     .res        1                                   ; <> 0: it has room for a chunk
asks:       .res        1                                   ; How many answers of the grid's it waits for
told:       .res        1                                   ; <> 0: it has been told of the page, by the number ...
pgn:        .res        1
pcode:      .res        1                                   ; <> 0: the page has code
leaving:    .res        1                                   ; <> 0: the page is going: nothing's done for it
mask:       .res        2
hooks:      .res        1
seq:        .res        1                                   ; The last number given
hk_seq:     .res        1                                   ; What its reader's code is asked: its number ...
hk_on:      .res        1                                   ;   <> 0: it hasn't answered ...
hk_yes:     .res        1                                   ;   <> 0: what's done without is to be done
hk_t:       .res        2
b_q:        .res        1                                   ; RAM banks: the queue ...
b_in:       .res        1                                   ;   and what's said
qbad:       .res        1
in_body:    .res        1                                   ; <> 0: in what's said, not its length
in_len:     .res        2
in_i:       .res        1
in_n:       .res        1
m_num:      .res        1
m_kind:     .res        1
mfd:        .res        1                                   ; The document as the code has made it ($FF: it hasn't)
mfile:      .res        1                                   ; (Its file's letter, x or y)
toks:       .res        1                                   ; The document that's read: 0 the page's, 1 its text, 2 another
pd_seq:     .res        8                                   ; What's done without, till it's known: by its number
pd_kind:    .res        8
pd_lo:      .res        8
pd_hi:      .res        8
todo:       .res        1
td_rec:     .res        2
direct:     .res        1                                   ; <> 0: (submit) the code has had its say
pe_edit:    .res        1                                   ; <> 0: to be told, once it can be: the last of each counts
pe_scroll:  .res        1
pe_resize:  .res        1
last_top:   .res        2
ncodes:     .res        1
cg_how:     .res        1                                   ; (change's)
cg_fd:      .res        1
cg_r0:      .res        2
cg_r1:      .res        2
num16:      .res        2
lead:       .res        1
waits:      .res        7                                   ; FD_WAIT's
kwait:      .res        3
map:        .res        5
cname:      .res        80                                  ; An element's id
aname:      .res        80
gobuf:      .res        256
ibuf:       .res        256
xbuf:       .res        256
kept:       .res        SURF_MAX + 2 + PART_MAX + 1 + 1     ; (new, npart and new_at, while its reader's code is asked)
kept_rec:   .res        4

.data
s_args:     .byte       "/rom/lib/hylang/page.hl", 0
s_base:     .byte       "/ram/textsurf.a", 0
s_basend:   .byte       "surfer", 0, 0

letters:    .byte       "0123ABCDEFGHvwxy", 0
s_hylang:   .byte       "/bin/hylang", 0
s_null:     .byte       "/dev/null", 0
s_surferhl: .byte       "/sram/grid/surfer.hl", 0
s_nothing:  .byte       0
s_tee:      .byte       "T", 0
s_auto:     .byte       "auto-"
s_hidden:   .byte       "hidden", 0
s_page:     .byte       "(p.page ", 0
s_leaves:   .byte       "(p.leave ", 0
s_press:    .byte       "(p.press ", 0
s_follow:   .byte       "(p.follow ", 0
s_key:      .byte       "(p.key ", 0
s_event1:   .byte       "(p.event ", 0
s_change:   .byte       ":change ", 0
s_edit:     .byte       ":edit ", 0
s_chosen:   .byte       ":choose NIL", 0
s_unchosen: .byte       ":leave NIL", 0
s_scroll:   .byte       " ", $22, "page", $22, " :scroll {", 0
s_resize:   .byte       " ", $22, "page", $22, " :resize {", 0
s_nils:     .byte       "NIL NIL", 0
s_phash:    .byte       "(p.hash", 0
s_hook:     .byte       "(p.hook ", 0
s_hookkey:  .byte       "(p.hook-key ", 0
s_hstart:   .byte       ":start NIL", 0
s_hend:     .byte       ":end NIL", 0
s_hlooks:   .byte       ":looks (p.facts)", 0
s_hselect:  .byte       ":open (list :select ", 0
s_hsubmit:  .byte       ":open (list :submit ", 0
s_hfailed:  .byte       ":failed (list ", 0
s_ans:      .byte       "(p.ans ", 0
s_ansnil:   .byte       "(p.ans NIL", 0
s_anst:     .byte       "(p.ans T", 0
s_ansfile:  .byte       "(p.ans-file", 0
s_anslist:  .byte       "(p.ans (list ", 0
s_ansbad:   .byte       "(p.ans-bad ", 0
s_inval:    .byte       " :inval", 0
s_ioerr:    .byte       " :io", 0
s_noelement: .byte      "(p.ans-bad (+ ", $22, "The page has no element ", $22, " ", 0
s_noent:    .byte       ") :noent", 0
s_left:     .byte       "(p.ans-bad ", $22, "The page has been left", $22, " :left", 0
s_badinput: .byte       "(p.ans-bad ", $22, "An input's value is a text, a number, T or NIL", $22, " :inval", 0
s_ranged:   .byte       "(p.ans-bad ", $22, "That's too long: an input has 124 characters at most, an attribute 250", $22, " :range", 0
s_otherhost: .byte      "(p.ans-bad ", $22, "A page may ask only the host it's from", $22, " :perm", 0
s_notsurf:  .byte       "(p.ans-bad ", $22, "It isn't a SURF, or it's too long for the Hydra", $22, " :inval", 0

s_behind:   .byte       "The page's code doesn't keep up, and has been stopped", 0
s_died:     .byte       "The page's code has ended: hylang stopped", 0
s_codestop: .byte       "The page's code has been stopped", 0
s_nohook:   .byte       "surfer.hl doesn't answer, and has been stopped", 0
s_nohylang: .byte       "The page's code can't run", 0

.scope code
.data
; The first bank's that are called from here (far.inc)
            SURFERS     say
            SURFERS     attr_is
            SURFERS     say_new
            SURFERS     say_add
            SURFERS     say_more_why
            SURFERS     lower
            SURFERS     toggle
            SURFERS     latin
            SURFERS     say_end
            SURFERS     temp_name
            SURFERS     temp_new
            SURFERS     read_it
            SURFERS     relay
            SURFERS     val_find
            SURFERS     val_copy
            SURFERS     attr
            SURFERS     copy
            SURFERS     ticked
            SURFERS     oput
            SURFERS     oputc
            SURFERS     oflush
            SURFERS     rewind
            SURFERS     val_set
            SURFERS     own_looks
            SURFERS     set_raw
            SURFERS     parse
            SURFERS     to_path
            SURFERS     ready
            SURFERS     val_get
            SURFERS     rec_at
            SURFERS     val_now
            SURFERS     unnote
            SURFERS     say_cur
            SURFERS     visit_raw
            SURFERS     follow
            SURFERS     submit
            SURFERS     temp_make
            SURFERS     oputs
            SURFERS     oputq
            SURFERS     tl_flush
            SURFERS     tl_dec
            SURFERS     tl_date
            SURFERS     keep_copy
            SURFERS     link_raw
            SURFERS     say_why
            SURFERS     find_at
            SURFERS     pick

.segment "CODE2"
; The whole of an answer
.macro ANSWER label
            ldx         #<label
            ldy         #>label
            jmp         qanswer
.endmacro

; ---- The queue

; .A into it.  Keeps .X, .Y
qput:
            pha
            lda         qw + 1
            cmp         #>($8000 + IN_MAX)
            bcs         @full
            lda         b_q
            beq         @none                               ; (Nobody to tell)
            sta         $00
            pla
            sta         (qw)
            inc         qw
            bne         :+
            inc         qw + 1
:
            rts
@full:
            lda         #1
            sta         qbad
@none:
            pla
            rts
; The string at .X/.Y, as it is
qputs:
            stx         p
            sty         p + 1
            ldy         #0
:
            lda         (p),y
            beq         :+
            jsr         qput
            iny
            bne         :-
:
            rts
; What's in the input .A/.X now, in quotes
qval:
            jsr         val_now
qval_out:
            ldx         #<qput
            ldy         #>qput
            bra         val_out
; The Latin-1 at .X/.Y in quotes
qlatin:
            lda         #<qput
            sta         vput
            lda         #>qput
            sta         vput + 1
            bra         latin_out
; What's in an input (val_now), in quotes, as danlang writes a text, by the routine .X/.Y, a byte (.A) at a time, which keeps .X
; and .Y.  What's typed is Latin-1 (vbuf).  What the document says is sent as it is, all of it, however long
val_out:
            stx         vput
            sty         vput + 1
            lda         its
            bne         vo_its
            ldx         #<vbuf
            ldy         #>vbuf
latin_out:                                                  ; (The Latin-1 at .X/.Y, vput set)
            stx         p
            sty         p + 1
            jsr         vo_quote
            ldy         #0
vo_typed:
            lda         (p),y
            beq         vo_quote
            cmp         #$80
            bcc         :+
            pha                                             ; (UTF-8's first byte)
            cmp         #$C0
            lda         #$C2
            adc         #0
            jsr         vo_put
            pla
            and         #$BF
:
            jsr         vo_char
            iny
            bra         vo_typed
vo_quote:
            lda         #'"'
vo_put:
            jmp         (vput)
vo_its:
            LDR         r0, s_value
at_out:                                                     ; (rec's attribute r0, vput set)
            MOVR        s, r0
            jsr         vo_quote
            MOVR        r0, s
            jsr         attr
vo_piece:
            bcs         vo_quote
            sta         t1
            MOVR        p, r0
            ldy         #0
:
            cpy         t1
            beq         vo_more
            lda         (p),y
            jsr         vo_char
            iny
            bra         :-
vo_more:
            jsr         lib_LAYOUT_MORE
            bra         vo_piece
; A character of it: danlang takes none under a space as it is
vo_char:
            cmp         #'"'
            beq         vo_esc
            cmp         #$5C
            beq         vo_esc
            cmp         #127
            beq         vo_hex
            cmp         #' '
            bcs         vo_out
            ldx         #ESCAPED - 1
:
            cmp         esc_of,x
            beq         vo_letter
            dex
            bpl         :-
vo_hex:
            pha
            lda         #$5C
            jsr         vo_put
            lda         #'x'
            jsr         vo_put
            pla
            pha
            lsr
            lsr
            lsr
            lsr
            jsr         vo_digit
            pla
            and         #$0F
vo_digit:
            ora         #'0'
            cmp         #'9' + 1
            bcc         vo_out
            adc         #'A' - '9' - 2                      ; (C = 1)
vo_out:
            jmp         (vput)
vo_letter:
            lda         esc_as,x
vo_esc:
            pha
            lda         #$5C
            jsr         vo_put
            pla
            bra         vo_out
; ... as it is, UTF-8
qquote:
            jsr         qmark
            jsr         qtext
qmark:
            lda         #'"'
            jmp         qput
qtext:
            stx         p
            sty         p + 1
            ldy         #0
:
            lda         (p),y
            beq         :+
            jsr         qchar
            iny
            bne         :-
:
            rts
qchar:
            cmp         #' '
            bcc         @control
            cmp         #'"'
            beq         @esc
            cmp         #$5C
            beq         @esc
            jmp         qput
@esc:
            pha
            lda         #$5C
            jsr         qput
            pla
            jmp         qput
@control:
            cmp         #LF
            beq         :+
            lda         #' '
            jmp         qput
:
            lda         #$5C
            jsr         qput
            lda         #'n'
            jmp         qput
; .A as a number; .A/.X
qnum:
            ldx         #0
qnum16:
            sta         num16
            stx         num16 + 1
            ldy         #0
            stz         lead
@power:
            ldx         #'0'
@take:
            sec
            lda         num16
            sbc         tens_lo,y
            pha
            lda         num16 + 1
            sbc         tens_hi,y
            bcc         @less
            sta         num16 + 1
            pla
            sta         num16
            inx
            bra         @take
@less:
            pla
            cpx         #'0'
            bne         @put
            lda         lead
            bne         @put
            cpy         #4
            bne         @next
@put:
            inc         lead
            txa
            jsr         qput
@next:
            iny
            cpy         #5
            bne         @power
            rts
.segment "RODATA2"
tens_lo:    .byte       <10000, <1000, 100, 10, 1
tens_hi:    .byte       >10000, >1000, 0, 0, 0
.segment "CODE2"
qspace:
            lda         #' '
            bra         qput_it
qclose:
            lda         #')'
qput_it:
            jmp         qput

; A call begun, by the string at .X/.Y, with the page's number
qbegin:
            jsr         qputs
            lda         pgn
            jsr         qnum
            bra         qspace
; ... with a number of its own too, and rec's id, and so what's to be done (.A) if the code says so
qasked:
            pha
            jsr         qbegin
            jsr         seq_next
            and         #7
            tax
            lda         seq
            sta         pd_seq,x
            pla
            sta         pd_kind,x
            lda         rec
            sta         pd_lo,x
            lda         rec + 1
            sta         pd_hi,x
            lda         seq
            jsr         qnum
            jsr         qspace
qid:
            ldx         #<nbuf
            ldy         #>nbuf
            jsr         qquote
            jmp         qspace
seq_next:
            inc         seq
            bne         :+
            inc         seq
:
            lda         seq
            rts
qanswer:
            jsr         qputs
; The line's end, and as much sent as can be
qend:
            jsr         qclose
            lda         #LF
            jsr         qput
            lda         qbad
            beq         qsend
            SAY         s_behind
            jmp         code_kill
; What's in the queue sent, a chunk, if it's been asked for: lines, each after a . or, if there's more of it to come, a +; then
; an empty one
qsend:
            lda         tsk
            beq         @rts
            lda         credit
            beq         @rts
            lda         qr
            cmp         qw
            bne         :+
            lda         qr + 1
            cmp         qw + 1
            beq         @rts
:
            lda         b_q
            sta         $00
            ldx         #0
@line:
            stx         lead
            lda         #'.'
            sta         xbuf,x
            inx
@next:
            lda         (qr)
            sta         xbuf,x
            inc         qr
            bne         :+
            inc         qr + 1
:
            inx
            cmp         #LF                                 ; (A line's always whole in the queue)
            beq         @end
            cpx         #250
            bcc         @next
            ldy         lead
            lda         #'+'
            sta         xbuf,y
            lda         #LF
            sta         xbuf,x
            inx
            bra         @full
@end:
            lda         qr
            cmp         qw
            bne         @more
            lda         qr + 1
            cmp         qw + 1
            bne         @more
            jsr         qempty
            bra         @full
@more:
            cpx         #240
            bcc         @line
@full:
            lda         #LF
            sta         xbuf,x
            inx
            stx         r1
            stz         r1 + 1
            LDR         r0, xbuf
            stz         credit
            lda         efd
            jsr         WRITE
            bcc         @rts
            cmp         #E_INTR                             ; (Nothing written: it has room)
            beq         @rts
            jmp         code_died
@rts:
            rts
qempty:
            stz         qr
            stz         qw
            lda         #$80
            sta         qr + 1
            sta         qw + 1
            rts

; ---- The task

; Is there a surfer.hl?
code_init:
            lda         #$FF
            sta         mfd
            LDR         r0, s_surferhl
            LDR         r1, statbuf
            jsr         STAT
            bcs         :+
            inc         surfer
:
            rts
; Started, if it isn't.  C = 1: it can't be (said)
code_start:
            lda         tsk
            beq         :+
            clc
            rts
:
            lda         b_q
            bne         @banks
            lda         #1
            jsr         BANKS_ALLOC
            bcc         * + 5
            jmp         @why
            sta         b_q
            lda         #1
            jsr         BANKS_ALLOC
            bcc         * + 5
            jmp         @why
            sta         b_in
@banks:
            jsr         qempty
            lda         #'0'
            jsr         temp_letter                         ; (Its files' names: s_base)
            stz         s_temp_i
            COPYS       s_base, s_temp
            stz         s_basend                            ; (No more arguments)
            lda         surfer
            beq         :+
            lda         #'s'
            sta         s_basend
:
            jsr         PIPE
            bcc         * + 5
            jmp         @why
            sta         map + 1
            stx         efd
            jsr         PIPE
            bcc         * + 5
            jmp         @first
            sta         rfd
            stx         map + 4
            LDR         r0, s_null
            lda         #O_RDWR
            jsr         OPEN
            bcs         @second
            sta         map + 2
            sta         map + 3
            lda         #4
            sta         map
            LDR         r0, s_hylang
            LDR         r1, s_args
            LDR         r2, map
            lda         #SPAWN_NEWGROUP | SPAWN_FDMAP
            jsr         SPAWN
            bcs         @null
            sta         tsk
            lda         map + 2
            jsr         CLOSE
            lda         map + 1
            jsr         CLOSE
            lda         map + 4
            jsr         CLOSE
            stz         in_body
            stz         in_len
            stz         in_len + 1
            lda         surfer
            beq         :+
            lda         #HK_FIRST
            sta         hooks
:
            clc
            rts
@null:
            pha
            lda         map + 2
            jsr         CLOSE
            pla
@second:
            pha
            lda         rfd
            jsr         CLOSE
            lda         map + 4
            jsr         CLOSE
            pla
@first:
            pha
            lda         map + 1
            jsr         CLOSE
            lda         efd
            jsr         CLOSE
            pla
@why:
            pha
            jsr         say_new
            LDR         r0, s_nohylang
            jsr         say_add
            pla
            jmp         say_more_why
; It has gone by itself: that's said
code_died:
            SAY         s_died
            bra         code_kill
; It's stopped, whatever it's at
code_stop:
            SAY         s_codestop
code_kill:
            lda         #1
            sta         heard
            lda         tsk
            beq         @rts
            ldx         #NOTE_KILL
            jsr         NOTE
            lda         efd
            jsr         CLOSE
            lda         rfd
            jsr         CLOSE
:
            stz         r0
            stz         r0 + 1
            lda         tsk
            jsr         WAIT
            bcc         :+
            cmp         #E_INTR
            beq         :-
:
            stz         tsk
            stz         begun
            stz         credit
            stz         asks
            stz         told
            stz         mask
            stz         mask + 1
            stz         hooks
            stz         hk_on
            stz         qbad
            stz         pe_edit
            stz         pe_scroll
            stz         pe_resize
            jsr         qempty
@rts:
            rts

; Waits for something to read, the keys' or the task's, .A/.X ticks at most.  OUT: C = 1, .A: an error
; (Each list keeps its counts from the last call, so what comes between two isn't missed)
code_wait:
            ldy         tsk
            bne         @its
            ldy         kfd
            sty         kwait + 1
            ldy         #1
            sty         kwait
            pha
            LDR         r0, kwait
            pla
            jmp         FD_WAIT
@its:
            ldy         rfd
            sty         waits + 1
            ldy         kfd
            sty         waits + 3
            ldy         #1                                  ; (A script has no keys)
            sty         waits
            ldy         script
            bne         :+
            inc         waits
:
            ldy         mo_on                               ; (The mouse's moves)
            beq         :+
            sty         waits + 5
            inc         waits
:
            pha
            LDR         r0, waits
            pla
            jmp         FD_WAIT

; A buffer of what it's said taken, and what can be sent to it sent.  C = 1: there was something (if it may show: heard, or fresh)
code_pump:
            lda         tsk
            bne         :+
            clc
            rts
:
            LDR         r0, ibuf
            LDR         r1, 255
            lda         rfd
            jsr         READ_NOW
            bcs         @error
            cmp         #0
            beq         @died
            sta         in_n
            stz         in_i
@next:
            ldx         in_i
            cpx         in_n
            beq         @end
            inc         in_i
            lda         ibuf,x
            jsr         code_byte
            lda         tsk
            bne         @next
@end:
            jsr         shown
            jsr         tell_edit
            jsr         drawn_tell
            jsr         tell_rest
            jsr         qsend
            sec
            rts
@error:
            cmp         #E_AGAIN
            beq         @none
            cmp         #E_INTR
            beq         @none
@died:
            jsr         code_died
            sec
            rts
@none:
            jsr         tell_edit
            jsr         drawn_tell
            jsr         tell_rest
            jsr         qsend
            clc
            rts
code_byte:
            ldx         in_body
            bne         @body
            cmp         #LF
            beq         @length
            sec
            sbc         #'0'
            cmp         #10
            bcs         @bad
            sta         t0
            lda         in_len + 1                          ; (* 10)
            cmp         #>(IN_MAX / 8)
            bcs         @bad
            lda         in_len
            sta         t1
            ldx         in_len + 1
            stx         num16
            asl         in_len
            rol         in_len + 1
            asl         in_len
            rol         in_len + 1
            clc
            lda         in_len
            adc         t1
            sta         in_len
            lda         in_len + 1
            adc         num16
            sta         in_len + 1
            asl         in_len
            rol         in_len + 1
            clc
            lda         in_len
            adc         t0
            sta         in_len
            bcc         :+
            inc         in_len + 1
:
            rts
@bad:                                                       ; (It isn't page.hl's: that's gone wrong)
            jmp         code_died
@length:
            lda         in_len
            ora         in_len + 1
            beq         @bad
            lda         in_len + 1
            cmp         #>IN_MAX
            bcs         @bad
            LDR         s, $8000
            inc         in_body
            MOVR        gb, s
            rts
@body:
            tax
            lda         b_in
            sta         $00
            MOVR        s, gb
            txa
            sta         (s)
            inc         gb
            bne         :+
            inc         gb + 1
:
            lda         in_len
            bne         :+
            dec         in_len + 1
:
            dec         in_len
            lda         in_len
            ora         in_len + 1
            bne         @rts
            stz         in_body
            MOVR        s, gb
            lda         #0
            sta         (s)
            jmp         code_said
@rts:
            rts
.bss
gb:         .res        2
.segment "CODE2"

; ---- What it says

bin:
            lda         b_in
            sta         $00
            rts
; A number at s, and the new line after it: .A (.X its high byte)
snum:
            jsr         bin
            stz         num16
            stz         num16 + 1
@next:
            lda         (s)
            beq         @end
            inc         s
            bne         :+
            inc         s + 1
:
            cmp         #LF
            beq         @end
            sec
            sbc         #'0'
            cmp         #10
            bcs         @end
            pha
            lda         num16
            ldx         num16 + 1
            asl         num16
            rol         num16 + 1
            asl         num16
            rol         num16 + 1
            clc
            adc         num16
            sta         num16
            txa
            adc         num16 + 1
            sta         num16 + 1
            asl         num16
            rol         num16 + 1
            pla
            clc
            adc         num16
            sta         num16
            bcc         @next
            inc         num16 + 1
            bra         @next
@end:
            lda         num16
            ldx         num16 + 1
            rts
; A line at s to q, in small letters: 78 characters of it at most
sname:
            jsr         bin
            ldy         #0
@next:
            lda         (s)
            beq         @end
            inc         s
            bne         :+
            inc         s + 1
:
            cmp         #LF
            beq         @end
            cpy         #78
            bcs         @next
            jsr         lower
            sta         (q),y
            iny
            bra         @next
@end:
            lda         #0
            sta         (q),y
            rts
; The text at s to q, .X characters at most.  C = 1: it's longer
stext:
            stx         t0
            jsr         bin
            ldy         #0
:
            lda         (s),y
            sta         (q),y
            beq         @end
            iny
            cpy         t0
            bcc         :-
            lda         (s),y
            beq         :+
            lda         #0
            sta         (q),y
            sec
            rts
:
            sta         (q),y
@end:
            clc
            rts

code_said:
            jsr         bin
            LDR         s, $8001
            lda         $8000
            pha
            jsr         snum
            sta         m_num
            pla
            ldx         #0
@find:
            ldy         says,x
            beq         @rts                                ; (None of its letters)
            cmp         says,x
            beq         @do
            inx
            inx
            inx
            bra         @find
@do:
            lda         says + 1,x
            sta         p
            lda         says + 2,x
            sta         p + 1
            cpx         #SAYS_SEEN                          ; (Most of what it says doesn't show: that it has room, its
            bcc         @go                                 ;   events.  The page isn't drawn again for those)
            sta         heard
            cpx         #SAYS_ANY
            bcc         @go
            jsr         current                             ; (For the page it's of, still here)
            bcc         @go
            ldy         says,x
            cpy         #'g'
            beq         @rts
            ANSWER      s_left
@go:
            jmp         (p)
@rts:
            rts
; Is what it says about the page that's here?  C = 0: yes.  Keeps .X
current:
            lda         told
            beq         @no
            lda         leaving
            bne         @no
            lda         m_num
            cmp         pgn
            beq         @yes
@no:
            sec
            rts
@yes:
            clc
            rts
says:
            .byte       'N'
            .addr       m_next
            .byte       'M'
            .addr       m_mask
            .byte       'n'
            .addr       m_asks
            .byte       'D'
            .addr       m_done
            .byte       'E'
            .addr       m_hooked
SAYS_SEEN   = * - says
            .byte       'A'
            .addr       m_alert
            .byte       'G'
            .addr       m_own
SAYS_ANY    = * - says
            .byte       'g'
            .addr       m_go
            .byte       'V'
            .addr       m_value
            .byte       '='
            .addr       m_set
            .byte       'a'
            .addr       m_attr
            .byte       'b'
            .addr       m_setattr
            .byte       'k'
            .addr       m_look
            .byte       'r'
            .addr       m_read
            .byte       'p'
            .addr       m_path
            .byte       0

; N: it has room for a chunk; how many of the grid's answers it waits for
m_next:
            lda         #1
            sta         credit
            sta         begun
            lda         m_num
            sta         asks
            rts
m_asks:
            jsr         snum
            sta         asks
            rts
; M: the events that are asked for
m_mask:
            jsr         snum
            tay
            jsr         current
            bcs         :+
            sty         mask
            stx         mask + 1
            lda         #1                                  ; (Its pictures may have come before it asked)
            sta         tl_look
:
            jsr         snum
            sta         hooks
            rts
; D: what's done without is to be done
m_done:
            jsr         snum
            ldx         hk_on
            beq         :+
            cmp         hk_seq
            bne         :+
            sta         hk_yes
            rts
:
            tay
            jsr         current
            bcs         @rts
            tya
            and         #7
            tax
            tya
            beq         @rts
            cmp         pd_seq,x
            bne         @rts
            stz         pd_seq,x
            lda         pd_lo,x
            sta         td_rec
            lda         pd_hi,x
            sta         td_rec + 1
            lda         pd_kind,x
            cmp         #DO_TOGGLE
            beq         :+
            sta         todo
            rts
:
            lda         td_rec
            ldx         td_rec + 1
            jmp         toggle
@rts:
            rts
m_hooked:
            jsr         snum
            cmp         hk_seq
            bne         :+
            stz         hk_on
:
            rts
; A: said to its reader
m_alert:
            jsr         say_new
            jsr         bin
            LDR         q, xbuf
            ldx         #TEXT_MAX
            jsr         latin
            LDR         r0, xbuf
            jsr         say_add
            jmp         say_end
; g, G: another page is to be gone to: a page's code's, as a link; its reader's
m_own:
            ldy         #DO_OWN
            bra         :+
m_go:
            ldy         #DO_GO
:
            phy
            LDR         q, gobuf
            ldx         #TEXT_MAX
            jsr         stext
            ply
            sty         todo
            rts

; A file of /ram by its letter, .A: its name, r0
temp_letter:
            pha
            jsr         temp_name
            pla
            sta         s_temp_i
            rts
; ... made: C = 0: sfd; C = 1: .A, the error
temp_open:
            jsr         temp_letter
            jmp         temp_new

; The page's document read, if it isn't what is (its text, say); and what's shown, again
real:
            lda         toks
            beq         @rts
            lda         dfd
            pha
            lda         #$FF
            sta         dfd
            jsr         read_it
            pla
            sta         dfd
            stz         toks
@rts:
            rts
shown:
            lda         have
            beq         @rts
            lda         dfd
            asl
            lda         #1
            bcc         :+
            dec
:
            cmp         toks
            beq         @rts
            sta         toks
            jsr         read_it
            lda         fresh
            bne         @rts
            inc         fresh
@rts:
            rts
; The element cname: .A = SV_*, and it's the record 0.  C = 1: there's none (answered).  Keeps s
named:
            lda         s
            pha
            lda         s + 1
            pha
            jsr         real
            lda         IDML_IDS                            ; (The records there are, at least once)
            bne         :+
            lda         #2
            sta         fresh
            jsr         relay                               ; (Its links looked up: s is another's)
:
            pla
            sta         s + 1
            pla
            sta         s
            LDR         r0, cname
            jsr         lib_IDML_FIND
            bcc         @rts
            QS          s_noelement
            ldx         #<cname
            ldy         #>cname
            jsr         qquote
            QS          s_noent
            jsr         qend
            sec
@rts:
            rts
.macro ELEMENT
            LDR         q, cname
            jsr         sname
            jsr         named
            bcc         * + 3
            rts
.endmacro

; V id: an element's value
m_value:
            ELEMENT
            cmp         #SV_INPUT
            beq         @input
            cmp         #SV_FORM
            beq         @form
            lda         #'v'
            jsr         temp_open
            bcs         @bad
            lda         sfd
            ldx         #SV_TEXT
            jsr         lib_IDML_SAVE
            jsr         close_sfd
            bcs         @bad
            ANSWER      s_ansfile
@bad:
            jmp         ans_error
@form:
            ldx         #0
            jsr         lib_LAYOUT_FORM
            QS          s_ans
            jsr         qform
            jmp         qend
@input:
            stz         rec + 1
            ATTR_IS     s_type, s_check
            php
            LDR         r0, cname
            jsr         lib_LAYOUT_ID
            bcc         :+
            ldx         #0                                  ; (The document's: the record 0)
:
            plp
            beq         @check
            jsr         val_now
            bcc         :+
            stz         rec + 1                             ; (FIND's element)
:
            QS          s_ans
            jsr         qval_out
            jmp         qend
@check:
            jsr         val_get
            jsr         ticked
            bne         :+
ans_nil:
            ANSWER      s_ansnil
:
            ANSWER      s_anst

; = id, a letter and a text: an element's value from now on: s the text, t T, n nothing, l IDML
m_set:
            ELEMENT
            pha
            jsr         bin
            lda         (s)
            sta         m_kind
            inc         s
            bne         :+
            inc         s + 1
:
            pla
            cmp         #SV_INPUT
            bne         @content
            lda         m_kind
            cmp         #'l'
            bne         input_set
            ANSWER      s_badinput
@content:
            lda         #'w'
            jsr         temp_open
            bcs         @bad
            lda         m_kind
            cmp         #'n'
            beq         @written
            cmp         #'t'
            bne         @char
            lda         #'T'
            jsr         oput
            bra         @written
@char:
            jsr         bin
            lda         (s)
            beq         @written
            inc         s
            bne         :+
            inc         s + 1
:
            ldy         m_kind
            cpy         #'l'
            beq         :+
            jsr         oputc
            bra         @char
:
            jsr         oput
            bra         @char
@written:
            jsr         oflush
            bcs         @close
            lda         sfd
            jsr         rewind
            ldy         sfd
            ldx         #SV_CONTENT
            jsr         change
            lda         cg_fd
            jmp         CLOSE
@close:
            jsr         close_sfd
@bad:
            jmp         ans_error

; An input's: what's typed in it, if it's one that can be; else its attribute
input_set:
            lda         m_kind
            cmp         #'s'
            beq         :++
            cmp         #'t'
            beq         :+
            LDR         s, s_nothing
            bra         :++
:
            LDR         s, s_tee
:
            stz         rec + 1
            ATTR_IS     s_type, s_hidden
            beq         input_attr
            stz         rec + 1
            ATTR_IS     s_type, s_button
            beq         input_attr
            LDR         r0, cname
            jsr         lib_LAYOUT_ID
            bcs         input_attr
            pha
            phx
            LDR         q, xbuf
            ldx         #VAL_MAX
            jsr         stext
            bcs         @long
            LDR         s, xbuf
            LDR         q, vbuf
            ldx         #VAL_MAX
            jsr         latin
            plx
            pla
            jsr         val_set
            jmp         ans_nil
@long:
            plx
            pla
too_long:
            ANSWER      s_ranged
input_attr:
            LDR         q, xbuf
            ldx         #TEXT_MAX
            jsr         stext
            bcs         too_long
            LDR         r0, s_value
            LDR         r1, xbuf
attr_set:
            ldx         #SV_ATTR
            jmp         change

; a id, name: an attribute
m_attr:
            ELEMENT
            LDR         q, aname
            jsr         sname
            stz         rec + 1
            LDR         r0, aname
            jsr         attr
            bcs         ans_none
            QS          s_ans
            LDR         vput, qput
            LDR         r0, aname
            jsr         at_out
            jmp         qend
ans_none:
            jmp         ans_nil
; b id, name, and - or + and a text: an attribute taken away, or another
m_setattr:
            ELEMENT
            pha
            LDR         q, aname
            jsr         sname
            jsr         bin
            lda         (s)
            sta         m_kind
            inc         s
            bne         :+
            inc         s + 1
:
            pla
            cmp         #SV_INPUT
            bne         @attr
            ldx         #0                                  ; (An input's value: set-value's)
:
            lda         aname,x
            cmp         s_value,x
            bne         @attr
            inx
            cmp         #0
            bne         :-
            lda         #'n'
            ldx         m_kind
            cpx         #'+'
            bne         :+
            lda         #'s'
:
            sta         m_kind
            jmp         input_set
@attr:
            LDR         q, xbuf
            ldx         #TEXT_MAX
            jsr         stext
            bcc         * + 5
            jmp         too_long
            LDR         r0, aname
            LDR         r1, xbuf
            lda         m_kind
            cmp         #'+'
            bne         * + 5
            jmp         attr_set
            stz         r1
            stz         r1 + 1
            jmp         attr_set

; surf's: where the mouse is, and the pictures that have come, told to its code
drawn_tell:
            lda         drawn
            beq         :+
            jsr         mouse_pump
            jmp         pic_tell
:
            rts

; The document with FIND's element changed (SAVE's .X, .Y, r0, r1) written, and read: it's the page's from now on.  Answered
change:
            stx         cg_how
            sty         cg_fd
            MOVR        cg_r0, r0
            MOVR        cg_r1, r1
            jsr         remake
            bcs         :+
            lda         #2
            sta         fresh
            sta         changed
            lda         drawn
            beq         @nil
            jsr         pics_reread
@nil:
            jmp         ans_nil
:
            rts
; ... C = 1: it couldn't be (answered), and it's as it was
remake:
            lda         mfile
            eor         #'x' ^ 'y'
            jsr         temp_open
            bcs         @bad
            MOVR        r0, cg_r0
            MOVR        r1, cg_r1
            lda         sfd
            ldx         cg_how
            ldy         cg_fd
            jsr         lib_IDML_SAVE
            bcs         @close
            lda         mfd
            pha
            lda         sfd
            sta         mfd
            jsr         real_it
            bcs         @wrong
            pla
            bmi         :+
            jsr         CLOSE
:
            lda         mfile
            eor         #'x' ^ 'y'
            sta         mfile
            clc
            rts
@wrong:
            jsr         ans_wrong
            pla
            sta         mfd
            jsr         close_sfd
            jsr         real_it
            sec
            rts
@close:
            jsr         close_sfd
@bad:
            jsr         ans_error
            sec
            rts
real_it:
            lda         dfd
            pha
            lda         #$FF
            sta         dfd
            jsr         read_it
            ply
            sty         dfd
            stz         toks
            rts
; Why READ wouldn't have it (.A, r0), answered
ans_wrong:
            cmp         #E_INVAL
            bne         ans_error
            MOVR        cg_r0, r0
            QS          s_ansbad
            ldx         cg_r0
            ldy         cg_r0 + 1
            jsr         qquote
            QS          s_inval
            jmp         qend
; The error .A
ans_error:
            pha
            LDR         r0, tl_msg
            pla
            jsr         ERRSTR
            QS          s_ansbad
            ldx         #<tl_msg
            ldy         #>tl_msg
            jsr         qquote
            QS          s_ioerr
            jmp         qend

; What's at s, all of it, to the file w: C = 1: .A, why not
to_file:
            lda         #'w'
            jsr         temp_open
            bcs         @rts
@char:
            jsr         bin
            lda         (s)
            beq         @end
            jsr         oput
            inc         s
            bne         @char
            inc         s + 1
            bra         @char
@end:
            jsr         oflush
            bcs         close_sfd
            lda         sfd
            jsr         rewind
            clc
@rts:
            rts
; Keeps .A and C
close_sfd:
            php
            pha
            lda         sfd
            jsr         CLOSE
            pla
            plp
            rts

; k IDML: looks laid over the page's, under its reader's
m_look:
            lda         nolooks
            bne         @none
            jsr         to_file
            bcs         ans_error
            lda         #2
            sta         toks
            lda         sfd
            jsr         lib_IDML_READ
            bcs         @wrong
            jsr         close_sfd
            jsr         lib_IDML_LOOKS_ADD
            jsr         own_looks
            lda         #2
            sta         fresh
            sta         changed
@none:
            jmp         ans_nil
@wrong:
            jsr         close_sfd
            jmp         ans_wrong

; r IDML: a document as a list
m_read:
            jsr         to_file
            bcs         @error
            lda         #2
            sta         toks
            lda         sfd
            jsr         lib_IDML_READ
            jsr         close_sfd
            bcc         :+
            jmp         ans_wrong
:
            lda         #'v'
            jsr         temp_open
            bcs         @error
            lda         sfd
            ldx         #SV_LIST
            jsr         lib_IDML_SAVE
            jsr         close_sfd
            bcs         @error
            ANSWER      s_ansfile
@error:
            jmp         ans_error

; p SURF: where that is, for the task to read or write it itself: only on the host the page is from
m_path:
            jsr         set_raw
            lda         #1
            sta         quiet
            sta         bypage
            jsr         parse
            bcs         @bad
            lda         cur
            cmp         #'g'
            bne         @other
            ldx         #0
:
            lda         new,x
            cmp         cur,x
            bne         @other
            inx
            cpx         new_at
            bcc         :-
            lda         cur,x
            cmp         #'/'
            bne         @other
            jsr         to_path
            bcs         @bad
            stz         quiet
            stz         bypage
            QS          s_anslist
            ldx         #<new
            ldy         #>new
            jsr         qquote
            jsr         qspace
            ldx         #<hpath
            ldy         #>hpath
            jsr         qquote
            jsr         qclose
            jmp         qend
@other:
            ldx         #<s_otherhost
            ldy         #>s_otherhost
            bra         :+
@bad:
            ldx         #<s_notsurf
            ldy         #>s_notsurf
:
            stz         quiet
            stz         bypage
            jmp         qanswer

; ---- What it's told

; Does the page's code ask for the event .A?  C = 0: yes
wants:
            and         mask
            beq         wants_no
wants_it:
            lda         told
            beq         wants_no
            clc
            rts
wants_no:
            sec
            rts
wants_hi:
            and         mask + 1
            beq         wants_no
            bra         wants_it

; rec's id, or its name: nbuf.  C = 1: it has none
rec_id:
            jsr         ready
field_id:
            LDR         r0, s_id
            jsr         attr
            bcc         :+
            LDR         r0, s_name
            jsr         attr
            bcs         @rts
:
            cmp         #1                                  ; (An empty one's none)
            bcc         @none
            ldy         #0
:
            lda         (r0),y
            jsr         lower
            sta         nbuf,y
            beq         @good
            iny
            cpy         #78
            bne         :-
            lda         #0
            sta         nbuf,y
@good:
            clc
@rts:
            rts
@none:
            sec
            rts

; An event of the thing .A/.X, with no data, named at .X/.Y after: by way of s
tell_bare:
            sta         rec
            stx         rec + 1
            jsr         rec_id
            bcs         @rts
            QS          s_event1
            lda         pgn
            jsr         qnum
            jsr         qspace
            jsr         qid
            ldx         s
            ldy         s + 1
            jsr         qputs
            jmp         qend
@rts:
            rts
; What's typed in rec, now: its :change
tell_change:
            lda         #EV_CHANGE
            jsr         wants
            bcs         @rts
            jsr         tell_edit
            jsr         rec_id
            bcs         @rts
            LDR         s, s_change
            jmp         tell_value
@rts:
            rts
; The typing's, if there's been some: its :edit
tell_edit:
            lda         pe_edit
            beq         @rts
            stz         pe_edit
            lda         #EV_EDIT
            jsr         wants
            bcs         @rts
            lda         rec
            pha
            lda         rec + 1
            pha
            MOVR        rec, ed_rec
            jsr         rec_id
            bcs         :+
            LDR         s, s_edit
            jsr         tell_value
:
            pla
            sta         rec + 1
            pla
            sta         rec
@rts:
            rts
tell_value:
            QS          s_event1
            lda         pgn
            jsr         qnum
            jsr         qspace
            jsr         qid
            ldx         s
            ldy         s + 1
            jsr         qputs
            lda         rec
            ldx         rec + 1
            ldy         #IR_KIND
            jsr         rec_at
            cmp         #IK_CHECK
            php
            lda         rec
            ldx         rec + 1
            plp
            beq         @check
            jsr         qval
            jmp         qend
@check:
            jsr         val_get
            jsr         ticked
            beq         :+
            QS          s_tee
            jmp         qend
:
            QS          s_nil
            jmp         qend
; Where the page is, or how large it's shown, if that's changed, once there's room
tell_rest:
            lda         qr
            cmp         qw
            bne         @rts
            lda         pe_resize
            beq         @scroll
            stz         pe_resize
            QS          s_event1
            lda         pgn
            jsr         qnum
            QS          s_resize
            lda         cols
            jsr         qnum
            bra         @lines
@scroll:
            lda         pe_scroll
            beq         @rts
            stz         pe_scroll
            QS          s_event1
            lda         pgn
            jsr         qnum
            QS          s_scroll
            lda         top
            ldx         top + 1
            jsr         qnum16
@lines:
            jsr         qspace
            lda         height
            jsr         qnum
            lda         #'}'
            jsr         qput
            jmp         qend
@rts:
            rts
; The page has been drawn: is it another part of it?
saw_top:
            lda         top
            cmp         last_top
            bne         :+
            lda         top + 1
            cmp         last_top + 1
            beq         @rts
:
            MOVR        last_top, top
            lda         #EV_SCROLL
            jsr         wants
            bcs         @rts
            inc         pe_scroll
@rts:
            rts

; FORM's inputs, one after another, those that count: C = 0: nbuf its name, and val_out its value, or Z = 1 a check that's ticked;
; C = 1: no more
field_next:
            jsr         lib_LAYOUT_FIELD
            bcc         :+
            rts
:
            sta         last
            stx         last + 1
            stz         rec + 1
            jsr         field_id
            bcs         field_next
            ldx         #4                                  ; (One it's been given isn't its)
:
            lda         nbuf,x
            cmp         s_auto,x
            bne         :+
            dex
            bpl         :-
            bra         field_next
:
            stz         rec + 1
            ATTR_IS     s_type, s_button
            beq         field_next
            stz         rec + 1
            ATTR_IS     s_type, s_check
            php
            lda         last
            ldx         last + 1
            plp
            bne         @text
            jsr         val_get
            jsr         ticked
            beq         field_next
            lda         #0
            clc
            rts
@text:
            jsr         val_now
            lda         #1
            clc
            rts
; ... of all of them, as hylang makes its hash
qform:
            QS          s_phash
@next:
            jsr         field_next
            bcc         :+
            jmp         qclose
:
            php
            jsr         qspace
            jsr         qid
            plp
            beq         @check
            jsr         qval_out
            bra         @next
@check:
            QS          s_tee
            bra         @next

; ---- Its reader's code asked: is what's done without to be done?

; .A: which; C = 1: it isn't asked for.  C = 0: the call is begun, and what's to be told goes in it, then hk_wait
hk_start:
            ldx         surfer
            beq         @no
            pha
            ldx         tsk
            bne         :+
            jsr         code_start                          ; (It died: another)
:
            pla
            and         hooks
            beq         @no
            jsr         seq_next
            sta         hk_seq
            sta         hk_on
            stz         hk_yes
            QS          s_hook
            lda         hk_seq
            jsr         qnum
            jsr         qspace
            clc
            rts
@no:
            sec
            rts
; C = 0: yes; C = 1: no.  If it doesn't say in time, or dies, or Ctrl-C comes, no, and it's stopped
hk_wait:
            jsr         qend
            ldx         #0                                  ; (What it asks meanwhile may use these)
:
            lda         new,x
            sta         kept,x
            inx
            cpx         #new_at + 1 - new
            bne         :-
            MOVR        kept_rec, rec
            MOVR        kept_rec + 2, button
            jsr         TICKS
            sta         hk_t
            stx         hk_t + 1
@next:
            lda         noted
            bne         @note
            lda         #0
            tax
            jsr         code_wait
            jsr         code_pump
            php
            lda         hk_on
            beq         @have
            lda         tsk
            beq         @have
            plp
            bcs         @next
            jsr         TICKS
            sec
            sbc         hk_t
            tay
            txa
            sbc         hk_t + 1
            cmp         #>HOOK_WAIT
            bcs         @late
            lda         #200
            ldx         #0
            jsr         code_wait
            bra         @next
@late:
            SAY         s_nohook
            jsr         code_kill
            bra         @no
@note:
            jsr         unnote
            jsr         code_stop
            bra         @no
@have:
            plp
            lda         tsk
            beq         @no
            jsr         @back
            lda         hk_yes
            beq         :+
            clc
            rts
@no:
            jsr         @back
:
            sec
            rts
@back:
            ldx         #0
:
            lda         kept,x
            sta         new,x
            inx
            cpx         #new_at + 1 - new
            bne         :-
            MOVR        rec, kept_rec
            MOVR        button, kept_rec + 2
            rts
; Is new to be gone to, by the verb at .X/.Y?  C = 0: yes
hk_open:
            phx
            phy
            lda         #HK_OPEN
            jsr         hk_start
            ply
            plx
            bcs         @yes
            jsr         qputs
            ldx         #<new
            ldy         #>new
            jsr         qquote
            jsr         qclose
            jmp         hk_wait
@yes:
            clc
            rts
; It couldn't be fetched (it's been said): is that to be shown?
hk_failed:
            lda         #HK_FAILED
            jsr         hk_start
            bcs         @rts
            QS          s_hfailed
            ldx         #<new
            ldy         #>new
            jsr         qquote
            jsr         qspace
            ldx         #<said
            ldy         #>said
            jsr         qlatin
            jsr         qclose
            jsr         hk_wait
            bcc         @rts
            stz         said_n
@rts:
            sec
            rts
; .A, one with nothing to tell, by its name at .X/.Y
hk_plain:
            phx
            phy
            jsr         hk_start
            ply
            plx
            bcs         @yes
            jsr         qputs
            jmp         hk_wait
@yes:
            clc
            rts
; A key: C = 1: it's done with
hk_key:
            lda         tsk
            beq         @yes
            lda         #HK_KEY
            and         hooks
            beq         @yes
            jsr         seq_next
            sta         hk_seq
            sta         hk_on
            stz         hk_yes
            QS          s_hookkey
            lda         hk_seq
            jsr         qnum
            jsr         qspace
            lda         key
            pha
            jsr         qnum
            jsr         hk_wait
            pla
            sta         key
            rts
@yes:
            clc
            rts

; ---- Pages

; The page has been read: its code, if it has some, is to run, once it's shown
code_page:
            stz         pcode
            stz         mask
            stz         mask + 1
            stz         ncodes
            stz         pe_edit
            stz         pe_scroll
            stz         pe_resize
            stz         ov_id                               ; (What it was over has gone)
            MOVR        last_top, top
            lda         source
            ora         istext
            beq         * + 5
            jmp         @none
@code:                                                      ; Its texts, each to a file
            lda         ncodes
            jsr         lib_IDML_CODE
            bcs         @have
            lda         ncodes
            clc
            adc         #'A'
            jsr         temp_open
            bcc         * + 5
            jmp         @bad
            lda         sfd
            ldx         #SV_TEXT
            jsr         lib_IDML_SAVE
            jsr         close_sfd
            bcs         @bad
            inc         ncodes
            lda         ncodes
            cmp         #CODES_MAX
            bcc         @code
@have:
            lda         ncodes
            beq         @none
            inc         pcode
            LDR         r0, s_nothing                       ; An id for all that can be acted on
            jsr         lib_IDML_FIND
            lda         #'x'
            sta         mfile
            stz         cg_how
            jsr         remake
            bcs         @none
@tell:
            jsr         code_start
            bcs         @rts
            inc         pgn
            bne         :+
            inc         pgn
:
            lda         #EV_FIRST
            sta         mask
            lda         #1
            sta         told
            ldx         #<s_page
            ldy         #>s_page
            jsr         qbegin
            ldx         #<cur
            ldy         #>cur
            jsr         qquote
            jsr         qspace
            lda         ncodes
            jsr         qnum
            jmp         qend
@bad:
            jmp         say_cur
@none:
            stz         ncodes
            lda         surfer
            bne         @tell
@rts:
            rts

; The page is being left, for new: its code has a second to have done with what it's at, or it's stopped
code_leave:
            stz         todo
            lda         told
            beq         @doc
            inc         leaving
            lda         begun
            beq         @tell
            jsr         TICKS
            sta         hk_t
            stx         hk_t + 1
@next:
            lda         #0
            tax
            jsr         code_wait
            jsr         code_pump
            lda         tsk
            beq         @gone
            lda         credit
            bne         @tell
            jsr         TICKS
            sec
            sbc         hk_t
            tay
            txa
            sbc         hk_t + 1
            bne         @busy
            cpy         #LEAVE_WAIT
            bcs         @busy
            lda         #40
            ldx         #0
            jsr         code_wait
            bra         @next
@busy:
            jsr         code_kill
            bra         @gone
@tell:
            QS          s_leaves
            ldx         #<new
            ldy         #>new
            jsr         qquote
            jsr         qend
@gone:
            stz         told
            stz         leaving
@doc:
            stz         pcode
            lda         mfd
            bmi         :+
            jsr         CLOSE
            lda         #$FF
            sta         mfd
:
            rts

; What's to be done now, if anything is.  C = 1: something was
do_todo:
            lda         todo
            bne         :+
            clc
            rts
:
            stz         todo
            pha
            jsr         ready
            MOVR        rec, td_rec
            pla
            cmp         #DO_LINK
            beq         @link
            cmp         #DO_SUBMIT
            beq         @submit
            pha
            LDR         s, gobuf
            jsr         set_raw
            pla
            eor         #DO_OWN
            sta         bypage
            jsr         visit_raw
@rts:
            sec
            rts
@link:
            jsr         follow
            bra         @rts
@submit:
            MOVR        button, rec
            inc         direct
            jsr         submit
            stz         direct
            bra         @rts

; (A script's) What the last command began is done: the code has room, and waits for nothing; or 40 s have gone
code_settle:
            jsr         TICKS
            sta         gb2
            stx         gb2 + 1
@next:
            lda         tsk
            beq         @rts
            lda         noted
            bne         @rts
            lda         #0
            tax
            jsr         code_wait
            jsr         code_pump
            php
            jsr         do_todo
            bcs         @on
            plp
            bcs         @next
            lda         credit
            beq         @wait
            lda         asks
            bne         @wait
            lda         qr
            cmp         qw
            beq         @rts
@wait:
            jsr         TICKS
            sec
            sbc         gb2
            tay
            txa
            sbc         gb2 + 1
            cmp         #>IDLE_WAIT
            bcs         @rts
            lda         #200
            ldx         #0
            jsr         code_wait
            bra         @next
@on:
            plp
            bra         @next
@rts:
            rts

; Ctrl-C, while the page's code is at something: that's what it stops.  C = 1: it wasn't
code_break:
            lda         tsk
            beq         @no
            lda         told
            beq         @no
            lda         credit
            bne         @no
            stz         noted
            jsr         code_stop
            clc
            rts
@no:
            sec
            rts
; The program's end
code_end:
            lda         tsk
            beq         :+
            lda         #HK_END
            and         hooks
            beq         :+
            stz         noted
            lda         #HK_END
            ldx         #<s_hend
            ldy         #>s_hend
            jsr         hk_plain
:
            jsr         code_kill
            lda         mfd
            bmi         :+
            jsr         CLOSE
:
            rts
; ... its files, once they're closed
code_files:
            ldx         #0
@file:
            lda         letters,x
            beq         @rts
            phx
            jsr         temp_letter
            jsr         REMOVE
            plx
            inx
            bra         @file
@rts:
            rts
.bss
gb2:        .res        2

.include "glyphs.inc"
.include "files.inc"

; surf's own
.data
            SURFERS     up
            SURFERS     down
            SURFERS     act
            SURFERS     edit_over
            SURFERS     forget
            SURFERS     measure
            SURFERS     tl_warn
            SURFERS     tl_puts
            SURFERS     clamp
.include "vera.inc"
.include "pic.inc"
.endscope
