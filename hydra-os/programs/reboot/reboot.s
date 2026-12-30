; ****************************************************************************
; reboot - the system started again (REBOOT), as the reset button does.  Every task ends where it is: what a program
; hasn't written to its file is lost, and /ram and /sram start empty.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"

            HYX2_PROGRAM "reboot", main

.code
main:
            jsr         tl_start
            lda         (tl_arg)                            ; (No names)
            beq         :+
            jmp         tl_badusage
:
            LDR         r0, s_going                         ; Said, then the restart
            jsr         PUTS
            lda         #20                                 ; (A moment for the console to send it)
            ldx         #0
            jsr         SLEEP
            lda         #0
            jmp         REBOOT

.rodata
s_going:    .byte       "reboot: the system starts again", $0A, 0
tl_name:    .byte       "reboot", 0
tl_flagset: .byte       0
tl_usage:   .byte       "reboot", 0

.include "toollib.s"
