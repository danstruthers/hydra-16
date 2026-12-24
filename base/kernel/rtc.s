; ****************************************************************************
; rtc.s - the time chip (BIOS ROM page 7): an MCP7940N on the I2C bus (the VIA's PA0 SCL, PA1 SDA, pulled up on the
; board), at $6F, bit-banged here.  A 2.0A board has one (U22); on a 1.8D's bus there's one only if it's been wired to
; header J27.
;   RTC           .A = 0: the chip's registers $00-$07 into the 8 bytes at r0, in one transfer (the chip gives the time as it
;                 was when the read began); 1: the chip set from them: its oscillator stopped (ST clear, and
;                 OSCRUN waited for), $01-$07 written with VBATEN set (its cell keeps it), then the seconds with ST
;                 set, which starts it.  BCD.  The calendar is kdev's (#t's /dev/time)
; HydraOS's kdev has the same bus as #i (/dev/i2c), and its input controller is on it: a call by any other task could come
; in the middle of a transfer of kdev's, so it's refused (E_BUSY) once #i is there.  Without #i (the base alone, or
; kdev as it starts) nothing else uses the bus, and any task may call.
; A line is driven low by making its pin an output (its level, ORA's bit, 0), and let go by making it an input.
; There's no delay: at 7.16 MHz the code keeps SCL low 40 cycles or more and high 30, some 80 kHz; at 3.58, half that.

.include "kdefs.inc"

RT_SCL          = $01                                       ; PA0
RT_SDA          = $02                                       ; PA1
RT_STRETCH      = 255                                       ; (SCL held low by a device: the looks before giving up)
RT_TRIES        = 24                                        ; OSCRUN's looks, some 0.5 ms each: it clears in 1

.segment "KCODE_P7"

; RTC.  OUT: C = 0; or C = 1, .A = E_INVAL, E_BUSY or E_NODEV
K_RTC:
            cmp         #2
            bcc         :+
            FAIL        E_INVAL
:
            pha
            lda         #'i'                                ; The bus another task's?
            KCALL_FAR   K_DEV_FIND_K
            bcs         @mine
            eor         T_REGISTER
            and         #TASKS - 1
            beq         @mine
            pla
            FAIL        E_BUSY

@mine:
            pla
            bne         @write
            jsr         rt_at                               ; Read: from register 0 (.A = 0) ...
            bcs         @nodev
            jsr         rt_read                             ;   a start again, to read ...
            bcs         @nodev
            stz         K_CNT
@byte:
            lda         K_CNT                               ;   its 8 bytes, the last not acknowledged
            cmp         #7
            jsr         rt_receive
            ldy         K_CNT
            sta         (r0),Y
            inc         K_CNT
            cpy         #7
            bcc         @byte
            jsr         rt_stop
            clc
            rts

@nodev:
            jsr         rt_stop
            FAIL        E_NODEV

@write:
            lda         #0                                  ; Write: ST clear (the seconds 0) ...
            jsr         rt_at
            bcs         @nodev
            lda         #0
            jsr         rt_send
            bcs         @nodev
            jsr         rt_stop
            lda         #RT_TRIES                           ;   the oscillator's stop waited for (one with no
            sta         K_CNT                               ;   crystal, or never stopping: on anyway) ...
@run:
            lda         #RTC_WKDAY
            jsr         rt_at
            bcs         @nodev
            jsr         rt_read
            bcs         @nodev
            sec
            jsr         rt_receive
            pha
            jsr         rt_stop
            pla
            and         #RTC_OSCRUN
            beq         :+
            dec         K_CNT
            bne         @run
:
            lda         #1                                  ;   registers 1-7 ...
            sta         K_CNT
            jsr         rt_at
            bcs         @nodev
@set:
            ldy         K_CNT
            lda         (r0),Y
            cpy         #RTC_WKDAY
            bne         :+
            and         #$07                                ;   (the weekday's, with VBATEN: the cell on)
            ora         #RTC_VBATEN
