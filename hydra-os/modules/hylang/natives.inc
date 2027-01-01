; ****************************************************************************
; natives.inc - what hylang does for native functions (docs/design/plans/NATIVE.md), which modules/native compiles and
; /lib/hylang/native.hl loads: native-call calls one, native-part has the places it uses.  Most of it is in hywire
; (freeze.inc), found at the first call.
;   Their code is in the bytes of buffers of a whole bank each (8,184 bytes, so each has its bank to itself, and never moves),
; at most 8 banks, made to run there: at $8008, NV_HEAD says what the bank is, and which of hylang's banks they are.  A buffer
; the code uses is a part of one of them, and keeps it (heap.inc's gc_scan).  A function that's called from ordinary hylang has
; an entry, NE_*: its name, its arguments, where they go.  So any other buffer, or one of another program's banks, or a place
; that's no entry, is an error, and nothing of it is run.
;   What the code knows of hylang is at the same place in every build (hylang.cfg's PINNED), and the same in
; modules/native/native.inc: intr; NV_SP, the stack to go back to from the middle of it (.A 128: Ctrl-C; 129: a check failed, its
; number in nb, nc the address before the message's address, in the code's bank at the time); its variables, from NV_FRAMES;
; and the zero page from q_pa, 12 bytes.
NV_FORM         = 1             ; (The head's form)
NV_HEAD         = $8008         ; "NV", the form, which of the banks this is, and the 8 banks' numbers
NV_BANKS        = NV_HEAD + 4
NE_MARK         = $766E         ; An entry: its mark ...
NE_ARGS         = 2             ;   how many arguments (12 at most) ...
NE_RET          = 3             ;   what it gives: 0 nothing, 1 a byte (.A), 2 a word (.A, .X), 3 T or NIL (.A 1, 0) ...
NE_CODE         = 4             ;   its code's address ...
NE_FRAME        = 6             ;   the first argument's, a word or a byte each, one after another ...
NE_BYTES        = 8             ;   which are bytes, the first's bit 0 ...
NE_NAME         = 10            ;   its name's length, its name
nv_sp           = sy_area       ; (The stack as it was called) ...
nv_bk           = sy_area + 1   ;   a bank of its, as $00 takes it ...
nv_at           = sy_area + 2   ;   its entry's address, or a text's there ...
nv_go           = sy_area + 4   ;   its code's ...
nv_bits         = sy_area + 6   ;   which of the arguments left are bytes ...
nv_ret          = sy_area + 8   ;   what it gives ...
nv_end          = sy_area + 9   ;   the arguments' end (argp's), the one at ...
nv_i            = sy_area + 10
nv_to           = sy_area + 11  ;   where it goes
NV_FRAMES       = sy_area + 16
.assert     intr = $6EF7 .and sy_area = $78F8 .and q_pa = $62 .and nb = $68, lderror, "natives.inc: native code knows these places (hylang.cfg's PINNED)"

.segment "CODE7"
; (native-call banks entry args ...), (native-part b ...): the module's
bi_native_call:
            lda         wr_bank
            bne         :+
            FARN        8, wr_find
            bcs         @none
:
            FARX        wr_bank, nv_call
            rts
@none:
            FARN        8, wr_none
            rts

.segment "CODE9"
; ---- (native-call banks entry arg ...): the function whose entry is at entry in the first of banks, a list of its
; program's whole-bank buffers (the first its own, the rest so that they're kept), given the args.  What it gives, or an error
nv_call:
            ldy         #0
            jsr         th_arg
@list:
            pha
            phx
            jsr         kind_of
            plx
            tay
            pla
            cpy         #PK_QCONS
            beq         :+
            cpy         #PK_SCOPED                          ; (One made in a function: it, and the function's scope)
            beq         :+
@nobank:
            jmp         nv_e_bank
:
            phy
            jsr         deref
            ldy         #1
            lda         (hp),y
            tax
            lda         (hp)
            ply
            cpy         #PK_SCOPED
            beq         @list
            jsr         nv_whole
            bcs         @nobank
            sta         $00
            tay
            lda         NV_HEAD
            cmp         #'N'
            bne         @nobank
            lda         NV_HEAD + 1
            cmp         #'V'
            bne         @nobank
            lda         NV_HEAD + 2
            cmp         #NV_FORM
            bne         @nobank
            ldx         NV_HEAD + 3
            cpx         #8
            bcs         @nobank
            tya
            cmp         NV_BANKS,x                          ; (Its own number there: not a copy, nor one never finished)
            bne         @nobank
            ldy         #2
            jsr         nv_small
            bcs         @noentry
            adc         #<NV_HEAD
            sta         q_pa
            sta         nv_at
            txa
            adc         #>NV_HEAD
            sta         q_pa + 1
            sta         nv_at + 1
            cmp         #$A0
            bcs         @noentry
            lda         (q_pa)
            cmp         #<NE_MARK
            bne         @noentry
            ldy         #1
            lda         (q_pa),y
            cmp         #>NE_MARK
            bne         @noentry
            ldy         #NE_CODE + 1                        ; (And it makes sense: its code in the bank ...
            lda         (q_pa),y
            cmp         #$80
            bcc         @noentry
            cmp         #$A0
            bcs         @noentry
            sta         nv_go + 1
            dey
            lda         (q_pa),y
            sta         nv_go
            ldy         #NE_ARGS
            lda         (q_pa),y
            cmp         #13
            bcs         @noentry
            adc         #2                                  ;   as many arguments as it's given ...
            cmp         cn
            bne         @count
            asl
            sta         nv_end
            cmp         #4
            beq         @noargs
            ldy         #NE_FRAME + 1                       ;   and their places among the variables)
            lda         (q_pa),y
            cmp         #>NV_FRAMES
            bcc         @noentry
            cmp         #>(NV_FRAMES + SYS_ROOM)
            bcs         @noentry
@noargs:
            jmp         nv_given
@noentry:
            jmp         nv_e_entry
@count:
            jmp         nv_e_count

; Each argument to its place
nv_given:
            ldy         #NE_RET
            lda         (q_pa),y
            sta         nv_ret
            ldy         #NE_BYTES
            lda         (q_pa),y
            sta         nv_bits
            iny
            lda         (q_pa),y
            sta         nv_bits + 1
            ldy         #NE_FRAME
            lda         (q_pa),y
            tax
            iny
            lda         (q_pa),y
            stx         q_pa
            sta         q_pa + 1
            ldy         #4
@arg:
            cpy         nv_end
            bne         :+
            jmp         nv_run
:
            sty         nv_i
            iny
            lda         (argp),y
            tax
            dey
            lda         (argp),y
            lsr
            bcc         @far
            txa                                             ; (A fixnum: its 15 bits)
            cmp         #$80
            ror
            tax
            lda         (argp),y
            ror
@put:
            sta         (q_pa)
            lsr         nv_bits + 1
            ror         nv_bits
            bcs         @byte
            txa
            ldy         #1
            sta         (q_pa),y
            lda         #2
            bra         @next
@byte:
            txa
            bne         @nobyte
            lda         #1
@next:
            clc
            adc         q_pa
            sta         q_pa
            bcc         :+
            inc         q_pa + 1
:
            ldy         nv_i
            iny
            iny
            bra         @arg
@far:                                                       ; (Past a fixnum, or no number)
            MOVW        nv_to, q_pa
            ldy         nv_i
            jsr         th_arg
            FARN        3, n_to_i32
            bcs         @noword
            lda         n_w32 + 1                           ; (16 bits, its sign in the rest)
            asl
            lda         #0
            adc         #$FF
            eor         #$FF
            cmp         n_w32 + 2
            bne         @noword
            cmp         n_w32 + 3
            bne         @noword
            MOVW        q_pa, nv_to
            lda         n_w32
            ldx         n_w32 + 1
            bra         @put
@nobyte:
            LDAX        s_nvbyte
            bra         :+
@noword:
            LDAX        s_nvword
:
            jmp         nv_e_arg

; It's called: a way out put first, for what leaves from the middle of it
nv_run:
            lda         nv_bk
            sta         $00
            lda         #>(nv_out - 1)
            pha
            lda         #<(nv_out - 1)
            pha
            tsx
            stx         nv_sp
            jsr         @go
            ply
            ply
            ldy         nv_ret
            beq         @nil
            dey
            beq         @byte
            dey
            beq         nv_num
            tay                                             ; (T or NIL)
            beq         @nil
            lda         #<T_VAL
            sta         ex
            stz         ex + 1
            clc
            rts
@go:
            jmp         (nv_go)
@byte:
            ldx         #0
            jsr         fix_ax
            sta         ex
            stx         ex + 1
            clc
            rts
@nil:
            stz         ex
            stz         ex + 1
            clc
            rts

; ex = the number .A, .X, -32768 to 32767.  OUT: C = 1 if there's no room for it
nv_num:
            sta         n_w32
            stx         n_w32 + 1
            jsr         fix_make
            bcc         @made
            ldy         #0
            lda         n_w32 + 1
            bpl         :+
            dey
:
            sty         n_w32 + 2
            sty         n_w32 + 3
            FARN        3, n_s32
            bcs         @rts
@made:
            MOVW        ex, hv
            clc
@rts:
            rts

; Out of the middle of it: Ctrl-C (the evaluator sees it), or a check's message in the bank, a number after it if it ends in a
; space
nv_out:
            cmp         #129
            beq         @failed
            stz         ex
            stz         ex + 1
            clc
            rts
@failed:
            lda         $00
            sta         nv_bk
            ldy         #1
            lda         (nc),y
            sta         nv_at
            iny
            lda         (nc),y
            sta         nv_at + 1
            lda         nb
            ldx         nb + 1
            jsr         nv_num
            bcs         nv_rts
            jsr         wr_begin
            lda         #0
@char:
            sta         nv_i                                ; (The last one)
            jsr         nv_char
            tax
            beq         @all
            jsr         out_byte
            bra         @char
@all:
            lda         nv_i
            cmp         #' '
            bne         nv_ended
            lda         ex
            ldx         ex + 1
            ldy         #1
            jsr         wr_print
; An error's text ended: ex the error, its code :inval
nv_ended:
            jsr         wr_enderror
            bcs         nv_rts
            jsr         wr_inval
nv_rts:
            rts

; .A = the byte at nv_at in the bank nv_bk, nv_at on to the next
nv_char:
            MOVW        hq, nv_at
            lda         nv_bk
            sta         $00
            lda         (hq)
            inc         nv_at
            bne         :+
            inc         nv_at + 1
:
            rts

; ---- Errors: ex the error, 'its name': and what.  OUT: C = 1 if there's no room
nv_e_bank:
            LDAX        s_nvbank
            bra         :+
nv_e_entry:
            LDAX        s_nventry
:
            ldy         #WE_PLAIN
            jmp         nv_say
; The argument at nv_i isn't what .A, .X says
nv_e_arg:
            pha
            phx
            jsr         nv_named
            ldy         nv_i
            jsr         th_arg
            sta         ex
            stx         ex + 1
            FARN        8, w_short
            plx
            pla
            jsr         out_text
            bra         nv_ended
; It takes another number of arguments
nv_e_count:
            jsr         nv_named
            LDAX        s_nvtakes
            jsr         out_text
            lda         nv_bk
            sta         $00
            MOVW        q_pa, nv_at
            ldy         #NE_ARGS
            lda         (q_pa),y
            ldx         #0
            jsr         out_dec
            lda         cn
            sec
            sbc         #2
            pha
            LDAX        s_nvgiven
            jsr         out_text
            pla
            ldx         #0
            jsr         out_dec
            jmp         nv_ended

; A text begun: 'the entry's name':
nv_named:
            jsr         wr_begin
            lda         #$27
            jsr         out_byte
            lda         nv_bk
            sta         $00
            lda         nv_at
            pha
            clc
            adc         #NE_NAME
            sta         nv_at
            lda         nv_at + 1
            pha
            bcc         :+
            inc         nv_at + 1
:
            jsr         nv_char
            tay
            beq         @named
@char:
            jsr         nv_char
            jsr         out_byte
            dey
            bne         @char
@named:
            pla
            sta         nv_at + 1
            pla
            sta         nv_at
            LDAX        s_nvcolon
            jmp         out_text

; ---- .A, .X = a value: a buffer of a whole bank?  OUT: .A (and nv_bk) its bank, as $00 takes it; C = 1 if it isn't one
nv_whole:
            pha
            phx
            jsr         kind_of
            plx
            tay
            pla
            cpy         #PK_BUFFER
            bne         @no
            jsr         deref
            lda         (hp)
            cmp         #<BUF_MAX
            bne         @no
            ldy         #1
            lda         (hp),y
            cmp         #>BUF_MAX
            bne         @no
            ldy         #3
            lda         (hp),y
            lsr
            lsr
            lsr
            lsr
            tax
            lda         blob_bank,x
            sta         nv_bk
            clc
            rts
@no:
            sec
            rts

; .A, .X = the argument at .Y, a whole number from 0 to 8191; C = 1 if it isn't one
nv_small:
            lda         (argp),y
            lsr
            bcc         @no
            iny
            lda         (argp),y
            lsr                                             ; (Its high 7 bits, its sign the top of them)
            tax
            dey
            lda         (argp),y
            ror
            cpx         #$20
            rts
@no:
            sec
            rts

; ---- (native-part b): the number of b's bank, as $00 takes it, b a whole-bank buffer
; (native-part b at n): a buffer that is n bytes of b, from at (even, and 4 or more: its header's before it)
; (native-part b fd at n): n bytes read from the open file fd into b at at: how many were
nv_part:
            ldy         #0
            jsr         th_arg
            jsr         nv_whole
            bcc         :+
            LDAX        s_nvpbank
            jmp         nv_sayit
:
            ldy         cn
            dey
            bne         :+
            ldx         #0
            jsr         fix_ax
            sta         ex
            stx         ex + 1
            clc
            rts
:
            tya                                             ; (at, n: the last two)
            asl
            tay
            phy
            jsr         nv_small                            ; (n: hd_w)
            sta         hd_w
            stx         hd_w + 1
            ply
            bcs         @place
            dey
            dey
            beq         @place                              ; (Two arguments)
            jsr         nv_small                            ; (at: hd_n)
            bcs         @place
            sta         hd_n
            stx         hd_n + 1
            adc         hd_w                                ; (at + n: 8184 at most)
            tay
            txa
            adc         hd_w + 1
            cpy         #<(BUF_MAX + 1)
            sbc         #>(BUF_MAX + 1)
            bcs         @place
            ldx         cn
            cpx         #4
            bne         @new
            jmp         nv_read
@place:
            jmp         nv_e_place
@new:
            lda         hd_n
            lsr
            bcs         @place
            lsr
            ora         hd_n + 1
            beq         @place
            lda         hd_w
            ora         hd_w + 1
            beq         @place
            lda         #PK_BUFFER
            jsr         cell_alloc
            bcs         @rts
            lda         hv                                  ; (Its length, and its blob: the bank's index, its header's place halved)
            ldx         hv + 1
            jsr         deref
            lda         hd_w
            sta         (hp)
            ldy         #1
            lda         hd_w + 1
            sta         (hp),y
            MOVW        hq, hp
            lda         $00
            pha
            jsr         nv_index
            clc
            lda         hd_n
            adc         #4
            sta         hd_n
            lda         hd_n + 1
            adc         #0
            sta         hd_n + 1
            pla
            sta         $00
            lda         hd_n + 1
            lsr
            tax
            lda         hd_n
            ror
            ldy         #2
            sta         (hq),y
            txa
            ora         hd_x
            iny
            sta         (hq),y
            lda         nv_bk                               ; (The header: whose it is, how long)
            sta         $00
            lda         hd_n
            sta         hq
            lda         hd_n + 1
            ora         #$80
            sta         hq + 1
            lda         hv
            sta         (hq)
            ldy         #1
            lda         hv + 1
            sta         (hq),y
            iny
            lda         hd_w
            sta         (hq),y
            iny
            lda         hd_w + 1
            sta         (hq),y
            MOVW        ex, hv
            clc
@rts:
            rts
; hd_x = the index of b's bank among the blobs', times 16
nv_index:
            ldy         #0
            jsr         th_arg
            jsr         deref
            ldy         #3
            lda         (hp),y
            and         #$F0
            sta         hd_x
            rts

nv_e_place:
            LDAX        s_nvplace
            jmp         nv_sayit
nv_read:
            ldy         #2
            jsr         nv_small
            sta         hd_a
            bcs         nv_e_place
            txa
            bne         nv_e_place
            clc
            lda         hd_n
            adc         #<NV_HEAD
            sta         hd_n
            sta         nv_at
            lda         hd_n + 1
            adc         #>NV_HEAD
            sta         hd_n + 1
            sta         nv_at + 1
@some:
            lda         hd_w
            ora         hd_w + 1
            beq         @all
            bit         intr
            bmi         @all
            lda         nv_bk
            sta         $00
            MOVW        r0, hd_n
            MOVW        r1, hd_w
            lda         hd_a
            jsr         READ
            bcs         @error
            sta         hq
            stx         hq + 1
            ora         hq + 1
            beq         @all
            clc
            lda         hd_n
            adc         hq
            sta         hd_n
            lda         hd_n + 1
            adc         hq + 1
            sta         hd_n + 1
            sec
            lda         hd_w
            sbc         hq
            sta         hd_w
            lda         hd_w + 1
            sbc         hq + 1
            sta         hd_w + 1
            bra         @some
@all:
            sec
            lda         hd_n
            sbc         nv_at
            pha
            lda         hd_n + 1
            sbc         nv_at + 1
            tax
            pla
            jsr         fix_ax
            sta         ex
            stx         ex + 1
            clc
            rts
@error:
            FARN        5, nv_ioerr
            rts
; "'native-part': " and .A, .X
nv_sayit:
            ldy         #WE_PLAIN
            pha
            phx
            LDAX        s_nvpart
            sta         hq
            stx         hq + 1
            plx
            pla
            bra         :+
; "'native-call': "
nv_say:
            pha
            phx
            LDAX        s_nvcall
            sta         hq
            stx         hq + 1
            plx
            pla
:
            jsr         wr_msg
            bcs         :+
            jsr         wr_inval
:
            rts

.segment "RODATA9"
s_nvcall:   .byte       "'native-call': ", 0
s_nvpart:   .byte       "'native-part': ", 0
s_nvbank:   .byte       "a list of a native program's banks is wanted first", 0
s_nventry:  .byte       "no native function is there", 0
s_nvcolon:  .byte       "': ", 0
s_nvtakes:  .byte       "its arguments are ", 0
s_nvgiven:  .byte       ", not ", 0
s_nvbyte:   .byte       " isn't a byte (0-255)", 0
s_nvword:   .byte       " isn't a whole number from -32768 to 32767", 0
s_nvpbank:  .byte       "a buffer of a whole bank (8184 bytes) is wanted first", 0
s_nvplace:  .byte       "that isn't a place in the bank", 0
