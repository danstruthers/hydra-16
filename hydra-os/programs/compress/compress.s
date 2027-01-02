; ****************************************************************************
; compress [-d] name ... - each file made a compressed one, which every program reads and writes as it did (HydraFS's:
; docs/design/plans/COMPRESS.md); each directory, all that's in it, and it's marked, so what's made in it from now on is too.  -d: plain files, and directories without the mark.  One that's so already is left as it is.  A file is
; copied to compress.tmp beside it, which then takes its name, its mode and its place in one request (with the power cut, it's the one or
; the other, whole); what can't be is said, and the file's as it was.
;
; compress [-d] - fd 0 to fd 1, packed: a compressed stream (docs/design/plans/COMPRESS.md), which compress -d, an fd
; opened with O_COMPRESS and the PC's compress.js unpack.  Packing, what comes on fd 0 is gathered a moment (GAP ticks
; for more, TURN in all: a file read in little pieces, as /pc's is, packs better in big ones) and then sent, so a slow
; line's other end is never far behind.  The work's the kernel's: COMPRESS makes fd 1 (-d: fd 0) a compressed stream, and this copies.
; -d ends at the stream's end: what comes after it on fd 0 isn't read.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"

            HYX2_PROGRAM "compress", main

F_D             = $01           ; -d
BUF_SIZE        = 1024          ; (A record's most: pack.s)
GAP             = 8
TURN            = 40

.bss
path:       .res        PATH_MAX + 1                        ; The name being done
tpath:      .res        PATH_MAX + 1                        ;   and its compress.tmp
st:         .res        SR_SIZE
st2:        .res        SR_SIZE
want:       .res        1                                   ; DM_COMPRESS, or 0 (-d)
top:        .res        2                                   ; The disk of a directory's tree (its device, instance)
fdin:       .res        1
fdout:      .res        1
list:       .res        3                                   ; FD_WAIT's: fd 0
n:          .res        2                                   ; The bytes gathered
began:      .res        1                                   ; The tick count's low byte at the first
over:       .res        1                                   ; <> 0: fd 0's end came
asis:       .res        1                                   ; <> 0: fd 0 is a compressed file, its first bytes still to come
buf:        .res        BUF_SIZE

.code
main:
            jsr         tl_start
            lda         (tl_arg)                            ; (No names: it's a filter)
            beq         :+
            jmp         names
:
            lda         tl_flags
            and         #F_D
            bne         @unpack
            lda         #1
            ldx         #Z_WRITES
            jsr         COMPRESS
            bcs         @lost
            jsr         gather
            lda         #1                                  ; The stream's end
            ldx         #0
            jsr         COMPRESS
            bcs         @lost
            jmp         tl_end

@unpack:
            lda         #0
            ldx         #Z_READS
            jsr         COMPRESS
            bcs         @bad
            stz         asis
            LDR         r0, st
            lda         #0
            jsr         FSTAT
            bcs         :+
            lda         st + SR_QTYPE
            and         #QT_COMPRESS
            sta         asis
:
            jsr         copy
            jmp         tl_end

@lost:
            jsr         out
            jmp         tl_end

@bad:
            jsr         in
            jmp         tl_end

; ----------------------------------------------------------------------------
; Names

names:
            stz         want
            lda         tl_flags
            and         #F_D
            bne         :+
            lda         #DM_COMPRESS
            sta         want
:
            LDR         tl_vdir, dir
            LDR         tl_vpost, nothing
            LDR         tl_vfile, file
@arg:
            stz         path
            LDR         tl_pp, path
            MOVR        r0, tl_arg
            jsr         tl_pcat
            bcs         @long
            LDR         r0, path
            LDR         r1, st
            jsr         STAT
            bcs         @failed
            MOVR        top, st + SR_DEV
            lda         st + SR_QTYPE
            and         #QT_DIR
            beq         @file
            jsr         mark
            bcs         @next
            stz         tl_depth
            jsr         tl_walk
            bra         @next

@file:
            jsr         change
            bra         @next

@long:
            pha
            MOVR        r0, tl_arg
            pla
            jsr         tl_err
            bra         @next

@failed:
            jsr         say
@next:
            jsr         tl_next
            bne         @arg
            jmp         tl_end

; tl_walk's: r0 = the record of path.  Another disk's, or a device's, there by a bind: left alone
dir:
            jsr         ours
            bcs         nothing
            jmp         mark

file:
            jsr         ours
            bcs         nothing
            jmp         change

ours:
            LDR         r1, st
            ldy         #SR_SIZE - 1
:
            lda         (r0),Y
            sta         (r1),Y
            dey
            bpl         :-
            lda         st + SR_DEV
            cmp         top
            bne         @no
            lda         st + SR_INST
            cmp         top + 1
            bne         @no
            clc
            rts

@no:
            sec
nothing:
            rts

; The directory path (its record st) marked, or not.  OUT: C = 1: it couldn't be (said)
mark:
            lda         st + SR_MODE + 1
            and         #DM_COMPRESS
            cmp         want
            beq         @done
            jsr         blank
            lda         st + SR_MODE
            sta         st2 + SR_MODE
            lda         st + SR_MODE + 1
            and         #<~DM_COMPRESS
            ora         want
            sta         st2 + SR_MODE + 1
            LDR         r0, path
            LDR         r1, st2
            jsr         WSTAT
            bcs         say
            lda         want                                ; (A disk that has no such thing: it says nothing)
            beq         @done
            LDR         r0, path
            LDR         r1, st2
            jsr         STAT
            bcs         say
            lda         st2 + SR_MODE + 1
            and         #DM_COMPRESS
            beq         cannot
@done:
            clc
            rts

cannot:
            LDR         r0, s_cannot
; ": why" (r0) about path, said.  OUT: C = 1
saytext:
            MOVR        r2, r0
            LDR         r0, path
            jsr         tl_prefix
            MOVR        r0, r2
            jsr         tl_puts2
            lda         #1
            sta         tl_code
            sec
            rts

; Error .A about path, or tpath, said.  OUT: C = 1
say:
            pha
            LDR         r0, path
            bra         :+
sayt:
            pha
            LDR         r0, tpath
:
            pla
            jsr         tl_err
            sec
            rts

; st2: a WSTAT's record that changes nothing
blank:
            ldx         #SR_SIZE - 1
            lda         #$FF
:
            sta         st2,X
            dex
            bpl         :-
            stz         st2 + SR_NAME
            rts

; The file path (its record st) made what's wanted, by way of compress.tmp beside it.  What stops it is said
change:
            ldx         #0                                  ; (What it is: QT_COMPRESS, or not)
            lda         st + SR_QTYPE
            and         #QT_COMPRESS
            beq         :+
            ldx         #DM_COMPRESS
:
            cpx         want
            bne         :+
            rts
:
            ldx         #$FF                                ; tpath
:
            inx
            lda         path,X
            sta         tpath,X
            bne         :-
            LDR         r0, tpath
            jsr         tl_base
            lda         #0
            sta         (r0)
            LDR         tl_pp, tpath
            LDR         r0, s_tmp
            jsr         tl_pcat
            php
            pha
            LDR         tl_pp, path
            pla
            plp
            bcs         say
            LDR         r0, tpath                           ; One there is somebody's, or all there is of a file whose
            LDR         r1, st2                             ;   name it was about to take
            jsr         STAT
            bcs         :+
            lda         #E_EXIST
            jmp         sayt
:
            LDR         r0, path
            lda         #O_READ
            jsr         OPEN
            bcc         :+
            jmp         say
:
            sta         fdin
            LDR         r0, tpath
            lda         #O_WRITE
            ldx         want
            jsr         CREATE
            bcc         :+
            pha
            lda         fdin
            jsr         CLOSE
            pla
            jmp         say
:
            sta         fdout
            LDR         r0, st2                             ; Is it?
            lda         fdout
            jsr         FSTAT
            bcs         @lost
            lda         st2 + SR_QTYPE
            and         #QT_COMPRESS
            beq         :+
            lda         #DM_COMPRESS
:
            cmp         want
            bne         @other
@copy:
            LDR         r0, buf
            LDR         r1, BUF_SIZE
            lda         fdin
            jsr         READ
            bcs         @lost
            sta         r1
            stx         r1 + 1
            ora         r1 + 1
            beq         @copied
            LDR         r0, buf
            lda         fdout
            jsr         tl_wrall
            bcc         @copy
@lost:
            pha
            jsr         shut
            jsr         drop
            pla
            jmp         say

@other:                                                     ; A disk that has none, or a directory that has no others
            jsr         shut
            jsr         drop
            lda         want
            beq         :+
            jmp         cannot
:
            LDR         r0, s_folder
            jmp         saytext

@copied:
            jsr         shut                                ; (Its last bytes can fail as late as this)
            bcc         :+
            pha
            jsr         drop
            pla
            jmp         say
:
            jsr         blank
            lda         #WSTAT_REPLACE
            sta         st2 + SR_QTYPE
            MOVR        st2 + SR_QPATH, st + SR_QPATH       ; (Which one it replaces)
            MOVR        st2 + SR_QPATH + 2, st + SR_QPATH + 2
            MOVR        st2 + SR_DEV, st + SR_DEV           ; (Its disk: SR_INST too)
            LDR         r0, path
            jsr         tl_base
            ldy         #$FF
:
            iny
            lda         (r0),Y
            sta         st2 + SR_NAME,Y
            bne         :-
            MOVR        st2 + SR_MODE, st + SR_MODE
            LDR         r0, tpath
            LDR         r1, st2
            jsr         WSTAT
            bcc         :+
            pha
            jsr         drop
            pla
            jmp         say
:
            jmp         tl_gone                             ; (It's elsewhere in its directory now: the walk's to know)

; Both files closed.  OUT: C, .A: fdout's CLOSE's
shut:
            lda         fdin
            jsr         CLOSE
            lda         fdout
            jmp         CLOSE

drop:
            LDR         r0, tpath
            jmp         REMOVE

; ----------------------------------------------------------------------------
; Streams

; fd 0 to fd 1, gathered, to its end.  What stops it is said
gather:
            stz         over
            lda         #1
            sta         list
            stz         list + 1                            ; (fd 0)
@first:
            stz         n
            stz         n + 1
            jsr         where
            jsr         READ
            bcc         :+
            jmp         in
:
            jsr         some
            beq         @done                               ; (Its end)
            jsr         TICKS
            sta         began
@more:
            jsr         where                               ; Room for more?
            lda         r1
            ora         r1 + 1
            beq         @send
            lda         #0
            jsr         READ_NOW
            bcc         @got
            cmp         #E_AGAIN
            bne         @failed
            jsr         TICKS                               ; None now: a moment more, unless it's had its turn
            sec
            sbc         began
            cmp         #TURN
            bcs         @send
            LDR         r0, list
            lda         #GAP
            ldx         #0
            jsr         FD_WAIT
            bcs         @send
            bne         @more
            bra         @send

@got:
            jsr         some
            bne         @more
            inc         over
@send:
            LDR         r0, buf
            MOVR        r1, n
            lda         #1
            jsr         tl_wrall
            bcc         :+
            jmp         out
:
            lda         over
            beq         @first
@done:
            rts

@failed:                                                    ; (What came before it goes first)
            pha
            LDR         r0, buf
            MOVR        r1, n
            lda         #1
            jsr         tl_wrall
            pla
            jmp         in

; r0, r1 = the room left in buf after n; .A = 0
where:
            clc
            lda         #<buf
            adc         n
            sta         r0
            lda         #>buf
            adc         n + 1
            sta         r0 + 1
            sec
            lda         #<BUF_SIZE
            sbc         n
            sta         r1
            lda         #>BUF_SIZE
            sbc         n + 1
            sta         r1 + 1
            lda         #0
            rts

; .A/.X bytes more in buf.  OUT: Z = 1: none
some:
            sta         r0
            stx         r0 + 1
            clc
            adc         n
            sta         n
            txa
            adc         n + 1
            sta         n + 1
            lda         r0
            ora         r0 + 1
            rts

; fd 0, unpacked, to fd 1, to its end.  What stops it is said.  (A compressed file's bytes come unpacked, and COMPRESS leaves it at
; that: a stream kept in one is still packed, which is said)
copy:
            LDR         r0, buf
            LDR         r1, BUF_SIZE
            lda         #0
            jsr         READ
            bcs         @in
            sta         r1
            stx         r1 + 1
            ora         r1 + 1
            beq         @done
            lda         asis
            beq         @plain
            stz         asis
            ldx         #3
:
            lda         buf,X
            cmp         s_magic,X
            bne         @plain
            dex
            bpl         :-
            LDR         r0, s_twice
            jmp         tl_warn

@plain:
            LDR         r0, buf
            lda         #1
            jsr         tl_wrall
            bcc         copy
            jmp         out

@in:
            cmp         #E_INVAL                            ; Not a stream, or not all of one
            beq         @other
            cmp         #E_IO
            bne         in
            LDR         r0, s_bad
            jmp         tl_warn

@other:
            LDR         r0, s_not
            jmp         tl_warn

@done:
            rts

; Error .A about fd 0, or fd 1, said
in:
            pha
            LDR         r0, s_in
            bra         :+
out:
            cmp         #E_PIPE                             ; (Its reader has all it wanted: not said, as toollib's
            beq         :++                                 ;   tl_flush)
            pha
            LDR         r0, s_out
:
            pla
            jmp         tl_err
:
            LDR         r0, tl_s_werr
            lda         #1
            jmp         EXITS

.rodata
s_tmp:      .byte       "compress.tmp", 0
s_cannot:   .byte       ": this disk can't have compressed files", LF, 0
s_folder:   .byte       ": its folder's files are all compressed", LF, 0
s_in:       .byte       "fd 0", 0
s_out:      .byte       "fd 1", 0
s_not:      .byte       "not a compressed stream", 0
s_magic:    .byte       "HZP", 1                            ; (A stream's first bytes: pack.s)
s_twice:    .byte       "a stream, in a file that's compressed too: cat file | compress -d", 0
s_bad:      .byte       "the stream is damaged, or its end is missing", 0
tl_name:    .byte       "compress", 0
tl_flagset: .byte       "d", 0
tl_usage:   .byte       "compress [-d] <in >out, or compress [-d] name ...", 0

.include "toollib.s"
