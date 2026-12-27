; ****************************************************************************
; put file word ... - the words, a line, written to the file (made, if it isn't there): put /dev/counter/ctl add 5.
; tinyos's shell has no > of its own, so this is how a line gets into a file, or a command to a driver.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"

            HYX2_PROGRAM "put", main

.code
main:
            jsr         tl_start
            lda         (tl_arg)
            bne         :+
            jmp         tl_badusage
:
            MOVR        r0, tl_arg                          ; The file ...
            lda         #O_WRITE | O_TRUNC
            jsr         OPEN
            bcc         @open
            MOVR        r0, tl_arg                          ;   or a new one
            lda         #O_WRITE
            ldx         #0
            jsr         CREATE
            bcs         @failed
@open:
            ldx         #1                                  ; It's fd 1 from here: the library's output
            jsr         DUP2
            bra         @next

@word:
            MOVR        r0, tl_arg
            jsr         tl_puts
            jsr         tl_next
            beq         @end
            jsr         tl_space
            bra         @word

@next:
            jsr         tl_next
            bne         @word
@end:
            jsr         tl_nl
            jmp         tl_end                              ; (The line written, in one piece)

@failed:
            tax                                             ; "put: FILE: why"
            MOVR        r0, tl_arg
            txa
            jsr         tl_err
            jmp         tl_end

.rodata
tl_name:    .byte       "put", 0
tl_flagset: .byte       0
tl_usage:   .byte       "put file word ...", 0

.include "toollib.s"
