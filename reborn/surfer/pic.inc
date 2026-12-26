; ****************************************************************************
; pic.inc - surf's pictures (docs/design/plans/GRID.md, step 7): a page's ~img, BMX files, on the Vera X's layer 0, behind the text;
; in code.inc's scope and bank
;
; BMX is the Commander X16's: "BMX", 1, the bits a pixel, those as the VERA has them (0-3), the width and the height (2 bytes each), how
; many colours (0: 256), the first one's palette entry, where the pixels are (2 bytes), their compression (0: none), the border's
; colour, 16 zeros; the colours, $GB $0R each; and the rows, each in whole bytes.  (PNG to it: sim/tools/png2bmx.js.)
;
; What's asked for once a page is shown, one thing at a time between two keys (pic_step): each picture's header first, all of
; them, so the page is laid out again only once (LAYOUT_DO asks pic_ask how many rows each has); then their pixels.
;   A place is an ~img (its record), and a source the file it asks for: two of one file have one source.  They're matched after each layout.
;   A source's pixels are kept in RAM banks, as they came, but for one of 8 bits, whose are made the entries its colours have.
; The bitmap: 640 by 480 of 2 bits in 80 columns (so 4 colours), 320 by 240 of 8 in 40.  It can't be moved by the VERA, so a page that's
; moved has its pictures drawn again; what they don't cover any more is cleared, by the text's row.
;   Entries 0-15 of the palette are the text's and never written.  80 columns' three colours are 17-19 (the bitmap's palette
;   offset, 1), and 0 is black; 40's are 16-255.  Each of a picture's colours has the entry that's it already, or a new one, or once
;   there are no more the nearest.
; Alone (pic_alone) a file goes straight to the VERA, at its own depth, with its own palette, and the text off.
; Nothing in a file is trusted: pic_head has its header and its length right before a pixel's read.

PICS            = 32                                        ; Sources, and places
PLACES          = 64
PIC_KEEP        = 4                                         ; Banks left for the page
PIC_CHUNK       = 1024
PBUF            = 1024 + 320

EV_LOADED       = $20                                       ; (mask + 1)
EV_FAILED       = $40

PS_NEW          = 1                                         ; A source: its header's wanted ...
PS_KNOWN        = 2                                         ;   it's right ...
PS_WHOLE        = 3                                         ;   its pixels are all here ...
PS_FAIL         = 4                                         ;   it can't be shown: ps_why

PW_MAGIC        = $80                                       ; Why: an error, or one of why_texts
PW_VERSION      = $81
PW_HEADER       = $82
PW_BIG          = $83
PW_PACKED       = $84
PW_CUT          = $85
PW_ROOM         = $86
PW_HOST         = $87
PW_SURF         = $88
PW_STOPPED      = $89
PW_MANY         = $8A

NOWHERE         = $FF                                       ; pl_src: it isn't known yet; or there are too many
TOOMANY         = $FE

.zeropage
pz:         .res        2
pw:         .res        2

.bss
vs_bm:      .res        1                                   ; <> 0: the page's bitmap is on
pal_was:    .res        512                                 ; The palette as it was ...
pal_new:    .res        1                                   ;   <> 0: it's been changed
pal_dirty:  .res        1                                   ;   and there are colours that aren't in it yet
b_src:      .res        1                                   ; RAM banks (0: none yet): the sources' SURFs, 128 bytes each ...
b_pal:      .res        1                                   ;   and two of their colours, 512 each
pn40:       .res        1                                   ; 40 columns' colours: how many (0: 256)
lo40:       .res        256
hi40:       .res        256
pn80:       .res        1                                   ;   and 80's
lo80:       .res        4
hi80:       .res        4

ps_state:   .res        PICS
ps_why:     .res        PICS
ps_can:     .res        PICS                                ; (PS_FAIL: <> 0: its reader can still ask for it)
ps_used:    .res        PICS
ps_depth:   .res        PICS
ps_wlo:     .res        PICS
ps_whi:     .res        PICS
ps_hlo:     .res        PICS
ps_hhi:     .res        PICS
ps_cols:    .res        PICS                                ; Its cells
ps_rows:    .res        PICS
ps_last:    .res        PICS                                ; Its colours, less 1 ...
ps_start:   .res        PICS                                ;   and the first one's entry
ps_offlo:   .res        PICS
ps_offhi:   .res        PICS
ps_rowlo:   .res        PICS                                ; A row's bytes ...
ps_rowhi:   .res        PICS
ps_per:     .res        PICS                                ;   and the rows in a bank
ps_bank:    .res        PICS                                ; Its banks (0: none)
ps_banks:   .res        PICS
ps_gotlo:   .res        PICS                                ; The rows that have come
ps_gothi:   .res        PICS

pl_lo:      .res        PLACES                              ; Its record (0: a free one) ...
pl_hi:      .res        PLACES
pl_src:     .res        PLACES
pl_old:     .res        PLACES                              ;   (its source before the document was read again)
pl_seen:    .res        PLACES
pl_told:    .res        PLACES
pl_on:      .res        PLACES                              ; <> 0: it's shown: where
pl_x:       .res        PLACES
pl_rlo:     .res        PLACES
pl_rhi:     .res        PLACES
pl_alo:     .res        PLACES                              ;   and the record it acts for
pl_ahi:     .res        PLACES
pl_any:     .res        1                                   ; How many are shown

