; ****************************************************************************
; nlines.s - how many lines: head's and tail's first arguments, included before toollib.s
;   nl_args     main's arguments (r0): -N, or -n N, a number of lines (nl_lines; 10 if it isn't given); then tl_start's.  Not
;               a number: the usage said, and the end
; With NL_TAIL defined, tail's too: +N, or -n +N (nl_plus <> 0: from line N on), and -f (nl_follow <> 0)

.bss
nl_lines:   .res        2
.ifdef NL_TAIL
nl_plus:    .res        1
nl_follow:  .res        1
.endif

.code
nl_args:
            TL_OPEN
            LDR         nl_lines, 10
            MOVR        tl_arg, r0
.ifdef NL_TAIL
            stz         nl_plus
            stz         nl_follow
.endif
@arg:
            ldy         #1
            lda         (tl_arg)
.ifdef NL_TAIL
            cmp         #'+'
            bne         @minus
            lda         (tl_arg),Y                          ; (+N, not another name with a +)
            jsr         @digit
            bcs         @rest
            sty         nl_plus
            bra         @number
@minus:
.endif
            cmp         #'-'
            bne         @rest
            lda         (tl_arg),Y
.ifdef NL_TAIL
            cmp         #'f'
            beq         @follow
.endif
            cmp         #'n'
            beq         @n
            jsr         @digit
            bcs         @rest
.ifdef NL_TAIL
            stz         nl_plus
.endif
@number:                                                    ; The number at .Y in the argument
            clc
            tya
            adc         tl_arg
            sta         r0
            lda         tl_arg + 1
            adc         #0
            sta         r0 + 1
            jsr         tl_atoi
            bcs         @usage
            lda         tl_num + 2
            ora         tl_num + 3
            bne         @usage
            MOVR        nl_lines, tl_num
@next:
            jsr         tl_next
            bra         @arg

@rest:                                                      ; (No more of them: tl_start's)
            MOVR        r0, tl_arg
            jmp         tl_start

@usage:
            jmp         tl_badusage

@n:                                                         ; -nN, or -n N
            iny
            lda         (tl_arg),Y
            bne         @sign
            jsr         tl_next
            beq         @usage
            ldy         #0
@sign:
.ifdef NL_TAIL
            stz         nl_plus
            lda         (tl_arg),Y
            cmp         #'+'
            bne         @number
            inc         nl_plus
            iny
.endif
            bra         @number

.ifdef NL_TAIL
@follow:
            iny
            lda         (tl_arg),Y
            bne         @rest
            inc         nl_follow
            bra         @next
.endif

; Is .A a digit?  OUT: C = 0 yes
@digit:
            sec
            sbc         #'0'
            cmp         #10
            rts
