; ****************************************************************************
; rm [-rf] name ... - each file removed (REMOVE), or empty directory.  -r: a directory's tree first, depth first
; (toollib's tl_walk); -f: quiet about what can't be removed.  What can't be removed is said ("rm: name: why"), and
; rm ends with code 1.
; -r keeps to the tree it's given: a disk's root (/, /ram, /sd/0) or a place something's mounted or bound on isn't
; removed, nor anything in it, given or met on the way (rm -r * in / would else empty every card and RAM disk); it's
; said, with -f too, and rm ends with code 1.  An entry's one of those if what its name opens (STAT) isn't what the
; directory it's in says it is (its record: the device, the instance, the file), or, for the ones met, isn't on the
; disk of the tree.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
TL_DEPTH        = 18                                        ; -r: as deep as a HydraFS tree can be, and its disk's root
.include "toollib.inc"

            HYX2_PROGRAM "rm", main

F_R             = $01           ; -r
F_F             = $02           ; -f

.bss
path:       .res        PATH_MAX + 1                        ; What's being removed
st:         .res        SR_SIZE
top:        .res        2                                   ; -r: the tree's disk (its device, its instance)
fd:         .res        1                                   ; (own's: the directory it's in ...
cut:        .res        1                                   ;   and where its name starts in path)
recs:       .res        SR_SIZE * 8                         ; (Its records, some at a time)
left:       .res        1

.zeropage
rec:        .res        2                                   ; A record

.code
main:
            jsr         tl_start
            LDR         tl_pp, path
            LDR         tl_vdir, keep                       ; (-r: what's in a directory, then it)
            LDR         tl_vpost, remove
            LDR         tl_vfile, file
@arg:
            lda         (tl_arg)
            beq         @end
            ldy         #$FF                                ; Its path
:
            iny
            lda         (tl_arg),Y
            sta         path,Y
            beq         :+
            cpy         #PATH_MAX
            bcc         :-
            MOVR        r0, tl_arg
            lda         #E_NAMETOOLONG
            jsr         tl_err
            bra         @next

:
            lda         tl_flags                            ; -r, and a directory: its tree first
            and         #F_R
            beq         @one
            jsr         stat
            bcs         @one
            lda         st + SR_QTYPE
            and         #QT_DIR
            beq         @one
            jsr         own                                 ; (Not a disk's root, nor what's mounted there)
            bcs         @next
            MOVR        top, st + SR_DEV
            jsr         tl_walk
@one:
            jsr         remove
@next:
            jsr         tl_next
            bra         @arg

@end:
            jmp         tl_end

; The path's stat record: st
stat:
            LDR         r0, path
            LDR         r1, st
            jmp         STAT

; An entry met on the way (r0 its record), before what's in it: C = 0, kept for after; C = 1, not the tree's (said)
keep:
            MOVR        rec, r0
            ldy         #SR_DEV                             ; On the tree's disk?  (First: a device's file, /dev's, not
            lda         (rec),Y                             ;   touched, by a STAT)
            cmp         top
            bne         foreign
            iny
            lda         (rec),Y
            cmp         top + 1
            bne         foreign
            jsr         stat
            bcs         @ok                                 ; (Not there now: REMOVE's to say)
            jsr         same
            bne         foreign
@ok:
            clc
            rts

; A file met on the way
file:
            jsr         keep
            bcc         remove
            rts

; Not to be removed: said (-f or not).  OUT: C = 1
foreign:
            LDR         r0, path
            jsr         tl_prefix
            LDR         r0, s_foreign
            jsr         tl_puts2
            lda         #1
            sta         tl_code
            sec
            rts

; The path removed (it can't: said, unless -f)
remove:
            LDR         r0, path
            jsr         REMOVE
            bcc         @gone
            tax                                             ; Error .A about it: said, unless -f
            lda         tl_flags
            and         #F_F
            bne         @ok
            LDR         r0, path
            txa
            jmp         tl_err
@gone:
            jsr         tl_gone                             ; (-r: the walk's to know)
@ok:
            clc
            rts

; Is st what the record at rec says: the same file of the same device?  OUT: Z = 1 yes
same:
            ldy         #SR_INST
            lda         (rec),Y
            cmp         st + SR_INST
            bne         @done
            dey
            lda         (rec),Y
            cmp         st + SR_DEV
            bne         @done
            ldy         #SR_QPATH + 3
:
            lda         (rec),Y
            cmp         st,Y
            bne         @done
            dey
            cpy         #SR_QPATH - 1
            bne         :-
@done:
            rts

; Is the directory path (st) the one its own directory has by that name?  OUT: C = 0 yes; C = 1 no (said): a disk's
; root, something mounted or bound there, or . or .. (or no name: /)
own:
            ldx         #$FF
:
            inx
            lda         path,X
            bne         :-
@slash:                                                     ; (/s at its end left off)
            dex
            bpl         :+
            LDR         path, '/'                           ; (/ itself)
            jmp         foreign
:
            lda         path,X
            cmp         #'/'
            bne         :+
            stz         path,X
            bra         @slash
:
@back:
            dex                                             ; Its name's start
            bmi         :+
            lda         path,X
            cmp         #'/'
            bne         @back
:
            inx
            stx         cut
            lda         path,X                              ; (. and ..: a place, not a name)
            cmp         #'.'
            bne         @name
            lda         path + 1,X
            beq         @dots
            cmp         #'.'
            bne         @name
            lda         path + 2,X
            bne         @name
@dots:
            LDR         r0, path
            lda         #E_INVAL
            jsr         tl_err
            sec
            rts

@name:
            LDR         r0, s_dot                           ; Its directory: . or / or what's before the name
            cpx         #0
            beq         @open
            LDR         r0, s_root
            dex
            beq         @open
            stz         path,X
            LDR         r0, path
@open:
            lda         #O_READ
            jsr         OPEN
            sta         fd
            ldx         cut                                 ; (The path whole again; .A and C kept)
            beq         :+
            lda         #'/'
            sta         path - 1,X
:
            bcc         @read
            jmp         foreign                             ; (Its directory can't be read: not known to be its own)
@read:
            LDR         r0, recs
            LDR         r1, SR_SIZE * 8
            lda         fd
            jsr         READ
            bcs         @none
            sta         left                                ; Records: bytes / 64
            txa
            ora         left
            beq         @none
            txa
            lsr         a
            ror         left
            ldx         #5
:
            lsr         a
            ror         left
            dex
            bne         :-
            LDR         rec, recs
@rec:
            ldx         cut                                 ; Its name?
            ldy         #0
:
            lda         (rec),Y
            eor         path,X
            beq         @same
            cmp         #$20                                ; (In the other case: /pc's may be, on Windows)
            bne         @other
@same:
            lda         path,X
            inx
            iny
            cmp         #0
            bne         :-
            jsr         same
            clc
            beq         @close
@other:
            clc
            lda         rec
            adc         #SR_SIZE
            sta         rec
            bcc         :+
            inc         rec + 1
:
            dec         left
            bne         @rec
            bra         @read

@none:
            sec
@close:
            php
            lda         fd
            jsr         CLOSE
            plp
            bcc         :+
            jmp         foreign
:
            rts

.rodata
tl_name:    .byte       "rm", 0
tl_flagset: .byte       "rf", 0
tl_usage:   .byte       "rm [-rf] name ...", 0
s_foreign:  .byte       ": another disk, or a mount point: not removed", LF, 0
s_root:     .byte       "/", 0
s_dot:      .byte       ".", 0

.include "toollib.s"
