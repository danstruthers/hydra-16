; ****************************************************************************
; vera.inc - surf's own (docs/design/plans/GRID.md, step 7): the Vera X's screen and its mouse; in code.inc's scope and bank
;
; surf draws as textsurf does on that screen, in its console's window: the text layer's characters.  What's here:
;   The screen's mode, its text, and the pointer: as surf has them (state_put), and as they were at the end.  A page's
;   pictures are on layer 0's bitmap, behind the text (mode 40x30 is bitmap 320 8's size): pic.inc's.
;   The mouse's buttons, which the console reports among the keys (CSI < B ; X ; Y M or m, xterm's), at the window's own cells.
;   Its moves, which the console doesn't: /dev/vid/mouse's, read only while a page wants :over or :out, or surfer.hl :mouse.
;   They're the screen's cells, so where the window is there has to be known: it has all of it, or a click says (org_x).

EV_OVER         = 8                                         ; (mask + 1)
EV_OUT          = 16
HK_MOUSE        = 128
STATE_MAX       = 200                                       ; What /dev/vid/ctl says

.bss
vs_on:      .res        1                                   ; <> 0: the screen's surf's: it's to be put back
vs_40:      .res        1                                   ; <> 0: 40 columns
ctl_was:    .res        STATE_MAX                           ; /dev/vid/ctl and mousectl, as they were ...
ptr_was:    .res        32
ctl_now:    .res        STATE_MAX                           ;   and as they are
st_want:    .res        2                                   ; (state_put's: a state wanted, the file, the word)
st_file:    .res        2
st_word:    .res        2
st_n:       .res        1
st_fd:      .res        1

mk_c:       .res        1                                   ; A report: a character ...
mk_n:       .res        3                                   ;   its button, column and row ...
mk_f:       .res        1                                   ;   M: pressed, m: let go
mbtn:       .res        1                                   ; The buttons that are down, Plan 9's
mpress:     .res        1                                   ; What's told: them, and the wheel's
mo_fd:      .res        1                                   ; /dev/vid/mouse, or 0
mo_rec:     .res        49
mo_x:       .res        1                                   ; The mouse's cell of the screen ...
mo_y:       .res        1
mo_down:    .res        2                                   ;   and where a button was last down ...
mo_seen:    .res        1                                   ;   <> 0: which where_is hasn't used
org_all:    .res        1                                   ; <> 0: the window has all of the screen
org_x:      .res        1                                   ; The window's first cell there ($FF: it isn't known)
org_y:      .res        1
px:         .res        1                                   ; The mouse's cell in the window ($FF: it isn't in it)
py:         .res        1
pe_mouse:   .res        1                                   ; <> 0: surfer.hl's to be told
ov_id:      .res        80                                  ; What a page's been told the mouse is over: an id
ov_new:     .res        80
at_act:     .res        2                                   ; cell_at's: the records
at_id:      .res        2

.data
s_vidctl:   .byte       "/dev/vid/ctl", 0
s_vidmctl:  .byte       "/dev/vid/mousectl", 0
s_vidmouse: .byte       "/dev/vid/mouse", 0
s_wctl:     .byte       "/dev/wctl", 0
s_novera:   .byte       "there's no Vera X: textsurf shows the grid on any terminal", 0
s_elsewhere: .byte      "this isn't the Vera X's screen: run it there, or textsurf here", 0
s_in80:     .byte       "mode 80x60", LF, "bitmap off", LF, "text on", LF, 0
s_in40:     .byte       "mode 40x30", LF, "bitmap off", LF, "text on", LF, 0
s_ptron:    .byte       "pointer on", LF, 0
s_wmode:    .byte       "mode ", 0
s_wbitmap:  .byte       "bitmap ", 0
s_wtext:    .byte       "text ", 0
s_wpointer: .byte       "pointer ", 0
s_mson:     .byte       ESC, "[?1000h", ESC, "[?1006h", 0
s_msoff:    .byte       ESC, "[?1006l", ESC, "[?1000l", 0
s_mouse:    .byte       ":mouse {", 0
s_over:     .byte       ":over NIL", 0
s_out:      .byte       ":out NIL", 0

.segment "CODE2"
; ---- The screen

; Is it the Vera X's that this is on?  C = 1: no, and that's said
vera_open:
            stz         vs_on
            stz         mo_fd
            LDR         r0, s_vidctl
            LDR         s, ctl_was
            ldx         #STATE_MAX - 1
            jsr         file_in
            bcs         @none
            LDR         r0, s_vidmctl
            LDR         s, ptr_was
            ldx         #31
            jsr         file_in
            bcs         @none
            jsr         measure
            lda         vera
            beq         @other
            clc
            rts
