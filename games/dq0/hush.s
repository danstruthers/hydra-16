; ****************************************************************************
; hush.s - the turns pace's quiet (Ti4's hold: hold's, 2026-12-14), the UI's side.  The world holds a turn of the
; character's long task for the news it saw (dq0w.c's turn_held: the hub's w_hush counted) till the UI has seen a quiet
; after its words: TURN_QUIET ticks from their being out on the console to a look at its keys, none on the line (the
; hub's ui_hush the w_hush it read then).  So a line whose first key comes in the quiet after the words is taken at the
; turn after them, whenever the UI looks: a key come in it is on the line at that look, and no turn goes on while it's
; on its way.
;   t_begin (): as the game starts (term.c's s_size, t_rate's first reading): t_out this tick, none out after it.
;     The ticks are 16 bits (200 a second: round in 328 seconds) and every test here is the sign of their difference
;     taken round (its top bit, not the V flag's signed compare), so t_out must stay within half a round of them:
;     begun at the game's tick (left 0, a game begun in the ticks' upper half saw t_out ahead of it till they came
;     round, no quiet seen, each turn held TURN_WAIT: dq0lockpast's second game), and kept near at every look
;     (t_look's).  A signed compare saw the ticks past 32,767 before a t_out below it: no quiet seen for a whole
;     round, each held turn TURN_WAIT (dq0time's last sleep, 5,600M cycles and not done; hold's).
;   t_sent (n): n bytes just written to the console (term.c's t_flush, its write back once they're all in the send
;     ring, the line sending them one after another at the rate's time each, the driver's timer 2): t_out, when
;     they're all out by, in ticks and 256ths (the tick after this one, or the last's out, then t_rate each: the
;     console's rate's, s_size's, serctl's).
;   t_look (): the look at the keys begun (main.c's loop, before its first t_haskey): lq, its tick less TURN_QUIET;
;     t_out lq if that's later (none out since, seen: so it stays near the ticks, a sentence begun or not); else
;     not.  Then, as a sentence is begun (blows.c's begun: no look then), lq t_out less 1, never t_out (none seen).
;   t_hush (): after the look, its line's ui_keys set (the hub's header in the window): at the turns pace, ui_keys 0
;     (or 4, a line held for the character, its stop asked), t_out the look's lq still (seen at the look, nothing
;     written since: a write puts it past), and every event the world has posted read (ui_eq and ui_dq its heads, read
;     after w_hush: an event it counted unread, told after this, holds it): ui_hush the world's w_hush.
; In the paged ROM (ROMCODE: dq0rom), its state in the main RAM.
; ****************************************************************************

            .setcpu     "65C02"
            .export     _t_begin, _t_sent, _t_look, _t_hush, _t_rate
            .import     _hy_ticks, _pace, _begun

            .include    "zeropage.inc"
            .include    "dq0hub_hush.inc"   ; (hub.h's ui_keys, w_hush, ui_hush, TURN_QUIET; dq0.h's PACE_TURNS: hubgen.js)

            .bss
_t_rate:    .res        2               ; (A byte's time on the line, 256ths of a tick, rounded up: s_size's; 0 the
                                        ;   Vera X's screen alone)
t_out:      .res        3               ; (The words all out by: 256ths, then the tick)
lq:         .res        2               ; (The look's tick less TURN_QUIET)

            .segment    "ROMCODE"

; void t_begin (void)
_t_begin:
            jsr         _hy_ticks
            sta         t_out + 1
            stx         t_out + 2
            stz         t_out
            rts

; void __fastcall__ t_sent (unsigned char n)
_t_sent:
            pha
            jsr         _hy_ticks
            sta         tmp1                ; (t)
            cmp         t_out + 1           ; t_out from the tick after this one, if it's out by then (t not
            txa                             ;   before its tick: their difference's sign, round)
            sbc         t_out + 2
            bmi         @add
            lda         tmp1
            inc         a
            sta         t_out + 1
            bne         :+
            inx
:
            stx         t_out + 2
            stz         t_out
@add:
            ply                             ; Then n bytes' time
            beq         @done
@byte:
            clc
            lda         t_out
            adc         _t_rate
            sta         t_out
            lda         t_out + 1
            adc         _t_rate + 1
            sta         t_out + 1
            bcc         :+
            inc         t_out + 2
:
            dey
            bne         @byte
@done:
            rts

; void t_look (void)
_t_look:
            jsr         _hy_ticks
            sec
            sbc         #TURN_QUIET
            bcs         :+
            dex
:
            sta         lq
            stx         lq + 1
            lda         #0                  ; Out by lq (lq less t_out, a tick less if its 256ths: the sign, round)?
            cmp         t_out
            lda         lq
            sbc         t_out + 1
            lda         lq + 1
            sbc         t_out + 2
            bmi         @begun
            lda         lq                  ; t_out lq: seen (near the ticks, begun or not)
            sta         t_out + 1
            lda         lq + 1
            sta         t_out + 2
            stz         t_out
@begun:
            lda         _begun
            beq         @no
            clc                             ; (A sentence begun: no look, lq t_out's tick less 1)
            lda         t_out + 1
            sbc         #0
            sta         lq
            lda         t_out + 2
            sbc         #0
            sta         lq + 1
@no:
            rts

; void t_hush (void)
_t_hush:
            lda         _pace
            cmp         #PACE_TURNS
            bne         @no
            lda         HUB_WINDOW + HUBO_KEYS
            and         #$FB                ; (0 or 4)
            ora         t_out               ; (t_out lq still: none written since the look, and seen at it)
            bne         @no
            lda         t_out + 1
            cmp         lq
            bne         @no
            lda         t_out + 2
            cmp         lq + 1
            bne         @no
            ldx         HUB_WINDOW + HUBO_WHUSH     ; The world's count first, then every event read (ui_eq and ui_dq:
            lda         HUB_WINDOW + HUBO_UIEQ      ;   the last pass's, the heads' low bytes): news it posts after
            cmp         HUB_WINDOW + HUBO_EQHEAD    ;   this not in it, or unread here; its words still to come
            bne         @no                         ;   (events' after this) none of what's let go
            lda         HUB_WINDOW + HUBO_UIDQ
            cmp         HUB_WINDOW + HUBO_DQHEAD
            bne         @no
            stx         HUB_WINDOW + HUBO_UIHUSH
@no:
            rts
