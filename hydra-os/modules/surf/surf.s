; ****************************************************************************
; surf - the grid's browser drawn on the Vera X, with a mouse (docs/design/plans/GRID.md, step 7).  Its sources are textsurf's, in
; hydra-os/lib/surfer (surfer.inc says what it is), and vera.inc, its own part.  A module of two banks of the paged ROM, as textsurf is.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"
.include "idmllib.inc"

.define     SURF_NAME   "surf"
.define     DRAWN       1

            HYX2_PROGRAM SURF_NAME, main, 2

.include "../../lib/surfer/surfer.inc"                          ; (Its .segment "CODE2" is code.inc's)
