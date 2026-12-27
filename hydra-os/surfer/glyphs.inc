; ****************************************************************************
; glyphs.inc - letters of the browsers' own on the Vera X's screen: text that blinks, that's struck out and that's underlined.  Both
; programs', in code.inc's scope and bank
;
; The VERA has none of these, so they're letters of the font's own: 31 of the 32 at $80-$9F, which no page's text has.  Each is made as it's
; wanted (glyph): struck out, the letter with a line through it; underlined, with a line along its foot; blinking, the letter, and
; nothing every other half a second.  So it's the font that's written then, 256 bytes, and not the page, and the text keeps its
; colours.  One that's off the page is another's to have.  Where there's no room for one more, that and the rest of the page are as
; they'd be without (instead).
; The font has its own back at the end; so the other windows' $80-$9F are these while a browser's running.  Another browser's page
; would have the wrong letters then, so they're one's at a time: $80 says whose (gl_mark), and the other does without

GLYPHS          = 32                                        ; ($80's among them, as AT_BOLD's: nothing asks for that)
GLYPH_FIRST     = $80
GLYPH_LINE      = 3                                         ; The row of dots that's the line through ...
GLYPH_FOOT      = 7                                         ;   and the line under
PW_CUT          = $85                                       ; (read_all's: beside pic.inc's)
BLINK_TICKS     = TICK_HZ / 2

