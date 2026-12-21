.debuginfo

; ****************************************************************************
; The hardware test's memory tests: task RAM (U7: every task's $0000-$7FFF), shared RAM (U25, U27-U29: 256
; banks of 8K) and the task RAM modules (memory daughter cards).  (Inside `.scope HWTEST`: hwtest.s.)
;
; Each writes a pattern that depends on the address (so a stuck, crossed or missing address line shows as
; well as a data line), reads it all back, then does the same with its complement.  Every bank also gets a
; mark of its own in its first and last bytes, all of them written before any is read back, so two banks
; that are one (a bank line, U line, task line or chip select at fault) show.  A quick run tests every byte
; of task RAM, and every byte of one bank of each chip; a full one (HWT_FULL) every byte of every bank, and
; task RAM with a second pattern.

.segment "HWT_A"

; ****************************************************************************
; Pages .A to .X - 1 of the current task's RAM (or of the bank at $8000), with the pattern (offset ^ page ^
; .Y), then its complement.  It may run in any task: its zero page is HWT_S* ($F0-$FF), which it doesn't test.
; HWT_PAGES_TO: the last page only up to offset HWT_SL (0: all of it).
; OUT: C = 0; or C = 1: .A = the page, .X = the offset, .Y = the bad bits.  Modifies: .A, .X, .Y
HWT_PAGES:
            stz         HWT_SL
