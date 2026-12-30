; ****************************************************************************
; copytree.s - a file copied, or a directory's tree: cp's, and mv's (to another directory), included before toollib.s.
; The names: spath and tpath (from and to, whole paths of PATH_MAX characters at most).
;   put         the string at r0 into the path buffer at r1.  OUT: C = 1 if it's too long
;   copy        the file spath, its record at r0, copied to tpath, and cp_did = 1: what can't be is said (tl_code 1)
;   cp_tree     the directory spath, its record st, and all that's in it to tpath (made, if it isn't there)
; What the includer may set: cp_newer <> 0: a file there that's as new, and as long, is left as it is; cp_ask: one there is
; asked about; cp_tell: each file's names said; cp_fmode, cp_dmode + 1: CREATE's mode, a file's and a directory's (cp_init: as usual)

.bss
spath:      .res        PATH_MAX + 1                        ; What's copied (the tree walked) ...
tpath:      .res        PATH_MAX + 1                        ;   and where to
tplen:      .res        TL_DEPTH + 1                        ; (tpath's length before each directory's name)
st:         .res        SR_SIZE                             ; From's record ...
st2:        .res        SR_SIZE                             ;   and to's
std:        .res        SR_SIZE                             ; The directory a tree's copied to
fdin:       .res        1
fdout:      .res        1
cp_newer:   .res        1
cp_ask:     .res        1
cp_tell:    .res        1
cp_did:     .res        1
cp_fmode:   .res        1
cp_dmode:   .res        2                                   ; (The open mode, then the file's)
cp_line:    .res        16                                  ; (cp_question's answer)
buf:        .res        512

.code
; The modes: as usual
cp_init:
            stz         cp_fmode
            lda         #O_READ
            sta         cp_dmode
            lda         #DM_DIR
            sta         cp_dmode + 1
            rts

; The directory spath (its record st) and what's in it, to tpath.  OUT: tl_code 1 if something wasn't (said)
cp_tree:
            jsr         cp_top
            bcs         cp_none
            LDR         tl_vdir, dir
            LDR         tl_vpost, post
            LDR         tl_vfile, file
; What's in it alone, tl_walk's routines set (dir, post and file, or the includer's, that go on to them)
cp_walk:
            LDR         tl_pp, spath
            stz         tl_depth
            jmp         tl_walk

; Its first part: the directory tpath made.  OUT: C = 1: it can't be (said)
cp_top:
            jsr         inside                              ; (Not into itself)
            bcs         @into
            jsr         mkdir
            bcs         cp_none
            LDR         r0, tpath
            LDR         r1, std
            jsr         STAT
            clc
            rts
@into:
            LDR         r0, tpath
            jsr         into
cp_none:
            rts

; -v: the names said, if they're to be
cp_say:
            lda         cp_tell
            beq         @done
            LDR         r0, spath
            jsr         tl_puts
            LDR         r0, s_arrow
            jsr         tl_puts
            LDR         r0, tpath
            jsr         tl_puts
            jsr         tl_nl
@done:
            rts

; "replace tpath? " asked at the console (/dev/cons).  OUT: C = 0 yes (an answer starting with y); C = 1 no, or no console
cp_question:
            jsr         tl_flush
            LDR         r0, s_cons
            lda         #O_RDWR
            jsr         OPEN
            bcs         @done
            sta         fdout
            LDR         r0, s_replace
            jsr         @write
            LDR         r0, tpath
            jsr         @write
            LDR         r0, s_query
            jsr         @write
            LDR         r0, cp_line
            stz         cp_line
            LDR         r1, 15
            lda         fdout
            jsr         READ
            bcs         @end
            tax
            beq         @end
            lda         cp_line - 1,X
            cmp         #LF
            beq         @end
            bra         @rest
@end:
            lda         fdout
            jsr         CLOSE
            lda         cp_line
            and         #$DF
            cmp         #'Y'
            clc
            beq         @done
            sec
@done:
            rts
@rest:                                                      ; (The rest of a long line)
            LDR         r0, buf
            LDR         r1, 255
            lda         fdout
            jsr         READ
            bcs         @end
            tax
            beq         @end
            lda         buf - 1,X
            cmp         #LF
            bne         @rest
            bra         @end
@write:
            ldy         #$FF
:
            iny
            lda         (r0),Y
            bne         :-
            sty         r1
            stz         r1 + 1
            lda         fdout
            jmp         WRITE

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
            lda         cp_dmode
            ldx         cp_dmode + 1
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
            bcc         @there
            LDR         r0, tpath
            jsr         tl_prefix
            LDR         r0, s_same
            jsr         tl_puts2
            lda         #1
            sta         tl_code
            rts

@there:                                                     ; One there already
            lda         cp_newer                            ; -u: only if it's older, or its length another
            beq         @ask
            ldy         #SR_LENGTH + 3
:
            lda         (tl_q),Y
            cmp         st2,Y
            bne         @ask
            dey
            cpy         #SR_LENGTH - 1
            bne         :-
            ldy         #SR_MTIME                           ; (C = 0: it's older than from)
            ldx         #4
            sec
:
            lda         st2,Y
            sbc         (tl_q),Y
            iny
            dex
            bne         :-
            bcc         @ask
            rts
@ask:
            lda         cp_ask                              ; -i: asked
            beq         @open
            jsr         cp_question
            bcc         @open
            rts

@open:
            jsr         cp_say
            LDR         r0, spath
            lda         #O_READ
            jsr         OPEN
            bcs         @sfail
            sta         fdin
            LDR         r0, tpath
            lda         #O_WRITE
            ldx         cp_fmode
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
            lda         #1
            sta         cp_did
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
s_arrow:    .byte       " -> ", 0
s_cons:     .byte       "/dev/cons", 0
s_replace:  .byte       "replace ", 0
s_query:    .byte       "? ", 0
.code
