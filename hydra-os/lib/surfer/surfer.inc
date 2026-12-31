; ****************************************************************************
; textsurf [SURF] - the grid's browser on a terminal (docs/design/plans/GRID.md, step 5): an IDML document (docs/design/idml.md)
; read, laid out and shown by the IDML libraries (idmllib.s), and moved through with the keys of /rom/lib/textsurf/help.idml (?).
; textsurf [SURF] - [file] - its commands are lines, the file's or fd 0's, and its pages plain text (command: below).
; surf [SURF] - the same on the Vera X's screen, with the mouse, drawn edges and pictures (step 7): vera.inc and pic.inc have
; what's surf's own.  One program is both (modules/surf): drawn is <> 0 for surf, and far.inc's OFSURF and OFTEXT are routines
; that do nothing for the other.
;
; danlang's lib/textsurf.dl is what it's made after.  What differs, a page not being kept once it's left:
;   A page gone back to is fetched again, and what was typed in it is gone.  The answer to a form isn't fetched again, so it's
;   not gone back to: b goes to the page the form's in.
;   A document of the Hydra's own is a SURF too, file!/ram/x.idml: for its reader to go to, and a page of the kind, not one from
;   the grid (it's refused).
; A page's code, and its reader's own (/sram/grid/surfer.hl), run in a task of hylang's beside it: code.inc.
; The file is here: grid!host:port/path is /grid/host!port/path, 127 characters at most.
; What isn't IDML is made so, in a file of /ram: a text, as a ~pre; a folder, its files (files.inc).

SURF_MAX    = 118                                           ; A SURF's characters (its file's name, hpath, is PATH_MAX at most then)
PART_MAX    = 64
VAL_MAX     = 124                                           ; What's typed in an input
VALS        = 64                                            ;   and how many inputs can be typed in
HIST_SIZE   = 128                                           ; A page gone from: its SURF, its first row, what was chosen
HISTS       = 64
LBUF        = 1536                                          ; A row of the screen, with its styles
LINES_MAX   = 64
LOOKS_MAX   = 4                                             ; The looks one document can ask for
ESC         = 27

AT_BOLD     = 1
AT_DIM      = 2
AT_ITALIC   = 4
AT_UNDER    = 8
AT_BLINK    = 16
AT_REV      = 32
AT_HIDDEN   = 64
AT_STRIKE   = 128

.zeropage
p:          .res        2
q:          .res        2
s:          .res        2
lp:         .res        2                                   ; Where in lbuf

.bss
tl_msg:     .res        32                                  ; An error's text
drawn:      .res        1                                   ; <> 0: it's surf
script:     .res        1                                   ; <> 0: commands are lines
pend_n:     .res        1                                   ; Keys read already: how many ...
pend:       .res        2                                   ;   and they
win:        .res        4                                   ; The window's number
aspic:      .res        1                                   ; <> 0: what's gone to is a page's picture
mo_on:      .res        1                                   ; <> 0: /dev/vid/mouse is waited for too: its fd
ov_look:    .res        1                                   ; <> 0: is the mouse over something else now?
at_edge:    .res        1                                   ; The style's an edge's: 1 a line, 2 a double one, 3 a bar
dec_on:     .res        1                                   ; <> 0: the line's in line drawing characters
open:       .res        256                                 ; An edge's side goes on from this line (line), at each column
typed:      .res        1                                   ;   ($80: from a file)
going:      .res        1
noted:      .res        1                                   ; Ctrl-C came
vera:       .res        1                                   ; <> 0: the Vera X's screen
cols:       .res        1
lines:      .res        1
height:     .res        1                                   ; The rows a page has
kfd:        .res        1                                   ; The keys', and consctl's
cfd:        .res        1
key:        .res        1
b_vals:     .res        1                                   ; RAM banks: what's typed in inputs (VALS of 128: a record, and its text) ...
b_hist:     .res        1                                   ;   and the pages gone from

cur:        .res        SURF_MAX + 2                        ; The page: its SURF, without its part ...
part:       .res        PART_MAX + 1                        ;   the part wanted ...
pfd:        .res        1                                   ;   its document, still open ...
dfd:        .res        1                                   ;   and that as a text, if it's shown so ($FF: it isn't)
have:       .res        1                                   ;   <> 0: there's a page
istext:     .res        1                                   ;   <> 0: it wasn't IDML
islist:     .res        1                                   ;   <> 0: it's a folder's files
answer:     .res        1                                   ;   <> 0: a form's answer
source:     .res        1                                   ;   <> 0: it's shown as it was sent
top:        .res        2                                   ;   the first row on the screen
title:      .res        128
ch_n:       .res        1                                   ;   what's chosen, by its number (0: nothing)
fresh:      .res        1                                   ;   1: something's changed since it was laid out; 2: it's not been
                                                            ;   laid out, or its rows are others