:
            jsr         rt_send
            bcs         @nodev
            inc         K_CNT
            lda         K_CNT
            cmp         #8
            bcc         @set
            jsr         rt_stop
            lda         #0                                  ;   then the seconds, with ST: it runs from now
            jsr         rt_at
            bcs         @nodev
            lda         (r0)
            ora         #RTC_ST
            jsr         rt_send
            bcs         @nodev
            jsr         rt_stop
            clc
            rts

; ---- The bus.  Each routine ends with SCL low, but rt_stop (both lines let go)

; The bus ready, a start, and the chip's register .A sent: what's sent next goes to it from there.  OUT: C = 0; or C = 1
rt_at:
            sta         K_TMP2
            lda         #RT_SCL | RT_SDA                    ; Both lines let go, their levels 0
            trb         VIA_DDRA
            trb         VIA_PORTA_NH
            ldx         #9                                  ; SDA held low (a transfer cut short): clocked till it's
@check:                                                     ;   let go
            lda         VIA_PORTA_NH
            and         #RT_SDA
            bne         :+
            jsr         rt_low
            jsr         rt_high
            dex
            bne         @check
            sec
            rts
:
            jsr         rt_start
            bcs         @done
            lda         #RTC_ADDR << 1
            jsr         rt_send
            bcs         @done
            lda         K_TMP2
            jmp         rt_send

@done:
            rts

; A start again, and the chip's address to read.  OUT: C = 0; or C = 1
rt_read:
            jsr         rt_start
            bcs         :+
            lda         #RTC_ADDR << 1 | 1
            jmp         rt_send
:
            rts

; A start: SDA low while SCL is high.  OUT: C = 0; or C = 1
rt_start:
            lda         #RT_SDA
            trb         VIA_DDRA
            jsr         rt_high
            bcs         :+
            lda         #RT_SDA
            tsb         VIA_DDRA
            nop
            nop
            jsr         rt_low
            clc
:
            rts

; A stop: SDA high while SCL is
rt_stop:
            lda         #RT_SDA
            tsb         VIA_DDRA
            jsr         rt_high
            lda         #RT_SDA
            trb         VIA_DDRA
            rts

; SCL let go, and seen high (a device may hold it low).  OUT: C = 0; or C = 1: held too long.  Keeps .X
rt_high:
            lda         #RT_SCL
            trb         VIA_DDRA
            ldy         #RT_STRETCH
:
            lda         VIA_PORTA_NH
            and         #RT_SCL
            bne         :+
            dey
            bne         :-
            sec
            rts
:
            clc
            rts

; SCL low.  Keeps .X, .Y and C
rt_low:
            lda         #RT_SCL
            tsb         VIA_DDRA
            rts

; .A sent, its high bit first.  OUT: C = 0, acknowledged; or C = 1
rt_send:
            sta         K_TMP
            ldx         #8
@bit:
            lda         #RT_SDA
            asl         K_TMP
            bcc         :+
            trb         VIA_DDRA                            ; (1: let go)
            bra         :++
:
            tsb         VIA_DDRA                            ; (0: low)
:
            jsr         rt_high
            bcs         @done
            jsr         rt_low
            dex
            bne         @bit
            lda         #RT_SDA                             ; Its answer: SDA low
            trb         VIA_DDRA
            jsr         rt_high
            bcs         @done
            lda         VIA_PORTA_NH
            and         #RT_SDA
            cmp         #1                                  ; (C = 1: SDA high)
            jsr         rt_low
@done:
            rts

; .A = a byte received, acknowledged (C = 0), or not (C = 1: the last)
rt_receive:
            php
            lda         #RT_SDA
            trb         VIA_DDRA
            ldx         #8
:
            jsr         rt_high
            lda         VIA_PORTA_NH
            lsr                                             ; (SDA, bit 1, into C)
            lsr
            rol         K_TMP
            jsr         rt_low
            dex
            bne         :-
            plp
            bcs         :+
            lda         #RT_SDA
            tsb         VIA_DDRA
:
            jsr         rt_high
            jsr         rt_low
            lda         #RT_SDA
            trb         VIA_DDRA
            lda         K_TMP
            rts