hd:         .res        32                                  ; A header, and what's in it
hd_fd:      .res        1
hd_row:     .res        2
hd_of:      .res        1                                   ; Whose colours hd_pal has ($FF: no source's)
hd_pal:     .res        512
pi_on:      .res        1                                   ; <> 0: a source's coming, this less 1 ...
pi_fd:      .res        1
pi_bank:    .res        1                                   ;   where its next byte goes ...
pi_at:      .res        2
pi_room:    .res        2                                   ;   (how many more, in that bank)
pi_left:    .res        3
pi_part:    .res        2                                   ;   (the bytes of a row that isn't whole)
pi_n:       .res        2
pi_from:    .res        2
px_map:     .res        256                                 ; Its bytes' entries ...
px_have:    .res        256                                 ;   those that are known
tl_look:    .res        1                                   ; <> 0: is there something to tell of a picture?
tl_n:       .res        1
tw_on:      .res        1                                   ; <> 0: the page came back, and its first row's to be tw ...
tw:         .res        2                                   ;   once its pictures' sizes are known, if it's still tw_now
tw_now:     .res        2
pl_was:     .res        PLACES                              ; <> 0: it was shown in the last layout

pa_rec:     .res        2
pc_s:       .res        1                                   ; (A source)
pc_l:       .res        1                                   ; (A place)
pc_n:       .res        1
c_lo:       .res        1                                   ; A colour
c_hi:       .res        1
pf_max:     .res        1
pf_n:       .res        1
pf_best:    .res        1
pf_at:      .res        1
ma:         .res        2                                   ; mul's
mb:         .res        2
mr:         .res        3
map_of:     .res        1                                   ; Whose m16 is (its number + 1)
m16:        .res        16                                  ; A pixel's entry; 80 columns' value
t16:        .res        16
t256:       .res        256

vfd:        .res        1                                   ; /dev/vid/vram, or 0
va:         .res        3
va_is:      .res        1                                   ; <> 0: its offset is va
pd_top:     .res        2                                   ; The first row, as the pictures were drawn
pic_dirty:  .res        1                                   ;   <> 0: they're to be drawn again
cv_n:       .res        128                                 ; The window's rows: the pictures in each (2: more, or part of a row's
cv_x0:      .res        128                                 ;   dots), and their first and last columns; as it is, and (+ 64) to be
cv_x1:      .res        128
dr_from:    .res        2                                   ; draw_place's
dr_y:       .res        2
dr_n:       .res        2
dr_i:       .res        1
dr_bank:    .res        1
dr_out:     .res        2
dr_fill:    .res        2
dr_stride:  .res        2
dr_k:       .res        1
ex_i:       .res        1
ex_o:       .res        1
ex_b:       .res        1
ex_w:       .res        1
ca_row:     .res        2                                   ; (pic_at's)
al_left:    .res        3                                   ; (pic_alone's: the bytes to come)
pbuf:       .res        PBUF

.data
            SURFERS     find_at
s_vram:     .byte       "/dev/vid/vram", 0
s_pal:      .byte       "/dev/vid/pal", 0
s_draw:     .byte       "/dev/vid/draw", 0
s_clearcmd: .byte       "clear", 0
s_bm80:     .byte       "mode 80x60", LF, "bitmap 640 2 1", LF, "text on", LF, 0
s_bm40:     .byte       "mode 40x30", LF, "bitmap 320 8", LF, "text on", LF, 0
s_textoff:  .byte       "text off", LF, 0
s_ptroff:   .byte       "pointer off", LF, 0
s_alone:    .byte       "bitmap 640 1 "
s_alone0:   .byte       "00", 0
s_loaded:   .byte       ":loaded NIL", 0
s_failed:   .byte       ":failed ", 0
s_wmagic:   .byte       "it isn't a BMX picture", 0
s_wversion: .byte       "it isn't a BMX picture of version 1", 0
s_wheader:  .byte       "its header is wrong", 0
s_wbig:     .byte       "it's bigger than the screen", 0
s_wpacked:  .byte       "it's compressed", 0
s_wcut:     .byte       "it's cut short", 0
s_wroom:    .byte       "there's no room for it", 0
s_whost:    .byte       "it's on another host", 0
s_wsurf:    .byte       "it isn't a SURF", 0
s_wstopped: .byte       "stopped", 0
s_wmany:    .byte       "the page has too many pictures", 0

.segment "RODATA2"
why_texts:  .addr       s_wmagic, s_wversion, s_wheader, s_wbig, s_wpacked, s_wcut, s_wroom, s_whost, s_wsurf, s_wstopped, s_wmany
.segment "CODE2"

; ---- What LAYOUT_DO asks (idml.def): is the ~img .A/.X a picture (.Y = 0), and here it is (1).  No library calls
pic_ask:
            sta         pa_rec
            stx         pa_rec + 1
            jsr         place_of
            tya
            bcs         @new
            beq         * + 5
            jmp         @here
            bra         @have
@new:
            beq         * + 5
            jmp         @rts
            ldx         #0                                  ; A new one
:
            lda         pl_hi,x
            beq         :+
            inx
            cpx         #PLACES
            bcc         :-
            bra         @not
:
            lda         pa_rec
            sta         pl_lo,x
            lda         pa_rec + 1
            sta         pl_hi,x
            stz         pl_told,x
            lda         #NOWHERE
            sta         pl_src,x
            sta         pl_old,x
@have:
            lda         #1
            sta         pl_seen,x
            stz         pl_on,x
            ldy         pl_src,x
            cpy         #PICS
            bcs         @not
            lda         ps_state,y
            cmp         #PS_NEW
            beq         @not
            cmp         #PS_FAIL
            beq         @failed
            lda         org_all                             ; Can it be shown on this page?
            beq         @alone
            lda         vs_40
            bne         @forty
            lda         ps_depth,y
            cmp         #2
            bcs         @alone
            bra         @wide
@forty:
            lda         ps_cols,y
            cmp         #40 + 1
            bcs         @alone
@wide:
            lda         r1
            cmp         ps_cols,y
            bcc         @alone
            lda         ps_cols,y
            sta         r0
            lda         ps_rows,y
            sta         r0 + 1
            clc
            rts
@failed:
            lda         ps_can,y
            bra         :+
@alone:
            lda         #1
            bra         :+
@not:
            lda         #0
:
            sta         r0
            sec
            rts
@here:
            lda         #1
            sta         pl_on,x
            lda         r1
            sta         pl_x,x
            lda         r2
            sta         pl_rlo,x
            lda         r2 + 1
            sta         pl_rhi,x
            lda         r3
            sta         pl_alo,x
            lda         r3 + 1
            sta         pl_ahi,x
@rts:
            rts
; .X = pa_rec's place; C = 1: it has none.  Keeps .Y
place_of:
            ldx         #PLACES - 1
@next:
            lda         pl_hi,x
            cmp         pa_rec + 1
            bne         :+
            lda         pl_lo,x
            cmp         pa_rec
            beq         @yes
:
            dex
            bpl         @next
            sec
            rts
@yes:
            clc
            rts

; ---- Around a layout
pics_before:
            ldx         #PLACES - 1
:
            lda         pl_on,x
            sta         pl_was,x
            dex
            bpl         :-
pics_twice:                                                 ; (Before it's done again)
            ldx         #PLACES - 1
:
            stz         pl_seen,x
            stz         pl_on,x
            dex
            bpl         :-
            rts
; The things have other records: all the places are new ones
pics_new:
            ldx         #PLACES - 1
:
            stz         pl_hi,x
            stz         pl_on,x
            dex
            bpl         :-
            stz         pl_any
            rts
; The document's been read again: a record may be another ~img's now
pics_reread:
            ldx         #PLACES - 1
@next:
            lda         pl_src,x
            cmp         #NOWHERE
            beq         :+
            sta         pl_old,x
            lda         #NOWHERE
            sta         pl_src,x
:
            dex
            bpl         @next
            rts
; After one.  C = 1: it's to be done again, as something's known now that wasn't
pics_after:
            stz         pc_n
            stz         pl_any
            ldx         #0
@place:
            stx         pc_l
            lda         pl_hi,x
            beq         @next
            lda         pl_seen,x
            bne         :+
            stz         pl_hi,x
            bra         @next
:
            lda         pl_on,x
            beq         :+
            inc         pl_any
:
            lda         pl_src,x
            cmp         #NOWHERE
            bne         @next
            jsr         source_of
            ldx         pc_l
            sta         pl_src,x
            cmp         pl_old,x
            beq         :+
            stz         pl_told,x
:
            cmp         #PICS
            bcs         @next
            tay
            lda         ps_state,y
            cmp         #PS_NEW
            beq         @next
            inc         pc_n
@next:
            ldx         pc_l
            inx
            cpx         #PLACES
            bcc         @place
            ldx         #PICS - 1                           ; The sources no place has
:
            stz         ps_used,x
            dex
            bpl         :-
            ldx         #PLACES - 1
:
            lda         pl_hi,x
            beq         :+
            ldy         pl_src,x
            cpy         #PICS
            bcs         :+
            lda         #1
            sta         ps_used,y
:
            dex
            bpl         :--
            ldx         #PICS - 1
@source:
            lda         ps_used,x
            bne         :+
            jsr         source_free
:
            dex
            bpl         @source
            lda         #1
            sta         pic_dirty
            sta         tl_look
            lda         IDML_CHOSEN + 1                     ; (What's chosen may have another number)
            beq         @end
            tax
            lda         IDML_CHOSEN
            ldy         #IR_NUMBER
            jsr         rec_at
            sta         ch_n
            bne         @end
            stz         IDML_CHOSEN
            stz         IDML_CHOSEN + 1
@end:
            lda         pc_n
            cmp         #1
            rts

; The page's first row, after a layout with pictures that weren't shown before, whose rows were n: what's on the screen stays there.
; Or, the page having come back, the row it had then, once they're all known
pics_top:
            lda         tw_on
            beq         @grown
            lda         top
            cmp         tw_now
            bne         @moved
            lda         top + 1
            cmp         tw_now + 1
            bne         @moved
            MOVR        top, tw
            jsr         clamp
            MOVR        tw_now, top
            ldx         #PLACES - 1                         ; (Is there one that isn't known?)
@known:
            lda         pl_hi,x
            beq         :+
            ldy         pl_src,x
            cpy         #NOWHERE
            beq         @rts
            cpy         #PICS
            bcs         :+
            lda         ps_state,y
            cmp         #PS_NEW
            beq         @rts
:
            dex
            bpl         @known
@moved:
            stz         tw_on
@rts:
            rts
@grown:
            lda         top
            ora         top + 1
            beq         @rts
            ldx         #0
@next:
            lda         pl_hi,x
            beq         @no
            lda         pl_on,x
            beq         @no
            lda         pl_was,x
            bne         @no
            lda         pl_rlo,x
            cmp         top
            lda         pl_rhi,x
            sbc         top + 1
            bcs         @no
            ldy         pl_src,x                            ; (Its rows, for the one its content had)
            clc
            lda         top
            adc         ps_rows,y
            sta         top
            bcc         :+
            inc         top + 1
:
            lda         top
            bne         :+
            dec         top + 1
:
            dec         top
@no:
            inx
            cpx         #PLACES
            bcc         @next
            rts
; They're to be drawn again, and what they don't cover cleared (^L)
pics_again:
            jsr         glyphs_out
            ldx         #63
            lda         #2
:
            sta         cv_n,x
            dex
            bpl         :-
            sta         pic_dirty
            rts
; It has come back: its first row's to be top
pics_back:
            MOVR        tw, top
            MOVR        tw_now, top
            lda         #1
            sta         tw_on
            rts

; The source .X's no more.  Keeps .X
source_free:
            lda         ps_state,x
            bne         :+
            rts
:
            stz         ps_state,x
            stz         map_of
            lda         #NOWHERE
            sta         hd_of
source_drop:                                                ; (Only its pixels)
            txa
            inc
            cmp         pi_on
            bne         :+
            stz         pi_on
            phx
            lda         pi_fd
            jsr         CLOSE
            plx
:
            lda         ps_bank,x
            beq         @rts
            stz         ps_bank,x
            phx
            pha
            lda         ps_banks,x
            tax
            pla
            jsr         BANKS_FREE
            plx
@rts:
            rts
; The page is left: all of them
pics_clear:
            jsr         pics_new
            ldx         #PICS - 1
:
            jsr         source_free
            dex
            bpl         :-
            lda         #16
            sta         pn40
            lda         #1
            sta         pn80
            sta         pic_dirty
            stz         tw_on
            rts

; The source of the ~img at the place pc_l: .A (a new one, if there's none yet)
source_of:
            lda         b_src
            bne         :+
            lda         #3
            jsr         BANKS_ALLOC
            bcs         @toomany
            sta         b_src
            inc
            sta         b_pal
:
            ldx         pc_l
            lda         rec
            pha
            lda         rec + 1
            pha
            lda         pl_lo,x
            sta         rec
            lda         pl_hi,x
            sta         rec + 1
            LDR         r0, s_surf
            jsr         attr
            pla
            sta         rec + 1
            pla
            sta         rec
            lda         #PW_SURF
            sta         pf_at
            bcs         @wrong
            MOVR        s, r0
            jsr         set_raw
            lda         #1
            sta         bypage
            sta         quiet
            jsr         parse
            stz         bypage
            stz         quiet
            bcc         @right
@wrong:
            stz         new
            bra         @find
@toomany:
            lda         #TOOMANY
            rts
@right:                                                     ; Is it on the page's own host?
            stz         pf_at
            ldx         #0
:
            lda         new,x
            cmp         cur,x
            bne         @other
            inx
            cpx         new_at
            bcc         :-
            lda         cur,x
            cmp         #'/'
            beq         @find
@other:
            lda         #PW_HOST
            sta         pf_at
@find:                                                      ; One that there is?
            ldx         #0
@next:
            lda         ps_state,x
            beq         @no
            jsr         surf_at
            ldy         #0
:
            lda         (q),y
            cmp         new,y
            bne         @no
            iny
            cmp         #0
            bne         :-
            txa
            rts
@no:
            inx
            cpx         #PICS
            bcc         @next
            ldx         #0                                  ; A new one
:
            lda         ps_state,x
            beq         :+
            inx
            cpx         #PICS
            bcc         :-
            bra         @toomany
:
            jsr         surf_at
            ldy         #0
:
            lda         new,y
            sta         (q),y
            beq         :+
            iny
            bne         :-
:
            stz         ps_bank,x
            stz         ps_gotlo,x
            stz         ps_gothi,x
            stz         ps_can,x
            lda         #PS_NEW
            ldy         pf_at
            beq         :+
            tya
            sta         ps_why,x
            cmp         #PW_HOST
            bne         * + 5
            inc         ps_can,x
            lda         #PS_FAIL
:
            sta         ps_state,x
            txa
            rts
; q: the source .X's SURF, its bank in place.  Keeps .X
surf_at:
            lda         b_src
            sta         $00
            txa
            lsr
            ora         #$80
            sta         q + 1
            lda         #0
            ror
            sta         q
            rts
; q: its colours
pal_at:
            txa
            lsr
            lsr
            lsr
            lsr
            clc
            adc         b_pal
            sta         $00
            txa
            and         #$0F
            asl
            ora         #$80
            sta         q + 1
            stz         q
            rts

; ---- A file's header

; That of hd_fd's, at its start: hd, hd_row, hd_pal, and the file's as long as it says.  C = 1: .A, why it can't be shown
pic_head:
            lda         #NOWHERE
            sta         hd_of
            LDR         r0, hd
            LDR         r1, 32
            jsr         read_all
            bcc         :+
            cmp         #PW_CUT                             ; (Not 32 bytes: it's something else)
            bne         @no
@magic:
            lda         #PW_MAGIC
@no:
            sec
            rts
:
            ldx         #2
:
            lda         hd,x
            cmp         @bmx,x
            bne         @magic
            dex
            bpl         :-
            lda         hd + 3
            cmp         #1
            beq         :+
            lda         #PW_VERSION
            bra         @no
:
            lda         hd + 14
            beq         :+
            lda         #PW_PACKED
            bra         @no
:
            ldx         hd + 5                              ; The depth, and the bits it is
            cpx         #4
            bcs         @header
            lda         hd + 4
            cmp         @bits,x
            bne         @header
            lda         hd + 6                              ; Its size: some, and whole bytes
            ora         hd + 7
            beq         @header
            lda         hd + 8
            ora         hd + 9
            beq         @header
            lda         hd + 6
            and         @part,x
            bne         @header
            txa                                             ; (640 by 480 at most, or 320 by 240)
            and         #2
            tay
            lda         @wides,y
            cmp         hd + 6
            lda         @wides + 1,y
            sbc         hd + 7
            bcc         @big
            lda         @highs,y
            cmp         hd + 8
            lda         @highs + 1,y
            sbc         hd + 9
            bcc         @big
            ldy         hd + 10                             ; Its colours: in the palette, and before the pixels
            dey
            tya
            clc
            adc         hd + 11
            bcs         @header
            iny
            tya
            stz         ma + 1
            cmp         #0
            bne         :+
            inc         ma + 1
:
            asl
            sta         ma
            rol         ma + 1
            clc
            lda         ma
            adc         #32
            tay
            lda         ma + 1
            adc         #0
            tax
            cpy         hd + 12
            sbc         hd + 13
            bcc         @colours
            cpy         hd + 12
            bne         @header
            cpx         hd + 13
            beq         @colours
@header:
            lda         #PW_HEADER
            sec
            rts
@big:
            lda         #PW_BIG
            sec
            rts
@colours:
            LDR         r0, hd_pal
            MOVR        r1, ma
            jsr         read_all
            bcc         * + 5
            jmp         @rts
            lda         hd + 6                              ; A row's bytes
            sta         hd_row
            lda         hd + 7
            sta         hd_row + 1
            lda         #3
            sec
            sbc         hd + 5
            tax
            beq         :++
:
            lsr         hd_row + 1
            ror         hd_row
            dex
            bne         :-
:
            LDR         r0, statbuf                         ; And all its pixels are there
            lda         hd_fd
            jsr         FSTAT
            bcs         @rts
            MOVR        ma, hd_row
            MOVR        mb, hd + 8
            jsr         mul
            clc
            lda         mr
            adc         hd + 12
            tax
            lda         mr + 1
            adc         hd + 13
            tay
            lda         mr + 2
            adc         #0
            sta         mr + 2
            lda         statbuf + SR_LENGTH + 3
            bne         @long
            stx         ma
            sty         mb
            lda         statbuf + SR_LENGTH
            cmp         ma
            lda         statbuf + SR_LENGTH + 1
            sbc         mb
            lda         statbuf + SR_LENGTH + 2
            sbc         mr + 2
            bcs         @long
            lda         #PW_CUT
            sec
            rts
@long:
            clc
@rts:
            rts
.segment "RODATA2"
@bmx:       .byte       "BMX"
@bits:      .byte       1, 2, 4, 8
@part:      .byte       7, 3, 1, 0
@wides:     .word       640, 320
@highs:     .word       480, 240
.segment "CODE2"
; r1 bytes of hd_fd's to r0.  C = 1: .A, an error, or PW_CUT
read_all:
            MOVR        pz, r0
            MOVR        pw, r1
@next:
            MOVR        r0, pz
            MOVR        r1, pw
            lda         hd_fd
            jsr         READ
            bcs         @rts
            sta         ma
            stx         ma + 1
            ora         ma + 1
            beq         @cut
            clc
            lda         pz
            adc         ma
            sta         pz
            lda         pz + 1
            adc         ma + 1
            sta         pz + 1
            sec
            lda         pw
            sbc         ma
            sta         pw
            lda         pw + 1
            sbc         ma + 1
            sta         pw + 1
            ora         pw
            bne         @next
            clc
@rts:
            rts
@cut:
            lda         #PW_CUT
            sec
            rts
; mr = ma * mb
mul:
            stz         mr
            stz         mr + 1
            stz         mr + 2
            ldx         #16
@bit:
            asl         mr
            rol         mr + 1
            rol         mr + 2
            asl         mb
            rol         mb + 1
            bcc         :+
            clc
            lda         mr
            adc         ma
            sta         mr
            lda         mr + 1
            adc         ma + 1
            sta         mr + 1
            bcc         :+
            inc         mr + 2
:
            dex
            bne         @bit
            rts

; ---- As they come

; The next thing there's to do for a picture.  C = 0: there's nothing
pic_step:
            jsr         blink_step
            lda         pi_on
            beq         :+
            jmp         pic_more
:
            ldx         #0
:
            lda         ps_state,x
            cmp         #PS_NEW
            beq         @head
            inx
            cpx         #PICS
            bcc         :-
            ldy         #0
@place:
            lda         pl_hi,y
            beq         @no
            lda         pl_on,y
            beq         @no
            ldx         pl_src,y
            cpx         #PICS
            bcs         @no
            lda         ps_state,x
            cmp         #PS_KNOWN
            beq         @start
@no:
            iny
            cpy         #PLACES
            bcc         @place
            clc
            rts
@start:
            jmp         pic_start
@head:
            stx         pc_s
            jsr         pic_open
            bcs         @failed
            jsr         pic_head
            php
            pha
            lda         hd_fd
            jsr         CLOSE
            pla
            plp
            bcs         @failed
            ldx         pc_s
            jsr         head_kept
            lda         #PS_KNOWN
            sta         ps_state,x
            bra         @laid
@failed:
            cmp         #E_INTR                             ; (Ctrl-C will be seen)
            beq         @did
            ldx         pc_s
            jsr         pic_fails
@laid:                                                      ; (The page laid out once all are known)
            ldx         #PICS - 1
:
            lda         ps_state,x
            cmp         #PS_NEW
            beq         @did
            dex
            bpl         :-
            lda         #1
            sta         fresh
@did:
            sec
            rts
; The source .X can't be shown: .A, why
pic_fails:
            sta         ps_why,x
            lda         #PS_FAIL
            sta         ps_state,x
            jsr         source_drop
            lda         #1
            sta         tl_look
            rts
; ... and the page's to be laid out again
pic_lost:
            jsr         pic_fails
            lda         #1
            sta         fresh
            rts
; The file of the source .X: hd_fd.  C = 1: .A, why not
pic_open:
            jsr         surf_at
            ldy         #0
:
            lda         (q),y
            sta         new,y
            beq         :+
            iny
            bne         :-
:
            jsr         find_at
            lda         #1
            sta         quiet
            jsr         to_path
            stz         quiet
            bcc         :+
            lda         #PW_SURF
            rts
:
            LDR         r0, hpath
            lda         #O_READ
            jsr         OPEN
            bcs         :+
            sta         hd_fd
:
            rts
; What's in the header, as the source .X's.  Keeps .X
head_kept:
            lda         hd + 5
            sta         ps_depth,x
            lda         hd + 6
            sta         ps_wlo,x
            lda         hd + 7
            sta         ps_whi,x
            lda         hd + 8
            sta         ps_hlo,x
            lda         hd + 9
            sta         ps_hhi,x
            ldy         hd + 10
            dey
            tya
            sta         ps_last,x
            lda         hd + 11
            sta         ps_start,x
            lda         hd + 12
            sta         ps_offlo,x
            lda         hd + 13
            sta         ps_offhi,x
            lda         hd_row
            sta         ps_rowlo,x
            lda         hd_row + 1
            sta         ps_rowhi,x
            lda         hd + 6
            ldy         hd + 7
            jsr         @cells
            sta         ps_cols,x
            lda         hd + 8
            ldy         hd + 9
            jsr         @cells
            sta         ps_rows,x
            stz         ma                                  ; The rows in a bank: 240 at most
            lda         #$20
            sta         ma + 1
            ldy         #0
:
            sec
            lda         ma
            sbc         hd_row
            sta         ma
            lda         ma + 1
            sbc         hd_row + 1
            sta         ma + 1
            bcc         :+
            iny
            cpy         #240
            bcc         :-
:
            tya
            sta         ps_per,x
            jsr         pal_at
            ldy         #0
:
            lda         hd_pal,y
            sta         (q),y
            iny
            bne         :-
            inc         q + 1
:
            lda         hd_pal + 256,y
            sta         (q),y
            iny
            bne         :-
            rts
@cells:                                                     ; (.A/.Y dots, a part of 8 as 8)
            sty         ma + 1
            clc
            adc         #7
            bcc         :+
            inc         ma + 1
:
            lsr         ma + 1
            ror
            lsr         ma + 1
            ror
            lsr         ma + 1
            ror
            rts

; The source .X's pixels: room for them, and its file open where they start
pic_start:
            stx         pc_s
            lda         ps_hlo,x                            ; Its banks
            sta         ma
            lda         ps_hhi,x
            sta         ma + 1
            ldy         #0
:
            iny
            sec
            lda         ma
            sbc         ps_per,x
            sta         ma
            lda         ma + 1
            sbc         #0
            sta         ma + 1
            bcc         :+
            ora         ma
            bne         :-
:
            tya
            sta         ps_banks,x
            jsr         BANKS_ALLOC
            bcc         * + 5
            jmp         @room
            ldx         pc_s
            sta         ps_bank,x
            sta         pi_bank
            lda         #PIC_KEEP                           ; (And some left)
            jsr         BANKS_ALLOC
            bcc         * + 5
            jmp         @room
            ldx         #PIC_KEEP
            jsr         BANKS_FREE
            ldx         pc_s
            jsr         pic_open
            bcc         * + 5
            jmp         @fails
            lda         hd_fd
            sta         pi_fd
            ldx         pc_s
            lda         ps_offlo,x
            sta         r0
            lda         ps_offhi,x
            sta         r0 + 1
            stz         r1
            stz         r1 + 1
            lda         pi_fd
            ldx         #0
            jsr         SEEK
            ldx         pc_s
            inx
            stx         pi_on
            dex
            bcs         @fails                              ; (It's closed)
            stz         ps_gotlo,x
            stz         ps_gothi,x
            stz         pi_part
            stz         pi_part + 1
            jsr         pic_size
            LDR         pi_at, $8000
            MOVR        pi_room, mr
            ldx         pc_s
            lda         ps_rowlo,x
            sta         ma
            lda         ps_rowhi,x
            sta         ma + 1
            lda         ps_hlo,x
            sta         mb
            lda         ps_hhi,x
            sta         mb + 1
            jsr         mul
            ldx         #2
:
            lda         mr,x
            sta         pi_left,x
            dex
            bpl         :-
            ldx         #0
:
            stz         px_have,x
            inx
            bne         :-
            sec
            rts
@room:
            ldx         pc_s
            lda         #1                                  ; (Alone it needs none)
            sta         ps_can,x
            lda         #PW_ROOM
@fails:
            ldx         pc_s
            cmp         #E_INTR
            beq         :+
            jsr         pic_lost
            sec
            rts
:
            jsr         source_drop
            sec
            rts
; mr: how much of a bank the source pc_s has
pic_size:
            ldx         pc_s
            lda         ps_rowlo,x
            sta         ma
            lda         ps_rowhi,x
            sta         ma + 1
            lda         ps_per,x
            sta         mb
            stz         mb + 1
            jmp         mul

; Some more of the one that's coming, and it's shown
pic_more:
            tax
            dex
            stx         pc_s
            LDR         pi_n, PIC_CHUNK
            lda         pi_room                             ; (The least of a chunk, what the bank has room for, and what's left)
            cmp         pi_n
            lda         pi_room + 1
            sbc         pi_n + 1
            bcs         :+
            MOVR        pi_n, pi_room
:
            lda         pi_left + 2
            bne         :+
            lda         pi_left
            cmp         pi_n
            lda         pi_left + 1
            sbc         pi_n + 1
            bcs         :+
            MOVR        pi_n, pi_left
:
            lda         pi_bank
            sta         $00
            MOVR        r0, pi_at
            MOVR        r1, pi_n
            lda         pi_fd
            jsr         READ
            bcc         :+
            cmp         #E_INTR
            beq         @did
            bra         @fails
:
            sta         pi_n
            stx         pi_n + 1
            ora         pi_n + 1
            bne         @some
            lda         #PW_CUT                             ; (Its host said it was longer)
@fails:
            ldx         pc_s
            jsr         pic_lost
@did:
            sec
            rts
@some:
            ldx         pc_s
            lda         ps_depth,x
            cmp         #3
            bne         :+
            jsr         pic_map
:
            clc                                             ; On
            lda         pi_at
            adc         pi_n
            sta         pi_at
            lda         pi_at + 1
            adc         pi_n + 1
            sta         pi_at + 1
            sec
            lda         pi_left
            sbc         pi_n
            sta         pi_left
            lda         pi_left + 1
            sbc         pi_n + 1
            sta         pi_left + 1
            bcs         :+
            dec         pi_left + 2
:
            sec
            lda         pi_room
            sbc         pi_n
            sta         pi_room
            lda         pi_room + 1
            sbc         pi_n + 1
            sta         pi_room + 1
            ora         pi_room
            bne         :+
            inc         pi_bank
            LDR         pi_at, $8000
            jsr         pic_size
            MOVR        pi_room, mr
:
            ldx         pc_s                                ; The rows that are whole now
            lda         ps_gotlo,x
            sta         pi_from
            lda         ps_gothi,x
            sta         pi_from + 1
            clc
            lda         pi_part
            adc         pi_n
            sta         pi_part
            lda         pi_part + 1
            adc         pi_n + 1
            sta         pi_part + 1
@row:
            sec
            lda         pi_part
            sbc         ps_rowlo,x
            tay
            lda         pi_part + 1
            sbc         ps_rowhi,x
            bcc         @rows
            sta         pi_part + 1
            sty         pi_part
            inc         ps_gotlo,x
            bne         @row
            inc         ps_gothi,x
            bra         @row
@rows:
            jsr         pics_grown
            lda         pi_left
            ora         pi_left + 1
            ora         pi_left + 2
            bne         @did2
            stz         pi_on
            lda         pi_fd
            jsr         CLOSE
            ldx         pc_s
            lda         #PS_WHOLE
            sta         ps_state,x
            sta         tl_look
@did2:
            sec
            rts
; The pi_n bytes at pi_at, 8 bits a pixel, made their colours' entries
pic_map:
            jsr         pal_load
            lda         pi_bank
            sta         $00
            MOVR        pz, pi_at
            MOVR        pw, pi_n
            ldy         #0
@byte:
            lda         (pz),y
            tax
            lda         px_have,x
            beq         @new
@known:
            lda         px_map,x
            sta         (pz),y
            iny
            bne         :+
            inc         pz + 1
:
            lda         pw
            bne         :+
            dec         pw + 1
:
            dec         pw
            bne         @byte
            lda         pw + 1
            bne         @byte
            rts
@new:
            phy
            phx
            txa
            jsr         colour_of
            jsr         pal_find40                          ; (They're only shown there)
            plx
            sta         px_map,x
            inc         px_have,x
            ply
            bra         @known

; Ctrl-C: C = 0: there were pictures to come, and that's stopped
pic_break:
            stz         pc_n
            ldx         #PICS - 1
@next:
            txa
            inc
            cmp         pi_on
            beq         @stop
            lda         ps_state,x
            cmp         #PS_NEW
            beq         @stop
            cmp         #PS_KNOWN
            bne         @no
            ldy         #PLACES - 1                         ; (Shown, so it was to come)
:
            txa
            cmp         pl_src,y
            bne         :+
            lda         pl_hi,y
            beq         :+
            lda         pl_on,y
            bne         @stop
:
            dey
            bpl         :--
            bra         @no
@stop:
            inc         pc_n
            lda         #1
            sta         ps_can,x
            lda         #PW_STOPPED
            jsr         pic_lost
@no:
            dex
            bpl         @next
            lda         pc_n
            beq         @none
            jsr         unnote
            SAY         s_stopped
            clc
            rts
@none:
            sec
            rts

; ---- Colours

; hd_pal, and hd's, are the source pc_s's
pal_load:
            ldx         pc_s
            cpx         hd_of
            beq         @rts
            stx         hd_of
            lda         ps_depth,x
            sta         hd + 5
            lda         ps_last,x
            inc
            sta         hd + 10
            lda         ps_start,x
            sta         hd + 11
            jsr         pal_at
            ldy         #0
:
            lda         (q),y
            sta         hd_pal,y
            iny
            bne         :-
            inc         q + 1
:
            lda         (q),y
            sta         hd_pal + 256,y
            iny
            bne         :-
@rts:
            rts
; The colour of the pixel .A: c_lo, c_hi.  One the file has none for is the palette's as it was
colour_of:
            sta         ex_b
            ldx         hd + 5
            cpx         #3
            lda         hd + 11
            bcs         :+
            and         #$0F
:
            sta         ex_i
            sec
            lda         ex_b
            sbc         ex_i
            bcc         @was
            ldx         hd + 10
            beq         :+
            cmp         hd + 10
            bcs         @was
:
            asl
            tax
            bcs         :+
            lda         hd_pal,x
            ldy         hd_pal + 1,x
            bra         @have
:
            lda         hd_pal + 256,x
            ldy         hd_pal + 257,x
            bra         @have
@was:
            lda         ex_b
            ldx         hd + 5
            cpx         #3
            bcs         :+
            tax
            beq         :+                                  ; (0 is never moved by the palette offset)
            lda         hd + 11
            and         #$F0
            ora         ex_b
:
            asl
            tax
            bcs         :+
            lda         pal_was,x
            ldy         pal_was + 1,x
            bra         @have
:
            lda         pal_was + 256,x
            ldy         pal_was + 257,x
@have:
            sta         c_lo
            tya
            and         #$0F
            sta         c_hi
            rts
; .A: the entry c_lo, c_hi has, in this mode: one that's it, or a new one, or the nearest
pal_find:
            lda         vs_40
            bne         pal_find40
            LDR         p, lo80
            LDR         q, hi80
            lda         #4
            ldx         pn80
            bra         pal_find2
pal_find40:
            LDR         p, lo40
            LDR         q, hi40
            lda         #0
            ldx         pn40
pal_find2:
            sta         pf_max
            stx         pf_n
            ldy         #0
@next:
            lda         (p),y
            cmp         c_lo
            bne         :+
            lda         (q),y
            cmp         c_hi
            beq         @is
:
            iny
            cpy         pf_n
            bne         @next
            cpy         pf_max
            beq         @near
            lda         c_lo
            sta         (p),y
            lda         c_hi
            sta         (q),y
            tya
            inc
            ldx         pf_max                              ; (0: 256)
            bne         :+
            sta         pn40
            bra         :++
:
            sta         pn80
:
            inc         pal_dirty
@is:
            tya
            rts
@near:                                                      ; (Red counts twice, green three times)
            lda         #$FF
            sta         pf_best
            ldy         #0
@one:
            lda         (q),y
            sec
            sbc         c_hi
            jsr         @apart
            asl
            sta         ma
            lda         c_lo
            lsr
            lsr
            lsr
            lsr
            sta         mb
            lda         (p),y
            lsr
            lsr
            lsr
            lsr
            sec
            sbc         mb
            jsr         @apart
            sta         mb
            asl
            clc
            adc         mb
            adc         ma
            sta         ma
            lda         c_lo
            and         #$0F
            sta         mb
            lda         (p),y
            and         #$0F
            sec
            sbc         mb
            jsr         @apart
            clc
            adc         ma
            cmp         pf_best
            bcs         :+
            sta         pf_best
            sty         pf_at
:
            iny
            cpy         pf_n
            bne         @one
            lda         pf_at
            rts
@apart:
            bcs         :+
            eor         #$FF
            inc
:
            rts

; The new colours put in the palette
pal_put:
            lda         pal_dirty
            beq         @rts
            stz         pal_dirty
            lda         vs_40
            bne         @forty
            ldx         #1                                  ; 80 columns' three: 17-19
            ldy         #0
:
            lda         lo80,x
            sta         pbuf,y
            lda         hi80,x
            sta         pbuf + 1,y
            iny
            iny
            inx
            cpx         #4
            bcc         :-
            lda         #17
            ldx         #6
            ldy         #0
            bra         pal_write
@forty:
            lda         pn40
            cmp         #16
            beq         @rts
            LDR         p, pbuf
            ldx         #16
@next:
            lda         lo40,x
            sta         (p)
            lda         hi40,x
            ldy         #1
            sta         (p),y
            clc
            lda         p
            adc         #2
            sta         p
            bcc         :+
            inc         p + 1
:
            inx
            cpx         pn40
            bne         @next
            sec
            lda         p
            sbc         #<pbuf
            tax
            lda         p + 1
            sbc         #>pbuf
            tay
            lda         #16
            bra         pal_write
@rts:
            rts
; pbuf, .X/.Y bytes of it, in the palette from the entry .A on
pal_write:
            inc         pal_new
            bne         :+
            inc         pal_new
:
            stz         mb
            asl
            rol         mb
            sta         mb + 1
            stx         ma
            sty         ma + 1
            LDR         r0, s_pal
            lda         #O_WRITE
            jsr         OPEN
            bcs         @rts
            sta         st_fd
            lda         mb + 1
            sta         r0
            lda         mb
            sta         r0 + 1
            stz         r1
            stz         r1 + 1
            lda         st_fd
            ldx         #0
            jsr         SEEK
            LDR         r0, pbuf
            MOVR        r1, ma
            lda         st_fd
            jsr         WRITE
            lda         st_fd
            jmp         CLOSE
@rts:
            rts
; The entries from .A on black
pal_black:
            pha
            ldx         #0
:
            stz         pbuf,x
            stz         pbuf + 256,x
            inx
            bne         :-
            pla
            pha                                             ; (512 - 2 * .A bytes)
            eor         #$FF
            inc
            ldy         #0
            cmp         #0
            beq         :+
            asl
            tax
            bcc         :++
            iny
            bra         :++
:
            tax
            ldy         #2
:
            pla
            jmp         pal_write
; The palette as it was
pal_back:
            lda         pal_new
            beq         @rts
            ldx         #0
:
            lda         pal_was,x
            sta         pbuf,x
            lda         pal_was + 256,x
            sta         pbuf + 256,x
            inx
            bne         :-
            lda         #0
            tax
            ldy         #2
            jsr         pal_write
            stz         pal_new
            lda         #1
            sta         pal_dirty
@rts:
            rts

; ---- On the page

; What's been set up for the screen (vera_start); and before it's as it was (vera_end)
pics_begin:
            LDR         r0, s_pal
            lda         #O_READ
            jsr         OPEN
            bcs         @rts
            sta         hd_fd
            LDR         r0, pal_was
            LDR         r1, 512
            jsr         read_all
            lda         hd_fd
            jsr         CLOSE
            ldx         #0
            ldy         #0
:
            lda         pal_was,y
            sta         lo40,x
            lda         pal_was + 1,y
            sta         hi40,x
            iny
            iny
            inx
            cpx         #16
            bcc         :-
            lda         lo40
            sta         lo80
            lda         hi40
            sta         hi80
@rts:
            stz         vfd
            stz         vs_bm
            stz         b_src
            stz         b_pal
            stz         pi_on
            ldx         #PICS - 1
:
            stz         ps_state,x
            dex
            bpl         :-
            jmp         pics_clear
pics_end:
            lda         vfd
            beq         :+
            jsr         CLOSE
            stz         vfd
:
            jmp         pal_back

; Before the page is drawn (glyphs_draw, first): the bitmap, if there's a picture on it (the console's text is all to be drawn again then)
pics_ready:
            jsr         glyphs_draw
            lda         org_all
            bne         :+
            lda         vs_bm                               ; (Not behind another window's)
            beq         @rts
            stz         vs_bm
            jmp         mode_state
:
            lda         vs_bm
            bne         @rts
            lda         pl_any
            beq         @rts
            inc         vs_bm
            lda         #16                                 ; (What's in VRAM isn't to be seen)
            jsr         pal_black
            LDR         st_want, s_bm80
            lda         vs_40
            beq         :+
            LDR         st_want, s_bm40
:
            jsr         state_put
            jsr         bitmap_clear
            lda         #1
            sta         pal_dirty
            sta         pic_dirty
            bra         again_all
@rts:
            rts
; Nothing's known of the text on the screen
again_all:
            jsr         forget
            LDR         r0, s_clear
            jmp         tl_puts
; The mode, with no bitmap
mode_state:
            LDR         st_want, s_in40
            lda         vs_40
            bne         :+
            LDR         st_want, s_in80
:
            jmp         state_put
; All of it black, and nothing on it
bitmap_clear:
            LDR         r0, s_draw
            LDR         s, s_clearcmd
            jsr         word_to
            ldx         #63
:
            stz         cv_n,x
            dex
            bpl         :-
            rts
; The string at s to the file r0
word_to:
            lda         #O_WRITE
            jsr         OPEN
            bcs         @rts
            sta         st_fd
            ldy         #$FF
:
            iny
            lda         (s),y
            bne         :-
            sty         r1
            stz         r1 + 1
            MOVR        r0, s
            lda         st_fd
            jsr         WRITE
            lda         st_fd
            jmp         CLOSE
@rts:
            rts

; The page has been drawn: its pictures, if they aren't where they were
pics_draw:
            jsr         glyphs_drawn
            lda         vs_bm
            beq         @rts
            lda         pic_dirty
            bne         @all
            lda         top
            cmp         pd_top
            bne         @all
            lda         top + 1
            cmp         pd_top + 1
            bne         @all
@rts:
            rts
@all:
            stz         pic_dirty
            MOVR        pd_top, top
            ldx         #63                                 ; The rows they're to cover ...
:
            stz         cv_n + 64,x
            dex
            bpl         :-
            stz         dr_from
            stz         dr_from + 1
            ldy         #PLACES - 1
:
            lda         #64
            jsr         cover
            dey
            bpl         :-
            ldx         #0                                  ;   and those that aren't so now cleared
@line:
            lda         cv_n,x
            beq         @next
            cmp         #1
            bne         @clear
            cmp         cv_n + 64,x
            bne         @clear
            lda         cv_x0,x
            cmp         cv_x0 + 64,x
            bne         @clear
            lda         cv_x1,x
            cmp         cv_x1 + 64,x
            beq         @next
@clear:
            jsr         line_clear
@next:
            lda         cv_n + 64,x
            sta         cv_n,x
            lda         cv_x0 + 64,x
            sta         cv_x0,x
            lda         cv_x1 + 64,x
            sta         cv_x1,x
            inx
            cpx         #64
            bcc         @line
            ldy         #0
:
            stz         dr_from
            stz         dr_from + 1
            jsr         draw_place
            iny
            cpy         #PLACES
            bcc         :-
            rts
; More of the source pc_s has come, from its row pi_from on: that's drawn
pics_grown:
            lda         vs_bm
            beq         @rts
            lda         pic_dirty                           ; (They're all to be)
            bne         @rts
            jsr         pal_put
            ldy         #0
@next:
            lda         pl_src,y
            cmp         pc_s
            bne         :+
            MOVR        dr_from, pi_from
            lda         #0
            jsr         cover
            jsr         draw_place
:
            iny
            cpy         #PLACES
            bcc         @next
@rts:
            rts

; dr_y (.A/.X too): the place .Y's first row, from the window's.  C = 1: it isn't shown.  Keeps .Y
place_y:
            lda         pl_hi,y
            beq         @no
            lda         pl_on,y
            beq         @no
            lda         pl_src,y
            cmp         #PICS
            bcs         @no
            sec
            lda         pl_rlo,y
            sbc         top
            sta         dr_y
            lda         pl_rhi,y
            sbc         top + 1
            sta         dr_y + 1
            beq         :+
            cmp         #$FF
            bne         @no
            lda         dr_y
            bpl         @no
:
            clc
            rts
@no:
            sec
            rts
; The window's rows that what has come of the place .Y covers, from its row of dots dr_from on: in cv_* from .A on.  Keeps .Y
cover:
            sta         ex_o
            jsr         place_y
            bcc         * + 5
            jmp         @rts
            ldx         pl_src,y
            lda         ps_gotlo,x                          ; Its rows of cells, and is the last one's only part of one?
            sta         ma
            and         #7
            sta         ex_b
            lda         ps_gothi,x
            sta         ma + 1
            ora         ma
            bne         * + 5
            jmp         @rts
            sec
            lda         ma
            sbc         #1
            sta         ma
            lda         ma + 1
            sbc         #0
            lsr
            ror         ma
            lsr
            ror         ma
            lsr
            ror         ma
            inc         ma
            clc
            lda         pl_x,y
            adc         ps_cols,x
            sta         mb
            lda         ps_wlo,x                            ; (Its last column only part of one?)
            and         #7
            sta         ex_w
            lda         dr_from                             ; From this one
            sta         ex_i
            lda         dr_from + 1
            lsr
            ror         ex_i
            lsr
            ror         ex_i
            lsr
            ror         ex_i
@row:
            lda         ex_i
            cmp         ma
            bcs         @rts
            clc
            adc         dr_y
            tax
            lda         dr_y + 1
            adc         #0
            bne         @next
            cpx         height
            bcs         @next
            txa
            ora         ex_o
            tax
            lda         cv_n,x
            bne         @more
            inc         cv_n,x
            lda         pl_x,y
            sta         cv_x0,x
            lda         mb
            sta         cv_x1,x
            lda         ex_w
            bne         @part
            lda         ex_b                                ; (So that what's below its last row of dots is cleared, one day)
            beq         @next
            lda         ex_i
            inc
            cmp         ma
            bne         @next
@part:
            inc         cv_n,x
            bra         @next
@more:
            lda         cv_x0,x
            cmp         pl_x,y
            bne         :+
            lda         ex_i                                ; (The same one's, from before)
            beq         :+
            lda         ex_o
            beq         @next
:
            lda         #2
            sta         cv_n,x
@next:
            inc         ex_i
            bra         @row
@rts:
            rts

; The window's row .X black, all of it.  Keeps .X
line_clear:
            phx
            txa
            clc
            adc         #3                                  ; (The screen's: its bar, the header, the page's SURF)
            stz         ma + 1
            asl
            asl
            asl
            rol         ma + 1
            sta         ma
            lda         #0
            jsr         vram_at
            ldx         #0
:
            stz         pbuf,x
            stz         pbuf + 256,x
            stz         pbuf + 512,x
            stz         pbuf + 768,x
            stz         pbuf + 1024,x
            inx
            bne         :-
            ldy         #1                                  ; (8 rows of dots: 1280 bytes, or 2560)
            lda         vs_40
            beq         :+
            iny
:
            phy
            LDR         r0, pbuf
            LDR         r1, 1280
            jsr         vram_write
            ply
            dey
            bne         :-
            plx
            rts
; va: the row of dots ma, the column of cells .A
vram_at:
            pha
            ldx         #160                                ; (160 bytes a row, or 320)
            stx         mb
            stz         mb + 1
            lda         vs_40
            beq         :+
            asl         mb
            rol         mb + 1
:
            MOVR        dr_stride, mb
            jsr         mul
            pla
            asl                                             ; (A cell's 2 bytes, or 8)
            ldx         vs_40
            stx         mb
            stz         mb + 1
            beq         :+
            stz         mb
            asl
            rol         mb + 1
            asl
            rol         mb + 1
:
            clc
            adc         mr
            sta         va
            lda         mr + 1
            adc         mb + 1
            sta         va + 1
            lda         mr + 2
            adc         #0
            sta         va + 2
            stz         va_is
            rts
; r1 bytes at r0 in VRAM at va, and va past them
vram_write:
            MOVR        ma, r0
            MOVR        mb, r1
            lda         vfd
            bne         :+
            LDR         r0, s_vram
            lda         #O_WRITE
            jsr         OPEN
            bcs         @rts
            sta         vfd
            stz         va_is
:
            lda         va_is
            bne         :+
            MOVR        r0, va
            lda         va + 2
            sta         r1
            stz         r1 + 1
            lda         vfd
            ldx         #0
            jsr         SEEK
            inc         va_is
:
            MOVR        r0, ma
            MOVR        r1, mb
            lda         vfd
            jsr         WRITE
            clc
            lda         va
            adc         mb
            sta         va
            lda         va + 1
            adc         mb + 1
            sta         va + 1
            bcc         @rts
            inc         va + 2
@rts:
            rts

; The place .Y's picture, what's in the window of it, from its row of dots dr_from on.  Keeps .Y
draw_place:
            phy
            jsr         place_y
            bcc         * + 5
            jmp         @none
            ldx         pl_src,y
            stx         pc_s
            sty         pc_l
            lda         ps_gotlo,x
            ora         ps_gothi,x
            bne         * + 5
            jmp         @none
            lda         dr_y + 1                            ; The first row that's in the window
            bpl         @below
            sec
            lda         #0
            sbc         dr_y
            cmp         ps_rows,x
            bcc         * + 5
            jmp         @none
            stz         ma + 1
            asl
            rol         ma + 1
            asl
            rol         ma + 1
            asl
            rol         ma + 1
            cmp         dr_from
            tay
            lda         ma + 1
            sbc         dr_from + 1
            bcc         @below
            sty         dr_from
            lda         ma + 1
            sta         dr_from + 1
@below:
            clc                                             ; Its row on the screen: (dr_y + 3) * 8 + dr_from
            lda         dr_y
            adc         #3
            sta         ma
            lda         dr_y + 1
            adc         #0
            sta         ma + 1
            asl         ma
            rol         ma + 1
            asl         ma
            rol         ma + 1
            asl         ma
            rol         ma + 1
            clc
            lda         ma
            adc         dr_from
            sta         ma
            lda         ma + 1
            adc         dr_from + 1
            sta         ma + 1
            stz         mb + 1                              ; How many rows: to the window's end, (height + 3) * 8 ...
            lda         height
            clc
            adc         #3
            asl
            rol         mb + 1
            asl
            rol         mb + 1
            asl
            rol         mb + 1
            sec
            sbc         ma
            sta         dr_n
            lda         mb + 1
            sbc         ma + 1
            sta         dr_n + 1
            bcc         @none
            ora         dr_n
            beq         @none
            sec                                             ;   or as many as have come
            lda         ps_gotlo,x
            sbc         dr_from
            tay
            lda         ps_gothi,x
            sbc         dr_from + 1
            bcc         @none
            sta         mb + 1
            cpy         dr_n
            sbc         dr_n + 1
            bcs         :+
            sty         dr_n
            lda         mb + 1
            sta         dr_n + 1
:
            lda         dr_n
            ora         dr_n + 1
            bne         @some
@none:
            ply
            rts
@some:
            ldy         pc_l
            lda         pl_x,y
            jsr         vram_at
            ldx         pc_s
            lda         ps_depth,x                          ; Its colours
            cmp         #3
            beq         :+
            jsr         map_make
:
            jsr         pal_put
            ldx         pc_s                                ; Where the row's bytes are
            lda         ps_bank,x
            sta         dr_bank
            MOVR        ma, dr_from
@bank:
            sec
            lda         ma
            sbc         ps_per,x
            tay
            lda         ma + 1
            sbc         #0
            bcc         :+
            sta         ma + 1
            sty         ma
            inc         dr_bank
            bra         @bank
:
            lda         ma
            sta         dr_i
            stz         ma + 1
            lda         ps_rowlo,x
            sta         mb
            lda         ps_rowhi,x
            sta         mb + 1
            jsr         mul
            lda         mr
            sta         pz
            lda         mr + 1
            ora         #$80
            sta         pz + 1
            ldx         pc_s
            lda         ps_depth,x
            cmp         #3
            bne         * + 5
            jmp         direct_rows
            ; ---- Made rows of the bitmap's in pbuf, and as many at once as there's room for if they're as wide as it is
            stz         dr_fill
            stz         dr_fill + 1
@row:
            lda         dr_bank
            sta         $00
            clc
            lda         #<pbuf
            adc         dr_fill
            sta         pw
            lda         #>pbuf
            adc         dr_fill + 1
            sta         pw + 1
            jsr         row_made
            jsr         row_next
            php
            clc                                             ; (dr_out: its bytes)
            lda         dr_fill
            adc         dr_out
            sta         dr_fill
            lda         dr_fill + 1
            adc         dr_out + 1
            sta         dr_fill + 1
            plp
            beq         @put                                ; (The last)
            lda         dr_out
            cmp         dr_stride
            bne         @put
            lda         dr_out + 1
            cmp         dr_stride + 1
            bne         @put
            lda         dr_fill + 1
            cmp         #>1024
            bcc         @row
@put:
            php
            jsr         @out
            plp
            lda         dr_n
            ora         dr_n + 1
            bne         @row
            ply
            rts
@out:
            LDR         r0, pbuf
            MOVR        r1, dr_fill
            stz         dr_fill
            stz         dr_fill + 1
; They're written, and va's where the next row starts
rows_put:
            jsr         vram_write
            lda         dr_out
            cmp         dr_stride
            bne         :+
            lda         dr_out + 1
            cmp         dr_stride + 1
            beq         @rts
:
            sec                                             ; (On to the next: a row less what was written)
            lda         dr_stride
            sbc         dr_out
            tay
            lda         dr_stride + 1
            sbc         dr_out + 1
            tax
            clc
            tya
            adc         va
            sta         va
            txa
            adc         va + 1
            sta         va + 1
            bcc         :+
            inc         va + 2
:
            stz         va_is
@rts:
            rts
; ---- 8 bits a pixel, as the bitmap has them: straight from the bank
direct_rows:
            lda         ps_rowlo,x
            sta         dr_out
            lda         ps_rowhi,x
            sta         dr_out + 1
@row:
            lda         dr_bank
            sta         $00
            MOVR        r0, pz
            stz         r1
            stz         r1 + 1
@more:
            clc
            lda         r1
            adc         dr_out
            sta         r1
            lda         r1 + 1
            adc         dr_out + 1
            sta         r1 + 1
            jsr         row_next
            beq         @put
            lda         dr_i                                ; (Another bank's now)
            beq         @put
            lda         dr_out
            cmp         dr_stride
            bne         @put
            lda         dr_out + 1
            cmp         dr_stride + 1
            beq         @more
@put:
            jsr         rows_put
            lda         dr_n
            ora         dr_n + 1
            bne         @row
            ply
            rts
; The next of the source pc_s's rows: pz, dr_bank, dr_i (its number in the bank).  Z = 1: there are no more of the dr_n
row_next:
            ldx         pc_s
            clc
            lda         pz
            adc         ps_rowlo,x
            sta         pz
            lda         pz + 1
            adc         ps_rowhi,x
            sta         pz + 1
            inc         dr_i
            lda         dr_i
            cmp         ps_per,x
            bcc         :+
            stz         dr_i
            inc         dr_bank
            LDR         pz, $8000
:
            lda         dr_n
            bne         :+
            dec         dr_n + 1
:
            dec         dr_n
            lda         dr_n
            ora         dr_n + 1
            rts

; ---- A row of 1, 2 or 4 bits a pixel as the bitmap has them: from pz (its bank in place) to pw.  dr_out: its bytes there
row_made:
            ldx         pc_s
            lda         ps_rowlo,x
            sta         dr_k
            sta         dr_out
            stz         dr_out + 1
            lda         ps_depth,x
            ldx         vs_40
            bne         @forty
            lsr
            bcs         @two
            asl         dr_out                              ; 80 columns, 1 bit: a byte is two
            stz         ex_i
            stz         ex_o
@one1:
            ldy         ex_i
            lda         (pz),y
            sta         ex_b
            lsr
            lsr
            lsr
            lsr
            tax
            lda         t16,x
            ldy         ex_o
            sta         (pw),y
            iny
            lda         ex_b
            and         #$0F
            tax
            lda         t16,x
            sta         (pw),y
            iny
            sty         ex_o
            inc         ex_i
            dec         dr_k
            bne         @one1
            rts
@two:
            ldy         #0                                  ;   2 bits: each its own
:
            lda         (pz),y
            tax
            lda         t256,x
            sta         (pw),y
            iny
            cpy         dr_k
            bne         :-
            rts
@forty:                                                     ; 40: a byte a pixel
            pha
            MOVR        ma, pw
            stz         ex_i
            plx
            beq         @bits
            dex
            beq         @pairs
@four:
            asl         dr_out
            rol         dr_out + 1
@four1:
            ldy         ex_i
            lda         (pz),y
            sta         ex_b
            lsr
            lsr
            lsr
            lsr
            tax
            lda         m16,x
            sta         (pw)
            lda         ex_b
            and         #$0F
            tax
            lda         m16,x
            ldy         #1
            sta         (pw),y
            lda         #2
            jsr         @on
            bne         @four1
            rts
@pairs:
            ldx         #2
            jsr         @wider
@pairs1:
            ldy         ex_i
            lda         (pz),y
            sta         ex_b
            ldy         #0
:
            lda         #0
            asl         ex_b
            rol
            asl         ex_b
            rol
            tax
            lda         m16,x
            sta         (pw),y
            iny
            cpy         #4
            bcc         :-
            tya
            jsr         @on
            bne         @pairs1
            rts
@bits:
            ldx         #3
            jsr         @wider
@bits1:
            ldy         ex_i
            lda         (pz),y
            sta         ex_b
            ldy         #0
:
            ldx         #0
            asl         ex_b
            bcc         :+
            inx
:
            lda         m16,x
            sta         (pw),y
            iny
            cpy         #8
            bcc         :--
            tya
            jsr         @on
            bne         @bits1
            rts
@wider:
            asl         dr_out
            rol         dr_out + 1
            dex
            bne         @wider
            rts
@on:
            clc
            adc         pw
            sta         pw
            bcc         :+
            inc         pw + 1
:
            inc         ex_i
            dec         dr_k
            rts

; m16, and in 80 columns t16 or t256: the source pc_s's pixels' entries, 4 bits a pixel at most
map_make:
            lda         pc_s
            inc
            cmp         map_of
            bne         :+
            rts
:
            sta         map_of
            jsr         pal_load
            ldx         hd + 5
            lda         @many,x
            sta         pf_best
            lda         #0
@pixel:
            pha
            jsr         colour_of
            lda         pf_best
            pha
            jsr         pal_find
            tay
            pla
            sta         pf_best
            pla
            tax
            tya
            sta         m16,x
            inx
            txa
            cmp         pf_best
            bcc         @pixel
            lda         vs_40
            beq         * + 5
            jmp         @rts
            ldx         #0                                  ; Four bits: four pixels, or two
@nibble:
            stx         ex_b
            stz         ma
            ldy         hd + 5
            bne         @twos
            asl         ex_b
            asl         ex_b
            asl         ex_b
            asl         ex_b
            ldy         #4
:
            asl         ex_b
            lda         m16
            bcc         :+
            lda         m16 + 1
:
            asl         ma
            asl         ma
            ora         ma
            sta         ma
            dey
            bne         :--
            bra         @made
@twos:
            txa
            lsr
            lsr
            tay
            lda         m16,y
            asl
            asl
            sta         ma
            txa
            and         #3
            tay
            lda         m16,y
            ora         ma
            sta         ma
@made:
            lda         ma
            sta         t16,x
            inx
            cpx         #16
            bcc         @nibble
            lda         hd + 5
            beq         @rts
            ldx         #0                                  ; A byte: two of those
:
            txa
            lsr
            lsr
            lsr
            lsr
            tay
            lda         t16,y
            asl
            asl
            asl
            asl
            sta         ma
            txa
            and         #$0F
            tay
            lda         t16,y
            ora         ma
            sta         t256,x
            inx
            bne         :-
@rts:
            rts
.segment "RODATA2"
@many:      .byte       2, 4, 16, 0
.segment "CODE2"

; ---- What's under a cell, and what's chosen

; The page's row ca_row, the column mk_c: C = 0: a picture's there: at_act, at_id
pic_at:
            ldy         #PLACES - 1
@next:
            lda         pl_hi,y
            beq         @no
            lda         pl_on,y
            beq         @no
            ldx         pl_src,y
            cpx         #PICS
            bcs         @no
            sec
            lda         ca_row
            sbc         pl_rlo,y
            sta         ma
            lda         ca_row + 1
            sbc         pl_rhi,y
            bne         @no
            lda         ma
            cmp         ps_rows,x
            bcs         @no
            sec
            lda         mk_c
            sbc         pl_x,y
            bcc         @no
            cmp         ps_cols,x
            bcs         @no
            lda         pl_alo,y
            sta         at_act
            lda         pl_ahi,y
            sta         at_act + 1
            lda         pl_lo,y
            sta         at_id
            lda         pl_hi,y
            tax
            sta         at_id + 1
            lda         at_id
            ldy         #IR_ANON
            jsr         rec_at
            beq         :+
            stz         at_id
            stz         at_id + 1
:
            clc
            rts
@no:
            dey
            bpl         @next
            sec
            rts
; The page's row row: is a picture that's what's chosen on it?  C = 0: .A = its first column
pic_chosen:
            lda         IDML_CHOSEN + 1
            beq         @none
            ldy         #PLACES - 1
@next:
            lda         pl_hi,y
            beq         @no
            lda         pl_on,y
            beq         @no
            lda         pl_ahi,y
            cmp         IDML_CHOSEN + 1
            bne         @no
            lda         pl_alo,y
            cmp         IDML_CHOSEN
            bne         @no
            ldx         pl_src,y
            cpx         #PICS
            bcs         @no
            sec
            lda         row
            sbc         pl_rlo,y
            sta         ma
            lda         row + 1
            sbc         pl_rhi,y
            bne         @no
            lda         ma
            cmp         ps_rows,x
            bcs         @no
            lda         pl_x,y
            clc
            rts
@no:
            dey
            bpl         @next
@none:
            sec
            rts

; ---- What the page's code is told, if it asks for that: each picture come, or why it can't be shown

pic_tell:
            lda         tl_look
            bne         * + 5
            jmp         @rts
            lda         fresh                               ; (The records' things aren't known)
            cmp         #2
            bcs         @rts
            jsr         room
            bcs         @rts
            stz         tl_look
            lda         #8                                  ; (At once: the queue has room for those)
            sta         tl_n
            ldx         #0
@next:
            stx         pc_l
            lda         pl_hi,x
            beq         @no
            lda         pl_told,x
            bne         @no
            ldy         pl_src,x
            cpy         #NOWHERE
            beq         @no
            lda         #PW_MANY
            sta         ex_b
            cpy         #PICS
            bcs         @failed
            lda         ps_why,y
            sta         ex_b
            lda         ps_state,y
            cmp         #PS_FAIL
            beq         @failed
            cmp         #PS_WHOLE
            bne         @no
            lda         #EV_LOADED
            jsr         @wanted
            bcs         @no
            QS          s_loaded
            bra         @told
@failed:
            lda         #EV_FAILED
            jsr         @wanted
            bcs         @no
            QS          s_failed
            lda         ex_b
            jsr         why_text
            ldx         r0
            ldy         r0 + 1
            jsr         qlatin
@told:
            jsr         qend
            dec         tl_n
            bne         @no
            inc         tl_look                             ; (The rest once they've gone)
            rts
@no:
            ldx         pc_l
            inx
            cpx         #PLACES
            bcc         @next
@rts:
            rts
@wanted:                                                    ; Is the event .A of the place .X?  C = 0: its call is begun
            jsr         wants_hi
            bcs         @rts
            ldx         pc_l
            inc         pl_told,x
            lda         rec
            pha
            lda         rec + 1
            pha
            lda         pl_lo,x
            sta         rec
            lda         pl_hi,x
            sta         rec + 1
            jsr         field_id
            pla
            sta         rec + 1
            pla
            sta         rec
            bcs         @rts
            QS          s_event1
            lda         pgn
            jsr         qnum
            jsr         qspace
            jsr         qid
            clc
            rts
; r0: the text of why .A
why_text:
            cmp         #$80
            bcs         :+
            pha
            LDR         r0, xbuf
            pla
            jsr         ERRSTR
            LDR         r0, xbuf
            rts
:
            asl
            tax
            lda         why_texts,x
            sta         r0
            lda         why_texts + 1,x
            sta         r0 + 1
            rts

; ---- A picture alone

; new's, its file nfd: till a key's pressed, or a button.  C = 1: it can't be shown, and that's said
pic_alone:
            lda         nfd
            sta         hd_fd
            jsr         pic_head
            bcc         @good
            pha
            lda         hd_fd
            jsr         CLOSE
            pla
@why:
            cmp         #E_INTR
            bne         :+
            jsr         unnote
            SAY         s_stopped
            sec
            rts
:
            pha
            jsr         say_new
            LDR         r0, new
            jsr         say_add
            LDR         r0, s_colon
            jsr         say_add
            pla
            jsr         why_text
            jsr         say_add
            jsr         say_end
            sec
            rts
@good:
            MOVR        r0, hd + 12
            stz         r1
            stz         r1 + 1
            lda         hd_fd
            ldx         #0
            jsr         SEEK
            LDR         st_want, s_ptroff                   ; ---- The screen: no pointer and no text; black, then its bitmap and colours
            jsr         ptr_put
            LDR         st_file, s_vidctl
            LDR         st_want, s_textoff
            LDR         st_word, s_wtext
            jsr         word_put
            lda         #0
            jsr         pal_black
            jsr         @named
            LDR         r0, s_vidctl
            LDR         s, s_alone
            jsr         word_to
            stz         vs_bm
            jsr         bitmap_clear
            jsr         @colours
            lda         #0
            tax
            ldy         #2
            jsr         pal_write
            jsr         @where                              ; ---- Its rows
@row:
            jsr         alone_key
            bcc         * + 5
            jmp         @over
            MOVR        dr_out, hd_row
            lda         hd_row                              ; (As wide as the bitmap: several at once)
            cmp         dr_stride
            bne         @one
            lda         hd_row + 1
            cmp         dr_stride + 1
            bne         @one
            LDR         dr_out, PIC_CHUNK
            lda         al_left + 2
            bne         @one
            lda         al_left
            cmp         dr_out
            lda         al_left + 1
            sbc         dr_out + 1
            bcs         @one
            lda         al_left
            sta         dr_out
            lda         al_left + 1
            sta         dr_out + 1
@one:
            LDR         r0, pbuf
            MOVR        r1, dr_out
            jsr         read_all
            bcc         :+
            sta         ex_b
            jsr         @back
            lda         ex_b
            jmp         @why
:
            LDR         r0, pbuf
            MOVR        r1, dr_out
            jsr         vram_write
            sec
            lda         al_left
            sbc         dr_out
            sta         al_left
            lda         al_left + 1
            sbc         dr_out + 1
            sta         al_left + 1
            bcs         :+
            dec         al_left + 2
:
            lda         al_left
            ora         al_left + 1
            ora         al_left + 2
            beq         @wait
            lda         hd_row
            cmp         dr_stride
            bne         :+
            lda         hd_row + 1
            cmp         dr_stride + 1
            bne         * + 5
            jmp         @row
:
            clc                                             ; (To the next row: va + the bitmap's row less this one's)
            lda         va
            adc         dr_stride
            tax
            lda         va + 1
            adc         dr_stride + 1
            tay
            bcc         :+
            inc         va + 2
:
            sec
            txa
            sbc         hd_row
            sta         va
            tya
            sbc         hd_row + 1
            sta         va + 1
            bcs         :+
            dec         va + 2
:
            stz         va_is
            jmp         @row
@wait:
            lda         #0                                  ; ---- Till there's a key
            tax
            jsr         code_wait
            jsr         alone_key
            bcs         @over
            jsr         code_pump
            bcs         @wait
            lda         #$FF
            tax
            jsr         code_wait
            bra         @wait
@over:
            jsr         @back
            clc
            rts
@back:                                                      ; ---- The page's screen again
            lda         hd_fd
            jsr         CLOSE
            lda         #NOWHERE
            sta         hd_of
            jsr         pal_back
            jsr         mode_state
            LDR         st_want, s_ptron
            jsr         ptr_put
            inc         pic_dirty
            jsr         again_all
            jmp         tl_flush
@named:                                                     ; s_alone: "bitmap W D P"
            ldx         #0
            lda         hd + 5
            cmp         #2
            bcc         :+
            ldx         #3
:
            ldy         #0
:
            lda         @sizes,x
            sta         s_alone + 7,y
            inx
            iny
            cpy         #3
            bcc         :-
            lda         hd + 4
            ora         #'0'
            sta         s_alone + 11
            lda         hd + 11                             ; (The palette's sixteens; 8 bits a pixel have none)
            lsr
            lsr
            lsr
            lsr
            ldx         hd + 5
            cpx         #3
            bcc         :+
            lda         #0
:
            ldx         #'0'
            cmp         #10
            bcc         :+
            inx
            sbc         #10
:
            ora         #'0'
            sta         s_alone0 + 1
            stx         s_alone0
            rts
@colours:                                                   ; pbuf: the palette as it was, with its colours
            ldx         #0
:
            lda         pal_was,x
            sta         pbuf,x
            lda         pal_was + 256,x
            sta         pbuf + 256,x
            inx
            bne         :-
            stz         ma
            LDR         p, hd_pal
            lda         hd + 11
            asl
            sta         q
            lda         #0
            rol
            adc         #>pbuf
            sta         q + 1
            clc
            lda         q
            adc         #<pbuf
            sta         q
            bcc         :+
            inc         q + 1
:
            ldx         hd + 10
@colour:
            ldy         #0
            lda         (p),y
            sta         (q),y
            iny
            lda         (p),y
            and         #$0F
            sta         (q),y
            clc
            lda         p
            adc         #2
            sta         p
            bcc         :+
            inc         p + 1
:
            clc
            lda         q
            adc         #2
            sta         q
            bcc         :+
            inc         q + 1
:
            dex
            bne         @colour
            lda         hd + 5                              ; (Its pixel 0 is the entry 0, whatever the palette offset)
            cmp         #3
            bcs         :+
            lda         hd + 11
            and         #$0F
            bne         :+
            lda         hd_pal
            sta         pbuf
            lda         hd_pal + 1
            and         #$0F
            sta         pbuf + 1
:
            rts
@where:                                                     ; In the middle: va, dr_stride, and al_left (what's to come; none is, with
            ldx         hd + 5                              ;   this shown: pic_alone's put it off)
            lda         @strides,x
            sta         dr_stride
            stz         dr_stride + 1
            cpx         #3
            bne         :+
            inc         dr_stride + 1
:
            ldy         #0
            cpx         #2
            bcc         :+
            ldy         #2
:
            sec
            lda         @tall,y
            sbc         hd + 8
            sta         ma
            lda         @tall + 1,y
            sbc         hd + 9
            lsr
            sta         ma + 1
            ror         ma
            MOVR        mb, dr_stride
            jsr         mul
            sec
            lda         dr_stride
            sbc         hd_row
            tax
            lda         dr_stride + 1
            sbc         hd_row + 1
            lsr
            tay
            txa
            ror
            clc
            adc         mr
            sta         va
            tya
            adc         mr + 1
            sta         va + 1
            lda         mr + 2
            adc         #0
            sta         va + 2
            stz         va_is
            MOVR        ma, hd_row
            MOVR        mb, hd + 8
            jsr         mul
            MOVR        al_left, mr
            lda         mr + 2
            sta         al_left + 2
            rts
.segment "RODATA2"
@sizes:     .byte       "640320"
@strides:   .byte       80, 160, 160, <320
@tall:      .word       480, 240
.segment "CODE2"
; Has a key been pressed, or a button, or Ctrl-C?  C = 1: yes, and that's all it does
alone_key:
            lda         noted
            beq         @key
            jsr         unnote
            sec
            rts
@key:
            LDR         r0, key
            LDR         r1, 1
            lda         kfd
            jsr         READ_NOW
            bcs         @no
            cmp         #0
            beq         @yes
            lda         key
            cmp         #KEY_RESIZE                         ; (The console's, as the mode's another)
            beq         @key
            cmp         #ESC                                ; A report of the mouse's, whole: not of a button let go
            bne         @yes
            jsr         more
            bcs         @yes
            cmp         #'['
            bne         @yes
            jsr         more
            bcs         @yes
            cmp         #'<'
            bne         @yes
:
            jsr         more
            bcs         @no
            cmp         #'@'
            bcc         :-
            cmp         #'m'
            beq         @key
@yes:
            sec
            rts
@no:
            clc
            rts
