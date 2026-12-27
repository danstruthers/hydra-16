; ****************************************************************************
; basename [-d] name [ending] - the last part of the path name (what's past its last /), without ending if it ends so
; (basename /ram/a.txt .txt: a); -d: the directory it's in instead (/ram; . if there's none in it).  It looks at the
; name alone: there needn't be such a file.  /s at the name's end aren't part of it.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"

            HYX2_PROGRAM "basename", main

F_D             = $01           ; -d

.bss
name:       .res        256                                 ; The name, without /s at its end ...
len:        .res        1                                   ;   and its length
last:       .res        1                                   ; Where its last part starts

.code
main:
            jsr         tl_start
            jsr         tl_count
            cmp         #1
            beq         :++
            cmp         #2
            bne         :+
            lda         tl_flags                            ; (-d: no ending)
            and         #F_D
            beq         :++
:
            jmp         tl_badusage

:
            ldy         #0
:
            lda         (tl_arg),Y
            sta         name,Y
            beq         :+
            iny
            bne         :-
:
@trim:
            cpy         #2                                  ; Its last /s off (/ alone: itself)
            bcc         @trimmed
            lda         name - 1,Y
            cmp         #'/'
            bne         @trimmed
            dey
            lda         #0
            sta         name,Y
            bra         @trim

@trimmed:
            sty         len
@part:
            dey                                             ; Its last part: past the last /, if there's one
            cpy         #$FF
            beq         @from
            lda         name,Y
            cmp         #'/'
            bne         @part
@from:
            iny
            sty         last
            lda         tl_flags
            and         #F_D
            bne         @dir
            cpy         len                                 ; (/: that's its last part)
            bne         :+
            stz         last
:
            jsr         tl_next
            beq         @show
            jsr         ending
@show:
            lda         last
@at:
            clc
            adc         #<name
            sta         r0
            lda         #>name
            adc         #0
            sta         r0 + 1
@say:
            jsr         tl_puts
            jsr         tl_nl
            jmp         tl_end

@dir:
            cpy         #0                                  ; -d: what's before that, and its / (/a: /)
            beq         @none
:
            cpy         #1
            beq         :+
            dey
            lda         name,Y
            cmp         #'/'
            beq         :-
            iny
:
            lda         #0
            sta         name,Y
            bra         @at

@none:
            LDR         r0, s_dot
            bra         @say

; The ending (tl_arg) off the name, if its last part has it and more
ending:
            ldy         #$FF
:
            iny
            lda         (tl_arg),Y
            bne         :-
            sty         tl_t                                ; (The ending's length)
            sec
            lda         len
            sbc         last
            sbc         tl_t
            bcc         @done
            beq         @done
            clc                                             ; (Where the ending would be)
            adc         last
            tax
            pha
            ldy         #0
:
            lda         (tl_arg),Y
            beq         @off
            cmp         name,X
            bne         @no
            inx
            iny
            bra         :-

@off:
            plx
            stz         name,X
@done:
            rts

@no:
            pla
            rts

.rodata
s_dot:      .byte       ".", 0
tl_name:    .byte       "basename", 0
tl_flagset: .byte       "d", 0
tl_usage:   .byte       "basename name [ending] | basename -d name", 0

.include "toollib.s"
