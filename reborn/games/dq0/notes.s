; ****************************************************************************
; notes.s - the UI's note handler (the kernel's NOTIFY: a note the task gets, Plan 9's): Ctrl-C at its window
; (NOTE_INTERRUPT) sets main.c's quit, and the game goes on to its end as a quit; any other note its default (the
; task ends).  As the C library's signal () with a SIGINT handler that set quit did, without its module: its C stack
; of 256 bytes and its zero page kept for a C handler, some 450 bytes of the main RAM, for a flag set (fix5's, the
; UI's headroom).
; ****************************************************************************

            .setcpu     "65C02"
            .export     _notes_on
            .import     _quit

            .include    "hydra.inc"

            .code

; void notes_on (void): the handler set (the start's, main.c's)
_notes_on:
            lda         #<handler
            sta         r0
            lda         #>handler
            sta         r0 + 1
            jmp         NOTIFY

; The note handler: .A = the note.  OUT: C = 0, the task goes on; C = 1, the note's default
handler:
            cmp         #NOTE_INTERRUPT
            bne         @dfl
            lda         #1
            sta         _quit
            clc
            rts
@dfl:
            sec
            rts
