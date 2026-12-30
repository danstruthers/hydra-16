; ****************************************************************************
; rmtree.s - a directory's tree removed, and nothing but it: rm's (-r) and mv's (a directory moved to another), included
; before toollib.s.  The includer gives rm_path (PATH_MAX + 1 bytes: the name, and tl_pp's path as its tree is walked).
;   rm_stat     rm_path's record: rm_st.  OUT: C = 0; or C = 1, .A = the error
;   rm_own      is the directory rm_path (rm_st) the one its own directory has by that name?  C = 1 (said): no
;   rm_tree     its tree removed, then it: tl_walk with rm_keep, rm_remove and rm_file, on its disk (rm_top) only
;   rm_keep     tl_walk's, an entry met: C = 1 (said): it isn't the tree's (another disk, a mount point)
;   rm_quiet    <> 0: what can't be removed isn't said (rm's -f)

.zeropage
rm_rec:     .res        2                                   ; A record

.bss
rm_st:      .res        SR_SIZE
rm_top:     .res        2                                   ; The tree's disk (its device, its instance)
rm_quiet:   .res        1
rm_fd:      .res        1                                   ; (rm_own's: the directory it's in ...
rm_cut:     .res        1                                   ;   and where its name starts in rm_path)
.ifndef rm_recs
rm_recs:    .res        SR_SIZE * 8                         ; (Its records, some at a time; or the includer's room)
.endif
rm_left:    .res        1

.code
; The directory rm_path's tree removed, then it
rm_tree:
            MOVR        rm_top, rm_st + SR_DEV
            LDR         tl_pp, rm_path
            LDR         tl_vdir, rm_keep                    ; (What's in a directory, then it)
            LDR         tl_vpost, rm_remove
            LDR         tl_vfile, rm_file
            jsr         tl_walk
            jmp         rm_remove

; The path's stat record: st
rm_stat:
            LDR         r0, rm_path
            LDR         r1, rm_st
            jmp         STAT

; An entry met on the way (r0 its record), before what's in it: C = 0, kept for after; C = 1, not the tree's (said)
rm_keep:
            MOVR        rm_rec, r0
            ldy         #SR_DEV                             ; On the tree's disk?  (First: a device's file, /dev's, not
            lda         (rm_rec),Y                          ;   touched, by a STAT)
            cmp         rm_top
            bne         rm_foreign
            iny
            lda         (rm_rec),Y
            cmp         rm_top + 1
            bne         rm_foreign
            jsr         rm_stat
            bcs         @ok                                 ; (Not there now: REMOVE's to say)
            jsr         rm_same
            bne         rm_foreign
@ok:
            clc
            rts

; A file met on the way
rm_file:
            jsr         rm_keep
            bcc         rm_remove
            rts

; Not to be removed: said (-f or not).  OUT: C = 1
rm_foreign:
            LDR         r0, rm_path
            jsr         tl_prefix
            LDR         r0, rm_sforeign
            jsr         tl_puts2
            lda         #1
            sta         tl_code
            sec
            rts

; The path removed (it can't: said, unless -f)
rm_remove:
            LDR         r0, rm_path
            jsr         REMOVE
            bcc         @gone
            tax                                             ; Error .A about it: said, unless -f
            lda         rm_quiet
            bne         @ok
            LDR         r0, rm_path
            txa
            jmp         tl_err
@gone:
            jsr         tl_gone                             ; (-r: the walk's to know)
@ok:
            clc
            rts

; Is st what the record at rec says: the same file of the same device?  OUT: Z = 1 yes
rm_same:
            ldy         #SR_INST
            lda         (rm_rec),Y
            cmp         rm_st + SR_INST
            bne         @done
            dey
            lda         (rm_rec),Y
            cmp         rm_st + SR_DEV
            bne         @done
            ldy         #SR_QPATH + 3
:
            lda         (rm_rec),Y
            cmp         rm_st,Y
            bne         @done
            dey
            cpy         #SR_QPATH - 1
            bne         :-
@done:
            rts

; Is the directory path (st) the one its own directory has by that name?  OUT: C = 0 yes; C = 1 no (said): a disk's
; root, something mounted or bound there, or . or .. (or no name: /)
rm_own:
            ldx         #$FF
:
            inx
            lda         rm_path,X
            bne         :-
@slash:                                                     ; (/s at its end left off)
            dex
            bpl         :+
            LDR         rm_path, '/'                        ; (/ itself)
            jmp         rm_foreign
:
            lda         rm_path,X
            cmp         #'/'
            bne         :+
            stz         rm_path,X
            bra         @slash
:
@back:
            dex                                             ; Its name's start
            bmi         :+
            lda         rm_path,X
            cmp         #'/'
            bne         @back
:
            inx
            stx         rm_cut
            lda         rm_path,X                           ; (. and ..: a place, not a name)
            cmp         #'.'
            bne         @name
            lda         rm_path + 1,X
            beq         @dots
            cmp         #'.'
            bne         @name
            lda         rm_path + 2,X
            bne         @name
@dots:
            LDR         r0, rm_path
            lda         #E_INVAL
            jsr         tl_err
            sec
            rts

@name:
            LDR         r0, rm_sdot                         ; Its directory: . or / or what's before the name
            cpx         #0
            beq         @open
            LDR         r0, rm_sroot
            dex
            beq         @open
            stz         rm_path,X
            LDR         r0, rm_path
@open:
            lda         #O_READ
            jsr         OPEN
            sta         rm_fd
            ldx         rm_cut                              ; (The path whole again; .A and C kept)
            beq         :+
            lda         #'/'
            sta         rm_path - 1,X
:
            bcc         @read
            jmp         rm_foreign                          ; (Its directory can't be read: not known to be its own)
@read:
            LDR         r0, rm_recs
            LDR         r1, SR_SIZE * 8
            lda         rm_fd
            jsr         READ
            bcs         @none
            sta         rm_left                             ; Records: bytes / 64
            txa
            ora         rm_left
            beq         @none
            txa
            lsr         a
            ror         rm_left
            ldx         #5
:
            lsr         a
            ror         rm_left
            dex
            bne         :-
            LDR         rm_rec, rm_recs
@rec:
            ldx         rm_cut                              ; Its name?
            ldy         #0
:
            lda         (rm_rec),Y
            eor         rm_path,X
            beq         @same
            cmp         #$20                                ; (In the other case: /pc's may be, on Windows)
            bne         @other
@same:
            lda         rm_path,X
            inx
            iny
            cmp         #0
            bne         :-
            jsr         rm_same
            clc
            beq         @close
@other:
            clc
            lda         rm_rec
            adc         #SR_SIZE
            sta         rm_rec
            bcc         :+
            inc         rm_rec + 1
:
            dec         rm_left
            bne         @rec
            bra         @read

@none:
            sec
@close:
            php
            lda         rm_fd
            jsr         CLOSE
            plp
            bcc         :+
            jmp         rm_foreign
:
            rts

.rodata
rm_sforeign: .byte      ": another disk, or a mount point: not removed", LF, 0
rm_sroot:   .byte       "/", 0
rm_sdot:    .byte       ".", 0
.code
