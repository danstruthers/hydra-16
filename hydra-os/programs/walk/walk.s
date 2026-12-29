; ****************************************************************************
; walk [-df] [name ...] - every path in the tree in each directory named (none: the current directory, its paths
; without a ./), a line each: a directory, then what's in it.  A file named is itself.  -d: the directories alone; -f:
; what isn't one alone.  A name that isn't there, or a directory that can't be read, is said ("walk: name: why"), and
; walk ends with code 1.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
TL_DEPTH        = 18                                        ; (As deep as a HydraFS tree can be, and its disk's root)
.include "toollib.inc"

            HYX2_PROGRAM "walk", main

F_D             = $01           ; -d
F_F             = $02           ; -f

.bss
path:       .res        PATH_MAX + 1                        ; The name, then each entry's in turn
st:         .res        SR_SIZE
skip:       .res        1                                   ; What isn't shown of each path: the 2 bytes of ./, or none

.code
main:
            jsr         tl_start
            LDR         tl_pp, path
            LDR         tl_vdir, dir
            LDR         tl_vpost, none
            LDR         tl_vfile, file
            lda         (tl_arg)
            bne         @arg
            lda         #2                                  ; None: the current directory
            sta         skip
            lda         #'.'
            sta         path
            stz         path + 1
            jsr         tl_walk
            jmp         tl_end

@arg:
            stz         skip
            ldy         #$FF                                ; Its path
:
            iny
            lda         (tl_arg),Y
            sta         path,Y
            beq         :+
            cpy         #PATH_MAX
            bcc         :-
            lda         #E_NAMETOOLONG
            bra         @failed

:
            LDR         r0, path
            LDR         r1, st
            jsr         STAT
            bcs         @failed
            lda         st + SR_QTYPE
            and         #QT_DIR
            bne         :+
            jsr         file                                ; (A file: itself)
            bra         @next

:
            jsr         tl_walk
            bra         @next

@failed:
            pha
            MOVR        r0, tl_arg
            pla
            jsr         tl_err
@next:
            jsr         tl_next
            bne         @arg
            jmp         tl_end

; A directory: shown, unless only files are, and what's in it next
dir:
            lda         tl_flags
            and         #F_D | F_F
            cmp         #F_F
            beq         none
            jsr         show
none:
            clc
            rts

; Anything else: shown, unless only directories are
file:
            lda         tl_flags
            and         #F_D | F_F
            cmp         #F_D
            beq         none
show:
            clc
            lda         #<path
            adc         skip
            sta         r0
            lda         #>path
            adc         #0
            sta         r0 + 1
            jsr         tl_puts
            jmp         tl_nl

.rodata
tl_name:    .byte       "walk", 0
tl_flagset: .byte       "df", 0
tl_usage:   .byte       "walk [-df] [name ...]", 0

.include "toollib.s"
