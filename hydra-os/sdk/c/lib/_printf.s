;
; _printf: the C library's printf (the base's: ../../../../base/sdk/c/lib/printf.inc, cc65's altered), with the
; Hydra's numbers (num.h) too, written by the numbers library (DISPLAY).
;
; %N, a number (a num_t*: its bytes in the stored format), in the base; and a base in braces right after the %, for %N
; and C's integers (d i u o x X) alike: %{x}N, %{#b}d, %{c}ld, %{16r}u; %{}N the base; %{*}N, the base a string from
; the arguments (before a * width's).  The width, - and 0 pad the whole text (0's zeros after its sign), a + or a space
; is put before a number not below 0, and a precision is passed over (a number is written whole).  The text is written
; into printf's bank (numcall.s's: 8K at most) and out from there 20 bytes at a time, so a number of any length is
; written; its number must be below $8000.  A number that can't be written (a base that isn't one, bytes that aren't a
; number): nothing written for it.

PRINTF_NUMBERS  = 1                     ; (printf.inc calls ReadBase, NumArg, IntSigned and IntUnsigned, below)

        .include        "hydra.inc"
        .include        "numbers.inc"
        .include        "printf.inc"

        .import         __num_ready, __num_xcall, __num_entry, __num_tbank

RAM_BANK        = $00                   ; The bank at $8000-$9FFF (hydra.h's hy_bank)
BASE_ROOM       = 96                    ; A base string at most, its 0 too (the library's BASE_MAX)

.code

; A base in braces, Format at its {: past the }, HaveBase $FF and BaseAt its string (0: the base, {}).  {*}: the
; string's address from the arguments.  A string longer than BASE_ROOM - 1 is cut (not a base); with no }, the
; rest of the format is.  OUT: .X = $FF, .Y = 0 (ReadFlags')

ReadBase:
        jsr     IncFormatPtr            ; (Past the {)
        dec     HaveBase
        ldy     #0
        lda     (Format),y
        cmp     #'*'
        bne     @L1
        iny
        lda     (Format),y
        cmp     #'}'
        bne     @L1
        jsr     IncFormatPtr            ; {*}
        jsr     IncFormatPtr
        jsr     GetIntArg
        sta     BaseAt
        stx     BaseAt+1
        bra     @L5

@L1:    ldx     #0                      ; Its characters, to its }
@L2:    ldy     #0
        lda     (Format),y
        beq     @L4                     ; (The format's end)
        jsr     IncFormatPtr
        cmp     #'}'
        beq     @L4
        cpx     #BASE_ROOM - 1
        bcs     @L2                     ; (Too long: cut)
        sta     BaseBuf,x
        inx
        bra     @L2
@L4:    stz     BaseBuf,x
        txa
        beq     @L5                     ; ({}: the base)
        lda     #<BaseBuf
        sta     BaseAt
        lda     #>BaseBuf
        sta     BaseAt+1
@L5:    ldx     #$FF
        ldy     #0
        rts

; %N: the number at the argument

NumArg: jsr     GetIntArg
        sta     r0
        stx     r0+1
        lda     AddSign                 ; (A + or a space before it, if it's not below 0: by its
        ora     AddBlank                ;   real part's sign, KIND's)
        beq     NumShow
        lda     #<(NUM_KIND - NUM_INIT)
        sta     __num_entry
        lda     #0
        tax
        tay
        jsr     __num_xcall
        bcs     NumFail
        txa
        bmi     NumShow
        jsr     SetLeader
        bra     NumShow

NumFail:
        jmp     MainLoop                ; (Nothing written)

; %{base}d (or i), an int or a long; %{base}u (or o, x, X), unsigned: made a number (FROM_INT, in Buf)

IntSigned:
        jsr     GetSignedArg
        ldy     sreg+1                  ; (A + or a space before it, if it's not below 0)
        bmi     @L1
        pha
        phx
        jsr     SetLeader
        plx
        pla
@L1:    ldy     #1
        bra     IntNum
IntUnsigned:
        jsr     GetUnsignedArg
        ldy     #0
IntNum: sty     FromSigned
        sta     r0
        stx     r0+1
        lda     sreg
        sta     r1
        lda     sreg+1
        sta     r1+1
        lda     #<Buf
        sta     r2
        lda     #>Buf
        sta     r2+1
        lda     #20
        sta     r3
        stz     r3+1
        lda     #<(NUM_FROM_INT - NUM_INIT)
        sta     __num_entry
        lda     #0
        tax
        ldy     FromSigned
        jsr     __num_xcall
        bcs     NumFail
        lda     #<Buf
        sta     r0
        lda     #>Buf
        sta     r0+1

; The number at r0 written (DISPLAY) in BaseAt's base into printf's bank, at $8000, then out 20 bytes at a time
; through Buf, padded

NumShow:
        jsr     __num_ready
        bcs     NumFail
        lda     BaseAt
        sta     r4
        lda     BaseAt+1
        sta     r4+1
        stz     r2                      ; (Its text at $8000, 8K at most)
        lda     #$80
        sta     r2+1
        stz     r3
        lda     #$20
        sta     r3+1
        lda     #<(NUM_DISPLAY - NUM_INIT)
        sta     __num_entry
        lda     RAM_BANK                ; (printf's bank the caller's: the library writes there)
        sta     NumBank
        lda     __num_tbank
        sta     RAM_BANK
        lda     #0
        tax
        tay
        jsr     __num_xcall
        sta     NumLeft
        stx     NumLeft+1
        ldy     $8000                   ; (Its first character)
        lda     NumBank
        sta     RAM_BANK
        bcc     @L1
        jmp     MainLoop                ; (Nothing written)

@L1:    stz     NumAt                   ; The text, from $8000
        lda     #$80
        sta     NumAt+1
        lda     PadChar
        cmp     #'0'
        bne     @L3
        cpy     #'-'                    ; 0's zeros go after a -: it's the leader, and the text what's past it
        bne     @L3
        sty     Leader
        inc     NumAt
        lda     NumLeft
        bne     @L2
        dec     NumLeft+1
@L2:    dec     NumLeft

@L3:    lda     NumLeft                 ; The padding: the width less the text and its leader
        ldx     NumLeft+1
        ldy     #0
        jsr     Less
        lda     Leader
        beq     @L4
        lda     #1
        ldx     #0
        jsr     Less
@L4:    lda     PadChar                 ; Spaces, the leader, or 0's zeros after it
        cmp     #'0'
        beq     @L5
        lda     LeftJust
        bne     @L5
        jsr     OutputPadding
@L5:    lda     Leader
        beq     @L10
        jsr     Output1
@L10:   lda     LeftJust
        bne     @Chunk
        jsr     OutputPadding           ; (Width is 0 if they were spaces)

@Chunk: lda     NumLeft
        ora     NumLeft+1
        beq     @Done
        ldx     #20                     ; 20 bytes, or what's left
        lda     NumLeft+1
        bne     @L6
        lda     NumLeft
        cmp     #20
        bcs     @L6
        tax
@L6:    stx     ArgLen
        stz     ArgLen+1
        lda     NumAt
        sta     ptr1
        lda     NumAt+1
        sta     ptr1+1
        lda     RAM_BANK
        sta     NumBank
        lda     __num_tbank
        sta     RAM_BANK
        ldy     #0
@L7:    lda     (ptr1),y
        sta     Buf,y
        iny
        dex
        bne     @L7
        lda     NumBank
        sta     RAM_BANK
        lda     NumAt                   ; (On past them)
        clc
        adc     ArgLen
        sta     NumAt
        bcc     @L8
        inc     NumAt+1
@L8:    lda     NumLeft
        sec
        sbc     ArgLen
        sta     NumLeft
        bcs     @L9
        dec     NumLeft+1
@L9:    lda     #<Buf
        sta     Str
        lda     #>Buf
        sta     Str+1
        jsr     OutputArg
        bra     @Chunk

@Done:  lda     LeftJust
        beq     @L11
        jsr     OutputPadding
@L11:   jmp     MainLoop

; Leader = a + (AddSign) or a space (AddBlank), or 0

SetLeader:
        ldx     #0
        lda     AddBlank
        beq     @L1
        ldx     #' '
@L1:    lda     AddSign
        beq     @L2
        ldx     #'+'
@L2:    stx     Leader
        rts

; ----------------------------------------------------------------------------
; Its data, after printf.inc's

.bss
; The Hydra's numbers: a base in braces, its string; FROM_INT's .Y; the text in printf's bank, what's left of it and
; where; the caller's bank
BaseBuf:        .res    BASE_ROOM
FromSigned:     .res    1
NumLeft:        .res    2
NumAt:          .res    2
NumBank:        .res    1
