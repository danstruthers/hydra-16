; idmllib.inc - the IDML libraries' entries, constants and call macros, for programs in assembly.  Made by tools/apigen.js from spec/: don't edit
; A call (spec/idml.def): XCALL, r15 the entry (its address here), r14 its library's bank (MODINFO finds it, by the
; names "idml" and "layout").  IDMLCALL IDML_READ (an entry of the idml library's) and LAYOUTCALL LAYOUT_DO (the
; layout library's) make one, .A, .X and .Y the entry's, r14 from a byte of the program's, idml_mod or
; layout_mod, which idmllib.s's idml_open sets.

.macro IDMLCALL    entry
            pha
            lda         #<(entry)
            sta         r15
            lda         #>(entry)
            sta         r15 + 1
            lda         idml_mod
            sta         r14
            pla
            jsr         XCALL
.endmacro

.macro LAYOUTCALL  entry
            pha
            lda         #<(entry)
            sta         r15
            lda         #>(entry)
            sta         r15 + 1
            lda         layout_mod
            sta         r14
            pla
            jsr         XCALL
.endmacro

; ---- idml: IDML: a document read, and its looks
IDML_INIT       = $A030       ; -
IDML_FREE       = $A033       ; -
IDML_READ       = $A036       ; .A = an fd, at the document's start
                              ; -> C = 0; or C = 1 and .A the error: E_INVAL, the document's wrong, and r0 = what's wrong ("line 2: ~p{ isn't closed"); or a call's (E_NOMEM: no RAM bank)
IDML_LOOKS_NEW  = $A039       ; -
                              ; -> C = 0; or C = 1, .A = E_NOMEM
IDML_LOOKS_ADD  = $A03C       ; -
IDML_LOOKS_WANTED = $A03F       ; .A = n, from 0
                              ; -> C = 0: r0 = the SURF of the document's nth ~looks, .A its length; C = 1: there are no more
IDML_FIND       = $A042       ; r0 = an id (zero-terminated)
                              ; -> C = 0: .A = SV_INPUT, SV_FORM or SV_OTHER, and the element is the record 0 (ATTR's); C = 1: the document has none, and SAVE changes nothing
IDML_CODE       = $A045       ; .A = n, from 0
                              ; -> C = 0: the document's nth ~code in a ~metadata is the element FIND would leave; C = 1: there are no more
IDML_SAVE       = $A048       ; .A = an fd open for writing; .X = SV_CONTENT, SV_ATTR, SV_LIST or SV_TEXT SV_CONTENT: .Y = an fd, whose IDML from there on is to be the content of FIND's element SV_ATTR: r0 = an attribute's name, r1 = its value (both zero-terminated, UTF-8), or 0: it's taken away
                              ; -> C = 0; or C = 1 and .A an error, a file's

; ---- layout: IDML: a document laid out in rows, and what's in them
LAYOUT_NEW      = $A030       ; -
LAYOUT_DO       = $A033       ; IDML_WIDTH, IDML_NUMBERS, IDML_PLAIN, IDML_CHOSEN, IDML_VISITED, IDML_ROOM
                              ; -> C = 0: IDML_ROWS, IDML_SHORT, IDML_SEEN; or C = 1, .A = E_NOMEM
LAYOUT_ROW      = $A036       ; .A/.X = a row, from 0
                              ; -> C = 0: its first run: IDML_X, IDML_LEN, IDML_STYLE, IDML_ACT, IDML_ID, its text at r0 in the RAM bank .A; C = 1: it has none
LAYOUT_NEXT     = $A039       ; -
                              ; -> as ROW's: the row's next run
LAYOUT_ID       = $A03C       ; r0 = an id (zero-terminated)
                              ; -> C = 0: .A/.X = its record; C = 1: the document as it's laid out has none
LAYOUT_ACT      = $A03F       ; .A/.X = n, from 1
                              ; -> C = 0: .A/.X = the record of the nth thing that can be acted on; C = 1: there are fewer
LAYOUT_ATTR     = $A042       ; .A/.X = a record; r0 = an attribute's name (zero-terminated, in small letters)
                              ; -> C = 0: r0 = its value (zero-terminated), .A its length; C = 1: the element has none
LAYOUT_STYLE    = $A045       ; .A = a style (IDML_STYLE)
                              ; -> r0 = its attributes (bit 0 bold, then dim, italic, underline, blink, reverse, hidden, strike), and in its high byte an edge's 1 (a line), 2 (a double one) or 3 (a bar), else 0; r1 = its ink, r2 = its paper: colours (COLOUR's)
LAYOUT_COLOUR   = $A048       ; .A/.X = a colour (STYLE's)
                              ; -> .A = LC_NONE, LC_NUMBER or LC_RGB, and IDML_RGB
LAYOUT_NEAR     = $A04B       ; .A = COLOUR's answer, and IDML_RGB as it left it; .X = 16, or 0 (256): the colours the terminal has
                              ; -> C = 0: .A = the terminal's nearest; C = 1: LC_NONE
LAYOUT_TITLE    = $A04E       ; -
                              ; -> C = 0: r0 = the document's title (zero-terminated), .A its length; C = 1: it has none
LAYOUT_FORM     = $A051       ; .A/.X = the record of what can be acted on; .X = 0: FIND's element, which is a ~form, is the one
                              ; -> C = 0: it's in a form; C = 1: it isn't
LAYOUT_FIELD    = $A054       ; -
                              ; -> C = 0: .A/.X = the record of FORM's next ~input, or 0 if it has none (ATTR of 0 gives its attributes); C = 1: no more
LAYOUT_MORE     = $A057       ; -
                              ; -> C = 0: r0 = the next of the value ATTR gave the start of (zero-terminated), .A its length; C = 1: there's no more

; ---- constants
IDML_RAM        = $6E00       ; The libraries' state: the caller's RAM they have, from here ...
IDML_RAM_END    = $7E00       ;   to here (not this)
IDML_WIDTH      = $6E00       ; DO's: how many columns (1-255) ...
IDML_NUMBERS    = $6E01       ;   <> 0: numbers after what can be acted on ...
IDML_PLAIN      = $6E02       ;   <> 0: no colours ...
IDML_CHOSEN     = $6E03       ;   the record of what's chosen, or 0 (NEW makes it 0) ...
IDML_VISITED    = $6E05       ;   a routine's address, or 0, and (+ 2) its paged ROM bank: has a link been followed? (DO's doc)
IDML_ROWS       = $6E08       ; DO's answer: the rows ...
IDML_SHORT      = $6E0A       ;   <> 0: something's left out, for want of room ...
IDML_SEEN       = $6E0B       ;   how many things can be acted on
IDML_IDS        = $6E0D       ; The RAM bank the records are in (0: none yet)
IDML_X          = $6E11       ; ROW's and NEXT's: a run's column ...
IDML_LEN        = $6E12       ;   its length ...
IDML_STYLE      = $6E13       ;   its style ...
IDML_ACT        = $6E14       ;   the record of what it acts on, or 0 ...
IDML_ID         = $6E16       ;   and of the innermost element with an id of its own that it's in, or 0
IDML_RGB        = $6E18       ; COLOUR's: red, green and blue, or a number
IDML_LOOKS      = $6E1B       ; The RAM bank the looks are in: a colour's name, at its address there, its length first
IDML_BANKS      = $6E1C       ; The RAM banks the document has ...
IDML_TEXTS      = $6E1D       ;   and its rows' text
IDML_VALUES     = $6E1E       ; A routine's address, or 0, and (+ 2) its paged ROM bank: what's in an input now (DO's doc)
IDML_PICTURES   = $6E21       ; A routine's address, or 0, and (+ 2) its paged ROM bank: is an ~img a picture? (DO's doc)
IDML_ROOM       = $6E24       ; DO's: <> 0: the room in a block that can be acted on, its edge and its paper, act too (DO's doc)
IR_KIND         = 2           ; A record's: what it is (IK_), in the last layout
IR_NUMBER       = 3           ;   its number among what can be acted on, from 1 (two bytes), or 0
IR_ROW          = 5           ;   its first row, $FFFF: it has none
IR_ANON         = 7           ;   <> 0: it has no id of its own
IR_PRESSED      = 15          ;   <> 0: it's pressed (the program's to set)
IK_PLACE        = 0           ; What a record is: only a place, for its id ...
IK_LINK         = 1           ;   a ~link ...
IK_TEXT         = 2           ;   an ~input: text ...
IK_CHECK        = 3           ;   a check ...
IK_BUTTON       = 4           ;   a button ...
IK_PRESS        = 5           ;   or something else that has an on-press ...
IK_PICTURE      = 6           ;   or an ~img, its content shown (IDML_PICTURES said so):
CO_DEFAULT      = $0100       ; A colour under this is the terminal's number (0-255); this is its own; $8000 on, a name's address
SV_CONTENT      = 0           ; SAVE's: the document as IDML, FIND's element with other content ...
SV_ATTR         = 1           ;   or with another attribute ...
SV_LIST         = 2           ;   the document as a list, for hylang's read ...
SV_TEXT         = 3           ;   or the text of FIND's element, or CODE's
SV_OTHER        = 0           ; FIND's: what the element is: none of these ...
SV_INPUT        = 1           ;   an ~input ...
SV_FORM         = 2           ;   a ~form
LC_NONE         = 0           ; COLOUR's kinds: the terminal's own (or it's no colour) ...
LC_NUMBER       = 1           ;   the terminal's number IDML_RGB ...
LC_RGB          = 2           ;   or red, green and blue
