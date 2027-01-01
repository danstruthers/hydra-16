; ****************************************************************************
; loadimage.s - HyForth's images started (/lib/forth/loadimage.fl: lib loadimage), which lib image makes (image.s).
;   load-image ( c-addr u -- ior )      an image takes this forth's place, as a program EXEC starts takes its caller's:
;                                       the files being included closed, both stacks emptied, then its first word run,
;                                       and the end after it (a script's) or the prompt.  It only comes back if it can't:
;                                       an ior, and everything as it was
;   (image) ( -- )                      the same, of the file being included: an image's second line's; it THROWs
; Refused: another HyForth's image; one damaged or cut short (its bytes are a compressed stream, which has the system's
; CRC in each record); one of a source file that has changed.  The ior is -2 then, its words ABORT"'s message: throw
; says them.
;   Nothing's changed till all of it has been read: what goes where there's something now is kept in banks meanwhile (the
; dictionary's each at its own place in the window, b_st), and the rest read to where it goes, past HERE.  The code that
; puts it all in its place (blob) runs in lbufs, the included files' lines, as the dictionary, with this library in it, is
; replaced.  Code banks get the numbers they had if those are free; else each stub's bank (fcomp.inc: jsr far_enter or
; far_does, then the bank) is changed to the one it got.
; ****************************************************************************

.include "image.inc"

.bss
base_ok:    .res        1                                   ; <> 0: the base is the same here
past:       .res        1                                   ; The page past HERE, if 4K is free there; else 0

.code
            HEADER      "load-image", 0
loadimage:                                                  ; ( c-addr u -- ior )
            jsr         to_path
            LDR         r0, pathbuf
            lda         #O_READ
            stx         io_x
            jsr         OPEN
            ldx         io_x
            bcs         ld_ior
            sta         io_fd
            jsr         ld_image
            pha
            phy
            stx         io_x
            lda         io_fd
            jsr         CLOSE
            ldx         io_x
            ply
            pla
