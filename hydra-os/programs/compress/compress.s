; ****************************************************************************
; compress [-d] - fd 0 to fd 1, packed: a compressed stream (docs/design/plans/COMPRESS.md), which compress -d, an fd
; opened with O_COMPRESS and the PC's compress.js unpack.  Packing, what comes on fd 0 is gathered a moment (GAP ticks
; for more, TURN in all: a file read in little pieces, as /pc's is, packs better in big ones) and then sent, so a slow
; line's other end is never far behind.  The work's the kernel's: COMPRESS makes fd 1 (-d: fd 0) a compressed stream, and this copies.
; -d ends at the stream's end: what comes after it on fd 0 isn't read.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"

            HYX2_PROGRAM "compress", main

F_D             = $01           ; -d
BUF_SIZE        = 1024          ; (A record's most: pack.s)
GAP             = 8
TURN            = 40

.bss
list:       .res        3                                   ; FD_WAIT's: fd 0
n:          .res        2                                   ; The bytes gathered
began:      .res        1                                   ; The tick count's low byte at the first
over:       .res        1                                   ; <> 0: fd 0's end came
buf:        .res        BUF_SIZE

.code
main:
            jsr         tl_start
            lda         (tl_arg)                            ; (No names: it's a filter)
            beq         :+
            jmp         tl_badusage
:
            lda         tl_flags
            and         #F_D
            bne         @unpack
            lda         #1
            ldx         #Z_WRITES
            jsr         COMPRESS
            bcs         @lost
            jsr         gather
            lda         #1                                  ; The stream's end
            ldx         #0
            jsr         COMPRESS
            bcs         @lost
            jmp         tl_end

@unpack:
            lda         #0
            ldx         #Z_READS
            jsr         COMPRESS
            bcs         @bad
            jsr         copy
            jmp         tl_end

@lost:
            jsr         out
            jmp         tl_end

@bad:
            jsr         in
            jmp         tl_end

; fd 0 to fd 1, gathered, to its end.  What stops it is said
gather:
            stz         over
            lda         #1
            sta         list
            stz         list + 1                            ; (fd 0)
@first:
            stz         n
            stz         n + 1
            jsr         where
            jsr         READ
            bcc         :+
            jmp         in
:
            jsr         some
            beq         @done                               ; (Its end)
            jsr         TICKS
            sta         began
@more:
            jsr         where                               ; Room for more?
            lda         r1
            ora         r1 + 1
            beq         @send
            lda         #0
            jsr         READ_NOW
            bcc         @got
            cmp         #E_AGAIN
            bne         @failed
            jsr         TICKS                               ; None now: a moment more, unless it's had its turn
            sec
            sbc         began
            cmp         #TURN
            bcs         @send
            LDR         r0, list
            lda         #GAP
            ldx         #0
            jsr         FD_WAIT
            bcs         @send
            bne         @more
            bra         @send

@got:
            jsr         some
            bne         @more
            inc         over
@send:
            LDR         r0, buf
            MOVR        r1, n
            lda         #1
            jsr         tl_wrall
            bcc         :+
            jmp         out
:
            lda         over
            beq         @first
@done:
            rts

@failed:                                                    ; (What came before it goes first)
            pha
            LDR         r0, buf
            MOVR        r1, n
            lda         #1
            jsr         tl_wrall
            pla
            jmp         in

; r0, r1 = the room left in buf after n; .A = 0
where:
            clc
            lda         #<buf
            adc         n
            sta         r0
            lda         #>buf
            adc         n + 1
            sta         r0 + 1
            sec
            lda         #<BUF_SIZE
            sbc         n
            sta         r1
            lda         #>BUF_SIZE
            sbc         n + 1
            sta         r1 + 1
            lda         #0
            rts

; .A/.X bytes more in buf.  OUT: Z = 1: none
some:
            sta         r0
            stx         r0 + 1
            clc
            adc         n
            sta         n
            txa
            adc         n + 1
            sta         n + 1
            lda         r0
            ora         r0 + 1
            rts

; fd 0, unpacked, to fd 1, to its end.  What stops it is said
copy:
            LDR         r0, buf
            LDR         r1, BUF_SIZE
            lda         #0
            jsr         READ
            bcs         @in
            sta         r1
            stx         r1 + 1
            ora         r1 + 1
            beq         @done
            LDR         r0, buf
            lda         #1
            jsr         tl_wrall
            bcc         copy
            jmp         out

@in:
            cmp         #E_INVAL                            ; Not a stream, or not all of one
            beq         @other
            cmp         #E_IO
            bne         in
            LDR         r0, s_bad
            jmp         tl_warn

@other:
            LDR         r0, s_not
            jmp         tl_warn

@done:
            rts

; Error .A about fd 0, or fd 1, said
in:
            pha
            LDR         r0, s_in
            bra         :+
out:
            cmp         #E_PIPE                             ; (Its reader has all it wanted: not said, as toollib's
            beq         :++                                 ;   tl_flush)
            pha
            LDR         r0, s_out
:
            pla
            jmp         tl_err
:
            LDR         r0, tl_s_werr
            lda         #1
            jmp         EXITS

.rodata
s_in:       .byte       "fd 0", 0
s_out:      .byte       "fd 1", 0
s_not:      .byte       "not a compressed stream", 0
s_bad:      .byte       "the stream is damaged, or its end is missing", 0
tl_name:    .byte       "compress", 0
tl_flagset: .byte       "d", 0
tl_usage:   .byte       "compress [-d] <in >out", 0

.include "toollib.s"
