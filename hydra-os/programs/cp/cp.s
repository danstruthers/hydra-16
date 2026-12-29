; ****************************************************************************
; cp [-r] from to; cp [-r] from ... dir - each file copied, 512 bytes at a time, to a file made (CREATE: one there
; already is emptied first), or, if the last name is a directory, into it by its own name.  -r: a directory's
; tree too, its directories made and its files copied (toollib's tl_walk); without it a directory isn't copied
; (E_ISDIR).  A file isn't copied onto itself, nor a directory into itself.  What can't be copied is said ("cp: name:
; why"), and cp ends with code 1.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"

            HYX2_PROGRAM "cp", main

F_R             = $01           ; -r

.zeropage
dst:        .res        2                                   ; The last name

.bss
spath:      .res        PATH_MAX + 1                        ; What's copied (the tree walked) ...
tpath:      .res        PATH_MAX + 1                        ;   and where to
tplen:      .res        TL_DEPTH + 1                        ; (tpath's length before each directory's name)
st:         .res        SR_SIZE                             ; From's record ...
st2:        .res        SR_SIZE                             ;   and to's
std:        .res        SR_SIZE                             ; The directory a tree's copied to
todir:      .res        1                                   ; <> 0: the last name is a directory
several:    .res        1                                   ; The names given, the last too
fdin:       .res        1
fdout:      .res        1
buf:        .res        512

.code
main:
            jsr         tl_start
            LDR         tl_vdir, dir
            LDR         tl_vpost, post
            LDR         tl_vfile, file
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

@done:
            rts

@dir:
            lda         tl_flags                            ; A directory: with -r, its tree
            and         #F_R
            bne         :+
            lda         #E_ISDIR
            bra         @failed

:
            jsr         inside                              ;   not into itself
            bcs         @into
            jsr         mkdir
            bcs         @done
            LDR         r0, tpath
            LDR         r1, std
            jsr         STAT
            LDR         tl_pp, spath
            jmp         tl_walk

@into:
            LDR         r0, tpath
            jmp         into

; The string at r0 into the path buffer at r1.  OUT: C = 1 if it's too long
put:
            ldy         #$FF
:
            iny
            cpy         #PATH_MAX + 1
            bcs         @done
            lda         (r0),Y
            sta         (r1),Y
            bne         :-
            clc
@done:
            rts

; The directory at r0 is, or is in, the one it's from: said.  OUT: C = 1
into:
            jsr         tl_prefix
            LDR         r0, s_into
            jsr         tl_puts2
            lda         #1
            sta         tl_code
            sec
            rts

; Is tpath in the directory st is the record of?  Each directory in its path looked at, and the first one's (/ or .).
; OUT: C = 1 yes
inside:
            ldy         #$FF
:
            iny
            lda         tpath,Y
            bne         :-
@up:
            dey
            beq         @first
            lda         tpath,Y
            cmp         #'/'
            bne         @up
            lda         #0
            sta         tpath,Y
            phy
            LDR         r0, tpath
            jsr         @from
            ply
            lda         #'/'
            sta         tpath,Y
            bcc         @up
            rts

@first:
            LDR         r0, s_root
            lda         tpath
            cmp         #'/'
            beq         @from
            LDR         r0, s_here
@from:                                                      ; The name at r0: from?  OUT: C = 1 yes
            LDR         r1, st2
            jsr         STAT
            bcs         not_same
            LDR         tl_q, st
; The records at tl_q and st2 the same file's (its device, instance and qid)?  OUT: C = 1 yes
same_file:
            ldx         #0
:
            lda         same,X
            tay
            lda         (tl_q),Y
            cmp         st2,Y
            bne         not_same
            inx
            cpx         #SAME_N
            bne         :-
            rts

not_same:
            clc
            rts

; A directory in the tree (its record at r0): made where it goes, then what's in it.  (The one it all goes to, met
; on the way: not in it again)
dir:
            MOVR        tl_q, r0
            ldx         #SR_SIZE - 1
:
            lda         std,X
            sta         st2,X
            dex
            bpl         :-
            jsr         same_file
            bcc         :+
            LDR         r0, spath
            jmp         into

:
            MOVR        r0, tl_q
            jsr         tcat
            bcs         :+
            ldx         tl_depth
            sta         tplen,X
            jsr         mkdir
            bcc         @done                               ; (C = 0: what's in it, next)
            ldx         tl_depth
            lda         tplen,X
            jsr         tcut
            sec                                             ; (Not made: skipped)
@done:
            rts

:
            jsr         toolong
            sec
            rts

; After what's in it: back out of it
post:
            ldx         tl_depth
            lda         tplen,X
            jmp         tcut

; A file in the tree (its record at r0): copied
file:
            jsr         tcat
            bcs         toolong
            pha
            jsr         copy
            pla
            jmp         tcut

; spath's place in to too long: said
toolong:
            LDR         r0, spath
            lda         #E_NAMETOOLONG
            jmp         tl_err

; The directory at tpath made (one there already will do: looked for first, STAT, as a mount point's server, as
; /sram's or /sd's, asked to make it doesn't answer E_EXIST).  OUT: C = 0; or C = 1 (said)
mkdir:
            LDR         r0, tpath
            LDR         r1, st2
            jsr         STAT
            bcs         :+
            lda         st2 + SR_QTYPE
            and         #QT_DIR
            beq         :+
            clc
            rts

:
            LDR         r0, tpath
            lda         #O_READ
            ldx         #DM_DIR
            jsr         CREATE
            bcs         :+
            jsr         CLOSE
            clc
            rts

:
            cmp         #E_EXIST
            clc
            beq         @done
            pha
            LDR         r0, tpath
            pla
            jsr         tl_err
            sec
@done:
            rts

; The name at r0 onto tpath (a / first).  OUT: C = 0, .A = its old length; or C = 1, .A = E_NAMETOOLONG
tcat:
            LDR         tl_pp, tpath
            jsr         tl_pcat
            php
            pha
            LDR         tl_pp, spath
            pla
            plp
            rts

; tpath cut to .A bytes
tcut:
            pha
            LDR         tl_pp, tpath
            pla
            jsr         tl_pcut
            LDR         tl_pp, spath
            rts

; The file spath copied to tpath (its record at r0: not onto itself)
copy:
            MOVR        tl_q, r0
            LDR         r0, tpath                           ; The same file?  (Its device, instance and qid)
            LDR         r1, st2
            jsr         STAT
            bcs         @open
            jsr         same_file
            bcc         @open
            LDR         r0, tpath
            jsr         tl_prefix
            LDR         r0, s_same
            jsr         tl_puts2
            lda         #1
            sta         tl_code
            rts

@open:
            LDR         r0, spath
            lda         #O_READ
            jsr         OPEN
            bcs         @sfail
            sta         fdin
            LDR         r0, tpath
            lda         #O_WRITE
            ldx         #0
            jsr         CREATE
            bcs         @tfail
            sta         fdout
@read:
            LDR         r0, buf
            LDR         r1, 512
            lda         fdin
            jsr         READ
            bcs         @rfail
            sta         r1
            stx         r1 + 1
            ora         r1 + 1
            beq         @end
            LDR         r0, buf
            lda         fdout
            jsr         tl_wrall
            bcc         @read
            pha                                             ; (To: it can't be written)
            jsr         @close
            pla
            bra         @tsay

@end:
            jsr         @close                              ; (The last of it can fail as late as this)
            bcs         @tsay
            rts

@rfail:
            pha
            jsr         @close
            bra         @sname

@tfail:
            pha
            lda         fdin
            jsr         CLOSE
            pla
@tsay:
            pha
            LDR         r0, tpath
            pla
            jmp         tl_err

@sfail:
            pha
@sname:
            LDR         r0, spath
            pla
            jmp         tl_err

@close:                                                     ; Both closed.  OUT: C, .A: to's CLOSE's
            lda         fdin
            jsr         CLOSE
            lda         fdout
            jmp         CLOSE

.rodata
same:       .byte       SR_DEV, SR_INST, SR_QPATH, SR_QPATH + 1, SR_QPATH + 2, SR_QPATH + 3
SAME_N      = * - same
s_same:     .byte       ": the same file", LF, 0
s_into:     .byte       ": a directory can't go into itself", LF, 0
s_root:     .byte       "/", 0
s_here:     .byte       ".", 0
tl_name:    .byte       "cp", 0
tl_flagset: .byte       "r", 0
tl_usage:   .byte       "cp [-r] from to, or cp [-r] from ... dir", 0

.include "toollib.s"

