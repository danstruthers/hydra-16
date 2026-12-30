; ****************************************************************************
; help - a screen for somebody new: where files are, the commands to start with, and how to find the rest (man).

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"

            HYX2_PROGRAM "help", main

.zeropage
text:       .res        2

.code
main:
            jsr         tl_start
            lda         (tl_arg)                            ; (No names: they're man's)
            beq         :+
            jmp         tl_badusage
:
            LDR         text, s_text
@char:
            lda         (text)
            beq         @end
            jsr         tl_putc
            inc         text
            bne         @char
            inc         text + 1
            bra         @char
@end:
            jmp         tl_end

.rodata
s_text:
            .byte       "Type a command, then Enter.  Some to start with:", LF, LF
            .byte       "  ls              the files here          cd /sd/0        go to the SD card", LF
            .byte       "  more NAME       read a file             pwd             where am I?", LF
            .byte       "  edit NAME       write or change one     cp FROM TO      copy a file", LF
            .byte       "  mkdir NAME      make a folder           mv FROM TO      move or rename one", LF
            .byte       "  rm NAME         delete a file (it's gone for good)", LF
            .byte       "  date            the date and time       df              the disks' free space", LF, LF
            .byte       "Finding the rest:", LF, LF
            .byte       "  man             every command, a line each", LF
            .byte       "  man ls          all about one of them", LF
            .byte       "  man -k disk     those that have to do with a word", LF, LF
            .byte       "Your files are kept on the SD card, /sd/0; /ram is emptied when the power goes.", LF
            .byte       "Up and Down bring back lines typed before.  Ctrl-C stops a command.", LF, 0
tl_name:    .byte       "help", 0
tl_flagset: .byte       0
tl_usage:   .byte       "help  (about one command: man NAME)", 0

.include "toollib.s"
