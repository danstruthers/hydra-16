; ****************************************************************************
; cat [files] - each file to fd 1 (none: fd 0's bytes), 512 bytes at a time.  A file that can't be opened, or
; read to its end, is said on fd 2 ("cat: name: why"; fd 0's name: fd 0), and cat goes on, to end with code 1.
; A write that fails is said ("cat: write error: why"; not one to a pipe whose reader has gone), and cat ends with
; "write error" (code 1).

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"

            HYX2_PROGRAM "cat", main

.zeropage
arg:        .res        2                                   ; An argument

.bss
buf:        .res        512
fd:         .res        1
at:         .res        2                                   ; A write's: where it is in buf ...
left:       .res        2                                   ;   and what's left of it
code:       .res        1                                   ; Its exit code
msg:        .res        32

.code
main:
            MOVR        arg, r0
            stz         code
            lda         (arg)
            bne         @file
            lda         #0                                  ; None: fd 0
            jsr         copy
            bra         @end

@file:
            lda         (arg)
            beq         @end
            MOVR        r0, arg
            lda         #O_READ
            jsr         OPEN
            bcs         @failed
            sta         fd
            jsr         copy
            lda         fd
            jsr         CLOSE
@next:
            lda         (arg)                               ; The next argument
            beq         :+
            inc         arg
            bne         @next
            inc         arg + 1
            bra         @next
:
            inc         arg
            bne         @file
            inc         arg + 1
            bra         @file

@failed:
            jsr         say
            lda         #1
            sta         code
            bra         @next

@end:
            stz         r0                                  ; (Its code: EXITS, as returning is 0)
            stz         r0 + 1
            lda         code
            jmp         EXITS

; Fd .A to fd 1, to its end
copy:
            sta         fd
@read:
            LDR         r0, buf
            LDR         r1, 512
            lda         fd
            jsr         READ
            bcs         @lost
            sta         left
            stx         left + 1
            ora         left + 1
            bne         :+
            rts
:
            LDR         at, buf
@write:                                                     ; (All of it: a WRITE cut short by an error gives what
            MOVR        r0, at                              ;   it wrote, and the next one the error)
            MOVR        r1, left
            lda         #1
            jsr         WRITE
            bcs         @werr
            sta         r0
            adc         at
            sta         at
            txa
            adc         at + 1
            sta         at + 1
            sec
            lda         left
            sbc         r0
            sta         left
            txa
            eor         #$FF
            adc         left + 1
            sta         left + 1
            ora         left
            beq         @read
            cpx         #0
            bne         @write
            lda         r0
            bne         @write
            lda         #E_IO                               ; (None of it, and no error)
@werr:
            cmp         #E_PIPE                             ; A failed write: said (but to a pipe with no reader
            beq         @quiet                              ;   left), and cat ends
            pha
            LDR         arg, s_werr
            pla
            jsr         say
@quiet:
            LDR         r0, s_werr
            lda         #1
            jmp         EXITS

@lost:                                                      ; A failed read: said, and the file's done with
            pha
            lda         (arg)
            bne         :+
            LDR         arg, s_fd0
:
            pla
            jsr         say
            lda         #1
            sta         code
@done:
            rts

; Error .A on fd 2: "cat: name: why"
say:
            pha
            LDR         r0, s_cat
            jsr         puts2
            MOVR        r0, arg
            jsr         puts2
            LDR         r0, s_colon
            jsr         puts2
            LDR         r0, msg
            pla
            jsr         ERRSTR
            LDR         r0, msg
            jsr         puts2
            LDR         r0, s_nl
; The string at r0 on fd 2
puts2:
            ldy         #0
:
            lda         (r0),Y
            beq         :+
            iny
            bne         :-
:
            sty         r1
            stz         r1 + 1
            lda         #2
            jmp         WRITE

.rodata
s_cat:      .byte       "cat: ", 0
s_colon:    .byte       ": ", 0
s_nl:       .byte       LF, 0
s_werr:     .byte       "write error", 0
s_fd0:      .byte       "fd 0", 0
