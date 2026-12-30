; ****************************************************************************
; vera.s - HyForth's words for the Vera X claimed (/lib/forth/vera.fl: lib vera): the chip a program's own while it
; holds the claim (vid's ctl: claim, release; docs/04-drivers/video.md, "Claiming the chip"), its registers written
; directly, quick: C's vera_claim, vera_release and vera_wait_frame, and the X16's way to VRAM, by the data ports.
;   vera-claim ( flag -- ) claims it (true: claim all, every byte of VRAM), ctl kept open; vera-release ( -- ) gives
; it back (the program's end does too).  Port 0's address: vera-addr ( addr bank stride -- ) (a 17-bit address, its
; 16 bits and bit 16; the stride in bytes, the VERA's: 0, 1, 2, 4 ... 512, 40, 80, 160, 320, 640, negative to step
; down), port 1's vera-addr1; vera! ( c -- ), vera@ ( -- c ) port 0's data, vera1! and vera1@ port 1's; vera-write (
; c-addr u -- ) u bytes to port 0, vera-read ( c-addr u -- ) from it, vera-fill ( c u -- ) u of c; vera-reg! ( c reg
; -- ), vera-reg@ ( reg -- c ) any register (0-31, hw.inc's VERA_BASE + reg); vera-tile! ( u x y layer -- ) a tile of
; a layer's map (the cell's two bytes: u's low its tile, u's high its attributes; the map's address and width the
; layer's registers'), vera-tile@ ( x y layer -- u ); vera-sprite! ( n c-addr -- ) sprite n's 8 bytes, vera-sprite-at
; ( n x y -- ), vera-sprite-off ( n -- ) (lib video's stacks); vera-palette! ( index rgb -- ) ($RGB); vera-psg (
; c-addr n -- ) n PSG register/value pairs (the registers 0-63, written in VRAM: claim the PSG's channels from the
; sound driver first, snd-claim-psg, or it writes them too); vera-wait-frame ( -- ) the next frame (vid's frame,
; which counts them while it's claimed).
;   They keep CTRL's DCSEL as it is and leave ADDRSEL 0; the words that name a place in VRAM (vera-tile!, the
; sprites', the palette's, vera-psg) leave port 0's address past it.  Those that set an address or a register THROW
; the system's E_PERM (not allowed) unless the chip's claimed (vera-claim's).  The driver leaves the chip alone while
; it's claimed (its interrupt reads ISR and counts frames; the console's window is painted again at the release; the
; PSG's writes the sound driver makes wait for the release).  An error that comes to the prompt leaves the chip
; claimed: vera-release, typed, gives it back.

.include "forthlib.inc"

.bss
ctl_fd:     .res        1                                   ; /dev/vid/ctl's fd ($FF: not open): the claim ...
frame_fd:   .res        1                                   ;   and /dev/vid/frame's
claimed:    .res        1                                   ; <> 0: the chip's this program's
vbuf:       .res        16                                  ; (A frame's count read)
.code

; Its start: nothing open, nothing claimed
lib_init:
            lda         #$FF
            sta         ctl_fd
            sta         frame_fd
            stz         claimed
            rts

; ---- The claim

            HEADER      "vera-claim", 0
veraclaim:                                                  ; ( flag -- ): the chip this program's (true: all of
            lda         dlo,x                               ;   VRAM too)
            ora         dhi,x
            inx
            ldy         #S_CLAIM_LEN
            cmp         #0
            beq         :+
            ldy         #S_CLAIMALL_LEN
:
            phy
            jsr         ctl_open
            ply
            LDR         r0, s_claim
            jsr         ctl_write
            lda         #1
            sta         claimed
            rts

            HEADER      "vera-release", 0
verarelease:                                                ; ( -- ): the chip given back (not claimed: nothing)
            lda         ctl_fd
            cmp         #$FF
            beq         @done
            LDR         r0, s_release
            ldy         #S_RELEASE_LEN
            jsr         ctl_write
            stz         claimed
            lda         ctl_fd
            stx         xsave
            jsr         CLOSE
            ldx         xsave
            lda         #$FF
            sta         ctl_fd
@done:
            rts

            HEADER      "vera-wait-frame", 0
verawaitframe:                                              ; ( -- ): the next frame (59.5 a second)
            lda         frame_fd
            cmp         #$FF
            bne         :+
            LDR         w, s_frame
            lda         #O_READ
            jsr         dev_open
            sta         frame_fd
:
            LDR         r0, vbuf
            LDR         r1, 16
            lda         frame_fd
            stx         xsave
            jsr         READ
            ldx         xsave
            bcc         :+
            LDR         w, s_frame
            jmp         dev_fail
:
            rts

; ctl open (O_WRITE), if it isn't
ctl_open:
            lda         ctl_fd
            cmp         #$FF
            bne         :+
            LDR         w, s_ctl
            lda         #O_WRITE
            jsr         dev_open
            sta         ctl_fd
:
            rts

; .Y bytes at r0 written to ctl (one write: a command)
ctl_write:
            sty         r1
            stz         r1 + 1
            lda         ctl_fd
            stx         xsave
            jsr         WRITE
            ldx         xsave
            bcc         :+
            LDR         w, s_ctl
            jmp         dev_fail
:
            rts

; The device file w (zero-terminated) opened, .A the mode: its fd.  A failure: THROW
dev_open:
            pha
            lda         w
            sta         r0
            lda         w + 1
            sta         r0 + 1
            pla
            stx         xsave
            jsr         OPEN
            ldx         xsave
            bcc         :+
            jmp         dev_fail
:
            rts

; THROW the system's error .A, named by the file w (zero-terminated)
dev_fail:
            pha
            lda         w
            sta         throw_name
            lda         w + 1
            sta         throw_name + 1
            ldy         #0
:
            lda         (w),y
            beq         :+
            iny
            bra         :-
:
            sty         throw_nlen
            lda         #1
            sta         throw_named
            pla
            jmp         throw_os

s_ctl:      .byte       "/dev/vid/ctl", 0
s_frame:    .byte       "/dev/vid/frame", 0
s_claim:    .byte       "claim all"
S_CLAIM_LEN = 5
S_CLAIMALL_LEN = 9
s_release:  .byte       "release"
S_RELEASE_LEN = * - s_release

; THROW E_PERM unless the chip's claimed.  Keeps .X, .Y
need_claim:
            lda         claimed
            beq         :+
            rts
:
            lda         #E_PERM
            jmp         throw_os

; ---- The data ports

            HEADER      "vera-addr", 0
veraaddr:                                                   ; ( addr bank stride -- ): port 0's address and its step
            lda         #0
            bra         set_addr

            HEADER      "vera-addr1", 0
veraaddr1:                                                  ; ( addr bank stride -- ): port 1's
            lda         #VERA_CTRL_ADDRSEL
; ( addr bank stride -- ) port .A's address (0, VERA_CTRL_ADDRSEL), then ADDRSEL 0 again
set_addr:
            sta         tmp2
            jsr         need_claim
            lda         dhi,x                               ; The stride: DECR if it's negative, then the VERA's
            sta         tmp + 1                             ;   increment (its index in strides)
            lda         dlo,x
            sta         tmp
            stz         tmp2 + 1
            lda         tmp + 1
            bpl         :+
            lda         #8
            sta         tmp2 + 1
            sec
            lda         #0
            sbc         tmp
            sta         tmp
            lda         #0
            sbc         tmp + 1
            sta         tmp + 1
:
            ldy         #0
@find:
            lda         strides,y
            cmp         tmp
            bne         :+
            lda         strides + 1,y
            cmp         tmp + 1
            beq         @found
:
            iny
            iny
            cpy         #32
            bne         @find
            lda         #<-24                               ; (Not one of the VERA's: invalid numeric argument)
            jmp         throw_a
@found:
            tya                                             ; ADDR_H: the increment (bits 7-4), DECR, bit 16
            asl
            asl
            asl
            ora         tmp2 + 1
            sta         tmp + 1
            lda         dlo + 1,x
            and         #1
            ora         tmp + 1
            tay
            lda         VERA_CTRL
            and         #VERA_CTRL_DCSEL
            ora         tmp2
            sta         VERA_CTRL
            lda         dlo + 2,x
            sta         VERA_ADDR_L
            lda         dhi + 2,x
            sta         VERA_ADDR_M
            sty         VERA_ADDR_H
            lda         VERA_CTRL
            and         #VERA_CTRL_DCSEL
            sta         VERA_CTRL
            inx
            inx
            inx
            rts

strides:    .word       0, 1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 40, 80, 160, 320, 640

            HEADERI     "vera!", verastore
verastore:                                                  ; ( c -- ): to port 0 (its address steps)
            lda         dlo,x
            sta         VERA_DATA0
            inx
verastore_end:
            rts

            HEADERI     "vera@", verafetch
verafetch:                                                  ; ( -- c ): from port 0
            dex
            lda         VERA_DATA0
            sta         dlo,x
            stz         dhi,x
verafetch_end:
            rts

            HEADERI     "vera1!", vera1store
vera1store:                                                 ; ( c -- ): to port 1
            lda         dlo,x
            sta         VERA_DATA1
            inx
vera1store_end:
            rts

            HEADERI     "vera1@", vera1fetch
vera1fetch:                                                 ; ( -- c ): from port 1
            dex
            lda         VERA_DATA1
            sta         dlo,x
            stz         dhi,x
vera1fetch_end:
            rts

            HEADER      "vera-write", 0
verawrite:                                                  ; ( c-addr u -- ): u bytes to port 0
            jsr         run_args
@page:
            lda         tmp + 1
            beq         @last
:
            lda         (w),y
            sta         VERA_DATA0
            iny
            bne         :-
            inc         w + 1
            dec         tmp + 1
            bra         @page
@last:
            cpy         tmp
            beq         @done
            lda         (w),y
            sta         VERA_DATA0
            iny
            bra         @last
@done:
            rts

            HEADER      "vera-read", 0
veraread:                                                   ; ( c-addr u -- ): u bytes from port 0
            jsr         run_args
@page:
            lda         tmp + 1
            beq         @last
:
            lda         VERA_DATA0
            sta         (w),y
            iny
            bne         :-
            inc         w + 1
            dec         tmp + 1
            bra         @page
@last:
            cpy         tmp
            beq         @done
            lda         VERA_DATA0
            sta         (w),y
            iny
            bra         @last
@done:
            rts

            HEADER      "vera-fill", 0
verafill:                                                   ; ( c u -- ): u bytes of c to port 0
            lda         dlo,x
            sta         tmp
            lda         dhi,x
            sta         tmp + 1
            lda         dlo + 1,x
            inx
            inx
            ldy         tmp
@lo:
            cpy         #0
            beq         @hi
            sta         VERA_DATA0
            dey
            bra         @lo
@hi:
            ldy         tmp + 1
            beq         @done
            ldy         #0
:
            sta         VERA_DATA0                          ; (256 a time)
            sta         VERA_DATA0
            sta         VERA_DATA0
            sta         VERA_DATA0
            iny
            iny
            iny
            iny
            bne         :-
            dec         tmp + 1
            bra         @hi
@done:
            rts

; ( c-addr u -- ): w = c-addr, tmp = u, .Y = 0 (both dropped)
run_args:
            lda         dlo,x
            sta         tmp
            lda         dhi,x
            sta         tmp + 1
            lda         dlo + 1,x
            sta         w
            lda         dhi + 1,x
            sta         w + 1
            inx
            inx
            ldy         #0
            rts

            HEADER      "vera-reg!", 0
verareg:                                                    ; ( c reg -- ): register reg (0-31) written
            jsr         need_claim
            lda         dlo,x
            and         #$1F
            tay
            lda         dlo + 1,x
            sta         VERA_BASE,y
            inx
            inx
            rts

            HEADER      "vera-reg@", 0
verarega:                                                   ; ( reg -- c ): register reg read
            jsr         need_claim
            lda         dlo,x
            and         #$1F
            tay
            lda         VERA_BASE,y
            sta         dlo,x
            stz         dhi,x
            rts

; ---- Places in VRAM: the map's tiles, the sprites, the palette, the PSG

            HEADER      "vera-tile!", 0
veratile:                                                   ; ( u x y layer -- ): the map's cell x, y: u's two bytes
            jsr         tile_at
            lda         dlo,x
            sta         VERA_DATA0
            lda         dhi,x
            sta         VERA_DATA0
            inx
            rts

            HEADER      "vera-tile@", 0
veratilea:                                                  ; ( x y layer -- u )
            jsr         tile_at
            dex
            lda         VERA_DATA0
            sta         dlo,x
            lda         VERA_DATA0
            sta         dhi,x
            rts

; ( x y layer -- ): port 0 at the layer's map's cell x, y, its step 1: the map's base (MAPBASE: bits 16-9) and its
; width (CONFIG's bits 5-4: 32 << n tiles) the layer's
tile_at:
            jsr         need_claim
            ldy         #0                                  ; (Layer 1's registers: 7 past layer 0's)
            lda         dlo,x
            beq         :+
            ldy         #VERA_L1_CONFIG - VERA_L0_CONFIG
:
            lda         VERA_L0_CONFIG,y                    ; tmp = y << (5 + n) + x
            lsr
            lsr
            lsr
            lsr
            and         #3
            clc
            adc         #5
            sta         cnt
            lda         dlo + 1,x
            sta         tmp
            stz         tmp + 1
:
            asl         tmp
            rol         tmp + 1
            dec         cnt
            bne         :-
            clc
            lda         tmp
            adc         dlo + 2,x
            sta         tmp
            lda         tmp + 1
            adc         dhi + 2,x
            sta         tmp + 1
            stz         tmp2                                ; Twice it (a cell's 2 bytes), bit 16 in tmp2 ...
            asl         tmp
            rol         tmp + 1
            rol         tmp2
            lda         VERA_L0_MAPBASE,y                   ;   and the base's bits 16-9 added
            asl
            bcc         :+
            inc         tmp2
:
            clc
            adc         tmp + 1
            sta         tmp + 1
            bcc         :+
            inc         tmp2
:
            lda         tmp2
            and         #1
            ora         #VERA_INC_1
            tay
            inx
            inx
            inx
            lda         tmp
            jmp         port0

            HEADER      "vera-sprite!", 0
veraspritestore:                                            ; ( n c-addr -- ): sprite n's 8 bytes (its attributes)
            lda         dlo,x
            sta         w
            lda         dhi,x
            sta         w + 1
            inx
            lda         #0
            jsr         sprite_at
            ldy         #0
:
            lda         (w),y
            sta         VERA_DATA0
            iny
            cpy         #8
            bne         :-
            rts

            HEADER      "vera-sprite-at", 0
veraspriteat:                                               ; ( n x y -- ): sprite n at x, y (its bytes 2-5)
            lda         dlo,x
            sta         w
            lda         dhi,x
            sta         w + 1
            lda         dlo + 1,x
            sta         w2
            lda         dhi + 1,x
            sta         w2 + 1
            inx
            inx
            lda         #2
            jsr         sprite_at
            lda         w2
            sta         VERA_DATA0
            lda         w2 + 1
            and         #3
            sta         VERA_DATA0
            lda         w
            sta         VERA_DATA0
            lda         w + 1
            and         #3
            sta         VERA_DATA0
            rts

            HEADER      "vera-sprite-off", 0
veraspriteoff:                                              ; ( n -- ): sprite n not drawn (its byte 6, Z, 0)
            lda         #6
            jsr         sprite_at
            stz         VERA_DATA0
            rts

; ( n -- ): port 0 at sprite n's byte .A ($1FC00 + n * 8 + .A), its step 1
sprite_at:
            pha
            jsr         need_claim
            lda         dlo,x
            and         #$7F
            stz         tmp + 1
            asl
            asl
            rol         tmp + 1
            asl
            rol         tmp + 1
            sta         tmp
            pla
            ora         tmp
            pha
            lda         tmp + 1
            clc
            adc         #>(VERA_SPRITES_BASE & $FFFF)
            sta         tmp + 1
            inx
            ldy         #VERA_INC_1 | 1
            pla
            jmp         port0

            HEADER      "vera-palette!", 0
verapalette:                                                ; ( index rgb -- ): palette entry index's colour ($RGB)
            jsr         need_claim
            lda         dlo + 1,x
            stz         tmp + 1
            asl
            rol         tmp + 1
            pha
            lda         tmp + 1
            clc
            adc         #>(VERA_PALETTE_BASE & $FFFF)
            sta         tmp + 1
            ldy         #VERA_INC_1 | 1
            pla
            jsr         port0
            lda         dlo,x
            sta         VERA_DATA0
            lda         dhi,x
            and         #$0F
            sta         VERA_DATA0
            inx
            inx
            rts

            HEADER      "vera-psg", 0
verapsg:                                                    ; ( c-addr n -- ): n PSG register/value pairs (0-63) in a
            jsr         need_claim                          ;   row (VRAM's $1F9C0 + the register)
            jsr         run_args
            asl         tmp                                 ; (n pairs: 2n bytes)
            rol         tmp + 1
            lda         VERA_CTRL
            and         #VERA_CTRL_DCSEL
            sta         VERA_CTRL
            lda         #>(VERA_PSG_BASE & $FFFF)
            sta         VERA_ADDR_M
            lda         #VERA_INC_0 | 1
            sta         VERA_ADDR_H
@next:
            lda         tmp
            ora         tmp + 1
            beq         @done
            lda         (w),y
            and         #$3F
            ora         #<VERA_PSG_BASE
            sta         VERA_ADDR_L
            iny
            lda         (w),y
            sta         VERA_DATA0
            iny
            bne         :+
            inc         w + 1
:
            lda         tmp                                 ; (Two bytes fewer)
            sec
            sbc         #2
            sta         tmp
            bcs         @next
            dec         tmp + 1
            bra         @next
@done:
            rts

; Port 0 at .A (bits 0-7), tmp + 1 (8-15), .Y (ADDR_H: bit 16, the step); ADDRSEL 0, DCSEL as it was.  Keeps .X
port0:
            pha
            lda         VERA_CTRL
            and         #VERA_CTRL_DCSEL
            sta         VERA_CTRL
            pla
            sta         VERA_ADDR_L
            lda         tmp + 1
            sta         VERA_ADDR_M
            sty         VERA_ADDR_H
            rts
