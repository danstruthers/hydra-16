; ****************************************************************************
; far.s - system calls whose routines are not in the kernel's core (BIOS ROM pages 0 and 1).  Their jump table slots
; go to stubs in page 0 (made by tools/apigen.js from the calls marked "far" in spec/api.def):
;       FAR_NAME:   jsr K_FARJMP
;                   .byte <.bank(K_NAME)
;                   .word K_NAME
; K_FARJMP takes the page and address from after the jsr, makes the kernel's far call (common.s: K_FAR), and
; returns to the program (past the jump table's jsr) through the notes (notes.s: a call that waited may have been
; ended by one).  .A, .X, .Y and C pass both ways.  About 100 cycles more than a call in the core.
;
; And the entries of the core's quick calls (K_U...: a routine that answers at once), for programs: the routine, then a
; look for a note.  The scheduler gives a task its notes only as it comes back to the task's own code: a loop of quick
; calls in step with the tick is in a call each time.  23 cycles more than the routine; the kernel's own code calls the
; routine itself

.include "kdefs.inc"

.segment "KFIX2"

K_FARJMP:
            sta         KF_A                                ; (.A, a moment)
            pla
            sta         KF_VEC                              ; KF_VEC: the stub's jsr's last byte (a moment)
            pla
            sta         KF_VEC + 1
            phy
            ldy         #1
            lda         (KF_VEC),Y
            sta         KF_PAGE                             ; The page ...
            iny
            lda         (KF_VEC),Y
            pha
            iny
            lda         (KF_VEC),Y
            sta         KF_VEC + 1                          ; ... and the routine
            pla
            sta         KF_VEC
            ply
            lda         KF_A
            jsr         K_FAR
            jmp         K_NOTE_CHECK                        ; (bankcheck: resident)

; Entry name: the quick call routine, then its end (K_QUICK_END)
.macro QUICK    name, routine
name:
            jsr         routine
            jmp         K_QUICK_END
.endmacro

; (In the fixed page, as their routines are: an irq entry may call these, whatever page is in)
            QUICK       K_UTICKS, K_TICKS
            QUICK       K_UPREEMPT_ON, K_PREEMPT_ON
            QUICK       K_UWAKE, K_WAKE

; A quick call's end, at the program's return address: back, but through the notes (K_NOTE_CHECK) if there's something
; for them to look at.  Not with IRQs off (an irq entry's call, or a program's short work), nor while the task holds
; the CPU (its PREEMPT_ON looks).  Keeps .A, .X, .Y and the flags
K_QUICK_END:
            php
            bit         TK_NOTED
            bmi         @look
            bvs         @look
@back:
            plp
            rts

@look:
            pha
            phx
            tsx                                             ; (S+1 X, S+2 A, S+3 P)
            lda         $0103,X
            and         #$04
            ora         TK_PREEMPT
            cmp         #1                                  ; (C = 1: not now)
            plx
            pla
            bcs         @back
            plp
            jmp         K_NOTE_CHECK                        ; (bankcheck: resident)

.segment "KCODE"

            QUICK       K_USYSINFO, K_SYSINFO
            QUICK       K_UERRSTR, K_ERRSTR
            QUICK       K_UKLOG, K_KLOG
            QUICK       K_UGETPID, K_GETPID
            QUICK       K_UGETPPID, K_GETPPID
            QUICK       K_USPEED, K_SPEED
            QUICK       K_UPUTC, K_PUTC
            QUICK       K_UPUTS, K_PUTS
            QUICK       K_UPUTHEX, K_PUTHEX
            QUICK       K_UROMREAD, K_ROMREAD
