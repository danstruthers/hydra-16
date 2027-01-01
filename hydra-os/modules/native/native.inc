; ****************************************************************************
; native.inc - what native's parts share: what its code knows of hylang, the language's limits, its tables' fields, the tree's
; nodes, and the macros.  (tests/ref/native.js, the reference, has the same by the same names)

; What the code it makes knows of hylang: the same in every build (hylang.cfg's PINNED, natives.inc)
A_ZP            = $62           ; Its zero page: 12 bytes ...
Z_P             = A_ZP          ;   P, a pointer ...
Z_H             = A_ZP + 2      ;   H, another (the way into another bank takes it) ...
Z_T             = A_ZP + 4      ;   T, a byte ...
Z_M             = A_ZP + 6      ;   and the routines' numbers
Z_N             = A_ZP + 8
Z_R             = A_ZP + 10
A_INTR          = $6EF7         ; Bit 7: Ctrl-C
A_NSP           = $78F8         ; The stack to go back to from the middle
A_FRAMES        = $7908         ; Its variables ...
A_FREND         = $7EF8         ;   and their end

; A bank of its code, at $8000 as it runs: a whole buffer of hylang's, so from $8008
FORM            = 1             ; (A bank's head's, the saved file's and the state's)
BUF0            = $8008
BEND            = $A000
T_BANKS         = BUF0 + 4      ; The 8 banks' numbers
HEADCODE        = BUF0 + 12     ; What every bank has after them (rt.inc)

; The most of each
NBANKS          = 8
MAXFN           = 255
MAXBUF          = 128
MAXCONST        = 128
MAXARG          = 12
MAXVAR          = 64
MAXTMP          = 24
MAXNAME         = 63
MAXNODES        = 400           ; A function's tree's parts ...
NODES           = 512           ;   with the code's own (place's and so on)
MAXDEEP         = 40            ; Forms one in another ...
MAXTREE         = 64            ;   and nodes, a sum's being one in another too
MAXOPEN         = 100           ; Brackets open at once in a file
MAXCODE         = 4000          ; A function's code before its branches' lengths are known ...
MAXFIX          = 512           ;   its branches and labels ...
MAXLABEL        = 255           ;   its labels ...
MAXPEND         = 64            ;   those branched to and not placed yet, at once ...
MAXSAID         = 64            ;   and its checks' messages
NAMEROOM        = 10 * 1024     ; The names, S_TEXT bytes and its letters each
MAXFAR          = 512           ; Ways into other banks ...
MAXPIECE        = 800           ;   and pieces put in the banks

; A token, 4 bytes in the token banks: its line (14 bits) and its kind (the top 2), and its value
TK_MARK         = $00           ; Its value's low byte is what it is: ( { [ ) " (a string) \ (a character), TM_FILE (the next file,
TK_NAME         = $40           ;   its number the high byte), TM_END; a name, its symbol ...
TK_NUM          = $80           ;   a number, 0 to 65535 ...
TK_NEG          = $C0           ;   and one below 0
TM_FILE         = 1
TM_END          = 2
MAXLINE         = 16383

