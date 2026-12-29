; ****************************************************************************
; t_argf - a program whose own data leaves 2K of its RAM: t_args's, for a long argument list there's no room for.  It
; never starts.

.include "hydra.inc"
.include "hyx2.inc"

            HYX2_PROGRAM "t_argf", main

.bss
            .res        $7400

.code
main:
            lda         #1
            rts