@none:
            LDR         r0, s_novera
            bra         @say
@other:
            LDR         r0, s_elsewhere
@say:
            jsr         tl_warn
            sec
            rts
; The screen as surf has it
vera_start:
            inc         vs_on
            stz         vs_40
            jsr         glyphs_begin
            jsr         pics_begin
            jsr         state_80
            LDR         st_want, s_ptron
            jsr         ptr_put
            LDR         r0, s_mson
            jsr         tl_puts
            jmp         tl_flush
state_80:
            LDR         st_want, s_in80
            bra         state_put
; ... and as it was
vera_end:
            lda         vs_on
            beq         @rts
            stz         vs_on
            LDR         r0, s_msoff
            jsr         tl_puts
            jsr         tl_flush
            jsr         glyphs_end
            LDR         st_want, ptr_was
            jsr         ptr_put
            LDR         st_want, ctl_was
            jsr         state_put
            jmp         pics_end
@rts:
            rts
; m: 40 columns, or 80 again.  (What's written next makes the console see the mode's another: it paints the window, and says it's
; another size, KEY_RESIZE)
mode_key:
            lda         vs_40
            eor         #1
            sta         vs_40
            stz         vs_bm
            stz         org_all                             ; (Till its size is known: no pictures)
            stz         map_of
            lda         #1
            sta         pal_dirty
            jsr         mode_state
            jsr         forget
            LDR         r0, s_clear
            jsr         tl_puts
            jmp         tl_flush

; The mode, the bitmap and the text (a mode's own put the others as they are at first, so it's before them), or the pointer, made
; as the state st_want has them, where they aren't
state_put:
            LDR         st_file, s_vidctl
            LDR         st_word, s_wmode
            jsr         word_put
            LDR         st_word, s_wbitmap
            jsr         word_put
            LDR         st_word, s_wtext
            bra         word_put
ptr_put:
            LDR         st_file, s_vidmctl
            LDR         st_word, s_wpointer
; The line of st_want that starts with st_word written to st_file, if the file's isn't that
word_put:
            MOVR        r0, st_file
            LDR         s, ctl_now
            ldx         #STATE_MAX - 1
            jsr         file_in
            bcs         @rts
            MOVR        s, st_want
            jsr         line_of
            bcs         @rts
            MOVR        q, s
            LDR         s, ctl_now
            jsr         line_of
            bcs         @rts
            ldy         #$FF
:
            iny
            lda         (q),y
            cmp         (s),y
            bne         @write
            cmp         #LF
            bne         :-
@rts:
            rts
@write:
            ldy         #$FF
:
            iny
            lda         (q),y
            beq         :+
            cmp         #LF
            bne         :-
:
            sty         st_n
            MOVR        r0, st_file
            lda         #O_WRITE
            jsr         OPEN
            bcs         @rts
            sta         st_fd
            MOVR        r0, q
            lda         st_n
            sta         r1
            stz         r1 + 1
            lda         st_fd
            jsr         WRITE
            lda         st_fd
            jmp         CLOSE
; s: the line of the text there that starts with st_word.  C = 1: there's none
line_of:
            MOVR        p, st_word
@line:
            ldy         #0
:
            lda         (p),y
            beq         @yes
            cmp         (s),y
            bne         @next
            iny
            bne         :-
@next:
            lda         (s)
            beq         @no
            inc         s
            bne         :+
            inc         s + 1
:
            cmp         #LF
            bne         @next
            bra         @line
@yes:
            clc
            rts
@no:
            sec
            rts
; The file at r0, .X bytes of it at most, at s, and a 0.  C = 1: it can't be read
file_in:
            stx         st_n
            lda         #O_READ
            jsr         OPEN
            bcs         @rts
            sta         st_fd
            MOVR        r0, s
            lda         st_n
            sta         r1
            stz         r1 + 1
            lda         st_fd
            jsr         READ
            php
            tay
            lda         #0
            sta         (s),y
            lda         st_fd
            jsr         CLOSE
            plp
@rts:
            rts

; The window has another size (sized): is it all of the screen, but for the console's three rows?
vera_sized:
            stz         org_x
            stz         mo_seen
            lda         #2
            sta         org_y
            sta         org_all
            ldx         #57
            lda         vs_40
            beq         :+
            ldx         #27
:
            cpx         lines
            beq         :+
            stz         org_all
            lda         #$FF
            sta         org_x
:
            lda         #$FF
            sta         px
            inc         ov_look
            sta         pic_dirty
            rts

