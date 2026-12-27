; ****************************************************************************
; cat [file ...] - each file, a byte after another (none: what's typed, to Ctrl-D).  A program on tinyos's ROM disk,
; on the tools' library (toollib: base/sdk/asm).

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"

            HYX2_PROGRAM "cat", main

.code
main:
            jsr         tl_start                            ; Its arguments
            LDR         tl_ivec, copy
            jsr         tl_eachin                           ; Each file opened, and copy called
            jmp         tl_end

copy:
            jsr         tl_getc
            bcs         :+                                  ; (Its end)
            jsr         tl_putc
            bra         copy
:
            rts

.rodata
tl_name:    .byte       "cat", 0
tl_flagset: .byte       0
tl_usage:   .byte       "cat [file ...]", 0

.include "toollib.s"
