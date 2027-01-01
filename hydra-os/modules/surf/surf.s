; ****************************************************************************
; surf - the grid's browser drawn on the Vera X, with a mouse (docs/design/plans/GRID.md, step 7), and textsurf, the same on a
; terminal (step 5): one program for both, so that the paged ROM has it once.  Its sources are in hydra-os/lib/surfer
; (surfer.inc says what it is; vera.inc and pic.inc are surf's own).  A module of two banks of the paged ROM, where they run in
; place.  surf starts at main; textsurf, a module of its own name (modules/textsurf), at main_text, which this one's
; header has as its HX_SERVE (a program has no other use for it).

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"
.include "idmllib.inc"
.include "../../lib/surfer/top.inc"

            HYX2_HEADER "surf", HT_PROGRAM, 0, main, main_text, 0, 0, 0, 2
.assert     __RAM_LAST__ <= SURF_TOP, lderror, "surf's RAM goes past SURF_TOP (lib/surfer/top.inc): textsurf's header has that"

.include "../../lib/surfer/surfer.inc"                          ; (Its .segment "CODE2" is code.inc's)
