; ****************************************************************************
; common.s - the interrupts' entry and exit, and the kernel's calls between its BIOS ROM pages: in the fixed page
; ($F000-$FFFF), which is there whatever page W has at $E000.
;   IRQ_STUB_0 ... IRQ_STUB_F   each line's vector points at its stub: .A = the line, on to IRQ_ENTRY (but the
;                               VIA's at IRQ_VIA: the ACIA's first, then timer 2 and CA1, lines of their own,
;                               LINE_VIA_T2 and LINE_VIA_CA1)
;   IRQ_ENTRY                   the dispatcher (irq.s): its main path is here, to save two jumps on every interrupt
;   IRQ_RESTORE                 back to the interrupted code
;   IRQ_EXIT                    a switched-out task's frame's end (the scheduler's): W, then the same
;   NMI_ENTRY                   NMI_HANDLER, and back
;   K_FAR, K_FAR_GO             the kernel's far call (FARCALL: kdefs.inc)
;   K_PEEK_PAGE                 a byte on another page (POST's test of the W lines)
; An interrupt leaves W alone: all it runs is in this page, or in the line's owner's module (the calls an irq entry may
; make are here too: tools/bankcheck.js's list).  So the page at $E000 can be any, and only a task switch keeps it, in
; the frame.
; After the block, at $FDFE, the serial chip and the board the BIOS is built for (BIOS_ACIA, BIOS_BOARD: hw.inc); at $FEFE (BIOS_SUMFIX) the two
; bytes the build sets to make a checksum 0, the same for every build (the hardware test's).

.include "kdefs.inc"

.segment "COMMON"

stubs:
.repeat 16, I
.ident(.sprintf("IRQ_STUB_%X", I)):
.if I = LINE_VIA
            lda         #LINE_VIA_T2                        ; (Its vector is IRQ_VIA's own, IRQ_INIT's, so the
            bra         entry                               ;   stub's room is IRQ_VIA's: timer 2's way)
            .res        2                                   ; (A stub's 6 bytes)
.else
            pha
            lda         #I
            jmp         IRQ_ENTRY
.endif
.endrepeat

; The VIA's line (its vector: IRQ_INIT): timer 1's flag is the VIA's (.A = 0: the tick, on straight into IRQ_ENTRY:
; K_KIRQ takes it as said), timer 2's LINE_VIA_T2's, CA1's LINE_VIA_CA1's; nothing of these, back (a flag cleared just
; as the interrupt came).  IFR alone, no look at IER: T1's and T2's flags come only with their interrupts on (the tick's
; always; T2's its owner's: a flag left over goes to IRQ_STRAY, which clears it, as CA1's does).  But the ACIA's first,
; if it's interrupting too (its stub's, as if it had come alone): the board gives the VIA's line the higher priority,
; and at 115200 a byte in has 311 cycles before the next overruns it, too few to wait for the tick's and timer 2's.
; (Its status read clears its interrupt: its handler looks at RDRF.  The VIA's comes again after it.)  The tick first
; of the three: its longest way, the carries and a switch noted, is the handler's longest (irq.s's budget)
.assert     VIA_IRQ_T1 = $40 .and VIA_IRQ_T2 = $20, error, "IRQ_VIA's shifts: T1's flag, then T2's, in N"
IRQ_VIA:
            bit         ACIA_STATUS
            bmi         stubs + LINE_ACIA * 6               ;(IRQ_STUB_1)
            pha
            lda         VIA_IFR
            asl         a
            bmi         :+
            asl         a
            bmi         stubs + LINE_VIA * 6                ; (Timer 2's way: the stub's room)
            and         #VIA_IRQ_CA1 << 2
            beq         none
            lda         #LINE_VIA_CA1
            bra         entry
:
            lda         #LINE_VIA

; .A = the line.  The frame so far: A, then the CPU's P and PC
entry:
IRQ_ENTRY:
            phx
            phy
            tay                                             ; .Y = the line
            tsx
            stx         TK_SP                               ; The interrupted task's stack pointer, for the way back
            ldx         TA_OWNERS,Y                         ; .X = the line's owner
            bmi         :+                                  ; (Nobody's: IRQ_STRAY)
            lda         T_REGISTER                          ; .A = the interrupted task
            stx         T_REGISTER                          ; ---- The owner: its zero page and stack page (not S yet)
            ldx         TK_SP
            txs                                             ; Its stack: below its frame (or the same, if it's the
            pha                                             ;   interrupted task).  The interrupted task, for later
            tax                                             ; .X = the interrupted task
            tya                                             ; .A = the line
            jsr         TA_IRQJMP                           ; (Its JMP to the owner's irq entry, TA_IRQVEC)
            ply                                             ; ---- Back to the interrupted task
            sty         T_REGISTER
            ldx         TK_SP
            txs
            and         #IRQ_RESCHED                        ; A task switch, please?  (None: straight on)
            bne         :++

; The end of an interrupt with no task switch (IRQ_STRAY's too)
IRQ_RESTORE:
            ply
            plx
none:                                                       ; (IRQ_VIA's, nothing to do: its frame is .A alone)
            pla
            rti

:
            jmp         IRQ_STRAY
:
            ldx         TK_PREEMPT                          ; A switch: not while it holds the CPU (or is in the
            bne         :+                                  ;   scheduler): then it's noted, for PREEMPT_ON or the
            jmp         IRQ_SWITCH                          ;   next YIELD (.A = IRQ_RESCHED: not 0)
:
            sta         TK_DUE
            bra         IRQ_RESTORE

; The end of a frame (the scheduler's: its U and Y pulled): W, X and A, then RTI
IRQ_EXIT:
            pla
            sta         W_REGISTER                          ; Its page, and its speed
            plx
            pla
            rti

NMI_ENTRY:
            pha
            jsr         NMI_HANDLER
            pla
            rti

; The kernel's far call (FARCALL): routine KF_VEC on page KF_PAGE, then back to the caller's page.  .A, .X, .Y
; and C pass both ways (N and Z don't).  KF_* are taken before the routine runs, so it can make far calls too.  W's
; bit 7 (the speed: W_SLOW) stays as it is
K_FAR:
            sta         KF_A                                ; (.A, a moment)
            lda         W_REGISTER
            pha                                             ; The caller's page, for the way back
            and         #W_SLOW
            ora         KF_PAGE
            sta         W_REGISTER                          ; ---- The routine's page
            lda         KF_A
            jsr         K_FAR_GO
            sta         KF_A
            pla
            sta         W_REGISTER                          ; ---- Back
            lda         KF_A
            rts

K_FAR_GO:
            jmp         (KF_VEC)

; .A = the byte at (KF_VEC) on page .X.  Keeps .X, .Y
K_PEEK_PAGE:
            lda         W_REGISTER
            pha
            and         #W_SLOW
            stx         KF_A
            ora         KF_A
            sta         W_REGISTER                          ; ---- Page .X
            lda         (KF_VEC)
            sta         KF_A
            pla
            sta         W_REGISTER                          ; ---- Back
            lda         KF_A
            rts

.segment "IDS"
            .byte       ACIA_CHIP                           ; (The serial chip: BIOS_ACIA)
            .byte       BOARD                               ; (The board: BIOS_BOARD)

.segment "SUMFIX"
            .word       0                                   ; (The checksum's fix: BIOS_SUMFIX)
