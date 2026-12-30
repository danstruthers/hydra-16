; ****************************************************************************
; mount [-abcz] '#x' old [spec] - device x's files at old (MOUNT), in the namespace of the task it runs in: a shell's,
; run by one (../../lib/nsctl.s).  spec: what the device takes there (a serial port's name, a folder).  -a, -b, -c: bind's.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"

            HYX2_PROGRAM "mount", main

.code
main:
            jsr         nc_flags
            lda         (nc_arg)                            ; '#x'
            cmp         #'#'
            bne         @usage
            ldy         #1
            lda         (nc_arg),Y
            beq         @usage
            pha
            jsr         nc_next
            jsr         nc_next                             ; old
            pha
            phx
            stz         r0                                  ; The spec, if there is one
            stz         r0 + 1
            jsr         nc_more
            beq         :+
            MOVR        r0, nc_arg
:
            pla
            sta         r1 + 1
            pla
            sta         r1
            plx
            lda         nc_fl
            jsr         MOUNT
            jmp         nc_end

@usage:
            jmp         nc_bad

.rodata
nc_name:    .byte       "mount", 0
nc_usage:   .byte       "usage: mount [-abcz] '#x' old [spec]", LF, 0

.include "nsctl.s"
