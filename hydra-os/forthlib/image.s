; ****************************************************************************
; image.s - HyForth's images (/lib/forth/image.fl: lib image): what's been loaded and compiled saved in a file, which
; starts it again in a second or two, with nothing read as text.
;   save-image ( xt c-addr u -- ior )   the dictionary, the code banks and the compiler's state to a file; xt is the
;                                       word it starts with (0: none, the prompt)
; An image is a script too (#!/bin/forth), so its name, or forth NAME, or include NAME starts it; or load-image, for a
; program that has something else to do if it can't (loadimage.s, and what the file is: image.inc).  The program's source
; stays the source: each file INCLUDED (but the libraries, NAME.fl) is noted in the image with its length, its time and
; its version, and the image is refused if one isn't as it was.
;   Not in an image: open files, tasks, a chip claimed, memory allocated, a program's own RAM banks.  save-image refuses
; while there are any that it can see (files, memory, banks): ior -2, its words ABORT"'s message (throw says them).  A
; program opens its own as it starts.  Nor is lib native's compiler: what it compiled is there, and what's compiled after
; is as without it.  Nor this library, if it was loaded last.
; ****************************************************************************

SAVING      = 1
.include "image.inc"

.bss
io_err:     .res        1                                   ; The error
o_here:     .res        2                                   ; cut's: what it changes, as it was ...
o_inc:      .res        2
o_libs:     .res        1
o_nat:      .res        1
o_cut:      .res        1                                   ;   and whether it did
im_inc:     .res        2                                   ; The files INCLUDED before this library ...
im_wl:      .res        2                                   ;   and the word list it's in
im_end:                                                     ; (Its end)

.code
            HEADER      "save-image", 0
saveimage:                                                  ; ( xt c-addr u -- ior )
            jsr         sv_check
            bcs         @refused
            lda         dlo + 2,x
            sta         hd + HD_XT
            lda         dhi + 2,x
            sta         hd + HD_XT + 1
            jsr         name2path
            lda         #O_WRITE
            stx         io_x
            ldx         #0
            jsr         CREATE
            ldx         io_x
            bcs         @no
            sta         io_fd
            lda         RAM_BANK
            sta         io_bank
            jsr         cut
            jsr         sv_all
            bcs         :+
            lda         #0
:
            sta         io_err
            lda         io_bank
            sta         RAM_BANK
            jsr         uncut
            stx         io_x
            lda         io_fd
            jsr         CLOSE
            ldx         io_x
            bcc         :+
            ldy         io_err                              ; (Its error, if nothing was wrong before)
            bne         :+
            sta         io_err
:
            lda         io_err
            clc
            beq         @done
            jsr         name2path                           ; An image cut short: not left there
            stx         io_x
            jsr         REMOVE
            ldx         io_x
            lda         io_err
@no:
            sec
@done:
            inx
            inx
            inx
            jmp         push_ior
@refused:
            inx
            inx
            inx
            jmp         say

im_last     = hdr_1                                         ; (Its last header: its only one)

; Loaded: the files INCLUDED before it, and its word list, for cut
lib_init:
            lda         inc_mark
            sta         im_inc
            lda         inc_mark + 1
            sta         im_inc + 1
            lda         current
            sta         im_wl
            lda         current + 1
            sta         im_wl + 1
            rts

; ( c-addr u -- c-addr u ): the name in pathbuf, r0 its address
name2path:
            jsr         twodup
            jsr         to_path
            LDR         r0, pathbuf
            rts

; The state (sv_tab's ranges) written
sv_state:
            ldy         #0
@next:
            lda         sv_tab,y
            sta         w
            lda         sv_tab + 1,y
            sta         w + 1
            lda         sv_tab + 2,y
            sta         tmp
            lda         sv_tab + 3,y
            sta         tmp + 1
            phy
            jsr         xfer
            ply
            bcs         @done
            iny
            iny
            iny
            iny
            cpy         #SV_TAB
            bcc         @next
            clc
@done:
            rts

; The files INCLUDED written, each with its stat, but a library's (NAME.fl), then a 0
sv_files:
            LDR         p1, incn
@file:
            sec                                             ; (Past the names: the end)
            lda         p1
            sbc         #<incn
            tay
            lda         p1 + 1
            sbc         #>incn
            cpy         incn_len
            sbc         incn_len + 1
            bcs         @end
            lda         (p1)                                ; (A name's 127 characters at most: rec has room)
            tay
:
            lda         (p1),y
            sta         rec,y
            dey
            bpl         :-
            ldy         rec
            lda         rec,y
            cmp         #'l'
            bne         @noted
            lda         rec - 1,y
            cmp         #'f'
            bne         @noted
            lda         rec - 2,y
            cmp         #'.'
            beq         @next
@noted:
            jsr         key_of
            lda         rec
            jsr         @name
            bcs         @done
            XFER        fkey, FK_SIZE
            bcs         @done
@next:
            sec
            lda         p1
            adc         rec
            sta         p1
            bcc         @file
            inc         p1 + 1
            bra         @file
@end:
            stz         rec
            lda         #0
            bra         @name
@done:
            rts
@name:
            ldy         #<rec
            sty         w
            ldy         #>rec
            sty         w + 1
            jmp         xfer_a1

; ---- Saving

; Bank .A, all of it, written
bank_xfer:
            sta         RAM_BANK
            XFER        BANK_WINDOW, BANK_SIZE
            rts

; May it all be saved?  OUT: C = 0; or C = 1, .A/.Y why not (a message).  Keeps .X
sv_check:
            lda         heap_lo                             ; Memory allocated
            cmp         #<DICT_END
            bne         @mem
            lda         heap_lo + 1
            cmp         #>DICT_END
            beq         :+
@mem:
            lda         #<m_mem
            ldy         #>m_mem
            sec
            rts
:
            stx         io_x
            lda         #0                                  ; The banks the task has, but the index's, the code's and
            jsr         BANK_FLUSH                          ;   the native library's (RUN's programs given up first):
            jsr         BANKS                               ;   each, of a module there is, that can't be had
            lda         r0
            sta         fkey
            lda         #BANK_LAST
@bank:
            sta         upto
            lsr
            lsr
            lsr
            lsr
            tay
            lda         fkey
:
            lsr
            dey
            bpl         :-
            bcc         @free
            lda         upto
            jsr         sv_known
            beq         @free
            ldx         upto
            lda         #1
            ldy         upto
            jsr         BANKS_ALLOC_IN
            bcs         @own
            ldx         #1
            jsr         BANKS_FREE
@free:
            lda         upto
            dec
            bpl         @bank
            lda         #FD_MAX - 1                         ; The files open, but the ones being included and the core's
@fd:
            sta         upto
            LDR         r0, statbuf
            lda         upto
            jsr         FSTAT
            bcs         @shut
            lda         upto
            cmp         ctlfd
            beq         @shut
            cmp         kq_fd
            beq         @shut
            cmp         src_id
            beq         @shut
            ldy         ssp
@source:
            dey
            bmi         @open
            phy
            tya
            jsr         src_rec
            ldy         #src_id - src_addr
            lda         (w3),y
            ply
            cmp         upto
            bne         @source
@shut:
            lda         upto
            dec
            cmp         #3
            bcs         @fd
            ldx         io_x
            clc
            rts
@own:
            lda         #<m_bank
            ldy         #>m_bank
            bra         @no
@open:
            lda         #<m_file
            ldy         #>m_file
@no:
            ldx         io_x
            sec
            rts

; Z = 1: bank .A is the index's, the code's or the native library's (its stub's ldy nat_bank)
sv_known:
            cmp         idx_bank
            beq         @yes
            ldy         cbanks
@code:
            dey
            bmi         @native
            cmp         cbank_tab,y
            bne         @code
@yes:
            rts
@native:
            pha
            lda         nat_vec
            sta         w
            lda         nat_vec + 1
            sta         w + 1
            beq         @not
            ldy         #4
            lda         (w),y
            sta         w2
            iny
            lda         (w),y
            sta         w2 + 1
            pla
            cmp         (w2)
            rts
@not:
            pla
            ldy         #1
            rts

; What's loaded as it was before this library, if that was the last thing loaded, and without the native library's
; compiler: till uncut
cut:
            lda         here
            sta         o_here
            lda         here + 1
            sta         o_here + 1
            lda         incn_len
            sta         o_inc
            lda         incn_len + 1
            sta         o_inc + 1
            lda         libs_n
            sta         o_libs
            lda         nat_vec + 1
            sta         o_nat
            stz         nat_vec + 1
            stz         o_cut
            lda         here                                ; (HERE its end, and its last word its word list's)
            cmp         #<im_end
            bne         @done
            lda         here + 1
            cmp         #>im_end
            bne         @done
            lda         im_wl
            sta         w
            lda         im_wl + 1
            sta         w + 1
            lda         (w)
            cmp         #<im_last
            bne         @done
            ldy         #1
            lda         (w),y
            cmp         #>im_last
            bne         @done
            inc         o_cut
            lda         hdr_1                               ; (The word before its first)
            sta         (w)
            lda         hdr_1 + 1
            sta         (w),y
            lda         #<im_start
            sta         here
            lda         #>im_start
            sta         here + 1
            lda         im_inc
            sta         incn_len
            lda         im_inc + 1
            sta         incn_len + 1
            jmp         lib_prune                           ; (And its record: its image is at HERE now)
@done:
            rts

uncut:
            lda         o_here
            sta         here
            lda         o_here + 1
            sta         here + 1
            lda         o_inc
            sta         incn_len
            lda         o_inc + 1
            sta         incn_len + 1
            lda         o_libs
            sta         libs_n
            lda         o_nat
            sta         nat_vec + 1
            lda         o_cut
            beq         :+
            lda         im_wl
            sta         w
            lda         im_wl + 1
            sta         w + 1
            lda         #<im_last
            sta         (w)
            ldy         #1
            lda         #>im_last
            sta         (w),y
:
            rts

; The image written to io_fd.  OUT: C = 0; or C = 1, .A the system's error.  Keeps .X
sv_all:
            lda         here
            sta         hd + HD_HERE
            lda         here + 1
            sta         hd + HD_HERE + 1
            lda         cbanks
            sta         hd + HD_BANKS
            lda         core_id
            sta         hd + HD_CORE
            lda         core_id + 1
            sta         hd + HD_CORE + 1
            LDR         p2, dict                            ; The base: the libraries one after another from the
            stz         cnt                                 ;   dictionary's start
@lib:
            lda         cnt
            cmp         libs_n
            bcs         @base
            jsr         lib_rec
            lda         (w3)
            cmp         p2
            bne         @base
            ldy         #LR_START + 1
            lda         (w3),y
            cmp         p2 + 1
            bne         @base
            iny
            lda         (w3),y
            sta         p2
            iny
            lda         (w3),y
            sta         p2 + 1
            inc         cnt
            bra         @lib
@base:
            lda         cnt                                 ; (Up to the last one's last word: the variables after it,
            beq         :+                                  ;   lib tools's, aren't as they were when it was loaded)
            dec
            jsr         lib_rec
            ldy         #LR_LAST + 1
            lda         (w3),y
            beq         :+
            sta         p2 + 1
            dey
            lda         (w3),y
            sta         p2
:
            lda         p2
            sta         hd + HD_BASE
            lda         p2 + 1
            sta         hd + HD_BASE + 1
            jsr         sum
            sta         hd + HD_SUM
            sty         hd + HD_SUM + 1

            XFER        head, HEAD_LEN
            bcs         @done
            stx         io_x
            lda         io_fd
            ldx         #Z_WRITES
            jsr         COMPRESS
            ldx         io_x
            bcs         @done
            XFER        hd, HD_SIZE
            bcs         @done
            jsr         sv_files
            bcs         @done
            jsr         sv_state
            bcs         @done
            stz         cnt                                 ; The code banks
@bank:
            ldy         cnt
            cpy         cbanks
            bcs         @rest
            lda         cbank_tab,y
            jsr         bank_xfer
            bcs         @done
            inc         cnt
            bra         @bank
@rest:
            lda         hd + HD_BASE                      ; The words past the base
            sta         w
            lda         hd + HD_BASE + 1
            sta         w + 1
            sec
            lda         here
            sbc         w
            sta         tmp
            lda         here + 1
            sbc         w + 1
            sta         tmp + 1
            jsr         xfer
            bcs         @done
            LDR         w, dict                             ; The base
            sec
            lda         hd + HD_BASE
            sbc         w
            sta         tmp
            lda         hd + HD_BASE + 1
            sbc         w + 1
            sta         tmp + 1
            jmp         xfer
@done:
            rts


sv_tab:     SV_RANGES
.assert     * - sv_tab = SV_TAB, error, "image: the state's ranges"
hd:         .byte       "HYFI", IV_VERSION                  ; The image's header
            .res        HD_SIZE - 5, 0
head:       .byte       HEAD_1, LF, HEAD_2, LF
.assert     * - head = HEAD_LEN, error, "image: its text"
m_mem:      .byte       M_MEM_LEN, "image: memory allocated"
M_MEM_LEN   = * - m_mem - 1
m_bank:     .byte       M_BANK_LEN, "image: RAM banks in use"
M_BANK_LEN  = * - m_bank - 1
m_file:     .byte       M_FILE_LEN, "image: files open"
M_FILE_LEN  = * - m_file - 1
