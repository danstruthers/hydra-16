; ****************************************************************************
; seal.inc - text sealed with a key (docs/design/plans/SEAL.md, the events plan's step 9): (seal text key) is the text with its seal
; before it, 64 characters that only the key makes; (unseal sealed key) the text again, or an error if any of it was changed;
; (new-key) a key.  A seal is HMAC-SHA256's hash of the text, both of them as UTF-8, in hex, as danlang's is: either opens what
; the other sealed.  In hywire's bank, beside freeze, whose text it's for: that's code, and whoever has it could change it.
;   The hashing is the ROM's library sha (modules/sha), found at the first call.  It works in the first 1K of the bank numbers'
; texts are written in (numlib.inc's nl_tbank: nothing's kept there from one built-in to the next), and new-key gathers there, after
; that.

SL_CHARS        = 64            ; A seal's characters
SL_KEYMIN       = 16            ; A key's, at least (a power of 2)
SL_CHUNK        = 1024          ; Bytes hashed between looks at intr (a quarter of a second at 3.58 MHz)
SL_BUF          = $8000 + SHA_RAM                           ; (What new-key has gathered, in nl_tbank)
SL_NOISE        = 1024          ; The bytes of unused RAM it hashes
SL_POOL         = 16            ; The bytes it keeps for the next
SL_T1CH         = $FF05         ; (include/hw.inc's VIA_T1CH: the timer's high byte)

.bss
sl_mod:     .res        1                                   ; sha's bank (0: not looked for yet)
sl_pool:    .res        SL_POOL                             ; Of what new-key has hashed so far (no key can be told from it)

.segment "CODE8"
bi_seal:
            jsr         wr_find
            bcs         sl_nowire
            FARX        wr_bank, wr_seal
            rts
bi_unseal:
            jsr         wr_find
            bcs         sl_nowire
            FARX        wr_bank, wr_unseal
            rts
bi_newkey:
            jsr         wr_find
            bcs         sl_nowire
            FARX        wr_bank, wr_newkey
            rts
sl_nowire:
            jmp         wr_none

.segment "CODE9"
; (seal text key)
wr_seal:
            jsr         sl_args
            bcs         @args
            beq         @short
            lda         #0
            jsr         sl_hash
            bcs         sl_intr
            jsr         wr_begin
            jsr         sl_hex
            lda         #0
            jsr         sl_text
            jmp         wr_end
@args:
            LDHQ        s_slseal, 0
            LDAX        s_sltext
            ldy         #WE_PLAIN
            jmp         wr_msg
@short:
            LDHQ        s_slseal, 0
            LDAX        s_slshort
            ldy         #WE_PLAIN
            jsr         wr_msg
            bcs         :+
            jmp         wr_inval
:
            rts

sl_intr:
            jmp         wr_intr                             ; (Ctrl-C, or a limit: ex the error)

; (unseal sealed key)
wr_unseal:
            jsr         sl_args
            bcs         @args
            beq         @no
            ldy         #0
            jsr         sl_str
            lda         hn + 1
            bne         :+
            lda         hn
            cmp         #SL_CHARS
            bcc         @no
:
            lda         #SL_CHARS
            jsr         sl_hash
            bcs         sl_intr
            ldy         #0                                  ; (All 64 looked at, whichever's wrong: the time it takes says
            jsr         sl_str                              ;   nothing)
            stz         wr_i
            ldx         #0
            ldy         #0
:
            lda         ce_buf,x
            lsr
            lsr
            lsr
            lsr
            jsr         @digit
            lda         ce_buf,x
            and         #$0F
            jsr         @digit
            inx
            cpx         #SHA_SIZE
            bne         :-
            lda         wr_i
            bne         @no
            jsr         wr_begin
            lda         #SL_CHARS
            jsr         sl_text
            jmp         wr_end
@digit:
            phx
            tax
            lda         s_sldigits,x
            plx
            eor         (hp),y
            ora         wr_i
            sta         wr_i
            iny
            rts
@args:
            LDHQ        s_slunseal, 0
            LDAX        s_slsealed
            ldy         #WE_PLAIN
            jmp         wr_msg
@no:
            LDHQ        s_slunseal, 0
            LDAX        s_slnot
            ldy         #WE_PLAIN
            jsr         wr_msg
            bcs         :+
            LDHQ        s_slperm, 4
            jmp         wr_code
