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
bank1:      .res        4                                   ; The banks (main): these two, and the libraries' idml and layout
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

; The IDML libraries' (idmllib.inc's IDML_* and LAYOUT_*), from either bank: lib_ and the entry's name
.macro IDMLS entry
.ident (.concat ("lib_", .string (entry))):
            jsr         far
            .addr       entry
            .byte       2
.endmacro
.macro LAYOUTS entry
.ident (.concat ("lib_", .string (entry))):
            jsr         far
            .addr       entry
            .byte       3
.endmacro
            IDMLS       IDML_CODE
            IDMLS       IDML_FIND
            IDMLS       IDML_LOOKS_ADD
            IDMLS       IDML_LOOKS_NEW
            IDMLS       IDML_LOOKS_WANTED
            IDMLS       IDML_READ
            IDMLS       IDML_SAVE
            LAYOUTS     LAYOUT_ACT
            LAYOUTS     LAYOUT_ATTR
            LAYOUTS     LAYOUT_COLOUR
            LAYOUTS     LAYOUT_DO
            LAYOUTS     LAYOUT_FIELD
            LAYOUTS     LAYOUT_FORM
            LAYOUTS     LAYOUT_ID
            LAYOUTS     LAYOUT_MORE
            LAYOUTS     LAYOUT_NEAR
            LAYOUTS     LAYOUT_NEW
            LAYOUTS     LAYOUT_NEXT
            LAYOUTS     LAYOUT_ROW
            LAYOUTS     LAYOUT_STYLE
            LAYOUTS     LAYOUT_TITLE

; far, if it's surf; and if it's textsurf.  If not, C = 0, and .A, .X and .Y as they were
far_drawn:
            sta         far_a
            lda         drawn
            bne         far_do
            bra         far_not
far_text:
            sta         far_a
            lda         drawn
            beq         far_do
far_not:
            pla
            pla
            lda         far_a
            clc
            rts
far_do:
            lda         far_a
            jmp         far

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
; surf's: nothing done for textsurf (C = 0)
.macro OFSURF name
name:       jsr         far_drawn
            .addr       code::name
            .byte       1
.endmacro
; textsurf's: nothing done for surf, whose are vera.inc's and pic.inc's to call
.macro OFTEXT name
name:       jsr         far_text
            .addr       code::name
            .byte       1
.endmacro
            OFSURF       vera_open
            OFSURF       vera_start
            OFSURF       vera_end
            OFSURF       vera_sized
            OFSURF       mouse_key
            OFSURF       mode_key
            OFSURF       pics_before
            OFSURF       pics_twice
            OFSURF       pics_after
            OFSURF       pics_top
            OFSURF       pics_back
            OFSURF       pics_new
            OFSURF       pics_reread
            OFSURF       pics_clear
            OFSURF       pics_ready
            OFSURF       pics_draw
            OFSURF       pics_again
            OFSURF       pic_step
            OFSURF       pic_break
            OFSURF       pic_alone
            OFSURF       pic_chosen
            OFTEXT       glyphs_begin
            OFTEXT       glyphs_end
            OFTEXT       glyphs_draw
            OFTEXT       glyphs_drawn
            OFTEXT       glyphs_out
            OFTEXT       blink_step
            OFTEXT       blink_show
            CODES       keep_line
