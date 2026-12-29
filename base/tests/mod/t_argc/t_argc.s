; ****************************************************************************
; t_argc - t_args's child: a program given an argument list of any length.  Its exit message is the list's length and
; sum (argsum.inc) as it found them, 8 hex digits; its code 0, or what was wrong: 1, its break isn't past the list (or, a
; short one, at its own top); 2, the memory from its break up isn't its own (written, it changed the list); 3,
; TASKREAD's copy isn't the list's first bytes, ended; 4, its BSS wasn't clear; $E0 + an error, EXEC's.
;   The list's first letter: "e", that; the others, EXEC itself with the same list, its first letter "e" then: "x", the
; list where it is; "u", copied 100 bytes up first (so it moves down); "d", 100 bytes down, into its BSS (so it moves up).

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"

            HYX2_PROGRAM "t_argc", main

SHIFT       = 100
MORE        = 512                                           ; Memory it takes past its break

.zeropage
args:       .res        2
p:          .res        2
q:          .res        2
top:        .res        2

.bss
msg:        .res        9
first:      .res        ARGS_MAX
own:        .res        SHIFT                               ; (Its RAM's last: up to its top)

.include "../argsum.inc"

.code
main:
            MOVR        args, r0
            LDR         p, msg                              ; Its BSS: clear
            ldx         #<(__BSS_SIZE__)
            lda         #0
            ldy         #0
:
            ora         (p),Y
            iny
            dex
            bne         :-
            cmp         #0
            beq         :+
            lda         #4
            jmp         EXITS
:
            lda         (args)
            cmp         #'e'
            beq         @look
            jmp         again

@look:
            MOVR        asum_p, args
            jsr         argsum
            LDR         p, msg
            lda         asum_n + 1
            jsr         hex
            lda         asum_n
            jsr         hex
            lda         asum_a
            jsr         hex
            lda         asum_b
            jsr         hex
            stz         r0                                  ; Its break
            stz         r0 + 1
            jsr         BREAK
            MOVR        top, r0
            lda         args + 1                            ; (A short list: in its task's area)
            cmp         #>TASK_ARGS
            beq         @short
            lda         top                                 ; (A long one: just past it)
            cmp         asum_p
            bne         @bad1
            lda         top + 1
            cmp         asum_p + 1
            beq         @more
@bad1:
            lda         #1
            jmp         ends

@short:
            lda         top
            cmp         #<__RAM_LAST__
            bne         @bad1
            lda         top + 1
            cmp         #>__RAM_LAST__
            bne         @bad1
@more:
            clc                                             ; Memory past it: written, the list as it was
            lda         top
            sta         p
            lda         top + 1
            sta         p + 1
            adc         #>MORE
            sta         r0 + 1
            lda         top
            sta         r0
            jsr         BREAK
            ldx         #>MORE
            ldy         #0
            lda         #$EE
:
            sta         (p),Y
            iny
            bne         :-
            inc         p + 1
            dex
            bne         :-
            lda         asum_a
            pha
            lda         asum_b
            pha
            MOVR        asum_p, args
            jsr         argsum
            pla
            cmp         asum_b
            bne         @bad2
            pla
            cmp         asum_a
            beq         @task
@bad2:
            lda         #2
            jmp         ends

@task:                                                      ; TASKREAD's
            LDR         r0, first
            lda         #$FF
            ldx         #TR_ARGS
            jsr         TASKREAD
            ldy         #0
            lda         asum_n + 1
            bne         @cut
            lda         asum_n
            cmp         #ARGS_MAX + 1
            bcs         @cut
            tax                                             ; (All of it)
:
            lda         first,Y
            cmp         (args),Y
            bne         @bad3
            iny
            dex
            bne         :-
            bra         @good

@cut:
            lda         first,Y
            cmp         (args),Y
            bne         @bad3
            iny
            cpy         #ARGS_MAX - 2
            bne         @cut
            lda         first,Y
            ora         first + 1,Y
            beq         @good
@bad3:
            lda         #3
            bra         ends

@good:
            lda         #0
; The end: code .A, the message msg
ends:
            pha                                             ; (LDR takes .A)
            LDR         r0, msg
            pla
            jmp         EXITS

; EXEC of itself, the list where its first letter says
again:
            pha
            MOVR        asum_p, args                        ; (asum_n: its length)
            jsr         argsum
            lda         #'e'
            sta         (args)
            MOVR        q, args
            pla
            cmp         #'x'
            beq         @exec
            cmp         #'d'
            beq         @down
            clc                                             ; Up: from its last byte
            lda         args
            adc         asum_n
            sta         p
            lda         args + 1
            adc         asum_n + 1
            sta         p + 1
            ldy         #SHIFT
:
            lda         p
            bne         :+
            dec         p + 1
:
            dec         p
            lda         (p)
            sta         (p),Y
            lda         p
            cmp         args
            bne         :--
            lda         p + 1
            cmp         args + 1
            bne         :--
            clc
            lda         args
            adc         #SHIFT
            sta         q
            lda         args + 1
            adc         #0
            sta         q + 1
            bra         @exec

@down:                                                      ; Down: from its first
            sec
            lda         args
            sbc         #SHIFT
            sta         p
            sta         q
            lda         args + 1
            sbc         #0
            sta         p + 1
            sta         q + 1
            ldy         #SHIFT
            lda         asum_n                              ; (asum_n: as "dec low; bne; dec high; bne")
            beq         :+
            inc         asum_n + 1
:
            lda         (p),Y
            sta         (p)
            inc         p
            bne         :+
            inc         p + 1
:
            dec         asum_n
            bne         :--
            dec         asum_n + 1
            bne         :--
@exec:
            LDR         r0, s_self
            MOVR        r1, q
            jsr         EXEC
            ora         #$E0
            stz         r0
            stz         r0 + 1
            jmp         EXITS

; .A as two hex digits at (p), past them
hex:
            pha
            lsr
            lsr
            lsr
            lsr
            jsr         @digit
            pla
            and         #$0F
@digit:
            cmp         #10
            bcc         :+
            adc         #6
:
            adc         #'0'
            sta         (p)
            inc         p
            bne         :+
            inc         p + 1
:
            rts

            .import     __BSS_SIZE__

.rodata
s_self:     .byte       "#m/t_argc", 0
