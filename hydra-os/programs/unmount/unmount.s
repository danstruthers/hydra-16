; ****************************************************************************
; unmount [new] old - what was bound or mounted at old taken away (UNMOUNT): all of it, or new alone; in the namespace of
; the task it runs in: a shell's, run by one (../../lib/nsctl.s).

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"

            HYX2_PROGRAM "unmount", main

.code
main:
            MOVR        nc_arg, r0
            jsr         nc_next                             ; old, if it's alone
            sta         r1
            stx         r1 + 1
            stz         r0
            stz         r0 + 1
            jsr         nc_more
            beq         :+
            MOVR        r0, r1                              ; new, old
            MOVR        r1, nc_arg
:
            jsr         UNMOUNT
            jmp         nc_end

.rodata
nc_name:    .byte       "unmount", 0
nc_usage:   .byte       "usage: unmount [new] old", LF, 0

.include "nsctl.s"
