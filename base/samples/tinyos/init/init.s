; ****************************************************************************
; init - tinyos's init, and its shell (docs/09-programming/your-own-os.md walks through it): the program the kernel
; starts as the boot ends, in task 1, with no fds and an empty namespace.  It opens the console, builds the namespace, then
; for ever reads a line and runs the program it names, the line's other words its arguments:
;   $ ls /dev
;   $ put /dev/counter/ctl add 5
;   $ cat /dev/counter/count
;   5
; A name alone is /bin's (the ROM disk's programs, then the ROM's program modules); one with a / in it is a path, so
; /sd/0/NAME is a program on the SD card.  A name that can't be run is said, and a program that ends with a message.
; Ctrl-C ends the program running, and not init.

.include "hydra.inc"                                        ; The calls and the constants
.include "hyx2.inc"                                         ; A module's header
.include "macros.inc"                                       ; LDR, PRINT

            HYX2_PROGRAM "init", main

LINE_MAX        = 127                                       ; A line's characters, at most

.zeropage
row:        .res        2                                   ; The namespace's table: the row at hand
child:      .res        1                                   ; The program's task

.bss
line:       .res        LINE_MAX + 1                        ; The line, as typed
words:      .res        LINE_MAX + 2                        ;   its words, each with a 0 after it, then an empty one
path:       .res        LINE_MAX + 6                        ; The program's path
msg:        .res        32                                  ; An error's text, or a program's last words

.code
main:
            LDR         r0, s_cons                          ; Fds 0, 1 and 2: the console (the first free each time)
            lda         #O_RDWR
            jsr         OPEN
            lda         #0
            jsr         DUP
            lda         #0
            jsr         DUP
            LDR         r0, s_consctl                       ; Its notes (Ctrl-C) to this note group: init's, and the
            lda         #O_WRITE                            ;   programs' it starts
            jsr         OPEN
            LDR         r0, s_group
            LDR         r1, 5
            lda         #3                                  ; (The fd it got)
            jsr         WRITE
            lda         #3
            jsr         CLOSE
            LDR         r0, notes
            jsr         NOTIFY

; The namespace: each row of ns bound (one that can't be is left out: no harm done)
            LDR         row, ns
@bind:
            ldy         #3                                  ; r0 = the device, r1 = the place
:
            lda         (row),Y
            sta         r0,Y
            dey
            bpl         :-
            lda         r0 + 1                              ; (The end: a row of 0)
            beq         @bound
            ldy         #4                                  ; .A = how
            lda         (row),Y
            jsr         BIND
            clc
            lda         row
            adc         #5
            sta         row
            bcc         @bind
            inc         row + 1
            bra         @bind

@bound:
            PRINT       s_hello

; ---- The shell: a line, its words, its program run
prompt:
            PRINT       "$ "
            LDR         r0, line
            LDR         r1, LINE_MAX
            lda         #0
            jsr         READ                                ; A line, edited by the console: its Enter is an LF
            bcc         :+
            PRINT       s_lf                                ; (Ctrl-C: E_INTR)
            bra         prompt
:
            tax
            stz         line,X

; The line's words into words
            ldx         #0                                  ; (.X: the line's next character; .Y: where it goes)
            ldy         #0
@space:
            lda         line,X
            beq         @split
            inx
            cmp         #' ' + 1                            ; (A space, or anything below: between words)
            bcc         @space
@letter:
            sta         words,Y
            iny
            lda         line,X
            beq         @word
            inx
            cmp         #' ' + 1
            bcs         @letter
@word:
            lda         #0
            sta         words,Y
            iny
            bra         @space

@split:
            sta         words,Y                             ; (.A = 0: the empty one)
            lda         words
            beq         prompt                              ; (No words)

; The program's path: the first word if it has a / in it, else /bin/ and the word
            ldx         #0
:
            lda         words,X
            beq         @name
            inx
            cmp         #'/'
            bne         :-
            ldy         #0
            bra         @copy

@name:
            ldy         #4
:
            lda         s_bin,Y
            sta         path,Y
            dey
            bpl         :-
            ldy         #5
@copy:
            ldx         #0
:
            lda         words,X
            sta         path,Y
            iny
            inx
            cmp         #0
            bne         :-

; It's started, in a task of its own, with the words after the first; and waited for
            txa                                             ; r1 = words + .X: past the first word's 0
            clc
            adc         #<words
            sta         r1
            lda         #>words
            adc         #0
            sta         r1 + 1
            LDR         r0, path
            lda         #0
            jsr         SPAWN
            bcs         @failed
            sta         child
@wait:
            LDR         r0, msg
            lda         child
            jsr         WAIT
            bcs         @wait                               ; (Ctrl-C comes to init as well: E_INTR, and on it waits)
            txa                                             ; Its exit code: 0, and there's nothing to say
            beq         @done
            lda         msg                                 ; (Nor with no message: it has said why itself)
            beq         @done
            bra         @say

@failed:
            sta         child                               ; It couldn't be started: the error's text
            LDR         r0, msg
            lda         child
            jsr         ERRSTR
@say:
            PRINT       words                               ; "NAME: why"
            PRINT       ": "
            PRINT       msg
            PRINT       s_lf
@done:
            jmp         prompt

; Its note handler: init goes on, whatever the note (C = 1 would be the note's default: to end)
notes:
            clc
            rts

; ---- What it's made of
.rodata
s_hello:    .byte       LF, "tinyos: a name runs /bin's program of that name; ls /bin lists them", LF
s_lf:       .byte       LF, 0
s_cons:     .byte       "#c/cons", 0
s_consctl:  .byte       "#c/consctl", 0
s_group:    .byte       "group"
s_bin:      .byte       "/bin/"

; The namespace, a row each: the device, or a folder of it; its place; and how: MREPL (in place of what's there) or
; MAFTER (with it, after it)
.macro AT       device, place, how
.local          s_device, s_place
            .word       s_device, s_place
            .byte       how
.pushseg
.code                                                       ; (Its strings, out of the table's way)
s_device:   .byte       device, 0
s_place:    .byte       place, 0
.popseg
.endmacro

ns:
            AT          "#/", "/", MREPL                    ; The root: an empty folder for each place below
            AT          "#c", "/dev", MAFTER                ; cons consctl ser serctl: the console (ser)
            AT          "#n", "/dev", MAFTER                ; null zero kmesg
            AT          "#t", "/dev", MAFTER                ; ticks
            AT          "#k", "/dev/counter", MREPL         ; count ctl: this system's own driver (counter)
            AT          "#m", "/dev/mod", MREPL             ; The ROM's modules
            AT          "#e", "/env", MREPL                 ; The environment
            AT          "#p", "/proc", MREPL                ; The tasks
            AT          "#f", "/sd", MREPL                  ; The SD cards' files: /sd/0 ... (storage)
            AT          "#fx", "/rom", MREPL                ; The ROM disk's
            AT          "#fx/bin", "/bin", MREPL            ; The programs: the ROM disk's ...
            AT          "#m/bin", "/bin", MAFTER            ;   then the ROM's program modules
            .word       0, 0