owed:       .res        1                                   ;   <> 0: keys have been done since it was drawn that may show
changed:    .res        1                                   ;   <> 0: (a script's) to be shown
nolooks:    .res        1                                   ; <> 0: a page's looks aren't used
keep:       .res        1                                   ;   (looks: the page's things keep their records)
numbers:    .res        1
nvals:      .res        1
nhist:      .res        1

raw:        .res        256                                 ; A SURF as it was given ...
raw_n:      .res        1
new:        .res        SURF_MAX + 2                        ;   and whole
npart:      .res        PART_MAX + 1
new_at:     .res        1                                   ; Where its path starts
hpath:      .res        PATH_MAX + 2                        ; Its file here (and a / at its end, a moment)
nfd:        .res        1
ntext:      .res        1
nlist:      .res        1
onlyidml:   .res        1                                   ; <> 0: a text isn't wanted (fetch: looks)
quiet:      .res        1                                   ; <> 0: errors aren't said (a link's looked at)
bypage:     .res        1                                   ; <> 0: a page asked, not its reader
how:        .res        1                                   ; 0 a new page, 1 the same again, 2 back
temp_i:     .res        1                                   ; The files of /ram: the last made ...
ptemp:      .res        1                                   ;   and the page's own, if it has one
want        = $8300                                         ; (b_seen's: LOOKS_MAX of SURF_MAX + 2) The looks a document asks for
nwant:      .res        1
iwant:      .res        1
statbuf:    .res        SR_SIZE

vis_i:      .res        1                                   ; The SURFs that have been seen, by a sum of each
b_seen:     .res        1                                   ;   (in a RAM bank)
vis_a       = $8000
vis_b       = vis_a + 256
vis_c       = vis_b + 256
h0:         .res        1
h1:         .res        1
h2:         .res        1
asked:      .res        3                                   ; (go's)

vbuf:       .res        256                                 ; An input's text, or an attribute's
its:        .res        1                                   ; <> 0: (val_out's) what the document says, not vbuf
vput:       .res        2
abuf:       .res        256
nbuf:       .res        80
sfd:        .res        1
fields:     .res        1
rec:        .res        2
last:       .res        2
button:     .res        2

said_n:     .res        1                                   ; What's said, in the last line
said:       .res        256
asking:     .res        1                                   ; 0, or what the last line asks for: the letter (g / s y or a digit's #)
ask:        .res        VAL_MAX + 2
ask_n:      .res        1
editing:    .res        1                                   ; <> 0: an input's typed in ...
ed_rec:     .res        2
ed_its:     .res        1                                   ;   <> 0: nothing had been typed in it
ed_old:     .res        VAL_MAX + 2                         ;   and what was in it

offer:      .res        1                                   ; <> 0: keep_s is what couldn't be shown (till another key)
keep_s:     .res        SURF_MAX + 2                        ; What a copy's wanted of (files.inc) ...
keep_f:     .res        VAL_MAX + 2                         ;   the file it goes in ...
keep_n:     .res        4                                   ;   and how long it is

find:       .res        VAL_MAX + 2                         ; The text last looked for ...
find_n:     .res        1
found:      .res        1                                   ;   <> 0: and it was found:
f_row:      .res        2
f_at:       .res        1

rt:         .res        256                                 ; A row as plain text
rt_n:       .res        1
row:        .res        2
n:          .res        2
lbuf:       .res        LBUF
sum_a:      .res        LINES_MAX                           ; Each line that's on the screen, a sum of it
sum_b:      .res        LINES_MAX
sum_c:      .res        LINES_MAX
line:       .res        1
col:        .res        1
cur_sty:    .res        1
cur_rev:    .res        1
want_rev:   .res        1
run_b:      .res        1
at:         .res        1
ink:        .res        2
paper:      .res        2
curs_x:     .res        1                                   ; Where the cursor's to be (0: nowhere)
curs_y:     .res        1
t0:         .res        1
t1:         .res        1
cbuf:       .res        256

; Text added to lbuf
.macro ADD  c
            lda         #c
            jsr         lput
.endmacro
.macro ADDS label
            ldx         #<label
            ldy         #>label
            jsr         lputs
.endmacro
; The string at from to to
.macro COPYS to, from
            LDR         p, from
            LDR         q, to
            jsr         copy
.endmacro
; ... for the page's code (code.inc)
.macro QS label
            ldx         #<label
            ldy         #>label
            jsr         qputs
.endmacro
.macro SAY label
            LDR         r0, label
            jsr         say
.endmacro

.code
; surf's start (textsurf's: main_text, from the module textsurf)
main:
            inc         drawn
            ldx         #DRAWN_SIZE - 1                     ; (Its own name, usage, hint and help)
:
            lda         drawn_as,x
            sta         tl_name,x
            dex
            bpl         :-
main_text:
            lda         $01                                 ; (Its two banks of the paged ROM: far)
            sta         bank1
            inc
            sta         bank1 + 1
            jsr         tl_start
            LDR         r0, note
            jsr         NOTIFY
            jsr         code_init
            lda         #$FF
            sta         pfd
            sta         dfd
            lda         #1
            sta         going
            jsr         vera_open
            bcc         :+
            jmp         tl_end
:
            jsr         idml_open
            bcs         @bad
            lda         idml_mod                            ; (The libraries' banks: far.inc's lib_)
            sta         bank1 + 2
            lda         layout_mod
            sta         bank1 + 3
            lda         #1
            jsr         BANKS_ALLOC
            bcs         @bad
            sta         b_vals
            lda         #1
            jsr         BANKS_ALLOC
            bcs         @bad
            sta         b_hist
            lda         #1
            jsr         BANKS_ALLOC
            bcs         @bad
            sta         b_seen
            lda         (tl_arg) ; A SURF, or none?
            beq         @screen
            jsr         is_dash
            beq         @script
            MOVR        s, tl_arg
            jsr         set_raw
            jsr         tl_next
            beq         @screen
            jsr         is_dash
            beq         @script
            jmp         tl_badusage
@bad:
            pha
            LDR         r0, tl_name
            pla
            jsr         tl_err
            jmp         tl_end
@screen:
            jmp         by_keys
@script:
            jmp         by_lines
is_dash:                                                    ; (Not surf's: Z = 0)
            ldy         #1
            lda         drawn
            bne         :+
            lda         (tl_arg)
            cmp         #'-'
            bne         :+
            lda         (tl_arg),y
:
            rts

; Ctrl-C: it's noted, and what waits ends (E_INTR).  Any other note: the default.  (In RAM: whichever bank's in place)
.data
note:
            cmp         #NOTE_INTERRUPT
            bne         :+
            sta         noted
            clc
            rts
:
            cmp         #NOTE_HANGUP                        ; (The end, but with the screen, or its font, as it was)
            bne         :+
            ldy         drawn
            bne         @end
            ldy         code::gl_fd
            beq         :+
@end:
            sta         noted
            stz         going
            clc
            rts
:
            sec
            rts
.code

; The program's end: its files gone, the terminal as it was
quit:
            jsr         code_end
            lda         script
            bne         @files
            LDR         r0, s_leave
            jsr         tl_puts
            jsr         vera_end
            jsr         tl_flush
            jsr         glyphs_end
@files:
            jsr         tl_flush
            lda         pfd
            bmi         :+
            jsr         CLOSE
:
            lda         dfd
            bmi         :+
            jsr         CLOSE
:
            jsr         code_files
            jmp         tl_end

; ---- Small things

; The string at p (to a 0) to q
copy:
            ldy         #0
:
            lda         (p),y
            sta         (q),y
            beq         :+
            iny
            bne         :-
:
            rts

lower:
            cmp         #'A'
            bcc         :+
            cmp         #'Z' + 1
            bcs         :+
            ora         #$20
:
            rts

; The text at s as raw: without the spaces round it, 255 characters at most
set_raw:
            lda         (s)
            cmp         #' '
            bne         :+
            inc         s
            bne         set_raw
            inc         s + 1
            bra         set_raw
:
            ldy         #0
:
            lda         (s),y
            sta         raw,y
            beq         :+
            iny
            cpy         #255
            bne         :-
:
            lda         #0
            sta         raw,y
            tya
            beq         @end
            lda         raw - 1,y
            cmp         #' '
            bne         @end
            dey
            bra         :-
@end:
            sty         raw_n
            rts

; UTF-8 at s (to a 0) as Latin-1 at q, .X characters at most: control characters are spaces, others past it a ?
latin:
            stx         t0
            ldy         #0
@next:
            lda         (s)
            beq         @end
            inc         s
            bne         :+
            inc         s + 1
:
            cmp         #' '
            bcs         :+
            lda         #' '
:
            cmp         #127
            beq         @next
            bcc         @put
            cmp         #$C0
            bcc         @next                               ; (The rest of one)
            cmp         #$C2
            beq         @two
            cmp         #$C3
            beq         @two
            lda         #'?'
            bra         @put
@two:
            and         #$03
            ror                                             ; (Its low two bits the high ones)
            ror
            ror
            and         #$C0
            sta         t1
            lda         (s)
            and         #$3F
            ora         t1
            cmp         #$A0
            bcc         @next
@put:
            cpy         t0
            bcs         @next
            sta         (q),y
            iny
            bra         @next
@end:
            lda         #0
            sta         (q),y
            rts

; h0-h2, a sum of the string at p
sum:
            stz         h0
            stz         h1
            stz         h2
            ldy         #0
:
            lda         (p),y
            beq         :+
            jsr         sum_byte
            iny
            bne         :-
:
            rts
sum_byte:
            clc
            adc         h0
            asl
            adc         #0
            sta         h0
            eor         h1
            asl
            adc         #0
            adc         #29
            sta         h1
            eor         h2
            asl
            adc         #0
            adc         h0
            sta         h2
            rts

; ---- What's said to its reader: in the last line till a key; a line of its own, in a script
say:
            jsr         say_new
            jsr         say_add
            bra         say_end
; "the page's SURF, new: the error .A's text"
say_why:
            pha
            jsr         say_new
            LDR         r0, new
            jsr         say_add
            pla
say_more_why:
            pha
            LDR         r0, s_colon
            jsr         say_add
            LDR         r0, tl_msg
            pla
            jsr         ERRSTR
            LDR         r0, tl_msg
            jsr         say_add
say_end:
            lda         quiet
            bne         @rts
            lda         script
            beq         @rts
            lda         #'*'
            jsr         tl_putc
            jsr         tl_space
            LDR         r0, said
            jsr         puts_latin
            jsr         tl_nl
            stz         said_n
@rts:
            sec                                             ; (What went wrong, mostly)
            rts
say_new:
            lda         quiet
            bne         :+
            stz         said_n
:
            rts
say_add:
            lda         quiet
            bne         @rts
            ldy         #0
            ldx         said_n
@next:
            lda         (r0),y
            beq         @end
            cmp         #' '
            bcs         :+
            lda         #' '
:
            cpx         #250
            bcs         @end
            sta         said,x
            inx
            iny
            bra         @next
@end:
            stz         said,x
            stx         said_n
@rts:
            rts
; Latin-1 at r0, as UTF-8, to the output
puts_latin:
            ldy         #0
:
            lda         (r0),y
            beq         :+
            jsr         putc_latin
            iny
            bne         :-
:
            rts
putc_latin:
            cmp         #$80
            bcc         @one
            pha
            cmp         #$C0
            lda         #$C2
            adc         #0
            jsr         tl_putc
            pla
            and         #$BF
@one:
            jmp         tl_putc

; ---- SURFs

; raw as a whole SURF, new and npart, from the page's if it isn't whole.  C = 1: it isn't one, or it isn't allowed (it's said)
parse:
            stz         npart
            lda         raw_n
            cmp         #SURF_MAX
            bcc         :+
            jmp         @long
:
            ldx         #0                                  ; Its part, cut off; is there a ! before any /?
            stz         t0                                  ; (1: a /; 2: a ! before)
@look:
            lda         raw,x
            beq         @looked
            cmp         #' '
            bcs         :+
            jmp         @bad
:
            cmp         #'#'
            beq         @part
            cmp         #'/'
            bne         :+
            lda         #1
            tsb         t0
            bra         @on
:
            cmp         #'!'
            bne         @on
            lda         t0
            bne         @on
            lda         #2
            sta         t0
            stx         t1
@on:
            inx
            bra         @look
@part:
            stz         raw,x
            ldy         #0
:
            inx
            lda         raw,x
            sta         npart,y
            beq         @looked
            iny
            cpy         #PART_MAX
            bne         :-
            lda         #0
            sta         npart,y
@looked:
            lda         t0
            and         #2
            bne         @whole
            lda         have
            beq         @first
            ; From the page's: its beginning, then its path's or its directory's
            ldx         #0
:
            lda         cur,x
            sta         new,x
            inx
            cmp         #'/'
            bne         :-
            dex
            stx         new_at
            lda         raw
            beq         @same
            cmp         #'/'
            beq         @own
            ldy         #0                                  ; (Its directory: to the last /)
            stz         t1
:
            lda         cur,x
            sta         abuf,y
            beq         :+
            iny
            inx
            cmp         #'/'
            bne         :-
            sty         t1
            bra         :-
:
            ldy         t1
            ldx         #0
            jmp         @add
@same:
            ldy         #0
:
            lda         cur,x
            sta         abuf,y
            bne         * + 5
            jmp         @normal
            inx
            iny
            bra         :-
@own:
            ldx         #0
            ldy         #0
            jmp         @add
@first:                                                     ; No page: grid!, or a file here if it starts with a /
            ldx         #0
            lda         raw
            cmp         #'/'
            beq         @file
            bra         @grid
@whole:
            ldx         #4                                  ; (Each is four letters)
            cpx         t1
            bne         @bad
:
            lda         raw - 1,x
            jsr         lower
            cmp         s_grid - 1,x
            bne         @isfile
            dex
            bne         :-
            ldx         #5
            bra         @grid
@isfile:
            ldx         #4
:
            lda         raw - 1,x
            jsr         lower
            cmp         s_file - 1,x
            bne         @bad
            dex
            bne         :-
            ldx         #5
            lda         raw,x
            cmp         #'/'
            bne         @bad
            lda         bypage                              ; A page of the grid's can't ask for it
            beq         @file
            lda         cur
            cmp         #'f'
            beq         @file
            LDR         r0, s_refused
            bra         @said
@file:
            phx
            ldx         #4
:
            lda         s_file,x
            sta         new,x
            dex
            bpl         :-
            lda         #5
            sta         new_at
            plx
            ldy         #0
            bra         @add
@long:
            LDR         r0, s_long
            bra         @said
@bad:
            LDR         r0, s_bad
@said:
            jmp         bad_surf
@grid:
            jsr         host
            bcs         @bad
            ldy         #0
@add:                                                       ; The rest of raw, from .X, onto abuf at .Y
            lda         raw,x
            sta         abuf,y
            beq         @normal
            inx
            iny
            cpy         #SURF_MAX
            bcc         @add
            bra         @long

; abuf's path as new's, without its . and .. and empty names; but the last ., which asks for a folder's files, stays: /docs/.
@normal:
            ldx         new_at
            ldy         #0
            stz         t1                                  ; (<> 0: it ends with a /)
@name:
            lda         abuf,y
            beq         @end
            cmp         #'/'
            bne         :+
            lda         #1
            sta         t1
            iny
            bra         @name
:
            cmp         #'.'
            bne         @add_name
            lda         abuf + 1,y
            beq         @here
            cmp         #'/'
            beq         @dot
            cmp         #'.'
            bne         @add_name
            lda         abuf + 2,y
            beq         @dots
            cmp         #'/'
            bne         @add_name
@dots:
            iny
            cpx         new_at                              ; (Back past the last name, if there's one)
            beq         @dot
:
            dex
            lda         new,x
            cmp         #'/'
            bne         :-
@dot:
            iny
            lda         #1
            sta         t1
            bra         @name
@here:                                                      ; (The last: the folder's files)
            lda         #2
            sta         t1
@add_name:
            lda         #'/'
            sta         new,x
            stz         t1
:
            inx
            cpx         #SURF_MAX
            bcc         * + 5
            jmp         @long
            lda         abuf,y
            sta         new,x
            beq         @end
            cmp         #'/'
            beq         @name
            iny
            bra         :-
@end:
            cpx         new_at
            beq         :+
            lda         t1
            beq         :++
:
            lda         #'/'
            sta         new,x
            inx
            lda         t1
            cmp         #2
            bne         :+
            lda         #'.'
            sta         new,x
            inx
:
            stz         new,x
            clc
            rts

; raw's host and port from .X on, as new's start: .X at its path.  C = 1: they aren't ones
host:
            ldy         #4
:
            lda         s_grid,y
            sta         new,y
            dey
            bpl         :-
            ldy         #5
@char:
            lda         raw,x
            beq         @end
            cmp         #'/'
            beq         @end
            jsr         lower
            cmp         #':'
            beq         @port
            jsr         is_name
            bcs         @bad
            sta         new,y
            cpy         #5                                  ; (Not . or .., which aren't hosts but /grid's own and its parent)
            bne         :+
            cmp         #'.'
            beq         @bad
:
            inx
            iny
            bra         @char
@end:
            cpy         #5
            beq         @bad
            sty         new_at
            clc
            rts
@bad:
            sec
            rts
@port:
            cpy         #5
            beq         @bad
            phy
            stz         n
            stz         n + 1
            sta         new,y
            inx
            iny
@digit:
            lda         raw,x
            beq         @ported
            cmp         #'/'
            beq         @ported
            sec
            sbc         #'0'
            cmp         #10
            bcs         @badport
            pha                                             ; (n * 10)
            lda         n + 1
            cmp         #26                                 ; (Past 65535)
            bcs         @badpop
            lda         n
            sta         q
            lda         n + 1
            sta         q + 1
            asl         n
            rol         n + 1
            asl         n
            rol         n + 1
            clc
            lda         n
            adc         q
            sta         n
            lda         n + 1
            adc         q + 1
            sta         n + 1
            asl         n
            rol         n + 1
            bcs         @badpop
            pla
            pha
            clc
            adc         n
            sta         n
            bcc         :+
            inc         n + 1
            beq         @badpop
:
            pla
            lda         n                                   ; (A 0 first isn't kept)
            ora         n + 1
            beq         :+
            lda         raw,x
            sta         new,y
            iny
:
            inx
            bra         @digit
@badpop:
            pla
@badport:
            ply
            sec
            rts
@ported:
            sty         new_at
            pla
            tay
            lda         n
            ora         n + 1
            bne         * + 5
            jmp         @bad
            lda         n                                   ; (The grid's own isn't written)
            cmp         #<4743
            bne         @good
            lda         n + 1
            cmp         #>4743
            bne         @good
            sty         new_at
@good:
            clc
            rts
is_name:                                                    ; Can .A be in a host's name?  C = 0: yes
            cmp         #'-'
            beq         @yes
            cmp         #'.'
            beq         @yes
            cmp         #'0'
            bcc         @no
            cmp         #'9' + 1
            bcc         @rts
            cmp         #'a'
            bcc         @no
            cmp         #'z' + 1
@rts:
            rts
@yes:
            clc
            rts
@no:
            sec
            rts

; "'raw': why": r0
bad_surf:
            lda         r0
            pha
            lda         r0 + 1
            pha
            jsr         say_new
            LDR         r0, raw
            jsr         say_add
            LDR         r0, s_colon
            jsr         say_add
            pla
            sta         r0 + 1
            pla
            sta         r0
            jsr         say_add
            jmp         say_end

; hpath, the file new is.  C = 1: its path's too long for the Hydra (it's said)
to_path:
            ldy         #0
            ldx         #5
            lda         new
            cmp         #'f'
            beq         @char
:
            lda         s_slgrid,y
            sta         hpath,y
            iny
            cpy         #6
            bne         :-
@char:
            lda         new,x
            sta         hpath,y
            beq         @end
            cmp         #':'
            bne         :+
            cpx         new_colon                           ; (The port's, not one in the path)
            bcs         :+
            lda         #'!'
            sta         hpath,y
:
            inx
            iny
            cpy         #PATH_MAX + 2
            bne         @char
            bra         @long
@end:
            cpy         #2                                  ; (Its last / or /. : not in a file's name here)
            bcc         :++
            lda         hpath - 1,y
            cmp         #'/'
            beq         :+
            cmp         #'.'
            bne         :++
            lda         hpath - 2,y
            cmp         #'/'
            bne         :++
:
            dey
            lda         #0
            sta         hpath,y
            bra         @end
:
            cpy         #PATH_MAX + 1
            bcs         @long
            rts
@long:
            LDR         r0, new
            jsr         say_new
            jsr         say_add
            LDR         r0, s_colon
            jsr         say_add
            LDR         r0, s_toolong
            jsr         say_add
            jmp         say_end
; new_colon: where new's path starts (parse's new_at; or found: a page gone back to's)
find_at:
            ldx         #5
:
            lda         new,x
            cmp         #'/'
            beq         :+
            inx
            bra         :-
:
            stx         new_at
            rts
new_colon   = new_at

; Has the link to the SURF at r0 been followed?  (LAYOUT_DO asks: no library calls)
v_visited:
            MOVR        s, r0
            jsr         set_raw
            lda         #1
            sta         quiet
            sta         bypage
            jsr         parse
            stz         quiet
            stz         bypage
            bcs         @rts
            LDR         p, new
            jsr         sum
            lda         b_seen
            sta         $00
            ldx         #0
@next:
            cpx         vis_i
            beq         @no
            lda         vis_a,x
            cmp         h0
            bne         @other
            lda         vis_b,x
            cmp         h1
            bne         @other
            lda         vis_c,x
            cmp         h2
            beq         @yes
@other:
            inx
            bra         @next
@yes:
            clc
            rts
@no:
            sec
@rts:
            rts
; The page is one that's been seen
visit:
            LDR         p, cur
            jsr         sum
seen_it:
            lda         b_seen
            sta         $00
            ldx         vis_i
            cpx         #255                                ; (Then they start again)
            bne         :+
            ldx         #0
:
            lda         h0
            sta         vis_a,x
            lda         h1
            sta         vis_b,x
            lda         h2
            sta         vis_c,x
            inx
            stx         vis_i
            rts

; ---- Documents

; The temporary file's name: r0
temp_name:
            jsr         GETPID
            and         #$0F
            ora         #'a' - 1
            sta         s_temp_pid
            lda         temp_i
            and         #3
            ora         #'0'
            sta         s_temp_i
            LDR         r0, s_temp
            rts
; Another one made: C = 0, sfd; C = 1, .A the error
temp_make:
            inc         temp_i
            lda         temp_i                              ; (Not the page's own)
            and         #3
            cmp         ptemp
            bne         :+
            inc         temp_i
:
            jsr         temp_name
temp_new:
            lda         #O_RDWR | O_TRUNC
            jsr         OPEN
            bcc         @open
            cmp         #E_NOENT
            bne         @bad
            LDR         r0, s_temp
            lda         #O_RDWR
            ldx         #0
            jsr         CREATE
            bcs         :+
@open:
            sta         sfd
            stz         ob_n
            stz         ob_bad
            clc
:
            rts
@bad:
            sec
            rts
; .A into the file sfd, by way of ob.  Keeps .X, .Y
.bss
ob:         .res        256
ob_n:       .res        1
ob_bad:     .res        1                                   ; An error's
.code
oput:
            phx
            ldx         ob_n
            sta         ob,x
            inc         ob_n
            bne         :+
            phy
            lda         #0
            ldx         #1
            jsr         owrite
            ply
:
            plx
            rts
oflush:                                                     ; ... and what's left.  C = 1: .A, an error there's been
            lda         ob_n
            beq         :+
            ldx         #0
            jsr         owrite
            stz         ob_n
:
            lda         ob_bad
            cmp         #1
            rts
owrite:
            sta         r1
            stx         r1 + 1
            LDR         r0, ob
            lda         ob_bad
            bne         @rts
            lda         sfd
            jsr         WRITE
            bcs         @bad
            cmp         ob_n                                ; All of it?  (WRITE keeps an error to itself after some of it)
            bne         @short
            txa
            ora         ob_n                                ; (ob_n = 0: it was 256)
            bne         @rts
@short:
            lda         #E_INTR
            ldx         noted
            bne         @bad
            lda         #E_IO
@bad:
            sta         ob_bad
@rts:
            rts
oputs:                                                      ; The string at .X/.Y
            stx         p
            sty         p + 1
            ldy         #0
:
            lda         (p),y
            beq         :+
            jsr         oput
            iny
            bne         :-
:
            rts
oputq:                                                      ; ... with a ~ before each ~ { }
            stx         p
            sty         p + 1
            ldy         #0
:
            lda         (p),y
            beq         :+
            jsr         oputc
            iny
            bne         :-
:
            rts
oputc:
            cmp         #'~'
            beq         @tilde
            cmp         #'{'
            beq         @tilde
            cmp         #'}'
            bne         @put
@tilde:
            pha
            lda         #'~'
            jsr         oput
            pla
@put:
            jmp         oput
.macro OPUTS label
            ldx         #<label
            ldy         #>label
            jsr         oputs
.endmacro

; An fd's offset back to its start: .A
rewind:
            stz         r0
            stz         r0 + 1
            stz         r1
            stz         r1 + 1
            ldx         #0
            jmp         SEEK

; The text nfd has as a document, a ~pre: nfd that instead.  C = 1: .A, why not
as_text:
            jsr         temp_make
            bcs         @rts
            OPUTS       s_pre
@read:
            LDR         r0, abuf
            LDR         r1, 255
            lda         nfd
            jsr         READ
            bcs         @bad
            cmp         #0
            beq         @end
            sta         t0
            ldx         #0
:
            lda         abuf,x
            cmp         #CR
            beq         :+
            jsr         oputc
:
            inx
            cpx         t0
            bne         :--
            bra         @read
@end:
            lda         #'}'
            jsr         oput
            jsr         oflush
            bcs         @bad
            lda         nfd
            jsr         CLOSE
            lda         sfd
            sta         nfd
            jsr         rewind
            clc
@rts:
            rts
@bad:
            pha
            lda         sfd
            jsr         CLOSE
            pla
            sec
            rts

; What new is, by its name's end: C = 0: ntext 0 IDML, 1 a text, 2 a picture (surf's); C = 1: it can't be shown
type_of:
            lda         #2
            sta         ntext
            lda         aspic                               ; (A page's picture)
            bne         @good
            ldx         #0
            ldy         #0                                  ; (Past the last . of its last name: 0 none)
@char:
            lda         new,x
            beq         @have
            inx
            cmp         #'/'
            bne         :+
            ldy         #0
:
            cmp         #'.'
            bne         @char
            txa
            tay
            bra         @char
@have:
            lda         #1
            sta         ntext
            cpy         new_at
            bcc         @good                               ; (None)
            sty         t0
            ldx         #0
@type:
            lda         types,x
            beq         @bad
            ldy         t0
:
            lda         new,y
            jsr         lower
            cmp         types,x
            bne         @no
            cmp         #0
            beq         @is
            inx
            iny
            bra         :-
@no:
            lda         types,x
            beq         :+
            inx
            bra         @no
:
            inx
            bra         @type
@is:
            cpx         #4                                  ; (idml's the first)
            bne         :+
            stz         ntext
:
            cpx         #8                                  ; (And bmx the next: surf's)
            bne         @good
            lda         drawn
            beq         @bad
            inc         ntext
            lda         onlyidml
            bne         @bad
@good:
            clc
            rts
@bad:
            sec
            rts
; ": it isn't a text, and can't be shown"
cant:
            jsr         say_new
            LDR         r0, new
            jsr         say_add
            LDR         r0, s_cant
            jsr         say_add
            jmp         say_end

; new's document: C = 0: nfd, and ntext <> 0 if it's made of a text; C = 1: there's none (said)
fetch:
            stz         nlist
            jsr         to_path
            bcc         * + 3
            rts
            lda         noted                               ; (Ctrl-C, before there was a wait for it to end)
            beq         * + 5
            jmp         @stop
            LDR         r0, hpath
            LDR         r1, statbuf
            jsr         STAT
            bcc         * + 5
            jmp         @why
            ldx         #0                                  ; (.X: new's end.  t1 = 0: that's /. , a folder's files)
:
            lda         new,x
            beq         :+
            inx
            bra         :-
:
            lda         new - 1,x
            eor         #'.'
            bne         :+
            lda         new - 2,x
            eor         #'/'
:
            sta         t1
            lda         statbuf + SR_QTYPE
            bmi         @directory
            ldx         t1
            bne         :+
            lda         #E_NOTDIR
            jmp         say_why
:
            jsr         type_of
            bcc         :+
            lda         onlyidml
            bne         @cant
            jmp         no_show                             ; (... but a copy can be kept)
@cant:
            jmp         cant
:
            lda         ntext
            and         onlyidml
            bne         @cant
            LDR         r0, hpath
            lda         #O_READ
            jsr         OPEN
            bcs         @why
            sta         nfd
            lda         ntext
            beq         @good
            cmp         #2
            beq         @good
            jsr         as_text
            bcs         @close
@good:
            clc
            rts
@close:
            pha
            lda         nfd
            jsr         CLOSE
            pla
@why:
            cmp         #E_INTR
            bne         :+
@stop:
            jsr         unnote
            SAY         s_stopped
@rts:
            rts
:
            jmp         say_why
@directory:                                                 ; Its index.idml, or its files
            stz         ntext
            stx         t0
            lda         t1
            beq         @list
            lda         new - 1,x
            cmp         #'/'
            beq         :+
            lda         #'/'
            sta         new,x
            inx
            stz         new,x
:
            stx         t0
            cpx         #SURF_MAX - 10 + 1                  ; (No room in new for index.idml: a list of it)
            bcs         @list
            ldy         #0
:
            lda         s_index,y
            sta         new,x
            beq         :+
            inx
            iny
            bra         :-
:
            lda         #1                                  ; (Too long a name isn't there)
            sta         quiet
            jsr         to_path
            stz         quiet
            bcs         @list
            LDR         r0, hpath
            lda         #O_READ
            jsr         OPEN
            bcs         :+
            sta         nfd
            rts
:
            cmp         #E_NOENT
            bne         @why
@list:
            ldx         t0
            stz         new,x
            jsr         to_path
            jsr         as_list
            bcs         @why
            inc         nlist
            rts

; new gone to, as how says.  C = 1: the page is as it was
go:
            ldx         #<s_hselect
            ldy         #>s_hselect
            jsr         hk_open
            bcc         :+
            rts
:
            LDR         p, new ; (A link's seen by what it asks for, a directory's say, and by
            jsr         sum                                 ;   what that was)
            ldx         #2
:
            lda         h0,x
            sta         asked,x
            dex
            bpl         :-
            jsr         say_fetching
            jsr         fetch
            bcc         :+
            jmp         hk_failed
:
            lda         ntext
            cmp         #2
            bne         @page
            jsr         pic_alone                           ; (A picture, till a key: then what there was)
            lda         have
            bne         :+
            lda         #'g'
            sta         asking
:
            bcc         :+
            jmp         hk_failed
:
            lda         #1                                  ; (Its link has been followed)
            sta         fresh
            jsr         @sum
            sec
            rts
@page:
            jsr         arrived
@sum:
            ldx         #2
:
            lda         asked,x
            sta         h0,x
            dex
            bpl         :-
            jsr         seen_it
            clc
@rts:
            rts
; ... its document nfd
arrived:
            jsr         code_leave
            lda         have
            beq         @take
            lda         how
            bne         @leave
            jsr         remember
@leave:
            lda         pfd
            bmi         @take
            jsr         CLOSE
@take:
            COPYS       cur, new
            COPYS       part, npart
            lda         nfd
            sta         pfd
            lda         temp_i
            and         #3
            sta         ptemp
            stz         nvals
            lda         ntext
            sta         istext
            lda         nlist
            sta         islist
            lda         #1
            sta         have
            stz         answer
            stz         source
            lda         how
            dec
            beq         :+                                  ; (The same again: where it was)
            stz         top
            stz         top + 1
            stz         ch_n
:
            jsr         pics_clear
            lda         how
            dec
            bne         :+
            jsr         pics_back
:
            jsr         visit
            jsr         load
            jmp         code_page

; The page's document read, with its looks
load:
            stz         found
            stz         editing
            jsr         doc_open
            jsr         read_page
            jsr         wanted                              ; What looks it asks for
            jsr         lib_IDML_LOOKS_NEW
            lda         nolooks
            bne         @own
            stz         iwant
@looks:
            lda         iwant
            cmp         nwant
            beq         @its
            jsr         want_at
            MOVR        p, q
            LDR         q, new
            jsr         copy
            jsr         find_at
            lda         #1
            sta         onlyidml
            jsr         fetch
            stz         onlyidml
            bcs         @next
            lda         nfd
            jsr         lib_IDML_READ
            bcs         :+
            jsr         lib_IDML_LOOKS_ADD
:
            lda         nfd
            jsr         CLOSE
@next:
            inc         iwant
            bra         @looks
@its:
            lda         nwant
            beq         :+
            jsr         read_page
:
            jsr         lib_IDML_LOOKS_ADD
@own:                                                       ; Its reader's, the last
            lda         #HK_LOOKS
            ldx         #<s_hlooks
            ldy         #>s_hlooks
            jsr         hk_plain
            bcs         @page
            jsr         own_looks
            bcs         @page
            jsr         read_page
@page:
            lda         keep                                ; (Its looks on or off: its things are what they were)
            bne         :+
            jsr         lib_LAYOUT_NEW
            jsr         pics_new
:
            jsr         pics_reread
            stz         keep
            stz         title
            jsr         lib_LAYOUT_TITLE
            bcs         :+
            MOVR        s, r0
            LDR         q, title
            ldx         #126
            jsr         latin
:
            lda         #1
            sta         changed
            inc
            sta         fresh
            jmp         unnote                              ; (Ctrl-C has done what it does)

; Its reader's looks laid on.  C = 1: there are none, and the document read is what it was
own_looks:
            LDR         r0, s_looks
            lda         #O_READ
            jsr         OPEN
            bcs         @rts
            pha
            lda         #2
            sta         toks
            pla
            pha
            jsr         lib_IDML_READ
            bcs         :+
            jsr         lib_IDML_LOOKS_ADD
            bra         :++
:
            LDR         r0, s_badlooks
            jsr         say
:
            pla
            jsr         CLOSE
            clc
@rts:
            rts

; Ctrl-C forgotten: what it was for has stopped.  (A script ends)
unnote:
            lda         script
            bne         :+
            stz         noted
:
            rts

; The fd that has what's shown: the document's, or its text's, made now.
doc_open:
            lda         dfd
            bmi         :+
            jsr         CLOSE
            lda         #$FF
            sta         dfd
:
            lda         istext                              ; (Its text already)
            bne         @its
            lda         source
            beq         @its
            lda         pfd
            jsr         rewind
            lda         pfd
            jsr         DUP
            bcs         @why
            sta         nfd
            jsr         as_text
            bcs         @close
            lda         nfd
            sta         dfd
@its:
            rts
@close:
            pha
            lda         nfd
            jsr         CLOSE
            pla
@why:
            stz         source
            jmp         say_cur
; "the page's SURF: the error .A's text"
say_cur:
            pha
            jsr         say_new
            LDR         r0, cur
            jsr         say_add
            pla
            jmp         say_more_why

; What's shown, read.  One that's wrong is said, and shown as it was sent
read_page:
            stz         toks
            jsr         read_it
            bcc         @rts
            cmp         #E_INVAL
            beq         :++
            cmp         #E_INTR
            bne         :+
            SAY         s_stopped
            bra         @empty
:
            jsr         say_cur
            bra         @empty
:
            MOVR        p, r0                               ; (What's wrong)
            jsr         say_new
            LDR         r0, cur
            jsr         say_add
            LDR         r0, s_colon
            jsr         say_add
            MOVR        r0, p
            jsr         say_add
            jsr         say_end
            lda         source
            ora         istext
            bne         @empty
            lda         #1
            sta         source
            jsr         doc_open
            jsr         read_it
            bcc         @rts
@empty:                                                     ; Nothing, then
            jsr         temp_make
            bcs         @rts
            lda         sfd
            jsr         lib_IDML_READ
            lda         sfd
            jsr         CLOSE
@rts:
            lda         dfd
            bmi         :+
            inc         toks
:
            rts
; ... as it is: C and READ's answers
read_it:
            jsr         @fd
            jsr         rewind
            jsr         @fd
            jsr         lib_IDML_READ
            rts
@fd:
            lda         dfd
            bpl         :+
            lda         mfd                                 ; (As its code has made it)
            bpl         :+
            lda         pfd
:
            rts

; The looks the document read asks for: want, nwant.  Only those on the page's own host: another would learn who reads it
wanted:
            stz         nwant
            stz         iwant
@next:
            lda         iwant
            jsr         lib_IDML_LOOKS_WANTED
            bcs         @rts
            MOVR        s, r0
            jsr         set_raw
            lda         #1
            sta         bypage
            jsr         parse
            stz         bypage
            bcs         @on
            ldx         #0
:
            lda         new,x
            cmp         cur,x
            bne         @on
            inx
            cpx         new_at
            bcc         :-
            lda         cur,x
            cmp         #'/'
            bne         @on
            lda         nwant
            jsr         want_at
            LDR         p, new
            jsr         copy
            inc         nwant
@on:
            inc         iwant
            lda         nwant
            cmp         #LOOKS_MAX
            bne         @next
@rts:
            rts
; q = the .Ath of want
want_at:
            ldx         b_seen
            stx         $00
            tax
            LDR         q, want
@next:
            dex
            bmi         @rts
            clc
            lda         q
            adc         #SURF_MAX + 2
            sta         q
            bcc         @next
            inc         q + 1
            bra         @next
@rts:
            rts

; ---- The pages gone from

; q = the .Ath, its bank in place
hist_at:
            stz         q
            lsr
            ror         q
            ora         #$80
            sta         q + 1
            lda         b_hist
            sta         $00
            rts
; The page, before it's left.  (A form's answer isn't kept: it can't be fetched)
remember:
            lda         answer
            bne         @rts
            lda         nhist
            cmp         #HISTS
            bcc         @room
            lda         b_hist                              ; (Full: the first forgotten)
            sta         $00
            LDR         p, $8000 + HIST_SIZE
            LDR         q, $8000
            ldy         #0
:
            lda         (p),y
            sta         (q),y
            iny
            bne         :-
            inc         q + 1
            inc         p + 1
            lda         p + 1
            cmp         #$9F
            bcc         :-
            ldy         #HIST_SIZE - 1                      ; (The last: half of that)
:
            lda         (p),y
            sta         (q),y
            dey
            bpl         :-
            dec         nhist
@room:
            lda         nhist
            jsr         hist_at
            LDR         p, cur
            jsr         copy
            ldy         #HIST_SIZE - 4
            lda         top
            sta         (q),y
            iny
            lda         top + 1
            sta         (q),y
            iny
            lda         ch_n
            sta         (q),y
            inc         nhist
@rts:
            rts
back:
            lda         have
            beq         :+
            lda         source                              ; (Its text shown: the page itself)
            beq         :+
            lda         istext
            bne         :+
            jmp         show_source
:
            lda         nhist
            bne         :+
            SAY         s_first
            rts
:
            dec
            jsr         hist_at
            MOVR        p, q
            LDR         q, new
            jsr         copy
            jsr         find_at
            stz         npart
            lda         #2
            sta         how
            jsr         go
            bcs         @rts
            dec         nhist
            lda         nhist
            jsr         hist_at
            ldy         #HIST_SIZE - 4
            lda         (q),y
            sta         top
            iny
            lda         (q),y
            sta         top + 1
            iny
            lda         (q),y
            sta         ch_n
            jsr         pics_back
@rts:
            rts

; ---- Going

; To raw: its reader's (bypage 0), or a link's
visit_raw:
            jsr         parse
            stz         bypage
            bcs         @rts
            stz         how
            lda         npart                               ; A part of this page?
            beq         @go
            lda         have
            beq         @go
            ldx         #0
:
            lda         new,x
            cmp         cur,x
            bne         @go
            inx
            cmp         #0
            bne         :-
            COPYS       part, npart
            lda         #1
            sta         fresh
@rts:
            rts
@go:
            jmp         go
; The page again
again:
            lda         answer
            beq         :+
            SAY         s_answer
            rts
:
            COPYS       new, cur
            jsr         find_at
            stz         npart
            lda         #1
            sta         how
            jmp         go
; Its text, or the page, whichever isn't shown
show_source:
            lda         istext
            bne         @rts
            lda         source
            eor         #1
            sta         source
            stz         top
            stz         top + 1
            stz         ch_n
            lda         pcode                               ; (Its things are its code's too)
            sta         keep
            jmp         load
@rts:
            rts
looks:
            lda         nolooks
            eor         #1
            sta         nolooks
            inc         keep
            jsr         load
            lda         nolooks
            beq         :+
            SAY         s_looksoff
            rts
:
            SAY         s_lookson
            rts

; ---- What's typed in the inputs

; The record .A/.X's: p, its bank in place; C = 1: nothing has been
val_find:
            sta         rec
            stx         rec + 1
            lda         b_vals
            sta         $00
            LDR         p, $8000
            ldx         nvals
            beq         @no
@next:
            lda         (p)
            cmp         rec
            bne         @other
            ldy         #1
            lda         (p),y
            cmp         rec + 1
            beq         @yes
@other:
            jsr         val_next
            dex
            bne         @next
@no:
            sec
            rts
@yes:
            clc
            rts
val_next:
            clc
            lda         p
            adc         #128
            sta         p
            bcc         :+
            inc         p + 1
:
            rts
; LAYOUT_DO asks: what's in the input .A/.X?
v_value:
            jsr         val_find
            bcs         @rts
            ldy         #2
:
            lda         (p),y
            sta         cbuf - 2,y
            beq         :+
            iny
            bra         :-
:
            LDR         r0, cbuf
            clc
@rts:
            rts
; What's in the input .A/.X (rec) now, for val_out: what's typed (C = 0), or what the document says
val_now:
            stz         its
            jsr         val_find
            bcc         val_copy
            inc         its
            rts
; The input .A/.X's text now, to be typed in: vbuf.  C = 1: it's the document's still, and .Y its length; past VAL_MAX, it's cut
val_get:
            jsr         val_find
            bcs         val_its
val_copy:
            ldy         #2
:
            lda         (p),y
            sta         vbuf - 2,y
            beq         :+
            iny
            bra         :-
:
            clc
            rts
val_its:
            stz         vbuf
            LDR         r0, s_value
            lda         rec
            ldx         rec + 1
            jsr         lib_LAYOUT_ATTR
            ldy         #0
            bcs         @rts
            pha
            MOVR        s, r0
            LDR         q, vbuf
            ldx         #VAL_MAX + 1
            jsr         latin
            pla
            cmp         #255                                ; (There may be more)
            bcc         :+
            tay
:
            sec
@rts:
            rts
; What's typed in the input .A/.X forgotten: it's as the document says
val_drop:
            jsr         val_find
            bcs         val_new
            dec         nvals                               ; (The last one's in its place)
            lda         nvals
            lsr
            ora         #$80
            sta         q + 1
            lda         #0
            ror
            sta         q
            ldy         #127
:
            lda         (q),y
            sta         (p),y
            dey
            bpl         :-
            bra         val_new
; vbuf is in it from now on
val_set:
            jsr         val_find
            bcc         @have
            lda         nvals
            cmp         #VALS
            bcc         :+
            SAY         s_toomany
            rts
:
            inc         nvals
            lda         rec
            sta         (p)
            ldy         #1
            lda         rec + 1
            sta         (p),y
@have:
            ldy         #2
:
            lda         vbuf - 2,y
            sta         (p),y
            beq         :+
            iny
            bra         :-
:
val_new:
            lda         #1
            sta         fresh
            sta         changed
            rts
; vbuf, a check's: is it ticked?  Z = 1: no
ticked:
            lda         vbuf
            beq         @rts
            ldx         #3
:
            lda         vbuf,x
            cmp         s_nil,x
            bne         @rts
            dex
            bpl         :-
            inx
@rts:
            rts

; ---- Things on the page

; The byte at .Y of the record .A/.X.  p: the record, its bank in place
rec_at:
            sta         p
            stx         p + 1
            lda         IDML_IDS
            sta         $00
            lda         (p),y
            rts

; An attribute (r0) of what's acted on (rec), or of FORM's or FIELD's (rec + 1 0), as raw text at r0.  C = 1: none
attr:
            lda         rec
            ldx         rec + 1
            jsr         lib_LAYOUT_ATTR
            rts
; Is it the word at .X/.Y?  Z = 1: yes
attr_is:
            stx         q
            sty         q + 1
            jsr         attr
            bcs         @no
            ldy         #0
:
            lda         (r0),y
            jsr         lower
            cmp         (q),y
            bne         @rts
            iny
            cmp         #0
            bne         :-
@rts:
            rts
@no:
            lda         #1
            rts
.macro ATTR_IS name, word
            LDR         r0, name
            ldx         #<word
            ldy         #>word
            jsr         attr_is
.endmacro

; The nth thing (.A) chosen.  C = 1: there isn't one
pick:
            pha
            jsr         tell_edit
            MOVR        ch_was, IDML_CHOSEN
            pla
            sta         t0
            ldx         #0
            jsr         lib_LAYOUT_ACT
            bcs         @rts
            sta         IDML_CHOSEN
            stx         IDML_CHOSEN + 1
            sta         rec
            stx         rec + 1
            lda         t0
            sta         ch_n
            lda         #1
            sta         fresh
            jsr         tell_choice
            lda         rec
            ldx         rec + 1
            ldy         #IR_ROW + 1
            jsr         rec_at
            cmp         #$FF
            beq         @rts                                ; (Nowhere)
            sta         row + 1
            dey
            lda         (p),y
            sta         row
            jsr         reveal
            clc
@rts:
            rts
; What was chosen isn't, and what is is
tell_choice:
            lda         ch_was
            cmp         rec
            bne         :+
            lda         ch_was + 1
            cmp         rec + 1
            beq         @rts
:
            lda         rec
            pha
            lda         rec + 1
            pha
            lda         ch_was + 1
            beq         :+
            lda         #EV_LEAVE
            jsr         wants
            bcs         :+
            LDR         s, s_unchosen
            lda         ch_was
            ldx         ch_was + 1
            jsr         tell_bare
:
            plx
            pla
            sta         rec
            stx         rec + 1
            lda         #EV_CHOOSE
            jsr         wants
            bcs         @rts
            LDR         s, s_chosen
            lda         rec
            ldx         rec + 1
            jmp         tell_bare
@rts:
            rts
; The row brought to where it's seen
reveal:
            lda         row
            cmp         top
            lda         row + 1
            sbc         top + 1
            bcs         :+
            MOVR        top, row
            rts
:
            clc                                             ; (Past the last: top = row - height + 1)
            lda         top
            adc         height
            sta         n
            lda         top + 1
            adc         #0
            sta         n + 1
            lda         row
            cmp         n
            lda         row + 1
            sbc         n + 1
            bcc         @rts
            sec
            lda         row
            sbc         height
            sta         top
            lda         row + 1
            sbc         #0
            sta         top + 1
            inc         top
            bne         @rts
            inc         top + 1
@rts:
            rts
; How many things can be acted on, as far as it's numbered here: .A
seen:
            lda         IDML_SEEN + 1
            beq         :+
            lda         #255
            rts
:
            lda         IDML_SEEN
            rts
; The next thing, or the one before.  Of none, the first that's on the screen or after, or the last before it
choose_next:
            jsr         seen
            beq         @rts
            sta         t1
            lda         ch_n
            bne         @on
            jsr         first_seen
            bra         @pick
@on:
            inc
@pick:
            cmp         t1
            beq         :+
            bcc         :+
            lda         #1
:
            jmp         pick
@rts:
            rts
choose_last:
            jsr         seen
            beq         @rts
            sta         t1
            lda         ch_n
            bne         :+
            jsr         first_seen
:
            dec
            bne         :+
            lda         t1
:
            jmp         pick
@rts:
            rts
; The number of the first at the screen's first row or after: .A (past the last, if there's none)
first_seen:
            stz         t0
@next:
            inc         t0
            lda         t0
            ldx         #0
            jsr         lib_LAYOUT_ACT
            bcs         @have
            ldy         #IR_ROW
            jsr         rec_at
            cmp         top
            iny
            lda         (p),y
            sbc         top + 1
            bcc         @next
@have:
            lda         t0
            rts

; What's chosen acted on
act:
            lda         ch_n
            bne         * + 5
            jmp         act_rts
            lda         IDML_CHOSEN
            sta         rec
            ldx         IDML_CHOSEN + 1
            stx         rec + 1
            beq         act_rts
            ldy         #IR_KIND
            jsr         rec_at
            cmp         #IK_LINK
            beq         act_link
            ldx         drawn
            beq         :+
            cmp         #IK_PICTURE
            beq         act_picture
:
            cmp         #IK_CHECK
            bne         * + 5
            jmp         act_check
            cmp         #IK_TEXT
            bne         * + 5
            jmp         act_text
            cmp         #IK_BUTTON
            bne         act_press
            ATTR_IS     s_action, s_submit
            bne         act_press
            MOVR        button, rec
            jmp         submit
act_press:                                                     ; Its look's pressed, or not
            lda         #EV_PRESS
            jsr         wants
            bcs         :+
            jsr         tell_edit
            jsr         rec_id
            bcs         :+
            lda         #DO_TOGGLE
            ldx         #<s_press
            ldy         #>s_press
            jsr         qasked
            QS          s_nils
            jmp         qend
:
            lda         rec
            ldx         rec + 1
toggle:
            ldy         #IR_PRESSED
            jsr         rec_at
            eor         #1
            sta         (p),y
            lda         #1
            sta         fresh
            sta         changed
act_rts:
            rts
act_picture:                                                ; (Alone, whatever its name says it is)
            inc         aspic
            jsr         follow
            stz         aspic
            rts
act_link:
            lda         #EV_FOLLOW
            jsr         wants
            bcs         follow
            jsr         tell_edit
            jsr         link_raw
            bcs         act_rts
            jsr         parse
            stz         bypage
            bcs         act_rts
            jsr         rec_id
            bcs         follow
            lda         #DO_LINK
            ldx         #<s_follow
            ldy         #>s_follow
            jsr         qasked
            jsr         qmark                               ; (Its part too)
            ldx         #<new
            ldy         #>new
            jsr         qtext
            lda         npart
            beq         :+
            lda         #'#'
            jsr         qput
            ldx         #<npart
            ldy         #>npart
            jsr         qtext
:
            jsr         qmark
            jmp         qend
follow:
            jsr         link_raw
            bcs         act_rts
            jmp         visit_raw
link_raw:
            LDR         r0, s_surf
            jsr         attr
            bcs         act_rts
            MOVR        s, r0
            jsr         set_raw
            lda         #1
            sta         bypage
            clc
            rts
act_check:
            lda         rec
            ldx         rec + 1
            jsr         val_get
            jsr         ticked
            beq         :+
            stz         vbuf
            bra         :++
:
            COPYS       vbuf, s_on
:
            lda         rec
            ldx         rec + 1
            jsr         val_set
            jmp         tell_change
act_text:
            lda         script
            beq         * + 5
            jmp         act_rts
            lda         rec
            sta         ed_rec
            ldx         rec + 1
            stx         ed_rec + 1
            jsr         val_get
            stz         ed_its
            bcc         :+
            inc         ed_its
            cpy         #VAL_MAX + 1
            bcc         :+
            SAY         s_nottyped
            rts
:
            COPYS       ed_old, vbuf
            lda         #1
            sta         editing
            rts

; ---- Forms

; The form the button's in sent, and its answer the page.  What's sent is danlang's hash as its freeze writes it:
; (hash {:name "Ann"} {:big T})
submit:
            lda         button
            ldx         button + 1
            jsr         lib_LAYOUT_FORM
            bcc         :+
            SAY         s_noform
            rts
:
            lda         direct                              ; (Its code first)
            bne         @send
            lda         #EV_PRESS | EV_SUBMIT
            jsr         wants
            bcs         @send
            jsr         tell_edit
            lda         button
            ldx         button + 1
            jsr         lib_LAYOUT_FORM
            stz         rec + 1
            jsr         field_id                            ; (The form's)
            bcs         @send
            COPYS       aname, nbuf
            MOVR        rec, button
            jsr         rec_id
            bcs         @send
            lda         #DO_SUBMIT
            ldx         #<s_press
            ldy         #>s_press
            jsr         qasked
            ldx         #<aname
            ldy         #>aname
            jsr         qquote
            jsr         qspace
            jsr         qform
            jmp         qend
@send:
            lda         button
            ldx         button + 1
            jsr         lib_LAYOUT_FORM
            stz         rec + 1
            LDR         r0, s_method
            jsr         attr
            bcs         :+
            ATTR_IS     s_method, s_submit
            beq         :+
            SAY         s_nomethod
            rts
:
            stz         raw
            stz         raw_n
            LDR         r0, s_surf
            jsr         attr
            bcs         :+
            MOVR        s, r0
            jsr         set_raw
:
            lda         #1
            sta         bypage
            jsr         parse
            stz         bypage
            bcs         @rts
            ldx         #<s_hsubmit
            ldy         #>s_hsubmit
            jsr         hk_open
            bcs         @rts
            jsr         to_path
            bcs         @rts
            jsr         type_of
            bcs         @cant
            lda         ntext
            cmp         #2
            bne         :+
@cant:
            jmp         cant
:
            jsr         say_fetching
            lda         noted
            bne         @stop
            jsr         form_open
            bcs         @why
            stz         ob_n
            stz         ob_bad
            jsr         form_text
            jsr         oflush
            bcs         @close
            lda         sfd
            jsr         rewind
            lda         sfd
            sta         nfd
            lda         ntext
            beq         :+
            jsr         as_text
            ldx         nfd
            stx         sfd
            bcs         @close
:
            stz         how
            jsr         arrived
            lda         #1
            sta         answer
@rts:
            rts
@close:
            pha
            lda         sfd
            jsr         CLOSE
            pla
@why:
            tax
            beq         @rts                                ; (Said)
            cmp         #E_INTR
            bne         :+
@stop:
            jsr         unnote
            SAY         s_stopped
            rts
:
            jmp         say_why

; hpath opened, to send it the form and read its answer: sfd.  C = 1: .A, the error; or 0: it's an ordinary file, and that's said.
; What answers has no length.  What has one keeps what's written: it would be written over, the page itself if its form has no surf
form_open:
            LDR         r0, hpath
            lda         #O_RDWR
            jsr         OPEN
            bcs         @rts
            sta         sfd
            LDR         r0, statbuf
            lda         sfd
            jsr         FSTAT
            bcs         @close
            lda         statbuf + SR_LENGTH
            ora         statbuf + SR_LENGTH + 1
            ora         statbuf + SR_LENGTH + 2
            ora         statbuf + SR_LENGTH + 3
            clc
            beq         @rts
            jsr         say_new
            LDR         r0, new
            jsr         say_add
            LDR         r0, s_ordinary
            jsr         say_add
            jsr         say_end
            lda         #0
@close:
            pha
            lda         sfd
            jsr         CLOSE
            pla
            sec
@rts:
            rts

form_text:
            OPUTS       s_hash
            lda         button
            ldx         button + 1
            jsr         lib_LAYOUT_FORM
@field:
            jsr         field_next
            bcc         :+
            lda         #')'
            jmp         oput
:
            bne         @text
            jsr         @named
            OPUTS       s_true
            bra         @field
@text:
            jsr         @named
            ldx         #<code::oput                        ; (Its stub: val_out's in the other bank)
            ldy         #>code::oput
            jsr         val_out
            lda         #'}'
            jsr         oput
            bra         @field
@named:
            OPUTS       s_pair
            OPUTS       nbuf
            lda         #' '
            jmp         oput
; Enter in a form's last text sends it, if it has a button that does
send_if_last:
            lda         ed_rec
            ldx         ed_rec + 1
            jsr         lib_LAYOUT_FORM
            bcs         @rts
            stz         button + 1
            stz         n + 1
@field:
            jsr         lib_LAYOUT_FIELD
            bcs         @end
            sta         last
            stx         last + 1
            cpx         #0
            beq         @field
            ldy         #IR_KIND
            jsr         rec_at
            cmp         #IK_TEXT
            bne         :+
            MOVR        n, last
            bra         @field
:
            cmp         #IK_BUTTON
            bne         @field
            lda         button + 1
            bne         @field
            stz         rec + 1
            ATTR_IS     s_action, s_submit
            bne         @field
            MOVR        button, last
            bra         @field
@end:
            lda         button + 1
            beq         @rts
            lda         n
            cmp         ed_rec
            bne         @rts
            lda         n + 1
            cmp         ed_rec + 1
            bne         @rts
            jmp         submit
@rts:
            rts

; ---- The page laid out

relay:
            lda         have
            bne         * + 5
            jmp         @rts
            lda         fresh
            bne         * + 5
            jmp         @rts
            stz         fresh
            lda         cols
            sta         IDML_WIDTH
            lda         numbers
            sta         IDML_NUMBERS
            stz         IDML_PLAIN
            LDR         IDML_VISITED, v_visited
            LDR         IDML_VALUES, v_value
            lda         bank1
            sta         IDML_VISITED + 2
            sta         IDML_VALUES + 2
            lda         drawn
            beq         @plain
            LDR         IDML_PICTURES, code::pic_ask
            lda         bank1 + 1
            sta         IDML_PICTURES + 2
            sta         IDML_ROOM                           ; (<> 0: a box is pressed wherever it's clicked)
            jsr         pics_before
:
            jsr         @do
            bcs         @bad
            jsr         pics_after
            bcc         :+
            jsr         pics_twice
            bra         :-
:
            jsr         pics_top
            bra         @done
@plain:
            jsr         @do
            bcs         @bad
@done:
            lda         ch_n                                ; What was chosen, if the page has come back
            beq         @part
            lda         IDML_CHOSEN + 1
            bne         @part
            lda         ch_n
            ldx         #0
            jsr         lib_LAYOUT_ACT
            bcs         :+
            sta         IDML_CHOSEN
            stx         IDML_CHOSEN + 1
            jsr         @do
            bra         @part
:
            stz         ch_n
@part:
            lda         part
            beq         clamp
            LDR         r0, part
            jsr         lib_LAYOUT_ID
            stz         part
            bcs         clamp
            ldy         #IR_ROW + 1
            jsr         rec_at
            cmp         #$FF
            beq         clamp
            sta         top + 1
            dey
            lda         (p),y
            sta         top
            bra         clamp
@bad:
            jmp         say_cur
@do:
            jsr         lib_LAYOUT_DO
@rts:
            rts
; top no further than the last screenful
clamp:
            sec
            lda         IDML_ROWS
            sbc         height
            sta         n
            lda         IDML_ROWS + 1
            sbc         #0
            sta         n + 1
            bcs         :+
            stz         n
            stz         n + 1
:
            lda         n
            cmp         top
            lda         n + 1
            sbc         top + 1
            bcs         :+
            MOVR        top, n
:
            rts

; The row row as plain text: rt, rt_n
row_text:
            ldx         #0
            lda         #' '
:
            sta         rt,x
            inx
            bne         :-
            stz         rt_n
            lda         row
            ldx         row + 1
            jsr         lib_LAYOUT_ROW
@run:
            bcs         @rts
            sta         run_b
            MOVR        p, r0
            lda         IDML_STYLE
            jsr         lib_LAYOUT_STYLE
            lda         r0
            and         #AT_HIDDEN
            sta         t0
            lda         run_b
            sta         $00
            ldx         IDML_X
            ldy         #0
:
            cpy         IDML_LEN
            beq         :+
            lda         (p),y
            bit         t0
            bvc         * + 4
            lda         #' '
            sta         rt,x
            inx
            iny
            bra         :-
:
            stx         rt_n
            jsr         lib_LAYOUT_NEXT
            bra         @run
@rts:
            rts

; ---- The text looked for: find, from after the row it was found in, or the screen's first
look_for:
            lda         find_n
            bne         * + 5
            jmp         @rts
            MOVR        row, top
            lda         found
            beq         :+
            MOVR        row, f_row
            jsr         @on
:
            MOVR        n, IDML_ROWS
            stz         found
@next:
            lda         n
            ora         n + 1
            beq         @none
            jsr         @wrap
            jsr         row_text
            ldx         #0                                  ; (Is it in rt?)
@from:
            cpx         rt_n
            bcs         @no
            stx         t0
            ldy         #0
:
            lda         rt,x
            jsr         lower
            cmp         find,y
            bne         :+
            inx
            iny
            cpy         find_n
            bne         :-
            lda         t0
            sta         f_at
            MOVR        f_row, row
            inc         found
            jmp         reveal
:
            ldx         t0
            inx
            bra         @from
@no:
            jsr         @on
            lda         n
            bne         :+
            dec         n + 1
:
            dec         n
            bra         @next
@none:
            jsr         say_new
            LDR         r0, s_notfound
            jsr         say_add
            LDR         r0, find
            jsr         say_add
            jmp         say_end
@on:
            inc         row
            bne         @rts
            inc         row + 1
@rts:
            rts
@wrap:
            lda         row
            cmp         IDML_ROWS
            lda         row + 1
            sbc         IDML_ROWS + 1
            bcc         @rts
            stz         row
            stz         row + 1
            rts

; ---- The screen: each line made in lbuf, and written if it isn't what's there

lstart:
            LDR         lp, lbuf
            stz         col
            lda         #$FF
            sta         cur_sty
            stz         dec_on
            rts
; .A into it.  Keeps .A, .X, .Y
lput:
            sta         (lp)
            pha
            lda         lp + 1
            cmp         #>(lbuf + LBUF - 256)               ; (Full: the rest of the row's lost)
            pla
            bcs         :+
            inc         lp
            bne         :+
            inc         lp + 1
:
            rts
lput_latin:
            inc         col
            cmp         #$80
            bcc         lput
            pha
            lda         vera                                ; (Its font has them as they are, and the console there no UTF-8)
            beq         :+
            pla
            bra         lput
:
            pla
            pha
            cmp         #$C0
            lda         #$C2
            adc         #0
            jsr         lput
            pla
            and         #$BF
            bra         lput
lputs:
            stx         s
            sty         s + 1
            ldy         #0
:
            lda         (s),y
            beq         :+
            jsr         lput
            iny
            bne         :-
:
            rts
; lbuf to the terminal
lwrite:
            LDR         p, lbuf
:
            lda         p
            cmp         lp
            bne         :+
            lda         p + 1
            cmp         lp + 1
            beq         @rts
:
            lda         (p)
            jsr         tl_putc
            inc         p
            bne         :--
            inc         p + 1
            bra         :--
@rts:
            rts

; The line line's lbuf, if it's another than what's there
lshow:
            stz         h0
            stz         h1
            stz         h2
            LDR         p, lbuf
@byte:
            lda         p
            cmp         lp
            bne         :+
            lda         p + 1
            cmp         lp + 1
            beq         @summed
:
            lda         (p)
            jsr         sum_byte
            inc         p
            bne         @byte
            inc         p + 1
            bra         @byte
@summed:
            ldx         line
            lda         h0
            cmp         sum_a,x
            bne         @other
            lda         h1
            cmp         sum_b,x
            bne         @other
            lda         h2
            cmp         sum_c,x
            beq         @rts
@other:
            lda         h0
            sta         sum_a,x
            lda         h1
            sta         sum_b,x
            lda         h2
            sta         sum_c,x
            LDR         r0, s_hide
            jsr         tl_puts
            LDR         r0, s_csi
            jsr         tl_puts
            lda         line
            inc
            jsr         num
            LDR         r0, s_col1
            jsr         tl_puts
            jsr         lwrite
            LDR         r0, s_plain
            jsr         tl_puts
            lda         col
            cmp         cols
            bcs         @rts
            LDR         r0, s_eol
            jsr         tl_puts
@rts:
            rts
num:
            jsr         tl_setnum
            lda         #1
            jmp         tl_dec
; Nothing's known of what's there
forget:
            ldx         #LINES_MAX - 1
            lda         #$A5
:
            sta         sum_a,x
            sta         sum_b,x
            stz         sum_c,x
            dex
            bpl         :-
            rts

; The style .A, and want_rev: its sequence, if it isn't the one before's
style:
            cmp         cur_sty
            bne         :+
            ldx         want_rev
            cpx         cur_rev
            bne         :+
            rts
:
            sta         cur_sty
            ldx         want_rev
            stx         cur_rev
            jsr         lib_LAYOUT_STYLE
            lda         r0
            sta         at
            lda         drawn                               ; (textsurf's: 0, no edge's)
            beq         :+
            lda         r0 + 1
            sta         at_edge
            cmp         #2                                  ; (A double edge: a line, but bright, as the font has no double one)
            bne         :+
            lda         #AT_BOLD
            tsb         at
:
            lda         at
            and         #AT_HIDDEN
            sta         at_hidden
            MOVR        ink, r1
            MOVR        paper, r2
            lda         want_rev                            ; (What was found: the other way about)
            beq         :+
            lda         at
            eor         #AT_REV
            sta         at
:
            jsr         instead
            ADDS        s_sgr
            ldx         #0
@bit:
            lda         sgr_bits,x
            beq         @colours
            and         at
            beq         :+
            ADD         ';'
            lda         sgr_codes,x
            jsr         lput
:
            inx
            bra         @bit
@colours:
            lda         ink
            ldx         ink + 1
            ldy         #0
            jsr         colour
            lda         paper
            ldx         paper + 1
            ldy         #1
            jsr         colour
            ADD         'm'
            rts
; The colour .A/.X, as the text's (.Y 0) or its paper
colour:
            sty         t1
            jsr         lib_LAYOUT_COLOUR
            ldx         #16
            jsr         lib_LAYOUT_NEAR
            bcs         @rts
            pha
            ADD         ';'
            pla
            cmp         #8
            bcs         @bright
            pha
            lda         t1
            clc
            adc         #'3'
            jsr         lput
            pla
            ora         #'0'
            jmp         lput
@bright:
            and         #7
            pha
            lda         t1
            bne         :+
            ADD         '9'
            bra         :++
:
            ADD         '1'
            ADD         '0'
:
            pla
            ora         #'0'
            jmp         lput
@rts:
            rts

; Everything as it should be
draw:
            stz         heard
            stz         owed
            jsr         @it
            inc         ov_look
            jmp         saw_top
@it:
            lda         script
            beq         :+
            rts
:
            jsr         relay
            jsr         pics_ready
            jsr         glyphs_draw
            stz         curs_x
            stz         line
            jsr         lstart
            jsr         top_line
            jsr         lshow
            MOVR        row, top
            lda         drawn
            beq         @row
            jsr         edges_above
@row:
            inc         line
            lda         line
            cmp         height
            beq         :+
            bcs         @last
:
            jsr         lstart
            lda         have
            beq         :+
            jsr         page_line
:
            jsr         lshow
            inc         row
            bne         @row
            inc         row + 1
            bra         @row
@last:
            jsr         lstart
            jsr         last_line
            jsr         lshow
            lda         curs_x
            beq         @hidden
            LDR         r0, s_csi
            jsr         tl_puts
            lda         curs_y
            jsr         num
            lda         #';'
            jsr         tl_putc
            lda         curs_x
            jsr         num
            LDR         r0, s_show
            bra         :+
@hidden:
            LDR         r0, s_hide
:
            jsr         tl_puts
            jsr         tl_flush
            jsr         pics_draw
            jmp         glyphs_drawn

; The first: the page's SURF and title, and how far through it this is
top_line:
            ADDS        s_bar
            stz         tail
            lda         have
            bne         :+
            LDR         p, s_thegrid
            lda         cols
            jsr         put_max
            jmp         @pad
:
            jsr         percent
            sec
            lda         cols
            sbc         tail_n
            sta         room
            LDR         p, cur
            lda         room
            jsr         put_max
            lda         title
            beq         @padto
            LDR         p, s_two
            lda         room
            jsr         put_max
            LDR         p, title
            lda         room
            jsr         put_max
@padto:
            lda         room
            jsr         pad
            LDR         p, tail
            lda         cols
            jsr         put_max
@pad:
            lda         cols
; Spaces to the column .A
pad:
            sta         t0
:
            lda         col
            cmp         t0
            bcs         :+
            lda         #' '
            jsr         lput_latin
            bra         :-
:
            rts
; The text at p, to the column .A at most
put_max:
            sta         t0
            ldy         #0
:
            lda         (p),y
            beq         :+
            ldx         col
            cpx         t0
            bcs         :+
            jsr         lput_latin
            iny
            bne         :-
:
            rts
.bss
tail:       .res        8                                   ; " 45%"
tail_n:     .res        1
room:       .res        1
.code
percent:
            stz         tail
            stz         tail_n
            lda         height                              ; (All of it on the screen: nothing)
            cmp         IDML_ROWS
            lda         #0
            sbc         IDML_ROWS + 1
            bcc         * + 5
            jmp         @rts
            clc                                             ; min (rows, top + height) * 100 / rows
            lda         top
            adc         height
            sta         n
            lda         top + 1
            adc         #0
            sta         n + 1
            lda         IDML_ROWS
            cmp         n
            lda         IDML_ROWS + 1
            sbc         n + 1
            bcs         :+
            MOVR        n, IDML_ROWS
:
            ldx         #3
:
            stz         tl_num,x
            stz         tl_den,x
            dex
            bpl         :-
            ldx         #100
:
            clc
            lda         tl_num
            adc         n
            sta         tl_num
            lda         tl_num + 1
            adc         n + 1
            sta         tl_num + 1
            bcc         * + 5
            inc         tl_num + 2
            dex
            bne         :-
            MOVR        tl_den, IDML_ROWS
            jsr         tl_div
            lda         #' '
            sta         tail
            ldx         #1
            lda         tl_num
            cmp         #100
            bcc         :+
            sbc         #100
            pha
            lda         #'1'
            sta         tail,x
            inx
            pla
            bra         @tens
:
            cmp         #10
            bcc         @ones
@tens:
            ldy         #'0' - 1
:
            iny
            sec
            sbc         #10
            bcs         :-
            adc         #10
            pha
            tya
            sta         tail,x
            inx
            pla
@ones:
            ora         #'0'
            sta         tail,x
            inx
            lda         #'%'
            sta         tail,x
            inx
            stz         tail,x
            stx         tail_n
@rts:
            rts

; The page's row row
page_line:
            stz         want_rev
            lda         row
            ldx         row + 1
            jsr         lib_LAYOUT_ROW
@run:
            bcc         :+
            lda         drawn
            bne         * + 3
            rts
            jsr         pic_chosen                          ; (A bar down the side of a picture that's what's chosen)
            bcs         @nobar
            cmp         col
            bcc         @nobar
            pha
            ADDS        s_plain
            pla
            jsr         pad
            ADDS        s_bar
            lda         #' '
            jsr         lput_latin
            ADDS        s_plain
@nobar:
            lda         #0
            jmp         line_drawing
:
            sta         run_b
            MOVR        q, r0
            lda         IDML_X
            cmp         col
            beq         @there
            bcc         @there
            lda         cur_sty                             ; (Before it: plain)
            cmp         #$FF
            beq         :+
            ADDS        s_plain
            lda         #$FF
            sta         cur_sty
:
            lda         IDML_X
            jsr         pad
@there:
            stz         n
@char:
            lda         n
            cmp         IDML_LEN
            beq         @end
            stz         want_rev
            lda         found
            beq         @styled
            lda         row
            cmp         f_row
            bne         @styled
            lda         row + 1
            cmp         f_row + 1
            bne         @styled
            sec
            lda         col
            sbc         f_at
            bcc         @styled
            cmp         find_n
            bcs         @styled
            inc         want_rev
@styled:
            lda         IDML_STYLE
            jsr         style
            lda         at_edge
            jsr         line_drawing
            lda         run_b
            sta         $00
            ldy         n
            lda         (q),y
            sta         key_c
            lda         at_hidden
            beq         :+
            lda         #' '
            bra         @put
:
            lda         key_c
            ldx         at_edge
            beq         :+
            jsr         edge_char
            bra         @put
:
            ldx         at_own
            beq         @put
            jsr         glyph
            bcs         @styled                             ; (No room for it: another style)
@put:
            jsr         lput_latin
            inc         n
            bra         @char
@end:
            lda         editing                             ; Where the typing is: at the ] of its input
            beq         @next
            lda         IDML_ACT
            cmp         ed_rec
            bne         @next
            lda         IDML_ACT + 1
            cmp         ed_rec + 1
            bne         @next
            lda         key_c
            cmp         #']'
            bne         @next
            lda         col
            sta         curs_x
            lda         line
            inc
            sta         curs_y
@next:
            jsr         lib_LAYOUT_NEXT
            jmp         @run

; ---- Edges, in a terminal's line drawing characters (surf's).  A box's top corners and its bottom ones are all + in the layout: it's
; a bottom one if there's a side, or a corner, right above it

; In line drawing characters from here on (.A <> 0), or not
line_drawing:
            cmp         #1                                  ; (0 or 1)
            lda         #0
            rol
            cmp         dec_on
            beq         @rts
            sta         dec_on
            tax
            beq         :+
            ADDS        s_dec
            rts
:
            ADDS        s_ascii
@rts:
            rts
; The character .A of an edge, at col, the nth of its run: what draws it.  open's (below) kept
edge_char:
            ldx         col
            cmp         #'|'
            beq         @side
            cmp         #'+'
            beq         @corner
            cmp         #'-'
            beq         @across
            cmp         #'='
            beq         @across
            rts
@across:
            lda         #'q'
            rts
@side:
            ldy         at_edge
            cpy         #3                                  ; (A bar has no corners)
            beq         :+
            lda         line
            sta         open,x
:
            lda         #'x'
            rts
@corner:
            ldy         #0                                  ; (l k m j: the top's left and right, the bottom's)
            lda         line
            dec
            cmp         open,x
            bne         @top
            ldy         #2
            lda         #$FF
            bra         :+
@top:
            lda         line
:
            sta         open,x
            lda         n
            beq         :+
            iny
:
            lda         @corners,y
            rts
@corners:   .byte       "lkmj"
; open: for each column, the last line that has an edge's side there, or its top's end; $FF, none.  Now as the row above the
; screen's first has them (line 0)
edges_above:
            ldx         #0
            lda         #$FF
:
            sta         open,x
            inx
            bne         :-
            lda         have
            beq         @rts
            lda         row
            ora         row + 1
            beq         @rts
            sec
            lda         row
            sbc         #1
            tay
            lda         row + 1
            sbc         #0
            tax
            tya
            jsr         lib_LAYOUT_ROW
@run:
            bcs         @rts
            sta         $00
            lda         (r0)
            pha
            lda         IDML_STYLE
            jsr         lib_LAYOUT_STYLE
            pla
            cmp         #'|'
            bne         @next
            lda         r0 + 1
            beq         @next
            cmp         #3
            beq         @next
            ldx         IDML_X
            stz         open,x
@next:
            jsr         lib_LAYOUT_NEXT
            bra         @run
@rts:
            rts

; The last: what's typed, what's said, or what can be done
last_line:
            dec         cols                                ; (A terminal may go on to a new line after its last character)
            jsr         @line
            inc         cols
            rts
@line:
            lda         asking
            beq         @said
            ADDS        s_bold
            lda         asking
            ldx         #0
            cmp         #'g'
            beq         :+
            ldx         #s_find - s_asks
            cmp         #'/'
            beq         :+
            ldx         #s_keep - s_asks
            cmp         #'s'
            beq         :+
            ldx         #s_over - s_asks
            cmp         #'y'
            beq         :+
            ldx         #s_number - s_asks
:
            clc
            txa
            adc         #<s_asks
            sta         p
            lda         #>s_asks
            adc         #0
            sta         p + 1
            lda         cols
            jsr         put_max
            clc                                             ; (Its end, if there isn't room for it all)
            lda         col
            adc         ask_n
            sec
            sbc         cols
            bcs         :+
            lda         #0
:
            adc         #<ask                               ; (C = 1: one more, for the cursor)
            sta         p
            lda         #>ask
            adc         #0
            sta         p + 1
            lda         cols
            jsr         put_max
            lda         col
            inc
            sta         curs_x
            lda         lines
            sta         curs_y
            rts
@said:
            lda         said_n
            beq         @hint
            ADDS        s_bold
            LDR         p, said
            lda         cols
            jmp         put_max
@hint:
            ADDS        s_quiet
            LDR         p, s_hint
            lda         editing
            beq         :+
            LDR         p, s_edhint
:
            lda         cols
            jmp         put_max

; "Fetching ...", at once
say_fetching:
            lda         script
            bne         @rts
            lda         lines
            dec
            sta         line
            jsr         lstart
            ADDS        s_quiet
            LDR         p, s_fetching
            lda         cols
            jsr         put_max
            jsr         lshow
            jmp         tl_flush
@rts:
            rts

; ---- As a program of keys

by_keys:
            LDR         r0, s_consctl
            lda         #O_WRITE
            jsr         OPEN
            bcs         @none
            sta         cfd
            LDR         r0, s_cons
            lda         #O_READ
            jsr         OPEN
            bcs         @none
            sta         kfd
            LDR         r0, s_rawon
            LDR         r1, 5
            lda         cfd
            jsr         WRITE
            jsr         vera_start
            jsr         glyphs_begin
            jsr         sized
            lda         #'g'                                ; (No SURF: it's asked for)
            sta         asking
            lda         raw_n
            beq         @key
            stz         asking
            jsr         draw
            lda         #HK_START
            ldx         #<s_hstart
            ldy         #>s_hstart
            jsr         hk_plain
            bcs         @key
            jsr         visit_raw
            bra         @key
@none:
            pha
            LDR         r0, s_consctl
            pla
            jsr         tl_err
            jmp         tl_end
@key:
            lda         going
            bne         * + 5
            jmp         @end
            lda         noted
            beq         :+
            lda         drawn
            beq         @code
            jsr         pic_break                           ; (Pictures are coming: they're stopped)
            bcc         :+
@code:
            jsr         code_break                          ; (Its code's at something: that's stopped)
            bcc         * + 5
            jmp         @end
:
            jsr         draw
@wait:
            lda         #0                                  ; (What's there already)
            tax
            jsr         code_wait
            jsr         key_now
            bcs         @nokey
            cmp         #0
            beq         @end
            bra         @have
@nokey:
            cmp         #E_AGAIN
            bne         @note
            jsr         code_pump
            php
            jsr         do_todo
            pla
            bcs         @key
            lsr
            bcc         :+
            lda         heard                               ; (What it said shows, or may: else there may be more)
            ora         fresh
            bne         @key
            jmp         @wait
:
            lda         noted                               ; (One that came since: there would be nothing to end the wait)
            bne         @key
            jsr         pic_step
            bcc         :+
            lda         fresh
            bne         @key
            jmp         @wait
:
            jsr         blink_step
            jsr         blink_wait
            bcs         @note
            bra         @wait
@have:
            inc         owed                                ; (A draw; those that change nothing take it back)
            bne         :+
            dec         owed
:
            jsr         on_key
            lda         noted
            bne         @key
            lda         going
            beq         @end
            lda         key                                 ; What's been typed on is done before it's drawn, but after Enter
            cmp         #CR
            beq         @again
            jsr         key_now
            bcs         :+
            cmp         #0
            bne         @have
:
            lda         owed                                ; (Nothing's changed: the mouse's button let go, a turn of its
            ora         heard                               ;   wheel at the page's end)
            ora         fresh
            bne         * + 5
            jmp         @wait
@again:
            jmp         @key
@note:
            cmp         #E_INTR
            bne         @end
            lda         noted                               ; (Another note than Ctrl-C's: go on)
            bne         * + 5
            jmp         @wait
            jmp         @key
@end:
            jmp         quit

; The next key that's been typed, if there is one: key.  OUT: READ_NOW's
key_now:
            lda         pend_n                              ; (What came after an Esc that wasn't a mouse's report)
            beq         :+
            dec         pend_n
            lda         pend
            sta         key
            lda         pend + 1
            sta         pend
            lda         #1
            clc
            rts
:
            LDR         r0, key
            LDR         r1, 1
            lda         kfd
            jmp         READ_NOW

; The window's size, and whose it is
consctl:                                                    ; abuf, what consctl says
            stz         abuf
            LDR         r0, s_consctl
            lda         #O_READ
            jsr         OPEN
            bcs         @none
            pha
            LDR         r0, abuf
            LDR         r1, 255
            pla
            pha
            jsr         READ
            bcc         :+
            lda         #0
:
            tax
            stz         abuf,x
            pla
            jsr         CLOSE
@none:
            rts
sized:
            jsr         measure
            jsr         vera_sized
            sec
            lda         lines
            sbc         #2
            sta         height
            lda         #1
            sta         fresh
            jsr         forget
            lda         #EV_RESIZE
            jsr         wants_hi
            bcs         :+
            inc         pe_resize
:
            LDR         r0, s_clear
            jmp         tl_puts
; cols, lines, vera (and win, its number)
measure:
            lda         #80
            sta         cols
            lda         #24
            sta         lines
            stz         vera
            jsr         consctl
            ldx         #0
@line:
            lda         abuf,x                              ; "size C R", "terminal screen"
            beq         @end
            cmp         #'s'
            bne         :+
            lda         abuf + 4,x
            cmp         #' '
            bne         @skip
            inx
            inx
            inx
            inx
            inx
            jsr         @number
            sta         cols
            inx
            jsr         @number
            sta         lines
            bra         @skip
:
            cmp         #'w'                                ; "window N"
            bne         @terminal
            ldy         #0
:
            lda         abuf + 7,x
            cmp         #LF
            beq         :+
            sta         win,y
            inx
            iny
            cpy         #3
            bcc         :-
:
            lda         #0
            sta         win,y
            bra         @skip
@terminal:
            cmp         #'t'
            bne         @skip
            lda         abuf + 10,x
            cmp         #'c'                                ; (terminal sCreen)
            bne         @skip
            inc         vera
@skip:
            lda         abuf,x
            beq         @end
            inx
            cmp         #LF
            bne         @skip
            bra         @line
@end:
            lda         lines
            cmp         #LINES_MAX + 1
            bcc         :+
            lda         #LINES_MAX
            sta         lines
:
            cmp         #4                                  ; (At least a row)
            bcs         :+
            lda         #4
            sta         lines
:
            lda         cols
            cmp         #10
            bcs         :+
            lda         #10
            sta         cols
:
            rts
@number:
            stz         t0
:
            lda         abuf,x
            sec
            sbc         #'0'
            cmp         #10
            bcs         :+
            pha
            lda         t0
            asl
            asl
            adc         t0
            asl
            sta         t0
            pla
            adc         t0
            sta         t0
            inx
            bra         :-
:
            lda         t0
            rts

; The page laid out, if its rows aren't known
ready:
            lda         fresh
            cmp         #2
            bcc         :+
            jmp         relay
:
            rts
; A key done
on_key:
            lda         key
            cmp         #LF
            bne         :+
            lda         #CR
            sta         key
:
            cmp         #KEY_RESIZE
            bne         :+
            jmp         sized
:
            jsr         mouse_key
            bcc         :+
            rts
:
            jsr         blink_show
            jsr         hk_key                              ; (Its reader's code first)
            bcc         :+
            rts
:
            stz         said_n
            lda         key                                 ; (s: a copy of what's just been said not to be shown)
            cmp         #'s'
            beq         :+
            stz         offer
:
            lda         asking
            beq         :+
            jmp         key_ask
:
            lda         editing
            beq         :+
            jmp         key_edit
:
            ldx         #0
@find:
            lda         keys,x
            beq         @other
            cmp         key
            beq         @do
            inx
            inx
            inx
            bra         @find
@do:
            lda         have                                ; (Only q g ? and ^L without a page)
            bne         :+
            cpx         #KEYS_ANY
            bcc         :+
            rts
:
            lda         keys + 1,x
            pha
            lda         keys + 2,x
            pha
            jsr         ready
            ply
            sty         p + 1
            ply
            sty         p
            jmp         (p)
@other:
            lda         have
            beq         :+
            lda         key
            cmp         #'0'
            bcc         :+
            cmp         #'9' + 1
            bcs         :+
            lda         #'#'
            jsr         ask_for
            jmp         key_ask
:
            lda         #EV_KEYS                            ; One it has no use for: the page's code's
            jsr         wants_hi
            bcs         :+
            ldx         #<s_key
            ldy         #>s_key
            jsr         qbegin
            lda         key
            jsr         qnum
            jmp         qend
:
            rts

keys:
            .byte       'q'
            .addr       k_quit
            .byte       'g'
            .addr       k_go
            .byte       '?'
            .addr       k_help
            .byte       'L' - $40
            .addr       k_redraw
KEYS_ANY    = * - keys
            .byte       KEY_DOWN
            .addr       k_down
            .byte       KEY_UP
            .addr       k_up
            .byte       KEY_PGDN
            .addr       k_pgdn
            .byte       ' '
            .addr       k_pgdn
            .byte       KEY_PGUP
            .addr       k_pgup
            .byte       KEY_HOME
            .addr       k_home
            .byte       KEY_END
            .addr       k_end
            .byte       TAB
            .addr       choose_next
            .byte       KEY_RIGHT
            .addr       choose_next
            .byte       KEY_LEFT
            .addr       choose_last
            .byte       CR
            .addr       act
            .byte       '/'
            .addr       k_find
            .byte       'b'
            .addr       back
            .byte       'u'
            .addr       k_files
            .byte       's'
            .addr       k_keep
            .byte       'r'
            .addr       again
            .byte       'n'
            .addr       k_numbers
            .byte       't'
            .addr       show_source
            .byte       'l'
            .addr       looks
            .byte       'm'                                 ; (surf's)
            .addr       mode_key
            .byte       0
k_quit:
            stz         going
            rts
k_go:
            lda         #'g'
            bra         ask_for
k_find:
            lda         #'/'
ask_for:
            sta         asking
            stz         ask
            stz         ask_n
            rts
k_help:
            LDR         s, s_help
            jsr         set_raw
            jmp         visit_raw
k_redraw:
            jsr         pics_again
            jsr         glyphs_out
            jsr         forget
            LDR         r0, s_clear
            jmp         tl_puts
k_numbers:
            lda         numbers
            eor         #1
            sta         numbers
            lda         #2
            sta         fresh
            rts
k_down:
            lda         #1
            bra         down
k_pgdn:
            lda         height
            dec
            bne         down
            inc
down:
            clc
            adc         top
            sta         top
            bcc         :+
            inc         top + 1
:
            jmp         clamp
k_up:
            lda         #1
            bra         up
k_pgup:
            lda         height
            dec
            bne         up
            inc
up:
            sta         t0
            sec
            lda         top
            sbc         t0
            sta         top
            bcs         @rts
            lda         top + 1
            beq         k_home
            dec         top + 1
@rts:
            rts
k_home:
            stz         top
            stz         top + 1
            rts
k_end:
            MOVR        top, IDML_ROWS
            jmp         clamp

; Can the key be put in a text?  C = 0: yes.  (Latin-1 past ASCII comes as UTF-8: not yet)
is_letter:
            lda         key
            cmp         #' '
            bcc         @no
            cmp         #127
            rts
@no:
            sec
            rts
is_rub:
            lda         key
            cmp         #8
            beq         :+
            cmp         #127
            beq         :+
            cmp         #KEY_DEL
:
            rts

; ---- A copy of a file kept (files.inc has the rest): keep_s in keep_f

; keep_f's there already: written over, if the key's a y
keep_over:
            stz         asking
            lda         key
            jsr         lower
            cmp         #'y'
            bne         keep_no
            jsr         keep_from                           ; (But not over itself: it'd be empty before it's read)
            bcs         keep_no
            jsr         @file
            bcs         keep_copy
            ldx         #SR_SIZE - 1
:
            lda         statbuf,x
            sta         abuf,x
            dex
            bpl         :-
            LDR         r0, keep_f
            jsr         @file
            bcs         keep_copy
            ldx         #SR_INST - SR_QPATH
:
            lda         statbuf + SR_QPATH,x
            cmp         abuf + SR_QPATH,x
            bne         keep_copy
            dex
            bpl         :-
            lda         #E_EXIST
            jmp         keep_why
@file:
            LDR         r1, statbuf
            jmp         STAT
; Where keep_s is: hpath, and r0.  C = 1: said
keep_from:
            COPYS       new, keep_s
            jsr         find_at
            jsr         to_path
            LDR         r0, hpath
            rts
keep_copy:
            jsr         keep_from
            bcc         :+
keep_no:
            rts
:
            jsr         say_fetching
            LDR         r0, hpath
            LDR         r1, statbuf
            jsr         STAT
            bcs         @why
            lda         #E_ISDIR
            ldx         statbuf + SR_QTYPE
            bmi         @why
            LDR         r0, hpath
            lda         #O_READ
            jsr         OPEN
            bcs         @why
            sta         nfd
            LDR         r0, keep_f
            lda         #O_WRITE | O_TRUNC
            jsr         OPEN
            bcc         @open
            cmp         #E_NOENT
            bne         @none
            LDR         r0, keep_f
            lda         #O_WRITE
            ldx         #0
            jsr         CREATE
            bcc         @open
@none:
            pha
            lda         nfd
            jsr         CLOSE
            pla
            jmp         keep_why
@why:
            cmp         #E_INTR
            beq         @stop
            jmp         say_why
@stop:
            jsr         unnote
            LDR         r0, s_stopped
            jmp         say
@open:
            sta         sfd
            stz         ob_bad
            stz         keep_n
            stz         keep_n + 1
            stz         keep_n + 2
            stz         keep_n + 3
@more:
            LDR         r0, ob
            LDR         r1, 256
            lda         nfd
            jsr         READ
            bcs         @cut
            sta         ob_n
            stx         t1
            ora         t1
            beq         @end
            clc
            lda         keep_n
            adc         ob_n
            sta         keep_n
            lda         keep_n + 1
            adc         t1
            sta         keep_n + 1
            bcc         :+
            inc         keep_n + 2
            bne         :+
            inc         keep_n + 3
:
            lda         ob_n
            ldx         t1
            jsr         owrite
            lda         ob_bad
            bne         @full
            lda         noted
            beq         @more
            lda         #E_INTR
@cut:                                                       ; (What there is of it goes)
            jsr         @drop
            jmp         @why
@full:
            jsr         @drop
            cmp         #E_INTR
            bne         :+
            jmp         @stop
:
            jmp         keep_why
@drop:
            pha
            jsr         @close
            LDR         r0, keep_f
            jsr         REMOVE
            pla
            rts
@close:
            lda         nfd
            jsr         CLOSE
            lda         sfd
            jmp         CLOSE
@end:
            jsr         @close
            bcs         :+
            jmp         kept_it
:
            jmp         keep_why

; Typing in the last line
key_ask:
            lda         asking
            cmp         #'y'
            bne         :+
            jmp         keep_over
:
            jsr         is_rub
            beq         @rub
            jsr         is_letter
            bcc         @letter
            cmp         #ESC
            beq         @stop
            cmp         #CR
            beq         @done
            rts
@rub:
            ldx         ask_n
            beq         @stop
            dex
            bra         @cut
@letter:
            ldx         ask_n
            cpx         #SURF_MAX
            bcs         @rts
            sta         ask,x
            inx
@cut:
            stz         ask,x
            stx         ask_n
@rts:
            rts
@stop:
            stz         asking
            rts
@done:
            jsr         ready
            lda         asking
            stz         asking
            cmp         #'g'
            bne         :+
            LDR         s, ask
            jsr         set_raw
            lda         raw_n
            beq         @rts
            jmp         visit_raw
:
            cmp         #'s'
            bne         :+
            jmp         keep_to
:
            cmp         #'/'
            beq         :+
            LDR         s, ask
            jmp         numbered
:
            lda         ask                                 ; (Nothing: the same again)
            beq         :++
            ldx         #$FF
:
            inx
            lda         ask,x
            jsr         lower
            sta         find,x
            cmp         #0
            bne         :-
            stx         find_n
            stz         found
:
            jmp         look_for

; "N": the Nth thing chosen and acted on; "N text": the text put in it.  At s
numbered:
            stz         n
            ldy         #0
@digit:
            lda         (s),y
            sec
            sbc         #'0'
            cmp         #10
            bcs         @end
            sta         t0
            lda         n
            cmp         #26
            bcc         * + 5
            jmp         @none
            asl
            asl
            adc         n
            asl
            adc         t0
            bcs         @none
            sta         n
            iny
            bra         @digit
@end:
            lda         (s),y
            beq         :+
            cmp         #' '
            bne         @none
:
            phy
            lda         n
            beq         @pop
            tax
            lda         s                                   ; (pick tells the page's code of it, by way of s)
            pha
            lda         s + 1
            pha
            txa
            jsr         pick
            pla
            sta         s + 1
            pla
            sta         s
            ply
            bcs         @none
:
            lda         (s),y
            beq         @act
            iny
            cmp         #' '
            beq         :-
            dey
            tya                                             ; A text for it
            clc
            adc         s
            sta         s
            bcc         :+
            inc         s + 1
:
            lda         rec
            ldx         rec + 1
            ldy         #IR_KIND
            jsr         rec_at
            cmp         #IK_TEXT
            bne         @act
            LDR         q, vbuf
            ldx         #VAL_MAX
            jsr         latin
            lda         rec
            ldx         rec + 1
            jsr         val_set
            MOVR        ed_rec, rec
            inc         pe_edit
            jmp         tell_change
@act:
            jmp         act
@pop:
            ply
@none:
            ldy         #$FF                                ; (Its first word)
:
            iny
            lda         (s),y
            beq         :+
            cmp         #' '
            bne         :-
            lda         #0
            sta         (s),y
:
            jsr         say_new
            LDR         r0, s_theres
            jsr         say_add
            MOVR        r0, s
            jsr         say_add
            LDR         r0, s_onpage
            jsr         say_add
            jmp         say_end

; Typing in an input
key_edit:
            lda         ed_rec
            ldx         ed_rec + 1
            jsr         val_get
            ldx         #0
:
            lda         vbuf,x
            beq         :+
            inx
            bra         :-
:
            jsr         is_rub
            beq         @rub
            jsr         is_letter
            bcc         @letter
            cmp         #ESC
            beq         @undo
            cmp         #CR
            beq         @done
            cmp         #TAB
            beq         @next
            rts
@letter:
            cpx         #VAL_MAX
            bcs         @rts
            sta         vbuf,x
            inx
            stz         vbuf,x
            bra         @set
@rub:
            cpx         #0
            beq         @rts
            stz         vbuf - 1,x
@set:
            inc         pe_edit
            lda         ed_rec
            ldx         ed_rec + 1
            jmp         val_set
@undo:
            stz         editing
            lda         ed_its
            bne         :+
            COPYS       vbuf, ed_old
            bra         @set
:
            inc         pe_edit
            jmp         ed_drop
@next:
            jsr         edit_over
            jmp         choose_next
@done:
            jsr         edit_over
            jmp         send_if_last
@rts:
            rts
; It's done with (if it's another than it was, its :change)
edit_over:
            stz         editing
            ldx         #$FF
:
            inx
            lda         vbuf,x
            cmp         ed_old,x
            bne         :+
            cmp         #0
            bne         :-
            lda         ed_its
            bne         ed_drop
            rts
:
            MOVR        rec, ed_rec
            jmp         tell_change
; As the document says it is again
ed_drop:
            lda         ed_rec
            ldx         ed_rec + 1
            jmp         val_drop

; ---- As a program of lines (textsurf - [file]), its answers plain text:
;   N              link N followed, button N pressed, or box N ticked
;   N text         text put in input N
;   b  r  g SURF   back, the page again, another page
;   u              the files of the folder it's in, or of the one above
;   s FILE         a copy kept: of what couldn't be shown, just now, or of the page.  s N FILE, of link N
;   t  l           the page as it was sent; its looks off, or on
;   q              the end
by_lines:
            lda         #1
            sta         script
            sta         numbers
            lda         #76
            sta         cols
            lda         #255
            sta         height
            jsr         tl_next
            stz         r0
            stz         r0 + 1
            lda         (tl_arg)
            beq         :+
            MOVR        r0, tl_arg
:
            MOVR        tl_iname, r0
            jsr         tl_inopen
            bcc         :+
            pha
            MOVR        r0, tl_arg
            pla
            jsr         tl_err
            jmp         tl_end
:
            lda         #HK_START
            ldx         #<s_hstart
            ldy         #>s_hstart
            jsr         hk_plain
            bcs         :+
            lda         raw_n
            beq         :+
            jsr         visit_raw
:
            jsr         code_settle
            jsr         show
@line:
            jsr         tl_flush
            lda         noted
            bne         @quit
            lda         going
            beq         @quit
            ldx         #0
@char:
            jsr         tl_getc
            bcs         @eof
            cmp         #CR
            beq         @char
            cmp         #LF
            beq         @have
            cpx         #250
            bcs         @char
            sta         raw,x
            inx
            bra         @char
@quit:
            jmp         quit
@eof:
            cpx         #0
            beq         @quit
@have:
            stz         raw,x
            LDR         r0, s_prompt
            jsr         tl_puts
            LDR         r0, raw
            jsr         tl_puts
            jsr         tl_nl
            LDR         s, raw
            jsr         set_raw
            jsr         command
            jsr         code_settle
            jsr         show
            bra         @line
command:
            lda         raw
            bne         * + 3
            rts
            cmp         #'s'
            beq         :+
            stz         offer
:
            cmp         #'0'
            bcc         @letter
            cmp         #'9' + 1
            bcs         @letter
            lda         have
            beq         @usage
            LDR         p, raw                              ; (cbuf: raw's used for a link's)
            LDR         q, cbuf2
            jsr         copy
            LDR         s, cbuf2
            jmp         numbered
@letter:
            cmp         #'g'
            bne         :+
            jsr         @rest
            bcs         @usage
            jmp         visit_raw
:
            cmp         #'s'
            bne         :+
            lda         have
            beq         @usage
            jsr         @rest
            bcs         @usage
            jmp         keep_line
:
            ldx         raw + 1                             ; (The others are alone)
            bne         @usage
            cmp         #'q'
            bne         :+
            stz         going
@rts:
            rts
:
            ldx         have
            beq         @usage
            cmp         #'b'
            bne         :+
            jmp         back
:
            cmp         #'u'
            bne         :+
            jmp         k_files
:
            cmp         #'r'
            bne         :+
            jmp         again
:
            cmp         #'t'
            bne         :+
            jmp         show_source
:
            cmp         #'l'
            bne         @usage
            jmp         looks
@usage:
            LDR         r0, s_usage
            jmp         tl_puts
@rest:                                                      ; What's after the letter and a space, as raw.  C = 1: nothing
            lda         raw + 1
            cmp         #' '
            sec
            bne         :+
            LDR         s, raw + 1
            jsr         set_raw
            lda         #0
            cmp         raw_n
:
            rts
; The page, if it isn't as it was last
show:
            lda         have
            beq         @rts
            lda         changed
            bne         :+
@rts:
            rts
:
            stz         changed
            jsr         relay
            jsr         tl_nl
            LDR         r0, cur
            jsr         tl_puts
            lda         nhist
            beq         :+
            LDR         r0, s_bback
            jsr         tl_puts
:
            jsr         tl_nl
            jsr         tl_nl
            stz         row
            stz         row + 1
@row:
            lda         row
            cmp         IDML_ROWS
            bne         :+
            lda         row + 1
            cmp         IDML_ROWS + 1
            bne         :+
            jmp         tl_nl
:
            jsr         row_text
            ldx         #0
:
            cpx         rt_n
            beq         :+
            lda         rt,x
            jsr         putc_latin
            inx
            bra         :-
:
            jsr         tl_nl
            lda         noted
            bne         @rts
            inc         row
            bne         @row
            inc         row + 1
            bra         @row

.bss
ch_was:     .res        2
cbuf2:      .res        256
key_c:      .res        1
at_hidden:  .res        1
at_own:     .res        1                                   ; AT_BLINK, AT_STRIKE and AT_UNDER, those that letters of the font's own have

.data
s_temp:     .byte       "/ram/textsurf."
s_temp_pid: .byte       "a"
s_temp_i:   .byte       "0", 0
s_grid:     .byte       "grid!", 0
s_file:     .byte       "file!", 0
s_slgrid:   .byte       "/grid/"
s_index:    .byte       "index.idml", 0
s_looks:    .byte       "/sram/grid/looks.idml", 0
s_consctl:  .byte       "/dev/consctl", 0
s_cons:     .byte       "/dev/cons", 0
s_rawon:    .byte       "rawon"
types:      .byte       "idml", 0
            .byte       "bmx", 0
            .byte       "txt", 0, "md", 0, "dl", 0, "hy", 0, "hl", 0, "fs", 0, "bas", 0, "s", 0, "c", 0, "h", 0, "js", 0, 0

s_value:    .byte       "value", 0
s_surf:     .byte       "surf", 0
s_action:   .byte       "action", 0
s_method:   .byte       "method", 0
s_submit:   .byte       "submit", 0
s_type:     .byte       "type", 0
s_button:   .byte       "button", 0
s_check:    .byte       "check", 0
s_id:       .byte       "id", 0
s_name:     .byte       "name", 0
s_nil:      .byte       "NIL", 0
s_on:       .byte       "on", 0
s_ink:      .byte       "ink"
s_hash:     .byte       "(hash", 0
s_pair:     .byte       " {:", 0
s_true:     .byte       "T}", 0

s_pre:      .byte       "~pre{", 0

s_colon:    .byte       ": ", 0
s_bad:      .byte       "it isn't a SURF: grid!host/path", 0
s_long:     .byte       "it's too long", 0
s_toolong:  .byte       "too long for the Hydra, whose files' names have 127 characters at most", 0
s_refused:  .byte       "a page of the grid's can't have the Hydra's own files", 0
s_cant:     .byte       ": it isn't a text, and can't be shown", 0
s_stopped:  .byte       "Stopped", 0
s_first:    .byte       "This is the first page", 0
s_answer:   .byte       "This is a form's answer: b, and send it again", 0
s_looksoff: .byte       "The page's looks are off", 0
s_lookson:  .byte       "The page's looks are on", 0
s_badlooks: .byte       "/sram/grid/looks.idml isn't IDML", 0
s_toomany:  .byte       "No more inputs can be typed in", 0
s_nottyped: .byte       "It's too long to be typed in here (124 characters at most)", 0
s_noform:   .byte       "It isn't in a form", 0
s_nomethod: .byte       "A form's method can only be submit", 0
s_ordinary: .byte       ": an ordinary file can't answer a form", 0
s_notfound: .byte       "Not found: ", 0
s_theres:   .byte       "There's no ", 0
s_onpage:   .byte       " on the page", 0
s_fetching: .byte       "Fetching ...  Ctrl-C: stop", 0
s_thegrid:  .byte       "The grid", 0
s_dec:      .byte       ESC, "(0", 0
s_ascii:    .byte       ESC, "(B", 0
s_edhint:   .byte       "Enter: done  Tab: the next  Esc: as it was", 0
s_asks:     .byte       "Go to: ", 0
s_find:     .byte       "Find: ", 0
s_number:   .byte       "Number: ", 0
s_keep:     .byte       "Keep as: ", 0
s_over:     .byte       "There's one already.  Write over it?  y: yes ", 0
s_prompt:   .byte       LF, "> ", 0
s_bback:    .byte       "  (b: back)", 0
s_usage:    .byte       "? N: follow, press or tick; N text: put it in; b back, u up, r again, g SURF, s [N] FILE: keep a copy, t text, l looks, q quit", LF, 0
s_two:      .byte       "  ", 0

s_csi:      .byte       ESC, "[", 0
s_col1:     .byte       ";1H", 0
s_sgr:      .byte       ESC, "[0", 0
s_plain:    .byte       ESC, "[0m", 0
s_eol:      .byte       ESC, "[K", 0
s_hide:     .byte       ESC, "[?25l", 0
s_show:     .byte       "H", ESC, "[?25h", 0
s_clear:    .byte       ESC, "[0m", ESC, "[2J", 0
s_leave:    .byte       ESC, "[0m", ESC, "[2J", ESC, "[H", ESC, "[?25h", 0
s_bar:      .byte       ESC, "[0;7m", 0
s_bold:     .byte       ESC, "[0;1m", 0
s_quiet:    .byte       ESC, "[0;90m", 0
sgr_bits:   .byte       AT_BOLD, AT_DIM, AT_UNDER, AT_BLINK, AT_REV, AT_STRIKE, 0
sgr_codes:  .byte       "124579"
esc_of:     .byte       0, 7, 8, TAB, LF, 11, 12, CR, ESC
ESCAPED     = * - esc_of
esc_as:     .byte       "0abtnvfre"

tl_flagset: .byte       0
; What the two say differently: textsurf's here, in RAM, and surf's written over it as it starts (main), of the same lengths
tl_name:    .byte       "textsurf", 0
tl_usage:   .byte       "textsurf [SURF] [- [file]]", 0
s_help:     .byte       "file!/rom/lib/textsurf/help.idml", 0
s_hint:     .byte       "Tab: choose  Enter: act  "
DRAWN_SIZE  = * - tl_name
            .byte       "g: go to  b: back  u: up  ?: keys  q: quit", 0
.rodata
drawn_as:   .byte       "surf", 0, "    "
            .byte       "surf [SURF]", 0, "               "
            .byte       "file!/rom/lib/surf/help.idml", 0, "    "
            .byte       "Click, or Tab and Enter  "
.assert     * - drawn_as = DRAWN_SIZE .and DRAWN_SIZE <= 128, error, "drawn_as isn't as tl_name to s_hint"

.include "far.inc"
.include "code.inc"
TL_SMALL    = 1                                             ; (No room for tl_wrall)
.include "toollib.s"
.include "idmllib.s"