; ---- What's in the window at the column .X and the row .Y, from 0: at_act and at_id, records, or 0
cell_at:
            stx         mk_c
            stz         at_act
            stz         at_act + 1
            stz         at_id
            stz         at_id + 1
            tya
            beq         @rts                                ; (The page's SURF)
            cmp         height
            beq         :+
            bcs         @rts
:
            ldx         have
            beq         @rts
            clc
            adc         top
            tay
            lda         top + 1
            adc         #0
            tax
            tya                                             ; (- 1)
            bne         :+
            dex
:
            dec
            sta         ca_row
            stx         ca_row + 1
            jsr         pic_at
            bcc         @rts
            lda         ca_row
            ldx         ca_row + 1
            jsr         lib_LAYOUT_ROW
@run:
            bcs         @rts
            lda         mk_c
            sec
            sbc         IDML_X
            bcc         @rts
            cmp         IDML_LEN
            bcc         @here
            jsr         lib_LAYOUT_NEXT
            bra         @run
@here:
            MOVR        at_act, IDML_ACT
            MOVR        at_id, IDML_ID
@rts:
            rts

; ---- The buttons

; A key: is it the first of a report of the mouse's?  C = 1: it was, and that's done; C = 0: it's a key (what was read after it
; comes next: pend)
mouse_key:
            jsr         blink_show
            lda         key
            cmp         #ESC
            bne         @no
            jsr         more
            bcs         @no
            cmp         #'['
            bne         @one
            jsr         more
            bcs         @open
            cmp         #'<'
            bne         @two
            ldx         #0
@number:
            stz         mk_n,x
