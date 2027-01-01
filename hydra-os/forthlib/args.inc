; ****************************************************************************
; args.inc - forth's arguments: argc and arg (included by hydra.s, lib hydra, and args.s, lib args)

            HEADER      "argc", 0
argc:                                                       ; ( -- n ): forth's arguments (forth file.fs a b: 3, the
            jsr         argl_first                          ;   file's name the first); at the console, 0
            stz         tmp
            stz         tmp + 1
@arg:
            bcs         @push
            inc         tmp
            bne         :+
            inc         tmp + 1
:
            jsr         argl_next
            bra         @arg
@push:
            lda         tmp
            ldy         tmp + 1
            PUSHAY
            rts

            HEADER      "arg", 0
arg:                                                        ; ( n -- c-addr u ): argument n (0: the file's name); past
            lda         dhi,x                               ;   the last, 0 0
            sta         tmp + 1
            lda         dlo,x
            sta         tmp
            jsr         argl_first
@find:
            bcs         @none
            lda         tmp
            bne         :+
            lda         tmp + 1
            beq         @found
            dec         tmp + 1
:
            dec         tmp
            jsr         argl_next
            bra         @find
@found:
            lda         w
            sta         dlo,x
            lda         w + 1
            sta         dhi,x
            ldy         #0                                  ; (Its length)
:
            lda         (w),y
            beq         :+
            iny
            bne         :-
:
            tya
            ldy         #0
            PUSHAY
            rts
@none:
            stz         dlo,x
            stz         dhi,x
            dex
            stz         dlo,x
            stz         dhi,x
            rts

; w = the first argument.  OUT: C = 1 if there's none (forth -l's -l isn't one: none, as at the console)
argl_first:
            sec
            lda         login
            bne         @none
            lda         argp
            sta         w
            lda         argp + 1
            sta         w + 1
            ora         w
            bne         argl_is
            sec
@none:
            rts

; w past its argument, to the next.  OUT: C = 1 if there's none (the empty one after the last)
argl_next:
            lda         (w)
            pha
            inc         w
            bne         :+
            inc         w + 1
:
            pla
            bne         argl_next
argl_is:
            lda         (w)
            bne         :+
            sec
            rts
:
            clc
            rts
