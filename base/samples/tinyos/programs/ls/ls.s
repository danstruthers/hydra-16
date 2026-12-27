; ****************************************************************************
; ls [folder] - the names in a folder (none given: /), a line each, a / after a folder's.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"

            HYX2_PROGRAM "ls", main

.zeropage
rec:        .res        2                                   ; An entry: its stat record
left:       .res        2                                   ;   and how many are left

.code
main:
            jsr         tl_start
            lda         (tl_arg)
            bne         :+
            LDR         tl_arg, s_root
:
            MOVR        r0, tl_arg
            jsr         tl_readdir                          ; The folder read whole: r0 = its records, .A/.X how many
            bcs         @failed
            sta         left
            stx         left + 1
            MOVR        rec, r0
@entry:
            lda         left
            ora         left + 1
            beq         @end
            MOVR        r0, rec                             ; Its name (SR_NAME: a record's start)
            jsr         tl_puts
            ldy         #SR_QTYPE
            lda         (rec),Y
            and         #QT_DIR
            beq         :+
            lda         #'/'
            jsr         tl_putc
:
            jsr         tl_nl
            clc
            lda         rec
            adc         #SR_SIZE
            sta         rec
            bcc         :+
            inc         rec + 1
:
            lda         left
            bne         :+
            dec         left + 1
:
            dec         left
            bra         @entry

@failed:
            tax                                             ; "ls: FOLDER: why"
            MOVR        r0, tl_arg
            txa
            jsr         tl_err
@end:
            jmp         tl_end

.rodata
s_root:     .byte       "/", 0
tl_name:    .byte       "ls", 0
tl_flagset: .byte       0
tl_usage:   .byte       "ls [folder]", 0

.include "toollib.s"
