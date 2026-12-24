; ****************************************************************************
; t_long - a test server whose every name is there (a boot driver), for t_path: the device #L.  It keeps the last
; name it was asked for (opened, created or removed), whole, as it came:
;   /last       a file: that name's bytes (reading it doesn't change the name)
;   /...d       a directory (any name that ends with d; it reads as empty), and /
;   anything else, a file: it reads as nothing

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "srvlib.inc"

            HYX2_DRIVER "t_long", init, srv_serve, 0, 0, HF_BOOT

FID_LAST        = 1                                         ; /last's fid; every other file's is 0

.bss
kept:       .res        256                                 ; The last name, and its length
keptlen:    .res        1

.code
init:
            stz         keptlen
            stz         kept
            lda         #'L'
            jmp         SRV_REGISTER                        ; (Its error is init's)

; Every request (.A)
h_any:
            cmp         #R_OPEN
            beq         @name
            cmp         #R_CREATE
            beq         @name
            cmp         #R_REMOVE
            beq         @name
            cmp         #R_READ
            beq         @read
            cmp         #R_STAT
            beq         @stat
@ok:                                                        ; (A clunk, a dup, a write of nothing)
            clc
            rts

@name:
            ldx         #4                                  ; "last" and its 0
:
            lda         TASK_PATH,X
            cmp         s_last,X
            bne         @keep
            dex
            bpl         :-
            lda         #FID_LAST
            sta         TASK_INBOX + RQ_FID
            stz         TASK_INBOX + RQ_PERM                ; (QT_FILE)
            bra         @ok

@keep:
            ldx         #0
:
            lda         TASK_PATH,X
            sta         kept,X
            beq         :+
            inx
            bne         :-
:
            stx         keptlen
            stz         TASK_INBOX + RQ_FID
            ldy         #QT_DIR                             ; / and /...d: directories
            cpx         #0
            beq         :+
            lda         kept - 1,X
            cmp         #'d'
            beq         :+
            ldy         #QT_FILE
:
            sty         TASK_INBOX + RQ_PERM
            cpx         TASK_INBOX + RQ_NAMELEN             ; (The length that came with it is its own)
            beq         @ok
            lda         #E_IO
            sec
            rts

@read:
            stz         r2
            stz         r2 + 1
            lda         TASK_INBOX + RQ_FID
            cmp         #FID_LAST
            bne         :+
            lda         TASK_INBOX + RQ_OFFSET              ; (At the start: all of it)
            bne         :+
            lda         keptlen
            sta         r2
:
            LDR         r0, kept
            jsr         srv_toclient
            clc
            rts

@stat:
            LDR         r0, kept                            ; (Its name's first characters, and no more)
            LDR         r2, 16
            jsr         srv_toclient
            clc
            rts

.rodata
srv_tree:
            SRV_ENTRY   s_root,  $FF, SK_RAW,  h_any,     SM_READ | SM_WRITE, 0
            .word       0
s_root:     .byte       "/", 0
s_last:     .byte       "last", 0

.include "srvlib.s"
