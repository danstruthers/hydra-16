; ****************************************************************************
; tar c|x|t[v][f file] [name ...] - files and directories as one file, and back (ustar: any PC's tar, and most of its
; programs, read and write it).  c: one made, of the files and the trees in the directories named; x: what's in it
; taken out, into the current directory (the directories it needs made; a file there already is replaced); t: what's in
; it listed.  Names after an x or a t: those alone, and what's in them.  f: the tar file (none, or -: fd 0, or fd 1 for
; a c).  v: each name said as it's done; with t, its length and time too.  (A - before the letters is as good)
;   A name is kept without a / before it, or a ./ or ../: what's taken out goes in the current directory, and one with a
; .. in it isn't.  Its time is kept, but a file taken out is as new (no call sets a file's time).  Links and such are
; said, and left.  What can't be is said ("tar: name: why"), and tar ends with code 1.
;   A tar file is blocks of 512 bytes: a header for each file (its fields: the F_*s, numbers in octal), then what's in it,
; its last block filled with 0s; and two blocks of 0s at the end (what's after them, as XMODEM's, isn't read).

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
TL_DEPTH        = 18                                        ; (As deep as a HydraFS tree can be, and its disk's root)
.include "toollib.inc"

            HYX2_PROGRAM "tar", main

F_C             = $01           ; c ...
F_X             = $02           ;   x ...
F_T             = $04           ;   t ...
F_V             = $08           ;   v ...
F_F             = $10           ;   and f

BLOCK           = 512
H_NAME          = 0             ; A header's fields: the name (100) ...
H_MODE          = 100           ;   what may be done with it (8: and its user's and group's numbers, 8 each) ...
H_SIZE          = 124           ;   its length (12) ...
H_TIME          = 136           ;   its time (12: seconds since 1970) ...
H_SUM           = 148           ;   the header's bytes added up, these as spaces (8) ...
H_TYPE          = 156           ;   what it is (1: '0' or 0 a file, '5' a directory) ...
H_MAGIC         = 257           ;   "ustar", 0, "00" ...
H_PREFIX        = 345           ;   and what's before the name and a / (155)
NAME_MAX        = 100
TO_1970         = 946684800     ; Seconds from 1970 to 2000
NAMES_MAX       = 254           ; Names given to x and t, at most

.zeropage
np:         .res        2                                   ; A name given
gp:         .res        2                                   ; Where the next of a block goes (getblk)

.bss
gfd:        .res        1                                   ; (getblk's fd)
afd:        .res        1                                   ; The tar file's fd ...
ffd:        .res        1                                   ;   and a file's
seeks:      .res        1                                   ; <> 0: SEEK goes past what isn't wanted of it
some:       .res        1                                   ; <> 0: a header's been read
isdir:      .res        1                                   ; The file: <> 0: a directory ...
type:       .res        1                                   ;   what it is ...
size:       .res        4                                   ;   its length, or what's left of it ...
time:       .res        4                                   ;   and its time (since 1970)
longer:     .res        1                                   ; <> 0: its name's in name (from a header before its own)
nlen:       .res        1
stopped:    .res        1                                   ; <> 0: no more of it's to be written
arc:        .res        2                                   ; The tar file's name
names:      .res        2                                   ; The names given (0: none)
found:      .res        NAMES_MAX                           ; Each: <> 0: there was one
ast:        .res        SR_SIZE                             ; The tar file's record
st:         .res        SR_SIZE
path:       .res        PATH_MAX + 2
name:       .res        PATH_MAX + 2
blk:        .res        BLOCK

.code
main:
            jsr         tl_start
            bne         @flags
            ldy         #0                                  ; The letters without their -
@letter:
            lda         (tl_arg),Y
            beq         @word
            ldx         #0
:
            lda         tl_flagset,X
            beq         @bad
            cmp         (tl_arg),Y
            beq         :+
            inx
            bra         :-
:
            lda         tl_bits,X
            tsb         tl_flags
            iny
            bra         @letter

@word:
            jsr         tl_next
@flags:
            LDR         arc, s_dash
            lda         tl_flags
            and         #F_F
            beq         @what
            lda         (tl_arg)
            beq         @bad
            MOVR        arc, tl_arg
            jsr         tl_next
@what:
            LDR         tl_pp, path
            lda         tl_flags
            and         #F_C | F_X | F_T
            cmp         #F_C
            beq         create
            cmp         #F_X
            beq         :+
            cmp         #F_T
            bne         @bad
:
            jmp         read

@bad:
            jmp         tl_badusage

; ****************************************************************************
; c

create:
            lda         (tl_arg)                            ; (Of nothing: no)
            beq         @bad
            LDR         tl_vdir, member
            LDR         tl_vpost, nothing
            LDR         tl_vfile, member
            lda         #1
            sta         afd
            jsr         isdash
            bne         @file
            lda         #F_V                                ; (The names would be in it)
            trb         tl_flags
            bra         @arg

@bad:
            jmp         tl_badusage

@file:
            MOVR        r0, arc
            lda         #O_WRITE
            ldx         #0
            jsr         CREATE
            bcs         @noarc
            sta         afd
            LDR         r0, ast                             ; (So it isn't put in itself)
            lda         afd
            jsr         FSTAT
            bcs         @noarc
@arg:
            ldy         #$FF                                ; Each name's path
:
            iny
            lda         (tl_arg),Y
            sta         path,Y
            beq         :+
            cpy         #PATH_MAX
            bcc         :-
            lda         #E_NAMETOOLONG
            bra         @failed
:
            LDR         r0, path
            LDR         r1, st
            jsr         STAT
            bcs         @failed
            LDR         r0, st
            jsr         member
            lda         st + SR_QTYPE
            and         #QT_DIR
            beq         @next
            jsr         tl_walk
            bra         @next

@failed:
            pha
            MOVR        r0, tl_arg
            pla
            jsr         tl_err
@next:
            jsr         tl_next
            bne         @arg
            jsr         zero                                ; Its end: two blocks of 0s
            jsr         putblk
            jsr         putblk
            jsr         tl_flush
            lda         afd
            jsr         CLOSE
            bcs         @noarc
            jmp         tl_end

@noarc:
            jmp         arcerr

; A directory (its header alone), or a file: the one at path, whose record's at r0
member:
            ldy         #SR_LENGTH + 3
:
            lda         (r0),Y
            sta         size - SR_LENGTH,Y
            dey
            cpy         #SR_LENGTH
            bcs         :-
            ldx         #0                                  ; Its time, since 1970
            ldy         #SR_MTIME
            clc
            php
:
            plp
            lda         (r0),Y
            adc         to1970,X
            sta         time,X
            php
            iny
            inx
            cpx         #4
            bcc         :-
            plp
            ldy         #SR_QTYPE
            lda         (r0),Y
            and         #QT_DIR
            sta         isdir
            beq         @file
            stz         size
            stz         size + 1
            stz         size + 2
            stz         size + 3
            bra         @name

@file:
            lda         afd                                 ; The tar file itself?  (Not if it's fd 1)
            cmp         #1
            beq         @open
            ldy         #SR_QPATH + 3
:
            lda         (r0),Y
            cmp         ast,Y
            bne         @open
            dey
            cpy         #SR_QPATH
            bcs         :-
            ldy         #SR_DEV
            lda         (r0),Y
            cmp         ast,Y
            bne         @open
            iny
            lda         (r0),Y
            cmp         ast,Y
            beq         nothing
@open:
            LDR         r0, path
            lda         #O_READ
            jsr         OPEN
            sta         ffd
            bcs         patherr
@name:
            jsr         header
            bcs         toolong
            jsr         putblk
            jsr         say
            lda         isdir
            beq         contents
nothing:
            clc
            rts

toolong:
            jsr         closef
            lda         #E_NAMETOOLONG
            sec
; Error .A about path, said.  OUT: C = 1 (tl_walk's: nothing in it)
patherr:
            pha
            LDR         r0, path
            pla
            jsr         tl_err
            sec
            rts

; The file's bytes, size of them, into the tar file: with 0s, if there aren't so many
contents:
            stz         stopped
@block:
            lda         size
            ora         size + 1
            ora         size + 2
            ora         size + 3
            beq         closef
            jsr         zero
            lda         stopped
            bne         @put
            lda         ffd
            jsr         getblk
            bcc         @put
            inc         stopped                             ; It's shorter than it was, or can't be read
            pha
            LDR         r0, path
            pla
            bne         :+
            LDR         r0, s_shorter
            jsr         tl_warn
            bra         @put
:
            jsr         tl_err
@put:
            jsr         putblk
            jsr         less
            bra         @block

; The file closed (a directory hasn't been opened)
closef:
            lda         isdir
            bne         :+
            lda         ffd
            jsr         CLOSE
:
            clc
            rts

; What's left of the file, a block less.  OUT: r1 = the bytes the block has of it
less:
            LDR         r1, BLOCK
            lda         size + 1
            cmp         #>BLOCK
            lda         size + 2
            ora         size + 3
            bne         @whole
            bcs         @whole
            MOVR        r1, size                            ; (The last)
            stz         size
            stz         size + 1
            rts

@whole:
            sec
            lda         size + 1
            sbc         #>BLOCK
            sta         size + 1
            bcs         :+
            lda         size + 2
            sbc         #0
            sta         size + 2
            bcs         :+
            dec         size + 3
:
            rts

nameless:
            sec
            rts

; The header made in blk, of path, size, time and isdir.  OUT: C = 1: the name's too long
header:
            jsr         zero
            LDR         r0, path                            ; The name: without what's before the first real part of it
@strip:
            jsr         strip
            lda         (r0)
            cmp         #'.'
            bne         @copy
            ldy         #1
            cmp         (r0),Y
            bne         @copy
            iny
            lda         (r0),Y
            beq         @copy
            cmp         #'/'
            bne         @copy
            lda         #3
            jsr         on
            bra         @strip

@copy:
            ldy         #0
:
            lda         (r0),Y
            sta         name,Y
            beq         :+
            iny
            bra         :-
:
            lda         isdir
            beq         :+
            lda         #'/'                                ; (A directory's ends with a /)
            sta         name,Y
            iny
            lda         #0
            sta         name,Y
:
            sty         nlen
            LDR         r0, name
            cpy         #NAME_MAX + 1
            bcc         @short
            tya                                             ; Longer than there's room for: cut in two at a /
            sbc         #NAME_MAX + 1
            tay
:
            lda         name,Y
            beq         nameless
            cmp         #'/'
            beq         :+
            iny
            bra         :-
:
            iny
            cpy         nlen                                ; (Not at the last)
            bcs         nameless
            tya
            pha
            dey
:
            dey
            lda         name,Y
            sta         blk + H_PREFIX,Y
            cpy         #0
            bne         :-
            pla
            jsr         on
@short:
            ldy         #0
:
            lda         (r0),Y
            beq         :+
            sta         blk,Y
            iny
            bra         :-
:
            ldx         #H_SIZE - H_MODE - 1                ; What's always the same
:
            lda         h_mode,X
            sta         blk + H_MODE,X
            dex
            bpl         :-
            ldx         #7
:
            lda         h_magic,X
            sta         blk + H_MAGIC,X
            dex
            bpl         :-
            lda         #'0'
            ldx         isdir
            beq         :+
            lda         #'7'                                ; (0000755)
            sta         blk + H_MODE + 4
            lda         #'5'
            sta         blk + H_MODE + 5
            sta         blk + H_MODE + 6
:
            sta         blk + H_TYPE
            ldx         #3
:
            lda         size,X
            sta         tl_num,X
            dex
            bpl         :-
            ldx         #H_SIZE + 10
            ldy         #11
            jsr         octal
            ldx         #3
:
            lda         time,X
            sta         tl_num,X
            dex
            bpl         :-
            ldx         #H_TIME + 10
            ldy         #11
            jsr         octal
            jsr         sum
            MOVR        tl_num, r0
            stz         tl_num + 2
            stz         tl_num + 3
            ldx         #H_SUM + 5
            ldy         #6
            jsr         octal
            stz         blk + H_SUM + 6
            clc
            rts

; tl_num in octal, .Y digits, the last at blk + .X
octal:
            lda         tl_num
            and         #7
            ora         #'0'
            sta         blk,X
            phy
            ldy         #3
:
            lsr         tl_num + 3
            ror         tl_num + 2
            ror         tl_num + 1
            ror         tl_num
            dey
            bne         :-
            ply
            dex
            dey
            bne         octal
            rts

; r0 = blk's bytes added up, H_SUM's made spaces first
sum:
            ldx         #7
            lda         #' '
:
            sta         blk + H_SUM,X
            dex
            bpl         :-
            stz         r0
            stz         r0 + 1
            ldx         #0
@byte:
            clc
            lda         blk,X
            adc         r0
            sta         r0
            bcc         :+
            inc         r0 + 1
            clc
:
            lda         blk + 256,X
            adc         r0
            sta         r0
            bcc         :+
            inc         r0 + 1
:
            inx
            bne         @byte
            rts

; blk's bytes all 0
zero:
            ldx         #0
:
            stz         blk,X
            stz         blk + 256,X
            inx
            bne         :-
            rts

; blk into the tar file (it can't be: said, and the end)
putblk:
            LDR         r0, blk
            LDR         r1, BLOCK
            lda         afd
            jsr         tl_wrall
            bcs         arcerr
            rts

; Error .A about the tar file: said, and the end
arcerr:
            pha
            MOVR        r0, arc
            pla
            jsr         tl_err
            jmp         tl_end

; ****************************************************************************
; x and t

read:
            stz         afd                                 ; The tar file: fd 0, or open
            stz         seeks
            stz         some
            stz         longer
            jsr         isdash
            beq         @names
            MOVR        r0, arc
            lda         #O_READ
            jsr         OPEN
            bcs         arcerr
            sta         afd
            LDR         r0, ast
            lda         afd
            jsr         FSTAT
            bcs         arcerr
            ldx         #3                                  ; (A length: a file, not a pipe or the like)
            lda         #0
:
            ora         ast + SR_LENGTH,X
            dex
            bpl         :-
            sta         seeks
@names:
            MOVR        names, tl_arg
            jsr         tl_count
            cmp         #NAMES_MAX + 1
            bcc         :+
            jmp         many
:
            ldx         #NAMES_MAX
:
            stz         found - 1,X
            dex
            bne         :-

entry:
            lda         afd
            jsr         getblk
            bcc         @block
            beq         @end                                ; (No more: no blocks of 0s there either)
            jmp         arcerr

@block:
            lda         blk                                 ; A block of 0s: the end
            bne         @header
@end:
            lda         some
            bne         :+
            jmp         notar
:
            jmp         done

@header:
            ldx         #H_SUM                              ; Is it one?
            ldy         #8
            jsr         number
            MOVR        time, tl_num
            jsr         sum
            lda         r0
            cmp         time
            bne         @not
            lda         r0 + 1
            cmp         time + 1
            beq         :+
@not:
            jmp         notar
:
            inc         some
            ldx         #H_TIME
            ldy         #12
            jsr         number
            ldx         #3
:
            lda         tl_num,X
            sta         time,X
            dex
            bpl         :-
            ldx         #H_SIZE
            ldy         #12
            jsr         number
            bcc         :+
            lda         #E_TOOBIG
            jmp         arcerr
:
            ldx         #3
:
            lda         tl_num,X
            sta         size,X
            dex
            bpl         :-
            lda         blk + H_TYPE
            sta         type
            cmp         #'L'                                ; The next one's name, too long for its header: GNU's ...
            beq         @longer
            cmp         #'x'                                ;   and POSIX's
            beq         @longer
            cmp         #'g'                                ; (What else there is about the next, or all of them)
            beq         @skip
            cmp         #'K'
            bne         @file
@skip:
            jsr         pass
            jmp         entry

@longer:
            jsr         long
            bra         @skip

@file:
            jsr         getname
            php
            stz         longer
            plp
            bcs         @skip
            jsr         wanted
            bne         @skip
            stz         isdir
            lda         type
            beq         @plain
            cmp         #'0'
            beq         @plain
            cmp         #'7'
            beq         @plain
            cmp         #'5'
            beq         @dir
            LDR         r0, path                            ; (A link, or a device)
            jsr         tl_prefix
            LDR         r0, s_notfile
            jsr         tl_puts2
            lda         #1
            sta         tl_code
            bra         @skip

@plain:
            lda         nlen                                ; (Its name ends with a /: a directory, from an old tar)
            beq         @do
@dir:
            lda         #1
            sta         isdir
@do:
            lda         tl_flags
            and         #F_X
            bne         :+
            jsr         list
            bra         @skip
:
            jsr         extract
            bra         @skip

; Not a tar file: said, and the end
notar:
            MOVR        r0, arc
            jsr         tl_prefix
            LDR         r0, s_notar
            jsr         tl_puts2
            lda         #1
            sta         tl_code
            bra         done

; Too many names: said, and the end
many:
            MOVR        r0, arc
            jsr         tl_prefix
            LDR         r0, s_many
            jsr         tl_puts2
            lda         #1
            sta         tl_code
            jmp         tl_end

; The end: the names there wasn't one of said
done:
            lda         afd                                 ; (fd 0: read to its end, so what writes it can finish)
            bne         :+
            jsr         getblk
            bcc         done
:
            MOVR        tl_arg, names
            ldx         #0
@name:
            lda         (tl_arg)
            beq         @end
            lda         found,X
            bne         :+
            phx
            MOVR        r0, tl_arg
            lda         #E_NOENT
            jsr         tl_err
            plx
:
            phx
            jsr         tl_next
            plx
            inx
            cpx         #NAMES_MAX
            bcc         @name
@end:
            jmp         tl_end

; What's left of the file passed: size, in whole blocks
pass:
            lda         size
            ora         size + 1
            ora         size + 2
            ora         size + 3
            beq         @done
            lda         seeks
            bne         @seek
            lda         afd
            jsr         getblk
            bcs         short
            jsr         less
            bra         pass

@seek:
            clc                                             ; (To a whole block)
            lda         size
            adc         #<(BLOCK - 1)
            php
            stz         r0
            plp
            lda         size + 1
            adc         #>(BLOCK - 1)
            and         #<~(>(BLOCK - 1))
            sta         r0 + 1
            lda         size + 2
            adc         #0
            sta         r1
            lda         size + 3
            adc         #0
            sta         r1 + 1
            lda         afd
            ldx         #1
            jsr         SEEK
            bcs         short
            lda         ast + SR_LENGTH                     ; (Past its end: there's less of it than there was)
            cmp         r0
            lda         ast + SR_LENGTH + 1
            sbc         r0 + 1
            lda         ast + SR_LENGTH + 2
            sbc         r1
            lda         ast + SR_LENGTH + 3
            sbc         r1 + 1
            lda         #0
            bcc         short
@done:
            rts

; There's no more of the tar file (.A = 0), or it can't be read (.A = the error)
short:
            cmp         #0
            beq         :+
            jmp         arcerr
:
            MOVR        r0, arc
            jsr         tl_prefix
            LDR         r0, s_ends
            jsr         tl_puts2
            lda         #1
            sta         tl_code
            jmp         done

; tl_num = the octal number in the .Y bytes at blk + .X.  OUT: C = 1: it's too big
number:
            stz         tl_num
            stz         tl_num + 1
            stz         tl_num + 2
            stz         tl_num + 3
            lda         blk,X
            bmi         @big                                ; (Not in octal: 8 GB or more)
@digit:
            lda         blk,X
            cmp         #' '                                ; (Spaces before it)
            beq         @next
            eor         #'0'
            cmp         #8
            bcs         @end
            pha
            phy
            ldy         #3
:
            asl         tl_num
            rol         tl_num + 1
            rol         tl_num + 2
            rol         tl_num + 3
            bcs         @over
            dey
            bne         :-
            ply
            pla
            ora         tl_num
            sta         tl_num
@next:
            inx
            dey
            bne         @digit
@end:
            clc
            rts

@over:
            ply
            pla
@big:
            sec
            rts

; The next file's name, from the first block of what's here: into name (longer: there's one)
long:
            jsr         pass0
            beq         @none
            lda         afd
            jsr         getblk
            bcs         short
            jsr         less                                ; (r1: its bytes)
            LDR         r0, blk
            lda         type
            cmp         #'L'
            beq         @copy
@find:
            ldx         #0                                  ; POSIX's: lines "LENGTH KEYWORD=VALUE", path's one of them
@match:
            lda         (r0)
            cmp         s_path,X
            beq         :+
            cpx         #0
            bne         @find                               ; (This byte again, as a first one)
            jsr         on1
            bcs         @none
            bra         @find
:
            jsr         on1
            bcs         @none
            inx
            lda         s_path,X
            bne         @match
@copy:
            ldy         #0
:
            lda         (r0),Y
            beq         :+
            cmp         #LF
            beq         :+
            sta         name,Y
            iny
            cpy         #PATH_MAX + 1
            bcc         :-
:
            lda         #0
            sta         name,Y
            inc         longer
@none:
            rts

; Z = 1: size is 0
pass0:
            lda         size
            ora         size + 1
            ora         size + 2
            ora         size + 3
            rts

; r0 a byte on, r1 one less.  OUT: C = 1: there are no more
on1:
            inc         r0
            bne         :+
            inc         r0 + 1
:
            lda         r1
            bne         :+
            dec         r1 + 1
:
            dec         r1
            lda         r1
            ora         r1 + 1
            cmp         #1
            lda         #0
            rol         a
            eor         #1
            lsr         a
            rts

; The file's name, as it's taken out, into path; nlen <> 0: it ended with a /.  OUT: C = 1: it can't be (said), or there's
; nothing of it
getname:
            lda         longer
            bne         @whole
            ldy         #0                                  ; From the header: what's before it ...
            lda         blk + H_MAGIC + 5                   ; (GNU's has other things there)
            bne         @last
            lda         blk + H_PREFIX
            beq         @last
:
            lda         blk + H_PREFIX,Y
            beq         :+
            sta         name,Y
            iny
            cpy         #PATH_MAX
            bcs         @long
            bra         :-
:
            lda         #'/'
            sta         name,Y
            iny
@last:
            ldx         #0                                  ;   and it
:
            lda         blk,X
            beq         :+
            sta         name,Y
            iny
            cpy         #PATH_MAX + 1
            bcs         @long
            inx
            cpx         #NAME_MAX
            bcc         :-
:
            lda         #0
            sta         name,Y
@whole:
            LDR         r0, name
            jsr         strip
            ldy         #$FF
:
            iny
            lda         (r0),Y
            sta         path,Y
            bne         :-
            stz         nlen
            cpy         #0                                  ; (The current directory itself: there already)
            beq         @none
            cpy         #PATH_MAX + 1
            bcs         @long
            lda         path - 1,Y
            cmp         #'/'
            bne         :+
            sta         nlen
            lda         #0
            sta         path - 1,Y
:
            ldy         #0                                  ; A .. in it?
@part:
            lda         path,Y
            cmp         #'.'
            bne         @on
            cmp         path + 1,Y
            bne         @on
            lda         path + 2,Y
            beq         @up
            cmp         #'/'
            beq         @up
@on:
            lda         path,Y
            beq         @fine
            iny
            cmp         #'/'
            bne         @on
            bra         @part

@fine:
            clc
            rts

@long:
            lda         #0
            sta         name + PATH_MAX
            LDR         r0, name
            lda         #E_NAMETOOLONG
            jsr         tl_err
@none:
            sec
            rts

@up:
            LDR         r0, path
            jsr         tl_prefix
            LDR         r0, s_up
            jsr         tl_puts2
            lda         #1
            sta         tl_code
            sec
            rts

; r0 past the /s and ./s it starts with (a . alone too)
strip:
            lda         (r0)
            cmp         #'/'
            beq         @one
            cmp         #'.'
            bne         @done
            ldy         #1
            lda         (r0),Y
            beq         @one
            cmp         #'/'
            bne         @done
            lda         #2
            .byte       $2C                                 ; (BIT abs: past the lda)
@one:
            lda         #1
            jsr         on
            bra         strip

@done:
            rts

; r0 on by .A
on:
            clc
            adc         r0
            sta         r0
            bcc         :+
            inc         r0 + 1
:
            rts

; Is path one of the names given, or in one (or are there none)?  OUT: Z = 1: yes
wanted:
            MOVR        np, names
            lda         (np)
            beq         @yes
            ldx         #0
@name:
            ldy         #0
:
            lda         (np),Y
            beq         @whole
            cmp         path,Y
            bne         @next
            iny
            bra         :-

@whole:
            lda         path,Y
            beq         @mine
            cmp         #'/'
            beq         @mine
            dey                                             ; (Or the name ended with it)
            lda         (np),Y
            iny
            cmp         #'/'
            bne         @next
@mine:
            lda         #1
            sta         found,X
@yes:
            lda         #0
            rts

@next:
            lda         (np),Y                              ; The next name
            beq         :+
            iny
            bra         @next
:
            tya
            sec
            adc         np
            sta         np
            bcc         :+
            inc         np + 1
:
            inx
            lda         (np)
            bne         @name
            inc         a
            rts

; t: the file listed (v: its length and time before it)
list:
            lda         tl_flags
            and         #F_V
            beq         shown
            ldx         #3
:
            lda         size,X
            sta         tl_num,X
            dex
            bpl         :-
            lda         #9
            jsr         tl_dec
            jsr         tl_space
            ldx         #0                                  ; (Since 2000; before it: 2000)
            sec
            php
:
            plp
            lda         time,X
            sbc         to1970,X
            sta         r2,X
            php
            inx
            cpx         #4
            bcc         :-
            plp
            bcs         :+
            stz         r2
            stz         r2 + 1
            stz         r2 + 2
            stz         r2 + 3
:
            LDR         r0, r2
            jsr         tl_date
            jsr         tl_space
            bra         shown

; v: its name said
say:
            lda         tl_flags
            and         #F_V
            beq         unsaid
shown:
            LDR         r0, path
            jsr         tl_puts
            lda         isdir
            beq         :+
            lda         #'/'
            jsr         tl_putc
:
            jmp         tl_nl

unsaid:
            rts

; x: the file, or the directory, made (its directories first, if they aren't there), and size left for pass
extract:
            jsr         make
            bcc         @made
            cmp         #E_NOENT
            bne         @failed
            jsr         parents
            bcs         @failed
            jsr         make
            bcs         @failed
@made:
            sta         ffd
            jsr         say
            lda         isdir
            bne         @done
@block:
            jsr         pass0
            beq         @close
            lda         afd
            jsr         getblk
            bcs         @short
            jsr         less
            LDR         r0, blk
            lda         ffd
            jsr         tl_wrall
            bcc         @block
            pha
            jsr         closef
            pla
@failed:
            jsr         patherr
@done:
            rts

@close:
            lda         ffd
            jsr         CLOSE
            bcs         @failed
            rts

@short:
            pha
            jsr         closef
            pla
            jmp         short

; path made: a file, open to write (.A = its fd), or a directory (there already: as good).  OUT: C = 1, .A = the error
make:
            LDR         r0, path
            lda         isdir
            bne         mkdir
            lda         #O_WRITE
            ldx         #0
            jmp         CREATE

mkdir:
            LDR         r0, path
            LDR         r1, st
            jsr         STAT
            bcs         :+
            lda         st + SR_QTYPE
            and         #QT_DIR
            cmp         #QT_DIR
            lda         #E_NOTDIR
            rol         a                                   ; (C the other way round)
            eor         #1
            ror         a
            rts
:
            cmp         #E_NOENT
            sec
            bne         :+
            LDR         r0, path
            lda         #O_READ
            ldx         #DM_DIR
            jsr         CREATE
            bcs         :+
            jsr         CLOSE
            clc
:
            rts

; The directories path is in, each made if it isn't there.  OUT: C = 1, .A = the error
parents:
            ldy         #0
@byte:
            iny
            lda         path,Y
            beq         @done
            cmp         #'/'
            bne         @byte
            lda         #0
            sta         path,Y
            phy
            jsr         mkdir
            ply
            pha
            lda         #'/'
            sta         path,Y
            pla
            bcc         @byte
            rts

@done:
            clc
            rts

; ****************************************************************************

; The next 512 bytes of fd .A into blk (fewer: a file's last).  OUT: C = 0; or C = 1, .A = 0 (Z = 1): there are none; or
; the error
getblk:
            sta         gfd
            LDR         gp, blk
@more:
            MOVR        r0, gp
            sec
            lda         #<(blk + BLOCK)
            sbc         gp
            sta         r1
            lda         #>(blk + BLOCK)
            sbc         gp + 1
            sta         r1 + 1
            ora         r1
            beq         @full
            lda         gfd
            jsr         READ
            bcs         @error
            sta         r1                                  ; (What there was)
            stx         r1 + 1
            ora         r1 + 1
            beq         @end
            clc
            lda         gp
            adc         r1
            sta         gp
            lda         gp + 1
            adc         r1 + 1
            sta         gp + 1
            bra         @more

@end:
            lda         gp                                  ; Some of a block: that's one
            cmp         #<blk
            bne         @full
            lda         gp + 1
            cmp         #>blk
            bne         @full
            lda         #0
            sec
            rts

@full:
            clc
            rts

@error:
            cmp         #0
            sec
            rts

; Is the tar file's name -?  OUT: Z = 1: yes
isdash:
            MOVR        r0, arc
            lda         (r0)
            cmp         #'-'
            bne         :+
            ldy         #1
            lda         (r0),Y
:
            rts

.rodata
to1970:     .dword      TO_1970
h_mode:     .byte       "0000644", 0, "0000000", 0, "0000000", 0
h_magic:    .byte       "ustar", 0, "00"
s_dash:     .byte       "-", 0
s_path:     .byte       " path=", 0
s_shorter:  .byte       "a file got shorter as it was read", 0
s_notar:    .byte       ": not a tar file", LF, 0
s_many:     .byte       ": too many names (254 at most)", LF, 0
s_ends:     .byte       ": ends too soon", LF, 0
s_notfile:  .byte       ": not a file or a directory", LF, 0
s_up:       .byte       ": not in the current directory", LF, 0
tl_name:    .byte       "tar", 0
tl_flagset: .byte       "cxtvf", 0
tl_usage:   .byte       "tar c|x|t[v][f file] [name ...]", 0

.include "toollib.s"
