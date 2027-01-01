; ****************************************************************************
; image.inc - what lib image (image.s: save-image) and lib loadimage (loadimage.s: load-image) have in common: an
; image's form, and reading or writing it.  Two libraries, as a program that saves itself has the least room there then.
;
; The file: HEAD (text: its first line, and one that loads lib loadimage and runs (image)); then a compressed stream
; (COMPRESS's):
;   the header  HD_SIZE bytes: "HYFI", the form's version, the core's id, HERE, the base's end, its sum, xt, the banks
;   the files   each its name (counted), then FK_SIZE bytes: its stat record's length, time and version ($FF: none there);
;               a 0 after the last
;   the state   the core's variables, as SV_RANGES has them
;   the banks   each code bank, all of it (a program may keep a table past its code)
;   the words   the dictionary from the base's end to HERE
;   the base    the dictionary's start: the libraries startup.fs loads, to the last one's last word.  Every forth has
;               those already, so it's read only if they aren't the same here (their sum)
; The core's id is another if any library's another too (tools/forthlib.js), so their files aren't noted.
; ****************************************************************************

.include "forthlib.inc"

.define HEAD_1 "#!/bin/forth"                               ; An image's text: a script's lines, each then a LF
.define HEAD_2 "require loadimage.fl (image)"
HEAD_LEN    = .strlen(HEAD_1) + .strlen(HEAD_2) + 2

IV_VERSION  = 1                                             ; The form's version
FK_SIZE     = 9                                             ; A file's stat in an image: its length, time, version
IO_MOST     = $10                                           ; A READ or WRITE at most: 4K (its high byte)
BANK_LAST   = $7F                                           ; The task's own banks: 0 to this, at most

HD_MAGIC    = 0                                             ; The image's header: "HYFI" ...
HD_VERSION  = 4                                             ;   IV_VERSION ...
HD_CORE     = 5                                             ;   the core's id (2) ...
HD_HERE     = 7                                             ;   HERE (2) ...
HD_BASE     = 9                                             ;   the base's end (2) ...
HD_SUM      = 11                                            ;   its sum (2) ...
HD_XT       = 13                                            ;   the word it starts with (2; 0: none) ...
HD_BANKS    = 15                                            ;   and how many code banks
HD_SIZE     = 16

; The state's ranges, each its address and length
.macro SV_RANGES
            .word       forth_wl, idx_bank - forth_wl
            .word       loc_vec, loop_i - loc_vec
            .word       base, 2
            .word       note_xt, 2
            .word       incn_len, 2
            .word       incn, INCN_SIZE
            .word       libs_n, 1 + LR_SIZE * LIB_MAX
.endmacro
SV_TAB      = 7 * 4
SV_SIZE     = idx_bank - forth_wl + loop_i - loc_vec + 2 + 2 + 2 + INCN_SIZE + 1 + LR_SIZE * LIB_MAX
SV_CBANKS   = idx_bank - forth_wl + cbank_tab - loc_vec     ; Where cbank_tab is in it
.assert     libtab = libs_n + 1 .and SV_SIZE <= BANK_SIZE, error, "image: the state"

.bss
rec:        .res        PATH_SIZE + FK_SIZE                 ; A file's: its name (counted), its stat as noted after it ...
fkey:       .res        FK_SIZE                             ;   and as it is now
io_fd:      .res        1                                   ; The image's fd ...
io_x:       .res        1                                   ;   .X, kept over a call ...
io_bank:    .res        1                                   ;   and the bank that was selected
upto:       .res        2                                   ; ld_words: where this READ ends; sv_check: a bank, an fd

.code
im_start:                                                   ; (Its start)

; ---- Reading and writing

; tmp bytes at w to the image (SAVING), or from it, its bank selected.  OUT: C = 0; or C = 1, .A the system's error (one
; cut short: E_IO).  w and tmp changed.  Keeps .X
xfer:
            stx         io_x
