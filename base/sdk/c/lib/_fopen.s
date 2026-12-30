; ****************************************************************************
; _fopen.s - FILE* __fastcall__ _fopen (const char* name, const char* mode, FILE* f): name opened, f its file (fopen's and
; freopen's).  The mode is cc65's, r, w or a, then + and b; and z: open's O_COMPRESS (hydrabase.h).  (It takes the place of
; cc65's.)

            .export     __fopen
            .import     _open, incsp4, return0

            .include    "zeropage.inc"
            .include    "errno.inc"
            .include    "fcntl.inc"
            .include    "_file.inc"

            .code

__fopen:
            sta         file
            stx         file + 1
            ldy         #1                                  ; The mode
            lda         (c_sp),Y
            sta         ptr1 + 1
            dey
            lda         (c_sp),Y
            sta         ptr1
            sty         tmp1                                ; (open's flags' high byte: O_COMPRESS)
            lda         (ptr1),Y
            ldx         #O_RDONLY
            cmp         #'r'
            beq         @more
            ldx         #O_WRONLY | O_CREAT | O_TRUNC
            cmp         #'w'
            beq         @more
            ldx         #O_WRONLY | O_CREAT | O_APPEND
            cmp         #'a'
            bne         @inval
@more:
            iny
            lda         (ptr1),Y
            beq         @flags
            cmp         #'b'
            beq         @more
            cmp         #'z'
            bne         :+
            lda         #1
            sta         tmp1
            bra         @more
:
            cmp         #'+'
            bne         @inval
            txa
            ora         #O_RDWR
            tax
            bra         @more

@inval:
            lda         #EINVAL
            jsr         ___seterrno                         ; (.A = 0)
            tax
            jmp         incsp4

@flags:                                                     ; In the mode's place: open's arguments
            txa
            sta         (c_sp)
            lda         tmp1
            ldy         #1
            sta         (c_sp),Y
            ldy         #4
            jsr         _open
            cpx         #$FF
            bne         :+
            jmp         return0
:
            ldy         file                                ; Its fd, and open
            sty         ptr1
            ldy         file + 1
            sty         ptr1 + 1
            ldy         #_FILE::f_fd
            sta         (ptr1),Y
            lda         #_FOPEN
            ldy         #_FILE::f_flags
            sta         (ptr1),Y
            lda         ptr1
            ldx         ptr1 + 1
            rts

            .bss
file:       .res        2