.data
s_font:     .byte       "/dev/vid/font", 0
gl_mark:    .byte       "surf is"                           ; $80's 8 bytes: whose the letters are ...
gl_pid:     .byte       0                                   ;   its task
.zeropage
pz:         .res        2
pw:         .res        2
.bss
ma:         .res        2                                   ; (read_all's, and pic.inc's)
hd_fd:      .res        1
gl_fd:      .res        1                                   ; /dev/vid/font, once there's been one; or 0
gl_c:       .res        GLYPHS                              ; Each one: whose letter it is ...
gl_at:      .res        GLYPHS                              ;   its AT_BLINK, AT_STRIKE and AT_UNDER (0: it's free) ...
gl_seen:    .res        GLYPHS                              ;   <> 0: it's on the page, as far as that's drawn ...
gl_dots:    .res        GLYPHS * 8                          ;   and its dots
gl_out:     .res        GLYPHS * 8                          ; (Theirs as they're written)
gl_was:     .res        GLYPHS * 8                          ; The font's own
gl_full:    .res        1                                   ; <> 0: there's no room for another
gl_blinks:  .res        1                                   ; <> 0: something on the page blinks
gl_off:     .res        1                                   ;   <> 0: it's not to be seen now
gl_t:       .res        2                                   ;   since when it is, or isn't
gl_want:    .res        1                                   ; (glyph's: a character ...
gl_x:       .res        1                                   ;   and which it's to be)
.segment "CODE2"
glyphs_begin:
            stz         gl_fd
            stz         gl_blinks
            stz         gl_off
            ldx         #GLYPHS - 1
:
            stz         gl_at,x
            dex
            bpl         :-
            lda         #AT_BOLD                            ; ($80)
            sta         gl_at
            rts
glyphs_end:
            lda         gl_fd
            beq         :+
            LDR         r0, gl_was
            jsr         glyphs_write
            lda         gl_fd
            stz         gl_fd
            jmp         CLOSE
:
            rts

; The page is to be drawn: none's on it yet
glyphs_draw:
            stz         gl_full
            ldx         #GLYPHS - 1
:
            stz         gl_seen,x
            dex
            bpl         :-
            inc         gl_seen
            rts
; ... and has been: those that aren't on it are free
glyphs_drawn:
            stz         t0
            ldx         #GLYPHS - 1
@next:
            lda         gl_seen,x
            bne         :+
            stz         gl_at,x
:
            lda         gl_at,x
            and         #AT_BLINK
            tsb         t0
            dex
            bpl         @next
            lda         gl_blinks                           ; (The first that blink: they're seen now)
            bne         :+
            lda         t0
            beq         :+
            jsr         blink_now
:
            lda         t0
            sta         gl_blinks
            rts

; The character .A of the page, as at_own says: its own.  OUT: .A, C = 0; C = 1: there's no room, and its style is to be found again
glyph:
            sta         gl_want
            ldx         #GLYPHS - 1
@is:
            lda         gl_at,x
            cmp         at_own
            bne         :+
            lda         gl_c,x
            cmp         gl_want
            beq         @have
:
            dex
            bpl         @is
            ldx         #GLYPHS - 1                         ; A free one ...
:
            lda         gl_at,x
            beq         @make
            dex
            bpl         :-
            ldx         #GLYPHS - 1                         ;   or one of the page's before it (if it's on this one too, that's in a
:                                                           ;   row that comes later, and it'll have another)
            lda         gl_seen,x
            beq         @make
            dex
            bpl         :-
@full:
            lda         #1
            sta         gl_full
            lda         #$FF
            sta         cur_sty
            sec
            rts
@make:
            stx         gl_x
            jsr         glyph_make
            bcs         @full
            ldx         gl_x
@have:
            lda         #1
            sta         gl_seen,x
            txa
            ora         #GLYPH_FIRST
            clc
            rts
; The gl_xth made gl_want's, from the font.  C = 1: it can't be (a program has the chip: E_BUSY)
glyph_make:
            jsr         glyph_file
            bcs         @rts
            lda         gl_want
            jsr         glyph_seek
            bcs         @rts
            jsr         @its
            jsr         READ
            bcs         @rts
            lda         at_own
            and         #AT_STRIKE
            beq         :+
            jsr         @nth
            lda         #$FF
            sta         gl_dots + GLYPH_LINE,x
:
            lda         at_own
            and         #AT_UNDER
            beq         :+
            jsr         @nth
            lda         #$FF
            sta         gl_dots + GLYPH_FOOT,x
:
            lda         gl_x
            ora         #GLYPH_FIRST
            jsr         glyph_seek
            bcs         @rts
            jsr         @its
            jsr         WRITE
            bcs         @rts
            ldx         gl_x
            lda         gl_want
            sta         gl_c,x
            lda         at_own
            sta         gl_at,x
@rts:
            rts
@its:
            jsr         @nth                                ; (READ's or WRITE's: its dots, 8, the file)
            clc
            adc         #<gl_dots
            sta         r0
            lda         #>gl_dots
            adc         #0
            sta         r0 + 1
            LDR         r1, 8
            lda         gl_fd
            rts
@nth:
            lda         gl_x
            asl
            asl
            asl
            tax
            rts
; The font's file open, and what it has there kept.  C = 1: it can't be, or they're another browser's
glyph_file:
            lda         gl_fd
            bne         @ok
            LDR         r0, s_font
            lda         #O_RDWR
            jsr         OPEN
            bcs         @rts
            sta         gl_fd
            lda         #GLYPH_FIRST
            jsr         glyph_seek
            bcs         @no
            lda         gl_fd
            sta         hd_fd
            LDR         r0, gl_was
            LDR         r1, GLYPHS * 8
            jsr         read_all
            bcs         @no
            jsr         glyphs_whose
            bcs         @no
            ldx         #0
:
            lda         gl_was,x
            sta         gl_dots,x
            inx
            bne         :-
            ldx         #7
:
            lda         gl_mark,x
            sta         gl_dots,x
            dex
            bpl         :-
            lda         #GLYPH_FIRST
            jsr         glyph_seek
            bcs         @no
            LDR         r0, gl_mark
            LDR         r1, 8
            lda         gl_fd
            jsr         WRITE
            bcs         @no
@ok:
            clc
@rts:
            rts
@no:
            lda         gl_fd
            stz         gl_fd
            jsr         CLOSE
            sec
            rts
; Are the font's, as they've been read, a browser's that's running?  C = 1: yes (one that was killed has left its mark)
glyphs_whose:
            jsr         GETPID
            sta         gl_pid
            ldx         #6
:
            lda         gl_was,x
            cmp         gl_mark,x
            bne         @no
            dex
            bpl         :-
            LDR         r0, gl_out
            lda         gl_was + 7
            cmp         gl_pid
            beq         @no
            jsr         TASKINFO
            bcs         @no
            lda         gl_out + TI_STATE
            beq         @no
            ldx         #0                                  ; (surf, or textsurf?)
:
            inx
            lda         gl_out + TI_NAME,x
            bne         :-
            lda         gl_out + TI_NAME - 1,x
            cmp         #'f'
            bne         @no
            lda         gl_out + TI_NAME - 2,x
            cmp         #'r'
            bne         @no
            sec
            rts
@no:
            clc
            rts
; To the character .A's dots in it
glyph_seek:
            stz         r0 + 1
            asl
            rol         r0 + 1
            asl
            rol         r0 + 1
            asl
            rol         r0 + 1
            sta         r0
            stz         r1
            stz         r1 + 1
            lda         gl_fd
            ldx         #0
            jmp         SEEK

; All of them written, as they're to be seen now
glyphs_out:
            lda         gl_fd
            beq         blink_rts
            ldx         #0
            ldy         #0
@next:
            lda         gl_at,y
            and         #AT_BLINK
            beq         :+
            lda         gl_off
:
            sta         t0
@row:
            lda         t0
            bne         @blank
            lda         gl_dots,x
            bra         :+
@blank:
            lda         #0
:
            sta         gl_out,x
            inx
            txa
            and         #7
            bne         @row
            iny
            cpy         #GLYPHS
            bcc         @next
            LDR         r0, gl_out
; The 256 bytes at r0
glyphs_write:
            lda         r0
            pha
            lda         r0 + 1
            pha
            lda         #GLYPH_FIRST
            jsr         glyph_seek
            pla
            sta         r0 + 1
            pla
            sta         r0
            LDR         r1, GLYPHS * 8
            lda         gl_fd
            jmp         WRITE

; Something to be done between two keys: is it time what blinks is seen, or isn't?
blink_step:
            lda         gl_blinks
            beq         blink_rts
            jsr         blink_left
            bne         blink_rts
            lda         gl_off
            eor         #1
            bra         blink_as
; A key's come: it's seen (what the key does may take a while)
blink_show:
            lda         gl_off
            beq         blink_rts
            lda         #0
blink_as:
            sta         gl_off
            jsr         blink_time
            bra         glyphs_out
blink_now:
            stz         gl_off
blink_time:
            jsr         TICKS
            sta         gl_t
            stx         gl_t + 1
blink_rts:
            rts
; The ticks till that time: .A (0: it's now)
blink_left:
            jsr         TICKS
            sec
            sbc         gl_t
            sta         t0
            txa
            sbc         gl_t + 1
            bne         @now
            lda         #BLINK_TICKS
            sec
            sbc         t0
            bcs         :+
@now:
            lda         #0
:
            rts
; Waits for something to read (code_wait), but no longer than that
blink_wait:
            lda         gl_blinks
            beq         :+
            jsr         blink_left
            ldx         #0
            jmp         code_wait
:
            lda         #$FF
            tax
            jmp         code_wait

.include "instead.inc"

; r1 bytes of hd_fd's to r0.  C = 1: .A, an error, or PW_CUT
read_all:
            MOVR        pz, r0
            MOVR        pw, r1
@next:
            MOVR        r0, pz
            MOVR        r1, pw
            lda         hd_fd
            jsr         READ
            bcs         @rts
            sta         ma
            stx         ma + 1
            ora         ma + 1
            beq         @cut
            clc
            lda         pz
            adc         ma
            sta         pz
            lda         pz + 1
            adc         ma + 1
            sta         pz + 1
            sec
            lda         pw
            sbc         ma
            sta         pw
            lda         pw + 1
            sbc         ma + 1
            sta         pw + 1
            ora         pw
            bne         @next
            clc
@rts:
            rts
@cut:
            lda         #PW_CUT
            sec
            rts