HWT_PAGES_TO:
            sta         HWT_SN                              ; (The first page)
            stx         HWT_SN + 1                          ;   and the one after the last
            sty         HWT_SW                              ; (The pattern's seed)
            stz         HWT_SE                              ; (0: the pattern; $FF: its complement)

@pass:
            lda         HWT_SN                              ; Write it
            sta         HWT_SP + 1
            stz         HWT_SP

@wpage:
            jsr         @end
            lda         HWT_SP + 1
            eor         HWT_SW
            eor         HWT_SE
            sta         HWT_SV
            ldy         #0
:
            tya
            eor         HWT_SV
            sta         (HWT_SP),Y
            iny
            cpy         HWT_SX
            bne         :-
            inc         HWT_SP + 1
            lda         HWT_SP + 1
            cmp         HWT_SN + 1
            bne         @wpage
            lda         HWT_SN                              ; Then read it all back
            sta         HWT_SP + 1

@rpage:
            jsr         @end
            lda         HWT_SP + 1
            eor         HWT_SW
            eor         HWT_SE
            sta         HWT_SV
            ldy         #0
:
            tya
            eor         HWT_SV
            eor         (HWT_SP),Y
            bne         @bad
            iny
            cpy         HWT_SX
            bne         :-
            inc         HWT_SP + 1
            lda         HWT_SP + 1
            cmp         HWT_SN + 1
            bne         @rpage
            lda         HWT_SE                              ; The complement next
            eor         #$FF
            sta         HWT_SE
            bne         @pass
            clc
            rts

@bad:                                                       ; (.A = the bits, .Y = the offset)
            tax
            phx
            tya
            tax
            ply
            lda         HWT_SP + 1
            sec
            rts

@end:                                                       ; HWT_SX = this page's end: 0 (all of it), or
            stz         HWT_SX                              ;   HWT_SL on the last page
            lda         HWT_SP + 1
            inc
            cmp         HWT_SN + 1
            bne         :+
            lda         HWT_SL
            sta         HWT_SX
:
            rts

; A memory fault (.A = the page, .X = the offset, .Y = the bad bits), after what the test printed:
; "AAAA bits BB".  Modifies: .A, .Y
HWT_PAGE_FAULT:
            sty         HWT_T7
            jsr         HWT_HEX2
            txa
            jsr         HWT_HEX2
            jsr         HWT_PRINT
            .byte       " bits ", 0
            lda         HWT_T7
            jmp         HWT_HEX2

; Test page `base` from its offset `first` with .A and .X alone (no stack, no zero page): the pattern
; (offset ^ $A5), then its complement.  A bad byte: to `fail`, .A = the bad bits, .X = the offset
.macro HWT_REG_PAGE base, first, fail
            ldx         #first
:
            txa
            eor         #$A5
            sta         base,X
            inx
            bne         :-
            ldx         #first
:
            txa
            eor         #$A5
            eor         base,X
            bne         fail
            inx
            bne         :-
            ldx         #first
:
            txa
            eor         #$5A
            sta         base,X
            inx
            bne         :-
            ldx         #first
:
            txa
            eor         #$5A
            eor         base,X
            bne         fail
            inx
            bne         :-
.endmacro

; ****************************************************************************
; Task RAM: first, each task's RAM is its own (HWT_TASK_MARKS: a T line to U7 at fault makes two tasks one,
; which the patterns, the same in every task, don't show).  Then each task's zero page (not $00-$01: the
; bank registers), its stack page, and $0200-$7FFF (task RTC_TASK's to RTC_REGS: a DS1747's clock registers
; may be there).  A task's zero page and stack page are tested with no stack and no zero page
; (HWT_REG_PAGE), then the rest with HWT_PAGES, run in the task (its stack and zero page just tested): tasks
; 0 to F, each one's number shown as a step while it's tested.  A fault: FAIL, the task, where and the bad
; bits; or the task, whose mark it has, and U7's lines that differ; or the copy of task 0's zero page and stack
; that shared bank $F0 (U25) didn't keep (HWT_TASK_ZERO).
HWT_T_TASKRAM:
            ldx         #0
            jsr         HWT_STEP
            .byte       "marks", 0
            jsr         HWT_TASK_MARKS
            bcs         @marks_bad
            ldx         #0

@task:
            stx         HWT_T0
            txa
            ldx         #1
            jsr         HWT_STEP
            .byte       "task ", 0
            ldx         HWT_T0
            jsr         HWT_TASK_ONE
            bcs         @fault
            ldx         HWT_T0
            inx
            cpx         #16
            bne         @task
            rts

@fault:                                                     ; (.A = the page, .X = the offset, .Y = the bits)
            pha
            jsr         HWT_FAIL
            .byte       "task ", 0
            lda         HWT_T0
            jsr         HWT_HEX1
            pla
            cmp         #$80                                ; (Task 0's copy, in shared bank $F0)
            bcc         :+
            pha
            jsr         HWT_PRINT
            .byte       ": its copy in shared bank F0 (U25, test 3) at ", 0
            pla
            jmp         HWT_PAGE_FAULT
:
            pha
            lda         #' '
            jsr         HWT_PUTC
            pla
            jmp         HWT_PAGE_FAULT

@marks_bad:                                                 ; (.X = the task, .Y = whose mark it has: $FF none)
            phy
            phx
            jsr         HWT_FAIL
            .byte       "task ", 0
            pla
            sta         HWT_T2
            jsr         HWT_HEX1
            pla
            bmi         @no_mark
            sta         HWT_T3
            jsr         HWT_PRINT
            .byte       " has task ", 0
            lda         HWT_T3
            jsr         HWT_HEX1
            jsr         HWT_PRINT
            .byte       "'s mark: U7", 0
            lda         HWT_T2                              ; The T lines they differ by
            eor         HWT_T3
            sta         HWT_T2
            ldx         #0                                  ; .X = the T line

@line:
            lsr         HWT_T2
            bcc         @no_line
            phx
            lda         #' '
            jsr         HWT_PUTC
            txa
            asl
            tax
            lda         HWT_TL_NAMES,X
            ldy         HWT_TL_NAMES + 1,X
            jsr         HWT_PUTS_AY
            plx
@no_line:
            inx
            cpx         #4
            bne         @line
            rts

@no_mark:
            jsr         HWT_PRINT
            .byte       " no mark (U7's data lines, or U7)", 0
            rts

; The tasks' marks: each task's RAM gets a mark of its own at HWT_TMARK_AT, all of them written before any
; is read back, so two tasks that are one show.  Leaves T at 0.
; OUT: C = 0; or C = 1: .X = the task, .Y = the task whose mark it has ($FF: none of them).
; Modifies: .A, .X, .Y
HWT_TASK_MARKS:
            ldx         #15
:
            lda         HWT_TMARKS,X
            stx         T_REGISTER
            sta         HWT_TMARK_AT
            dex
            bpl         :-                                  ; (Ends in task 0)
            ldx         #15

@check:
            stx         T_REGISTER
            lda         HWT_TMARK_AT
            stz         T_REGISTER
            cmp         HWT_TMARKS,X
            bne         @bad
            dex
            bpl         @check
            clc
            rts

@bad:
            ldy         #15                                 ; Whose mark?
:
            cmp         HWT_TMARKS,Y
            beq         :+
            dey
            bpl         :-
:
            sec
            rts

HWT_TMARK_AT    = $4000
HWT_TMARKS:     .byte   $0F, $1E, $2D, $3C, $4B, $5A, $69, $78, $87, $96, $A5, $B4, $C3, $D2, $E1, $F0
HWT_TL_NAMES:   .word   HWT_SH_N6, HWT_SH_N7, HWT_SH_N0, HWT_SH_N1  ; T0-T3: U7's A15-A18

; Task .X's RAM.  OUT: C = 0; or C = 1: .A = the page, .X = the offset, .Y = the bad bits.
; Modifies: .A, .X, .Y
HWT_TASK_ONE:
            txa
            bne         @far1
            jmp         HWT_TASK_ZERO
@far1:
            ldy         HWT_MODE                            ; (The mode goes along in .Y)
            sta         T_REGISTER                          ; In task .X: no stack or zero page until tested
            HWT_REG_PAGE $00, 2, @zp_bad
            HWT_REG_PAGE $0100, 0, @st_bad
            sty         HWT_SA                              ; (The mode, in its zero page now)
            stz         HWT_SL                              ; (All of it; task RTC_TASK: up to RTC_REGS)
            lda         T_REGISTER
            cmp         #RTC_TASK
            bne         :+
            lda         #<RTC_REGS
            sta         HWT_SL
:
            lda         #$02                                ; Now they're good: the rest (the return address
            ldx         #$80                                ;   goes on its stack, the pointers in its zero
            ldy         #$A5                                ;   page)
            jsr         HWT_PAGES_TO
            bcs         @out
            bit         HWT_SA
            bpl         @out
            lda         #$02                                ; Full: a second pattern
            ldx         #$80
            ldy         #$3C
            jsr         HWT_PAGES_TO

@out:
            stz         T_REGISTER                          ; (Keeps .A, .X, .Y and C)
            rts

@zp_bad:
            ldy         #$00
            bra         @bad

@st_bad:
            ldy         #$01

@bad:                                                       ; (.A = the bits, .X = the offset, .Y = the page)
            stz         T_REGISTER
            sta         HWT_T7
            tya
            ldy         HWT_T7
            sec
            rts

; Task 0's: its zero page and stack are kept in shared bank $F0 while they're tested, twice ($8000-$81FF and
; $8400-$85FF: $00 is $F0), and put back before anything that needs them (the fault, if there is one, kept
; at $8200).  The copies are read back first: if shared bank $F0 doesn't keep them, the zero page and stack
; aren't touched (a fault at $80xx-$85xx: the copies' place).  What's put back is read back too, against
; both copies, and put back again if it differs (a read that came back wrong once); if it never comes back
; right (or the copies no longer agree), the test can't go on (the menu again, after FAIL), rather than
; return through a stack that isn't its own.
HWT_TASK_ZERO_COPY2 = $0400     ; (The second copy's offset from the first)
HWT_TASK_ZERO:
            ldx         #0
:
            lda         $00,X
            sta         $8000,X
            sta         $8000 + HWT_TASK_ZERO_COPY2,X
            lda         $0100,X
            sta         $8100,X
            sta         $8100 + HWT_TASK_ZERO_COPY2,X
            inx
            bne         :-
            ldx         #2                                  ; The copies kept?  ($00-$01: the bank registers)
:
            lda         $00,X
            eor         $8000,X
            bne         @nocopy
            lda         $00,X
            eor         $8000 + HWT_TASK_ZERO_COPY2,X
            bne         @nocopy2
            inx
            bne         :-
:
            lda         $0100,X
            eor         $8100,X
            bne         @nocopy1
            lda         $0100,X
            eor         $8100 + HWT_TASK_ZERO_COPY2,X
            bne         @nocopy3
            inx
            bne         :-
            stz         $8200                               ; (No fault yet)
            HWT_REG_PAGE $00, 2, @zp_bad
            HWT_REG_PAGE $0100, 0, @st_bad
            bra         @back

@nocopy:                                                    ; (.A = the bad bits, .X = the offset: .A = the page)
            ldy         #$80
            bra         @nocopy_at

@nocopy1:
            ldy         #$81
            bra         @nocopy_at

@nocopy2:
            ldy         #$80 + >HWT_TASK_ZERO_COPY2
            bra         @nocopy_at

@nocopy3:
            ldy         #$81 + >HWT_TASK_ZERO_COPY2

@nocopy_at:
            phy
            tay
            pla
            sec
            rts

@zp_bad:
            ldy         #$00
            bra         @bad

@st_bad:
            ldy         #$01

@bad:                                                       ; (.A = the bits, .X = the offset, .Y = the page)
            sta         $8203
            stx         $8202
            sty         $8201
            lda         #1
            sta         $8200

@back:
            ldy         #8                                  ; (Tries)
@put:
            ldx         #2                                  ; Both back
:
            lda         $8000,X
            sta         $00,X
            inx
            bne         :-
:
            lda         $8100,X
            sta         $0100,X
            inx
            bne         :-
            ldx         #2                                  ; And read back (both copies the same, still)
:
            lda         $00,X
            cmp         $8000,X
            bne         @again
            cmp         $8000 + HWT_TASK_ZERO_COPY2,X
            bne         @again
            inx
            bne         :-
:
            lda         $0100,X
            cmp         $8100,X
            bne         @again1
            cmp         $8100 + HWT_TASK_ZERO_COPY2,X
            bne         @again1
            inx
            bne         :-
            bra         @put_back

@again:
            dey
            bne         @put
            lda         #$00
            bra         @lost

@again1:
            dey
            bne         @put
            lda         #$01

@lost:                                                      ; (.A = the page, .X = the offset)  The zero page and
            tay                                             ;   stack aren't the test's: FAIL, and the menu again
            lda         HWT_STEPN                           ; (The step's width, if it's one: erased)
            cmp         #16
            bcc         :+
            stz         HWT_STEPN
:
            stz         HWT_FAIL1
            jsr         HWT_FAIL
            .byte       "task 0: page 0 and stack not put back: ", 0
            tya
            jsr         HWT_HEX2
            txa
            jsr         HWT_HEX2
            jsr         HWT_PRINT
            .byte       " (U7, or U25: test 3)", ASCII_CR, ASCII_LF, "hwtest: stopped", ASCII_CR, ASCII_LF, 0
            jmp         HWT_MENU

@put_back:
            lda         $8200                               ; A fault?
            beq         :+
            lda         $8201
            ldx         $8202
            ldy         $8203
            sec
            rts
:
            lda         #$02                                ; The rest
            ldx         #$80
            ldy         #$A5
            jsr         HWT_PAGES
            bcs         :+
            bit         HWT_MODE
            bpl         :+
            lda         #$02
            ldx         #$80
            ldy         #$3C
            jsr         HWT_PAGES
:
            rts

; ****************************************************************************
; Shared RAM: each of its 256 banks (U = 0-F, bank IDs $F0-$FF) gets its mark; then every byte of one bank
; of each chip ($F0, $F4, $F8, $FC with U = 0), or of all 256 (full), each one's ID shown as a step while it's
; tested.  A fault: FAIL, the shared bank ID (U and the bank), where, and the bad bits.
HWT_T_SHARED:
            ldx         #0
            jsr         HWT_STEP
            .byte       "marks", 0
            ldx         #0                                  ; The marks: shared bank ID (U << 4 | bank), and
:                                                           ;   its complement at the end
            jsr         HWT_SHARED_AT
            stx         $8000
            txa
            eor         #$FF
            sta         $9FFF
            inx
            bne         :-
            ldy         #7                                  ; Each read back: a wrong one's chip gets the
:                                                           ;   bits its ID and the mark it has differ by:
            lda         #0                                  ;   the address lines it doesn't see
            sta         HWT_SH_LINES,Y                      ;   (HWT_SH_LINES; no mark at all: HWT_SH_JUNK)
            dey
            bpl         :-
@check:
            jsr         HWT_SHARED_AT
            cpx         $8000
            bne         @mark_bad
            txa
            eor         #$FF
            cmp         $9FFF
            bne         @mark_bad
@check_next:
            inx
            bne         @check
            jsr         HWT_SHARED_BACK
            ldy         #7
:
            lda         HWT_SH_LINES,Y
            bne         @lines_bad
            dey
            bpl         :-
            ldx         #0                                  ; Then the banks' bytes: every bank (full), or
@bank:                                                      ;   a bank of each chip
            bit         HWT_MODE
            bmi         :+
            txa
            and         #$F3
            bne         @next
:
            stx         HWT_T0
            txa
            ldx         #2
            jsr         HWT_STEP
            .byte       "bank ", 0
            ldx         HWT_T0
            jsr         HWT_SHARED_AT
            lda         #$80
            ldx         #$A0
            ldy         HWT_T0
            jsr         HWT_PAGES
            bcs         @fault
            ldx         HWT_T0

@next:
            inx
            bne         @bank
            bra         @done

@mark_bad:                                                  ; (ID .X read wrong: its chip, .Y)
            txa
            lsr
            lsr
            and         #3
            tay
            lda         $8000
            sta         HWT_T1
            eor         #$FF
            cmp         $9FFF
            bne         @junk
            txa                                             ; Another bank's mark: the lines that differ
            eor         HWT_T1
            ora         HWT_SH_LINES,Y
            sta         HWT_SH_LINES,Y
            jmp         @check_next
@junk:
            lda         #1                                  ; No mark (data lines, or no chip)
            sta         HWT_SH_JUNK,Y
            jmp         @check_next

@lines_bad:
            jmp         HWT_SH_REPORT

@fault:
            pha
            jsr         HWT_SHARED_BACK
            jsr         HWT_FAIL
            .byte       "bank ", 0
            lda         HWT_T0
            jsr         HWT_HEX2
            lda         #' '
            jsr         HWT_PUTC
            pla
            jmp         HWT_PAGE_FAULT

@done:

; U = 0, and shared bank $F0 at $8000.  Modifies: nothing but the registers named
HWT_SHARED_BACK:
            stz         U_REGISTER
            pha
            lda         #$F0
            sta         RAM_BANK_REG
            pla
            rts

HWT_SH_LINES        = HWT_KEEP      ; (4) By chip: the ID bits its wrong marks differed by
HWT_SH_JUNK         = HWT_KEEP + 4  ; (4)   and <> 0: it had no mark at all somewhere

; The shared RAM's address faults, from the marks: FAIL, then each chip with faults, and the lines it doesn't
; see (the bits the marks read differed by): "U25: A15 (pin 31)".  The U lines (A13-A16) go to all four chips:
; the same one on every chip is the U register's line itself.  Modifies: .A, .X, .Y
HWT_SH_REPORT:
            ldx         #0                                  ; .X = the chip (ID bits 2-3)
@chip:
            lda         HWT_SH_LINES,X
            ora         HWT_SH_JUNK,X
            beq         @next_chip
            stx         HWT_T3
            jsr         HWT_FAIL
            .byte       0
            txa                                             ; Its name: HWT_SH_CHIPS + .X x 4
            asl
            asl
            clc
            adc         #<HWT_SH_CHIPS
            pha
            lda         #>HWT_SH_CHIPS
            adc         #0
            tay
            pla
            jsr         HWT_PUTS_AY
            lda         #':'
            jsr         HWT_PUTC
            ldx         HWT_T3
            lda         HWT_SH_LINES,X
            sta         HWT_T2
            ldy         #0                                  ; .Y = the ID bit
@line:
            lsr         HWT_T2
            bcc         @no_line
            phy
            lda         #' '
            jsr         HWT_PUTC
            tya
            asl
            tax
            lda         HWT_SH_NAMES,X
            ldy         HWT_SH_NAMES + 1,X
            jsr         HWT_PUTS_AY
            ply
@no_line:
            iny
            cpy         #8
            bne         @line
            ldx         HWT_T3
            lda         HWT_SH_JUNK,X
            beq         @next_chip
            jsr         HWT_PRINT
            .byte       " no mark (data or chip)", 0
@next_chip:
            inx
            cpx         #4
            bne         @chip
            rts

HWT_SH_CHIPS:   .byte   "U25", 0, "U28", 0, "U27", 0, "U29", 0     ; (By ID bits 2-3: V1's are swapped)
HWT_SH_NAMES:   .word   HWT_SH_N0, HWT_SH_N1, HWT_SH_N2, HWT_SH_N3, HWT_SH_N4, HWT_SH_N5, HWT_SH_N6, HWT_SH_N7
HWT_SH_N0:      .byte   "A17 (pin 30)", 0               ; (Bank bit 0)
HWT_SH_N1:      .byte   "A18 (pin 1)", 0                ; (Bank bit 1)
HWT_SH_N2:      .byte   "select (bank bit 2)", 0        ; (Another chip's mark)
HWT_SH_N3:      .byte   "select (bank bit 3)", 0
HWT_SH_N4:      .byte   "A13 (pin 28)", 0               ; (U0)
HWT_SH_N5:      .byte   "A14 (pin 3)", 0                ; (U1)
HWT_SH_N6:      .byte   "A15 (pin 31)", 0               ; (U2)
HWT_SH_N7:      .byte   "A16 (pin 2)", 0                ; (U3)

; Shared bank ID .X (U << 4 | bank) at $8000.  Preserves .X, .Y
HWT_SHARED_AT:
            txa
            lsr
            lsr
            lsr
            lsr
            sta         U_REGISTER
            txa
            ora         #$F0
            sta         RAM_BANK_REG
            rts

; ****************************************************************************
; The task RAM modules: the ones there are (a byte of bank $m0 keeps what's written); each bank of each
; module, in each task, gets its mark (the task and the bank, at $8000, and its complement at $9FFF); then
; every byte of each module's first bank (task 0), or of all its banks in all tasks (full).  It says which
; modules it found.  A fault: FAIL, the module's bank, the task, where, and the bad bits; it goes on, each
; fault after the first on a line of its own, up to 8 (HWT_MOD_FAULT).
HWT_T_MODULES:
            jsr         HWT_MODS_FIND
            lda         HWT_MODS
            ora         HWT_MODS + 1
            bne         :+
            jsr         HWT_PRINT
            .byte       "none ", 0
            rts
:
            stz         HWT_T6                              ; (The faults told: HWT_MOD_FAULT)
            ldx         #0                                  ; Each module found
            stx         HWT_T2

@module:
            jsr         HWT_MOD_THERE
            bcc         @next_module
            bit         HWT_T6                              ; (After a fault, the module numbers go on a
            bpl         :+                                  ;   line of their own)
            lda         #$80
            trb         HWT_T6
            jsr         HWT_CRLF
            jsr         HWT_PRINT
            .byte       "  ", 0
:
            lda         HWT_T2
            jsr         HWT_HEX1
            lda         #' '
            jsr         HWT_PUTC
            ldx         #0
            jsr         HWT_STEP
            .byte       "marks", 0
            jsr         HWT_MOD_MARKS
            bcs         @stop
            jsr         HWT_MOD_BYTES
            bcs         @stop

@next_module:
            inc         HWT_T2
            ldx         HWT_T2
            cpx         #15
            bne         @module

@stop:
            rts

; A fault in the module test (HWT_T0 = the bank, HWT_T1 = the task; .A = the page, .X = the offset, .Y = the
; bad bits): "bank BB task T AAAA bits XX", after FAIL (the first) or on a line of its own (the next ones), and
; counted (HWT_T6's low bits; bit 7: a module's number after it goes on a new line).  After the eighth,
; "stopped at 8 faults".  OUT: C = 0: go on; C = 1: stop.  Modifies: .A, .X, .Y
HWT_MOD_FAULT:
            pha
            phx
            phy
            lda         HWT_FAIL1
            bne         @next
            jsr         HWT_FAIL
            .byte       "bank ", 0
            bra         @bank
@next:
            jsr         HWT_CRLF
            jsr         HWT_PRINT
            .byte       "  bank ", 0
@bank:
            lda         HWT_T0
            jsr         HWT_HEX2
            jsr         HWT_PRINT
            .byte       " task ", 0
            lda         HWT_T1
            jsr         HWT_HEX1
            lda         #' '
            jsr         HWT_PUTC
            ply
            plx
            pla
            jsr         HWT_PAGE_FAULT
            lda         #$80
            tsb         HWT_T6
            inc         HWT_T6
            lda         HWT_T6
            and         #$0F
            cmp         #8
            bcc         @go                                 ; (C = 0)
            jsr         HWT_CRLF
            jsr         HWT_PRINT
            .byte       "  stopped at 8 faults", 0
            sec
@go:
            rts

; The modules there are: HWT_MODS bit m (a byte of bank $m0, in task 0, keeps $55 and $AA).
; Modifies: .A, .X, .Y
HWT_MODS_FIND:
            stz         HWT_MODS
            stz         HWT_MODS + 1
            ldx         #0

@module:
            txa
            asl
            asl
            asl
            asl
            sta         RAM_BANK_REG
            lda         #$55
            sta         $8000
            cmp         $8000
            bne         @next
            lda         #$AA
            sta         $8000
            cmp         $8000
            bne         @next
            txa                                             ; Module .X is there
            lsr
            lsr
            lsr
            tay
            txa
            and         #7
            phx
            tax
            lda         HWT_BITS,X
            plx
            ora         HWT_MODS,Y
            sta         HWT_MODS,Y

@next:
            inx
            cpx         #15
            bne         @module
            lda         #$F0
            sta         RAM_BANK_REG
            rts

HWT_BITS:       .byte   $01, $02, $04, $08, $10, $20, $40, $80

; Is module .X there (HWT_MODS)?  OUT: C = 1: it is.  Preserves .X
HWT_MOD_THERE:
            txa
            and         #7
            tay
            lda         HWT_BITS,Y
            cpx         #8
            bcs         :+
            and         HWT_MODS
            bra         :++
:
            and         HWT_MODS + 1
:
            cmp         #1                                  ; (C = 1: a bit)
            rts

; Module HWT_T2's marks: in each task, each of its 16 banks gets (the task << 4 ^ the bank ID) at its start
; and the complement at its end, all written before any is read.  (In task t, its zero page's HWT_SV holds
; the bank ID, and a fault's HWT_SV and HWT_SW: no other memory is used with T switched.)  A bad mark: told
; (HWT_MOD_FAULT: the mark at $8000, or its complement at $9FFF), and on to the next bank.
; OUT: C = 0; or C = 1: the eighth fault told (stop).  Modifies: .A, .X, .Y, HWT_T0, HWT_T1, HWT_T4, HWT_T5
HWT_MOD_MARKS:
            lda         HWT_T2
            asl
            asl
            asl
            asl
            sta         HWT_T3                              ; (Its first bank)
            ldx         #15

@wtask:
            ldy         HWT_T3
            stx         T_REGISTER
:
            sty         RAM_BANK_REG
            sty         HWT_SV
            txa
            asl
            asl
            asl
            asl
            eor         HWT_SV
            sta         $8000
            eor         #$FF
            sta         $9FFF
            iny
            tya
            and         #$0F
            bne         :-
            stz         T_REGISTER
            dex
            bpl         @wtask
            ldx         #15

@rtask:
            ldy         HWT_T3

@rbank:
            stx         T_REGISTER
            sty         RAM_BANK_REG
            sty         HWT_SV
            txa
            asl
            asl
            asl
            asl
            eor         HWT_SV
            eor         $8000                               ; (Each read once: the bits that differ, from
            bne         @bad                                ;   the read that found them)
            txa
            asl
            asl
            asl
            asl
            eor         HWT_SV
            eor         #$FF
            eor         $9FFF
            bne         @bad_end
            lda         #$F0
            sta         RAM_BANK_REG
            stz         T_REGISTER

@rnext:
            iny
            tya
            and         #$0F
            bne         @rbank
            dex
            bpl         @rtask
            clc
            rts

@bad_end:                                                   ; (In task .X, bank .Y: the complement at $9FFF
            sta         HWT_SW                              ;   wrong, .A its bad bits: in task .X's zero
            lda         #$FF                                ;   page, until .A is free)
            bra         @bad_at
@bad:                                                       ; (In task .X, bank .Y: the mark at $8000 wrong)
            sta         HWT_SW
            lda         #$00
@bad_at:
            sta         HWT_SV                              ; (Its offset in the page)
            lda         #$F0
            sta         RAM_BANK_REG
            lda         HWT_SW                              ; The bad bits and the offset to task 0's zero
            stz         T_REGISTER                          ;   page (.X, .Y: the task and the bank)
            sta         HWT_T4
            stx         T_REGISTER
            lda         HWT_SV
            stz         T_REGISTER
            sta         HWT_T5
            sty         HWT_T0                              ; Told (the bank and the task: HWT_T0, HWT_T1)
            stx         HWT_T1
            tax                                             ; (Its offset, and its page: $80 or $9F)
            and         #$1F
            ora         #$80
            ldy         HWT_T4
            jsr         HWT_MOD_FAULT
            bcs         @stop
            ldx         HWT_T1
            ldy         HWT_T0
            jmp         @rnext

@stop:
            rts

; Module HWT_T2's bytes: its first bank, in task 0; or (full) all its banks, in each task (HWT_PAGES run in
; the task), the task shown as a step.  A bad byte: told (HWT_MOD_FAULT), and on from the next page.
; OUT: C = 0; or C = 1: the eighth fault told (stop).  Modifies: .A, .X, .Y, HWT_T0, HWT_T1
HWT_MOD_BYTES:
            lda         HWT_T2
            asl
            asl
            asl
            asl
            sta         HWT_T0
            stz         HWT_T1

@bank:
            lda         HWT_T0                              ; A task's first bank: the task, as a step
            and         #$0F
            bne         :+
            lda         HWT_T1
            ldx         #1
            jsr         HWT_STEP
            .byte       "task ", 0
:
            lda         #$80                                ; (From its first page)

@pages:
            ldy         HWT_T0                              ; (Task 0's: read before T changes)
            ldx         HWT_T1
            stx         T_REGISTER                          ; The task, and the bank in its bank register
            sty         RAM_BANK_REG
            ldx         #$A0
            jsr         HWT_PAGES                           ; (Seed: the bank ID, .Y)
            pha
            lda         #$F0
            sta         RAM_BANK_REG
            pla
            stz         T_REGISTER
            bcc         :+
            pha                                             ; A bad byte: told, and on from the next page
            jsr         HWT_MOD_FAULT
            pla
            bcs         @done
            inc
            cmp         #$A0
            bne         @pages
:
            bit         HWT_MODE
            bpl         @ok                                 ; (Quick: the first bank, in task 0)
            inc         HWT_T0                              ; Full: the next bank; then the next task
            lda         HWT_T0
            and         #$0F
            bne         @bank
            lda         HWT_T0
            sec
            sbc         #16
            sta         HWT_T0
            inc         HWT_T1
            lda         HWT_T1
            cmp         #16
            bne         @bank

@ok:
            clc

@done:
            rts

; ****************************************************************************
; Probe a RAM module (M, not in A, F or L): for a module that isn't found, or one that fails, which of its lines
; is at fault, by the card's pins (a stack of cards: the pin that doesn't reach the card above).  The module
; typed (0-E), its first bank in task 0: its data lines (J2 pins 1-8: walking ones and zeros; if every read is
; the same whatever is written, nothing answers: its select, power or R/W); then, if they're good, its address
; lines (J2 pins 12-24), its bank lines (J1 pins 9-12) and its task lines (J1 pins 5-8).  Then it reads the
; bank over and over, until a key: its select, J1 pin 18 + the module (nBRCm_S), pulses on each card it reaches.
HWT_T_MODPROBE:
            jsr         HWT_PRINT
            .byte       "module (0-E)? ", 0
            jsr         HWT_GETHEX
            bcs         :+
            cmp         #15
            bcc         @module
:
            lda         #' '                                ; (After the key's echo)
            jsr         HWT_PUTC
            jsr         HWT_FAIL
            .byte       "not a module (0-E)", 0
            rts

@module:
            sta         HWT_T2                              ; (The module)
            asl
            asl
            asl
            asl
            sta         HWT_T3                              ; (Its first bank)
            jsr         HWT_MP_DATA
            bcs         @hold                               ; (The rest needs its data lines)
            jsr         HWT_MP_ADDR
            jsr         HWT_MP_BANKS
            jsr         HWT_MP_TASKS

@hold:
            jsr         HWT_PRINT
            .byte       ASCII_CR, ASCII_LF, "  reading bank ", 0
            lda         HWT_T3
            jsr         HWT_HEX2
            jsr         HWT_PRINT
            .byte       " over and over (a key ends it): J1 pin ", 0
            jsr         HWT_MP_SELPIN
            jsr         HWT_PRINT
            .byte       " pulses on each card it reaches ... ", 0
            jsr         HWT_TX_IDLE                         ; (All of that sent first)
            lda         HWT_T3
            sta         RAM_BANK_REG
:
            lda         $8000
            lda         ACIA_R_STATUS
            and         #ACIA_STATUS_BIT_RDRF
            beq         :-
            lda         ACIA_R_DATA                         ; (The key: dropped)
            jsr         HWT_BANKS_F0
            jsr         HWT_PRINT
            .byte       "released ", 0
            rts

; The module's select pin: J1 pin 18 + the module, in decimal.  Modifies: .A, .Y
HWT_MP_SELPIN:
            lda         HWT_T2
            clc
            adc         #18
            ldy         #0
            jmp         HWT_DEC_AY

; A line: .X then " (pin " .Y ")", in decimal.  Preserves .X.  Modifies: .A, .Y
HWT_MP_PIN:
            phy
            txa
            ldy         #0
            jsr         HWT_DEC_AY
            jsr         HWT_PRINT
            .byte       " (pin ", 0
            pla
            ldy         #0
            jsr         HWT_DEC_AY
            lda         #')'
            jmp         HWT_PUTC

; A fault found: the test fails (no ok after it), and a list of lines starts.  Preserves .X, .Y
HWT_MP_BAD:
            lda         #1
            sta         HWT_FAIL1
            stz         HWT_T0                              ; (None of its lines listed yet: HWT_MP_SEP)
            rts

; Before a line in a list: ", " (or " " before the first).  Preserves .X, .Y.  Modifies: .A
HWT_MP_SEP:
            lda         HWT_T0
            beq         :+
            lda         #','
            jsr         HWT_PUTC
:
            lda         #' '
            inc         HWT_T0
            jmp         HWT_PUTC

; "good" if HWT_T4 and HWT_T5 (the bad lines) are both 0: Z = 1.  Modifies: .A
HWT_MP_GOOD:
            lda         HWT_T4
            ora         HWT_T5
            bne         :+
            jsr         HWT_PRINT
            .byte       " good", 0
            lda         #0
:
            rts

; The data lines, at $8000 of the module's first bank: each pattern written, then read back.  HWT_T4: the bits
; that read 0 where 1 was written; HWT_T5: 1 where 0 was; HWT_T6 <> 0: the reads weren't all the same.
; OUT: C = 1: not good (the rest isn't tested).  Modifies: .A, .X, .Y
HWT_MP_DATA:
            jsr         HWT_PRINT
            .byte       ASCII_CR, ASCII_LF, "  data lines (J2 pins 1-8):", 0
            stz         HWT_T4
            stz         HWT_T5
            stz         HWT_T6
            lda         HWT_T3
            sta         RAM_BANK_REG
            ldy         #0
@pattern:
            lda         HWT_MP_PATTERNS,Y
            sta         $8000
            lda         $8000
            sta         HWT_T1                              ; (What it read)
            cpy         #0
            bne         :+
            sta         HWT_T7                              ; (The first read)
:
            eor         HWT_T7                              ; (The bits that differ from the first read's)
            tsb         HWT_T6
            lda         HWT_MP_PATTERNS,Y                   ; Read 1 where 0 was written
            eor         #$FF
            and         HWT_T1
            tsb         HWT_T5
            lda         HWT_T1                              ; Read 0 where 1 was
            eor         #$FF
            and         HWT_MP_PATTERNS,Y
            tsb         HWT_T4
            iny
            cpy         #HWT_MP_NPATTERNS
            bne         @pattern
            lda         #$F0
            sta         RAM_BANK_REG
            lda         HWT_T6
            beq         :+
            jmp         @answers
:
            jsr         HWT_MP_BAD                          ; Every read the same: nothing answers
            jsr         HWT_PRINT
            .byte       " nothing answers: it reads ", 0
            lda         HWT_T7
            jsr         HWT_HEX2
            jsr         HWT_PRINT
            .byte       " whatever is written", ASCII_CR, ASCII_LF
            .byte       "    check its select, J1 pin ", 0
            jsr         HWT_MP_SELPIN
            jsr         HWT_PRINT
            .byte       " (nBRC", 0
            lda         HWT_T2
            ldy         #0
            jsr         HWT_DEC_AY
            jsr         HWT_PRINT
            .byte       "_S), and its card's jumper;", ASCII_CR, ASCII_LF
            .byte       "    J1 pins 13-14 (RWB, !RWB) and 15-17 (GND); J2 pins 9-11 (+5V)", 0
            sec
            rts

@answers:
            jsr         HWT_MP_GOOD
            beq         @good
            jsr         HWT_MP_BAD
            ldx         #0                                  ; Each bad line: " D3 (pin 4) reads 0"
@line:
            lda         HWT_T4
            ora         HWT_T5
            and         HWT_BITS,X
            beq         @next
            jsr         HWT_MP_SEP
            lda         #'D'
            jsr         HWT_PUTC
            txa
            inc
            tay
            jsr         HWT_MP_PIN
            lda         HWT_T4
            and         HWT_BITS,X
            beq         @reads1
            lda         HWT_T5
            and         HWT_BITS,X
            bne         @wrong
            jsr         HWT_PRINT
            .byte       " reads 0", 0
            bra         @next
@reads1:
            jsr         HWT_PRINT
            .byte       " reads 1", 0
            bra         @next
@wrong:
            jsr         HWT_PRINT
            .byte       " wrong", 0
@next:
            inx
            cpx         #8
            bne         @line
            sec
            rts

@good:
            clc
            rts

HWT_MP_PATTERNS:
            .byte       $01, $02, $04, $08, $10, $20, $40, $80
            .byte       $FE, $FD, $FB, $F7, $EF, $DF, $BF, $7F
            .byte       $00, $FF, $55, $AA
HWT_MP_NPATTERNS = * - HWT_MP_PATTERNS

; The address lines, A0-A12 (as POST's test): $8000 = 0, $8000 + 2^n = n + 1; line n is bad if $8000 + 2^n
; reads back wrong, or its write landed on $8000.  HWT_T4.HWT_T5: the bad lines.  Modifies: .A, .X, .Y
HWT_MP_ADDR:
            jsr         HWT_PRINT
            .byte       ASCII_CR, ASCII_LF, "  address lines (J2 pins 12-24):", 0
            stz         HWT_T4
            stz         HWT_T5
            lda         HWT_T3
            sta         RAM_BANK_REG
            stz         $8000
            ldx         #0                                  ; Pass 0 writes, pass 1 checks
@pass:
            lda         #1
            sta         HWT_Q                               ; (2^n)
            stz         HWT_Q + 1
            ldy         #1                                  ; (n + 1)
@line:
            lda         HWT_Q
            sta         HWT_P
            lda         HWT_Q + 1
            ora         #$80
            sta         HWT_P + 1
            tya
            cpx         #0
            bne         :+
            sta         (HWT_P)
            bra         @next
:
            cmp         $8000
            beq         @bad
            cmp         (HWT_P)
            beq         @next
@bad:
            lda         HWT_Q
            tsb         HWT_T4
            lda         HWT_Q + 1
            tsb         HWT_T5
@next:
            iny
            asl         HWT_Q
            rol         HWT_Q + 1
            lda         HWT_Q + 1
            cmp         #$20                                ; (Past A12)
            bne         @line
            inx
            cpx         #2
            bne         @pass
            lda         #$F0
            sta         RAM_BANK_REG
            jsr         HWT_MP_GOOD
            beq         @done
            jsr         HWT_MP_BAD
            ldx         #0                                  ; Each bad line: " A5 (pin 17)"
@each:
            lsr         HWT_T5
            ror         HWT_T4
            bcc         :+
            jsr         HWT_MP_SEP
            lda         #'A'
            jsr         HWT_PUTC
            txa
            clc
            adc         #12
            tay
            jsr         HWT_MP_PIN
:
            inx
            cpx         #13
            bne         @each
@done:
            rts

; The bank lines: banks (its first) ^ 8, ^ 4, ^ 2, ^ 1, then its first, each given its mark (the line, 0 for the
; first), then each read back: a line is bad if its bank doesn't keep its mark.  HWT_T4: the bad lines, as bank
; bits.  (On the V1 board bank bits 2 and 3 trade places: bit 2 is RAMB3, J1 pin 12.)  Modifies: .A, .X, .Y
HWT_MP_BANKS:
            jsr         HWT_PRINT
            .byte       ASCII_CR, ASCII_LF, "  bank lines (J1 pins 9-12):", 0
            stz         HWT_T4
            stz         HWT_T5
            ldx         #8
:
            txa
            eor         HWT_T3
            sta         RAM_BANK_REG
            stx         $8000
            txa
            lsr
            tax
            bne         :-
            lda         HWT_T3
            sta         RAM_BANK_REG
            stz         $8000
            ldx         #8
@check:
            txa
            eor         HWT_T3
            sta         RAM_BANK_REG
            txa
            cmp         $8000
            beq         :+
            tsb         HWT_T4
:
            txa
            lsr
            tax
            bne         @check
            lda         HWT_T3                              ; (Its first: still 0?  Else, whose mark)
            sta         RAM_BANK_REG
            lda         $8000
            and         #$0F
            tsb         HWT_T4
            lda         #$F0
            sta         RAM_BANK_REG
            jsr         HWT_MP_GOOD
            beq         @done
            jsr         HWT_MP_BAD
            ldx         #0                                  ; Each bad line: " RAMB3 (pin 12)"
@each:
            lda         HWT_T4
            and         HWT_BITS,X
            beq         :+
            jsr         HWT_MP_SEP
            jsr         HWT_PRINT
            .byte       "RAMB", 0
            phx
            ldy         HWT_MP_BANK_PINS,X
            lda         HWT_MP_BANK_NAMES,X
            tax
            jsr         HWT_MP_PIN
            plx
:
            inx
            cpx         #4
            bne         @each
@done:
            rts

HWT_MP_BANK_NAMES:  .byte   0, 1, 3, 2      ; (Bank bit n: the card's RAMBn, its J1 pin)
HWT_MP_BANK_PINS:   .byte   9, 10, 12, 11

; The task lines: tasks 8, 4, 2, 1, then 0, each with the module's first bank in its bank register, given its
; mark (the task), then each read back: a line is bad if its task doesn't keep its mark.  HWT_T4: the bad lines
; (T0-T3: J1 pins 5-8, the chips' A13-A16).  Every task's bank $F0 again after.  Modifies: .A, .X, .Y
HWT_MP_TASKS:
            jsr         HWT_PRINT
            .byte       ASCII_CR, ASCII_LF, "  task lines (J1 pins 5-8):", 0
            stz         HWT_T4
            stz         HWT_T5
            ldy         HWT_T3
            ldx         #8
:
            stx         T_REGISTER                          ; (Task .X: no stack or zero page)
            sty         RAM_BANK_REG
            stx         $8000
            txa
            lsr
            tax
            bne         :-
            stx         T_REGISTER                          ; ---- Task 0 (.X = 0)
            sty         RAM_BANK_REG
            stz         $8000
            ldx         #8
@check:
            stx         T_REGISTER                          ; ---- Task .X
            lda         $8000
            stz         T_REGISTER                          ; ---- Task 0
            stx         HWT_T7
            cmp         HWT_T7
            beq         :+
            txa
            tsb         HWT_T4
:
            txa
            lsr
            tax
            bne         @check
            lda         $8000                               ; (Task 0's: still 0?  Else, whose mark)
            and         #$0F
            tsb         HWT_T4
            jsr         HWT_BANKS_F0
            jsr         HWT_MP_GOOD
            beq         @done
            jsr         HWT_MP_BAD
            ldx         #0                                  ; Each bad line: " T2 (pin 7)"
@each:
            lda         HWT_T4
            and         HWT_BITS,X
            beq         :+
            jsr         HWT_MP_SEP
            lda         #'T'
            jsr         HWT_PUTC
            txa
            clc
            adc         #5
            tay
            jsr         HWT_MP_PIN
:
            inx
            cpx         #4
            bne         @each
@done:
            rts
