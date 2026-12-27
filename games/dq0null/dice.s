; dice.s - (dq0null) the keyed dice (the referee skeleton's, ../dq0/referee.h's dice_key): ../dq0/dice.inc, the main RAM's;
; and the window's bank read and set (the skeleton's put: getbank, setbank, as dq0harn's bank.s has them)

            .include    "../dq0/dice.inc"

            .export     _getbank, _setbank
BANKREG     = $00                   ; The task's RAM bank register (the bank at $8000)

            .code
_setbank:   sta         BANKREG
            rts

_getbank:   lda         BANKREG
            ldx         #0
            rts
; ---- Every body's want, the simple way (one19's: WORLD-MODEL.md's B9, "The ruleset keeps every body's hunger and thirst,
; as it keeps its fatigue; the minds read it"; dq0null.c's): each actor's kept while it's one as the minds' records keep
; it (the clock's high word as its hunger and its thirst were none, near enough 1.8 hours), a meal four of them off, a
; pint three; none dies of it, no fatigue (the null ruleset's, as its toxins kill none); its meals left of a ration begun
; not kept past its enlisting.  Here, not in C: the main RAM's room

            .export     _want_dens, _want_new
            .import     popa
NACT        = 8                     ; (hub.h's NACTORS)

            .bss
wate:       .res        NACT        ; (Each actor's want: the clock's high word as its hunger was none, then as its
wdrank:     .res        NACT        ;   thirst was: wate + NACT, one index)
wmeal:      .res        NACT        ; (Its meals left of a ration begun, | $80 it wants nothing: the dead)

            .code

; void __fastcall__ want_new (unsigned char k, struct req* r): RS_NEW_ACTOR's, actor k's want its record's (x[0], x[1];
; c 1 it wants nothing); the reply's meals (c) none, its want (w2's bytes, not a and b: one19b's) the record's
_want_new:  sta         ptr1
            stx         ptr1 + 1
            jsr         popa
            tax
            ldy         #RQ_X
            lda         (ptr1),y
            sta         wate,x
            ldy         #RQ_W1 + 2
            sta         (ptr1),y            ; (The reply's want, w2: the minds' reading)
            ldy         #RQ_X + 1
            lda         (ptr1),y
            sta         wdrank,x
            ldy         #RQ_W1 + 3
            sta         (ptr1),y
            ldy         #RQ_B + 1
            lda         (ptr1),y            ; (None: $80 in its meals)
            beq         :+
            lda         #$80
:           sta         wmeal,x
            lda         #0
            sta         (ptr1),y            ; (The reply's meals)
            rts

; void __fastcall__ want_dens (struct req* r): RS_TIME's for the actors, the world's bodies' time (actor $FF) or an actor's
; meal or drink (other the eater, x[14] its meals, | $80 a ration begun, x[15] its pints): the eater's fed; the reply
; each one's want (x[14 + k], x[24 + k]), the eater's meals left (x[0]), none dead of it (x[1]); the UI's none of it
_want_dens: sta         ptr1
            stx         ptr1 + 1
            lda         HUB_WINDOW + HUBO_NOW + 2
            sta         tmp1                ; (u: the clock's high word's low byte, now)
            ldy         #RQ_OTHER
            lda         (ptr1),y
            dea
            cmp         #NACT
            bcs         @world              ; (No eater: the world's bodies' time, or the UI's)
            tax
            ldy         #RQ_X + 14
            lda         (ptr1),y
            bpl         :+
            pha
            lda         #3                  ; (A ration begun: three meals)
            sta         wmeal,x
            pla
:           and         #15
            ldy         #4
            jsr         feed                ; (Its meals, four off each)
            lda         wmeal,x
            ldy         #RQ_X
            sta         (ptr1),y            ; (Its meals left)
            ldy         #RQ_X + 15
            lda         (ptr1),y
            and         #$3F
            pha
            txa
            ora         #NACT
            tax
            pla
            ldy         #3
            jsr         feed                ; (Its pints, three off each)
            bra         @all
@world:     ldy         #RQ_ACTOR
            lda         (ptr1),y
            inc         a
            bne         @done               ; (The UI's: nothing of the actors')
@all:       ldx         #0
@l:         lda         wmeal,x
            bpl         :+
            lda         tmp1                ; (The dead want nothing)
            sta         wate,x
            sta         wdrank,x
:           txa
            clc
            adc         #RQ_X + 14
            tay
            lda         wate,x
            sta         (ptr1),y
            tya
            clc
            adc         #10
            tay
            lda         wdrank,x
            sta         (ptr1),y
            inx
            cpx         #NACT
            bne         @l
            ldy         #RQ_X + 1
            lda         #0
            sta         (ptr1),y            ; (None dead of it)
@done:      rts

; A (meals or pints) times, entry X of wate (its want's clock byte) Y on, no further than u (tmp1); a meal (X under NACT)
; its ration's meals one fewer
feed:       sta         tmp2
            sty         tmp3
@f:         lda         tmp2
            beq         @r
            lda         tmp1
            sec
            sbc         wate,x              ; (u - it)
            cmp         tmp3
            lda         tmp1
            bcc         :+
            beq         :+
            lda         wate,x
            clc
            adc         tmp3
:           sta         wate,x
            cpx         #NACT
            bcs         :+
            lda         wmeal,x
            beq         :+
            dec         wmeal,x
:           dec         tmp2
            bra         @f
@r:         rts
