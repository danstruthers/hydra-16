; ****************************************************************************
; start driver [argument ...] - a driver of the paged ROM started, in a task of its own (DRIVER_START), with the
; arguments; start ends once it has started, its devices there.  What can't be started is said ("start: vid: no such
; device": the error the driver's init gave), and start ends with 1: if(start vid) ... in rc.  A program isn't a
; driver.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"

            HYX2_PROGRAM "start", main

.zeropage
name:       .res        2

.code
main:
            jsr         tl_start
            lda         (tl_arg)
            bne         :+
            jmp         tl_badusage

:
            MOVR        name, tl_arg
            jsr         tl_next                             ; (The rest of the list, the driver's)
            MOVR        r0, name
            MOVR        r1, tl_arg
            jsr         DRIVER_START
            bcc         @end
            pha
            MOVR        r0, name
            pla
            cmp         #E_NOEXEC                           ; (Its text, "not a program", is a program's)
            beq         @prog
            jsr         tl_err
@end:
            jmp         tl_end

@prog:
            jsr         tl_prefix
            LDR         r0, s_notdrv
            jsr         tl_puts2
            lda         #1
            sta         tl_code
            bra         @end

.rodata
s_notdrv:   .byte       ": not a driver", LF, 0
tl_name:    .byte       "start", 0
tl_flagset: .byte       0
tl_usage:   .byte       "start driver [argument ...]", 0

.include "toollib.s"
