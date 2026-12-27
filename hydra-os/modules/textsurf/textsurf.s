; ****************************************************************************
; textsurf - the grid's browser on a terminal (docs/design/plans/GRID.md, step 5).  Its sources, which surf's made of too, are in
; hydra-os/lib/surfer: surfer.inc says what it is.  A module of two banks of the paged ROM, where they run in place: they're too much for
; a RAM program ($0800-$6DFF) with room to grow.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"
.include "idmllib.inc"

.define     SURF_NAME   "textsurf"
.define     DRAWN       0

            HYX2_PROGRAM SURF_NAME, main, 2

.include "../../lib/surfer/surfer.inc"                          ; (Its .segment "CODE2" is code.inc's)
