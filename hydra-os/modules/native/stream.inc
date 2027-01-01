; ****************************************************************************
; stream.inc - what hylang is given (native.js's stream): texts of hylang to evaluate in turn, each after its length (two bytes), and after one
; the bytes it reads; a length of 0 ends it.  The words in them are the library's (romfs/lib/hylang/native.hl).  And the state, all
; that's wanted of a unit to go on from it at the prompt; and the saved file (native.js's file).  native.s has it
;   The saved file: "NVF", FORM; the compiler's number (2); the length of what's after these 12 bytes (4), and its CRC-16 (2); then
; whether it has the checks; the sources, how many, and each one's time (4), length (4) and name; then the stream.  Its head is
; written last, so one that was cut off is never taken for a good one

TBUF            = nodes + 2     ; A text, and before it its length ...
SBUF            = nodes + 2560  ;   and a part of the state
STATEPART       = 1024
IOBUF           = nodes + 4096  ; A saved file's, as it's read
IOSIZE          = $2000         ; (... then a RAM bank at a time)
HEADLEN         = 12
MAXFILES        = 24            ; (Their names, 127 letters at most, in TBUF: sources_out)

.bss
outfd:      .res        1                                   ; The saved file's, or $FF
outcrc:     .res        2
outlen:     .res        4
head:       .res        HEADLEN
sources:    .res        8 * MAXFILES                        ; Each one's time and length
srec:       .res        SR_SIZE
sn:         .res        2                                   ; The bytes in SBUF
s_i:        .res        1
s_p:        .res        3                                   ; A place among the tokens
left:       .res        4                                   ; A saved file's bytes still to come
s_bank:     .res        1                                   ; The RAM banks it's read to, how many, and the next of them
s_banks:    .res        1
io_bank:    .res        1
io_at:      .res        2

.code
; ---- Bytes out: r1 of them at r0 (in the bank at $8000, perhaps), to hylang if it's there, and to the saved file if there is one
out:
            lda         opts
            and         #O_PIPE
            beq         @file
            lda         r0
            pha
            lda         r0 + 1
            pha
            lda         r1
            pha
            lda         r1 + 1
            pha
            lda         #1
            jsr         write_all
            bcs         @gone
            pla
            sta         r1 + 1
            pla
            sta         r1
            pla
            sta         r0 + 1
            pla
            sta         r0
@file:
            lda         outfd
            bmi         @rts
            jsr         out_sum
            lda         outfd
            jsr         write_all
            bcc         @rts
            jmp         save_failed
