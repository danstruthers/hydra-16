; ****************************************************************************
; A file that takes another's name, and its place: a rename onto a file that's there (write.s's HFS_WSTAT finds it), which the record
; asks for with WSTAT_REPLACE in its SR_QTYPE (sed -i, mv, edit).  In hfs.s, but in the storage driver's first bank: the second's full.
;   The record says which file that is, as STAT of its name gave it: its qid (SR_QPATH) and its disk (SR_DEV, SR_INST).  In a union the
; name may find a file that's in another directory than the new one, and this directory have none of the name, or another: E_EXIST, and
; nothing's changed.
;
; The new one gets the name first, and then the old one goes as a removed file does: its entry, then its clusters.  So the power can go
; at any moment, and what the name finds is the old file or the new, whole: with both entries in one block that's one write (the
; metadata buffer's); else there are two of the name between the two writes, and neither is lost.  A walk finds the first of them; the
; next file to take the name takes the place of any that a walk finds before it.

.segment "CODE"

; The name in HFS_STAT is a file's already, at HFS_NLOC (HFS_PTR -> its entry, in the block cache); HFS_FP = their directory's entry;
; .A = their disk's name (SR_INST's).
; OUT: C = 0: the request's file (HFS_FID) has the name, and that one's gone; or C = 1, .A = E_EXIST (the record doesn't ask for that, or
; for another file's place), E_ISDIR (one's a directory), E_BUSY (the one that's there is open), E_INVAL (a new length too), or a card error
HFS_ONTO:
            cmp         HFS_STAT + SR_INST
            bne         @exist
            lda         HFS_STAT + SR_DEV
            cmp         #'f'
            bne         @exist
            lda         HFS_STAT + SR_QTYPE
            cmp         #WSTAT_REPLACE
            bne         @exist
            ldx         #3
            ldy         #HFS_E_QID + 3
:
            lda         (HFS_PTR),Y
            cmp         HFS_STAT + SR_QPATH,X
            bne         @exist
            dey
            dex
            bpl         :-
            bra         @asked

@exist:
            lda         #E_EXIST
            sec
            rts

@asked:
            jsr         HFS_ONTO_NOTE
            bit         HFS_NEWE + HFS_E_MODE
            bmi         @dir
            lda         HFS_STAT + SR_LENGTH
            and         HFS_STAT + SR_LENGTH + 1
            and         HFS_STAT + SR_LENGTH + 2
            and         HFS_STAT + SR_LENGTH + 3
            inc
            bne         @length
            jsr         HFS_ONTO_AT
            ldx         #0
            FAR2        HFS_SLOT_FIND
            bcc         @busy
            FAR2        HFS_FID_CHECK                       ; The new one: where it is, for its directory's index
            ldy         #HFS_E_MODE
            lda         (HFS_FP),Y
            bmi         @dir
            ldx         #4
:
            lda         HFS_LOC,X
            sta         HFS_NLOC,X
            dex
            bpl         :-
            LOAD_ADDR   HFS_ENT, HFS_FP                     ; (The directory's, still)
            FAR2        HFS_NAMED                           ; Its name
            bcc         HFS_ONTO_GONE
            rts

@dir:
            lda         #E_ISDIR
            sec
            rts

@length:
            lda         #E_INVAL
            sec
            rts

@busy:
            lda         #E_BUSY
            sec
            rts

; The one noted goes, as if walked to (its directory the one that HFS_FID's file is in), and then any that the name still finds before
; that file.  OUT: C = 0; or C = 1, .A = error
HFS_ONTO_GONE:
            ldx         HFS_FID
            lda         HFS_H_PIDX,X
            sta         HFS_STK + 4
            txa
            asl
            asl
            tax
            ldy         #0
:
            lda         HFS_H_PBLK,X
            sta         HFS_STK,Y
            inx
            iny
            cpy         #4
            bne         :-
            lda         #1
            sta         HFS_DEPTH
            jsr         HFS_ONTO_AT
            ldy         #HFS_ENTRY_SIZE - 1                 ; (Not read again: that would write the new one's block first)
:
            lda         HFS_NEWE,Y
            sta         HFS_ENT,Y
            dey
            bpl         :-
            LOAD_ADDR   HFS_ENT, HFS_FP
            FAR2        HFS_REMOVE_AT                       ; (It leaves the directory's entry at HFS_FP, HFS_LOC)
            bcs         @done
            stz         HFS_ELEM                            ; What the name finds: the new one?
            lda         #HFS_SCAN_NAME
            sta         HFS_SCAN
            FAR2        HFS_DIR_SCAN
            bcs         @done
            FAR2        HFS_FID_CHECK
            ldx         #4
:
            lda         HFS_LOC,X
            cmp         HFS_NLOC,X
            bne         @another
            dex
            bpl         :-
            clc

@done:
            rts

@another:                                                   ; (Another before it, left as the power went once: that too)
            jsr         HFS_ONTO_NOTE
            jmp         HFS_ONTO_GONE

; The entry that a scan found noted: HFS_NEWE = it, HFS_DLOC = its place.  Modifies: .A, .X, .Y
HFS_ONTO_NOTE:
            ldy         #HFS_ENTRY_SIZE - 1
:
            lda         (HFS_PTR),Y
            sta         HFS_NEWE,Y
            dey
            bpl         :-
            ldx         #4
:
            lda         HFS_NLOC,X
            sta         HFS_DLOC,X
            dex
            bpl         :-
            rts

; HFS_LOC = the noted one's place.  Modifies: .A, .X
HFS_ONTO_AT:
            ldx         #4
:
            lda         HFS_DLOC,X
            sta         HFS_LOC,X
            dex
            bpl         :-
            rts
