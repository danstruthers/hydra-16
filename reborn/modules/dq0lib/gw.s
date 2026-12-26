; ****************************************************************************
; gw.s - (dq0lib) the one give-way (ONE-PATH.md's 2.6, the sense audit's 3.5, GAME-CRITIQUE.md's E7: 2026-11-19): a
; task's work held back while the UI's command is in hand or a line is being typed, at the real paces, on real ticks,
; for every task by one rule.  It was four copies with their own state and three amounts on two clocks: the world's
; den_held and ui_first (50 ticks a command, 600 a line's keys), the minds' held (30 tenths of the game's clock, 600
; ticks), the senses' sense_held (100, 600) and the maker's giving (100, 600).
;
; GW_HELD: r0 the caller's state (games/dq0/hub.h's struct gw, its own RAM: a line's hold its own), r1's low byte its
; flags (hub.h's GW_*).  The hub's header in the window (the caller's hub_map (0)).
;   The turns pace (GW_PACE: the hub's pace, a long wait held as well; else its tpr 0, a long wait the turns pace's
;   too), or nothing in hand (ui_cmd, and ui_keys unless GW_NOKEYS): 0, the hold over.
;   A line its own (the parser's request's seq, the UI's ui_cmd, its keys' number ui_keys, GW_NOKEYS too, and its Enter,
;   ui_enter, gw2's: a line
;   typed again, its command's answer begun, a new line's first key before its seq's posted, each its own hold): held
;   GW_CMD ticks from the first time it's asked while a command's in hand; while its keys go on, GW_KEYS from its first
;   key (the hub's ui_kt), whichever task asks and when: the minds, then the senses for them, then the world with their
;   intents, all at work again at once, not three seconds each after the last (2026-12-24); then 0 till the next line.  GW_LOOK: a look one way's
;   rest awaited (the hub's way_want) in hand as a command is; GW_ALL: held as long as anything's in hand, no limit
;   (the world's time believed: speed6's, 2026-11-19, its pass run at the next that's free).
;   GW_REST: at the real paces (tpr not 0), a look one way's rest awaited (the maker's chunk: speed7's, the
;   denizens' intents not taken beside it): held, no limit, the state as it was; GW_REST alone, that test only (0 else).
; OUT: .A 1 held, 0 not; .X 0.  Modifies .A, .X, .Y, r2, r3

.include "hydra.inc"
            .include    "dq0hub_gw.inc"         ; (The headers' numbers: the build's, games/dq0/hubgen.js)

            .export     gw_held, sw_slice
            .macpack    longbranch


GS_ST       = 0                                 ; (struct gw's: the hold's state, 0 none, 1 since t0, 2 run out;
GS_SQ       = 1                                 ;   its line's seq, ui_cmd and ui_keys; its start, the ticks')
GS_CM       = 2
GS_KS       = 3
GS_EN       = 4                                 ; (Its line's Enter: the UI's ui_enter)
GS_T0       = 5

.code

; SW_SLICE: a background task's part copy between its slices (games/dq0/swap.inc's sw_slice, SWSLICE: rt1's,
; 2026-11-27, the real paces' D17 windows bounded by design): it waits while the UI's line is in hand at the real
; paces (tpr not 0, ui_cmd or ui_keys), as long as the one give-way holds (GW_HELD, its state the block's), asleep a
; tick at a time on the task's doorbell; not while the task's busy (a request it's serving: the block's), nor once
; the doorbell's rung during this copy (a request, an event: the ring given back for the task's loop, the copy on to
; its end, the block's rung).  IN: r0 = the block: a struct gw (7), rung, busy, the hub's bank 0's U and $00, the
; task (T_*: its doorbell the hub's sem[it]).  OUT: the hub's bank 0 in the window (the caller puts its own back).
; Modifies .A, .X, .Y, r1-r3
BANKREG     = $00                              ; (The task's RAM bank register)
SB_RUNG     = 7
SB_BUSY     = 8
SB_U        = 9
SB_X        = 10
SB_SELF     = 11

sw_slice:
            ldy         #SB_RUNG                        ; Busy, or rung already: on
            lda         (r0),y
            iny
            ora         (r0),y
            bne         @on
            ldy         #SB_U                           ; The hub's header in the window
            lda         (r0),y
            sta         $FFF1
            iny
            lda         (r0),y
            sta         BANKREG
            lda         HUB_WINDOW + HUBO_TPR           ; The real paces, a line in hand
            ora         HUB_WINDOW + HUBO_TPR + 1
            beq         @on
            lda         HUB_WINDOW + HUBO_CMD
            ora         HUB_WINDOW + HUBO_KEYS
            beq         @on
            stz         r1                              ; The one give-way (its state the block's, r0)
            jsr         gw_held
            tax
            beq         @on
            ldy         #SB_SELF                        ; Held: asleep a tick on the doorbell
            lda         (r0),y
            tax
            lda         HUB_WINDOW + HUBO_SEM,x
            pha
            ldx         #1
            jsr         SEM_WAIT
            pla
            bcs         sw_slice                        ; (The tick: look again)
            jsr         SEM_RELEASE                     ; (Rung: given back, the copy on to its end)
            ldy         #SB_RUNG
            lda         #1
            sta         (r0),y
@on:
            rts

gw_held:
            lda         r1                              ; A look's rest awaited at the real paces: held (GW_REST)
            and         #GW_REST
            beq         @go
            lda         HUB_WINDOW + HUBO_TPR
            ora         HUB_WINDOW + HUBO_TPR + 1
            beq         @norest
            lda         HUB_WINDOW + HUBO_WWST
            jne         @held
@norest:
            lda         r1
            cmp         #GW_REST
            jeq         @over                           ; (That test alone: not held, the state untouched)
@go:
            lda         r1                              ; The turns pace: no hold
            and         #GW_PACE
            beq         @tpr
            lda         HUB_WINDOW + HUBO_PACE
            and         #3
            cmp         #3
            jeq         @none
            bra         @real
@tpr:
            lda         HUB_WINDOW + HUBO_TPR
            ora         HUB_WINDOW + HUBO_TPR + 1
            jeq         @none
@real:
            lda         r1                              ; r2 the keys (none: GW_NOKEYS), r3 ui_cmd
            and         #GW_NOKEYS
            beq         :+
            lda         #0
            bra         :++
:
            lda         HUB_WINDOW + HUBO_KEYS
:
            sta         r2
            lda         HUB_WINDOW + HUBO_CMD
            sta         r3
            lda         r1                              ; (A look's rest awaited: in hand, GW_LOOK)
            and         #GW_LOOK
            beq         :+
            lda         HUB_WINDOW + HUBO_WWST
            beq         :+
            lda         #$80
            tsb         r3
:
            lda         r3
            ora         r2
            jeq         @none                           ; (Nothing in hand)
            ldy         #GS_SQ                          ; A line of its own: the hold begun again
            lda         HUB_WINDOW + HUBO_CQ + RQ_SEQ
            cmp         (r0),Y
            bne         @line
            iny
            lda         r3
            cmp         (r0),Y
            bne         @line
            iny
            lda         HUB_WINDOW + HUBO_KEYS          ; (The line's keys' own number, GW_NOKEYS too: a new
            cmp         (r0),Y                          ;   line's first key its own hold, its seq not yet posted)
            bne         @line
            iny
            lda         HUB_WINDOW + HUBO_ENTER         ; (Its Enter: a line typed as the last was answered,
            cmp         (r0),Y                          ;   the same seq and keys, its own hold, gw2's)
            beq         @same
@line:
            ldy         #GS_SQ
            lda         HUB_WINDOW + HUBO_CQ + RQ_SEQ
            sta         (r0),Y
            iny
            lda         r3
            sta         (r0),Y
            iny
            lda         HUB_WINDOW + HUBO_KEYS
            sta         (r0),Y
            iny
            lda         HUB_WINDOW + HUBO_ENTER
            sta         (r0),Y
            lda         #0
            sta         (r0)                            ; (GS_ST)
@same:
            lda         (r0)                            ; GS_ST
            bne         @running
            lda         #1                              ; Begun now
            sta         (r0)
            jsr         TICKS                           ; (.A its low byte, .X its high)
            phx
            ldy         #GS_T0
            sta         (r0),Y
            iny
            pla
            sta         (r0),Y
            lda         r3                              ; (A line's keys alone: their hold since its first key, so perhaps
            bne         @held                           ;   run out already)
            lda         #1
@running:
            cmp         #1
            bne         @over                           ; (Run out: on, till the next line)
            lda         r1                              ; (No limit: held while anything's in hand)
            and         #GW_ALL
            bne         @held
            jsr         TICKS                           ; Run out yet: a command's, the ticks since t0 against GW_CMD;
            ldy         r3                              ;   a line's keys', those since its first key (the hub's ui_kt)
            beq         @keys                           ;   against GW_KEYS
            phx
            sec
            ldy         #GS_T0
            sbc         (r0),Y
            sta         r2
            pla
            iny
            sbc         (r0),Y
            sta         r2 + 1
            lda         r2
            cmp         #<GW_CMD
            lda         r2 + 1
            sbc         #>GW_CMD
            bcc         @held
            bra         @out
@keys:
            sec
            sbc         HUB_WINDOW + HUBO_KT
            sta         r2
            txa
            sbc         HUB_WINDOW + HUBO_KT + 1
            sta         r2 + 1
            lda         r2
            cmp         #<GW_KEYS
            lda         r2 + 1
            sbc         #>GW_KEYS
            bcc         @held
@out:
            lda         #2
            sta         (r0)
@over:
            lda         #0
            tax
            rts
@none:
            lda         #0                              ; Nothing held: the state none
            sta         (r0)
            tax
            rts
@held:
            lda         #1
            ldx         #0
            rts
