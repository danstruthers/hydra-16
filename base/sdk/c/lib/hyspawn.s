; ****************************************************************************
; hyspawn.s - hydra.h's calls that start programs, SPAWN and EXEC; apart from hy_wait (hychild.c) and hydra.c's, for they
; write stdio's buffers out first (so a program that only, say, takes semaphores doesn't take in stdio):
;   int __fastcall__ hy_spawn (const char* path, char* const* argv, unsigned char flags)
;   int __fastcall__ hy_exec (const char* path, char* const* argv)
; The arguments SPAWN takes, each with its 0 and an empty one after them, are made of argv's (argv[0], the name, left
; out) on the C stack if they're HY_ARGS_MAX bytes or fewer (a program with no heap to spare has room for those), else in
; memory of malloc's, HY_ARGS_LONG bytes at most; given back after the call.  A failed call returns -1 (errno and _oserror
; set; ERANGE for too long a list, ENOMEM for no memory for it).

            .export     _hy_spawn, _hy_exec
            .import     popax, subysp, addysp, _malloc, _free, _fflush, ___mappederrno, ___directerrno

            .include    "zeropage.inc"
            .include    "errno.inc"
            .include    "hydra.inc"

            .bss
argv:       .res        2
path:       .res        2
list:       .res        2
stacked:    .res        1                                   ; The list's bytes on the C stack (0: it's malloc's)
flags:      .res        1

            .code

_hy_spawn:
            and         #<~SPAWN_FDMAP                      ; (Its fds: this one's 0, 1 and 2)
            sta         flags
            jsr         popax
            jsr         start
            bcs         failed
            lda         flags
            jsr         SPAWN
            php                                             ; (Its task, or the error)
            jsr         finish
            plp
            bcs         error
            ldx         #0
            rts

_hy_exec:
            jsr         start
            bcs         failed
            jsr         EXEC                                ; (Back only if it failed)
            jsr         finish
error:
            jmp         ___mappederrno
failed:
            jmp         ___directerrno

; The list's memory given back.  Keeps .A
finish:
            pha
            ldy         stacked
            beq         :+
            jsr         addysp
            pla
            rts

:
            lda         list
            ldx         list + 1
            jsr         _free
            pla
            rts

; argv in .A/.X, the path on the C stack: the list made, stdio's buffers written.  OUT: C = 0, r0 the path, r1 the list;
; or C = 1, .A = the error (errno's)
start:
            sta         argv
            stx         argv + 1
            jsr         popax
            sta         path
            stx         path + 1
            stz         list + 1                            ; Its length ...
            jsr         strings
            lda         #ERANGE
            bcs         @done
            stz         stacked
            lda         ptr4
            ldx         ptr4 + 1
            bne         @heap
            cmp         #ARGS_MAX + 1
            bcs         @heap
            sta         stacked
            tay
            jsr         subysp
            lda         sp
            ldx         sp + 1
            bra         @have

@heap:
            jsr         _malloc
@have:
            sta         list
            stx         list + 1
            cpx         #1                                  ; (C = 1 for NULL, below)
            lda         #ENOMEM
            bcc         @none
            jsr         strings                             ;   and it
            lda         #0                                  ; (All of stdio's)
            tax
            jsr         _fflush
            lda         path
            sta         r0
            lda         path + 1
            sta         r0 + 1
            lda         list
            sta         r1
            lda         list + 1
            sta         r1 + 1
            clc
            rts

@none:
            sec
@done:
            rts

; argv's strings after the first, each with its 0, and a 0 after them: into list, if there's one; ptr4 their length.  OUT:
; C = 1: longer than HY_ARGS_LONG.  Modifies ptr1-ptr4
strings:
            stz         ptr4
            stz         ptr4 + 1
            lda         list
            sta         ptr3
            lda         list + 1
            sta         ptr3 + 1
            lda         argv                                ; ptr1: argv's next
            sta         ptr1
            lda         argv + 1
            sta         ptr1 + 1
            ora         ptr1                                ; (None at all: NULL, or its first NULL)
            beq         @end
            ldy         #1
            lda         (ptr1)
            ora         (ptr1),Y
            beq         @end
@string:
            clc
            lda         ptr1
            adc         #2
            sta         ptr1
            bcc         :+
            inc         ptr1 + 1
:
            lda         (ptr1)
            sta         ptr2
            ldy         #1
            lda         (ptr1),Y
            sta         ptr2 + 1
            ora         ptr2
            beq         @end
@char:
            lda         (ptr2)
            jsr         put
            bcs         @done
            inc         ptr2
            bne         :+
            inc         ptr2 + 1
:
            cmp         #0
            bne         @char
            bra         @string

@done:
            rts

@end:
            lda         #0
put:                                                        ; .A one more of the list.  Keeps it
            ldx         list + 1
            beq         :+
            sta         (ptr3)
:
            inc         ptr3
            bne         :+
            inc         ptr3 + 1
:
            inc         ptr4
            bne         :+
            inc         ptr4 + 1
:
            ldx         ptr4                                ; ptr4 past ARGS_LONG?
            cpx         #<(ARGS_LONG + 1)
            tax
            lda         ptr4 + 1
            sbc         #>(ARGS_LONG + 1)
            txa
            rts
