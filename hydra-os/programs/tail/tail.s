; ****************************************************************************
; tail [-N | +N | -n N | -n +N] [-f] [file] - the file's last N lines (10; none: fd 0's), or with a + all of it from line N
; on.  -f: then what's added to it, as it comes, till Ctrl-C (looked for twice a second; not fd 0's, whose end is the
; end).  For the last lines it's read into memory past the break, 16K of it
; at most (the older half let go when it's full), and its last lines found there.  A file that can't be read is said
; ("tail: name: why"), and tail ends with code 1.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"

            HYX2_PROGRAM "tail", main

WINDOW          = 16384         ; The bytes kept ...
HALF            = WINDOW / 2    ;   and how many go when it's full

.zeropage
base:       .res        2                                   ; Where the bytes are ...
p:          .res        2                                   ;   where the next goes

.bss
len:        .res        2                                   ; The bytes kept
found:      .res        2                                   ; (The new lines found, from the end)

NL_TAIL         = 1
.include "../../lib/nlines.s"

.code
main:
            jsr         nl_args
            jsr         tl_count                            ; (One file, or none)
            cmp         #2
            bcc         :+
            jmp         tl_badusage

:
            LDR         tl_iname, tl_s_stdin                ; The input
            stz         r0
            stz         r0 + 1
            lda         (tl_arg)
            beq         @stdin
            MOVR        tl_iname, tl_arg
            MOVR        r0, tl_arg
            bra         @open
@stdin:
            stz         nl_follow
@open:
            jsr         tl_inopen
            bcc         :+
            jmp         @failed

:
            lda         nl_plus
            bne         @from
            stz         r0                                  ; The memory: WINDOW bytes past the break
            stz         r0 + 1
            jsr         BREAK
            MOVR        base, r0
            clc
            lda         r0 + 1
            adc         #>WINDOW
            sta         r0 + 1
            jsr         BREAK
            bcs         @failed
            MOVR        p, base
            stz         len
            stz         len + 1
@read:
            jsr         tl_getc
            bcs         @end
            sta         (p)
            inc         p
            bne         :+
            inc         p + 1
:
            inc         len
            bne         @read
            inc         len + 1
            lda         len + 1
            cmp         #>WINDOW
            bne         @read
            jsr         halve
            bra         @read

@end:
            jsr         last
@follow:                                                    ; -f: what's added, now and then
            lda         nl_follow
            beq         @done
            lda         tl_code                             ; (It can't be read: no more)
            bne         @done
            jsr         tl_flush
            lda         #TICK_HZ / 2
            ldx         #0
            jsr         SLEEP
            bcs         @done                               ; (A note)
            jsr         rest
            bra         @follow
@done:
            jsr         tl_inclose
            jmp         tl_end

@from:                                                      ; +N: past N - 1 lines, then the rest
            lda         nl_lines
            bne         :+
            lda         nl_lines + 1                        ; (0: as 1)
            beq         @all
            dec         nl_lines + 1
:
            dec         nl_lines
            lda         nl_lines
            ora         nl_lines + 1
            beq         @all
:
            jsr         tl_getc
            bcs         @follow
            cmp         #LF
            bne         :-
            bra         @from
@all:
            jsr         rest
            bra         @follow

@failed:
            pha
            MOVR        r0, tl_iname
            pla
            jsr         tl_err
            jmp         tl_end

; What's left of the input, shown
rest:
            jsr         tl_getc
            bcs         @done
            jsr         tl_putc
            bra         rest
@done:
            rts

; The older half let go: the newer moved down to base
halve:
            MOVR        r0, base
            clc
            lda         base
            sta         r1
            lda         base + 1
            adc         #>HALF
            sta         r1 + 1
            ldx         #>HALF
            ldy         #0
:
            lda         (r1),Y
            sta         (r0),Y
            iny
            bne         :-
            inc         r0 + 1
            inc         r1 + 1
            dex
            bne         :-
            LDR         len, HALF
            clc
            lda         base
            sta         p
            lda         base + 1
            adc         #>HALF
            sta         p + 1
            rts

; The last lines of what's kept, shown: back from its end (a new line at its very end not counted) to the new
; line before them
last:
            lda         len                                 ; (p: its end)
            ora         len + 1
            beq         @done
            lda         nl_lines                            ; (None wanted)
            ora         nl_lines + 1
            beq         @done
            stz         found
            stz         found + 1
            jsr         back                                ; (Its last byte: a new line doesn't count)
            lda         (p)
            cmp         #LF
            beq         @look
            jsr         fwd
@look:
            lda         p                                   ; At its start: all of it
            cmp         base
            bne         :+
            lda         p + 1
            cmp         base + 1
            beq         @show
:
            jsr         back
            lda         (p)
            cmp         #LF
            bne         @look
            inc         found
            bne         :+
            inc         found + 1
:
            lda         found
            cmp         nl_lines
            bne         @look
            lda         found + 1
            cmp         nl_lines + 1
            bne         @look
            jsr         fwd                                 ; (Past that new line)
@show:
            clc                                             ; From p to the end (r0: base + len)
            lda         base
            adc         len
            sta         r0
            lda         base + 1
            adc         len + 1
            sta         r0 + 1
@byte:
            lda         p
            cmp         r0
            bne         :+
            lda         p + 1
            cmp         r0 + 1
            beq         @done
:
            lda         (p)
            jsr         tl_putc
            jsr         fwd
            bra         @byte

@done:
            rts

; p one back, or one on
back:
            lda         p
            bne         :+
            dec         p + 1
:
            dec         p
            rts

fwd:
            inc         p
            bne         :+
            inc         p + 1
:
            rts

.rodata
tl_name:    .byte       "tail", 0
tl_flagset: .byte       0
tl_usage:   .byte       "tail [-N | +N | -n N | -n +N] [-f] [file]", 0

.include "toollib.s"
