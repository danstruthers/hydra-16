; ****************************************************************************
; msg.inc - what native says: a mistake in what it's given, in the reference's words; and text put together, for that, for the
; checks' messages in the code, and for what hylang is given (stream.inc).  native.s has it

; In a message: 1 mn's name (a symbol), 2 mm's, 3 md (a number), 4 me (one from 0 to 65535), 5 an s if me isn't 1, 6 and 7 the
; characters mc1 and mc2.  (They're in the second bank, which has the room: msg_get)
M_MD            = $80           ; (With a message's number: md after it)
.segment "RODATA2"
.macro MSG      id, m0, m1, m2, m3, m4, m5, m6, m7, m8, m9
id              = mn_
mn_             .set mn_ + 1
.ifnblank m0
            .byte       m0
.endif
.ifnblank m1
            .byte       m1
.endif
.ifnblank m2
            .byte       m2
.endif
.ifnblank m3
            .byte       m3
.endif
.ifnblank m4
            .byte       m4
.endif
.ifnblank m5
            .byte       m5
.endif
.ifnblank m6
            .byte       m6
.endif
.ifnblank m7
            .byte       m7
.endif
.ifnblank m8
            .byte       m8
.endif
.ifnblank m9
            .byte       m9
.endif
            .byte       0
.endmacro
mn_             .set 1
messages:
; The text
            MSG         M_NONEOPEN, 6, " with nothing open"
            MSG         M_WRONGSHUT, 6, " where ", 7, " is wanted"
            MSG         M_UNSHUT, "a ", 6, " is never closed"
            MSG         M_NEST, "it's nested too deep"
            MSG         M_LINES, "a file is 16383 lines at most"
            MSG         M_STRING, "a string is never closed"
            MSG         M_PREFIX, 6, 7, " isn't for a native function"
            MSG         M_NAME, "a name is 63 letters at most"
            MSG         M_NUMBER, 1, " isn't a whole number from -32768 to 65535"
            MSG         M_NAMES, "there are too many names: make two programs of it"
; A file's forms
            MSG         M_TOP, "only native, native-buffer, native-bank, native-export and (def {name} number) can be here"
            MSG         M_BANKFORM, "(native-bank) takes nothing"
            MSG         M_EXPORTFORM, "(native-export {name ...}) is wanted"
            MSG         M_DEFFORM, "(def {name} number) is wanted: a native function knows only numbers"
            MSG         M_BUFFORM, "(native-buffer {name} size [fill]) is wanted, the fill a number from 0 to 255 or a list of them"
            MSG         M_FNFORM, "(native {name argument ...} {body}) is wanted"
            MSG         M_BANKS, "there are 8 banks already, the most there can be"
            MSG         M_CONSTS, "there are 128 numbers' names already, the most there can be"
            MSG         M_BUFS, "there are 128 buffers already, the most there can be"
            MSG         M_FNS, "there are 255 functions already, the most there can be"
            MSG         M_ISWORD, 1, " is a word of hylang's already"
            MSG         M_TWICE, 1, " is defined twice"
            MSG         M_BUFSIZE, 1, ": a buffer is 1 to 8000 bytes"
            MSG         M_BUFROOM, "bank ", 4, " has no room for ", 1, ": put (native-bank) before it"
            MSG         M_LISTLONG, 1, " has ", 4, " bytes, and its list more"
            MSG         M_ARGS, 1, ": 12 arguments at most"
            MSG         M_NOTFN, 1, " isn't a native function, so it can't be exported"
            MSG         M_PIECES, "it's in too many pieces: make two programs of it"
; A function
            MSG         M_ITSELF, "it calls itself, and a native function can't"
            MSG         M_ROUND, "it calls ", 1, ", which calls it: a native function can't call itself, through another either"
            MSG         M_FULL, "bank ", 4, " is full: put (native-bank) before it"
            MSG         M_TOOLONG, "it's too long for a bank"
            MSG         M_ARGTWICE, 1, " is there twice"
            MSG         M_NEVERSET, 1, " is named a byte, and never set"
            MSG         M_NOROOM, "there's no room for its variables"
            MSG         M_LONG, "it's too long: make two of it"
            MSG         M_DEEP, "it's nested too deep: make two of it"
; Its tree
            MSG         M_EMPTY, "it has nothing to do"
            MSG         M_ONE, "its body is one thing: several are (do ...)"
            MSG         M_MISSING, "something is missing before )"
            MSG         M_STRINGHERE, "a string isn't a number, and a native function knows only numbers"
            MSG         M_CHARHERE, "a character isn't a number here: use its code"
            MSG         M_LISTHERE, "a list isn't a number, and a native function knows only numbers"
            MSG         M_OUTLOOP, 1, " is known only in the loop it's set in"
            MSG         M_ISFN, 1, " is a function: (", 1, " ...) calls it"
            MSG         M_ISBUF, 1, " is a buffer: (", 1, " i) is a byte of it"
            MSG         M_NOTKNOWN, 1, " isn't a number, an argument, or a variable set before this"
            MSG         M_FNNAME, "a function's name is wanted after ("
            MSG         M_CANTUSE, 1, " can't be used in a native function"
            MSG         M_TAKES, 1, " takes ", 4, " argument", 5
            MSG         M_FEW, "too few things in (", 1, " ...)"
            MSG         M_MANY, "too many things in (", 1, " ...)"
            MSG         M_DIV0, "a division by 0"
            MSG         M_SHIFT, "a shift is by 0 to 15"
            MSG         M_PAST, "a number past 16 bits"
            MSG         M_NOTBUF, 1, " isn't a native buffer"
            MSG         M_WANTSBUF, "(", 1, " ...) wants a native buffer"
            MSG         M_OUTSIDE, 1, " has ", 4, " byte", 5, ", from 0: there's no byte "
            MSG         M_BYTEOFIT, "(", 1, " i) is a byte of it: one number"
            MSG         M_HOWMANY, "how many bytes has to be a number known beforehand, 1 to 256"
            MSG         M_INSIDE, "a copy inside one buffer is between places known beforehand"
            MSG         M_VARVALUE, 1, " is a value already, so it can't be a variable"
            MSG         M_VARFN, 1, " is a function already, so it can't be a variable"
            MSG         M_VARBUF, 1, " is a buffer already, so it can't be a variable"
            MSG         M_VARS, "64 variables at most"
            MSG         M_BYTEFORM, "(byte {name ...}) is wanted"
            MSG         M_SETFORM, "(", 1, " name number) is wanted"
            MSG         M_SETOUT, 1, " is set outside this loop, and =( makes another in it: use (set! ", 1, " ...)"
            MSG         M_NOVAR, "there's no variable ", 1, " here to set!: =(", 1, " ...) makes one"
            MSG         M_LOOPS, 1, " is the loop's, so it can't be set in it"
            MSG         M_DOTIMES, "(dotimes {name times} ...) is wanted"
            MSG         M_INUSE, 1, " is in use outside this loop: give the loop's another name"
; Its code
            MSG         M_ISBOOL, "this is T or NIL, and a number is wanted"
            MSG         M_ISNONE, "this gives nothing, and a number is wanted"
            MSG         M_PASTNUM, 3, " is past 32767: only an address can be"
            MSG         M_HOWFAR, "how far a shift goes has to be a byte, 0 to 255"
            MSG         M_BOTH, "this is a number one way, and T or NIL the other"
            MSG         M_TESTNUM, "a test that's a number is always true, 0 too: compare it"
            MSG         M_TESTNONE, "this gives nothing, so it can't be a test"
            MSG         M_TEMPS, "this has too much in it: work some of it out before, in a variable"
            MSG         M_NOTHING, "this does nothing here"
            MSG         M_IFNOTHING, "this if has nothing to do"
            MSG         M_COUNTS, 1, " is a byte, so it counts to 255 at most"
            MSG         M_FDBANK, 1, " is in another bank: a file's bytes go to or from a buffer in the function's own"
            MSG         M_OTHERBANK, 1, " is in another bank: only a buffer in the function's own can be filled or copied"
; What its checks say as it runs (and the compiler, of a number known now), a number after them
            MSG         M_BYTEOF, "a byte of ", 1, " can't be "
            MSG         M_ARGBYTE, 1, "'s argument ", 4, " is a byte, and can't be "
            MSG         M_MEMBYTE, "a byte of memory can't be "
            MSG         M_VARBYTE, 1, " is a byte, and can't be "
            MSG         M_VARCOUNT, 1, " is a byte, and can't count to "
            MSG         M_FDNUM, "a file's number can't be "
            MSG         M_PAST16, "a number past 16 bits (-32768 to 32767)"
            MSG         M_NOMEMORY, "there isn't enough memory to compile it"
.assert     mn_ <= $80, error, "messages: 127 at most"

.bss
mbuf:       .res        400
.code
; The message .A (M_*) put at op
expand:
            tax
            LDR         np, messages
            bra         @count
@skip:
            jsr         msg_get
            bne         @skip
@count:
            dex
            bne         @skip
@next:
            jsr         msg_get
            beq         @rts
            cmp         #8
            bcs         @plain
            asl
            tax
            jsr         @do
            bra         @next
@do:
            jmp         (@to - 2,x)
@to:        .word       @mn, @mm, @md, @me, @s, @c1, @c2
@plain:
            jsr         putc
            bra         @next
@mn:
            LDAX        mn
            bra         put_name
@mm:
            LDAX        mm
            bra         put_name
@md:
            jmp         put_md
@me:
            LDAX        me
            jmp         put_word
@s:
            lda         me
            dec
            ora         me + 1
            beq         @rts
            lda         #'s'
            bra         putc
@c1:
            lda         mc1
            bra         putc
@c2:
            lda         mc2
            bra         putc
@rts:
            rts
putc:
            sta         (op)
            inc         op
            bne         :+
            inc         op + 1
:
            rts
; A symbol's name: .A, .X
put_name:
            STAX        p1
            ldy         #S_LEN
            lda         (p1),y
            tax
            beq         :++
:
            iny
            lda         (p1),y
            jsr         putc
            dex
            bne         :-
:
            rts
; A string, .A, .X
put_str:
            STAX        p1
            ldy         #0
:
            lda         (p1),y
            beq         :+
            jsr         putc
            iny
            bne         :-
:
            rts
; The string after the jsr
put_text:
            pla
            sta         p1
            pla
            sta         p1 + 1
            ldy         #1
:
            lda         (p1),y
            beq         :+
            jsr         putc
            iny
            bra         :-
:
            tya
            clc
            adc         p1
            tax
            lda         p1 + 1
            adc         #0
            pha
            phx
            rts
.macro SAY      text
            jsr         put_text
            .byte       text, 0
.endmacro
; md, 3 bytes, in decimal
put_md:
            lda         md + 2
            bpl         :+
            lda         #'-'
            jsr         putc
            sec
            lda         #0
            sbc         md
            sta         md
            lda         #0
            sbc         md + 1
            sta         md + 1
:
            LDAX        md
; .A, .X in decimal
put_word:
            STAX        t0
            ldx         #0
            stz         t3                                  ; (<> 0: a digit's been)
@digit:
            ldy         #'0'
:
            lda         t0
            cmp         tens_lo,x
            lda         t1
            sbc         tens_hi,x
            bcc         :+
            sta         t1
            lda         t0
            sbc         tens_lo,x
            sta         t0
            iny
            bra         :-
:
            tya
            cpx         #4
            beq         @put
            cmp         #'0'
            bne         @put
            ldy         t3
            beq         @on
@put:
            sta         t3
            jsr         putc
@on:
            inx
            cpx         #5
            bne         @digit
            rts
tens_lo:    .byte       <10000, <1000, <100, 10, 1
tens_hi:    .byte       >10000, >1000, >100, 0, 0

; A mistake: the message .A, at mline; C = 1: of the function being compiled.  Said, and it ends
mistake:
            pha
            lda         #0
            rol
            sta         mfn
            lda         konst
            beq         :+
            stz         mfn
:
            LDR         op, mbuf
            lda         opts
            and         #O_INC
            bne         @nofile
            lda         file
            jsr         file_name
            jsr         put_str
            lda         #':'
            jsr         putc
            LDAX        mline
            jsr         put_word
            jsr         put_colon
@nofile:
            lda         mfn
            beq         :+
            LDAX        cf + F_NAME
            jsr         put_name
            jsr         put_colon
:
            pla
            pha
            and         #$7F
            jsr         expand
            pla
            bpl         :+
            jsr         put_md
:
; What's in mbuf said, and it ends: on fd 2; or to hylang, as an error of its
say_end:
            lda         #0
            jsr         putc
            lda         opts
            and         #O_PIPE
            beq         @hand
            jsr         t_start
            SAY         {"(error ", '"'}
            LDR         p1, mbuf
@next:
            lda         (p1)
            beq         @said
            cmp         #'"'
            beq         @quote
            cmp         #'\'
            bne         @plain
@quote:
            pha
            lda         #'\'
            jsr         putc
            pla
@plain:
            jsr         putc
            inc         p1
            bne         @next
            inc         p1 + 1
            bra         @next
@said:
            jsr         say_inval
            jsr         t_line
            jsr         t_end
            bra         @exit
@hand:
            LDR         r0, mbuf
            jsr         puts2
            jsr         say_nl
@exit:
            LDR         r0, s_mistake
            lda         #1
            jmp         EXITS
; What a check says (w_m, mn and me) put in the function's bank: lay_at
say_text:
            LDR         op, mbuf
            LDAX        cf + F_NAME
            jsr         put_name
            jsr         put_colon
            lda         w_m
            jsr         expand
            lda         #0
            jsr         putc
            lda         cf + F_BANK
            sta         lbank
            sec
            lda         op
            sbc         #<mbuf
            pha
            lda         op + 1
            sbc         #>mbuf
            tax
            pla
            jsr         lay
            LDR         np, mbuf
:
            lda         (np)
            php
            jsr         lay1
            inc         np
            bne         :+
            inc         np + 1
:
            plp
            bne         :--
            rts
put_colon:
            lda         #':'
            jsr         putc
            lda         #' '
            jmp         putc
s_mistake:  .byte       "a mistake in it", 0
; The name of the file .A (0 on).  OUT: .A, .X
file_name:
            tay
            MOVR        p1, names
:
            tya
            beq         @here
            jsr         past_str
            dey
            bra         :-
@here:
            LDAX        p1
            rts
; p1 past the string it's at
past_str:
            lda         (p1)
            inc         p1
            bne         :+
            inc         p1 + 1
:
            cmp         #0
            bne         past_str
            rts
; r0, a string, to fd 2
puts2:
            MOVR        p1, r0
            ldy         #0
            ldx         #0
:
            lda         (p1),y
            beq         :+
            iny
            bne         :-
            inx
            inc         p1 + 1
            bra         :-
:
            sty         r1
            stx         r1 + 1
            lda         #2
            jmp         WRITE
.macro SAY2     text
            jsr         say2
            .byte       text, 0
.endmacro
say2:
            pla
            clc
            adc         #1
            sta         r0
            sta         p2
            pla
            adc         #0
            sta         r0 + 1
            sta         p2 + 1
            jsr         puts2
            MOVR        p1, p2
            jsr         past_str
            jmp         (p1)
say_nl:
            SAY2        LF
            rts
say_inval:
            SAY         {'"', " :inval)"}
            rts

; The file whose name is .A, .X can't be done with: the error .Y
bad_file:
            phy
            pha
            phx
            LDR         op, mbuf
            plx
            pla
            jsr         put_str
            SAY         ": "
            MOVR        r0, op
            pla
            jsr         ERRSTR
            LDAX        op
            jsr         put_str
            jmp         say_end
cant_read:                                                  ; The one being read: the error .A
            tay
            phy
            lda         file
            jsr         file_name
            ply
            bra         bad_file
cant_room:
            MOVR        mline, r_line
            LDR         op, mbuf
            lda         #M_NOMEMORY
            jsr         expand
            jmp         say_end