; What ld_image came back with (.Y 0: .A the system's error; else a message) as an ior
ld_ior_y:
            cpy         #0
            bne         say
ld_ior:
            sec
            jmp         push_ior

            HEADER      "(image)", 0
image_:                                                     ; ( -- ): an image's second line's: the rest of the file
            lda         src_id + 1                          ;   being included loaded
            bne         @not
            lda         src_id
            beq         @not
            sta         io_fd
            jsr         ld_image
            bra         @throw
@not:
            lda         #<m_not
            ldy         #>m_not
@throw:
            jsr         ld_ior_y
            jmp         throw

; ---- Loading

; The image on io_fd, from its start (its text first), takes this forth's place; or it can't: back, all as it was, .Y = 0
; and .A the system's error, or .A/.Y why not (a message).  Keeps .X then
ld_image:
            lda         RAM_BANK
            sta         io_bank
            ldy         #BLOB_TABS - 1                      ; (No banks yet)
            lda         #$FF
:
            sta         b_st,y
            dey
            bpl         :-
            jsr         ld_all
            bcs         :+
            jmp         ld_go
:
            pha
            phy
            lda         io_bank
            sta         RAM_BANK
            stx         io_x
            ldy         #BLOB_TABS - 1                      ; The banks taken given back
@bank:
            lda         b_st,y
            cmp         #$FF
            beq         :+
            phy
            ldx         #1
            jsr         BANKS_FREE
            ply
:
            dey
            bpl         @bank
            ldx         io_x
            ply
            pla
            rts

ld_os:                                                      ; (An error reading: damaged, if it's E_IO or the stream's)
            cmp         #E_IO
            beq         ld_bad
            cmp         #E_INVAL
            beq         ld_not
            ldy         #0
            sec
            rts
ld_bad:
            lda         #<m_bad
            ldy         #>m_bad
            sec
            rts
ld_not:
            lda         #<m_not
            ldy         #>m_not
            sec
            rts
ld_core:
            lda         #<m_core
            ldy         #>m_core
            sec
            rts
ld_full:
            lda         #E_NOMEM
            ldy         #0
            sec
            rts

; All of it read: C = 0; or C = 1, .A/.Y as ld_image's
ld_all:
            stx         io_x
            LDR         r0, HEAD_LEN
            stz         r1
            stz         r1 + 1
            lda         io_fd
            ldx         #0
            jsr         SEEK
            bcs         :+
            lda         io_fd
            ldx         #Z_READS
            jsr         COMPRESS
:
            ldx         io_x
            bcs         ld_os
            XFER        b_hd, HD_SIZE
            bcs         ld_os
            ldy         #3
:
            lda         b_hd + HD_MAGIC,y
            cmp         s_magic,y
            bne         ld_not
            dey
            bpl         :-
            lda         b_hd + HD_VERSION
            cmp         #IV_VERSION
            bne         ld_core
            lda         b_hd + HD_CORE
            cmp         core_id
            bne         ld_core
            lda         b_hd + HD_CORE + 1
            cmp         core_id + 1
            bne         ld_core
@file:
            XFER        rec, 1                              ; The files it was made from, as they were?
            bcs         @os
            lda         rec
            beq         @files
            clc
            adc         #FK_SIZE - 1
            ldy         #<(rec + 1)
            sty         w
            ldy         #>(rec + 1)
            sty         w + 1
            jsr         xfer_a1
            bcs         @os
            lda         rec                                 ; (Its stat, after its name)
            pha
            jsr         key_of
            pla
            tay
            stx         io_x
            ldx         #0
:
            lda         rec + 1,y
            cmp         fkey,x
            bne         @old
            iny
            inx
            cpx         #FK_SIZE
            bne         :-
            ldx         io_x
            bra         @file
@old:
            ldx         io_x
            lda         #<m_old
            ldy         #>m_old
            sec
            rts
@os:
            jmp         ld_os
@full:
            jmp         ld_full

@files:
            lda         argp + 1                            ; (forth's arguments in the dictionary: too long a list)
            bmi         :+
            cmp         #>dict
            bcs         @full
:
            lda         b_hd + HD_HERE + 1                  ; (Up to the heap's page)
            cmp         heap_lo + 1
            bcs         @full
            lda         b_hd + HD_BASE                      ; Its base here?
            sta         p2
            lda         b_hd + HD_BASE + 1
            sta         p2 + 1
            jsr         sum
            stz         base_ok
            cmp         b_hd + HD_SUM
            bne         :+
            cpy         b_hd + HD_SUM + 1
            bne         :+
            inc         base_ok
:
            lda         here                                ; b_xp: the page past what's here now, or past its own:
            ldy         here + 1                            ;   what's below it goes in banks, the rest to its place
            jsr         page_past
            sta         b_xp
            sta         past
            clc                                             ; (Room there for 4K?)
            adc         #IO_MOST
            cmp         heap_lo + 1
            bcc         :+
            stz         past
:
            lda         b_hd + HD_HERE
            ldy         b_hd + HD_HERE + 1
            jsr         page_past
            cmp         b_xp
            bcs         :+
            sta         b_xp
:
            lda         #<dict                              ; b_from: what's in banks from there (the base's end, or
            sta         b_from                              ;   the dictionary's start)
            lda         #>dict
            sta         b_from + 1
            lda         base_ok
            beq         :+
            lda         b_hd + HD_BASE
            sta         b_from
            lda         b_hd + HD_BASE + 1
            sta         b_from + 1
:
            jsr         bank_far                            ; A bank for the state, and it read there ...
            sta         b_state
            bcs         @full2
            LDR         tmp, SV_SIZE
            lda         b_state
            ldy         #>BANK_WINDOW
            jsr         ld_part
            bcs         @os2
            stz         cnt                                 ;   the code's: the one it was in, if that's free (the state's
@code:                                                      ;   cbank_tab) ...
            ldy         cnt
            cpy         b_hd + HD_BANKS
            bcs         @coded
            lda         b_state
            sta         RAM_BANK
            stx         io_x
            lda         BANK_WINDOW + SV_CBANKS,y
            tax
            tay
            lda         #1
            jsr         BANKS_ALLOC_IN
            ldx         io_x
            bcc         :+
            jsr         bank_one
:
            ldy         cnt
            sta         b_nb,y                              ; (A THROW can't come in between: no note's taken here)
            bcs         @full2
            inc         cnt
            bra         @code
@coded:
            lda         b_from + 1                          ;   and one for each 8K of the words (none, past b_xp)
@stage:
            cmp         b_xp
            bcs         @banks
            pha
            jsr         bank_of
            jsr         bank_far
            sta         b_st,y
            pla
            bcs         @full2
            and         #$E0
            adc         #$20
            bra         @stage

@full2:
            jmp         ld_full
@os2:
            jmp         ld_os

@banks:
            stz         cnt                                 ; The code's banks, 4K at a time
@bank:
            ldy         cnt
            cpy         b_hd + HD_BANKS
            bcs         @words
            lda         b_nb,y
            ldy         #>BANK_WINDOW
            jsr         ld_4k
            bcs         @os2
            ldy         cnt
            lda         b_nb,y
            ldy         #>BANK_WINDOW + IO_MOST
            jsr         ld_4k
            bcs         @os2
            inc         cnt
            bra         @bank
@words:
            lda         b_hd + HD_BASE                      ; The words
            sta         p1
            lda         b_hd + HD_BASE + 1
            sta         p1 + 1
            lda         b_hd + HD_HERE
            sta         p2
            lda         b_hd + HD_HERE + 1
            sta         p2 + 1
            jsr         ld_words
            bcs         @os2
@base:
            lda         base_ok
            bne         @done
            LDR         p1, dict
            lda         b_hd + HD_BASE
            sta         p2
            lda         b_hd + HD_BASE + 1
            sta         p2 + 1
            jsr         ld_words
            bcs         @os2
@done:
            clc
            rts

; 4K read (ld_part: tmp bytes, 4K at most) to page .Y of bank .A: by way of the free RAM past HERE, if there's that much
; (past), as the system unpacks a stream into a bank a byte at a time.  C, .A: xfer's
ld_4k:
            pha
            LDR         tmp, IO_MOST << 8
            pla
ld_part:
            sta         upto
            sty         upto + 1
            stz         w
            lda         past
            beq         @straight
            sta         w + 1
            jsr         xfer
            bcs         @done
            lda         upto
            sta         RAM_BANK
            stz         w
            lda         past
            sta         w + 1
            stz         w2
            lda         upto + 1
            sta         w2 + 1
            phx
            ldx         #IO_MOST
            ldy         #0
:
            lda         (w),y
            sta         (w2),y
            iny
            bne         :-
            inc         w + 1
            inc         w2 + 1
            dex
            bne         :-
            plx
            clc
@done:
            rts
@straight:
            sty         w + 1
            lda         upto
            sta         RAM_BANK
            jmp         xfer

; .A = the page past .A/.Y (an address)
page_past:
            cmp         #1
            tya
            adc         #0
            rts

; .Y = the place in b_st of the page .A's 8K
bank_of:
            lsr
            lsr
            lsr
            lsr
            lsr
            tay
            rts

; A bank, .A; or C = 1, .A = $FF: none (bank_far: one past the first module's if it can be, as the image's code was likely
; in those).  Keeps .X, .Y
bank_far:
            phy
            stx         io_x
            lda         #1
            ldx         #$10
            ldy         #BANK_LAST
            jsr         BANKS_ALLOC_IN
            bcc         bank_got
            bra         bank_any
bank_one:
            phy
            stx         io_x
bank_any:
            lda         #1
            jsr         BANKS_ALLOC
            bcc         bank_got
            lda         #$FF
bank_got:
            ldx         io_x
            ply
            rts

; The dictionary's bytes from p1 to p2 read: below page b_xp into the banks (each at its own place in the window),
; else to where they go.  C, .A: xfer's
ld_words:
            sec                                             ; (tmp: what's left)
            lda         p2
            sbc         p1
            sta         tmp
            lda         p2 + 1
            sbc         p1 + 1
            sta         tmp + 1
            ora         tmp
            clc
            beq         @done
            lda         p1
            sta         w
            lda         p1 + 1
            sta         w + 1
            cmp         b_xp                                ; (Past b_xp: all the rest)
            bcc         :+
            jmp         xfer
:
            jsr         bank_of
            lda         b_st,y
            sta         RAM_BANK
            lda         w + 1                               ; upto: where this 8K ends, or b_xp, or the end
            and         #$E0
            clc
            adc         #$20
            cmp         b_xp
            bcc         :+
            lda         b_xp
:
            sta         upto + 1
            stz         upto
            lda         upto
            cmp         p2
            lda         upto + 1
            sbc         p2 + 1
            bcc         :+
            lda         p2
            sta         upto
            lda         p2 + 1
            sta         upto + 1
:
            sec
            lda         upto
            sbc         p1
            sta         tmp
            lda         upto + 1
            sbc         p1 + 1
            sta         tmp + 1
            lda         w + 1                               ; (Its place in the window)
            and         #$1F
            ora         #>BANK_WINDOW
            sta         w + 1
            jsr         xfer
            bcs         @done
            lda         upto
            sta         p1
            lda         upto + 1
            sta         p1 + 1
            bra         ld_words
@done:
            rts

; All read: the sources nested let go of (their files closed), and blob to lbufs and run
ld_go:
            lda         io_bank
            sta         RAM_BANK
            sta         b_bank
            lda         #0
            jsr         src_unwind
            LDR         w, blob
            LDR         w2, lbufs
            ldx         #>(BLOB_SIZE + 255)
            ldy         #0
:
            lda         (w),y
            sta         (w2),y
            iny
            bne         :-
            inc         w + 1
            inc         w2 + 1
            dex
            bne         :-
            jmp         bl_go


s_magic:    .byte       "HYFI"
m_not:      .byte       M_NOT_LEN, "image: not one"
M_NOT_LEN   = * - m_not - 1
m_core:     .byte       M_CORE_LEN, "image: another HyForth's"
M_CORE_LEN  = * - m_core - 1
m_bad:      .byte       M_BAD_LEN, "image: damaged"
M_BAD_LEN   = * - m_bad - 1
m_old:      .byte       M_OLD_LEN, "image: its source has changed"
M_OLD_LEN   = * - m_old - 1

; ---- What runs in lbufs, assembled for there: its tables (the library's code fills them in here: b_ names), then the
; image put in its place
blob:
.org lbufs
bl_st:      .res        4, $FF                              ; The banks the dictionary's in, each 8K of it ...
bl_state:   .byte       $FF                                 ;   the state's ...
bl_nb:      .res        CB_MAX, $FF                         ;   and the code's, as they're numbered now
bl_tabs:
bl_hd:      .byte       "HYFI", IV_VERSION                  ; The image's header
            .res        HD_SIZE - 5, 0
bl_from:    .word       0                                   ; What's in banks: from there ...
bl_xp:      .byte       0                                   ;   to this page
bl_bank:    .byte       0                                   ; The bank to leave selected
bl_sv:      SV_RANGES                                       ; The state
.assert     * - bl_sv = SV_TAB, error, "image: the state's ranges"

bl_go:
            ldy         bl_from                             ; The dictionary's part that's in banks, a page at a time
            lda         bl_from + 1
            sta         w2 + 1
            stz         w
            stz         w2
@page:
            lda         w2 + 1
            cmp         bl_xp
            bcs         @state
            lsr
            lsr
            lsr
            lsr
            lsr
            tax
            lda         bl_st,x
            sta         RAM_BANK
            lda         w2 + 1
            and         #$1F
            ora         #>BANK_WINDOW
            sta         w + 1
:
            lda         (w),y
            sta         (w2),y
            iny
            bne         :-
            inc         w2 + 1
            bra         @page

@state:                                                     ; The state
            lda         bl_state
            sta         RAM_BANK
            lda         #>BANK_WINDOW                       ; (w: BANK_WINDOW)
            sta         w + 1
            ldx         #0
@range:
            lda         bl_sv,x
            sta         w2
            lda         bl_sv + 1,x
            sta         w2 + 1
            lda         bl_sv + 2,x
            sta         tmp
            lda         bl_sv + 3,x
            sta         tmp + 1
@byte:
            lda         (w)
            sta         (w2)
            inc         w
            bne         :+
            inc         w + 1
:
            inc         w2
            bne         :+
            inc         w2 + 1
:
            lda         tmp
            bne         :+
            dec         tmp + 1
:
            dec         tmp
            lda         tmp
            ora         tmp + 1
            bne         @byte
            inx
            inx
            inx
            inx
            cpx         #SV_TAB
            bne         @range
            lda         bl_bank
            sta         RAM_BANK
            lda         bl_hd + HD_HERE
            sta         here
            lda         bl_hd + HD_HERE + 1
            sta         here + 1

            ldy         bl_hd + HD_BANKS                    ; The code banks: numbered as they were?
@same:
            dey
            bmi         @banks
            lda         cbank_tab,y
            cmp         bl_nb,y
            beq         @same
            stz         w                                   ; No: each stub's bank (jsr far_enter or far_does, then
            lda         #>dict                              ;   the bank) changed, all through the dictionary
            sta         w + 1
            ldy         #<dict
@scan:
            lda         (w),y
            cmp         #JSR_OP
            beq         @jsr
@next:
            iny
            bne         @scan
            inc         w + 1
            lda         here + 1
            cmp         w + 1
            bcs         @scan
            bra         @numbered
@jsr:
            phy
            tya                                             ; (w2: it)
            clc
            adc         w
            sta         w2
            lda         w + 1
            sta         w2 + 1
            ldy         #1
            lda         (w2),y
            cmp         #<far_enter
            bne         :+
            iny
            lda         (w2),y
            cmp         #>far_enter
            beq         @stub
            bra         @not
:
            cmp         #<far_does
            bne         @not
            iny
            lda         (w2),y
            cmp         #>far_does
            bne         @not
@stub:
            iny
            lda         (w2),y
            ldx         bl_hd + HD_BANKS
:
            dex
            bmi         @not
            cmp         cbank_tab,x
            bne         :-
            lda         bl_nb,x
            sta         (w2),y
@not:
            ply
            bra         @next
.assert     <far_enter <> <far_does, error, "image: far_enter and far_does"
@numbered:
            ldy         bl_hd + HD_BANKS
:
            lda         bl_nb - 1,y
            sta         cbank_tab - 1,y
            dey
            bne         :-
            ldy         bl_hd + HD_BANKS                    ; (cbank: the last)
            lda         bl_nb - 1,y
            sta         cbank

@banks:                                                     ; The task's other banks given back (the old words', and
            lda         #0                                  ;   these), and the files open closed
            jsr         BANK_FLUSH
            lda         #BANK_LAST
@bank:
            pha
            cmp         idx_bank
            beq         @kept
            ldy         bl_hd + HD_BANKS
:
            dey
            bmi         :+
            cmp         bl_nb,y
            beq         @kept
            bra         :-
:
            ldx         #1
            jsr         BANKS_FREE
@kept:
            pla
            dec
            bpl         @bank
            lda         #FD_MAX - 1
@fd:
            cmp         ctlfd
            beq         @open
            cmp         kq_fd
            beq         @open
            pha
            jsr         CLOSE
            pla
@open:
            dec
            cmp         #3
            bcs         @fd

            jsr         idx_drop                            ; The rest as forth starts: no heap, no handler, nothing
            stz         ra_dep                              ;   nested, no error noted, interpreting
            stz         rl_file
            lda         #<DICT_END
            sta         heap_lo
            lda         #>DICT_END
            sta         heap_lo + 1
            stz         cmode
            stz         handler
            stz         handler + 1
            stz         state
            stz         state + 1
            stz         leaves
            stz         leaves + 1
            stz         inc_named
            stz         throw_named
            stz         err_noted
            stz         out_hook
            stz         out_hook + 1
            ldx         rsp0
            txs
            ldx         #DS_N
            lda         bl_hd + HD_XT                       ; Its first word, and the end after it (a script's), or
            ldy         bl_hd + HD_XT + 1                   ;   the prompt
            bne         :+
            jmp         quit
:
            PUSHAY
            lda         script
            beq         :+
            jmp         script_catch
:
            jmp         quit_catch
.reloc
BLOB_SIZE   = * - blob
.assert     BLOB_SIZE <= LINE_BUF * INC_MAX, error, "image: its blob past lbufs"
BLOB_TABS   = bl_tabs - bl_st
b_st        = blob                                          ; (Its tables, in the library)
b_state     = blob + (bl_state - lbufs)
b_nb        = blob + (bl_nb - lbufs)
b_hd        = blob + (bl_hd - lbufs)
b_from      = blob + (bl_from - lbufs)
b_xp        = blob + (bl_xp - lbufs)
b_bank      = blob + (bl_bank - lbufs)