:
            rts

; (new-key): 32 bytes in hex, a hash of what's hard to know.  Above all, RAM that nobody has used since the power came on: each of
; its bits comes up as it happens to, and nothing clears it (POST tries a few addresses, and a bank's given as it is).  The rest is
; little by itself, since a program starts on a tick: the VIA's timer, the ticks, the clock, what each task has used, how the zero
; page and the stack are now; and what's kept of the keys before
wr_newkey:
            jsr         sl_find
            bcc         :+
            jmp         sl_none
:
            ldx         #<SHA_INIT
            jsr         sl_sha
            lda         #$E0                                ; (The highest RAM module's first free bank: the lowest are taken first)
            sta         wr_i
@module:
            tax
            ora         #$0F
            tay
            lda         #1
            jsr         BANKS_ALLOC_IN
            bcc         @noise
            lda         wr_i
            sec
            sbc         #$10
            sta         wr_i
            bcs         @module
            bra         @clocks                             ; (Every bank's taken)
@noise:
            pha
            sta         $00
            LDR         r0, $8000
            LDR         r1, SL_NOISE
            jsr         sl_add
            pla
            ldx         #1
            jsr         BANKS_FREE
@clocks:
            lda         nl_tbank
            sta         $00
            lda         SL_T1CH                             ; (Its low byte isn't read: that clears its interrupt.  How long till
            ldx         #0                                  ;   the high one changes says as much)
:
            inx
            beq         :+
            cmp         SL_T1CH
            beq         :-
:
            sta         SL_BUF
            stx         SL_BUF + 1
            jsr         TICKS
            sta         SL_BUF + 2
            stx         SL_BUF + 3
            jsr         TIME
            ldx         #3
:
            lda         r0,x
            sta         SL_BUF + 4,x
            dex
            bpl         :-
            ldx         #SL_POOL - 1
:
            lda         sl_pool,x
            sta         SL_BUF + 8,x
            dex
            bpl         :-
            LDR         r0, SL_BUF
            LDR         r1, 8 + SL_POOL
            jsr         sl_add
            stz         wr_i
@task:
            LDR         r0, SL_BUF
            lda         wr_i
            jsr         TASKINFO
            bcs         :+
            LDR         r0, SL_BUF
            LDR         r1, TI_SIZE
            jsr         sl_add
:
            inc         wr_i
            lda         wr_i
            cmp         #16
            bne         @task
            LDR         r0, 0
            LDR         r1, $0200
            jsr         sl_add
            LDR         r0, ce_buf
            jsr         sl_end
            lda         #'p'                                ; That hashed with a p after it: what's kept; with a k: the key
            sta         ce_n
            LDR         r0, SL_BUF
            jsr         @hash
            ldx         #SL_POOL - 1
:
            lda         SL_BUF,x
            sta         sl_pool,x
            dex
            bpl         :-
            lda         #'k'
            sta         ce_n
            LDR         r0, ce_buf
            jsr         @hash
            jsr         wr_begin
            jsr         sl_hex
            jmp         wr_end
@hash:                                                      ; (ce_buf's 32 bytes and ce_n hashed, to r0)
            lda         r0
            pha
            lda         r0 + 1
            pha
            ldx         #<SHA_INIT
            jsr         sl_sha
            LDR         r0, ce_buf
            LDR         r1, SHA_SIZE + 1
            jsr         sl_add
            pla
            sta         r0 + 1
            pla
            sta         r0
            bra         sl_end
.assert     ce_n = ce_buf + SHA_SIZE, error, "seal.inc: ce_n after ce_buf's 32 bytes"

sl_none:
            LDHQ        s_slnone, 0
            LDAX        s_slnomore
            ldy         #WE_PLAIN
            jmp         wr_msg

; The library's entry whose low byte is .X called, r0 and r1 as it has them (every byte's a character: UTF-8's)
sl_end:
            ldx         #<SHA_END
            bra         sl_sha
sl_add:
            ldx         #<SHA_ADD
sl_sha:
            stx         r15
            lda         #>SHA_INIT
            sta         r15 + 1
            lda         sl_mod
            sta         r14
            lda         nl_tbank
            sta         r13
            lda         #SF_TEXT
            jmp         XCALL
.assert     >SHA_INIT = >SHA_END, error, "seal.inc: the sha library's entries on one page (sl_sha)"

; sha's bank found, once.  OUT: C = 1 if there's none
sl_find:
            lda         sl_mod
            bne         :+
            ldy         #MD_SHA
            FARN        8, mod_find
            bcs         @rts
            sta         sl_mod
:
            clc
@rts:
            rts

; seal's and unseal's arguments looked at.  OUT: C = 1 if they aren't two strings; else Z = 1 if the key's too short.  (No sha: the
; error, and not back to the caller)
sl_args:
            jsr         sl_find
            bcc         :+
            pla
            pla
            bra         sl_none
:
            ldy         #0
            jsr         sl_str
            bcs         @rts
            ldy         #2
            jsr         sl_str
            bcs         @rts
            lda         hn + 1
            bne         @rts
            lda         hn
            and         #256 - SL_KEYMIN
@rts:
            rts

; IN: .Y = an argument's place (0, 2).  OUT: hp = its bytes, their bank in the window, hn = how many; C = 1 if it isn't a string
sl_str:
            jsr         th_arg
            sta         ex
            stx         ex + 1
            jsr         kind_of
            cmp         #PK_STRING
            bne         @no
            ldy         #0                                  ; (Its length, its blob)
            jsr         th_word
            pha
            phx
            iny
            jsr         th_word
            jsr         blob_data
            plx
            pla
            sta         hn
            stx         hn + 1
            clc
            rts
@no:
            sec
            rts

; ce_buf = the hash, with the key, of the text from its character .A on.  OUT: C = 1 if it was stopped (intr)
sl_hash:
            pha
            ldy         #2
            jsr         sl_str
            MOVW        r0, hp
            MOVW        r1, hn
            ldx         #<SHA_KEY
            jsr         sl_sha
            pla
            jsr         sl_from
@chunk:
            bit         intr
            bmi         @stop
            MOVW        r0, hp
            lda         hn
            ldx         hn + 1
            cpx         #>SL_CHUNK
            bcc         :+
            lda         #<SL_CHUNK
            ldx         #>SL_CHUNK
:
            sta         r1
            stx         r1 + 1
            ora         r1 + 1
            beq         @end
            clc
            lda         hp
            adc         r1
            sta         hp
            lda         hp + 1
            adc         r1 + 1
            sta         hp + 1
            sec
            lda         hn
            sbc         r1
            sta         hn
            lda         hn + 1
            sbc         r1 + 1
            sta         hn + 1
            jsr         sl_add
            bra         @chunk
@end:
            LDR         r0, ce_buf
            jsr         sl_end
            clc
            rts
@stop:
            sec
            rts

; hp, hn = the text from its character .A on (sl_str's)
sl_from:
            pha
            ldy         #0
            jsr         sl_str
            pla
            pha
            clc
            adc         hp
            sta         hp
            bcc         :+
            inc         hp + 1
:
            pla
            eor         #$FF
            sec
            adc         hn
            sta         hn
            bcs         :+
            dec         hn + 1
:
            rts

; The text from its character .A on, out
sl_text:
            jsr         sl_from
@byte:
            lda         hn
            bne         :+
            lda         hn + 1
            beq         @rts
            dec         hn + 1
:
            dec         hn
            lda         (hp)
            jsr         out_byte
            inc         hp
            bne         @byte
            inc         hp + 1
            bra         @byte
@rts:
            rts

; ce_buf's 32 bytes out, in hex
sl_hex:
            ldx         #0
:
            lda         ce_buf,x
            lsr
            lsr
            lsr
            lsr
            jsr         @digit
            lda         ce_buf,x
            and         #$0F
            jsr         @digit
            inx
            cpx         #SHA_SIZE
            bne         :-
            rts
@digit:
            tay
            lda         s_sldigits,y
            jmp         out_byte

.segment "RODATA9"
s_sldigits: .byte       "0123456789ABCDEF"
s_slseal:   .byte       "'seal'", 0
s_slunseal: .byte       "'unseal'", 0
s_sltext:   .byte       " expects a text and a key", 0
s_slsealed: .byte       " expects a sealed text and a key", 0
s_slshort:  .byte       ": its key is too short (new-key makes one)", 0
s_slnot:    .byte       ": it isn't as it was sealed", 0
s_slperm:   .byte       "perm"
s_slnone:   .byte       "seal, unseal and new-key", 0
s_slnomore: .byte       " need the ROM's module sha", 0
