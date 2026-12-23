; ****************************************************************************
; time.s - the clock (docs/design/reimplementation-from-scratch.md, phase 5.4; BIOS ROM page 3): seconds since 2000-01-01,
; kept as the boot's time (K0_BOOT: the clock at tick 0) and the ticks since, so the tick stays a count (no seconds
; counter in it).  The calendar is kdev's (#t's /dev/time), which sets the clock from the time chip as it starts, and
; the chip from the clock when the time is set (RTC: rtc.s).
;   TIME          r0/r1 = the clock
;   TIME_SET      the clock = r0/r1 (from now: the boot's time is the clock less the ticks since)
; Each look at task 0's K0_TICKS and K0_BOOT is a moment with IRQs off.

.include "kdefs.inc"

.segment "KCODE_P3"

; TIME: r0/r1 = the clock.  Modifies .A, .X, .Y, r2, r3
K_TIME:
            jsr         ticks_secs                          ; r2/r3: the seconds since the boot
            php                                             ; + the boot's time
            sei
            ldy         T_REGISTER
            stz         T_REGISTER
            ldx         #0
            clc
:
            lda         K0_BOOT,X
            sty         T_REGISTER
            adc         r2,X
            sta         r0,X
            stz         T_REGISTER
            inx
            txa                                             ; (eor, not cpx: the carry goes on)
            eor         #4
            bne         :-
            sty         T_REGISTER
            plp
            clc
            rts

; TIME_SET: the clock = r0/r1.  Modifies .A, .X, .Y, r2, r3
K_TIME_SET:
            jsr         ticks_secs                          ; The boot's time = it less the seconds since
            ldx         #0
            sec
:
            lda         r0,X
            sbc         r2,X
            sta         r2,X
            inx
            txa                                             ; (eor, not cpx: the carry goes on)
            eor         #4
            bne         :-
            php
            sei
            ldy         T_REGISTER
            ldx         #3
:
            sty         T_REGISTER
            lda         r2,X
            stz         T_REGISTER
            sta         K0_BOOT,X
            dex
            bpl         :-
            sty         T_REGISTER
            plp
            clc
            rts

; r2/r3 = the ticks since the boot (K0_TICKS) / TICK_HZ: whole seconds.  Modifies .A, .X, .Y
ticks_secs:
            php
            sei
            ldy         T_REGISTER
            ldx         #3
:
            stz         T_REGISTER
            lda         K0_TICKS,X
            sty         T_REGISTER
            sta         r2,X
            dex
            bpl         :-
            plp
            lda         #0                                  ; r2/r3 / TICK_HZ: shifted out as the quotient's
            ldx         #32                                 ;   shifted in (.A the remainder)
@bit:
            asl         r2
            rol         r2 + 1
            rol         r3
            rol         r3 + 1
            rol         a
            bcs         @sub                                ; (Past 255: more than TICK_HZ)
            cmp         #TICK_HZ
            bcc         @next
@sub:
            sbc         #TICK_HZ                            ; (C = 1)
            inc         r2
@next:
            dex
            bne         @bit
            rts

.assert     TICK_HZ < 256, error, "ticks_secs: TICK_HZ a byte"
