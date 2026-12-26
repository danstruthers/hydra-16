; ****************************************************************************
; t_child - a program the tests start, to do one thing, named by its arguments: a letter, then a hex byte (hh):
;   "e" c       end with code c (a character) and its arguments as the message
;   "s" hh      spin (no yields) for hh ticks, then end with code 0
;   "S" hh      spin on TICKS alone (no yields, its time mostly in the kernel) for hh ticks, then end with code 0
;   "y" hh      yield hh times, then end with code 0
;   "k"         end with code = the tick count's low byte when it started
;   "p"         pause until woken (WAKE), then end with code "p"
;   "o"         start "t_child e9" and end at once with code "o" (leaving an orphan)
;   "c" hh      call task E's serve entry (the test driver, t_drv): op 3, sleep hh ticks; end with its .A
;   "g" hh      attach to shared segment hh, and end with the byte at its first bank's $8000 ($EE: no segment)
;   "n"         a note handler that keeps the note and goes on; PAUSE; end with the note it kept
;   "d"         a note handler that asks for the default (C = 1); then pause, for ever
;   "t"         note init (task 1) with note 20; then pause, for ever
;   "b"         a BRK
;   "r"         open #T/wait (t_srv) and read 3 bytes: end with the first ($E0 + the error, if one)
;   "w"         write "W" to fd 1: end with code 0 ($E0 + the error, if one)
;   "i"         read a byte from fd 0: end with it ($EF: the end of the input; $E0 + the error, if one)
;   "h"         open /hello (its namespace's): end with code 0 ($E0 + the error, if one)
;   "m"         bind #T/sub at / (in place), then open /inner: end with code 0 ($E0 + the error, if one)
;   "j"         claim console window 1's notes ("group" to #c1/consctl), then as "i"
;   "f"         create /ram/mark (its namespace's): end with code 0 ($E0 + the error, if one)
;   "v"         its environment's x: end with its first byte ($EE: none), after setting x to "C" (its own copy)
;   "x"         EXEC #m/nosuch (it must fail: E_NOENT, and this goes on), then EXEC t_child "eZ": the new program
;               ends with code "Z", message "eZ" (if an EXEC goes wrong: $E1, or $E0 + EXEC's error)
;   "X"         EXEC t_child "w": the new program writes "W" to fd 1, this one's
;   "q"         a note handler (keep), then EXEC t_child "p": the new program pauses with no handler (a note's
;               default ends it)
;   "l"         a note handler, in which a kill comes, then a TICKS: it's to end there (else: code 1)
;   "a" hh      ALARM hh ticks, with no handler; then spin, for ever
;   "A" hh      ALARM hh ticks, then EXEC t_child "s14": the new program ends with code 0, if the alarm's gone
;   anything else: end with code $EE

.include "hydra.inc"
.include "hw.inc"
.include "hyx2.inc"
.include "macros.inc"

            HYX2_PROGRAM "t_child", main

.zeropage
args:       .res        2
param:      .res        1
start:      .res        2
kept:       .res        1                                   ; ("n": the note its handler kept)
buf:        .res        4                                   ; ("r": what it read)

.code
main:
            MOVR        args, r0
            ldy         #1                                  ; The hex byte after the letter, if any
            jsr         hex
            sta         param
            lda         (args)                              ; The letter: its routine
            ldx         #OPS - 1
:
            cmp         ops,X
            beq         :+
            dex
            bpl         :-
            lda         #$EE
            bra         end
:
            txa
            asl
            tax
            jmp         (op_vec,X)

; Each ends with .A = its code (end), or ends itself
op_e:
            MOVR        r0, args
            ldy         #1
            lda         (args),Y
            jmp         EXITS

op_s:
            jsr         TICKS
            sta         start
:
            ldx         #40                                 ; (Mostly in its own code, TICKS a moment in each
:
            dex                                             ;   round: a tick that comes in TICKS's IRQs-off
            bne         :-                             ;   time is taken just after it, in the kernel, and a
            jsr         TICKS                               ;   note waits for a switch that finds the task in its
            sec                                             ;   own code: 2026-11-21, a round of TICKS alone let
            sbc         start                               ;   every tick land there, so a kill waited 37 ticks)
            cmp         param
            bcc         :--
            lda         #0
            bra         end

op_ss:
            jsr         TICKS
            sta         start
:
            jsr         TICKS                               ; (TICKS alone: a tick that comes in its IRQs-off time is
            sec                                             ;   taken just after it, in the kernel: a note there taken
            sbc         start                               ;   as the call returns, sched.s's K_SCHED_NOTED)
            cmp         param
            bcc         :-
            lda         #0
            bra         end

op_y:
            lda         param
            beq         end
            jsr         YIELD
            dec         param
            bra         op_y

op_k:
            jsr         TICKS
            bra         end

op_p:
            jsr         PAUSE
            lda         #'p'
            bra         end

op_o:
            LDR         r0, s_child
            LDR         r1, s_e9
            lda         #0
            jsr         SPAWN
            lda         #'o'
            bra         end

op_c:
            lda         #3
            ldx         param
            ldy         #$0E
            jsr         DBG_SCALL
end:
            stz         r0
            stz         r0 + 1
            jmp         EXITS

op_g:
            lda         param
            jsr         SEG_ATTACH
            bcs         :+
            lda         param
            ldx         #0
            jsr         SEG_MAP
            bcs         :+
            sta         U_REGISTER
            stx         RAM_BANK
            lda         BANK_WINDOW
            bra         end
:
            lda         #$EE
            bra         end

op_n:
            stz         kept
            LDR         r0, keep
            jsr         NOTIFY
            jsr         PAUSE                               ; (A note: the handler, then back here)
            lda         kept
            bra         end

op_d:
            LDR         r0, refuse
            jsr         NOTIFY
            bra         forever

op_t:
            lda         #1
            ldx         #20
            jsr         NOTE
forever:
            jsr         PAUSE
            bra         forever

op_b:
            brk                                             ; (sys: brk: the end, 133)
            .byte       0
            lda         #$EE
            bra         end

op_r:
            LDR         r0, s_wait
            lda         #O_READ
            jsr         OPEN
            bcs         @err
            sta         param                               ; (The fd)
            LDR         r0, buf
            LDR         r1, 3
            lda         param
            jsr         READ
            bcs         @err
            lda         buf
            jmp         end

@err:
            ora         #$E0
            jmp         end

op_j:
            LDR         r0, s_c1ctl
            lda         #O_WRITE
            jsr         OPEN
            bcs         @err
            sta         param
            LDR         r0, s_group
            LDR         r1, 5
            lda         param
            jsr         WRITE
            bcs         @err
            lda         param
            jsr         CLOSE
            bra         op_i

@err:
            ora         #$E0
            jmp         end

op_i:
            LDR         r0, buf
            LDR         r1, 1
            lda         #0
            jsr         READ
            bcs         @err
            cmp         #0
            beq         @eof
            lda         buf
            jmp         end

@eof:
            lda         #$EF
            jmp         end

@err:
            ora         #$E0
            jmp         end

op_h:
            LDR         r0, s_hello
open:
            lda         #O_READ
            jsr         OPEN
            bcs         :+
            lda         #0
            jmp         end
:
            ora         #$E0
            jmp         end

; Create /ram/mark
op_f:
            LDR         r0, s_mark
            lda         #O_WRITE
            ldx         #0
            jsr         CREATE
            bcs         :+
            jsr         CLOSE
            lda         #0
            jmp         end
:
            ora         #$E0
            jmp         end

op_m:
            LDR         r0, s_tsub
            LDR         r1, s_root
            lda         #MREPL
            jsr         BIND
            bcs         :-
            LDR         r0, s_inner
            bra         open

op_w:
            LDR         r0, s_w
            LDR         r1, 1
            lda         #1
            jsr         WRITE
            bcs         :+
            lda         #0
            jmp         end
:
            ora         #$E0
            jmp         end

; Note handlers: keep the note and go on, or ask for the default
keep:
            sta         kept
            clc
            rts

refuse:
            sec
            rts

; .A = the hex byte at (args),Y (two digits), or 0
hex:
            jsr         @digit
            bcs         @none
            asl
            asl
            asl
            asl
            sta         param
            iny
            jsr         @digit
            bcs         @none
            ora         param
            rts

@none:
            lda         #0
            rts

@digit:                                                     ; C = 0 and .A = a digit's value, or C = 1
            lda         (args),Y
            sec
            sbc         #'0'
            cmp         #10
            bcc         @ok
            sbc         #'a' - '0' - 10                     ; (Lower case, C = 1)
            cmp         #10
            bcc         @bad
            cmp         #16
            bcs         @bad
@ok:
            clc
            rts

@bad:
            sec
            rts

op_v:
            LDR         r0, s_x
            LDR         r1, buf
            LDR         r2, 1
            stz         r3
            stz         r3 + 1
            lda         #$FF
            jsr         ENV_GET
            bcs         @none
            cmp         #0
            beq         @none
            lda         buf
            pha
            LDR         r0, s_x                             ; x = "C", in its own copy
            LDR         r1, s_cc
            LDR         r2, 1
            stz         r3
            stz         r3 + 1
            lda         #$FF
            jsr         ENV_PUT
            pla
            jmp         end

@none:
            lda         #$EE
            jmp         end

op_x:
            LDR         r0, s_nosuch                        ; Not there: E_NOENT, and on
            stz         r1
            stz         r1 + 1
            jsr         EXEC
            bcc         @wrong
            cmp         #E_NOENT
            bne         @wrong
            LDR         r1, s_ez
            bra         exec_child

@wrong:
            lda         #$E1
            jmp         end

op_xx:
            LDR         r1, s_wonly
            bra         exec_child

op_q:
            LDR         r0, keep
            jsr         NOTIFY
            LDR         r1, s_ponly
            bra         exec_child

op_l:
            LDR         r0, killed
            jsr         NOTIFY
            jsr         GETPID
            ldx         #17
            jsr         NOTE
            lda         #$EE
            jmp         end

killed:
            jsr         GETPID
            ldx         #NOTE_KILL
            sei                                             ; (No switch: TICKS alone can take it)
            jsr         NOTE_POST
            cli
            jsr         TICKS
            lda         #1
            jmp         end

op_a:
            lda         param
            ldx         #0
            jsr         ALARM
:
            bra         :-

op_aa:
            lda         param
            ldx         #0
            jsr         ALARM
            LDR         r1, s_s14
; EXEC t_child, its arguments r1 (doesn't come back; if it does, end with $E0 + the error)
exec_child:
            LDR         r0, s_child
            jsr         EXEC
            ora         #$E0
            jmp         end

.rodata
ops:        .byte       "esykpocgndtbrwihmjfvxXqaAlS"
OPS         = * - ops
op_vec:     .word       op_e, op_s, op_y, op_k, op_p, op_o, op_c, op_g, op_n, op_d, op_t, op_b, op_r, op_w, op_i
            .word       op_h, op_m, op_j, op_f, op_v, op_x, op_xx, op_q, op_a, op_aa, op_l, op_ss
s_x:        .byte       "x", 0
s_cc:       .byte       "C"
s_c1ctl:    .byte       "#c1/consctl", 0
s_group:    .byte       "group"
s_hello:    .byte       "/hello", 0
s_mark:     .byte       "/ram/mark", 0
s_inner:    .byte       "/inner", 0
s_tsub:     .byte       "#T/sub", 0
s_root:     .byte       "/", 0
s_child:    .byte       "#m/t_child", 0
s_e9:       .byte       "e9", 0, 0
s_wait:     .byte       "#T/wait", 0
s_w:        .byte       "W"
s_nosuch:   .byte       "#m/nosuch", 0
s_ez:       .byte       "eZ", 0, 0
s_wonly:    .byte       "w", 0, 0
s_ponly:    .byte       "p", 0, 0
s_s14:      .byte       "s14", 0, 0
