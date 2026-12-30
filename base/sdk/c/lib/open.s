; ****************************************************************************
; open.s - int open (const char* name, int flags, ...), on the Hydra's OPEN, and CREATE for O_CREAT when there's no such
; file yet.  O_RDONLY, O_WRONLY and O_RDWR are the kernel's O_READ, O_WRITE and O_RDWR; O_TRUNC empties the file as it's
; opened; with O_APPEND each write goes at its end (fileio.s: a seek there, then the write); O_EXCL with O_CREAT fails
; if it's there, and leaves it as it is; O_COMPRESS (hydrabase.h: $100) is the kernel's.  (It looks first, with an OPEN:
; CREATE would empty a file that's there.)  A name is relative to the task's current directory unless it starts with / (or
; is a # name: a device's own).  (In assembly: nearly every program has it.)

            .export     _open
            .import     addysp, popax, __hy_append, ___mappederrno, ___directerrno

            .include    "zeropage.inc"
            .include    "errno.inc"
            .include    "hydra.inc"

; fcntl.h's flags (its O_RDONLY, O_WRONLY and O_RDWR, 1 to 3, are the kernel's modes and 1)
CO_WRONLY       = $02
CO_ACCESS       = $03
CO_CREAT        = $10
CO_TRUNC        = $20
CO_APPEND       = $40
CO_EXCL         = $80

            .code

_open:
            dey                                             ; (What's after the two, a mode, off the C stack)
            dey
            dey
            dey
            jsr         addysp
            jsr         popax
            sta         tmp1                                ; The flags
            stx         tmp3                                ; (O_COMPRESS: their high byte)
            jsr         popax
            sta         ptr1                                ; The name
            stx         ptr1 + 1
            lda         tmp1
            and         #CO_ACCESS
            beq         @inval
            dec         a
            sta         tmp2                                ; The kernel's mode
            lda         tmp1
            and         #CO_TRUNC | CO_WRONLY               ; (O_TRUNC: only to write)
            cmp         #CO_TRUNC | CO_WRONLY
            bne         :+
            lda         #O_TRUNC
            tsb         tmp2
:
            lda         tmp3
            beq         :+
            lda         #O_COMPRESS
            tsb         tmp2
:
            jsr         excl                                ; (O_EXCL: .A = 0, O_READ: a look)
            beq         :+
            lda         tmp2
:
            jsr         name
            jsr         OPEN
            bcs         @none
            tax
            jsr         excl
            beq         @exists
@opened:                                                    ; .X = the fd
            lda         tmp1
            and         #CO_APPEND
            sta         __hy_append,X
            beq         @done
            phx                                             ; (At the end from the start, too)
            txa
            ldx         #2
            stz         r0
            stz         r0 + 1
            stz         r1
            stz         r1 + 1
            jsr         SEEK
            plx
@done:
            txa
            ldx         #0
            rts

@exists:
            txa
            jsr         CLOSE
            lda         #EEXIST
            jmp         ___directerrno

@inval:
            lda         #EINVAL
            jmp         ___directerrno

@none:
            cmp         #E_NOENT
            bne         @error
            lda         #CO_CREAT
            bit         tmp1
            beq         @noent
            jsr         name
            lda         tmp2
            ldx         #0
            jsr         CREATE
            bcs         @error
            tax
            bra         @opened

@noent:
            lda         #E_NOENT
@error:
            jmp         ___mappederrno

; .A = 0, Z = 1 if the flags have both O_CREAT and O_EXCL.  Keeps .X
excl:
            lda         tmp1
            and         #CO_CREAT | CO_EXCL
            eor         #CO_CREAT | CO_EXCL
            rts

; r0 = the name.  Keeps .A
name:
            ldx         ptr1
            stx         r0
            ldx         ptr1 + 1
            stx         r0 + 1
            rts
