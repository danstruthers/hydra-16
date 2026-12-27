; ****************************************************************************
; mainargs.s - argc and argv (a constructor), from the program's arguments (crt0.s: __hy_args, its task's
; TASK_ARGS: zero-terminated strings, an empty one after the last, as rc gives them, each word one) and its name
; (argv[0]: its task's, TASKINFO's).  argv[argc] is NULL.  argv is on the C stack, below main's own: as long as the
; arguments are many, however many they are.

            .constructor initmainargs, 24
            .import     __argc, __argv, __hy_args, decsp2, decsp4

            .include    "zeropage.inc"
            .include    "hydra.inc"

            .segment    "ONCE"

initmainargs:
            jsr         decsp4                              ; Room for argv: argv[0] and the NULL ...
            jsr         first
@room:
            beq         @fill
            jsr         decsp2                              ;   and each argument
            jsr         next
            bra         @room

@fill:
            lda         sp
            sta         ptr2
            sta         __argv
            lda         sp + 1
            sta         ptr2 + 1
            sta         __argv + 1
            jsr         GETPID                              ; argv[0]: its name (its task's)
            pha
            lda         #<info
            sta         r0
            lda         #>info
            sta         r0 + 1
            pla
            jsr         TASKINFO
            bcc         :+
            stz         info + TI_NAME
:
            lda         #<(info + TI_NAME)
            ldx         #>(info + TI_NAME)
            jsr         put
            jsr         first                               ; The rest: each string, till the empty one
@arg:
            beq         @done
            lda         ptr1
            ldx         ptr1 + 1
            jsr         put
            jsr         next
            bra         @arg

@done:
            tax                                             ; argv[argc] = NULL (.A = 0)
            bra         store

; .A/.X the next of argv (at ptr2), and argc one more
put:
            inc         __argc
            bne         store
            inc         __argc + 1
store:
            sta         (ptr2)
            ldy         #1
            txa
            sta         (ptr2),Y
            lda         ptr2
            clc
            adc         #2
            sta         ptr2
            bcc         :+
            inc         ptr2 + 1
:
            rts

; ptr1 = the first argument; or, next, the one after it.  OUT: Z = 1, .A = 0 if there's none (the empty string)
first:
            lda         __hy_args
            sta         ptr1
            lda         __hy_args + 1
            sta         ptr1 + 1
            bra         look

next:
            lda         (ptr1)                              ; (Past it and its 0)
            inc         ptr1
            bne         :+
            inc         ptr1 + 1
:
            tax
            bne         next
look:
            lda         (ptr1)
            rts

            .bss
info:       .res        TI_SIZE
