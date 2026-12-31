; ****************************************************************************
; ls [-ldUtSrC1] [name ...] - each name: a directory's entries (its stat records, read some at a time: any number), or a file's own record;
; none: the current directory (.).  A line an entry: its name, and a / after a directory's.  -l: its mode, device
; and instance, length, time and name ("d-rwxrwxrwx fr      512 2000-01-01 00:00 lib"; a z after the d, or the -: a
; compressed file, or a directory whose files are); -d: a directory itself,
; not its entries.  A name that isn't there is said ("ls: name: why"), and ls ends with code 1.
; They're sorted: by name (capitals as small letters), or -t by time (the newest first), -S by length (the longest
; first), those the same by name; -r: the other way round.  A database's
; folders (HyBase's, #h) keep the order they come in, which is their question's, unless -t, -S or -r asks for another.  -U: not sorted, in the directory's own order, each shown as
; it's read (a line an entry).  On a console they're in as many columns as it's wide for (across, then down); into a
; file or a pipe, a line an entry.  -C: columns wherever it goes; -1: lines, on a console too; -l's lines are one each.
; The files named are sorted together, and come before what's in the directories named.
; A directory of any size is sorted in the room there is (memory past the break: KEEP_MAX entries at most): those that
; come first are kept as it's read, and shown; then it's read again, for the first after those, until there are no more.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"

            HYX2_PROGRAM "ls", main

F_L             = $01           ; -l
F_D             = $02           ; -d
F_U             = $04           ; -U
F_T             = $08           ; -t
F_S             = $10           ; -S
F_R             = $20           ; -r
F_C             = $40           ; -C
F_1             = $80           ; -1
RECS            = 8             ; Records read at a time
KEEP_MAX        = 240           ; Records kept, sorted, at a time, at most (15K; 4 a page)
SR_ORD          = SR_SIZE - 2   ; In a record: which it is of those read, from 1 (2; so that no two are the same)

.zeropage
rec:        .res        2                                   ; An entry's stat record
name:       .res        2                                   ;   and the name shown for it
dir:        .res        2                                   ; The directory's
q:          .res        2                                   ; Another record, compared with it

.bss
st:         .res        SR_SIZE
left:       .res        1                                   ; The entries read, still to show ...
fd:         .res        1                                   ;   and their directory
bits:       .res        1                                   ; (A mode's permissions, shifting out)
recs:       .res        SR_SIZE * RECS
args:       .res        2                                   ; The first name
isdir:      .res        1                                   ; <> 0: a directory's entries sorted; 0: the names given
first:      .res        1                                   ; <> 0: they're being read for the first time
have:       .res        1                                   ; <> 0: some have been shown, the last of them last
more:       .res        1                                   ; <> 0: there are some after those kept
ord:        .res        2                                   ; The one read, from 1
n:          .res        1                                   ; Those kept ...
ordl:       .res        KEEP_MAX                            ;   where each is, in order
ordh:       .res        KEEP_MAX
room:       .res        1                                   ; How many there's room for (0: not asked for yet) ...
kept:       .res        2                                   ;   and where
lo:         .res        1                                   ; (keep's search: where it goes is from here ...
hi:         .res        1                                   ;   to here)
asis:       .res        1                                   ; <> 0: in the order they come in
at:         .res        1                                   ; (The one being shown)
nextrec:    .res        2                                   ; The next record in recs
longest:    .res        1                                   ; -C: the longest name's length ...
cols:       .res        1                                   ;   the columns ...
col:        .res        1                                   ;   the one next ...
pad:        .res        1                                   ;   and the spaces before it
last:       .res        SR_SIZE

.code
main:
            jsr         tl_start
            and         #F_U
            bne         :+
            jmp         sorted
:
            lda         (tl_arg)
            bne         @arg
            LDR         r0, s_dot                           ; None: .
            jsr         one
            jmp         tl_end

@arg:
            MOVR        r0, tl_arg
            jsr         one
            jsr         tl_next
            bne         @arg
            jmp         tl_end

; Error .A about name, said
failed:
            pha
            MOVR        r0, name
            pla
            jmp         tl_err

; The name at r0: a directory's entries, or its own
one:
            MOVR        name, r0
            LDR         r1, st
            jsr         STAT
            bcs         failed
            LDR         rec, st
            lda         st + SR_QTYPE
            and         #QT_DIR
            beq         @own                                ; (A file: its record, by the name given)
            lda         tl_flags
            and         #F_D
            beq         :+
@own:
            jmp         line
:
            MOVR        r0, name                            ; A directory: its entries
            lda         #O_READ
            jsr         OPEN
            bcs         failed
            sta         fd
            MOVR        dir, name
@read:
            LDR         r0, recs
            LDR         r1, SR_SIZE * RECS
            lda         fd
            jsr         READ
            bcs         @bad
            sta         left                                ; Records: bytes / 64
            stx         r0
            ora         r0
            beq         @done
            lda         left
            asl         a
            rol         r0
            asl         a
            rol         r0
            lda         r0
            sta         left
            beq         @done                               ; (Part of one: nothing to show)
            LDR         rec, recs
@entry:
            MOVR        name, rec                           ; (Its name: the record's own)
            jsr         line
            clc
            lda         rec
            adc         #SR_SIZE
            sta         rec
            bcc         :+
            inc         rec + 1
:
            dec         left
            bne         @entry
            bra         @read

@done:
            lda         fd
            jmp         CLOSE

@bad:
            pha
            jsr         @done
            MOVR        name, dir
            pla
            jmp         failed

; An entry's line: record rec, by name
line:
            lda         tl_flags
            and         #F_L
            bne         :+
            jmp         @name
:
            ldy         #SR_QTYPE                           ; -l: its mode: d (a directory), a (append-only), or -
            lda         (rec),Y
            and         #QT_DIR
            beq         :+
            lda         #'d'
            bra         @type

:
            ldy         #SR_MODE + 1
            lda         (rec),Y
            and         #DM_APPEND
            beq         :+
            lda         #'a'
            bra         @type

:
            lda         #'-'
@type:
            jsr         tl_putc
            ldy         #SR_QTYPE                           ; ... z (compressed: a file, or a directory's), or -
            lda         (rec),Y
            and         #QT_COMPRESS
            bne         :+
            ldy         #SR_MODE + 1
            lda         (rec),Y
            and         #DM_COMPRESS
:
            beq         :+
            lda         #'z' ^ '-'
:
            eor         #'-'
            jsr         tl_putc
            ldy         #SR_MODE                            ; ... rwxrwxrwx (its low 9 bits)
            lda         (rec),Y
            sta         bits
            iny
            lda         (rec),Y
            lsr         a                                   ; (C: bit 8)
            ldx         #0
@bit:
            lda         #'-'
            bcc         :+
            lda         s_rwx,X
:
            jsr         tl_putc
            inx
            cpx         #9
            beq         :+
            asl         bits                                ; (C: the next bit)
            bra         @bit

:
            jsr         tl_space
            ldy         #SR_DEV                             ; Its device and instance
            lda         (rec),Y
            jsr         tl_putc
            iny
            lda         (rec),Y
            bne         :+
            lda         #'-'
:
            jsr         tl_putc
            ldy         #SR_LENGTH + 3                      ; Its length
            ldx         #3
:
            lda         (rec),Y
            sta         tl_num,X
            dey
            dex
            bpl         :-
            lda         #9
            jsr         tl_dec
            jsr         tl_space
            clc                                             ; Its time
            lda         rec
            adc         #SR_MTIME
            sta         r0
            lda         rec + 1
            adc         #0
            sta         r0 + 1
            jsr         tl_date
            jsr         tl_space
@name:
            MOVR        r0, name                            ; Its name (a / after a directory's, but with -l)
            jsr         tl_puts
            lda         tl_flags
            and         #F_L
            bne         @nl
            ldy         #SR_QTYPE
            lda         (rec),Y
            and         #QT_DIR
            beq         @nl
            lda         #'/'
            jsr         tl_putc
@nl:
            jmp         tl_nl

; ---- In order

sorted:
            jsr         memory
            lda         (tl_arg)
            bne         :+
            LDR         tl_arg, s_dot                       ; (None: .)
:
            MOVR        args, tl_arg
            stz         asis
            stz         isdir                               ; The files named (and directories, with -d)
            jsr         group
            MOVR        tl_arg, args
            lda         tl_flags
            and         #F_D
            bne         @end
@arg:                                                       ; Then what's in each directory
            MOVR        r0, tl_arg
            LDR         r1, st
            jsr         STAT
            bcs         @next                               ; (Said already)
            lda         st + SR_QTYPE
            and         #QT_DIR
            beq         @next
            MOVR        dir, tl_arg
            lda         #1
            sta         isdir
            lda         st + SR_DEV                         ; (A database's: as they come)
            cmp         #'h'
            bne         :+
            lda         tl_flags
            and         #F_T | F_S | F_R
            bne         :+
            inc         asis
:
            jsr         group
            stz         asis
@next:
            jsr         tl_next
            bne         @arg
@end:
            jmp         tl_end

; Those of dir, or the names given, shown in order
group:
            stz         have
            stz         longest
            stz         col
            lda         #1
            sta         first
@pass:
            jsr         pass
            bcs         @done
            lda         n
            beq         @done
            lda         first
            beq         :+
            jsr         columns
            stz         first
:
            stz         at
@show:
            ldx         at
            lda         ordl,X
            sta         rec
            lda         ordh,X
            sta         rec + 1
            jsr         show
            inc         at
            lda         at
            cmp         n
            bne         @show
            ldy         #SR_SIZE - 1                        ; (The last of them: the next are after it)
:
            lda         (rec),Y
            sta         last,Y
            dey
            bpl         :-
            inc         have
            lda         more
            bne         @pass
@done:
            lda         col
            beq         :+
            jmp         tl_nl
:
            rts

; Room for the records kept, past the break: KEEP_MAX of them, or half as many ...
memory:
            stz         r0
            stz         r0 + 1
            jsr         BREAK
            MOVR        kept, r0
            lda         #KEEP_MAX / 4
            sta         room                                ; (Pages)
@try:
            lda         kept
            sta         r0
            clc
            lda         kept + 1
            adc         room
            sta         r0 + 1
            jsr         BREAK
            bcc         :+
            lsr         room
            bne         @try
            LDR         r0, s_nomem
            jsr         tl_warn
            jmp         tl_end
:
            asl         room                                ; (Records)
            asl         room
            rts

; Read once, all of them: the first after last kept, as many as there's room for.  OUT: C = 1: the directory can't be read (said)
pass:
            stz         n
            stz         more
            stz         ord
            stz         ord + 1
            stz         left
            lda         isdir
            bne         :+
            MOVR        tl_arg, args
            bra         @entry
:
            MOVR        r0, dir
            lda         #O_READ
            jsr         OPEN
            bcc         :+
            tax
            MOVR        name, dir
            txa
            jsr         failed
            sec
            rts
:
            sta         fd
@entry:
            jsr         fetch
            bcs         @end
            lda         ord
            ldy         #SR_ORD
            sta         (rec),Y
            iny
            lda         ord + 1
            sta         (rec),Y
            lda         have                                ; Shown already?
            beq         :+
            LDR         q, last
            jsr         after
            bcc         @entry
:
            jsr         keep
            bra         @entry
@end:
            lda         isdir
            beq         :+
            lda         fd
            jsr         CLOSE
:
            clc
            rts

; The next one: its record at rec, its place ord.  OUT: C = 1 there's none
fetch:
            inc         ord
            bne         :+
            inc         ord + 1
:
            lda         isdir
            beq         @name
            lda         left
            bne         @rec
            LDR         r0, recs
            LDR         nextrec, recs
            LDR         r1, SR_SIZE * RECS
            lda         fd
            jsr         READ
            bcs         @bad
            sta         left                                ; Records: bytes / 64
            stx         r0
            ora         r0
            beq         @none
            lda         left
            asl         a
            rol         r0
            asl         a
            rol         r0
            lda         r0
            sta         left
            beq         @none                               ; (Part of one)
@rec:
            dec         left
            MOVR        rec, nextrec
            MOVR        name, rec
            clc
            lda         rec
            adc         #SR_SIZE
            sta         nextrec
            lda         rec + 1
            adc         #0
            sta         nextrec + 1
            bra         @len

@bad:
            tax
            lda         first                               ; (Said once)
            beq         @none
            MOVR        name, dir
            txa
            jsr         failed
@none:
            sec
            rts

@name:                                                      ; A name given
            lda         (tl_arg)
            beq         @none
            MOVR        name, tl_arg
            MOVR        r0, tl_arg
            LDR         r1, recs
            jsr         STAT
            bcs         @not
            jsr         tl_next
            LDR         rec, recs
            lda         recs + SR_QTYPE
            and         #QT_DIR
            beq         @len
            lda         tl_flags                            ; (A directory: what's in it, later)
            and         #F_D
            bne         @len
            jmp         fetch
@len:                                                       ; The longest?
            jsr         length
            cmp         longest
            bcc         :+
            sta         longest
:
            clc
            rts

@not:
            tax
            lda         first
            beq         :+
            txa
            jsr         failed
:
            jsr         tl_next
            jmp         fetch

; .A = the length of name as it's shown (rec: its record): with a / if it's a directory's
length:
            ldy         #$FF
:
            iny
            lda         (name),Y
            bne         :-
            tya
            pha
            ldy         #SR_QTYPE
            lda         (rec),Y
            and         #QT_DIR
            cmp         #1                                  ; (C = 1: a directory's)
            pla
            adc         #0
            rts

; The record rec kept, if it's one of the first so far (room of them)
keep:
            ldx         n
            cpx         room
            bcc         @room
            inc         more
            bne         :+                                  ; (255 of them, and one: still some)
            dec         more
:
            jsr         kept_x                              ; Full: is it before the last?
            jsr         after
            bcs         @no
            dec         n                                   ; (The last's place is its)
            MOVR        r0, q
            bra         @copy
@no:
            rts

@room:                                                      ; r0 = kept + n * 64
            stz         r0
            txa
            lsr         a
            ror         r0
            lsr         a
            ror         r0
            sta         r0 + 1
            clc
            lda         r0
            adc         kept
            sta         r0
            lda         r0 + 1
            adc         kept + 1
            sta         r0 + 1
@copy:
            ldy         #SR_SIZE - 1
:
            lda         (rec),Y
            sta         (r0),Y
            dey
            bpl         :-
            stz         lo                                  ; Its place: the middle one looked at, then half of them ...
            lda         n
            sta         hi
@half:
            lda         lo
            cmp         hi
            bcs         @place
            adc         hi                                  ; (C = 0)
            ror         a
            tax
            inx
            jsr         kept_x                              ; (The .Xth, from 0)
            jsr         after
            bcs         :+
            dex
            stx         hi
            bra         @half
:
            stx         lo
            bra         @half
@place:
            ldx         n                                   ; Those after it moved up one
@move:
            cpx         lo
            beq         @here
            lda         ordl - 1,X
            sta         ordl,X
            lda         ordh - 1,X
            sta         ordh,X
            dex
            bra         @move
@here:
            lda         r0
            sta         ordl,X
            lda         r0 + 1
            sta         ordh,X
            inc         n
            rts

; q = the kept record before the .Xth (.X: 1 at least)
kept_x:
            lda         ordl - 1,X
            sta         q
            lda         ordh - 1,X
            sta         q + 1
            rts

; Does the record rec come after q?  OUT: C = 1 yes; C = 0 no, or it's the same one.  Keeps .X
after:
            phx
            ldy         #SR_MTIME + 3
            lda         tl_flags
            bit         #F_T
            bne         @number
            ldy         #SR_LENGTH + 3
            and         #F_S
            beq         @names
@number:                                                    ; (The greater first)
            ldx         #4
:
            lda         (rec),Y
            cmp         (q),Y
            bne         @differ
            dey
            dex
            bne         :-
@names:
            lda         asis
            bne         @order
            ldy         #0
:
            lda         (rec),Y
            jsr         small
            sta         bits
            lda         (q),Y
            jsr         small
            cmp         bits
            bne         @differ
            iny
            cmp         #0
            bne         :-
@order:
            ldy         #SR_ORD + 1                         ; The same names (/bin's, bound from two): as they came
            lda         (q),Y
            cmp         (rec),Y
            bne         @differ
            dey
            lda         (q),Y
            cmp         (rec),Y
            bne         @differ
            plx
            clc
            rts

@differ:                                                    ; C = 1: rec's before q ...
            lda         #0
            rol         a
            tax
            lda         tl_flags                            ;   but with -r
            and         #F_R
            bne         :+
            txa
            eor         #1
            tax
:
            txa
            lsr         a
            plx
            rts

; .A: a capital as a small letter
small:
            cmp         #'A'
            bcc         :+
            cmp         #'Z' + 1
            bcs         :+
            ora         #$20
:
            rts

; The record rec shown: a line, or the next column
show:
            lda         isdir
            beq         @arg
            MOVR        name, rec
            bra         @shown
@arg:                                                       ; Its name, as it was given
            ldy         #SR_ORD
            lda         (rec),Y
            sta         ord
            iny
            lda         (rec),Y
            sta         ord + 1
            MOVR        tl_arg, args
:
            lda         ord
            bne         :+
            dec         ord + 1
:
            dec         ord
            lda         ord
            ora         ord + 1
            beq         :+
            jsr         tl_next
            bra         :--
:
            MOVR        name, tl_arg
@shown:
            lda         cols
            bne         :+
            jmp         line
:
            lda         col
            beq         @name
            ldx         pad
:
            jsr         tl_space
            dex
            bne         :-
@name:
            MOVR        r0, name
            jsr         tl_puts
            ldy         #SR_QTYPE
            lda         (rec),Y
            and         #QT_DIR
            beq         :+
            lda         #'/'
            jsr         tl_putc
:
            inc         col
            lda         col
            cmp         cols
            bcc         :+
            stz         col
            jmp         tl_nl
:
            jsr         length                              ; (To the next one)
            sta         pad
            clc
            lda         longest
            adc         #2
            sec
            sbc         pad
            sta         pad
            rts

; cols = the columns the console has room for, 2 spaces between them (0: lines, not columns)
columns:
            stz         cols
            lda         tl_flags
            and         #F_L | F_1
            bne         @done
            bit         tl_flags                            ; (V: -C)
            bvs         :+
            jsr         isconsole
            bne         @done
:
            jsr         console                             ; (The last place left free; no spaces after the last)
            inc         a
            inc         longest
            inc         longest
@each:
            inc         cols
            sec
            sbc         longest
            bcc         :+
            cmp         longest
            bcs         @each
:
            dec         longest
            dec         longest
@done:
            rts

; Is fd 1 a console: a window's cons, #c's or the screen's, #k?  OUT: Z = 1: yes
isconsole:
            LDR         r0, recs
            lda         #1
            jsr         FSTAT
            bcs         @no
            lda         recs + SR_DEV
            cmp         #'c'
            beq         :+
            cmp         #'k'
            bne         @done
:
            ldy         #4
:
            lda         recs + SR_NAME,Y
            cmp         s_cons,Y                            ; (And its end)
            bne         @done
            dey
            bpl         :-
            lda         #0
            rts
@no:
            lda         #1
@done:
            rts

; .A = the characters in a line of the console (consctl's "size C R"; 80 if it doesn't say)
console:
            LDR         r0, s_consctl
            lda         #O_READ
            jsr         OPEN
            bcs         @none
            sta         fd
            LDR         r0, recs
            LDR         r1, SR_SIZE * RECS - 1
            lda         fd
            jsr         READ
            bcc         :+
            lda         #0
            tax
:
            clc
            adc         #<recs
            sta         r0
            txa
            adc         #>recs
            sta         r0 + 1
            lda         #0
            sta         (r0)
            lda         fd
            jsr         CLOSE
            LDR         r0, recs
@line:
            ldy         #0
:
            lda         (r0),Y
            beq         @none
            cmp         s_size,Y
            bne         @skip
            iny
            cpy         #5
            bne         :-
            lda         #0
@digit:
            sta         bits
            lda         (r0),Y
            iny
            sec
            sbc         #'0'
            cmp         #10
            bcs         @have
            sta         pad
            lda         bits                                ; (* 10)
            asl         a
            asl         a
            adc         bits
            asl         a
            adc         pad
            bra         @digit
@have:
            lda         bits
            cmp         #20
            bcs         @done
@none:
            lda         #80
@done:
            rts

@skip:                                                      ; (On to the next line)
            lda         (r0)
            beq         @none
            inc         r0
            bne         :+
            inc         r0 + 1
:
            cmp         #LF
            bne         @skip
            bra         @line

.rodata
s_consctl:  .byte       "/dev/consctl", 0
s_cons:     .byte       "cons", 0
s_nomem:    .byte       "out of memory", 0
s_size:     .byte       "size "
s_dot:      .byte       ".", 0, 0                           ; (And no name after it)
s_rwx:      .byte       "rwxrwxrwx"
tl_name:    .byte       "ls", 0
tl_flagset: .byte       "ldUtSrC1", 0
tl_usage:   .byte       "ls [-ldUtSrC1] [name ...]", 0

.include "toollib.s"
