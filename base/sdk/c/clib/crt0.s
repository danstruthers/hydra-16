; ****************************************************************************
; crt0.s - the start and the end of a C program that uses the C library in the paged ROM (start.s; hydra-rom.cfg).
; tools/romlib.js puts it in hydra-rom.lib, in place of ../lib/crt0.s, which says what a program is given and how it
; ends.  Here the library's RAM is above the program's: the C stack goes down from __RAMTOP__, and the task's break is
; __HXTOP__.
;   It finds the module clib by its name, puts the module's bank in $01, the task's paged ROM bank register, and leaves it
; there: every call of the library's is a jsr into that bank.  Then the library's start, the constructors of the parts
; that are in the program, main; and at the end those parts' destructors, and the library's end, which ends the task.
;   A ROM with no clib, or one with fewer entries than the program was linked with, can't run it: it says so (stderr,
; and its exit message), and its exit code is 1.

            .export     _exit
            .export     __STARTUP__ : absolute = 1
            .import     _main, __clib_condes
            .import     __CLIB_COUNT__                      ; (The entries the program was linked with: romlib.js's)
            .import     __RAMTOP__, __HXTOP__, __STACKSIZE__
            .import     __CONSTRUCTOR_TABLE__, __CONSTRUCTOR_COUNT__, __DESTRUCTOR_TABLE__, __DESTRUCTOR_COUNT__

            .include    "zeropage.inc"
            .include    "hydra.inc"
            .include    "crthead.inc"

            C_HEADER    __HXTOP__, start

CLIB_START      = $A030                                     ; The table's head (start.s)
CLIB_END        = $A033
CLIB_ENTRIES    = $A036

ENTRY           = __RAMTOP__                                ; A module directory's entry (in the library's RAM: it
                                                            ;   isn't the library's yet)
            .segment    "STARTUP"

start:
            cld
            lda         r0                                  ; Its arguments, kept
            pha
            lda         r0 + 1
            pha
            ldy         #<__RAMTOP__                        ; The C stack, down from the top of its RAM; or from its
            ldx         #>__RAMTOP__                        ;   arguments, a long list of them there (the kernel's
            cmp         #>TASK_ARGS                         ;   load.s: l_place)
            beq         :+
            cmp         #>__RAMTOP__ + 1                    ; (Above it: at __HXTOP__, a program's that has no room
            bcs         :+                                  ;   for them under its stack)
            ldy         r0
            tax
:
            sty         sp
            stx         sp + 1
            lda         #<ENTRY                             ; (MODINFO's buffer)
            sta         r0
            lda         #>ENTRY
            sta         r0 + 1
            stz         tmp1
@find:                                                      ; The library: the module of its name
            lda         tmp1
            jsr         MODINFO
            bcs         older
            inc         tmp1
            ldx         #NAME_SIZE - 1
@name:
            lda         ENTRY + ME_NAME,X
            cmp         name,X
            bne         @find
            dex
            bpl         @name
            lda         ENTRY + ME_BANK
            sta         $01
            lda         CLIB_ENTRIES                        ; As many entries as the program's has, or more?
            cmp         #<__CLIB_COUNT__
            lda         CLIB_ENTRIES + 1
            sbc         #>__CLIB_COUNT__
            bcc         older
            ldx         #GIVEN_SIZE - 1                     ; What it's given (start.s): r1-r3 ...
:
            lda         given,X
            sta         r1,X
            dex
            bpl         :-
            pla                                             ;   and r0, the arguments
            sta         r0 + 1
            pla
            sta         r0
            jsr         CLIB_START                          ; (argc and argv are on the C stack after it)
            lda         #<__CONSTRUCTOR_TABLE__
            ldx         #>__CONSTRUCTOR_TABLE__
            ldy         #<(__CONSTRUCTOR_COUNT__ * 2)
            jsr         __clib_condes
            ldy         #4                                  ; (main's arguments' bytes)
            jsr         _main

; void __fastcall__ _exit (int status) (and exit): the program's destructors, then the library's end
_exit:
            pha
            lda         #<__DESTRUCTOR_TABLE__
            ldx         #>__DESTRUCTOR_TABLE__
            ldy         #<(__DESTRUCTOR_COUNT__ * 2)
            jsr         __clib_condes
            pla
            jmp         CLIB_END

older:                                                      ; No such library: said, and its exit message
            lda         #<message
            sta         r0
            lda         #>message
            sta         r0 + 1
            lda         #MESSAGE_SIZE
            sta         r1
            stz         r1 + 1
            lda         #2
            jsr         WRITE
            stz         message + MESSAGE_SIZE - 1          ; (The LF: a zero after the exit message)
            lda         #<message
            sta         r0
            lda         #>message
            sta         r0 + 1
            lda         #1
            jmp         EXITS

name:       .byte       "clib", 0
NAME_SIZE       = * - name
given:      .word       __BSS_RUN__ + __BSS_SIZE__          ; r1: where its heap starts
            .word       __STACKSIZE__                       ; r2: its C stack's size
            .word       _exit                               ; r3: how it ends
GIVEN_SIZE      = * - given
message:    .byte       "needs a newer ROM's C library", $0A
MESSAGE_SIZE    = * - message
            .assert     MESSAGE_SIZE <= 32, error, "crt0.s: an exit message is 31 characters at most"
            .assert     r2 = r1 + 2 && r3 = r2 + 2, error, "crt0.s: r1-r3 in a row"
