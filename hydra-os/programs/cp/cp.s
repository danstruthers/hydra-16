; ****************************************************************************
; cp [-riuv] from to; cp [-riuv] from ... dir - each file copied, 512 bytes at a time, to a file made (CREATE: one there
; already is emptied first), or, if the last name is a directory, into it by its own name.  -r: a directory's
; tree too, its directories made and its files copied (lib/copytree.s); without it a directory isn't copied
; (E_ISDIR).  -u: a file there already is left alone if it's as long as from's and no older: a backup's next time
; copies what's changed.  -i: one there already is asked about.  -v: each file's names said as it's copied.  A file isn't copied onto itself, nor a directory into itself.  What can't be copied is said ("cp: name:
; why"), and cp ends with code 1.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"

            HYX2_PROGRAM "cp", main

F_R             = $01           ; -r
F_I             = $02           ; -i
F_U             = $04           ; -u
F_V             = $08           ; -v

.zeropage
dst:        .res        2                                   ; The last name

.bss
todir:      .res        1                                   ; <> 0: the last name is a directory
several:    .res        1                                   ; The names given, the last too

.code
main:
            jsr         tl_start
            tax
            and         #F_I
            sta         cp_ask
            txa
            and         #F_U
            sta         cp_newer
            txa
            and         #F_V
            sta         cp_tell
            jsr         cp_init
            jsr         tl_count
            cmp         #2
            bcs         :+
            jmp         tl_badusage

:
            sta         several                             ; (255 for any number past it)
            lda         tl_arg
            pha
            lda         tl_arg + 1
            pha
@past:                                                      ; dst: the last name.  A directory?
            MOVR        dst, tl_arg
            jsr         tl_next
            bne         @past
            pla
            sta         tl_arg + 1
            pla
            sta         tl_arg
            stz         todir
            MOVR        r0, dst
            LDR         r1, st2
            jsr         STAT
            bcs         :+
            lda         st2 + SR_QTYPE
            and         #QT_DIR
            sta         todir
:
            lda         several                             ; Several: into a directory only
            cmp         #3
            bcc         @arg
            lda         todir
            bne         @arg
            MOVR        r0, dst
            lda         #E_NOTDIR
            jsr         tl_err
            jmp         tl_end

@arg:                                                       ; Each, up to the last
            lda         tl_arg
            cmp         dst
            bne         :+
            lda         tl_arg + 1
            cmp         dst + 1
            beq         @end
:
            jsr         one
            jsr         tl_next
            bra         @arg

@end:
            jmp         tl_end

; The name at tl_arg copied to dst (or into it)
one:
            MOVR        r0, tl_arg                          ; From: spath
            LDR         r1, spath
            jsr         put
            bcs         @long
            MOVR        r0, dst                             ; To: dst, or dst/its name
            LDR         r1, tpath
            jsr         put
            bcs         @long
            lda         todir
            beq         :+
            MOVR        r0, tl_arg
            jsr         tl_base
            jsr         tcat
            bcs         @long
:
            LDR         r0, spath
            LDR         r1, st
            jsr         STAT
            bcs         @failed
            lda         st + SR_QTYPE
            and         #QT_DIR
            bne         @dir
            LDR         r0, st                              ; A file: copied (not onto itself)
            jmp         copy

@long:
            lda         #E_NAMETOOLONG
@failed:
            pha
            MOVR        r0, tl_arg
            pla
            jmp         tl_err

@dir:
            lda         tl_flags                            ; A directory: with -r, its tree
            and         #F_R
            bne         :+
            lda         #E_ISDIR
            bra         @failed

:
            jmp         cp_tree

.include "../../lib/copytree.s"

.rodata
tl_name:    .byte       "cp", 0
tl_flagset: .byte       "riuv", 0
tl_usage:   .byte       "cp [-riuv] from to, or cp [-riuv] from ... dir", 0

.include "toollib.s"
