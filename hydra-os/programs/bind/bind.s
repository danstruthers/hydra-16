; ****************************************************************************
; bind [-abc] new old - new, a file or a directory, at old too (BIND), in the namespace of the task it runs in: a
; shell's, run by one (../../lib/nsctl.s).  -a: after what's at old, a union; -b: before it; -c: files made there go to new.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"

            HYX2_PROGRAM "bind", main

.code
main:
            jsr         nc_flags
            jsr         nc_next                             ; new
            pha
            phx
            jsr         nc_next                             ; old
            sta         r1
            stx         r1 + 1
            pla
            sta         r0 + 1
            pla
            sta         r0
            lda         nc_fl
            jsr         BIND
            jmp         nc_end

.rodata
nc_name:    .byte       "bind", 0
nc_usage:   .byte       "usage: bind [-abc] new old", LF, 0

.include "nsctl.s"
