; ****************************************************************************
; date [-n | trim [N]] - the clock: as /dev/time has it ("2026-10-03 15:04:05"), or (-n) in seconds since
; 2000-01-01.  The time is set by writing /dev/time (echo 2026-10-03 15:04:05 >/dev/time); /dev/rtc says if there's a
; time chip.  date trim: the time chip's rate correction (an MCP7940N's OSCTRIM), about a part in a million a step (0.09
; seconds a day), -127 to 127: more than 0 for a clock that loses time, less for one that gains.  date trim N sets it;
; its cell keeps it.
;   The chip is reached as /dev/i2c/6f, a register at the file's offset (the bus's ctl: subaddress 1, put back after).

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"

            HYX2_PROGRAM "date", main

F_N             = $01           ; -n
OSCTRIM         = $08           ; The chip's trim: bit 7 set to run faster, bits 6-0 how much

.bss
buf:        .res        32                                  ; /dev/time's text ...
got:        .res        1                                   ;   its bytes (or the read's error)
fd:         .res        1
trim:       .res        1                                   ; OSCTRIM, read or to be written ...
wr:         .res        1                                   ;   which: 1 to be written
neg:        .res        1                                   ; The number typed: its sign ($80: +, as OSCTRIM's)
sub:        .res        1                                   ; The bus's subaddress as it was: its digit

.code
main:
            jsr         tl_start
            lda         (tl_arg)                            ; (No names, but trim)
            beq         :+
            jmp         do_trim
:
            lda         tl_flags
            and         #F_N
            bne         @seconds
            LDR         r0, s_time                          ; /dev/time's text, out
            lda         #O_READ
            jsr         OPEN
            bcs         @error
            sta         fd
            LDR         r0, buf
            LDR         r1, 32
            lda         fd
            jsr         READ
            sta         got
            php
            lda         fd
            jsr         CLOSE
            plp
            lda         got
            bcs         @error
            ldy         #0
:
            cpy         got
            beq         @done
            lda         buf,Y
            jsr         tl_putc
            iny
            bra         :-
@done:
            jmp         tl_end

@seconds:
            jsr         TIME                                ; The seconds
            ldx         #3
:
            lda         r0,X
            sta         tl_num,X
            dex
            bpl         :-
            lda         #0
            jsr         tl_dec
            jsr         tl_nl
            jmp         tl_end

@error:
            pha
            LDR         r0, s_time
            pla
            jsr         tl_err
            jmp         tl_end

; ****************************************************************************
; trim [N]

do_trim:
            lda         tl_flags
            bne         @usage
            ldy         #0
:
            lda         (tl_arg),Y
            cmp         s_trim,Y
            bne         @usage
            iny
            cmp         #0
            bne         :-
            bra         @trim

@usage:
            jmp         tl_badusage

@trim:
            stz         wr
            jsr         tl_next                             ; (Z: none, so it's only read)
            beq         @go
            inc         wr
            MOVR        r0, tl_arg
            ldx         #$80
            lda         (r0)
            cmp         #'-'
            bne         :+
            ldx         #0
:
            stx         neg
            cmp         #'-'                                ; (Past its sign)
            beq         @sign
            cmp         #'+'
            bne         @number
@sign:
            inc         r0
            bne         @number
            inc         r0 + 1
@number:
            jsr         tl_atoi
            bcs         @usage
            lda         tl_num + 1
            ora         tl_num + 2
            ora         tl_num + 3
            bne         @usage
            lda         tl_num
            bmi         @usage                              ; (128 or more)
            beq         :+                                  ; (0: no sign, as a new chip has it)
            ora         neg
:
            sta         trim
            jsr         tl_next
            bne         @usage
@go:
            jsr         sub_get                             ; The bus's subaddress, to put back; 1 for now
            bcs         @i2c
            lda         #'1'
            jsr         sub_set
            bcs         @i2c
            jsr         chip
            php
            pha
            lda         sub
            jsr         sub_set
            pla
            plp
            bcs         @chip
            lda         wr
            bne         @done
            lda         trim                                ; Read: said, as it'd be typed
            and         #$7F
            jsr         tl_setnum
            lda         tl_num
            beq         :+
            lda         trim
            bmi         :+
            lda         #'-'
            jsr         tl_putc
:
            lda         #0
            jsr         tl_dec
            jsr         tl_nl
@done:
            jmp         tl_end

@i2c:
            pha
            LDR         r0, s_i2cctl
            bra         @err
@chip:
            pha
            LDR         r0, s_chip
@err:
            pla
            jsr         tl_err
            jmp         tl_end

; The chip's OSCTRIM read into trim, or (wr) written from it.  OUT: C = 0; or C = 1, .A = the error
chip:
            LDR         r0, s_chip
            lda         #O_RDWR
            jsr         OPEN
            bcs         closed
            sta         fd
            LDR         r0, OSCTRIM
            LDR         r1, 0
            ldx         #0
            lda         fd
            jsr         SEEK
            bcs         close
            LDR         r0, trim
            LDR         r1, 1
            ldx         wr
            bne         @write
            lda         fd
            jsr         READ
            bra         close
@write:
            lda         fd
            jsr         WRITE
; fd closed.  Keeps .A and C
close:
            php
            pha
            lda         fd
            jsr         CLOSE
            pla
            plp
closed:
            rts

; sub = the bus's subaddress, as its ctl has it (its last line: "subaddress N").  OUT: C = 0; or C = 1, .A = the error
sub_get:
            LDR         r0, s_i2cctl
            lda         #O_READ
            jsr         OPEN
            bcs         @out
            sta         fd
            LDR         r0, buf
            LDR         r1, 32
            lda         fd
            jsr         READ
            sta         got
            jsr         close
            bcs         @out
            ldx         got
            lda         buf - 2,X                           ; (The digit, before its LF)
            sta         sub
            clc
@out:
            rts

; The bus's subaddress set: .A = its digit.  OUT: C = 0; or C = 1, .A = the error
sub_set:
            ldx         #s_sub_n - 1
            sta         buf,X
            dex
:
            lda         s_sub,X
            sta         buf,X
            dex
            bpl         :-
            LDR         r0, s_i2cctl
            lda         #O_WRITE
            jsr         OPEN
            bcs         closed
            sta         fd
            LDR         r0, buf
            LDR         r1, s_sub_n
            lda         fd
            jsr         WRITE
            bra         close

.rodata
s_time:     .byte       "/dev/time", 0
s_trim:     .byte       "trim", 0
s_i2cctl:   .byte       "/dev/i2c/ctl", 0
s_chip:     .byte       "/dev/i2c/6f", 0
s_sub:      .byte       "subaddress 0"
s_sub_n     = * - s_sub
tl_name:    .byte       "date", 0
tl_flagset: .byte       "n", 0
tl_usage:   .byte       "date [-n | trim [N]]", 0

.include "toollib.s"
