; ****************************************************************************
; nsctl.s - what bind, mount and unmount have in common, included at the end of each.  They change the namespace of
; the task they run in: rc's and HyForth's own, as those run them in place (docs/design/plans/RUN.md: the exception).  So
; they are small, and quick to load.  The program defines nc_name (its name) and nc_usage, both zero-terminated.
;   nc_flags    main's arguments (r0): -a, -b, -c and -z (nc_fl: MREPL, MBEFORE or MAFTER, | MCREATE | MCOMPRESS; another
;               letter: the usage), then nc_arg at the first argument after them
;   nc_next     .A/.X = the argument at nc_arg, and nc_arg on to the next.  None: the usage, and the program ends
;   nc_more     Z = 0 if there's an argument at nc_arg
;   nc_end      a call's end (C, .A): C = 0, EXITS with 0; C = 1, "NAME: why" on fd 2, and why the exit's message
;   nc_bad      the usage said on fd 2, and the program ends ("usage")

.pushseg

.zeropage
nc_arg:     .res        2

.bss
nc_fl:      .res        1
nc_msg:     .res        32                                  ; An error's text

.code
nc_flags:
            MOVR        nc_arg, r0
            stz         nc_fl
@word:
            lda         (nc_arg)
            cmp         #'-'
            bne         nc_rts
            ldy         #1
@char:
            lda         (nc_arg),Y
            beq         @next
            ldx         #3
:
            cmp         nc_letters,X
            beq         @flag
            dex
            bpl         :-
            bra         nc_bad

@flag:
            lda         nc_bits,X
            tsb         nc_fl
            iny
            bra         @char

@next:
            jsr         nc_next
            bra         @word

nc_next:
            jsr         nc_more
            beq         nc_bad
            lda         nc_arg                              ; (This one)
            pha
            ldx         nc_arg + 1
:
            lda         (nc_arg)                            ; (Past it and its 0)
            inc         nc_arg
            bne         :+
            inc         nc_arg + 1
:
            tay
            bne         :--
            pla
nc_rts:
            rts

nc_more:
            lda         (nc_arg)
            rts

nc_bad:
            LDR         r0, nc_usage
            jsr         nc_say
            LDR         r0, nc_s_usage
nc_fail:
            lda         #1
            jmp         EXITS

nc_end:
            bcs         :+
            stz         r0
            stz         r0 + 1
            lda         #0
            jmp         EXITS
:
            pha
            LDR         r0, nc_name
            jsr         nc_say
            LDR         r0, nc_s_colon
            jsr         nc_say
            LDR         r0, nc_msg
            pla
            jsr         ERRSTR
            LDR         r0, nc_msg
            jsr         nc_say
            LDR         r0, nc_s_nl
            jsr         nc_say
            LDR         r0, nc_msg
            bra         nc_fail

; The string at r0 on fd 2
nc_say:
            ldy         #0
:
            lda         (r0),Y
            beq         :+
            iny
            bra         :-
:
            sty         r1
            stz         r1 + 1
            lda         #2
            jmp         WRITE

.rodata
nc_letters: .byte       "abcz"
nc_bits:    .byte       MAFTER, MBEFORE, MCREATE, MCOMPRESS
nc_s_colon: .byte       ": ", 0
nc_s_nl:    .byte       LF, 0
nc_s_usage: .byte       "usage", 0

.popseg
