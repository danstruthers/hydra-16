; ****************************************************************************
; clear [-x] - the terminal cleared, as Unix's clear does: the cursor at the top left (CSI H), the screen erased
; (CSI 2J), and the scrollback emptied (CSI 3J: a window's scrollback and history, in the console; a terminal's that
; knows it, as xterm does).  -x: the scrollback kept.  An argument, or a flag but -x: the usage said, and
; clear ends ("usage").  The Vera X's bitmap isn't the terminal's: echo clear >/dev/vid/draw clears that.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"

            HYX2_PROGRAM "clear", main

ESC             = $1B

.code
main:
            jsr         tl_start
            lda         (tl_arg)                            ; (No arguments)
            beq         :+
            jmp         tl_badusage
:
            LDR         r0, s_clear
            jsr         tl_puts
            lda         tl_flags                            ; The scrollback too, unless -x
            bne         :+
            LDR         r0, s_back
            jsr         tl_puts
:
            jmp         tl_end

.rodata
s_clear:    .byte       ESC, "[H", ESC, "[2J", 0
s_back:     .byte       ESC, "[3J", 0
tl_name:    .byte       "clear", 0
tl_flagset: .byte       "x", 0
tl_usage:   .byte       "clear [-x]", 0

.include "toollib.s"
