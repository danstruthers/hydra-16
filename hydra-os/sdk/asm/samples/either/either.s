; ****************************************************************************
; either - a sample of FD_WAIT (the assembly SDK's: sdk/asm/README.md): two things waited for at once, a key and a
; second.  Each key is shown as it's typed; a second with none is a dot; q ends it.
;   % either
;   ..hi...q
;
; The three steps of every such wait (docs/03-base/files.md): the counts (FD_WAIT with no time), what's there read
; (READ_NOW till E_AGAIN), then the wait: what comes between the first and the last ends it at once, so nothing's missed.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"

            HYX2_PROGRAM "either", main

.data
files:      .byte       1                                   ; FD_WAIT's list: one file, its fd (put in below) and its
keys:       .byte       0, 0                                ;   server's count
.bss
key:        .res        1

.code
main:
            LDR         r0, s_ctl                           ; Keys as they're typed, not a line at a time
            lda         #O_WRITE
            jsr         OPEN
            bcs         @rts
            pha
            LDR         r0, s_raw
            LDR         r1, RAW_LEN
            pla
            pha
            jsr         WRITE
            LDR         r0, s_cons
            lda         #O_READ
            jsr         OPEN
            sta         keys
@counts:
            lda         #0                                  ; 1. The count as it is now
            tax
            jsr         wait
@read:
            LDR         r0, key                             ; 2. What's there
            LDR         r1, 1
            lda         keys
            jsr         READ_NOW
            bcs         @none
            lda         key
            cmp         #'q'
            beq         @end
            jsr         PUTC
            bra         @read
@none:
            lda         #<TICK_HZ                           ; 3. A key more, or a second
            ldx         #>TICK_HZ
            jsr         wait
            bcs         @end                                ; (A note: Ctrl-C's)
            cmp         #0
            bne         @read                               ; (Something's come, and the list has its new count)
            lda         #'.'
            jsr         PUTC
            bra         @counts
@end:
            lda         #LF
            jsr         PUTC
            pla                                             ; (As the console was: closing its control does it)
            jsr         CLOSE
            lda         #0
            clc
@rts:
            rts

; IN: .A, .X = the ticks at most.  OUT: FD_WAIT's of files
wait:
            pha
            LDR         r0, files
            pla
            jmp         FD_WAIT

.rodata
s_ctl:      .byte       "/dev/consctl", 0
s_cons:     .byte       "/dev/cons", 0
s_raw:      .byte       "rawon"
RAW_LEN     = * - s_raw