@gone:                                                      ; (Nobody's reading: it ends)
            lda         #1
            stz         r0
            stz         r0 + 1
            jmp         EXITS
@rts:
            rts
; r1 bytes at r0 to fd .A, all of them.  OUT: C = 1 if it can't be done: .A the error
write_all:
            sta         t4
            MOVR        p1, r0
            MOVR        p2, r1
@more:
            lda         p2
            ora         p2 + 1
            beq         @done
            MOVR        r0, p1
            MOVR        r1, p2
            lda         t4
            jsr         WRITE
            bcs         @rts
            STAX        t0
            ora         t1
            beq         @none
            clc
            lda         p1
            adc         t0
            sta         p1
            lda         p1 + 1
            adc         t1
            sta         p1 + 1
            sec
            lda         p2
            sbc         t0
            sta         p2
            lda         p2 + 1
            sbc         t1
            sta         p2 + 1
            bra         @more
@none:
            lda         #E_NOSPC
            sec
            rts
@done:
            clc
@rts:
            rts
; r1 bytes at r0 counted, and in the CRC.  Keeps r0, r1
out_sum:
            clc
            lda         outlen
            adc         r1
            sta         outlen
            lda         outlen + 1
            adc         r1 + 1
            sta         outlen + 1
            bcc         :+
            inc         outlen + 2
            bne         :+
            inc         outlen + 3
:
; (CRC-16/CCITT: $1021, from $FFFF; outcrc)
crc:
            MOVR        p1, r0
            MOVR        p2, r1
@byte:
            lda         p2
            bne         :+
            lda         p2 + 1
            beq         @done
            dec         p2 + 1
:
            dec         p2
            lda         (p1)
            inc         p1
            bne         :+
            inc         p1 + 1
:
            eor         outcrc + 1
            tax
            lda         crc_hi,x
            eor         outcrc
            sta         outcrc + 1
            lda         crc_lo,x
            sta         outcrc
            bra         @byte
@done:
            rts
; What each byte makes of it
.macro CRCTAB   take
.repeat 256, i
            .byte       take((((i ^ (i >> 4)) << 12) ^ ((i ^ (i >> 4)) << 5) ^ (i ^ (i >> 4))) & $FFFF)
.endrepeat
.endmacro
crc_hi:
            CRCTAB      >
crc_lo:
            CRCTAB      <

; ---- Text: t_start, then it's put (putc, SAY ...), a line's end t_line (past 1000 bytes of them, they go out); t_end, the last
t_start:
            LDR         op, TBUF
            rts
t_line:
            lda         #LF
            jsr         putc
            lda         #<(TBUF + 1000)
            cmp         op
            lda         #>(TBUF + 1000)
            sbc         op + 1
            bcc         t_flush
            rts
t_flush:
            sec
            lda         op
            sbc         #<TBUF
            sta         TBUF - 2
            sta         r1
            lda         op + 1
            sbc         #>TBUF
            sta         TBUF - 1
            sta         r1 + 1
            ora         r1
            beq         @rts
            clc
            lda         r1
            adc         #2
            sta         r1
            bcc         :+
            inc         r1 + 1
:
            LDR         r0, TBUF - 2
            jsr         out
            bra         t_start
@rts:
            rts
t_end:
            jsr         t_flush
            stz         TBUF - 2
            stz         TBUF - 1
            LDR         r0, TBUF - 2
            LDR         r1, 2
            jmp         out
; A space, and .A (and .X) in decimal
t_num1:
            ldx         #0
t_num:
            pha
            lda         #' '
            jsr         putc
            pla
            jmp         put_word

; ---- All of it
stream:
            jsr         t_start
            lda         opts
            and         #O_PLAIN
            beq         @whole
            SAY         "(native.nils {})"                  ; (Only which give nothing)
            jsr         t_line
            stz         s_i
@nil:
            lda         s_i
            cmp         nfns
            bcc         :+
            jmp         state
:
            jsr         fget
            lda         cg + F_RET
            bne         :+
            lda         cg + F_FLAGS
            and         #FF_FRESH
            beq         :+
            SAY         "(native.nil {"
            LDAX        cg + F_NAME
            jsr         put_name
            SAY         "})"
            jsr         t_line
:
            inc         s_i
            bra         @nil
@whole:
            SAY         "(native."
            lda         gone
            beq         :+
            SAY         "more"
            bra         :++
:
            SAY         "begin"
:
            lda         nbanks
            jsr         t_num1
            jsr         t_shut
            jsr         all_pieces
            SAY         "(native.end)"
            jsr         t_line
            lda         opts
            and         #O_INC
            bne         @bufs
            stz         s_i
@const:
            lda         s_i
            cmp         nconsts
            beq         @bufs
            asl
            tax
            lda         consts,x
            sta         np
            lda         consts + 1,x
            sta         np + 1
            SAY         "(def {"
            LDAX        np
            jsr         put_name
            SAY         "} "
            ldy         #S_VAL + 2
:
            lda         (np),y
            sta         md - S_VAL,y
            dey
            cpy         #S_VAL
            bcs         :-
            jsr         put_md
            jsr         t_shut
            inc         s_i
            bra         @const
@bufs:
            stz         s_i
@buf:
            lda         s_i
            cmp         nbufs
            beq         @fns
            jsr         buf_at
            MOVR        np, p1
            ldy         #B_FRESH
            lda         (np),y
            beq         @nextbuf
            SAY         "(native.buf {"
            ldy         #1
            lda         (np),y
            tax
            lda         (np)
            jsr         put_name
            lda         #'}'
            jsr         putc
            ldy         #B_BANK
            lda         (np),y
            jsr         t_num1
            ldy         #B_AT
            jsr         t_place
            ldy         #B_N
            lda         (np),y
            pha
            iny
            lda         (np),y
            tax
            pla
            jsr         t_num
            jsr         t_shut
@nextbuf:
            inc         s_i
            bra         @buf
@fns:
            stz         s_i
@fn:
            lda         s_i
            cmp         nfns
            bcs         @old
            jsr         fget
            lda         cg + F_FLAGS
            and         #FF_FRESH
            beq         @nextfn
            lda         cg + F_ENTRY + 1
            bmi         @nextfn
            SAY         "(native.fun {"
            LDAX        cg + F_NAME
            jsr         put_name
            LDR         p1, cg + F_LIST                     ; (Its arguments' names, from its text)
            jsr         seek
            jsr         next
:
            jsr         next
            beq         :+
            lda         #' '
            jsr         putc
            LDAX        tv
            jsr         put_name
            bra         :-
:
            lda         #'}'
            jsr         putc
            lda         cg + F_BANK
            jsr         t_num1
            LDAX        cg + F_ENTRY
            jsr         t_num
            jsr         t_shut
@nextfn:
            inc         s_i
            bra         @fn
@old:
            lda         old + 1
            beq         state
            SAY         "(native.old {"
            LDAX        old
            jsr         put_name
            SAY         "})"
            jsr         t_line
            bra         state
t_shut:
            lda         #')'
            jsr         putc
            jmp         t_line
; np's address at .Y, from BUF0
t_place:
            sec
            lda         (np),y
            sbc         #<BUF0
            pha
            iny
            lda         (np),y
            sbc         #>BUF0
            tax
            pla
            jmp         t_num

; The state (native.js's state)
state:
            stz         sn
            stz         sn + 1
            lda         #'S'
            jsr         s_byte
            lda         #FORM
            jsr         s_byte
            LDAX        frame
            jsr         s_word
            lda         nbanks
            jsr         s_byte
            lda         cur
            jsr         s_byte
            lda         nfns
            jsr         s_byte
            stz         s_i                                 ; The banks: each's end, and its routines
@bank:
            lda         s_i
            asl
            tay
            lda         bends + 1,y
            tax
            lda         bends,y
            jsr         s_word
            lda         s_i
            jsr         rts_at
            ldy         #0
            ldx         #0
:
            iny
            lda         (p1),y                              ; (A place's high byte: none is 0)
            beq         :+
            inx
:
            iny
            cpy         #2 * RTS_N
            bne         :--
            txa
            jsr         s_byte
            ldx         #0
@rt:
            lda         s_i
            jsr         rts_at
            txa
            asl
            tay
            iny
            lda         (p1),y
            beq         :+
            pha
            dey
            lda         (p1),y
            pha
            txa
            jsr         s_byte
            pla
            jsr         s_byte
            pla
            jsr         s_byte
:
            inx
            cpx         #RTS_N
            bne         @rt
            inc         s_i
            lda         s_i
            cmp         nbanks
            bne         @bank
            stz         s_i                                 ; The functions
@fn:
            lda         s_i
            cmp         nfns
            bcs         @consts
            jsr         fget
            lda         cg + F_NAME + 1
            bne         :+
            jsr         s_byte                              ; (Another has its name)
            bra         :++
:
            LDAX        cg + F_NAME
            jsr         s_name
:
            ldx         #F_BANK                             ; (F_BANK to F_HI, in order)
:
            lda         cg,x
            jsr         s_byte
            inx
            cpx         #F_HI + 2
            bne         :-
            lda         s_i                                 ; Those it calls
            jsr         set_at
            ldx         #31
            ldy         #31
:
            lda         (p1),y
            sta         cg,y
            dey
            bpl         :-
            lda         wbank
            sta         $00
            lda         nfns
            clc
            adc         #7
            ror
            lsr
            lsr
            sta         t5
            ldx         #0
:
            cpx         t5
            beq         :+
            lda         cg,x
            jsr         s_byte
            inx
            bra         :-
:
            inc         s_i
            bra         @fn
@consts:                                                    ; The numbers' names, and the buffers'
            stz         s_i
@const:
            lda         s_i
            cmp         nconsts
            beq         @bufs
            asl
            tax
            lda         consts,x
            sta         np
            lda         consts + 1,x
            sta         np + 1
            ldy         #S_IS
            lda         (np),y
            cmp         #IS_CONST
            bne         @nextconst                          ; (It's another thing's name now)
            ldy         #S_VAL + 1                          ; (1, or 3 past 32767)
            lda         (np),y
            asl
            iny
            lda         (np),y
            ldx         #1
            bcc         :+
            bmi         :+
            ldx         #3
:
            txa
            jsr         s_byte
            LDAX        np
            jsr         s_name
            ldy         #S_VAL
            jsr         s_npword
@nextconst:
            inc         s_i
            bra         @const
@bufs:
            stz         s_i
@buf:
            lda         s_i
            cmp         nbufs
            beq         @end
            jsr         buf_at
            MOVR        np, p1
            lda         (np)
            sta         p1
            ldy         #1
            lda         (np),y
            sta         p1 + 1
            ldy         #S_IS
            lda         (p1),y
            cmp         #IS_BUF
            bne         @nextbuf
            iny
            lda         (p1),y
            cmp         s_i
            bne         @nextbuf
            lda         #2
            jsr         s_byte
            LDAX        p1
            jsr         s_name
            ldy         #B_BANK
            lda         (np),y
            jsr         s_byte
            ldy         #B_AT
            jsr         s_npword
            ldy         #B_N
            jsr         s_npword
@nextbuf:
            inc         s_i
            bra         @buf
@end:
            lda         #0
            jsr         s_byte
            lda         sn
            ora         sn + 1
            beq         :+
            jsr         s_part
:
            jmp         t_end
.assert     F_ADDR = F_BANK + 1 .and F_NARGS = F_ADDR + 2 .and F_FRAME = F_NARGS + 1 .and F_BITS = F_FRAME + 2 .and F_RET = F_BITS + 2 .and F_LO = F_RET + 1 .and F_HI = F_LO + 2, error, "state: a function as it is in the state"
; Bytes of the state: a word at (np),.Y; one, .A and .X; a name, .A and .X its symbol; a byte, .A.  Keep .X, but for the first two
s_npword:
            iny
            lda         (np),y
            tax
            dey
            lda         (np),y
s_word:
            jsr         s_byte
            txa
            bra         s_byte
s_name:
            STAX        p1
            ldy         #S_LEN
            lda         (p1),y
            tax
            jsr         s_byte
:
            iny
            lda         (p1),y
            jsr         s_byte
            dex
            bne         :-
            rts
s_byte:
            phx
            phy
            pha
            clc
            lda         sn
            adc         #<SBUF
            sta         p2
            lda         sn + 1
            adc         #>SBUF
            sta         p2 + 1
            pla
            sta         (p2)
            inc         sn
            bne         :+
            inc         sn + 1
            lda         sn + 1
            cmp         #>STATEPART
            bne         :+
            lda         p1
            pha
            lda         p1 + 1
            pha
            jsr         s_part
            pla
            sta         p1 + 1
            pla
            sta         p1
:
            ply
            plx
            rts
.assert     <STATEPART = 0, error, "s_byte: STATEPART is pages"
; The part in SBUF: hylang's told how long it is, and given it
s_part:
            SAY         "(native.state"
            LDAX        sn
            jsr         t_num
            jsr         t_shut
            jsr         t_flush
            MOVR        r1, sn
            LDR         r0, SBUF
            stz         sn
            stz         sn + 1
            jmp         out
; Each of the pieces put in the banks
all_pieces:
            stz         s_p
            stz         s_p + 1
@piece:
            lda         s_p
            cmp         npieces
            bne         :+
            lda         s_p + 1
            cmp         npieces + 1
            jeq         @rts
:
            LDAX        s_p                                 ; 7 bytes each
            STAX        t0
            ldy         #3
            ldx         #0
            lda         t0
            sta         p1
            lda         t1
            sta         p1 + 1
:
            asl         p1
            rol         p1 + 1
            dey
            bne         :-
            sec
            lda         p1
            sbc         t0
            sta         p1
            lda         p1 + 1
            sbc         t1
            clc
            adc         #>PIECES
            sta         p1 + 1
            lda         mbank
            sta         $00
            ldy         #6
:
            lda         (p1),y
            sta         pc_buf,y
            dey
            bpl         :-
            lda         wbank
            sta         $00
            lda         pc_buf + 5
            bne         @bytes
            lda         pc_buf + 6
            beq         @next                               ; (Zeros: a new buffer of hylang's has them)
            SAY         "(native.fill"
            jsr         @where
            lda         pc_buf + 6
            jsr         t_num1
            jsr         t_shut
            bra         @next
@bytes:
            SAY         "(native.piece"
            jsr         @where
            jsr         t_shut
            jsr         t_flush
            ldx         pc_buf
            lda         images,x
            sta         $00
            MOVR        r0, pc_buf + 1
            MOVR        r1, pc_buf + 3
            jsr         out
            lda         wbank
            sta         $00
@next:
            inc         s_p
            jne         @piece
            inc         s_p + 1
            jmp         @piece
@rts:
            rts
@where:
            lda         pc_buf
            jsr         t_num1
            LDR         np, pc_buf
            ldy         #1
            jsr         t_place
            LDAX        pc_buf + 3
            jmp         t_num
.assert     <PIECES = 0, error, "all_pieces: PIECES begins a page"
.bss
pc_buf:     .res        7
.code

; ---- The state read back (fd 0): the unit as it was
state_in:
            lda         #1
            sta         gone
            jsr         adv                                 ; (Its form)
            jsr         i_word
            sta         frame
            stx         frame + 1
            jsr         i_byte
            sta         t4
            jsr         i_byte
            sta         cur
            jsr         i_byte
            sta         s_i                                 ; (The functions to come)
@bank:
            jsr         add_bank
            jsr         i_word
            pha
            lda         lbank
            asl
            tay
            pla
            sta         bends,y
            txa
            sta         bends + 1,y
            lda         lbank
            jsr         rts_at
            MOVR        np, p1
            jsr         i_byte
            sta         t5
@rt:
            dec         t5
            bmi         :+
            jsr         i_byte
            asl
            pha
            jsr         i_word
            ply
            sta         (np),y
            iny
            txa
            sta         (np),y
            bra         @rt
:
            dec         t4
            bne         @bank
            lda         s_i
            sta         s_p
@fn:
            lda         s_i
            jeq         @names
            dec         s_i
            jsr         i_name
            MOVR        cf + F_NAME, d_sym
            ldx         #F_BANK
:
            jsr         i_byte
            sta         cf,x
            inx
            cpx         #F_HI + 2
            bne         :-
            lda         #$FF
            sta         cf + F_ENTRY + 1
            sta         cf + F_WAS
            sta         cf + F_BACK
            lda         #FF_DONE
            sta         cf + F_FLAGS
            jsr         fn_add
            lda         d_sym + 1                           ; (Its name's another's, perhaps)
            beq         :+
            MOVR        p1, d_sym
            ldy         #S_IS
            lda         #IS_FN
            sta         (p1),y
            iny
            lda         cfn
            sta         (p1),y
:
            lda         s_p
            clc
            adc         #7
            ror
            lsr
            lsr
            sta         t5
            ldx         #0
:
            cpx         t5
            beq         :+
            jsr         i_byte
            sta         cg,x
            inx
            bra         :-
:
            lda         cfn
            jsr         set_at
            ldy         #0
:
            cpy         t5
            beq         :+
            lda         cg,y
            sta         (p1),y
            iny
            bra         :-
:
            jsr         f_done
            jmp         @fn
@names:
            jsr         i_byte
            beq         @done
            pha
            jsr         i_name
            pla
            cmp         #2
            beq         @buf
            stz         t0
            pha
            jsr         i_word
            STAX        tv
            plx
            cpx         #3
            beq         :+
            bit         tv + 1
            bpl         :+
            dec         t0
:
            MOVR        p1, d_sym
            ldy         #S_IS
            lda         #IS_CONST
            sta         (p1),y
            lda         nconsts
            jsr         const_add
            bra         @names
@buf:
            jsr         i_byte
            sta         lbank
            jsr         i_word
            STAX        b_at
            jsr         i_word
            STAX        b_n
            MOVR        p1, d_sym
            ldy         #S_IS
            lda         #IS_BUF
            sta         (p1),y
            iny
            lda         nbufs
            sta         (p1),y
            lda         #0
            jsr         buf_add
            bra         @names
@done:
            rts
; From it: a byte, .A (Z: 0); a word, .A and .X; a name, its symbol in d_sym (0: none).  i_byte keeps .X
i_byte:
            jsr         adv
            lda         r_ch
            rts
i_word:
            jsr         i_byte
            pha
            jsr         i_byte
            tax
            pla
            rts
i_name:
            jsr         i_byte
            sta         d_sym + 1
            beq         @rts
            sta         r_n
            ldx         #0
:
            jsr         i_byte
            sta         wbuf,x
            inx
            cpx         r_n
            bne         :-
            LDR         p2, wbuf
            txa
            jsr         intern
            STAX        d_sym
@rts:
            rts

; ---- The saved file.  The sources' times and lengths, which it has to match
stat_all:
            stz         file
@file:
            lda         file
            jsr         file_name
            STAX        r0
            LDR         r1, srec
            jsr         STAT
            bcc         :+
            jmp         cant_read
:
            lda         file
            asl
            asl
            asl
            tay
            ldx         #0
:
            lda         srec + SR_MTIME,x
            sta         sources,y
            lda         srec + SR_LENGTH,x
            sta         sources + 4,y
            iny
            inx
            cpx         #4
            bne         :-
            inc         file
            lda         file
            cmp         nfiles
            bne         @file
            rts
; Whether it has the checks, and its sources, as they go in the file: made in TBUF.  OUT: r0, r1
sources_out:
            LDR         op, TBUF
            lda         opts
            and         #O_CHECK                            ; (1)
            jsr         putc
            lda         nfiles
            jsr         putc
            stz         file
@file:
            lda         file
            asl
            asl
            asl
            tax
            ldy         #8
:
            lda         sources,x
            jsr         putc
            inx
            dey
            bne         :-
            lda         file
            jsr         file_name
            jsr         put_str
            lda         #0
            jsr         putc
            inc         file
            lda         file
            cmp         nfiles
            bne         @file
            LDR         r0, TBUF
            sec
            lda         op
            sbc         #<TBUF
            sta         r1
            lda         op + 1
            sbc         #>TBUF
            sta         r1 + 1
            rts
.assert     O_CHECK = 1, error, "sources_out: the checks' byte"

; The saved file begun, if it can be (outfd).  (The ones before it: nothing's lost that can't be made again)
save_start:
            MOVR        r0, outname
            lda         #O_RDWR | O_TRUNC
            jsr         OPEN
            bcc         :+
            MOVR        r0, outname
            lda         #O_RDWR
            ldx         #0
            jsr         CREATE
            bcs         save_no
:
            sta         outfd
            ldx         #HEADLEN - 1                        ; (No head till it's whole)
:
            stz         head,x
            dex
            bpl         :-
            jsr         head_out
            bcs         save_failed
            lda         #$FF
            sta         outcrc
            sta         outcrc + 1
            stz         outlen
            stz         outlen + 1
            stz         outlen + 2
            stz         outlen + 3
            jsr         sources_out
            jsr         out_sum
            lda         outfd
            jsr         write_all
            bcs         save_failed
            rts
head_out:
            LDR         r0, head
            LDR         r1, HEADLEN
            lda         outfd
            jmp         write_all
; It can't be: the error .A said, what's there of it taken away, and on without it
save_failed:
            pha
            lda         outfd
            jsr         CLOSE
            MOVR        r0, outname
            jsr         REMOVE
            pla
save_no:
            ldx         #$FF
            stx         outfd
            pha
            MOVR        r0, outname
            jsr         puts2
            SAY2        " isn't saved: "
            LDR         r0, srec
            pla
            jsr         ERRSTR
            LDR         r0, srec
            jsr         puts2
            jmp         say_nl
; Whole: its head
save_end:
            lda         outfd
            bmi         @rts
            stz         r0
            stz         r0 + 1
            stz         r1
            stz         r1 + 1
            ldx         #0
            jsr         SEEK
            bcs         save_failed
            jsr         head_id
            ldx         #3
:
            lda         outlen,x
            sta         head + 6,x
            dex
            bpl         :-
            MOVR        head + 10, outcrc
            jsr         head_out
            jcs         save_failed
            lda         outfd
            jsr         CLOSE
            bcc         @rts
            pha
            MOVR        r0, outname
            jsr         REMOVE
            pla
            jmp         save_no
@rts:
            rts
head_id:
            ldx         #3
:
            lda         s_mark,x
            sta         head,x
            dex
            bpl         :-
            MOVR        head + 4, native_id
            rts
s_mark:     .byte       "NVF", FORM

; The saved file, if it's one of these sources as they are, by this compiler: all of it read, and its CRC right; then hylang's given
; what's in it.  OUT: C = 1 if it isn't
saved:
            MOVR        r0, outname
            lda         #O_READ
            jsr         OPEN
            bcc         :+
            rts
:
            sta         r_fd
            jsr         head_id
            LDR         r1, HEADLEN
            jsr         io_buf
            jcs         @no
            ldx         #5
:
            lda         IOBUF,x
            cmp         head,x
            jne         @no
            dex
            bpl         :-
            ldx         #HEADLEN - 1
:
            lda         IOBUF,x
            sta         head,x
            dex
            bpl         :-
            jsr         sources_out                         ; The sources: the same bytes?
            MOVR        b_n, r1
            jsr         io_buf
            jcs         @no
            LDR         p1, IOBUF
            LDR         p2, TBUF
            ldy         b_n + 1
            ldx         b_n
            bne         @same
            dey
@same:
            lda         (p1)
            cmp         (p2)
            jne         @no
            inc         p1
            bne         :+
            inc         p1 + 1
:
            inc         p2
            bne         :+
            inc         p2 + 1
:
            dex
            bne         @same
            dey
            bpl         @same
            lda         #$FF
            sta         outcrc
            sta         outcrc + 1
            LDR         r0, IOBUF
            MOVR        r1, b_n
            jsr         crc
            jsr         @rest                               ; All that's after them, in RAM banks: read only once
            lda         left + 3
            bne         @no
            lda         left + 2
            cmp         #8
            bcs         @no
            sta         s_banks
            lda         left + 1
            ldx         #3
:
            asl
            rol         s_banks
            dex
            bne         :-
            inc         s_banks
            lda         s_banks
            jsr         BANKS_ALLOC
            bcs         @no
            sta         s_bank
            sta         io_bank
:
            jsr         io_next
            bcs         @free
            beq         :+
            jsr         io_read
            bcs         @free
            jsr         crc
            bra         :-
:
            lda         outcrc
            cmp         head + 10
            bne         @free
            lda         outcrc + 1
            cmp         head + 11
            bne         @free
            jsr         @rest                               ; Good: hylang's given it
            lda         s_bank
            sta         io_bank
:
            jsr         io_next
            beq         :+
            jsr         out
            bra         :-
:
            lda         r_fd
            jsr         CLOSE
            clc
            rts
@free:
            lda         s_bank
            ldx         s_banks
            jsr         BANKS_FREE
@no:
            lda         r_fd
            jsr         CLOSE
            sec
            rts
@rest:                                                      ; left: what its head says, but the sources
            sec
            lda         head + 6
            sbc         b_n
            sta         left
            lda         head + 7
            sbc         b_n + 1
            sta         left + 1
            lda         head + 8
            sbc         #0
            sta         left + 2
            lda         head + 9
            sbc         #0
            sta         left + 3
            rts
; The next part of it, a RAM bank's or what's left: the bank there.  OUT: r0, r1, its place and length, Z = 1 if there's none left;
; C = 1 if what's left is less than none
io_next:
            lda         left + 3
            bmi         @no
            lda         io_bank
            sta         $00
            inc         io_bank
            lda         left + 2
            bne         @full
            lda         left
            ora         left + 1
            beq         @none
            lda         left + 1
            cmp         #>IOSIZE
            bcs         @full
            MOVR        r1, left
            bra         :+
@full:
            LDR         r1, IOSIZE
:
            sec
            lda         left
            sbc         r1
            sta         left
            lda         left + 1
            sbc         r1 + 1
            sta         left + 1
            lda         left + 2
            sbc         #0
            sta         left + 2
            lda         left + 3
            sbc         #0
            sta         left + 3
            LDR         r0, $8000
            clc                                             ; (Z = 0: $80)
            rts
@none:
            lda         #0
            clc
            rts
@no:
            sec
            rts
; r1 bytes of r_fd to IOBUF (io_read: to r0), all of them.  OUT: r0, r1; C = 1 if they aren't there
io_buf:
            LDR         r0, IOBUF
io_read:
            MOVR        t0, r1
            MOVR        p2, r1
            MOVR        p1, r0
            MOVR        io_at, r0
@more:
            lda         p2
            ora         p2 + 1
            beq         @done
            MOVR        r0, p1
            MOVR        r1, p2
            lda         r_fd
            jsr         READ
            bcs         @rts
            STAX        t2
            ora         t3
            beq         @short
            clc
            lda         p1
            adc         t2
            sta         p1
            lda         p1 + 1
            adc         t3
            sta         p1 + 1
            sec
            lda         p2
            sbc         t2
            sta         p2
            lda         p2 + 1
            sbc         t3
            sta         p2 + 1
            bra         @more
@short:
            sec
            rts
@done:
            MOVR        r0, io_at
            MOVR        r1, t0
            clc
@rts:
            rts