@more:
            lda         tmp
            ora         tmp + 1
            clc
            beq         @done
            ldy         tmp                                 ; (4K at a time)
            lda         tmp + 1
            cmp         #IO_MOST
            bcc         :+
            ldy         #0
            lda         #IO_MOST
:
            sty         r1
            sta         r1 + 1
            MOVR        r0, w
            lda         io_fd
.ifdef SAVING
            jsr         WRITE
.else
            jsr         READ
.endif
            bcs         @error
            sta         tmp2
            stx         tmp2 + 1
            txa
            ora         tmp2
            beq         @short
            clc
            lda         w
            adc         tmp2
            sta         w
            lda         w + 1
            adc         tmp2 + 1
            sta         w + 1
            sec
            lda         tmp
            sbc         tmp2
            sta         tmp
            lda         tmp + 1
            sbc         tmp2 + 1
            sta         tmp + 1
            bra         @more
@error:
            cmp         #E_INTR                             ; (Ctrl-C's: given up; another note's: again)
            bne         @fail
            bit         intr
            bvc         @more
            bra         @fail
@short:
            lda         #E_IO
@fail:
            sec
@done:
            ldx         io_x
            rts

; .A + 1 bytes at w, as xfer
xfer_a1:
            inc
            sta         tmp
            stz         tmp + 1
            bra         xfer

; size bytes at from: C as xfer's
.macro XFER from, size
            LDR         w, from
            LDR         tmp, size
            jsr         xfer
.endmacro

; ---- The files: fkey = a file's stat now, its name in rec (counted), looked for where INCLUDED does: its length, its
; time and its version, or $FFs if it isn't there.  Keeps .X
key_of:
            jsr         rec_name
            jsr         to_path
            jsr         key_stat
            bcc         @found
            jsr         rec_name                            ; (A bare name: /lib/forth's)
            jsr         lib_name
            bcs         @none
            jsr         to_path
            jsr         key_stat
            bcc         @found
            dex                                             ; (Nothing on the stack: as if)
            dex
@none:
            inx
            inx
            ldy         #FK_SIZE - 1
            lda         #$FF
:
            sta         fkey,y
            dey
            bpl         :-
            rts
@found:
            ldy         #FK_SIZE - 2                        ; (SR_LENGTH and SR_MTIME, 4 bytes each)
:
            lda         statbuf + SR_LENGTH,y
            sta         fkey,y
            dey
            bpl         :-
            lda         statbuf + SR_QVERS
            sta         fkey + FK_SIZE - 1
            rts
.assert     SR_MTIME = SR_LENGTH + 4, error, "key_of: a stat record's length and time"

key_stat:
            LDR         r0, pathbuf
            LDR         r1, statbuf
            stx         io_x
            jsr         STAT
            ldx         io_x
            rts

rec_name:                                                   ; ( -- c-addr u )
            lda         #<(rec + 1)
            ldy         #>(rec + 1)
            PUSHAY
            lda         rec
            ldy         #0
            PUSHAY
            rts

; .A/.Y = the sum of the dictionary from its start to p2 (two bytes: of the bytes, and of that sum after each)
sum:
            stz         w
            lda         #>dict
            sta         w + 1
            stz         tmp
            stz         tmp + 1
            ldy         #<dict
            clc
@page:
            lda         #0                                  ; (tmp2: where in this page it ends)
            sta         tmp2
            lda         w + 1
            eor         p2 + 1
            bne         @byte
            cpy         p2
            beq         @done
            lda         p2
            sta         tmp2
@byte:
            lda         (w),y
            adc         tmp
            sta         tmp
            adc         tmp + 1
            sta         tmp + 1
            iny
            tya
            eor         tmp2
            bne         @byte
            inc         w + 1
            tya
            beq         @page
@done:
            lda         tmp
            ldy         tmp + 1
            rts

; The message .A/.Y (counted) as ABORT"'s, and its ior pushed
say:
            sta         abort_msg
            sty         abort_msg + 1
            lda         #<-2
            ldy         #>-2
            PUSHAY
            rts
