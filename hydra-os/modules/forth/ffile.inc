; ****************************************************************************
; ffile.inc - forth's files: including them (INCLUDED, INCLUDE, REQUIRED, REQUIRE) and loading a library (included by
; forth.s; the other File Access words are a library, forthlib/file.s).  A fileid is the system's fd (0, 1 and 2
; stdin, stdout and stderr); an ior is 0, or -512 less the system's error code (THROW shows its text).  A
; file being included gives a line at a time to its own buffer (lbufs: as deep as it's nested), from src_pos, its
; place: through the read-ahead buffer (ra_line: 512 bytes of it at a time, in the index's bank), or, with no bank,
; the way READ-LINE reads one (a line and 2 bytes read, and the fd's offset moved back to the line's end).
; SAVE-INPUT keeps a line's place; RESTORE-INPUT reads it again from there.

; ---- Lines

; A line from fd .A into (w2), tmp2 bytes at most (a longer one is cut there: the rest is the next): tmp2 + 2 bytes
; read, in as many reads as they come in till there's an end among them (/pc gives fewer than asked with more to come: only
; none at all is the file's end), and the fd's offset moved back to the line's end.  A pipe's a byte at a time, as nothing
; read from one can be put back (so only an LF ends its lines, or CR LF).  OUT: C = 0, .A/.Y = its length, tmp3 = the bytes
; it took (its end too: LF, CR LF or CR); or C = 1, .A = 0 at the file's end, or the system's error.  Keeps .X
read_line_fd:
            sta         rl_fd
            cmp         rl_file                             ; A pipe?  (Asked once, not for each of a file's lines)
            beq         :+
            stx         xsave
            LDR         r0, pathbuf
            lda         rl_fd
            jsr         FD2PATH
            ldx         xsave
            lda         pathbuf + 1
            cmp         #'|'                                ; (#|)
            beq         :+
            lda         rl_fd
            sta         rl_file
:
            stz         rl_n
            stz         rl_n + 1
            stz         tmp3                                ; (tmp3: the char looked at, and w3 its place)
            stz         tmp3 + 1
            MOVR        w3, w2
@scan:
            jsr         @more
            bcs         @over
            beq         @over
            lda         (w3)
            cmp         #LF
            beq         @lf
            cmp         #$0D
            beq         @cr
            lda         tmp3                                ; tmp2 chars and no end: cut there
            cmp         tmp2
            bne         :+
            lda         tmp3 + 1
            cmp         tmp2 + 1
            beq         @cut
:
            jsr         @took
            bra         @scan

@over:                                                      ; No more, or an error: the last line, if there's any of it
            ldy         tmp3
            bne         @cut
            ldy         tmp3 + 1
            bne         @cut
            sec
            rts

@cut:
            jsr         @mark                               ; The line: tmp3 chars, all it took
            bra         @back

@cr:
            jsr         @len                                ; A CR: an LF after it, the line's too
            jsr         @more
            bcs         @back
            beq         @back
            lda         (w3)
            cmp         #LF
            beq         @crlf
            lda         rl_fd                               ; (A pipe's: what's after it is read, so it's the line's)
            cmp         rl_file
            bne         @scan
            bra         @back
@crlf:
            jsr         @took
            bra         @back

@lf:
            jsr         @len
@back:
            sec                                             ; The rest read: the offset back before it
            lda         tmp3
            sbc         rl_n
            sta         r0
            lda         tmp3 + 1
            sbc         rl_n + 1
            sta         r0 + 1
            ora         r0
            beq         @done
            lda         #$FF
            sta         r1
            sta         r1 + 1
            stx         xsave
            lda         rl_fd
            ldx         #1
            jsr         SEEK
            ldx         xsave
@done:
            lda         rl_len
            ldy         rl_len + 1
            clc
            rts

@mark:                                                      ; rl_len = tmp3
            lda         tmp3
            sta         rl_len
            lda         tmp3 + 1
            sta         rl_len + 1
            rts
@len:                                                       ; ... (the end's place), and tmp3 past it
            jsr         @mark
@took:
            inc         w3
            bne         :+
            inc         w3 + 1
:
            inc         tmp3
            bne         :+
            inc         tmp3 + 1
:
            rts

@more:                                                      ; There's a char at tmp3, read if it wasn't.  OUT: C = 0, .Z clear; or
            lda         tmp3                                ;   .Z set, .A = 0: no more; or C = 1, .A = the error
            cmp         rl_n
            lda         tmp3 + 1
            sbc         rl_n + 1
            bcc         @rts                                ; (Less than 0: .Z clear)
@fill:
            stx         xsave
            MOVR        r0, w3
            sec                                             ; tmp2 + 2 bytes in all ...
            lda         tmp2
            sbc         rl_n
            tay
            lda         tmp2 + 1
            sbc         rl_n + 1
            tax
            lda         rl_fd
            cmp         rl_file
            beq         @file
            tya                                             ; ... or, a pipe's, one if there's room for it
            stx         r1 + 1
            ora         r1 + 1
            beq         :+
            lda         #1
:
            tay
            ldx         #0
            bra         @read
@file:
            iny
            bne         :+
            inx
:
            iny
            bne         @read
            inx
@read:
            sty         r1
            stx         r1 + 1
            lda         rl_fd
            jsr         READ
            bcs         @error
            sta         r1
            stx         r1 + 1
            adc         rl_n
            sta         rl_n
            txa
            adc         rl_n + 1
            sta         rl_n + 1
            ldx         xsave
            lda         r1
            ora         r1 + 1
@rts:
            rts
@error:
            ldx         xsave
            cmp         #E_INTR                             ; (Ctrl-C's: THROW -28; another note's: again, the next word taking it)
            beq         :+
            sec
            rts
:
            jsr         intr_wait
            bra         @fill

; REFILL for the file being included: its next line in its buffer (SOURCE), >IN 0, the line's place and number.
; OUT: C = 1 at its end (or an error)
refill_file:
            clc                                             ; Its place: past the line before
            lda         src_pos
            adc         src_cons
            sta         src_pos
            lda         src_pos + 1
            adc         src_cons + 1
            sta         src_pos + 1
            bcc         :+
            inc         src_pos + 2
            bne         :+
            inc         src_pos + 3
:
            stz         src_cons
            stz         src_cons + 1
            lda         src_fdep
            jsr         lbuf_w2
            lda         idx_bank                            ; (The read-ahead's, with the index's bank)
            cmp         #$FF
            beq         :+
            jsr         ra_line
            bra         :++
:
            LDR         tmp2, LINE_MAX
            lda         src_id
            sta         rl_file                             ; (No pipe)
            jsr         read_line_fd
:
            bcs         @done
            sta         src_len
            sty         src_len + 1
            lda         w2
            sta         src_addr
            lda         w2 + 1
            sta         src_addr + 1
            lda         tmp3
            sta         src_cons
            lda         tmp3 + 1
            sta         src_cons + 1
            stz         to_in
            stz         to_in + 1
            inc         src_line
            bne         :+
            inc         src_line + 1
:
            lda         src_line                            ; Its first line #!...: none (a script's: #!/bin/forth)
            cmp         #1
            bne         @line
            lda         src_line + 1
            ora         src_len + 1
            bne         @line
            lda         src_len
            cmp         #2
            bcc         @line
            lda         (w2)
            cmp         #'#'
            bne         @line
            ldy         #1
            lda         (w2),y
            cmp         #'!'
            bne         @line
            stz         src_len
@line:
            clc
@done:
            rts

; The next line of the file being included (src_id, from src_pos), through the read-ahead buffer (RA_BUF: RA_SIZE
; bytes of the file at a time, in the index's bank, selected meanwhile: finterp.inc), into (w2), LINE_MAX characters
; at most (a longer one cut there, the rest the next): as read_line_fd's, C = 0, .A/.Y its length, tmp3 the bytes it
; took (its end too: LF, CR LF or CR); or C = 1, .A 0 at the file's end, or the system's error.  Keeps .X
ra_line:
            lda         RAM_BANK
            sta         ra_bank
            lda         idx_bank
            sta         RAM_BANK
            lda         ra_dep                              ; In the buffer?  (Its file's, and src_pos in it)
            cmp         src_fdep
            bne         @fill
            lda         ra_fd
            cmp         src_id
            bne         @fill
            sec                                             ; (tmp: src_pos - ra_pos, less than ra_len)
            lda         src_pos
            sbc         ra_pos
            sta         tmp
            lda         src_pos + 1
            sbc         ra_pos + 1
            sta         tmp + 1
            lda         src_pos + 2
            sbc         ra_pos + 2
            sta         cnt
            lda         src_pos + 3
            sbc         ra_pos + 3
            bcc         @fill
            ora         cnt
            bne         @fill
            lda         tmp
            cmp         ra_len
            lda         tmp + 1
            sbc         ra_len + 1
            bcc         @scan
@fill:
            ldy         #3                                  ; From src_pos: the buffer read again
:
            lda         src_pos,y
            sta         ra_pos,y
            dey
            bpl         :-
            stz         ra_len
            stz         ra_len + 1
            stz         tmp
            stz         tmp + 1
            lda         src_fdep
            sta         ra_dep
            lda         src_id
            sta         ra_fd
            jsr         ra_more
            bcc         :+
            jmp         @out
:
            lda         ra_len
            ora         ra_len + 1
            bne         @scan
            jmp         @end
@scan:
            clc                                             ; w3: the line's start in the buffer; tmp2: the bytes
            lda         #<RA_BUF                            ;   from it there
            adc         tmp
            sta         w3
            lda         #>RA_BUF
            adc         tmp + 1
            sta         w3 + 1
            sec
            lda         ra_len
            sbc         tmp
            sta         tmp2
            lda         ra_len + 1
            sbc         tmp + 1
            sta         tmp2 + 1
            lda         #LINE_MAX                           ; (cnt: the most looked at: LINE_MAX, or what's there)
            ldy         tmp2 + 1
            bne         :+
            cmp         tmp2
            bcc         :+
            lda         tmp2
:
            sta         cnt
            ldy         #0
@char:
            cpy         cnt
            beq         @noend
            lda         (w3),y
            sta         (w2),y                              ; (Copied as it's looked at: the line's own buffer)
            cmp         #$0D + 1
            bcc         @ctl
@next:
            iny
            bra         @char
@ctl:
            cmp         #LF
            beq         @lf
            cmp         #$0D
            bne         @next
            bra         @cr
@lf:
            sty         rl_len                              ; (The line: .Y characters, and its end taken)
            iny
            bra         @took
@cr:
            sty         rl_len
            iny
            lda         tmp2 + 1                            ; (CR LF: both taken; a CR the buffer's last: read on)
            bne         :+
            cpy         tmp2
            beq         @more
:
            lda         (w3),y
            cmp         #LF
            bne         @took
            iny
            bra         @took
@noend:
            lda         tmp2 + 1                            ; No end: more there than looked at, LINE_MAX cut ...
            bne         :+
            cpy         tmp2
            bcs         @more
:
            sty         rl_len
@took:
            sty         tmp3
            stz         tmp3 + 1
            lda         ra_bank
            sta         RAM_BANK
            lda         rl_len
            ldy         #0
            clc
            rts
@more:
            lda         tmp                                 ;   else more read: the line from the buffer's start, or
            ora         tmp + 1                             ;   (there already) read on after what's there
            beq         :+
            jmp         @fill
:
            lda         ra_len
            pha
            lda         ra_len + 1
            pha
            jsr         ra_more
            pla
            sta         cnt
            pla
            bcs         @out
            cmp         ra_len                              ; (Nothing more: the file's last line, but a CR at
            bne         @again                              ;   its end)
            lda         cnt
            cmp         ra_len + 1
            bne         @again
            ldy         tmp2
            dey
            lda         (w3),y
            cmp         #$0D
            beq         :+
            iny
:
            sty         rl_len
            ldy         tmp2
            bra         @took
@again:
            jmp         @scan
@end:
            lda         #0
            sec
@out:
            pha
            lda         ra_bank
            sta         RAM_BANK
            pla
            rts

; The read-ahead buffer's bytes after ra_len read (seeked to there first), RA_SIZE at most, ra_len past them (the
; index's bank selected; a note meanwhile: the bank as it was, while it's taken).  C = 1, .A the system's error.
; Keeps .X
ra_more:
            clc                                             ; Its offset: ra_pos + ra_len
            lda         ra_pos
            adc         ra_len
            sta         r0
            lda         ra_pos + 1
            adc         ra_len + 1
            sta         r0 + 1
            lda         ra_pos + 2
            adc         #0
            sta         r1
            lda         ra_pos + 3
            adc         #0
            sta         r1 + 1
            stx         xsave
            lda         ra_fd
            ldx         #0
            jsr         SEEK
            ldx         xsave
            bcs         @done
@read:
            clc                                             ; Into the buffer past ra_len
            lda         #<RA_BUF
            adc         ra_len
            sta         r0
            lda         #>RA_BUF
            adc         ra_len + 1
            sta         r0 + 1
            sec
            lda         #<RA_SIZE
            sbc         ra_len
            sta         r1
            lda         #>RA_SIZE
            sbc         ra_len + 1
            sta         r1 + 1
            stx         xsave
            lda         ra_fd
            jsr         READ
            bcc         :+
            ldx         xsave
            cmp         #E_INTR
            bne         @fail
            lda         ra_bank                             ; (A note: Ctrl-C's THROW -28; another's, read again)
            sta         RAM_BANK
            jsr         intr_wait
            lda         idx_bank
            sta         RAM_BANK
            bra         @read
:
            clc
            adc         ra_len
            sta         ra_len
            txa
            adc         ra_len + 1
            sta         ra_len + 1
            ldx         xsave
            clc
@done:
            rts
@fail:
            sec
            rts

; w2 = the line buffer of the file being included at depth .A (1 ...)
lbuf_w2:
            tay
            lda         #<lbufs
            sta         w2
            lda         #>lbufs
            sta         w2 + 1
@next:
            dey
            beq         @done
            clc
            lda         w2
            adc         #<LINE_BUF
            sta         w2
            lda         w2 + 1
            adc         #>LINE_BUF
            sta         w2 + 1
            bra         @next
@done:
            rts

; ---- Names and results

; ( c-addr u -- ): the name into pathbuf, zero-terminated (PATH_SIZE - 1 chars at most)
to_path:
            lda         #<pathbuf
            sta         w2
            lda         #>pathbuf
            sta         w2 + 1
; ( c-addr u -- ): the string into (w2), zero-terminated (PATH_SIZE - 1 chars at most)
to_z:
            lda         dlo + 1,x
            sta         w
            lda         dhi + 1,x
            sta         w + 1
            ldy         #PATH_SIZE - 1                      ; (Its length: that at most)
            lda         dhi,x
            bne         :+
            lda         dlo,x
            cmp         #PATH_SIZE
            bcs         :+
            tay
:
            lda         #0
            sta         (w2),y
@copy:
            dey
            bmi         @done
            lda         (w),y
            sta         (w2),y
            bra         @copy
@done:
            inx
            inx
            rts

; Push OPEN's or CREATE's fileid and ior (C, .A)
fid_ior:
            bcc         :+
            pha
            dex
            jsr         zero_tos
            pla
            sec
            bra         push_ior
:
            ldy         #0
            PUSHAY
            clc
; Push a system call's ior: C = 0, 0; or C = 1 (.A the error), -512 less it
push_ior:
            bcs         :+
            dex
            jmp         zero_tos
:
            eor         #$FF
            inc
            ldy         #$FD
            PUSHAY
            rts

; ---- Opening

; OPEN-FILE's ( c-addr u fam -- fileid ior ) (the File Access library's header: file.fl), INCLUDED's
openfile:
            lda         dlo,x
            pha
            inx
            jsr         to_path
            LDR         r0, pathbuf
            pla
            stx         xsave
            jsr         OPEN
            stz         rl_file
            ldx         xsave
            jmp         fid_ior

; ---- Including files

; INCLUDE-FILE's (the File Access library's header: file.fl)
includefile:                                                ; ( i*x fileid -- j*x ): its lines, from its offset, as
            lda         src_fdep                            ;   the source; closed at its end
            cmp         #INC_MAX
            bcc         :+
            jmp         throw_deep
:
            jsr         src_push
            stz         ra_dep                              ; (The read-ahead's: another file's now, if it's this fd)
            inc         src_fdep
            lda         inc_named                           ; (Its name: INCLUDED's, or none)
            bne         :+
            lda         src_fdep
            jsr         lname_w
            lda         #0
            sta         (w)
:
            stz         inc_named
            lda         dlo,x
            sta         src_id
            stz         src_id + 1
            inx
            lda         #1
            sta         src_close
            stz         src_cons
            stz         src_cons + 1
            stz         src_line
            stz         src_line + 1
            stz         src_len
            stz         src_len + 1
            stz         to_in
            stz         to_in + 1
            stz         r0                                  ; Where it is: its first line's place
            stz         r0 + 1
            stz         r1
            stz         r1 + 1
            stx         xsave
            lda         src_id
            ldx         #1
            jsr         SEEK
            ldx         xsave
            bcc         :+
            stz         r0
            stz         r0 + 1
            stz         r1
            stz         r1 + 1
:
            ldy         #3
:
            lda         r0,y
            sta         src_pos,y
            dey
            bpl         :-
@line:
            jsr         refill_file
            bcs         @end
            jsr         interpret
            bra         @line
@end:
            jmp         src_pop

            HEADER      "included", 0
included:                                                   ; ( i*x c-addr u -- j*x ): the file named, opened and
            lda         incn_len                            ;   included (and noted, for REQUIRED: un-noted again if it
            sta         inc_mark                            ;   can't be opened or loaded)
            lda         incn_len + 1
            sta         inc_mark + 1
            jsr         inc_find
            bcc         :+
            jsr         inc_add
:
            lda         src_fdep                            ; Its name, for an error's place (the last 31 chars)
            cmp         #INC_MAX
            bcs         @open
            inc
            jsr         lname_w
            ldy         #LNAME_SIZE - 1
            lda         dhi,x
            bne         :+
            lda         dlo,x
            cmp         #LNAME_SIZE
            bcs         :+
            tay
:
            tya
            sta         (w)
            clc                                             ; (w3: its first char kept)
            lda         dlo + 1,x
            adc         dlo,x
            sta         w3
            lda         dhi + 1,x
            adc         dhi,x
            sta         w3 + 1
            sec
            lda         w3
            sbc         (w)
            sta         w3
            bcs         :+
            dec         w3 + 1
:
            cpy         #0
            beq         :+
            dey
            lda         (w3),y
            iny
            sta         (w),y
            dey
            bra         :-
:
            lda         #1
            sta         inc_named
@open:
            lda         dlo + 1,x                           ; (Its name for an error opening it)
            sta         throw_name
            lda         dhi + 1,x
            sta         throw_name + 1
            lda         dlo,x
            sta         throw_nlen
            jsr         twodup
            jsr         inc_open
            lda         dlo,x
            ora         dhi,x
            beq         @found
            lda         dlo,x                               ; Not there (or the current directory's trouble: kept),
            sta         inc_ior                             ;   and a bare name (no /): /lib/forth's
            lda         dhi,x
            sta         inc_ior + 1
            inx
            inx
            jsr         lib_name
            bcs         @none
            jsr         inc_open
            lda         dlo,x
            ora         dhi,x
            bne         @libfail
            inx
            jmp         inc_or_load
@none:
            dex                                             ; (Its ior again)
            bra         @first
@libfail:
            lda         dlo,x                               ; /lib/forth has none: the current directory's error, if
            cmp         #<(-512 - E_NOENT)                  ;   it had one other than that
            bne         @fail
            lda         dhi,x
            cmp         #>(-512 - E_NOENT)
            bne         @fail
@first:
            lda         inc_ior
            sta         dlo,x
            lda         inc_ior + 1
            sta         dhi,x
@fail:
            jsr         inc_unnote
            stz         inc_named
            lda         #1
            sta         throw_named
            jmp         throw
@found:
            inx                                             ; ( c-addr u fileid -- fileid )
            lda         dlo,x
            sta         dlo + 2,x
            lda         dhi,x
            sta         dhi + 2,x
            inx
            inx
            jmp         inc_or_load

; INCLUDED's file ( fileid ): a library (it starts "HYFL": a word set's, made at the build) loaded into the
; dictionary; or else included, from its start
inc_or_load:
            lda         dlo,x
            sta         rl_fd
            LDR         r0, numtmp
            LDR         r1, 4
            lda         rl_fd
            stx         xsave
            jsr         READ
            ldx         xsave
            bcs         @source
            cmp         #4
            bne         @source
            ldy         #3
:
            lda         numtmp,y
            cmp         s_hyfl,y
            bne         @source
            dey
            bpl         :-
            jmp         lib_load
@source:
            stz         r0                                  ; (Back to its start)
            stz         r0 + 1
            stz         r1
            stz         r1 + 1
            lda         rl_fd
            stx         xsave
            ldx         #0
            jsr         SEEK
            ldx         xsave
            jmp         includefile

s_hyfl:     .byte       "HYFL"

LH_VERSION      = 0             ; A library file's header, after its magic (tools/forthlib.js): its form's version ...
LH_CORE         = 1             ;   the core's id (2) ...
LH_IMAGE        = 3             ;   its image's length (2) ...
LH_BSS          = 5             ;   its BSS's (2) ...
LH_FIRST        = 7             ;   its first header's link, an offset ($FFFF: none) ...
LH_LAST         = 9             ;   its last header ...
LH_INIT         = 11            ;   its init ($FFFF: none) ...
LH_RELOCS       = 13            ;   its relocations' count
LH_SIZE         = 15

; lib_load's ends: no room (THROW -8), another core's (THROW -259), the file closed first
lib_full:
            jsr         lib_close
            jsr         inc_unnote
            lda         #<-8
            jmp         throw_a
lib_bad:
            jsr         lib_close
            jsr         inc_unnote
            lda         #<-259
            sta         tmp
            lda         #>-259
            sta         tmp + 1
            jmp         throw_tmp
lib_close:
            lda         rl_fd
            stx         xsave
            jsr         CLOSE
            ldx         xsave
            rts

; A library from fileid ( fileid -- ), its magic read (tools/forthlib.js has its form): its image read to HERE, its
; BSS zeros after it, its relocations (read after that) applied (HERE added to each), its headers linked into the
; compilation word list, HERE past it, the file closed, and its init run.  Another core's: THROW -259
lib_load:
            lda         dlo,x
            sta         rl_fd
            inx
            LDR         r0, statbuf                         ; Its header
            LDR         r1, LH_SIZE
            jsr         lib_read
            cmp         #LH_SIZE
            bne         lib_bad
            lda         statbuf + LH_VERSION
            cmp         #1
            bne         lib_bad
            lda         statbuf + LH_CORE
            cmp         core_id
            bne         lib_bad
            lda         statbuf + LH_CORE + 1
            cmp         core_id + 1
            bne         lib_bad
            clc                                             ; w: its image's end; w2: its BSS's (no further than
            lda         here                                ;   the dictionary's end)
            adc         statbuf + LH_IMAGE
            sta         w
            lda         here + 1
            adc         statbuf + LH_IMAGE + 1
            sta         w + 1
            clc
            lda         w
            adc         statbuf + LH_BSS
            sta         w2
            lda         w + 1
            adc         statbuf + LH_BSS + 1
            sta         w2 + 1
            bcs         lib_full
            cmp         heap_lo + 1                         ; (The heap's page)
            bcs         lib_full
            lda         here                                ; Its image
            sta         r0
            lda         here + 1
            sta         r0 + 1
            lda         statbuf + LH_IMAGE
            sta         r1
            lda         statbuf + LH_IMAGE + 1
            sta         r1 + 1
            jsr         lib_read
            cmp         statbuf + LH_IMAGE
            bne         :+
            cpy         statbuf + LH_IMAGE + 1
            beq         :++
:
            jmp         lib_bad
:
            lda         w2                                  ; Its relocations, after its BSS (what's left of the file),
            sta         r0                                  ;   up to the heap's page
            lda         w2 + 1
            sta         r0 + 1
            sec
            lda         #0
            sbc         w2
            sta         r1
            lda         heap_lo + 1
            sbc         w2 + 1
            sta         r1 + 1
            jsr         lib_read
            clc                                             ; (All that room filled: there may be more of them)
            adc         w2
            bne         :+
            tya
            adc         w2 + 1
            cmp         heap_lo + 1
            bne         :+
            jmp         lib_full
:
            jsr         lib_close
            lda         w                                   ; Its BSS: zeros
            sta         w3
            lda         w + 1
            sta         w3 + 1
:
            lda         w3
            cmp         w2
            lda         w3 + 1
            sbc         w2 + 1
            bcs         :+
            lda         #0
            sta         (w3)
            inc         w3
            bne         :-
            inc         w3 + 1
            bra         :-
:
            lda         w2                                  ; Its relocations (p1, tmp2 of them)
            sta         p1
            lda         w2 + 1
            sta         p1 + 1
            lda         statbuf + LH_RELOCS
            sta         tmp2
            lda         statbuf + LH_RELOCS + 1
            sta         tmp2 + 1
@reloc:
            lda         tmp2
            ora         tmp2 + 1
            beq         @link
            ldy         #1
            lda         (p1),y                              ; (p2: where, here + its offset; .Y: its kind)
            and         #$3F
            clc
            adc         here + 1
            sta         p2 + 1
            lda         (p1)
            clc
            adc         here
            sta         p2
            bcc         :+
            inc         p2 + 1
:
            lda         (p1),y
            rol
            rol
            rol
            and         #3
            tay
            beq         @word
            dey
            beq         @low
            ldy         #2                                  ; A high byte: its address's low byte (after it) +
            lda         (p1),y                              ;   HERE's, for the carry
            clc
            adc         here
            lda         (p2)
            adc         here + 1
            sta         (p2)
            inc         p1                                  ; (Its 3rd byte)
            bne         @next
            inc         p1 + 1
            bra         @next
@word:
            clc
            lda         (p2)
            adc         here
            sta         (p2)
            ldy         #1
            lda         (p2),y
            adc         here + 1
            sta         (p2),y
            bra         @next
@low:
            clc
            lda         (p2)
            adc         here
            sta         (p2)
@next:
            clc
            lda         p1
            adc         #2
            sta         p1
            bcc         :+
            inc         p1 + 1
:
            lda         tmp2
            bne         :+
            dec         tmp2 + 1
:
            dec         tmp2
            bra         @reloc
@link:
            stz         p1                                  ; Its headers (p1 its first, p2 its last; 0: none), in the
            stz         p1 + 1                              ;   compilation word list
            lda         statbuf + LH_FIRST + 1
            cmp         #$FF
            beq         @note
            clc
            lda         here
            adc         statbuf + LH_FIRST
            sta         p1
            lda         here + 1
            adc         statbuf + LH_FIRST + 1
            sta         p1 + 1
            clc
            lda         here
            adc         statbuf + LH_LAST
            sta         p2
            lda         here + 1
            adc         statbuf + LH_LAST + 1
            sta         p2 + 1
            jsr         current_w3                          ; (Its first header's link: the word list's last)
            lda         (w3)
            sta         (p1)
            ldy         #1
            lda         (w3),y
            sta         (p1),y
            lda         p2                                  ; (The word list's last: its last header)
            sta         (w3)
            lda         p2 + 1
            sta         (w3),y
@note:
            lda         here                                ; Noted in libtab, by the name INCLUDED had for it
            sta         tmp2
            lda         here + 1
            sta         tmp2 + 1
            LDR         w, lib_noname
            lda         inc_named
            beq         :+
            stz         inc_named
            lda         src_fdep
            inc
            jsr         lname_w
:
            lda         #0
            jsr         lib_add
@here:
            clc                                             ; Its init's address (before HERE moves on)
            lda         here
            adc         statbuf + LH_INIT
            sta         w
            lda         here + 1
            adc         statbuf + LH_INIT + 1
            sta         w + 1
            lda         w2                                  ; HERE past it
            sta         here
            lda         w2 + 1
            sta         here + 1
            lda         statbuf + LH_INIT + 1               ; Its init
            cmp         #$FF
            beq         :+
            jmp         exec_w
:
            rts
; READ rl_fd into r0, r1 bytes.  OUT: .A/.Y the count (0 after an error).  Keeps .X
lib_read:
            lda         rl_fd
            stx         xsave
            jsr         READ
            bcc         :+
            lda         #0
            tax
:
            phx
            ply
            ldx         xsave
            rts

; The file INCLUDED last un-noted: REQUIRED's names as they were before it (it couldn't be opened or loaded, so lib or
; require can try it again).  Keeps .A, .X
inc_unnote:
            pha
            lda         inc_mark
            sta         incn_len
            lda         inc_mark + 1
            sta         incn_len + 1
            pla
            rts

; ---- The libraries loaded (libtab): what libs, lib, -lib and words (the Programming-Tools library's) know of each

; A library loaded noted in libtab, if there's room: its image tmp2, its end w2, its headers p1 (its first) to p2 (its
; last) in the compilation word list (p1 0: none), its flags .A (LRF_SOURCE), its name w (counted: a file's, of which
; the part after its last / and before its first . is kept, LR_NAME_MAX at most).  Keeps .X
lib_add:
            pha
            jsr         lib_prune
            pla
            ldy         libs_n
            cpy         #LIB_MAX
            bcc         :+
            rts
:
            pha                                             ; (Its flags first, while .A has them)
            tya
            jsr         lib_rec
            pla
            ldy         #LR_FLAGS
            sta         (w3),y
            inc         libs_n
            ldy         #LR_START
            lda         tmp2
            sta         (w3),y
            iny
            lda         tmp2 + 1
            sta         (w3),y
            iny                                             ; LR_END
            lda         w2
            sta         (w3),y
            iny
            lda         w2 + 1
            sta         (w3),y
            iny                                             ; LR_FIRST
            lda         p1
            sta         (w3),y
            iny
            lda         p1 + 1
            sta         (w3),y
            iny                                             ; LR_LAST
            lda         p2
            sta         (w3),y
            iny
            lda         p2 + 1
            sta         (w3),y
            iny                                             ; LR_WID
            lda         current
            sta         (w3),y
            iny
            lda         current + 1
            sta         (w3),y
            lda         (w)                                 ; Its name: from after its last / (tmp + 1, .Y the char
            sta         tmp                                 ;   before it) ...
            ldy         #0
            sty         tmp + 1
@slash:
            cpy         tmp
            beq         @name
            iny
            lda         (w),y
            cmp         #'/'
            bne         @slash
            sty         tmp + 1
            bra         @slash
@name:
            stz         cnt                                 ;   to its first . or its end
@char:
            ldy         tmp + 1
            cpy         tmp
            beq         @named
            iny
            sty         tmp + 1
            lda         (w),y
            cmp         #'.'
            beq         @named
            ldy         cnt
            cpy         #LR_NAME_MAX
            beq         @named
            pha
            tya
            clc
            adc         #LR_NAME + 1
            tay
            pla
            sta         (w3),y
            inc         cnt
            bra         @char
@named:
            lda         cnt
            ldy         #LR_NAME
            sta         (w3),y
            rts

; The records of the libraries a MARKER has taken out (their images at HERE or after) let go of: the last ones, as
; they're in the order they were loaded.  Keeps .X
lib_prune:
            lda         libs_n
            beq         @done
            dec
            jsr         lib_rec
            ldy         #LR_START + 1
            lda         (w3),y
            cmp         here + 1
            bcc         @done
            bne         @drop
            dey
            lda         (w3),y
            cmp         here
            bcc         @done
@drop:
            dec         libs_n
            bra         lib_prune
@done:
            rts

; w3 = library .A's record (0 ...).  Keeps .X
lib_rec:
            tay
            lda         #<libtab
            sta         w3
            lda         #>libtab
            sta         w3 + 1
@next:
            dey
            bmi         @done
            clc
            lda         w3
            adc         #LR_SIZE
            sta         w3
            bcc         @next
            inc         w3 + 1
            bra         @next
@done:
            rts

lib_noname: .byte       0                                   ; (A library INCLUDED had no name for: too deep)

; ( c-addr u -- fileid ior ): OPEN-FILE, read only
open_ro:
            dex
            lda         #O_READ
            sta         dlo,x
            stz         dhi,x
            jmp         openfile

; ( c-addr u -- fileid ior ): INCLUDED's open, read only; a directory (OPEN allows one: it can be read) is closed
; again and refused, E_ISDIR
inc_open:
            jsr         open_ro
            lda         dlo,x
            ora         dhi,x
            bne         @done
            stx         xsave
            LDR         r0, statbuf                         ; (LDR: .A clobbered, so the fd after it)
            lda         dlo + 1,x                           ; The fileid: its stat record's mode
            jsr         FSTAT
            ldx         xsave
            bcs         @done
            lda         statbuf + SR_MODE + 1               ; (DM_DIR: the mode's high byte)
            and         #$80
            beq         @done
            lda         dlo + 1,x
            stx         xsave
            jsr         CLOSE
            ldx         xsave
            lda         #<(-512 - E_ISDIR)
            sta         dlo,x
            lda         #>(-512 - E_ISDIR)
            sta         dhi,x
@done:
            rts

            HEADER      "required", 0
required:                                                   ; ( i*x c-addr u -- j*x ): INCLUDED, unless it has been
            jsr         inc_find
            bcc         :+
            jmp         included
:
            inx
            inx
            rts

            HEADER      "include", 0
include:                                                    ; ( i*x "name" -- j*x )
            jsr         parse_name
            jmp         included

            HEADER      "require", 0
require:                                                    ; ( i*x "name" -- j*x )
            jsr         parse_name
            bra         required

; Is the name ( c-addr u, kept) one of the files INCLUDED (incn)?  OUT: C = 0 yes; or C = 1, w3 = incn's end
inc_find:
            lda         dlo + 1,x
            sta         w
            lda         dhi + 1,x
            sta         w + 1
            LDR         w3, incn
@rec:
            sec                                             ; (Past the names: not there)
            lda         w3
            sbc         #<incn
            sta         tmp3
            lda         w3 + 1
            sbc         #>incn
            sta         tmp3 + 1
            lda         tmp3
            cmp         incn_len
            lda         tmp3 + 1
            sbc         incn_len + 1
            bcs         @no
            lda         dhi,x
            bne         @next
            lda         (w3)
            cmp         dlo,x
            bne         @next
            tay
@cmp:
            cpy         #0
            beq         @yes
            lda         (w3),y
            dey
            cmp         (w),y
            bne         @next
            bra         @cmp
@yes:
            clc
            rts
@next:
            sec
            lda         (w3)
            adc         w3
            sta         w3
            bcc         @rec
            inc         w3 + 1
            bra         @rec
@no:
            rts

; The name ( c-addr u, kept) added to incn at w3, its end (inc_find's), if there's room
inc_add:
            lda         dhi,x
            bne         @full
            sec                                             ; (incn_len + u + 1, no more than its size)
            lda         incn_len
            adc         dlo,x
            sta         tmp3
            lda         incn_len + 1
            adc         #0
            sta         tmp3 + 1
            lda         #<INCN_SIZE
            cmp         tmp3
            lda         #>INCN_SIZE
            sbc         tmp3 + 1
            bcc         @full
            lda         tmp3
            sta         incn_len
            lda         tmp3 + 1
            sta         incn_len + 1
            lda         dlo,x
            sta         (w3)
            tay
@copy:
            beq         @full
            dey
            lda         (w),y
            iny
            sta         (w3),y
            dey
            bra         @copy
@full:
            rts

; ( c-addr u -- c-addr' u' ): a bare name (no /) as /lib/forth's, in pathbuf (INCLUDED's).  OUT: C = 1, the name left
; as it was, if it isn't bare (or is too long)
lib_name:
            lda         dhi,x
            bne         @not
            lda         dlo,x
            beq         @not
            cmp         #PATH_SIZE - LIB_LEN - 1
            bcs         @not
            sta         cnt
            lda         dlo + 1,x
            sta         w
            lda         dhi + 1,x
            sta         w + 1
            ldy         #0                                  ; (A / in it: not bare)
:
            lda         (w),y
            cmp         #'/'
            beq         @not
            iny
            cpy         cnt
            bne         :-
            ldy         #LIB_LEN - 1                        ; /lib/forth/, then it
:
            lda         s_lib,y
            sta         pathbuf,y
            dey
            bpl         :-
            ldy         #0
:
            lda         (w),y
            sta         pathbuf + LIB_LEN,y
            iny
            cpy         cnt
            bne         :-
            clc
            lda         dlo,x
            adc         #LIB_LEN
            sta         dlo,x
            lda         #<pathbuf
            sta         dlo + 1,x
            lda         #>pathbuf
            sta         dhi + 1,x
            clc
            rts
@not:
            sec
            rts

s_lib:      .byte       "/lib/forth/"
LIB_LEN     = * - s_lib