@digit:
            phx
            jsr         more
            plx
            bcs         @done                               ; (It's cut: nothing)
            cmp         #'0'
            bcc         @end
            cmp         #'9' + 1
            bcs         @end
            and         #$0F
            pha
            lda         mk_n,x                              ; (* 10)
            asl
            asl
            adc         mk_n,x
            asl
            sta         mk_n,x
            pla
            clc
            adc         mk_n,x
            sta         mk_n,x
            bra         @digit
@end:
            inx
            cpx         #3
            bcc         @number
            sta         mk_f
            jsr         reported
@done:
            stz         key
            sec
            rts
@two:
            sta         pend + 1
            lda         #2
            bra         :+
@open:
            lda         #1
:
            sta         pend_n
            lda         #'['
            sta         pend
@no:
            clc
            rts
@one:
            sta         pend
            lda         #1
            sta         pend_n
            clc
            rts
; The next that's come: .A; C = 1: there's nothing
more:
            LDR         r0, mk_c
            LDR         r1, 1
            lda         kfd
            jsr         READ_NOW
            bcs         @rts
            cmp         #1
            lda         mk_c
            bcs         :+
            sec
            rts
:
            clc
@rts:
            rts

; A report: mk_n, mk_f
reported:
            dec         mk_n + 1                            ; (From 0)
            dec         mk_n + 2
            lda         mk_n                                ; (Without Shift, Alt and Ctrl)
            and         #$43
            tax
            lda         #8
            cpx         #64
            beq         @wheel
            asl
            cpx         #65
            beq         @wheel
            lda         #1
            cpx         #0
            beq         @button
            asl
            dex
            beq         @button
            asl
            dex
            beq         @button
            rts
@wheel:
            sta         mpress
            bra         @pressed
@button:
            sta         mpress
            ldx         mk_f
            cpx         #'M'
            beq         :+
            trb         mbtn
            inc         pe_mouse                            ; (Let go: only told)
            dec         owed
            rts
:
            tsb         mbtn
            jsr         where_is
@pressed:
            jsr         hk_mouse
            bcs         @rts
            lda         mpress
            cmp         #1
            beq         clicked
            and         #8 | 16
            beq         @rts
            ldx         top                                 ; (Three rows; none: there's nothing to draw)
            phx
            ldx         top + 1
            phx
            cmp         #8
            beq         @up
            lda         #3
            jsr         down
            bra         :+
@up:
            lda         #3
            jsr         up
:
            plx
            pla
            cpx         top + 1
            bne         @rts
            cmp         top
            bne         @rts
            dec         owed
@rts:
            rts

; The left button, at the cell mk_n + 1, + 2: what's there is chosen, and acted on.  What was being typed is done with
clicked:
            stz         said_n
            stz         asking
            jsr         ready
            ldx         mk_n + 1
            ldy         mk_n + 2
            jsr         cell_at
            lda         editing
            beq         @act
            lda         at_act
            cmp         ed_rec
            bne         :+
            lda         at_act + 1
            cmp         ed_rec + 1
            beq         @rts                                ; (In it already)
:
            lda         at_act
            pha
            lda         at_act + 1
            pha
            lda         ed_rec
            ldx         ed_rec + 1
            jsr         val_get
            jsr         edit_over
            jsr         ready
            pla
            sta         at_act + 1
            pla
            sta         at_act
@act:
            lda         at_act
            ldx         at_act + 1
            beq         @rts
            ldy         #IR_NUMBER + 1                      ; (pick's has no more than 255)
            jsr         rec_at
            bne         @rts
            dey
            lda         (p),y
            beq         @rts
            jsr         pick
            bcs         @rts
            jmp         act
@rts:
            rts

; Its reader's own asked about a button pressed: C = 1: it's done with
hk_mouse:
            lda         tsk
            beq         @yes
            lda         #HK_MOUSE
            and         hooks
            beq         @yes
            jsr         seq_next
            sta         hk_seq
            sta         hk_on
            stz         hk_yes
            QS          s_hook
            lda         hk_seq
            jsr         qnum
            lda         mbtn
            ora         mpress
            ldx         mk_n + 1
            ldy         mk_n + 2
            jsr         q_mouse
            jmp         hk_wait
@yes:
            clc
            rts
; " :mouse {X Y B}": the column .X, the row .Y, the buttons .A
q_mouse:
            pha
            phy
            phx
            jsr         qspace
            QS          s_mouse
            pla
            jsr         qnum
            jsr         qspace
            pla
            jsr         qnum
            jsr         qspace
            pla
            jsr         qnum
            lda         #'}'
            jmp         qput

; ---- The moves

; Does anyone want them?  C = 0: yes
wanted:
            lda         tsk
            beq         @no
            lda         #HK_MOUSE
            and         hooks
            bne         @yes
            lda         #EV_OVER | EV_OUT
            jmp         wants_hi
@yes:
            clc
            rts
@no:
            sec
            rts

; What the mouse has done since, and what's to be told of it (code_pump)
mouse_pump:
            jsr         wanted
            bcc         :+
            stz         mo_on
            rts
:
            lda         mo_fd
            bne         :+
            LDR         r0, s_vidmouse
            lda         #O_READ
            jsr         OPEN
            bcs         @rts
            sta         mo_fd
:
            sta         mo_on
            jsr         mouse_read
            bcc         :+
            lda         ov_look                             ; (It hasn't moved: but the window may have)
            beq         :++
:
            jsr         in_window
:
            jsr         tell_mouse
            jmp         tell_over
@rts:
            rts

; /dev/vid/mouse's records, till there are no more: mo_x, mo_y, mo_down.  C = 1: there were none
mouse_read:
            stz         st_n
@next:
            LDR         r0, mo_rec
            LDR         r1, 49
            lda         mo_fd
            jsr         READ_NOW
            bcs         @end
            cmp         #49
            bne         @end
            inc         st_n
            ldx         #1                                  ; (m, then a number and a space in 12 columns each)
            jsr         rec_num
            jsr         cells
            sta         mo_x
            ldx         #13
            jsr         rec_num
            jsr         cells
            sta         mo_y
            ldx         #25
            jsr         rec_num
            lda         num16
            and         #7
            beq         @next
            MOVR        mo_down, mo_x
            sta         mo_seen
            inc         mo_seen
            bra         @next
@end:
            lda         st_n
            bne         :+
            sec
            rts
:
            clc
            rts
; num16: the number in the record from .X on, 11 columns
rec_num:
            stz         num16
            stz         num16 + 1
            ldy         #11
@digit:
            lda         mo_rec,x
            sec
            sbc         #'0'
            bcc         @skip
            pha
            lda         num16 + 1                           ; (* 10)
            pha
            lda         num16
            asl         num16
            rol         num16 + 1
            asl         num16
            rol         num16 + 1
            clc
            adc         num16
            sta         num16
            pla
            adc         num16 + 1
            sta         num16 + 1
            asl         num16
            rol         num16 + 1
            pla
            clc
            adc         num16
            sta         num16
            bcc         @skip
            inc         num16 + 1
@skip:
            inx
            dey
            bne         @digit
            rts
; Dots as cells: num16 / 8
cells:
            lda         num16
            lsr         num16 + 1
            ror
            lsr         num16 + 1
            ror
            lsr         num16 + 1
            ror
            rts

; A button's report says a cell of the window's, and the mouse's file one of the screen's: so where the window is, if it hasn't all of
; the screen (at each, as it may have been moved)
where_is:
            lda         org_all
            bne         @rts
            lda         mo_on
            beq         @rts
            jsr         mouse_read
            lda         mo_seen
            beq         @rts
            stz         mo_seen
            inc         ov_look
            sec
            lda         mo_down + 1
            sbc         mk_n + 2
            sta         org_y
            sec
            lda         mo_down
            sbc         mk_n + 1
            sta         org_x
@rts:
            rts

; px, py: the mouse's cell of the window's, if that's the one with the keys
in_window:
            ldx         #$FF
            lda         org_x
            cmp         #$FF
            beq         @at
            sec
            lda         mo_x
            sbc         org_x
            bcc         @at
            cmp         cols
            bcs         @at
            sta         mk_c
            sec
            lda         mo_y
            sbc         org_y
            bcc         @at
            cmp         lines
            bcs         @at
            tay
            phy
            jsr         has_keys
            ply
            ldx         #$FF
            bcs         @at
            ldx         mk_c
@at:
            cpx         px
            bne         :+
            cpx         #$FF
            beq         @rts
            cpy         py
            beq         @rts
:
            stx         px
            sty         py
            inc         ov_look
            inc         pe_mouse
@rts:
            rts
; Has this window the keys?  (/dev/wctl: a line for each, its number first; that one's has a * at its end.)  C = 0: yes
has_keys:
            LDR         r0, s_wctl
            LDR         s, abuf
            ldx         #255
            jsr         file_in
            bcs         @yes                                ; (It can't be said)
            ldx         #0
@line:
            ldy         #0
@name:
            lda         win,y
            beq         @mine
            cmp         abuf,x
            bne         @skip
            inx
            iny
            bra         @name
@mine:
            lda         abuf,x
            cmp         #' '
            bne         @skip
:
            lda         abuf,x
            beq         @no
            inx
            cmp         #'*'
            beq         @yes
            cmp         #LF
            bne         :-
@no:
            sec
            rts
@skip:
            lda         abuf,x
            beq         @no
            inx
            cmp         #LF
            bne         @skip
            bra         @line
@yes:
            clc
            rts

; Its reader's own told where it is, and the page what it's over; once there's room, so only the last place counts.  (No answer's
; waited for: its number's 0)
tell_mouse:
            lda         pe_mouse
            beq         @rts
            lda         #HK_MOUSE
            and         hooks
            beq         @drop
            jsr         room
            bcs         @rts
            ldx         px
            cpx         #$FF
            beq         @drop
            QS          s_hook
            lda         #0
            jsr         qnum
            lda         mbtn
            ldx         px
            ldy         py
            jsr         q_mouse
            stz         pe_mouse
            jmp         qend
@drop:
            stz         pe_mouse
@rts:
            rts
; C = 0: nothing's waiting to be told
room:
            lda         qr
            cmp         qw
            bne         @no
            lda         qr + 1
            cmp         qw + 1
            bne         @no
            clc
            rts
@no:
            sec
            rts
tell_over:
            lda         ov_look
            beq         @rts
            lda         #EV_OVER | EV_OUT
            jsr         wants_hi
            bcs         @rts
            jsr         room
            bcc         @look
@rts:
            rts
@look:
            stz         ov_look
            stz         ov_new
            ldx         px
            cpx         #$FF
            beq         @now
            jsr         ready
            ldx         px
            ldy         py
            jsr         cell_at
            lda         at_id + 1
            beq         @now
            lda         rec
            pha
            lda         rec + 1
            pha
            MOVR        rec, at_id
            jsr         field_id
            pla
            sta         rec + 1
            pla
            sta         rec
            bcs         @now
            COPYS       ov_new, nbuf
@now:
            ldx         #$FF
:
            inx
            lda         ov_new,x
            cmp         ov_id,x
            bne         @other
            cmp         #0
            bne         :-
            rts
@other:
            lda         ov_id
            beq         :+
            COPYS       nbuf, ov_id
            lda         #EV_OUT
            ldx         #<s_out
            ldy         #>s_out
            jsr         @tell
:
            COPYS       ov_id, ov_new
            lda         ov_id
            beq         @done
            COPYS       nbuf, ov_id
            lda         #EV_OVER
            ldx         #<s_over
            ldy         #>s_over
@tell:
            phy
            phx
            jsr         wants_hi
            bcs         @pop
            QS          s_event1
            lda         pgn
            jsr         qnum
            jsr         qspace
            jsr         qid
            plx
            ply
            jsr         qputs
            jmp         qend
@pop:
            plx
            ply
@done:
            rts
