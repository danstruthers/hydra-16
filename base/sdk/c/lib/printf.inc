;
; printf.inc: _printf, the basic layer for all printf type functions.
;
; Ullrich von Bassewitz, 2000-10-21
;
; Altered for the Hydra-16 (the C library, sdk/c/README.md).  C's conversions are cc65's, but for an integer's zeros,
; which are C's (HaveInt): 0's and a precision's go between its sign or 0x and its digits (cc65 put them before the
; sign, and cut the digits to the precision); a precision turns 0 off, and so does -.  The flags may come in any order.
; A width from the arguments below 0 is a - and the width, and a precision below 0 none.  %#x of 0 is 0 (cc65 had 0x0);
; %p of a null pointer is still 0x0.
;
; _printf.s is this, and a system's own _printf.s can be this and more: with PRINTF_NUMBERS set before it's included, a
; base in braces after the % (ReadBase), %N (NumArg) and an integer in a base (IntSigned, IntUnsigned) go to routines
; in the file that includes it (HydraOS's: ../../../../hydra-os/sdk/c/lib/_printf.s).

        .include        "zeropage.inc"

        .export         __printf

        .import         popax, pushax, pusheax, decsp6, push1, axlong, axulong, negax
        .import         _ltoa, _ultoa
        .import         _strlower, _strlen

        .macpack        generic
        .macpack        cpu

; ----------------------------------------------------------------------------
; We will store variables into the register bank in the zeropage. Define
; equates for these variables.

ArgList         = regbank+0             ; Argument list pointer
Format          = regbank+2             ; Format string
OutData         = regbank+4             ; Function parameters

; ----------------------------------------------------------------------------
; Other zero page cells

Base            = ptr1
FSave           = ptr1
FCount          = ptr2

.code

; ----------------------------------------------------------------------------
; Get one character from the format string, and increment the pointer. Will
; return zero in .Y.

GetFormatChar:
        ldy     #0
        .if (.cpu .bitand ::CPU_ISET_65SC02)
        lda     (Format)
        .else
        lda     (Format),y
        .endif
IncFormatPtr:
        inc     Format
        bne     @L1
        inc     Format+1
@L1:    rts

; ----------------------------------------------------------------------------
; Output a pad character: outfunc (d, &padchar, 1)

OutputPadChar:
        lda     PadChar

; ----------------------------------------------------------------------------
; Call the output function with one character in .A

Output1:
        sta     CharArg
        jsr     PushOutData
        lda     #<CharArg
        ldx     #>CharArg
        jsr     pushax
        jsr     push1
        jmp     CallOutFunc     ; fout (OutData, &CharArg, 1)

; ----------------------------------------------------------------------------
; Decrement the argument list pointer by 2

DecArgList2:
        lda     ArgList
        sub     #2
        sta     ArgList
        bcs     @L1
        dec     ArgList+1
@L1:    rts

; ----------------------------------------------------------------------------
; Get an unsigned int or long argument depending on the IsLong flag.

GetUnsignedArg:
        lda     IsLong                  ; Check flag
        bne     GetLongArg              ; Long sets all
        jsr     GetIntArg               ; Get an integer argument
        jmp     axulong                 ; Convert to unsigned long

; ----------------------------------------------------------------------------
; Get an signed int or long argument depending on the IsLong flag.

GetSignedArg:
        lda     IsLong                  ; Check flag
        bne     GetLongArg              ; Long sets all
        jsr     GetIntArg               ; Get an integer argument
        jmp     axlong                  ; Convert to long

; ----------------------------------------------------------------------------
; Get a long argument from the argument list. Returns 0 in .Y.

GetLongArg:
        jsr     GetIntArg               ; Get high word
        sta     sreg
        stx     sreg+1

; Run into GetIntArg fetching the low word

; ----------------------------------------------------------------------------
; Get an integer argument from the argument list. Returns 0 in .Y.

GetIntArg:
        jsr     DecArgList2
        ldy     #1
        lda     (ArgList),y
        tax
        dey
        .if (.cpu .bitand ::CPU_ISET_65SC02)
        lda     (ArgList)
        .else
        lda     (ArgList),y
        .endif
        rts

; ----------------------------------------------------------------------------
; Read an integer from the format string. Will return zero in .Y.

ReadInt:
        ldy     #0
        sty     ptr1
        sty     ptr1+1                  ; Start with zero
@Loop:  lda     (Format),y              ; Get format string character
        sub     #'0'                    ; Make number from ascii digit
        bcc     @L9                     ; Jump if done
        cmp     #9+1
        bcs     @L9                     ; Jump if done

; Skip the digit character

        jsr     IncFormatPtr

; Add the digit to the value we have in ptr1

        pha                             ; Save digit value
        lda     ptr1
        ldx     ptr1+1
        asl     a
        rol     ptr1+1                  ; * 2
        asl     a
        rol     ptr1+1                  ; * 4, assume carry clear
        adc     ptr1
        sta     ptr1
        txa
        adc     ptr1+1
        sta     ptr1+1                  ; * 5
        asl     ptr1
        rol     ptr1+1                  ; * 10, assume carry clear
        pla
        adc     ptr1                    ; Add digit value
        sta     ptr1
        bcc     @Loop
        inc     ptr1+1
        bcs     @Loop                   ; Branch always

; We're done converting

@L9:    lda     ptr1
        ldx     ptr1+1                  ; Load result
        rts


; ----------------------------------------------------------------------------
; Put a character into the argument buffer and increment the buffer index

PutBuf: ldy     BufIdx
        inc     BufIdx
        sta     Buf,y
        rts

; ----------------------------------------------------------------------------
; Get a pointer to the current buffer end and push it onto the stack

PushBufPtr:
        lda     #<Buf
        ldx     #>Buf
        add     BufIdx
        bcc     @L1
        inx
@L1:    jmp     pushax

; ----------------------------------------------------------------------------
; Push OutData onto the software stack

PushOutData:
        lda     OutData
        ldx     OutData+1
        jmp     pushax

; ----------------------------------------------------------------------------
; Width or Prec (.Y = 0 or Prec - Width) less .AX, 0 at the least

Less:   sta     ptr1
        stx     ptr1+1
        lda     Width,y
        sub     ptr1
        tax
        lda     Width+1,y
        sbc     ptr1+1
        bcs     @L1
        lda     #0
        tax
@L1:    sta     Width+1,y
        txa
        sta     Width,y
        rts

; ----------------------------------------------------------------------------
; Output Width pad characters (Width is 0 after)

PadLoop:
        dec     Width
        jsr     OutputPadChar
OutputPadding:
        lda     Width
        bne     PadLoop
        dec     Width+1                 ; (Below 0: that was all)
        bpl     PadLoop
        stz     Width+1
        rts

; ----------------------------------------------------------------------------
; Output the argument itself: outfunc (d, str, arglen);
;

OutputArg:
        jsr     PushOutData
        lda     Str
        ldx     Str+1
        jsr     pushax
        lda     ArgLen
        ldx     ArgLen+1
        jsr     pushax
        jmp     CallOutFunc

; ----------------------------------------------------------------------------
; ltoa: Wrapper for _ltoa that pushes all arguments

ltoa:   sty     Base                    ; Save base
        jsr     pusheax                 ; Push value
        jsr     PushBufPtr              ; Push the buffer pointer...
        lda     Base                    ; Restore base
        jmp     _ltoa                   ; ultoa (l, s, base);


; ----------------------------------------------------------------------------
; ultoa: Wrapper for _ultoa that pushes all arguments

ultoa:  sty     Base                    ; Save base
        jsr     pusheax                 ; Push value
        jsr     PushBufPtr              ; Push the buffer pointer...
        lda     Base                    ; Restore base
        jmp     _ultoa                  ; ultoa (l, s, base);


; ----------------------------------------------------------------------------
;

__printf:

; Save the register bank variables into the save area

        pha                             ; Save low byte of ap
        ldy     #5
Save:   lda     regbank,y
        sta     RegSave,y
        dey
        bpl     Save
        pla                             ; Restore low byte of ap

; Get the parameters from the stack

        sta     ArgList                 ; Argument list pointer
        stx     ArgList+1

        jsr     popax                   ; Format string
        sta     Format
        stx     Format+1

        jsr     popax                   ; Output descriptor
        sta     OutData
        stx     OutData+1

; Initialize the output counter in the output descriptor to zero

        lda     #0
        .if (.cpu .bitand ::CPU_ISET_65SC02)
        sta     (OutData)
        ldy     #$01
        sta     (OutData),y
        .else
        tay
        sta     (OutData),y
        iny
        sta     (OutData),y
        .endif

; Get the output function from the output descriptor and remember it

        iny
        lda     (OutData),y
        sta     CallOutFunc+1
        iny
        lda     (OutData),y
        sta     CallOutFunc+2

; Start parsing the format string

MainLoop:
        lda     Format                  ; Remember current format pointer
        sta     FSave
        lda     Format+1
        sta     FSave+1

        ldy     #0                      ; Index
@L1:    lda     (Format),y              ; Get next char
        beq     @L2                     ; Jump on end of string
        cmp     #'%'                    ; Format spec?
        beq     @L2
        iny                             ; Bump pointer
        bne     @L1
        inc     Format+1                ; Bump high byte of pointer
        bne     @L1                     ; Branch always

; Found a '%' character or end of string. Update the Format pointer so it is
; current (points to this character).

@L2:    tya                             ; Low byte of offset
        add     Format
        sta     Format
        bcc     @L3
        inc     Format+1

; Calculate, how many characters must be output. Beware: This number may
; be zero. .A still contains the low byte of the pointer.

@L3:    sub     FSave
        sta     FCount
        lda     Format+1
        sbc     FSave+1
        sta     FCount+1
        ora     FCount                  ; Is the result zero?
        beq     @L4                     ; Jump if yes

; Output the characters that we have until now. To make the call to out
; faster, build the stack frame by hand (don't use pushax)

        jsr     decsp6                  ; 3 args
        ldy     #5
        lda     OutData+1
        sta     (sp),y
        dey
        lda     OutData
        sta     (sp),y
        dey
        lda     FSave+1
        sta     (sp),y
        dey
        lda     FSave
        sta     (sp),y
        dey
        lda     FCount+1
        sta     (sp),y
        dey
        lda     FCount
        .if (.cpu .bitand ::CPU_ISET_65SC02)
        sta     (sp)
        .else
        sta     (sp),y
        .endif
        jsr     CallOutFunc             ; Call the output function

; We're back from out(), or we didn't call it. Check for end of string.

@L4:    jsr     GetFormatChar           ; Get one char, zero in .Y
        tax                             ; End of format string reached?
        bne     NotDone                 ; End not reached

; End of format string reached. Restore the zeropage registers and return.

        ldx     #5
Rest:   lda     RegSave,x
        sta     regbank,x
        dex
        bpl     Rest
        rts

; Still a valid format character. Check for '%' and a '%%' sequence. Output
; anything that is not a format specifier. On intro, .Y is zero.

NotDone:
        cmp     #'%'
        bne     @L1
        lda     (Format),y              ; Check for "%%"
        cmp     #'%'
        bne     FormatSpec              ; Jump if really a format specifier
        jsr     IncFormatPtr            ; Skip the second '%'
@L1:    jsr     Output1                 ; Output the character...
        jmp     MainLoop                ; ...and continue

; We have a real format specifier
; Format is: %[flags][width][.precision][mod]type
; .Y is zero on entry.

FormatSpec:

; Initialize the flags

        lda     #0
        ldx     #FormatVarSize-1
@L1:    sta     FormatVars,x
        dex
        bpl     @L1

        .ifdef  PRINTF_NUMBERS

; A base in braces (HydraOS's)

        lda     (Format),y
        cmp     #'{'
        bne     ReadFlags
        jsr     ReadBase                ; (.X $FF and .Y 0 again)

        .endif

; Start with reading the flags if there are any. .X is $FF which is used
; for "true"

ReadFlags:
        lda     (Format),y              ; Get next char...
        cmp     #'-'
        bne     @L1
        stx     LeftJust
        beq     @L4

@L1:    cmp     #'+'
        bne     @L2
        stx     AddSign
        beq     @L4

@L2:    cmp     #' '
        bne     @L3
        stx     AddBlank
        beq     @L4

@L3:    cmp     #'#'
        bne     ReadPadding
        stx     AltForm

@L4:
NextFlag:
        jsr     IncFormatPtr
        bra     ReadFlags               ; ...and start over

; A 0 is a flag too. .Y is still zero if we come here.

ReadPadding:
        cmp     #'0'
        bne     ReadWidth
        sta     PadChar
        bra     NextFlag

; Read the width. Even here, .Y is still zero. .A contains the current character
; from the format string.

ReadWidth:
        cmp     #'*'
        bne     @L1
        jsr     IncFormatPtr
        jsr     GetIntArg               ; Width is an additional argument
        cpx     #$80
        bcc     @L2
        dec     LeftJust                ; Below 0: a - and the width
        jsr     negax
        bra     @L2

@L1:    jsr     ReadInt                 ; Read integer from format string...
@L2:    sta     Width
        stx     Width+1                 ; ...and remember in Width

; The pad char: a space, or 0 with no -

        lda     PadChar
        beq     @L3
        lda     LeftJust
        beq     @L4
@L3:    lda     #' '
        sta     PadChar
@L4:

; Read the precision. Even here, .Y is still zero.

        dey
        sty     Prec+1                  ; Below 0: no precision given
        iny
        lda     (Format),y              ; Load next format string char
        cmp     #'.'                    ; Precision given?
        bne     ReadMod                 ; Branch if no precision given

ReadPrec:
        jsr     IncFormatPtr            ; Skip the '.'
        lda     (Format),y
        cmp     #'*'                    ; Variable precision?
        bne     @L1
        jsr     IncFormatPtr            ; Skip the '*'
        jsr     GetIntArg               ; Get integer argument (below 0: none)
        bra     @L2

@L1:    jsr     ReadInt                 ; Read integer from format string
@L2:    sta     Prec
        stx     Prec+1

; Read the modifiers. .Y is still zero.

ReadMod:
        lda     (Format),y
        cmp     #'z'                    ; size_t - same as unsigned
        beq     @L2
        cmp     #'h'                    ; short - same as int
        beq     @L2
        cmp     #'t'                    ; ptrdiff_t - same as int
        beq     @L2
        cmp     #'j'                    ; intmax_t/uintmax_t - same as long
        beq     @L1
        cmp     #'L'                    ; long double
        beq     @L1
        cmp     #'l'                    ; long int
        bne     DoFormat
@L1:    lda     #$FF
        sta     IsLong
@L2:    jsr     IncFormatPtr
        jmp     ReadMod

; Initialize the argument buffer pointers. We use a static buffer (ArgBuf) to
; assemble strings. A zero page index (BufIdx) is used to keep the current
; write position. A pointer to the buffer (Str) is used to point to the
; argument in case we will not use the buffer but a user-supplied string.
; .Y is zero when we come here.

DoFormat:
        sty     BufIdx                  ; Clear BufIdx
        ldx     #<Buf
        stx     Str
        ldx     #>Buf
        stx     Str+1

; Skip the current format character, then check it (current char in .A)

        jsr     IncFormatPtr

        .ifdef  PRINTF_NUMBERS

; A number (HydraOS's), or an integer in a base in braces?

        cmp     #'N'
        bne     @N1
        jmp     NumArg
@N1:    ldx     HaveBase
        beq     @N3
        cmp     #'d'
        beq     @N2
        cmp     #'i'
        bne     @N4
@N2:    jmp     IntSigned
@N4:    cmp     #'u'
        beq     @N5
        cmp     #'o'
        beq     @N5
        cmp     #'x'
        beq     @N5
        cmp     #'X'
        bne     @N3
@N5:    jmp     IntUnsigned
@N3:

        .endif

; Is it a character?

        cmp     #'c'
        bne     CheckInt

; It is a character

        jsr     GetIntArg               ; Get the argument (promoted to int)
        sta     Buf                     ; Place it into the buffer
        ldx     #0
        lda     #1                      ; Buffer length is 1
        jmp     HaveArg1

; Is it an integer?

CheckInt:
        cmp     #'d'
        beq     @L1
        cmp     #'i'
        bne     CheckCount

; It is an integer

@L1:    ldx     #0
        lda     AddBlank                ; Add a blank for positives?
        beq     @L2                     ; Jump if no
        ldx     #' '
@L2:    lda     AddSign                 ; Add a plus for positives (precedence)?
        beq     @L3
        ldx     #'+'
@L3:    stx     Leader

; Integer argument

        jsr     GetSignedArg            ; Get argument as a long
        ldy     sreg+1                  ; Check sign
        bmi     @Int1
        ldy     Leader
        beq     @Int1
        sty     Buf
        inc     BufIdx

@Int1:  ldy     #10                     ; Base
        jsr     ltoa                    ; Push arguments, call _ltoa
        jmp     HaveInt

; Is it a count pseudo format?

CheckCount:
        cmp     #'n'
        bne     CheckOctal

; It is a count pseudo argument

        jsr     GetIntArg
        sta     ptr1
        stx     ptr1+1                  ; Get user supplied pointer
        .if (.cpu .bitand ::CPU_ISET_65SC02)
        lda     (OutData)             ; Low byte of OutData->ccount
        sta     (ptr1)
        ldy     #1
        .else
        ldy     #0
        lda     (OutData),y             ; Low byte of OutData->ccount
        sta     (ptr1),y
        iny
        .endif
        lda     (OutData),y             ; High byte of OutData->ccount
        sta     (ptr1),y
        jmp     MainLoop                ; Done

; Check for an octal digit

CheckOctal:
        cmp     #'o'
        bne     CheckPointer

; Integer in octal representation

        jsr     GetUnsignedArg          ; Get argument as an unsigned long
        ldy     AltForm                 ; Alternative form?
        beq     @Oct1                   ; Jump if no
        pha                             ; Save low byte of value
        stx     tmp1
        ora     tmp1
        ora     sreg
        ora     sreg+1                  ; Check if value != 0 (0 is a 0 already)
        beq     @Oct0
        lda     #'0'
        jsr     PutBuf
@Oct0:  pla                             ; Restore low byte

@Oct1:  ldy     #8                      ; Load base
        jsr     ultoa                   ; Push arguments, call _ultoa
        jmp     HaveInt

; Check for a pointer specifier (%p)

CheckPointer:
        cmp     #'p'
        bne     CheckString

; It's a pointer. Use %#x conversion (AltForm's 1 here, $FF for a #: IsHex)

        ldx     #0
        stx     IsLong                  ; IsLong = 0;
        inx
        stx     AltForm                 ; AltForm = 1;
        lda     #'x'
        bne     IsHex                   ; Branch always

; Check for a string specifier (%s)

CheckString:
        cmp     #'s'
        bne     CheckUnsigned

; It's a string

        jsr     GetIntArg               ; Get 16bit argument
        sta     Str
        stx     Str+1
        jmp     HaveArg

; Check for an unsigned integer (%u)

CheckUnsigned:
        cmp     #'u'
        bne     CheckHex

; It's an unsigned integer

        jsr     GetUnsignedArg          ; Get argument as unsigned long
        ldy     #10                     ; Load base
        jsr     ultoa                   ; Push arguments, call _ultoa
        jmp     HaveInt

; Check for a hexadecimal integer (%x)

CheckHex:
        cmp     #'x'
        beq     IsHex
        cmp     #'X'
        bne     UnknownFormat

; Hexadecimal integer

IsHex:  pha                             ; Save the format spec
        jsr     GetUnsignedArg          ; Get argument as an unsigned long
        ldy     AltForm                 ; Alternative form?
        beq     @L1                     ; Jump if no
        pha                             ; Save low byte of value
        bpl     @Pre                    ; (%p's: 0x whatever the value)
        stx     tmp1
        ora     tmp1
        ora     sreg
        ora     sreg+1                  ; Check if value != 0
        bne     @Pre
        stz     AltForm                 ; 0 has no 0x: it's %x of it
        beq     @Low                    ; Branch always
@Pre:   lda     #'0'
        jsr     PutBuf
        lda     #'X'
        jsr     PutBuf
@Low:   pla                             ; Restore low byte

@L1:    ldy     #16                     ; Load base
        jsr     ultoa                   ; Push arguments, call _ultoa

        pla                             ; Get the format spec
        cmp     #'x'                    ; Lower case?
        bne     @L2
        lda     Str
        ldx     Str+1
        jsr     _strlower               ; Make characters lower case
@L2:    jmp     HaveInt

; Unknown format character, skip it

UnknownFormat:
        jmp     MainLoop

; An integer, its text in Buf: the zeros of a precision, or of 0, go between what's before its digits and them.  With
; neither, it's as any text

HaveInt:
        bit     Prec+1
        bpl     @L1
        lda     PadChar
        cmp     #'0'
        beq     @L1
        jmp     HaveArg

@L1:    ldx     #0                      ; What's before its digits: a sign (all below '0'), 0x, or nothing
        lda     Buf
        cmp     #'0'
        bcc     @L2
        lda     Buf+1
        and     #$DF
        cmp     #'X'
        bne     @L3
        inx
@L2:    inx
@L3:    stx     BufIdx                  ; Its length
        txa
        ldx     #0
        ldy     #0
        jsr     Less                    ; The width's for the digits

        lda     #<Buf                   ; Str the digits, ArgLen how many
        ldx     #>Buf
        add     BufIdx
        bcc     @L4
        inx
@L4:    sta     Str
        stx     Str+1
        jsr     _strlen
        sta     ArgLen
        stx     ArgLen+1

        lda     Prec                    ; (A precision of 0: no digits for 0, but #o's)
        ora     Prec+1
        ora     AltForm
        bne     @L5
        ldx     BufIdx
        lda     Buf,x
        cmp     #'0'
        bne     @L5
        stz     ArgLen

@L5:    bit     Prec+1                  ; Prec = the zeros: up to the precision, or the width for 0
        bpl     @L6
        lda     Width
        sta     Prec
        lda     Width+1
        sta     Prec+1
@L6:    lda     ArgLen
        ldx     #0
        ldy     #Prec - Width
        jsr     Less
        lda     Prec                    ; Width = the spaces
        ldx     Prec+1
        ldy     #0
        jsr     Less
        lda     ArgLen
        ldx     #0
        jsr     Less

        lda     #' '
        sta     PadChar
        lda     LeftJust
        bne     @L7
        jsr     OutputPadding
@L7:    lda     BufIdx                  ; The sign, or 0x
        beq     @L8
        lda     Buf
        jsr     Output1
        lda     BufIdx
        lsr     a
        beq     @L8
        lda     Buf+1
        jsr     Output1

@L8:    lda     Prec                    ; The zeros
        bne     @L9
        lda     Prec+1
        beq     ArgOut                  ; Then the digits, and a -'s spaces
        dec     Prec+1
@L9:    dec     Prec
        lda     #'0'
        jsr     Output1
        bra     @L8

; We have the argument, do argument string formatting

HaveArg:

; ArgLen = strlen (Str);

        lda     Str
        ldx     Str+1
        jsr     _strlen                 ; Get length of argument
HaveArg1:                               ; Jumped into here from %c handling
        sta     ArgLen
        stx     ArgLen+1

; if (Prec >= 0 && Prec < ArgLen) ArgLen = Prec;

        bit     Prec+1
        bmi     @L1
        ldx     Prec
        cpx     ArgLen
        lda     Prec+1
        tay
        sbc     ArgLen+1
        bcs     @L1
        stx     ArgLen
        sty     ArgLen+1

;  if (Width > ArgLen) {
;      Width -= ArgLen;                 /* padcount */
;  } else {
;      Width = 0;
;  }

@L1:    lda     ArgLen
        ldx     ArgLen+1
        ldy     #0
        jsr     Less

;  /* Do padding on the left side if needed */
;  if (!leftjust) {
;      /* argument right justified */
;      while (width) {
;         fout (d, &padchar, 1);
;         --width;
;      }
;  }

        lda     LeftJust
        bne     ArgOut
        jsr     OutputPadding

; Output the argument itself

ArgOut: jsr     OutputArg

;  /* Output right padding bytes if needed */
;  if (leftjust) {
;      /* argument left justified */
;      while (width) {
;         fout (d, &padchar, 1);
;         --width;
;      }
;  }

        lda     LeftJust
        beq     @L4
        jsr     OutputPadding

; Done, parse next chars from format string

@L4:    jmp     MainLoop

; ----------------------------------------------------------------------------
; Local data (all static)

.bss

; Save area for the zero page registers
RegSave:        .res    regbanksize

; One character argument for OutFunc
CharArg:        .byte   0

; Format variables
FormatVars:
LeftJust:       .byte   0
AddSign:        .byte   0
AddBlank:       .byte   0
AltForm:        .byte   0
PadChar:        .byte   0
Width:          .word   0
Prec:           .word   0       ; (Below 0: none)
IsLong:         .byte   0
Leader:         .byte   0
BufIdx:         .byte   0       ; Argument string pointer
        .ifdef  PRINTF_NUMBERS
HaveBase:       .byte   0       ; $FF: a base in braces (HydraOS's) ...
BaseAt:         .word   0       ;   its string (0: the base)
        .endif
FormatVarSize   = * - FormatVars

; Argument buffer and pointer
Buf:            .res    20
Str:            .word   0
ArgLen:         .res    2

.data

; Stuff from OutData. Is used as a vector
CallOutFunc:    jmp     $0000
