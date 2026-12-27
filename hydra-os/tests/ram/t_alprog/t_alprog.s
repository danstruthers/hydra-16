; ****************************************************************************
; t_alprog - a bank program for t_runal (ALARM and RUN), from a card, by its argument:
;   "s"         spin 20 ticks, then end with code 0
;   "a"         ALARM 5, with no note handler, then spin, for ever (it ends: 142, "alarm")
;   "l"         ALARM 10, and end with code 0 (one left on)

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"

            HYX2_PROGRAM "t_alprog", main

.zeropage
start:      .res        1

.code
main:
            lda         (r0)
            cmp         #'s'
            beq         @spin
            cmp         #'a'
            beq         @alarm
            lda         #10
            ldx         #0
            jsr         ALARM
            bra         @end

@alarm:
            lda         #5
            ldx         #0
            jsr         ALARM
:
            bra         :-

@spin:
            jsr         TICKS
            sta         start
:
            jsr         TICKS
            sec
            sbc         start
            cmp         #20
            bcc         :-
@end:
            lda         #0
            rts
