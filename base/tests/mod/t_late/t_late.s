; ****************************************************************************
; t_late - a driver the boot doesn't start (no HF_BOOT), for DRIVER_START's tests.  Its first argument is what its
; init does, its second the letter it serves (none: L):
;   none, "o"   registers its letter, and it's started
;   "f"         registers its letter, then fails: E_NODEV
;   "z"         fails with no error (C = 1, .A = 0)
;   "n"         registers its letter, then goes on in its init (SRV_NAP): NAPS naps of NAP_T ticks, each begun a few
;               cycles further from the next tick than the last, so that a switch, and a call it lets in, comes at
;               every point of a nap's beginning; then naps of 20 ticks
;   "h"         registers its letter, and never ends its init, nor naps
;   "e"         registers its letter, naps 20 ticks (so it's started), then fails: E_NODEV, and its task ends
; It serves /args: its arguments, a space after each, and an LF; and /naps: two bytes, the naps of "n"'s still to
; come, and how many of those before them were shorter or longer than they should be

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "srvlib.inc"
.include "hw.inc"

            HYX2_DRIVER "t_late", init, srv_serve, 0, 0, 0

NAPS            = 104
NAP_T           = 3
NAP_MAX         = 100           ; (The calls that come meanwhile go first, till a tick falls between two: some 40 ticks
                                ;   at times.  A length lost to one of them is hundreds, or thousands)

.zeropage
naps:       .res        1
bad:        .res        1
t0:         .res        2
args:       .res        2
op:         .res        1

.code
init:
            MOVR        args, r0
            lda         (args)
            sta         op
            beq         @l
            ldy         #0                                  ; Its second argument
:
            iny
            lda         (args),Y
            bne         :-
            iny
            lda         (args),Y
            bne         :+
@l:
            lda         #'L'
:
            ldx         op
            cpx         #'z'
            beq         @none
            jsr         SRV_REGISTER
            bcs         @end
            lda         op
            cmp         #'f'
            beq         @fail
            cmp         #'n'
            beq         @nap
            cmp         #'h'
            beq         @hang
            cmp         #'e'
            beq         @end_late
            clc
@end:
            rts

@none:
            lda         #0
            sec
            rts

@fail:
            lda         #E_NODEV
            sec
            rts

@nap:
            lda         #NAPS
            sta         naps
            stz         bad
@sweep:
            jsr         TICKS
            sta         t0
            stx         t0 + 1
:
            lda         VIA_T1CH                            ; To 256 cycles before a tick, then a few more each time
            beq         :-
:
            lda         VIA_T1CH
            bne         :-
            ldx         naps
:
            dex
            bne         :-
            lda         #NAP_T
            jsr         SRV_NAP                             ; (.X = 0)
            jsr         TICKS
            sec
            sbc         t0
            tay
            txa
            sbc         t0 + 1
            bne         @bad
            cpy         #NAP_T
            bcc         @bad
            cpy         #NAP_MAX
            bcc         :+
@bad:
            inc         bad
:
            dec         naps
            bne         @sweep
@naps:
            lda         #20
            ldx         #0
            jsr         SRV_NAP
            bra         @naps

@end_late:
            lda         #20
            ldx         #0
            jsr         SRV_NAP
            bra         @fail

@hang:
            jsr         YIELD
            bra         @hang

; /naps
gen_naps:
            lda         naps
            jsr         srv_tputc
            lda         bad
            jsr         srv_tputc
            clc
            rts

; /args
gen_args:
            ldy         #0
@arg:
            lda         (args),Y
            beq         @end
@char:
            jsr         srv_tputc
            iny
            lda         (args),Y
            bne         @char
            lda         #' '
            jsr         srv_tputc
            iny
            bra         @arg
@end:
            lda         #LF
            jsr         srv_tputc
            clc
            rts

.rodata
srv_tree:
            SRV_ENTRY   s_root,  $FF, SK_DIR,  0,         SM_READ,            0
            SRV_ENTRY   s_args,  0,   SK_TEXT, gen_args,  SM_READ,            0
            SRV_ENTRY   s_naps,  0,   SK_TEXT, gen_naps,  SM_READ,            0
            .word       0
s_root:     .byte       "/", 0
s_args:     .byte       "args", 0
s_naps:     .byte       "naps", 0

.include "srvlib.s"
