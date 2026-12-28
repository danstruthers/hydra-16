; ****************************************************************************
; signal.s - signal() over the Hydra's notes (Plan 9's): a note handler (NOTIFY, set by a constructor, so with
; signal() in the program) takes each note the task gets, and runs the handler signal() gave its signal (cc65's
; sigtable): the interrupt note (Ctrl-C at its window) is SIGINT, the hangup SIGTERM, a BRK SIGILL.  SIG_DFL: the
; note's default (the task ends, the note's name its status); SIG_IGN: it goes on; a handler: it runs, then the
; task goes on where it was (where the note found it: never in the middle of a system call).  The runtime's zero
; page is kept around the handler, and it has a C stack of its own, so the code the note stopped finds both as it
; left them; and so are errno, _oserror and what a call is given (r0-r3, hyregs.s's), so a handler can make calls:
; hydra.h's (but hy_spawn and hy_exec), read, write.  Not stdio, malloc, nor the numbers: main may be in the middle of
; one.  It's best kept small (a flag set).  Any other note: its default.  (It takes the place of cc65's signal module:
; signal() is the same.)
;   A program that uses the C library in the paged ROM has this one assembled with HY_CLIB (tools/romlib.js): a note may
; come while another library's bank is at $A000 (the numbers', called by XCALL), and the handler's calls are to the C
; library's, so its bank is put there for the handler, and the other put back after it.

            .export     _signal, ___sig_dfl, ___sig_ign
            .constructor initnotes, 20
            .import     sigtable, popax, ___seterrno, __hy_r, ___oserror
            .ifdef      HY_CLIB
            .import     __clib_bank
            .endif

            .include    "zeropage.inc"
            .include    "signal.inc"
            .include    "errno.inc"
            .include    "hydra.inc"

SIGSTACK        = 256           ; A handler's C stack
HYSTATE         = 13            ; hyregs.s's bytes

            .segment    "ONCE"

initnotes:
            lda         #<handler
            sta         r0
            lda         #>handler
            sta         r0 + 1
            jmp         NOTIFY

            .code

; __sigfunc __fastcall__ signal (int sig, __sigfunc func): sig's handler set (a note may come meanwhile: the IRQs
; off for the table's two bytes).  OUT: the old handler, or SIG_ERR (0) and errno EINVAL
_signal:
            sta         ptr1                                ; The handler
            stx         ptr1 + 1
            jsr         popax                               ; The signal
            cpx         #0
            bne         inval
            cmp         #SIGCOUNT
            bcs         inval
            asl
            tax
            sei
            lda         sigtable,X
            pha
            lda         ptr1
            sta         sigtable,X
            lda         sigtable + 1,X
            pha
            lda         ptr1 + 1
            sta         sigtable + 1,X
            cli
            pla
            tax
            pla
___sig_ign:
            rts

inval:
            lda         #<EINVAL
            jsr         ___seterrno                         ; (.A = 0)
            tax
___sig_dfl:
            rts

; The note handler: .A = the note.  OUT: C = 0, the task goes on; C = 1, the note's default
handler:
            ldx         #NOTES - 1                          ; Its signal
:
            cmp         notes,X
            beq         :+
            dex
            bpl         :-
            sec                                             ; (None: the default)
            rts
:
            lda         signals,X
            sta         sig
            asl                                             ; Its handler, signal()'s
            tax
            lda         sigtable,X
            sta         vec
            lda         sigtable + 1,X
            sta         vec + 1
            cmp         #>___sig_dfl
            bne         :+
            lda         vec
            cmp         #<___sig_dfl
            bne         :+
            sec                                             ; (SIG_DFL: the default)
            rts
:
            lda         vec + 1
            cmp         #>___sig_ign
            bne         @call
            lda         vec
            cmp         #<___sig_ign
            bne         @call
            clc                                             ; (SIG_IGN: on)
            rts

@call:
            .ifdef      HY_CLIB
            lda         $01                                 ; The C library's bank at $A000, the one there kept
            pha
            lda         __clib_bank
            sta         $01
            .endif
            ldx         #zpspace - 1                        ; The runtime's zero page kept, and r0 ... (r0-r3 are
:                                                           ;   what's wanted: the one loop) ...
            lda         sp,X
            sta         zpkeep,X
            lda         r0,X
            sta         rkeep,X
            dex
            bpl         :-
            ldx         #HYSTATE - 1                        ;   what a call was being given ...
:
            lda         __hy_r,X
            sta         hykeep,X
            dex
            bpl         :-
            lda         ___errno                            ;   the errors ...
            pha
            lda         ___oserror
            pha
            lda         #<(stack + SIGSTACK)                ;   a C stack of its own ...
            sta         sp
            lda         #>(stack + SIGSTACK)
            sta         sp + 1
            lda         sig                                 ;   the handler (int sig) ...
            ldx         #0
            jsr         go
            pla                                             ;   and all of it as it was
            sta         ___oserror
            pla
            sta         ___errno
            ldx         #HYSTATE - 1
:
            lda         hykeep,X
            sta         __hy_r,X
            dex
            bpl         :-
            ldx         #zpspace - 1
:
            lda         zpkeep,X
            sta         sp,X
            lda         rkeep,X
            sta         r0,X
            dex
            bpl         :-
            .ifdef      HY_CLIB
            pla
            sta         $01
            .endif
            clc
            rts

go:
            jmp         (vec)

            .rodata
notes:      .byte       NOTE_INTERRUPT, NOTE_HANGUP, NOTE_BRK
NOTES           = * - notes
signals:    .byte       SIGINT, SIGTERM, SIGILL

            .bss
vec:        .res        2
sig:        .res        1
zpkeep:     .res        zpspace
rkeep:      .res        zpspace
hykeep:     .res        HYSTATE
stack:      .res        SIGSTACK
