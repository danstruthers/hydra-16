; ****************************************************************************
; mv [-iv] from to; mv [-iv] from ... dir - each file or directory moved to to, or, if the last name is a directory, into
; it by its own name.  In its own directory (to's has the same device, instance and qid) it's renamed (WSTAT: its new
; name, nothing else; a file there by that name goes as this one gets it, WSTAT_REPLACE: with the power cut, it's the one or
; the other).  To another, it's copied, a directory with all that's in
; it (lib/copytree.s), and then removed (lib/rmtree.s), once all of it has been copied: if some can't be, it stays.  A
; directory marked compressed stays so; a file is, or isn't, as the directory it goes to is.  A directory isn't moved
; onto something that's there already (E_EXIST), nor one with another disk's bound in its tree, nor a disk's root.  -i: a
; file there already is asked about.  -v: the names said.  What can't be moved
; is said ("mv: name: why"), and mv ends with code 1.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
TL_DEPTH        = 18                                        ; (As deep as a HydraFS tree can be, and its disk's root)
.include "toollib.inc"

            HYX2_PROGRAM "mv", main

F_I             = $01           ; -i
F_V             = $02           ; -v

.zeropage
dst:        .res        2                                   ; The last name

.bss
dpath:      .res        PATH_MAX + 1                        ; A directory a name is in
sd:         .res        SR_SIZE                             ; From's directory's record ...
td:         .res        SR_SIZE                             ;   and to's
code:       .res        1                                   ; (tl_code as it was)
todir:      .res        1                                   ; <> 0: the last name is a directory
several:    .res        1                                   ; The names given, the last too
next:       .res        2                                   ; The name after this one
onto:       .res        1                                   ; A rename's SR_QTYPE: WSTAT_REPLACE, or $FF

.include "../../lib/copytree.s"
rm_path         = spath
rm_recs         = buf                                       ; (Never both at once)
.include "../../lib/rmtree.s"

.code
main:
            jsr         tl_start
            tax
            and         #F_I
            sta         cp_ask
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
            lda         tl_arg                              ; (The next one: found before trim shortens this one)
            pha
            lda         tl_arg + 1
            pha
            jsr         tl_next
            MOVR        next, tl_arg
            pla
            sta         tl_arg + 1
            pla
            sta         tl_arg
            jsr         one
            bcc         :+
            tax                                             ; (0: said already)
            beq         :+
            pha
            MOVR        r0, tl_arg
            pla
            jsr         tl_err
:
            MOVR        tl_arg, next
            bra         @arg

@end:
            jmp         tl_end

; The name at tl_arg moved.  OUT: C = 0; or C = 1, .A = the error (about it; 0: one about to, said)
one:
            jsr         trim
            jsr         where
            bcc         :+
            rts

:
            LDR         r0, sd                              ; The directories: the same one?
            LDR         r1, td
            jsr         same_rec
            beq         :+
            jmp         other
:
            LDR         r0, tpath                           ; The same: a file there by its new name?
            LDR         r1, st2
            jsr         STAT
            bcs         @rename
            LDR         r0, st
            LDR         r1, st2
            jsr         same_rec
            bne         :+                                  ; (Itself: as it is)
            clc
            rts

:
            lda         st2 + SR_QTYPE
            and         #QT_DIR
            beq         :+
            lda         #E_ISDIR
            sec
            rts

:
            lda         cp_ask                              ; (-i: asked)
            beq         :+
            jsr         cp_question
            bcc         :+
            jmp         @no
:
            lda         st + SR_QTYPE                       ; A file takes its place ...
            and         #QT_DIR
            bne         @first
            lda         #WSTAT_REPLACE
            bra         @named
@first:                                                     ;   and for a directory, or a server that can't, it goes first
            LDR         r0, tpath
            jsr         REMOVE
            bcs         @to
@rename:
            lda         #$FF
@named:
            sta         onto
            ldx         #SR_DEV - 1                         ; Its new name, nothing else (and which file it replaces: the
:                                                           ;   qid and the disk that STAT gave)
            cpx         #SR_MODE
            bcs         :+
            cpx         #SR_QPATH
            bcs         :++
:
            lda         #$FF
            sta         st2,X
:
            dex
            bpl         :---
            lda         onto
            sta         st2 + SR_QTYPE
            LDR         r0, tpath
            jsr         tl_base
            ldy         #$FF
:
            iny
            cpy         #SR_QTYPE - SR_NAME                 ; (Longer than a record's room for it?)
            lda         #E_NAMETOOLONG
            bcs         @to
            lda         (r0),Y
            sta         st2 + SR_NAME,Y
            bne         :-
            MOVR        r0, tl_arg
            LDR         r1, st2
            jsr         WSTAT
            bcs         @not
            jsr         cp_say
            clc
@done:
            rts

@not:
            ldx         onto
            bmi         @done
            cmp         #E_EXIST
            beq         @first
@to:                                                        ; (An error about to: said here)
            pha
            LDR         r0, tpath
            pla
            jsr         tl_err
@no:
            lda         #0
            sec
            rts

; To another directory: copied, then removed.  OUT: as one's
other:
            lda         tl_code                             ; (tl_code: this one's alone, for now)
            sta         code
            stz         tl_code
            lda         st + SR_QTYPE
            and         #QT_DIR
            bne         @dir
            stz         cp_did
            LDR         r0, st                              ; A file: compressed if the directory it goes to is
            jsr         copy
            lda         cp_did                              ; (It can't be, or -i's answer was no: it stays)
            beq         @done
            LDR         r0, spath
            jsr         REMOVE
            bcc         @done
            jsr         about
@done:
            lda         tl_code
            ora         code
            sta         tl_code
            lda         #0
            sec
            rts

@dir:                                                       ; A directory: not a disk's root, nor what's mounted there
            jsr         rm_stat
            jsr         rm_own
            bcc         :+
            jmp         @done
:
            LDR         r0, tpath                           ; Onto something there: no
            LDR         r1, st2
            jsr         STAT
            bcs         :+
            LDR         r0, tpath
            lda         #E_EXIST
            jsr         tl_err
            bra         @out
:
            MOVR        rm_top, st + SR_DEV
            lda         st + SR_MODE + 1
            jsr         dmode
            jsr         cp_top
            bcs         @out
            LDR         tl_vdir, mdir
            LDR         tl_vpost, post
            LDR         tl_vfile, mfile
            jsr         cp_walk
            lda         tl_code
            bne         @kept
            jsr         rm_stat                             ; All of it's there now: this one removed
            bcs         @out
            jsr         rm_tree
            lda         tl_code
            bne         @out
            jsr         cp_say
            bra         @out
@kept:
            LDR         r0, spath
            jsr         tl_prefix
            LDR         r0, s_kept
            jsr         tl_puts2
@out:
            jmp         @done

; Error .A about spath, said
about:
            pha
            LDR         r0, spath
            pla
            jmp         tl_err

; A directory's CREATE mode, from its record's (.A, its high byte): marked compressed, or not
dmode:
            and         #DM_COMPRESS
            ora         #DM_DIR
            sta         cp_dmode + 1
            rts

; tl_walk's, as a directory's copied: what isn't the tree's own said, and so it isn't moved; the rest copytree.s's
mdir:
            jsr         rm_keep
            bcs         @done
            ldy         #SR_MODE + 1
            lda         (rm_rec),Y
            jsr         dmode
            MOVR        r0, rm_rec
            jmp         dir
@done:
            rts

mfile:
            jsr         rm_keep
            bcs         @done
            MOVR        r0, rm_rec
            jmp         file
@done:
            rts

; The name at tl_arg without /s at its end (/ itself as it is)
trim:
            ldy         #$FF
:
            iny
            lda         (tl_arg),Y
            bne         :-
:
            dey
            beq         @done
            bmi         @done
            lda         (tl_arg),Y
            cmp         #'/'
            bne         @done
            lda         #0
            sta         (tl_arg),Y
            bra         :-
@done:
            rts

; The name at tl_arg: its record (st), where it goes (tpath), and the directories both are in (sd, td).  OUT:
; C = 0; or C = 1, .A = the error
where:
            MOVR        r0, tl_arg                          ; (spath: it, for a copy)
            LDR         r1, spath
            jsr         put
            bcs         @long
            MOVR        r0, tl_arg
            LDR         r1, st
            jsr         STAT
            bcs         @done
            MOVR        r0, dst                             ; Where to: dst, or dst/its name
            LDR         r1, tpath
            jsr         put
            bcs         @long
            lda         todir
            beq         :+
            LDR         tl_pp, tpath
            MOVR        r0, tl_arg
            jsr         tl_base
            jsr         tl_pcat
            bcs         @done
:
            MOVR        r0, tl_arg
            LDR         r1, sd
            jsr         dirstat
            bcs         @done
            LDR         r0, tpath
            LDR         r1, td
            jmp         dirstat

@long:
            lda         #E_NAMETOOLONG
@done:
            rts

; The stat record of the directory the name at r0 is in, into r1's buffer.  OUT: C = 0; or C = 1, .A
dirstat:
            phx
            lda         r1
            pha
            lda         r1 + 1
            pha
            LDR         r1, dpath
            jsr         put
            pla
            sta         r1 + 1
            pla
            sta         r1
            plx
            bcs         @long
            ldy         #0                                  ; Its last /
            ldx         #$FF
:
            lda         dpath,Y
            beq         :++
            cmp         #'/'
            bne         :+
            tya
            tax
:
            iny
            bra         :--
:
            cpx         #$FF
            bne         :+
            lda         #'.'                                ; (None: .)
            sta         dpath
            ldx         #1
            bra         @cut

:
            cpx         #0                                  ; (The first: /)
            bne         @cut
            inx
@cut:
            stz         dpath,X
            LDR         r0, dpath
            jmp         STAT

@long:
            lda         #E_NAMETOOLONG
            rts

; The records at r0 and r1 for the same file (their device, instance, qid)?  OUT: Z = 1 if so
same_rec:
            ldx         #0
:
            ldy         fields,X
            lda         (r0),Y
            cmp         (r1),Y
            bne         @done
            inx
            cpx         #FIELDS_N
            bne         :-
@done:
            rts

.rodata
fields:     .byte       SR_DEV, SR_INST, SR_QPATH, SR_QPATH + 1, SR_QPATH + 2, SR_QPATH + 3
FIELDS_N    = * - fields
s_kept:     .byte       ": not moved: some of it can't be copied", LF, 0
tl_name:    .byte       "mv", 0
tl_flagset: .byte       "iv", 0
tl_usage:   .byte       "mv [-iv] from to, or mv [-iv] from ... dir", 0

.include "toollib.s"
