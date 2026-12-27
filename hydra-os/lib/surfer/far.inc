; ****************************************************************************
; far.inc - the browsers' two banks of the paged ROM (surfer.inc in the first, code.inc in the second), and the calls between them
;
; Both are at $A000, so neither can call the other's routines directly.  Here, in RAM, is a stub for each that's called from the
; other bank, by its own name: surfer.inc's says code_init, and gets the stub of code.inc's (code::code_init, as code.inc's names are
; in a scope of their own); in code.inc, say_new is the stub of surfer.inc's.  A stub's call is a routine's own: .A, .X, .Y and P go in
; and come back.  (hyx2.inc's trampolines keep only .A's N and Z.)
; What's in either bank's ROM can be read there only, so strings are all in RAM (.data).

.zeropage
far_to:     .res        2

.bss
bank1:      .res        2                                   ; The banks (main)
far_a:      .res        1
far_y:      .res        1
far_p:      .res        1

.data
; A stub: jsr far, the routine, and its bank (0 or 1).  About 110 cycles
far:
            sta         far_a
            sty         far_y
            php
            pla
            sta         far_p
            pla                                             ; (The jsr's: what follows it)
            sta         far_to
            pla
            sta         far_to + 1
            lda         $01                                 ; (This task's paged ROM bank)
            pha
            ldy         #3
            lda         (far_to),y
            tay
            lda         bank1,y
            pha
            ldy         #1
            lda         (far_to),y
            pha
            iny
            lda         (far_to),y
            sta         far_to + 1
            pla
            sta         far_to
            ldy         far_y
            pla
            sta         $01
            lda         far_p
            pha
            lda         far_a
            plp
            jsr         @go
            sta         far_a
            php
            pla
            sta         far_p
            pla
            sta         $01
            lda         far_p
            pha
            lda         far_a
            plp
            rts
@go:
            jmp         (far_to)

.macro CODES name
name:       jsr         far
            .addr       code::name
            .byte       1
.endmacro
.macro SURFERS name
name:       jsr         far
            .addr       ::name
            .byte       0
.endmacro

; The second bank's, for the first
            CODES       qputs
            CODES       code_init
            CODES       code_end
            CODES       code_files
            CODES       hk_open
            CODES       hk_failed
            CODES       code_leave
            CODES       code_page
            CODES       hk_plain
            CODES       tell_edit
            CODES       wants
            CODES       tell_bare
            CODES       rec_id
            CODES       qasked
            CODES       qend
            CODES       qmark
            CODES       qtext
            CODES       qput
            CODES       val_out
            CODES       tell_change
            CODES       field_id
            CODES       qquote
            CODES       qspace
            CODES       qform
            CODES       field_next
            CODES       saw_top
            CODES       code_break
            CODES       code_wait
            CODES       code_pump
            CODES       do_todo
            CODES       wants_hi
            CODES       hk_key
            CODES       qbegin
            CODES       qnum
            CODES       code_settle
            CODES       instead
            CODES       glyph
            CODES       blink_wait
            CODES       as_list
            CODES       k_files
            CODES       no_show
            CODES       k_keep
            CODES       keep_to
            CODES       keep_why
            CODES       kept_it
.if DRAWN
            CODES       vera_open
            CODES       vera_start
            CODES       vera_end
            CODES       vera_sized
            CODES       mouse_key
            CODES       mode_key
            CODES       pics_before
            CODES       pics_twice
            CODES       pics_after
            CODES       pics_top
            CODES       pics_back
            CODES       pics_new
            CODES       pics_reread
            CODES       pics_clear
            CODES       pics_ready
            CODES       pics_draw
            CODES       pics_again
            CODES       pic_step
            CODES       pic_break
            CODES       pic_alone
            CODES       pic_chosen
.else
            CODES       glyphs_begin                        ; (surf's are vera.inc's and pic.inc's to call)
            CODES       glyphs_end
            CODES       glyphs_draw
            CODES       glyphs_drawn
            CODES       glyphs_out
            CODES       blink_step
            CODES       blink_show
            CODES       keep_line
.endif
