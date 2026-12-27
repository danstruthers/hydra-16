; ****************************************************************************
; newns - the default namespace (nslib.s: Plan 9's newns), made again in the task it runs in: a shell's, run by one (as
; ../../lib/nsctl.s's programs).  rc -l runs it from the ROM disk, #fx/bin/newns: there's no /bin yet.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"

            HYX2_PROGRAM "newns", main

.code
main:
            jsr         ns_default
            stz         r0
            stz         r0 + 1
            lda         #0
            jmp         EXITS

.include "nslib.s"