; A symbol: a name met in the files
S_NEXT          = 0             ; The next with its hash (2) ...
S_WORD          = 2             ;   the language's word it is (W_*), or 0 ...
S_IS            = 3             ;   what the unit has made of it: IS_* ...
S_VAL           = 4             ;     its number (3: a constant's), or its place among the functions or buffers ...
S_VAR           = 7             ;   the variable it is in this function, or $FF ...
S_LEN           = 8             ;   its letters, how many and themselves
S_TEXT          = 9
IS_FN           = 1
IS_BUF          = 2
IS_CONST        = 3

; A buffer
B_NAME          = 0             ; Its symbol (2) ...
B_BANK          = 2             ;   its bank ...
B_AT            = 3             ;   its address there (2) ...
B_N             = 5             ;   its size (2) ...
B_FRESH         = 7             ;   and whether it's new, not the state's
B_SIZE          = 8

; A function (32 bytes in the function bank: 32 more in the next, those it calls, a bit each)
F_NAME          = 0             ; Its symbol (2: 0 when another has taken its name) ...
F_BANK          = 2             ;   its code's bank ...
F_ADDR          = 3             ;   and address (2) ...
F_NARGS         = 5             ;   its arguments, how many ...
F_FRAME         = 6             ;   where the first one is (2) ...
F_BITS          = 8             ;   and which are bytes (2) ...
F_RET           = 10            ;   what it gives: R_* ...
F_LO            = 11            ;     from (2) ...
F_HI            = 13            ;     to (2) ...
F_ENTRY         = 15            ;   its entry's place from BUF0 (2; $FF high: none) ...
F_FLAGS         = 17            ;   FF_* ...
F_BODY          = 18            ;   its body's place among the tokens (3) ...
F_LIST          = 21            ;   and its name's and arguments' (3) ...
F_LINE          = 24            ;   its line (2) ...
F_FILE          = 26            ;   and file ...
F_WAS           = 27            ;   the one of its name before it, or $FF ...
F_WALK          = 28            ;   how far those it calls have been looked at (3) ...
F_BACK          = 31            ;   and who wanted it compiled, or $FF
F_SIZE          = 32
FF_PUB          = $01           ; (It has an entry)
FF_DONE         = $02
FF_GOING        = $04
FF_FRESH        = $08           ; (Compiled now, not the state's)
FF_MOVED        = $10           ; (Put in a bank made for it)
R_NONE          = 0
R_BYTE          = 1
R_WORD          = 2
R_BOOL          = 3

; A variable of the function's
V_NAME          = 0             ; Its symbol (2) ...
V_ADDR          = 2             ;   its place (2) ...
V_FLAGS         = 4             ;   VF_* ...
V_BLOCK         = 5             ;   the loop it's known in (0: all the function) ...
V_LINE          = 6             ;   and the line it was first met on (2)
V_SIZE          = 8
VF_BYTE         = $01
VF_LOOP         = $02           ; (The loop counts with it)
VF_SET          = $80           ; (It's been given a number)

; A node of a function's tree (main RAM)
N_OP            = 0             ; OP_* ...
N_KT            = 1             ;   its kind, if it's known: KT_* and KT_OVER; and what it and its parts do: FX_* ...
N_V             = 2             ;   its number (3), or its buffer, function, variable, or address (2) ...
N_W             = 4             ;     (a number's third byte; a copy's other buffer; a tmp's: a byte) ...
N_DEEP          = 5             ;   how many nodes deep it is ...
N_KID           = 6             ;   its first part, or 0 (2) ...
N_NEXT          = 8             ;   the next part of what it's in, or 0 (2) ...
N_LINE          = 10            ;   its line (2) ...
N_LO            = 12            ;   and a number's least and most (2, 2)
N_HI            = 14
N_SIZE          = 16
KT_NUM          = 1
KT_BOOL         = 2
KT_NONE         = 3
KT_MASK         = 3
KT_OVER         = $04           ; (It may have gone past 16 bits)
FX_MASK         = $F0
FX_WM           = $10           ; Memory written ...
FX_WV           = $20           ;   a variable ...
FX_RM           = $40           ;   memory read ...
FX_RV           = $80           ;   a variable

; What a node is
.enum
OP_NUM                          ; (A number's the first)
OP_VAR
OP_TMP                          ; (A word, or a byte, of the code's own)
OP_GET
OP_T
OP_NIL
OP_NOP
OP_PEEK
OP_CALL
OP_FDREAD
OP_FDWRITE
OP_FDSEEK
OP_ADD
OP_SUB
OP_MUL
OP_AND
OP_OR
OP_XOR
OP_MIN
OP_MAX
OP_QUOT
OP_REM
OP_SHL
OP_SHR
OP_LT                           ; (The five tests, in this order)
OP_GT
OP_LE
OP_GE
OP_EQ
OP_NOT
OP_LAND
OP_LOR
OP_IF
OP_DO
OP_WHILE
OP_DOTIMES
OP_SET
OP_PUT
OP_POKE
OP_FILL
OP_COPY
OP_COUNT
.endenum

; An operand, 3 bytes: a byte known now, or a byte at an address
O_NONE          = 0
O_IMM           = 1
O_MEM           = 2

; ---- Macros.  A word in the zero page to .A and .X, and a routine given it
.macro LDAX     reg
            lda         reg
            ldx         reg + 1
.endmacro
.macro STAX     reg
            sta         reg
            stx         reg + 1
.endmacro
.macro WITH     reg, routine
            lda         reg
            ldx         reg + 1
            jsr         routine
.endmacro
; A routine that keeps its caller's first n bytes of l (and may call itself): .A and .X go to l_e.  It ends with leave
.macro ENTER    n
            jsr         enter
            .byte       n
.endmacro
; Bytes of code, as they are
.macro EMIT     b1, b2, b3, b4, b5, b6, b7, b8
            jsr         e_bytes
.ifnblank b8
            .byte       8, b1, b2, b3, b4, b5, b6, b7, b8
.elseif .not .blank({b7})
            .byte       7, b1, b2, b3, b4, b5, b6, b7
.elseif .not .blank({b6})
            .byte       6, b1, b2, b3, b4, b5, b6
.elseif .not .blank({b5})
            .byte       5, b1, b2, b3, b4, b5
.elseif .not .blank({b4})
            .byte       4, b1, b2, b3, b4
.elseif .not .blank({b3})
            .byte       3, b1, b2, b3
.elseif .not .blank({b2})
            .byte       2, b1, b2
.else
            .byte       1, b1
.endif
.endmacro
; A mistake: its words (msg.inc), at the line in mline; NO with the function's name
.macro NO       m
            lda         #m
            jmp         no_f
.endmacro
.macro NO0      m
            lda         #m
            jmp         no_0
.endmacro
; A branch to somewhere too far for one: its opposite, over a jmp
.macro jeq      to
            bne         * + 5
            jmp         to
.endmacro
.macro jne      to
            beq         * + 5
            jmp         to
.endmacro
.macro jcc      to
            bcs         * + 5
            jmp         to
.endmacro
.macro jcs      to
            bcc         * + 5
            jmp         to
.endmacro
.macro jmi      to
            bpl         * + 5
            jmp         to
.endmacro
.macro jpl      to
            bmi         * + 5
            jmp         to
.endmacro
