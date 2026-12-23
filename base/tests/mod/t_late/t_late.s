; ****************************************************************************
; t_late - a driver the boot doesn't start (no HF_BOOT), for DRIVER_START's tests.  Its first argument is what its
; init does, its second the letter it serves (none: L):
;   none, "o"   registers its letter, and it's started
;   "f"         registers its letter, then fails: E_NODEV
;   "z"         fails with no error (C = 1, .A = 0)
;   "n"         registers its letter, then goes on in its init (SRV_NAP)
;   "h"         registers its letter, and never ends its init, nor naps
;   "e"         registers its letter, naps 20 ticks (so it's started), then fails: E_NODEV, and its task ends
; It serves /args: its arguments, a space after each, and an LF

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "srvlib.inc"

            HYX2_DRIVER "t_late", init, srv_serve, 0, 0, 0

.zeropage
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
            lda         #20
            ldx         #0
            jsr         SRV_NAP
            bra         @nap

@end_late:
            lda         #20
            ldx         #0
            jsr         SRV_NAP
            bra         @fail

@hang:
            jsr         YIELD
            bra         @hang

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
            .word       0
s_root:     .byte       "/", 0
s_args:     .byte       "args", 0

.include "srvlib.s"
