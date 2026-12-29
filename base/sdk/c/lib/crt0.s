; ****************************************************************************
; crt0.s - a C program's start and end (cc65; hydra.cfg).  The program is a RAM program: SPAWN's loader reads its
; image (this header, then the rest, from $0800) into its task, clears its BSS, sets its break at HX_TOP, and
; starts it at HX_MAIN with r0 = its arguments (TASK_ARGS: zero-terminated strings, an empty one after the last).
; The header has no name: the loader names the task after its file.  Its RAM: $0800 to __RAMTOP__ (hydra.cfg): the
; program, its BSS, the heap (malloc), and the C stack, down from __RAMTOP__.
;   It ends when main returns, or exit(), _exit() or hy_exits() is called: the destructors (atexit's functions too),
; then EXITS with the exit status: its code (the status's low byte) and a message (hy_exits's, or none), which rc
; keeps ($status) and a waiting task gets (WAIT: hy_wait, system).  Its files are closed by the kernel.
;   A program that uses the C library in the paged ROM has another start, ../clib/crt0.s.

            .export     _exit
            .export     __STARTUP__ : absolute = 1
            .export     __hy_args, __hy_exitmsg
            .import     initlib, donelib, callmain
            .import     __RAMTOP__

            .include    "zeropage.inc"
            .include    "hydra.inc"
            .include    "crthead.inc"

            C_HEADER    __RAMTOP__, start

            .segment    "STARTUP"

start:
            cld
            lda         r0                                  ; Its arguments (TASK_ARGS: mainargs.s makes argc
            sta         __hy_args                           ;   and argv from them)
            lda         r0 + 1
            sta         __hy_args + 1
            ldy         #<__RAMTOP__                        ; The C stack, down from the top of its RAM; or from its
            ldx         #>__RAMTOP__                        ;   arguments, a long list of them there (the kernel's
            cmp         #>TASK_ARGS                         ;   load.s: l_place)
            beq         :+
            ldy         r0
            tax
:
            sty         sp
            stx         sp + 1
            jsr         initlib                             ; The constructors: argc and argv, the current
            jsr         callmain                            ;   directory ...; then main (argc, argv)

; void __fastcall__ _exit (int status) (and exit: cc65's ends here): the destructors, then EXITS with the status's
; low byte and __hy_exitmsg (hy_exits's message; 0: none)
_exit:
            pha
            jsr         donelib
            lda         __hy_exitmsg
            sta         r0
            lda         __hy_exitmsg + 1
            sta         r0 + 1
            pla
            jmp         EXITS

            .data
__hy_args:  .word       0                                   ; (In DATA: set before the constructors run)
__hy_exitmsg: .word     0
