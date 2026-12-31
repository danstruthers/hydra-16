; ****************************************************************************
; vid - the Vera X card's driver (docs/design/plans/VIDEO.md; docs/design/reimplementation-from-scratch.md, phase 8): the VERA in
; slot 0 (I/O ports 2 and 3, $FF20-$FF3F; IRQ line 2), on srvlib: the device #v (a boot driver), at /dev/vid.  Its
; init looks for the card: the version register (DCSEL 63's "V": the X16 community's gateware, v47 on), or else
; ADDR0 read back as written (fvdhoef's v0.9).  A reset makes the FPGA configure itself again, a while with no
; answer, so it looks for DETECT_TICKS; with no card it ends (E_NODEV: no #v, and nothing at /dev/vid).
;   /ctl      mode 80x60, mode 80x30, mode 40x30 (the text's columns and rows; the screen cleared); cursor blink,
;             cursor on, cursor off; border N (its colour, 0-255); bitmap 320 D, bitmap 640 D, bitmap off (layer 0,
;             under the text, a bitmap from VRAM 0 of D bits a pixel: 1, 2, 4 or 8, 640 across 1 or 2; 320 across
;             shows the text 40x30, 640 80x60; and, after D, a palette offset, 1-15: a dot's colour is that many 16s
;             on, but 0's); output vga, output ntsc [mono] [240p], output rgb [240p] (DC_VIDEO's
;             output: the card brings out what it has; mono, NTSC without colour; 240p, progressive); claim, claim all,
;             release (the chip, for direct access: below); reset (the chip set up again for the console, the screen
;             cleared); text off, text on (layer 1, the console's text, hidden or shown: the console runs on under it,
;             its cursor hidden too; bitmap off, mode and reset show it again); colours RGBRGB... (the console's, from
;             colour 0 on, three hex digits each, 16 at most).  It reads as the state, a line each:
;             "vera 47.0.2" (the gateware's version; "vera 0.9" without one), "mode 80x60", "cursor blink", "border
;             0", "bitmap off", "text on", "output vga", and "claimed", with the claimer's task (and "all") if the
;             chip's claimed
;   /term     the screen's console: a write's bytes shown as an ANSI terminal shows them (below); a read gives the
;             screen's characters, a line a row: its columns, then an LF.  cons draws the window shown here (its
;             screen, the console's cells: consctl's screen, serial, both).  While the chip's claimed, a write is
;             E_BUSY (cons paints the window again after the release); and the first after the screen changed under
;             it (a mode, a bitmap, a reset, a claim's end) is too, once: cons looks at the size (ctl's mode line)
;             and paints the window again
;   /vram     the VERA's video RAM, 128K (the offset is the address), read and written through its data port 0
;   /pal      the palette (VRAM $1FA00: 256 entries, 2 bytes each: $GB, $0R): 0-15 the console's colours, the ANSI
;             terminal's (conio's 0-15), 16-255 the VERA's own
;   /sprites  the sprites' attributes (VRAM $1FC00: 128 of 8 bytes).  Sprite 0 is the console's cursor, sprite 1 the
;             mouse's pointer; a write here stops the cursor blinking (it blinks by its z, sprite 0's byte 6)
;   /font     the console's font (VRAM $1F000: 256 characters of 8 bytes, a byte a row; ISO-8859-15 at the start):
;             cat /lib/font/cp437 >/dev/vid/font for the PC's
;   /frame    a read waits for the next frame (one since this fid last read, or opened it: the VERA's VSYNC, 59.5 a
;             second), then gives the frames counted ("1234" and an LF); a non-blocking fd gets E_AGAIN instead
;   /psg      the PSG's registers (VRAM $1F9C0: 16 voices of 4 bytes), the sound driver's (snd's channels 8-23): a
;             write's register/value pairs (0-63; others dropped, and an odd last byte) kept and written to the chip
;             (while it's claimed, kept only, and written as the claim ends); a read gives them as kept
;   /pcm      the PCM: a write's bytes into the FIFO (4K) when it's below a quarter full, as many as it has room for
;             (the rest in the kernel's next request; above a quarter: the writer waits for the next frame, 59.5 a
;             second, or a non-blocking one gets E_AGAIN), in the format pcmctl says; one task's at a time
;             (another's open: E_BUSY), till its last fid of it closes
;   /mouse    the mouse (the input controller's: the input program writes /mousein), as Plan 9's /dev/mouse: a read
;             waits for a change (one since this fid last read; its first read at once), then gives m, x, y, the
;             buttons and the time in milliseconds (the ticks' x 5), each 11 columns wide and a space (49 bytes); a
;             non-blocking fd gets E_AGAIN instead.  The buttons' changes are queued (MQ_N), each fid reading them in
;             turn before the mouse as it is now, so a click between two reads isn't lost; the moves aren't.  x and y are the screen's pixels (cols x 8 by rows x 8: 640 x 480,
;             640 x 240, 320 x 240), the buttons Plan 9's (1 left, 2 middle, 4 right; 8 and 16 the wheel, up and
;             down, pressed and let go).  A write of m X Y moves it (a change)
;   /mousein  the mouse's moves, as the input program has them: m DX DY B (the buttons as /mouse has them; swapped,
;             left for right, with mousectl's swap on), each a change
;   /mousectl pointer on|off (the pointer, sprite 1: an arrow, its image at $1F820; on, it's shown once the mouse has
;             moved, but while the chip's claimed), swap on|off.  It reads as the state: "pointer on", "swap off"
;   /keys     the keys held down now (the input controller's: kdev writes /keysin): a digit, the modifiers held ('0' +
;             1 Shift, 2 Alt, 4 Ctrl), then a byte for each other key held, in the order they were pressed (HELD_MAX at
;             most): the character it types with no modifier, or its KEY_* code.  A read doesn't wait; from offset 0
;             again (SEEK), it's as it is then
;   /keysin   a key pressed or let go, as kdev has them: d M C or u M C (M the modifiers held from now on, C the key's
;             byte, as /keys has it; 0: a modifier, M alone).  A key down already (a repeat) changes nothing
;   /draw     drawing on layer 0's bitmap (ctl's bitmap): pen C, plot X Y, line X0 Y0 X1 Y1, box X0 Y0 X1 Y1, bar X0
;             Y0 X1 Y1, circle X Y R, disc X Y R, clear [C], text X Y STRING (draw.inc has the rest).  It reads as "pen 15"
;   /pcmctl   rate HZ (the VERA's nearest: 381 Hz a step, up to 48,828; 0 stops it), bits 8|16, mono, stereo, volume
;             N (0-15), reset (the FIFO emptied), drain (waits till the FIFO's empty); the PCM's task's, or anyone's
;             while no task has /pcm (another's: E_BUSY).  It reads as the state: "rate 22126", "bits 8", "mono",
;             "volume 15", and "claimed" with the task that has /pcm.  The samples are as the VERA takes them:
;             signed, 16 bits little-endian, stereo left first
; VRAM, shared by agreement (VIDEO.md): $00000-$1AFFF a program's; $1B000-$1EFFF the console's text map (128 x 64
; cells of 2 bytes: its 64 rows a ring, the screen's top at map row top, so a scroll is a VSCROLL write and a row
; blanked; a region's, if it's most of the screen, that and the few rows outside it copied); $1F000-$1F7FF its font;
; $1F800 the cursor's image (8 x 8, 4 bits a pixel); $1F9C0 on the chip's registers.  Layer 1 is the console's text
; (16 colours: a cell's background 0 lets layer 0 show through).
;   Claims: a task that writes claim to ctl has the chip to itself, its registers its to write, till it writes
; release or its last file of #v closes (its end).  Meanwhile the driver leaves the chip alone (another task's
; /vram, /pal, /sprites, /font and /term reads, the commands that change the chip, and any task's /term writes:
; E_BUSY); at the release the chip's set up for the console again (with claim all, its font and map too: a claimer
; may use all of VRAM), and the console, whose writes were refused, paints its window shown again from its cells.  The irq entry, still
; the driver's, reads and clears ISR's VSYNC, LINE and SPRCOL (a claimer's own, if it turned them on), and turns
; AFLOW off (a level: the line would stay low; /pcm's writers wait for the frames' event, not AFLOW's).
;   The terminal: printable bytes ($20-$7E, $80-$FF: the font's) at the cursor, wrapping at the last column (as a
; VT100 does: the next one goes on the next line); CR, LF (down, scrolling at the bottom), BS, TAB (every 8 columns),
; FF (cleared), BEL (nothing: cons rings the bell); ESC 7 and ESC 8 (the cursor saved, restored), ESC c (reset), ESC D
; (IND: down a row), ESC E (NEL: CR and IND), ESC M (RI: up a row); CSI t;b r (DECSTBM: the scrolling region, rows t
; to b; CSI r, the whole screen: an LF at its bottom row scrolls the region alone, RI at its top scrolls it down);
; ESC ( and ESC ) with 0 (G0, G1: the DEC Special Graphics, $5F-$7E shown as the font's first 32 glyphs: the
; console's fonts have them there, tools/decfont.js; 2 as 0) or B (ASCII: A and 1 as B), SO and SI (G1, G0 in use);
; CSI n A, B, C, D, E, F (moves), G and d (a column, a row), H and f (row;column, from 1), J and K (0: to the end, 1:
; from the start, 2: all), m (SGR: 0, 1 bold as bright, 22, 7 reverse, 27, 30-37, 39, 40-47, 49, 90-97, 100-107; 2,
; 4, 5, 24 and 25 taken and not shown), s and u, ?25h and ?25l (the cursor shown, hidden); the rest are taken and
; dropped.  The cursor is sprite 0, an underline, moved after each write.
;   Only this task touches the chip, but for a claimer.  Its code keeps CTRL at 0 (ADDR0, DCSEL 0), and sets
; another DCSEL only with the VERA's interrupt off; the irq entry writes ISR and IEN, and the blink: sprite 0's z
; (bz, its copy, which the rest change with IRQs off) through data port 1, ADDR1 kept at it with no increment (a
; scroll's row copy and the PSG's writes borrow ADDR1, the blink stopped meanwhile, and put it back: a1_home).  The
; sprites are on all along (DC_VIDEO's), each shown by its z.

.include "hydra.inc"
.include "hw.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "srvlib.inc"

            HYX2_DRIVER "vid", init, srv_serve, irq, 0, 0

SRV_OPENED      = opened                                    ; (srvlib: a fid made: its task's, counted ...
SRV_CLUNKED     = clunked                                   ;   and forgotten: the claim ends with its last)
SRV_STAT        = stat                                      ;   (the files' lengths)

DETECT_TICKS    = TICK_HZ * 3 / 10 ; How long init looks for the card (its FPGA configuring itself after a reset)
MAP_M           = $B0           ; The text map, $1B000: ADDR_M of its row 0 (a row is 256 bytes: 128 cells) ...
MAP_ROWS        = 64            ;   its rows (a ring)
FONT_ADDR       = $F000         ; The font, $1F000 (these: bit 16 set)
CURSOR_ADDR     = $F800         ; The cursor's image, $1F800
SPRITE0         = $FC00         ; Sprite 0's attributes, $1FC00: the cursor
SPRITE1         = $FC08         ; Sprite 1's: the mouse's pointer ...
POINTER_ADDR    = $F820         ;   its image, $1F820 (16 x 16, 4 bits a pixel: 128 bytes)
Z_FRONT         = $0C           ; A sprite's byte 6: z 3 (in front of both layers); 0, off
PAL_ADDR        = $FA00         ; The palette, $1FA00
PAL_REGION      = 0             ; keep's and put_back's: the colours, or the font
FONT_REGION     = 1
PSG_ADDR        = $F9C0         ; The PSG's registers, $1F9C0 (the chip's registers from here to the end)
H_INC1          = VERA_INC_1 | 1 ; ADDR_H: increment 1, bit 16 set (the console's part of VRAM)
H_INC2          = VERA_INC_2 | 1 ;   increment 2 (a row's characters, not their colours)
L1_TEXT         = $60           ; L1_CONFIG: a map 64 high, 128 wide; 1 bit a pixel, 16 colours (text)
L1_MAP          = $1B000 >> 9   ; L1_MAPBASE
L1_TILES        = ($1F000 >> 11) << 2 ; L1_TILEBASE: 8 x 8
BLINK           = 20            ; The cursor's blink: frames on, then off
FG              = 7             ; The text's colours as the terminal starts: light grey on black
BG              = 0
COLS_MAX        = 80
NPAR            = 4             ; CSI's numbers kept
CHUNK           = 255           ; A read of /term: a part, to the client
BS              = $08
FF              = $0C
SO              = $0E
SI              = $0F
ESC             = $1B
E_TERM          = 2             ; srv_tree's entries: term ...
E_VRAM          = 3             ;   the VRAM's files (vram, pal, sprites, font: their regions, SE_AUX) ...
E_FRAME         = 7             ;   frame ...
E_PSG           = 8             ;   psg ...
E_PCM           = 9             ;   pcm ...
E_MOUSE         = 13            ;   mouse ...
E_DRAW          = 17            ;   draw
MREC            = 10            ; The mouse's state, a record (mx on): x, y, the buttons, the time, its change
MQ_N            = 8             ; The buttons' changes queued (a power of 2)
HELD_MAX        = 10            ; /keys: the keys held it keeps at most (VID_KEYS in vera.h), the modifiers apart
PCM_16          = $20           ; AUDIO_CTRL: 16 bits a sample ...
PCM_STEREO      = $10           ;   stereo ...
PCM_RESET       = $80           ;   the FIFO emptied (a write; a read's bit 7: full, bit 6: empty)
PCM_FAST        = 3072 / 256    ; /pcm's parts of 256 that fit unchecked below AFLOW's mark (a quarter of the FIFO)
PCM_STEP        = 381           ; Hz a step of AUDIO_RATE (48,828.125 / 128)
PSG_REGS        = 64            ; The PSG's registers

.zeropage
frames:     .res        4                                   ; The frames counted (the irq entry's)
blink_n:    .res        1                                   ; Frames till the cursor's next blink (the irq entry's)
blinking:   .res        1                                   ; <> 0: the irq entry blinks the cursor
dcv:        .res        1                                   ; DC_VIDEO as written
bz:         .res        1                                   ; The cursor's z as written (sprite 0's byte 6: the irq
                                                            ;   entry's blink)
cx:         .res        1                                   ; The cursor: its column ...
cy:         .res        1                                   ;   and row on the screen
cols:       .res        1                                   ; The screen's columns ...
rows:       .res        1                                   ;   and rows
top:        .res        1                                   ; The map's row at the screen's top
attr:       .res        1                                   ; The colours written now: background << 4 | foreground
wrap:       .res        1                                   ; <> 0: the last column written (the next goes below)
vok:        .res        1                                   ; <> 0: ADDR0 is at the cursor's cell
st:         .res        1                                   ; A sequence coming in: 0 none, 1 ESC, 2 CSI
pend:       .res        1                                   ; The rows most of the screen's yet to be scrolled up (region_up's)
p:          .res        2                                   ; A pointer
t:          .res        2                                   ; Scratch (the terminal's)
n:          .res        2                                   ; A count (the terminal's)
va:         .res        3                                   ; A VRAM address
num:        .res        4                                   ; A number (in decimal)
cnt:        .res        2                                   ; A request's bytes still to go ...
done:       .res        2                                   ;   and done
owner:      .res        1                                   ; The request's task + 1 (its fid's)

.bss
version:    .res        3                                   ; The gateware's version (major $FF: none, v0.9)
fg:         .res        1                                   ; SGR's: the foreground (0-15) ...
bg:         .res        1                                   ;   the background ...
bold:       .res        1                                   ;   bold (shown bright) ...
rev:        .res        1                                   ;   reverse
saved:      .res        6                                   ; ESC 7's: cx, cy, fg, bg, bold, rev
stop:       .res        1                                   ; The scrolling region: its first row ...
sbot:       .res        1                                   ;   and its last (DECSTBM's; the whole screen: 0, rows - 1)
gdec:       .res        2                                   ; G0 and G1: <> 0, the DEC graphics (ESC ( 0, ESC ) 0) ...
gl:         .res        1                                   ;   the one in use (SO: 1, SI: 0)
par:        .res        NPAR                                ; CSI's numbers ...
npar:       .res        1                                   ;   the one being read ...
priv:       .res        1                                   ;   <> 0: CSI ?
cur_on:     .res        1                                   ; <> 0: the cursor shown (?25h)
cur_mode:   .res        1                                   ; ctl's cursor: 0 off, 1 on, 2 blink
outv:       .res        1                                   ; ctl's output: DC_VIDEO's low bits (VGA, NTSC, RGB; chroma
                                                            ;   off, 240P)
border:     .res        1
mode:       .res        1                                   ; 0 80x60, 1 80x30, 2 40x30
bitmap:     .res        1                                   ; Layer 0's bitmap: 0 off, 1 320 across, 2 640 ...
bmdepth:    .res        1                                   ;   its depth (0-3: 1, 2, 4, 8 bits) ...
bmpal:      .res        1                                   ;   and its palette offset
textoff:    .res        1                                   ; ctl's text: 1 off (layer 1 hidden), 0 on
claimer:    .res        1                                   ; The task + 1 that has the chip (0: nobody) ...
claim_all:  .res        1                                   ;   <> 0: all of VRAM
t_stale:    .res        1                                   ; <> 0: the screen changed under the console (a mode, a
                                                            ;   bitmap, a reset, a claim's end): its next /term write
                                                            ;   refused, once (E_BUSY), so it paints its window again
refs:       .res        16                                  ; Each task's fids on #v
fframe:     .res        SRV_FIDS                            ; Each fid's last frame seen (its low byte: /frame's)
psg:        .res        PSG_REGS                            ; The PSG's registers as written to /psg
pcm_ctl:    .res        1                                   ; The PCM as pcmctl has it: AUDIO_CTRL (bits 5-4 the
pcm_rate:   .res        1                                   ;   format, 3-0 the volume), AUDIO_RATE (0: stopped) ...
pcm_owner:  .res        1                                   ;   the task + 1 that has /pcm (0: nobody) ...
pcm_refs:   .res        1                                   ;   and its fids of it
iobuf:      .res        256
conpal:     .res        32                                  ; The console's 16 colours as they were at a claim ...
confont:    .res        2048                                ;   and its font
a1_was:     .res        1                                   ; blinking, while ADDR1 is borrowed
mx:         .res        2                                   ; The mouse (a record, MREC bytes): x ...
my:         .res        2                                   ;   y (after mx: m_clamp's) ...
mb:         .res        1                                   ;   the buttons (Plan 9's) ...
mtime:      .res        4                                   ;   the last change's time (ms) ...
mseq:       .res        1                                   ;   and the changes counted (/mouse's fids: fframe)
mtk:        .res        4                                   ; The ticks at the last change (TICKS's 16 bits, the wraps)
mq:         .res        MQ_N * MREC                         ; The buttons' changes, a ring of records ...
mq_head:    .res        1                                   ;   the changes queued, counted ...
mq_new:     .res        1                                   ;   <> 0: this change is one
fq:         .res        SRV_FIDS                            ; Each /mouse fid's changes read (mq_head's count)
rec:        .res        MREC                                ; The record a read gives
mfid:       .res        1                                   ; (h_mouse's fid)
ptr_mode:   .res        1                                   ; mousectl's pointer: 0 off, 1 on ...
ptr_seen:   .res        1                                   ;   <> 0: the mouse has moved ...
mswap:      .res        1                                   ;   and swap: <> 0, left for right
kmods:      .res        1                                   ; /keys: the modifiers held (1 Shift, 2 Alt, 4 Ctrl) ...
nheld:      .res        1                                   ;   the other keys held, how many ...
held:       .res        HELD_MAX                            ;   and each one's byte, in the order they were pressed
mt:         .res        2                                   ; Scratch (the mouse's)

.code

; ****************************************************************************
; Its init: the card found (or E_NODEV), the chip set up for the console, its line owned, its device letter
init:
            stz         claimer
            stz         kmods                               ; (No keys held)
            stz         nheld
            stz         t_stale
            stz         top                                 ; (The map's first row at the screen's top)
            stz         bitmap
            stz         textoff
            stz         mode
            stz         border
            lda         #2
            sta         cur_mode
            lda         #VERA_DC_OUT_VGA                    ; (VGA, as the card starts)
            sta         outv
            lda         #1
            sta         cur_on
            lda         #DRAW_FRONT                         ; The drawing's colour
            sta         dcolor
            lda         #1                                  ; The mouse: in the middle, its pointer on
            sta         ptr_mode
            LDR         mx, 320
            LDR         my, 240
            lda         #$0F                                ; The PCM: 8-bit mono, at full volume, stopped
            sta         pcm_ctl
            stz         pcm_rate
            stz         pcm_owner
            stz         pcm_refs
            ldx         #PSG_REGS - 1                       ; The PSG quiet (till snd writes it)
:
            stz         psg,X
            dex
            bpl         :-
            jsr         TICKS                               ; ---- The card: looked for, DETECT_TICKS at most
            sta         t
            stx         t + 1
@look:
            jsr         detect
            bcc         @found
            lda         #1
            ldx         #0
            jsr         SLEEP
            jsr         TICKS
            sec
            sbc         t
            pha
            txa
            sbc         t + 1
            tax
            pla
            cpx         #0
            bne         @none
            cmp         #DETECT_TICKS
            bcc         @look
@none:
            lda         #E_NODEV
            sec
            rts

@found:
            jsr         setup_all                           ; ---- The chip, the console's
            lda         #LINE_SLOT0A                        ; Its interrupt (VSYNC: the frames)
            jsr         IRQ_OWN
            bcs         @failed
            jsr         irq_on
            jsr         cursor_show
            lda         #'v'
            jmp         SRV_REGISTER

@failed:
            rts

; Is the card there?  Its version register (DCSEL 63), or ADDR0 as written (v0.9: version $FF).  OUT: C = 0 yes,
; the version in version; C = 1 no (or not yet: configuring).  CTRL left 0.  Modifies .A
detect:
            lda         #VERA_DCSEL_VER
            sta         VERA_CTRL
            lda         VERA_DC_VER0
            cmp         #VERA_VER_ID
            bne         @readback
            lda         VERA_DC_VER1
            sta         version
            lda         VERA_DC_VER2
            sta         version + 1
            lda         VERA_DC_VER3
            sta         version + 2
            stz         VERA_CTRL
            clc
            rts

@readback:
            stz         VERA_CTRL                           ; (No card: a floating bus, which reads $FF here)
            lda         #$5A
            sta         VERA_ADDR_L
            lda         #$A5
            sta         VERA_ADDR_M
            lda         VERA_ADDR_L
            cmp         #$5A
            bne         @no
            lda         VERA_ADDR_M
            cmp         #$A5
            bne         @no
            lda         #$FF
            sta         version
            clc
            rts

@no:
            sec
            rts

; ****************************************************************************
; The irq entry (LINE_SLOT0A: the VERA's IRQ#): the interrupts that came and are on cleared (but AFLOW, a level:
; turned off); a VSYNC counted, its readers told, and the cursor blinked.  About 50 cycles, 70 with the blink
irq:
            lda         VERA_ISR
            and         VERA_IEN
            bit         #VERA_IRQ_AFLOW
            bne         @aflow
            and         #VERA_IRQ_VSYNC | VERA_IRQ_LINE | VERA_IRQ_SPRCOL
            sta         VERA_ISR
            lsr                                             ; A VSYNC?
            bcc         @done
            inc         frames
            bne         :+
            inc         frames + 1
            bne         :+
            inc         frames + 2
            bne         :+
            inc         frames + 3
:
            inc         TASK_EVENT                          ; (The frame's readers look again)
            dec         blink_n
            bne         @done
            lda         #BLINK
            sta         blink_n
            lda         blinking
            beq         @done
            lda         bz                                  ; (Sprite 0's z: ADDR1's place)
            eor         #Z_FRONT
            sta         bz
            sta         VERA_DATA1
@done:
            lda         #0
            rts

@aflow:                                                     ; AFLOW on, and nobody fills the FIFO: its interrupt off
            lda         #VERA_IRQ_AFLOW                     ;   (The rest, if any, comes again at once: IRQ# is still
            trb         VERA_IEN                            ;   down.  With them, this path over the budget for IRQs
            lda         #0                                  ;   off)
            rts

; The VERA's interrupts as the console has them: VSYNC (what came meanwhile cleared first).  Modifies .A
irq_on:
            lda         #VERA_IRQ_VSYNC | VERA_IRQ_LINE | VERA_IRQ_SPRCOL
            sta         VERA_ISR
            lda         #VERA_IRQ_VSYNC
            sta         VERA_IEN
            rts

; ****************************************************************************
; The chip set up for the console, its interrupts off meanwhile (IEN 0: irq_on after): the registers, the PSG /psg's,
; the PCM pcmctl's (its FIFO emptied),
; the palette, the sprites (all off but the cursor's), the cursor's image, the layers, the screen's size; and the
; font, and the terminal reset, the screen cleared (setup_all).  Modifies .A, .X, .Y, p, n
setup_all:
            jsr         setup
            jsr         load_font
            jmp         term_reset

setup:
            stz         VERA_IEN
            stz         VERA_CTRL
            php                                             ; (The screen off meanwhile)
            sei
            stz         blinking
            stz         dcv
            stz         VERA_DC_VIDEO
            stz         bz
            plp
            lda         #<PSG_ADDR                          ; ---- VRAM's registers: the PSG's, /psg's ...
            ldx         #>PSG_ADDR
            jsr         vseek1
            ldx         #0
:
            lda         psg,X
            sta         VERA_DATA0
            inx
            cpx         #PSG_REGS
            bcc         :-
            lda         pcm_ctl                             ;   the PCM's FIFO emptied, its format, volume and
            ora         #PCM_RESET                          ;   rate pcmctl's ...
            sta         VERA_AUDIO_CTRL
            lda         pcm_rate
            sta         VERA_AUDIO_RATE
            ldx         #0                                  ;   the palette ...
:
            lda         palette,X
            sta         VERA_DATA0
            inx
            bne         :-
:
            lda         palette + 256,X
            sta         VERA_DATA0
            inx
            bne         :-
            ldx         #0                                  ;   the sprites off (4 x 256 bytes) ...
            jsr         vzero
            jsr         vzero
            jsr         vzero
            jsr         vzero
            lda         #<SPRITE0                           ;   sprite 0: the cursor (its place: cursor_show) ...
            ldx         #>SPRITE0
            jsr         vseek1
            ldx         #0
:
            lda         cursor_attr,X
            sta         VERA_DATA0
            inx
            cpx         #8
            bcc         :-
            lda         #<CURSOR_ADDR                       ;   and its image ...
            ldx         #>CURSOR_ADDR
            jsr         vseek1
            ldx         #0
:
            lda         cursor_img,X
            sta         VERA_DATA0
            inx
            cpx         #32
            bcc         :-
            ldx         #0                                  ;   the pointer's (its place: ptr_place) ...
:
            lda         pointer_img,X
            sta         VERA_DATA0
            inx
            cpx         #128
            bcc         :-
            lda         #<SPRITE1
            ldx         #>SPRITE1
            jsr         vseek1
            ldx         #0
:
            lda         pointer_attr,X
            sta         VERA_DATA0
            inx
            cpx         #8
            bcc         :-
            jsr         a1_home                             ;   and ADDR1 at the cursor's z, for the blink
            lda         #L1_TEXT                            ; ---- Layer 1: the text
            sta         VERA_L1_CONFIG
            lda         #L1_MAP
            sta         VERA_L1_MAPBASE
            lda         #L1_TILES
            sta         VERA_L1_TILEBASE
            stz         VERA_L1_HSCROLL_L
            stz         VERA_L1_HSCROLL_H
            jsr         scroll_set
            lda         #1 << 1                             ; ---- The active area: all of it (DCSEL 1)
            sta         VERA_CTRL
            stz         VERA_DC_HSTART
            lda         #640 >> 2
            sta         VERA_DC_HSTOP
            stz         VERA_DC_VSTART
            lda         #480 >> 1
            sta         VERA_DC_VSTOP
            stz         VERA_CTRL
            lda         border
            sta         VERA_DC_BORDER
            jsr         layer0_set                          ; ---- Layer 0 (a bitmap, or nothing), the scales, the
            jsr         mode_set                            ;   screen's size
            lda         #VERA_DC_SPRITES                    ; ---- On, ctl's output (the cursor's sprite: cursor_show)
            ldx         textoff                             ;   and the text, unless ctl's text off
            bne         :+
            ora         #VERA_DC_LAYER1
:
            ora         outv
            ldx         bitmap
            beq         :+
            ora         #VERA_DC_LAYER0
:
            sta         dcv
            sta         VERA_DC_VIDEO
            rts

; The font into VRAM, from this module's (ISO-8859-15).  Modifies .A, .X, .Y, p
load_font:
            lda         #<FONT_ADDR
            ldx         #>FONT_ADDR
            jsr         vseek1
            LDR         p, font
            ldx         #8                                  ; (8 pages)
            ldy         #0
:
            lda         (p),Y
            sta         VERA_DATA0
            iny
            bne         :-
            inc         p + 1
            dex
            bne         :-
            rts

; ADDR0 = $1xxxx (.A/.X its low 16 bits), increment 1.  Modifies .A
vseek1:
            sta         VERA_ADDR_L
            stx         VERA_ADDR_M
            lda         #H_INC1
            sta         VERA_ADDR_H
            stz         vok
            rts

; .X zeros (0: 256) to DATA0.  OUT: .X = 0
vzero:
            stz         VERA_DATA0
            dex
            bne         vzero
            rts

; ADDR0 = va (17 bits), increment 1.  Modifies .A
vseek_va:
            lda         va
            sta         VERA_ADDR_L
            lda         va + 1
            sta         VERA_ADDR_M
            lda         va + 2
            and         #1
            ora         #VERA_INC_1
            sta         VERA_ADDR_H
            stz         vok
            rts

; L1's VSCROLL = top * 8 (the screen's top row).  Modifies .A
scroll_set:
            lda         top
            asl
            asl
            asl
            sta         VERA_L1_VSCROLL_L
            lda         top
            lsr
            lsr
            lsr
            lsr
            lsr
            sta         VERA_L1_VSCROLL_H
            rts

; The scales and the screen's size, from mode (with a bitmap 320 across: 40x30; 640: 80x60).  Modifies .A, .X
mode_set:
            ldx         mode
            lda         bitmap
            beq         :+
            ldx         #2
            cmp         #1
            beq         :+
            ldx         #0
:
            stx         mode
            lda         mode_cols,X
            sta         cols
            lda         mode_rows,X
            sta         rows
            lda         mode_hs,X
            sta         VERA_DC_HSCALE
            lda         mode_vs,X
            sta         VERA_DC_VSCALE
            lda         cx                                  ; (The cursor on the screen still)
            cmp         cols
            bcc         :+
            stz         cx
:
            lda         cy
            cmp         rows
            bcc         :+
            stz         cy
:
            jsr         region_all
            jsr         m_clamp                             ; (The mouse kept on it, the pointer there)
            jmp         ptr_place

; The scrolling region: the whole screen.  Modifies .A
region_all:
            stz         stop
            lda         rows
            dec         a
            sta         sbot
            rts

; Layer 0: a bitmap at VRAM 0 (bitmap, bmdepth), if there's one.  Modifies .A
layer0_set:
            lda         bitmap
            beq         @done
            lda         bmdepth
            ora         #$04                                ; (Bitmap mode)
            sta         VERA_L0_CONFIG
            stz         VERA_L0_MAPBASE
            lda         bitmap
            cmp         #2                                  ; (TILEW: 640 across; its tiles at 0)
            lda         #0
            rol
            sta         VERA_L0_TILEBASE
            lda         bmpal                               ; (A bitmap's palette offset is here)
            sta         VERA_L0_HSCROLL_H
@done:
            rts

; ****************************************************************************
; The terminal

; The terminal as it starts: the screen cleared, the cursor home, the colours plain.  Modifies .A, .X, .Y, n, t
term_reset:
            stz         st
            stz         gdec
            stz         gdec + 1
            stz         gl
            stz         bold
            stz         rev
            lda         #FG
            sta         fg
            lda         #BG
            sta         bg
            jsr         attr_set
            jsr         region_all
            jmp         cls

; attr from fg, bg, bold (bright) and rev.  Modifies .A, .X, t
attr_set:
            lda         fg
            ldx         bold
            beq         :+
            cmp         #8
            bcs         :+
            ora         #8
:
            ldx         rev
            bne         @rev
            sta         t
            lda         bg
            asl
            asl
            asl
            asl
            ora         t
            sta         attr
            rts

@rev:
            asl
            asl
            asl
            asl
            ora         bg
            sta         attr
            rts

; ADDR0 = the cell at column .X of the screen's row .Y, increment 1.  Modifies .A
cell_at:
            txa
            asl
            sta         VERA_ADDR_L
            tya
            clc
            adc         top
            and         #MAP_ROWS - 1
            clc
            adc         #MAP_M
            sta         VERA_ADDR_M
            lda         #H_INC1
            sta         VERA_ADDR_H
            rts

; Blank cells (a space, attr): n of them from column .X of row .Y.  Modifies .A, .X, .Y
blank:
            jsr         cell_at
            stz         vok
            ldx         n
            beq         @done
            lda         #' '
            ldy         attr
:
            sta         VERA_DATA0
            sty         VERA_DATA0
            dex
            bne         :-
@done:
            rts

; Row .Y blanked, all its columns.  Keeps .Y.  Modifies .A, .X, n
blank_row:
            lda         #COLS_MAX
            sta         n
            ldx         #0
            phy
            jsr         blank
            ply
            rts

; The screen's rows from .Y to its last blanked.  Modifies .A, .X, .Y, n
blank_rows:
            cpy         rows
            bcs         :+
            jsr         blank_row
            iny
            bra         blank_rows
:
            rts

; FF, CSI 2J's: the screen cleared, the cursor home.  Modifies .A, .X, .Y, n
cls:
            ldy         #0
            jsr         blank_rows
home:
            stz         cx
            stz         cy
moved:
            stz         wrap
            stz         vok
            rts

; A byte to the terminal.  IN: .A.  Modifies .A, .X, .Y, t, n
putc:
            ldx         st
            bne         @seq
            cmp         #' '
            bcc         @control
            cmp         #$7F
            beq         @drop
            jmp         put_char

@control:
            cmp         #CR
            bne         :+
            stz         cx
            bra         moved
:
            cmp         #LF
            bne         :+
            jmp         line_feed
:
            cmp         #BS
            bne         :+
            lda         cx
            beq         @drop
            dec         cx
            bra         moved
:
            cmp         #TAB
            bne         :+
            lda         cx                                  ; The next of every 8 columns (the last, at most)
            and         #$F8
            clc
            adc         #8
            cmp         cols
            bcc         @tab
            ldx         cols
            dex
            txa
@tab:
            sta         cx
            bra         moved
:
            cmp         #FF
            beq         cls
            cmp         #SO
            bne         :+
            lda         #1                                  ; (G1 in use)
            sta         gl
            rts
:
            cmp         #SI
            bne         :+
            stz         gl                                  ; (G0)
            rts
:
            cmp         #ESC
            bne         @drop
            lda         #1
            sta         st
@drop:
            rts

@seq:
            cpx         #3
            bcc         :+
            stz         st                                  ; ---- ESC ( or ESC ): G0's or G1's set, 0 (and 2) the
            ldy         #0                                  ;   DEC graphics, the rest ASCII
            cmp         #'0'
            beq         @dec
            cmp         #'2'
            bne         @set
@dec:
            iny
@set:
            tya
            sta         gdec - 3,X
            rts
:
            cpx         #1
            bne         @csi
            stz         st                                  ; ---- After an ESC
            cmp         #'('
            bne         :+
            lda         #3
            sta         st
            rts
:
            cmp         #')'
            bne         :+
            lda         #4
            sta         st
            rts
:
            cmp         #'['
            bne         :+
            lda         #2
            sta         st
            stz         npar
            stz         priv
            stz         par
            stz         par + 1
            stz         par + 2
            stz         par + 3
            rts
:
            cmp         #'7'
            bne         :+
            jmp         save_cursor
:
            cmp         #'8'
            bne         :+
            jmp         restore_cursor
:
            cmp         #'D'
            bne         :+
            jmp         line_feed
:
            cmp         #'E'
            bne         :+
            stz         cx
            jmp         line_feed
:
            cmp         #'M'
            bne         :+
            jmp         rev_index
:
            cmp         #'c'
            bne         :+
            jmp         term_reset
:
            rts

@csi:
            cmp         #'0'                                ; ---- In a CSI: a number's digit ...
            bcc         @notdigit
            cmp         #'9' + 1
            bcs         @notdigit
            and         #$0F
            sta         t
            ldx         npar
            lda         par,X                               ; (* 10 + the digit; past 255: 255)
            cmp         #26
            bcs         @big
            asl
            sta         t + 1
            asl
            asl
            adc         t + 1
            adc         t
            bcs         @big
            sta         par,X
            rts

@big:
            lda         #255
            sta         par,X
            rts

@notdigit:
            cmp         #';'                                ;   the next number ...
            bne         :+
            lda         npar
            cmp         #NPAR - 1
            bcs         @kept
            inc         npar
@kept:
            rts
:
            cmp         #'?'                                ;   a private mode ...
            bne         :+
            sta         priv
            rts
:
            cmp         #'@'                                ;   (another intermediate: dropped) ...
            bcc         @kept
            stz         st                                  ;   or the final: done
            ldx         #0
:
            ldy         csi_final,X
            beq         @kept
            cmp         csi_final,X
            beq         :+
            inx
            bra         :-
:
            txa
            asl
            tax
            jmp         (csi_go,X)

; A printable byte at the cursor (the DEC graphics in use: $5F-$7E as glyphs $00-$1F).  IN: .A.  Modifies .A, .X,
; .Y, n
put_char:
            ldx         gl
            ldy         gdec,X
            beq         :+
            cmp         #$5F
            bcc         :+
            cmp         #$7F
            bcs         :+
            sbc         #$5F - 1                            ; (C = 0)
:
            ldx         wrap
            beq         :+
            pha
            stz         cx
            jsr         line_feed
            jsr         scroll_now
            pla
:
            ldx         vok
            bne         :+
            pha
            ldx         cx
            ldy         cy
            jsr         cell_at
            pla
            ldx         #1
            stx         vok
:
            sta         VERA_DATA0
            lda         attr
            sta         VERA_DATA0
            lda         cx
            inc         a
            cmp         cols
            bcs         @last
            sta         cx
            rts

@last:
            lda         #1                                  ; (The last column: the cursor stays, the next goes below)
            sta         wrap
            stz         vok
            rts

; LF: down a row; at the scrolling region's bottom, the region scrolled up a row (the whole screen: the map's next
; row blanked, then VSCROLL on a row; most of it: the same, the rows that stay copied a row on first; a smaller part:
; its rows copied up, its last blanked).  Below the region, down to
; the screen's last row and no further.  Modifies .A, .X, .Y, n, t
line_feed:
            stz         wrap
            stz         vok
            lda         cy
            cmp         sbot
            beq         @scroll
            inc         a
            cmp         rows
            bcs         :+
            sta         cy
:
            rts

@scroll:
            jsr         region_whole
            beq         :+
            jmp         region_up
:
            ldy         rows                                ; (The row below the screen: hidden till the scroll)
map_up:                                                     ; (Row .Y blanked, the region's new last; the map on a row)
            jsr         blank_row
            lda         top
            inc         a
            and         #MAP_ROWS - 1
            sta         top
            jmp         scroll_set

; ESC M (RI): up a row; at the scrolling region's top, the region scrolled down a row (the whole screen: the map's
; row above blanked, then VSCROLL back a row; part of it: as LF's, the other way).  Above the
; region, up to the screen's top and no further.  Modifies .A, .X, .Y, n, t
rev_index:
            stz         wrap
            stz         vok
            lda         cy
            cmp         stop
            beq         @scroll
            cmp         #0
            beq         :+
            dec         cy
:
            rts

@scroll:
            jsr         region_whole
            beq         :+
            jmp         region_down
:
            ldy         #$FF                                ; (The row above the screen: hidden till the scroll)
map_down:                                                   ; (Row .Y blanked, the region's new first; the map back a row)
            jsr         blank_row
            lda         top
            dec         a
            and         #MAP_ROWS - 1
            sta         top
            jmp         scroll_set

; Is the scrolling region the whole screen?  OUT: Z = 1 yes.  Modifies .A
region_whole:
            lda         stop
            bne         :+
            lda         sbot
            inc         a
            cmp         rows
:
            rts

; Is the region most of the screen: fewer rows outside it than it has to copy (rows - 1 < 2 * (sbot - stop))?  OUT:
; C = 0 yes.  Modifies .A, t
region_most:
            lda         sbot
            sec
            sbc         stop
            asl
            sta         t
            lda         rows
            dec         a
            cmp         t
            rts

; The region's rows (stop to sbot) scrolled up a row, its last blanked.  Most of the screen: only counted here (pend), so
; that a few in a row (ESC D, ESC D: a console window's) are done as one, scroll_now, before anything else that's written
; (w_term's) or as soon as there's no more room below the screen.  Modifies .A, .X, .Y, n, t
region_up:
            jsr         region_most
            bcs         region_copy
            inc         pend
            lda         rows
            clc
            adc         pend
            cmp         #MAP_ROWS
            bcs         scroll_now
            rts

; The scrolls counted (pend), if any: the map turned on as many rows (VSCROLL), the rows outside the region copied as many
; on first, the last of them first (the screen's last to one hidden below it; the one just above the region onto its
; first rows, which go off); a console window's 55 rows of 60, some 9,000 cycles whether it's one or four, not 110,000
; each.  Modifies .A, .X, .Y, n, t
scroll_now:
            lda         pend
            beq         @none
            lda         rows                                ; The rows below the region ...
            dec         a
@below:
            cmp         sbot
            beq         @above
            jsr         row_on
            bra         @below

@above:
            lda         stop                                ;   and above it (.A = $FF: none left)
            dec         a
@next:
            bmi         :+
            jsr         row_on
            bra         @next
:
            ldy         sbot                                ; (The rows after its last, copied on: its new last ones)
            stz         t
@blank:
            iny
            jsr         blank_row
            inc         t
            lda         t
            cmp         pend
            bcc         @blank
            adc         top                                 ; (C = 1: + pend, less the 1)
            dec         a
            and         #MAP_ROWS - 1
            sta         top
            stz         pend
            jmp         scroll_set
@none:
            rts

region_copy:
            lda         stop
@row:
            sta         t + 1                               ; (To this row, from the one below)
            cmp         sbot
            bcs         @blank
            inc         a
            sta         t
            jsr         copy_row
            lda         t
            bra         @row

@blank:
            ldy         sbot
            jmp         blank_row

; Screen row .A copied to the one pend on.  OUT: .A = the row before it, N its sign.  Modifies .X, .Y, t
row_on:
            sta         t
            clc
            adc         pend
            sta         t + 1
            jsr         copy_row
            lda         t
            dec         a
            rts

; Screen row .A copied to the one before.  OUT: .A = the row after it.  Modifies .X, .Y, t
row_back:
            sta         t
            dec         a
            sta         t + 1
            jsr         copy_row
            lda         t
            inc         a
            rts

; The region's rows scrolled down a row, its first blanked; most of the screen: as region_up, the other way.  Modifies
; .A, .X, .Y, n, t
region_down:
            jsr         region_most
            bcs         @copy
            lda         #0                                  ; The rows above the region (the first to the one hidden
@above:                                                     ;   above the screen) ...
            cmp         stop
            beq         @under
            jsr         row_back
            bra         @above

@under:
            lda         sbot                                ;   and below it (the first of them onto its last)
            inc         a
@next:
            cmp         rows
            bcs         :+
            jsr         row_back
            bra         @next
:
            ldy         stop                                ; (The row before its first, copied back: its new first)
            dey
            jmp         map_down

@copy:
            lda         sbot
@row:
            sta         t + 1                               ; (To this row, from the one above)
            cmp         stop
            beq         @blank
            bcc         @blank
            dec         a
            sta         t
            jsr         copy_row
            lda         t
            bra         @row

@blank:
            ldy         stop
            jmp         blank_row

; Screen row t's cells (COLS_MAX: characters and colours) copied to row (t + 1), through the data ports: 1 reads, 0
; writes (CTRL's ADDRSEL 1 a moment; DCSEL 0 all along, for the irq entry's DC_VIDEO).  Modifies .A, .X, .Y
copy_row:
            lda         blinking                            ; (ADDR1 borrowed: the blink stopped meanwhile)
            sta         a1_was
            stz         blinking
            lda         #VERA_CTRL_ADDRSEL
            sta         VERA_CTRL
            ldx         #0
            ldy         t
            jsr         cell_at
            stz         VERA_CTRL
            ldx         #0
            ldy         t + 1
            jsr         cell_at
            ldx         #COLS_MAX / 8                       ; (Eight cells a time)
:
            .repeat     16
            lda         VERA_DATA1
            sta         VERA_DATA0
            .endrepeat
            dex
            bne         :-
a1_back:
            jsr         a1_home                             ; (ADDR1 back, and the blink)
            lda         a1_was
            sta         blinking
            rts

; ADDR1 at sprite 0's z (its byte 6, $1FC06), no increment: the irq entry's, for the cursor's blink.  Modifies .A
a1_home:
            lda         #VERA_CTRL_ADDRSEL
            sta         VERA_CTRL
            lda         #<(SPRITE0 + 6)
            sta         VERA_ADDR_L
            lda         #>(SPRITE0 + 6)
            sta         VERA_ADDR_M
            lda         #1                                  ; (Bit 16, no increment)
            sta         VERA_ADDR_H
            stz         VERA_CTRL
            rts

; ESC 7, CSI s: the cursor and the colours saved; ESC 8, CSI u: back
save_cursor:
            lda         cx
            sta         saved
            lda         cy
            sta         saved + 1
            lda         fg
            sta         saved + 2
            lda         bg
            sta         saved + 3
            lda         bold
            sta         saved + 4
            lda         rev
            sta         saved + 5
            rts

restore_cursor:
            lda         saved
            cmp         cols
            bcs         :+
            sta         cx
:
            lda         saved + 1
            cmp         rows
            bcs         :+
            sta         cy
:
            lda         saved + 2
            sta         fg
            lda         saved + 3
            sta         bg
            lda         saved + 4
            sta         bold
            lda         saved + 5
            sta         rev
            jsr         attr_set
            jmp         moved

; CSI's first number, at least 1 (a move's count).  OUT: .A
count1:
            lda         par
            bne         :+
            inc         a
:
            rts

; .A, at most the last row (or column: last_col).  OUT: .A
last_row:
            cmp         rows
            bcc         :+
            lda         rows
            dec         a
:
            rts

last_col:
            cmp         cols
            bcc         :+
            lda         cols
            dec         a
:
            rts

; CSI n A: up n rows (to the top at most); CSI n F: and to the line's start
csi_prev:
            stz         cx
csi_up:
            jsr         count1
            sta         t
            lda         cy
            sec
            sbc         t
            bcs         :+
            lda         #0
:
            sta         cy
            jmp         moved

; CSI n B: down n (to the bottom at most); CSI n E: and to the line's start
csi_next:
            stz         cx
csi_down:
            jsr         count1
            clc
            adc         cy
            bcc         :+
            lda         #$FF
:
            jsr         last_row
            sta         cy
            jmp         moved

; CSI n C: right n (to the last column at most)
csi_right:
            jsr         count1
            clc
            adc         cx
            bcc         :+
            lda         #$FF
:
            jsr         last_col
            sta         cx
            jmp         moved

; CSI n D: left n
csi_left:
            jsr         count1
            sta         t
            lda         cx
            sec
            sbc         t
            bcs         :+
            lda         #0
:
            sta         cx
            jmp         moved

; CSI n G: column n (from 1)
csi_col:
            jsr         count1
            dec         a
            jsr         last_col
            sta         cx
            jmp         moved

; CSI n d: row n (from 1)
csi_row:
            jsr         count1
            dec         a
            jsr         last_row
            sta         cy
            jmp         moved

; CSI r;c H (and f): row r, column c (from 1; none: 1)
csi_pos:
            jsr         count1
            dec         a
            jsr         last_row
            sta         cy
            lda         par + 1
            bne         :+
            inc         a
:
            dec         a
            jsr         last_col
            sta         cx
            jmp         moved

; CSI n J: 0 the screen from the cursor, 1 to it, 2 (3) all of it (the cursor where it is)
csi_ed:
            lda         par
            beq         @below
            cmp         #1
            beq         @above
            ldy         #0
            jsr         blank_rows
            jmp         moved

@below:
            jsr         erase_eol
            ldy         cy
            iny
            jsr         blank_rows
            jmp         moved

@above:
            ldy         #0
:
            cpy         cy
            bcs         :+
            jsr         blank_row
            iny
            bra         :-
:
            jsr         erase_bol
            jmp         moved

; CSI n K: 0 the line from the cursor, 1 to it, 2 all of it
csi_el:
            lda         par
            beq         @eol
            cmp         #1
            beq         @bol
            ldy         cy
            jsr         blank_row
            jmp         moved

@eol:
            jsr         erase_eol
            jmp         moved

@bol:
            jsr         erase_bol
            jmp         moved

; The cursor's line blanked from it to the end, or from the start to it.  Modifies .A, .X, .Y, n
erase_eol:
            lda         cols
            sec
            sbc         cx
            sta         n
            ldx         cx
            ldy         cy
            jmp         blank

erase_bol:
            ldx         cx
            inx
            stx         n
            ldx         #0
            ldy         cy
            jmp         blank

; CSI n;... m: SGR, each of its numbers
csi_sgr:
            ldx         #0
@one:
            phx
            lda         par,X
            jsr         sgr
            plx
            inx
            cpx         npar
            beq         @one
            bcc         @one
            jmp         attr_set

; One SGR number, .A.  Modifies .A
sgr:
            cmp         #0
            bne         :+
            lda         #FG
            sta         fg
            lda         #BG
            sta         bg
            stz         bold
            stz         rev
            rts
:
            cmp         #1
            bne         :+
            sta         bold
            rts
:
            cmp         #22
            bne         :+
            stz         bold
            rts
:
            cmp         #7
            bne         :+
            sta         rev
            rts
:
            cmp         #27
            bne         :+
            stz         rev
            rts
:
            cmp         #39
            bne         :+
            lda         #FG
            sta         fg
            rts
:
            cmp         #49
            bne         :+
            lda         #BG
            sta         bg
            rts
:
            sec                                             ; 30-37, 40-47, 90-97, 100-107 (C = 1 after each
            sbc         #30                                 ;   cmp past them)
            cmp         #8
            bcs         :+
            sta         fg
            rts
:
            sbc         #10
            cmp         #8
            bcs         :+
            sta         bg
            rts
:
            sbc         #50
            cmp         #8
            bcs         :+
            ora         #8
            sta         fg
            rts
:
            sbc         #10
            cmp         #8
            bcs         :+
            ora         #8
            sta         bg
:
            rts

; CSI t;b r (DECSTBM): the scrolling region, rows t to b (from 1; none: the screen's first and last), if t is above
; b; the cursor home.  CSI r: the whole screen
csi_region:
            lda         priv
            bne         @done
            lda         par
            beq         :+
            dec         a
:
            sta         t
            lda         par + 1
            beq         :+
            cmp         rows
            bcc         :++
:
            lda         rows
:
            dec         a
            cmp         t
            beq         @done
            bcc         @done
            sta         sbot
            lda         t
            sta         stop
            jmp         home

@done:
            rts

; CSI ?25h, ?25l: the cursor shown, hidden
csi_set:
            lda         #1
            bra         :+

csi_reset:
            lda         #0
:
            ldx         priv
            beq         @done
            ldx         par
            cpx         #25
            bne         @done
            sta         cur_on
@done:
            rts

; The cursor's sprite at the cursor, on (and blinking: ctl's cursor blink), or off: its z (bz, through ADDR1) changed
; with IRQs off.  Nothing while the chip's claimed.  Modifies .A, .X
cursor_show:
            lda         claimer
            bne         @done
            lda         cur_mode
            beq         @off
            lda         textoff                             ; (Hidden with the text)
            bne         @off
            lda         cur_on
            beq         @off
            lda         #<(SPRITE0 + 2)                     ; Its place: the cell's, in the layer's pixels
            ldx         #>(SPRITE0 + 2)
            jsr         vseek1
            lda         cx
            asl
            asl
            asl
            sta         VERA_DATA0
            lda         cx
            lsr
            lsr
            lsr
            lsr
            lsr
            sta         VERA_DATA0
            lda         cy
            asl
            asl
            asl
            sta         VERA_DATA0
            lda         cy
            lsr
            lsr
            lsr
            lsr
            lsr
            sta         VERA_DATA0
            ldx         #0
            lda         cur_mode
            cmp         #2
            bne         :+
            inx
:
            php
            sei
            stx         blinking
            lda         #BLINK                              ; (Shown now, the blink starting again)
            sta         blink_n
            lda         #Z_FRONT
            bra         @z

@off:
            php
            sei
            stz         blinking
            lda         #0
@z:
            sta         bz
            sta         VERA_DATA1
            plp
@done:
            rts

; ****************************************************************************
; The files

; This part of a request: r1 = its place in the client's buffer (RQ_BUF + done), r2 = its length (cnt, 256 at
; most).  OUT: Z = 1, none left.  Modifies .A
part:
            lda         cnt
            sta         r2
            lda         cnt + 1
            beq         :+
            stz         r2
            lda         #1
:
            sta         r2 + 1
            clc
            lda         TASK_INBOX + RQ_BUF
            adc         done
            sta         r1
            lda         TASK_INBOX + RQ_BUF + 1
            adc         done + 1
            sta         r1 + 1
            lda         r2
            ora         r2 + 1
            rts

; A part done: done += r2, cnt -= r2, RQ_DONE = done.  Modifies .A
parted:
            clc
            lda         done
            adc         r2
            sta         done
            sta         TASK_INBOX + RQ_DONE
            lda         done + 1
            adc         r2 + 1
            sta         done + 1
            sta         TASK_INBOX + RQ_DONE + 1
            sec
            lda         cnt
            sbc         r2
            sta         cnt
            lda         cnt + 1
            sbc         r2 + 1
            sta         cnt + 1
            rts

; The request's count, all of it to go: cnt; done and RQ_DONE 0.  Modifies .A
counted:
            MOVR        cnt, TASK_INBOX + RQ_COUNT
            stz         done
            stz         done + 1
            stz         TASK_INBOX + RQ_DONE
            stz         TASK_INBOX + RQ_DONE + 1
            rts

; Is the chip another task's (claimed, not by the request's)?  OUT: C = 1, .A = E_BUSY yes; C = 0 no.  Sets
; owner.  Modifies .A, .X
others:
            ldx         z:srv_fid
            lda         srv_fid_aux,X
            sta         owner
            lda         claimer
            beq         :+
            cmp         owner
            beq         :+
            lda         #E_BUSY
            sec
            rts
:
            clc
            rts

; /term: a write, its bytes to the terminal (E_BUSY while the chip's claimed); a read, the screen's characters
h_term:
            cmp         #R_WRITE
            beq         w_term
            cmp         #R_READ
            bne         :+
            jmp         r_term
:
            clc
            rts

w_term:
            lda         claimer                             ; (Claimed: E_BUSY, the claimer's writes too)
            bne         :+
            lda         t_stale                             ; (The screen changed under the console: refused
            beq         :++                                 ;   once, so it paints its window again)
            stz         t_stale
:
            lda         #E_BUSY
            sec
            rts
:
            jsr         counted
@part:
            jsr         part
            beq         @end
            LDR         r0, iobuf
            jsr         CLIENT_READ
            ldx         #0
@byte:
            phx
            lda         iobuf,X
            ldy         pend                                ; (Scrolls counted: done now, but at an ESC and the D after
            beq         @put                                ;   it, maybe one more)
            ldy         st
            bne         :+
            cmp         #ESC
            beq         @put
:
            cpy         #1
            bne         @now
            cmp         #'D'
            beq         @put
@now:
            pha
            jsr         scroll_now
            pla
@put:
            jsr         putc
            plx
            inx
            cpx         r2                                  ; (r2 0: 256)
            bne         @byte
            jsr         parted
            bra         @part

@end:
            jsr         scroll_now
            jsr         cursor_show
            clc
            rts

; /term: a read: the screen's characters from the offset, a line a row (cols characters, then an LF; the DEC graphics,
; glyphs $00-$1F, in ASCII, as the console's /text has them); E_BUSY while another task has the chip.  (va: the row
; and column; va + 2, the row ADDR0 is in)
r_term:
            jsr         others
            bcc         :+
            rts
:
            jsr         counted
            lda         TASK_INBOX + RQ_OFFSET + 2
            ora         TASK_INBOX + RQ_OFFSET + 3
            bne         @end
            ldx         cols                                ; The offset's row and column
            inx
            stx         p
            MOVR        t, TASK_INBOX + RQ_OFFSET
            jsr         div8                                ; (t: the row; .A the column)
            sta         va + 1
            lda         t + 1
            bne         @end
            lda         t
            sta         va
            lda         #$FF
            sta         va + 2
            stz         vok
            ldy         #0                                  ; (.Y: iobuf's bytes)
@byte:
            lda         cnt                                 ; All it asked for?
            ora         cnt + 1
            beq         @flush
            lda         va
            cmp         rows
            bcs         @flush
            lda         va + 1
            cmp         cols
            bcc         @char
            stz         va + 1                              ; The row's end: an LF
            inc         va
            lda         #LF
            bra         @put

@char:
            lda         va                                  ; (ADDR0 at this row's characters: set once a row)
            cmp         va + 2
            beq         :+
            sta         va + 2
            phy
            ldx         va + 1
            ldy         va
            jsr         cell_at
            ply
            lda         #H_INC2
            sta         VERA_ADDR_H
:
            inc         va + 1
            lda         VERA_DATA0
            cmp         #$20
            bcs         @put
            tax
            lda         dec_text,X
@put:
            sta         iobuf,Y
            iny
            lda         cnt
            bne         :+
            dec         cnt + 1
:
            dec         cnt
            cpy         #CHUNK
            bcc         @byte
            jsr         give
            ldy         #0
            bra         @byte

@flush:
            jsr         give
@end:
            clc
            rts

; iobuf's first .Y bytes to the client (at RQ_BUF + done): done and RQ_DONE on.  Modifies .A, .X, r0-r2
give:
            sty         r2
            stz         r2 + 1
            tya
            beq         @done
            LDR         r0, iobuf
            clc
            lda         TASK_INBOX + RQ_BUF
            adc         done
            sta         r1
            lda         TASK_INBOX + RQ_BUF + 1
            adc         done + 1
            sta         r1 + 1
            jsr         CLIENT_WRITE
            clc
            lda         done
            adc         r2
            sta         done
            sta         TASK_INBOX + RQ_DONE
            lda         done + 1
            adc         #0
            sta         done + 1
            sta         TASK_INBOX + RQ_DONE + 1
@done:
            rts

; t / p (8 bits): t the quotient, .A the remainder.  Modifies .X
div8:
            lda         #0
            ldx         #16
@bit:
            asl         t
            rol         t + 1
            rol         a
            cmp         p
            bcc         :+
            sbc         p
            inc         t
:
            dex
            bne         @bit
            rts

; /vram, /pal, /sprites, /font: a region of VRAM each (SE_AUX: its number in regions), read or written at the
; offset through ADDR0; E_BUSY while another task has the chip
h_vram:
            cmp         #R_READ
            beq         :+
            cmp         #R_WRITE
            beq         :+
            clc
            rts
:
            jsr         others
            bcc         :+
            rts
:
            jsr         counted
            ldy         #SE_AUX                             ; The region (.X: its entry in regions)
            lda         (srv_ent),Y
            asl
            asl
            asl
            tax
            lda         TASK_INBOX + RQ_OFFSET + 3          ; Past its end: nothing
            bne         @none
            sec                                             ; What's left of it after the offset (17 bits: num,
            lda         regions + 4,X                       ;   num + 1, num + 2)
            sbc         TASK_INBOX + RQ_OFFSET
            sta         num
            lda         regions + 5,X
            sbc         TASK_INBOX + RQ_OFFSET + 1
            sta         num + 1
            lda         regions + 6,X
            sbc         TASK_INBOX + RQ_OFFSET + 2
            bcc         @none
            sta         num + 2
            ora         num
            ora         num + 1
            bne         @some
@none:
            clc
            rts

@some:
            lda         num + 2                             ; Less than the count?  Then only that
            bne         :+
            lda         num + 1
            cmp         cnt + 1
            bne         @cmp
            lda         num
            cmp         cnt
@cmp:
            bcs         :+
            MOVR        cnt, num
:
            clc                                             ; va: the region's start + the offset
            lda         regions,X
            adc         TASK_INBOX + RQ_OFFSET
            sta         va
            lda         regions + 1,X
            adc         TASK_INBOX + RQ_OFFSET + 1
            sta         va + 1
            lda         regions + 2,X
            adc         TASK_INBOX + RQ_OFFSET + 2
            sta         va + 2
            jsr         vseek_va
            lda         regions + 3,X                       ; (/sprites written: the cursor steady, as its blink
            beq         @part                               ;   turns sprite 0 off and on)
            lda         TASK_INBOX + RQ_TYPE
            cmp         #R_WRITE
            bne         @part
            lda         cur_mode
            cmp         #2
            bne         @part
            dec         cur_mode
@part:
            jsr         part
            beq         @done
            LDR         r0, iobuf
            lda         TASK_INBOX + RQ_TYPE
            cmp         #R_WRITE
            beq         @write
            ldy         #0                                  ; ---- A read: VRAM into iobuf, then to the client
:
            lda         VERA_DATA0
            sta         iobuf,Y
            iny
            cpy         r2                                  ; (r2 0: 256)
            bne         :-
            jsr         CLIENT_WRITE
            bra         @next

@write:
            jsr         CLIENT_READ                         ; ---- A write: the client's bytes, then into VRAM
            ldy         #0
:
            lda         iobuf,Y
            sta         VERA_DATA0
            iny
            cpy         r2
            bne         :-
@next:
            jsr         parted
            bra         @part

@done:
            jsr         cursor_show                         ; (The cursor's sprite as it was; ADDR0 the cursor's
@end:                                                       ;   no more: vok 0)
            clc
            rts

; /psg: a write: register/value pairs, each kept, and written to the chip through ADDR1 (ADDR0, the cursor's, left
; as it is) unless the chip's claimed (setup writes them as the claim ends); a register past the PSG's, and an odd
; last byte, dropped.  A read: them as kept, from the offset (64 bytes in all)
h_psg:
            cmp         #R_WRITE
            beq         @write
            cmp         #R_READ
            beq         @read
            clc
            rts

@read:
            stz         TASK_INBOX + RQ_DONE
            stz         TASK_INBOX + RQ_DONE + 1
            lda         TASK_INBOX + RQ_OFFSET + 1
            ora         TASK_INBOX + RQ_OFFSET + 2
            ora         TASK_INBOX + RQ_OFFSET + 3
            bne         @end
            sec                                             ; r2: what's left after the offset ...
            lda         #PSG_REGS
            sbc         TASK_INBOX + RQ_OFFSET
            bcc         @end
            beq         @end
            sta         r2
            stz         r2 + 1
            lda         TASK_INBOX + RQ_COUNT + 1           ;   or the count, if that's less
            bne         :+
            lda         TASK_INBOX + RQ_COUNT
            cmp         r2
            bcs         :+
            sta         r2
:
            clc
            lda         #<psg
            adc         TASK_INBOX + RQ_OFFSET
            sta         r0
            lda         #>psg
            adc         #0
            sta         r0 + 1
            jsr         srv_toclient
@end:
            clc
            rts

@write:
            jsr         counted
@part:
            jsr         part
            beq         @end
            LDR         r0, iobuf
            jsr         CLIENT_READ
            lda         r2 + 1                              ; Its pairs (256 bytes: 128)
            lsr
            lda         r2
            ror
            beq         @parted
            sta         n
            stz         t                                   ; t: $FF, to the chip too (ADDR1 at the PSG, no
            lda         claimer                             ;   increment); 0, the chip's claimed
            bne         :+
            dec         t
            lda         blinking                            ; (ADDR1 borrowed: the blink stopped meanwhile)
            sta         a1_was
            stz         blinking
            lda         #VERA_CTRL_ADDRSEL
            sta         VERA_CTRL
            lda         #>PSG_ADDR
            sta         VERA_ADDR_M
            lda         #1
            sta         VERA_ADDR_H
:
            ldy         #0
@pair:
            ldx         iobuf,Y
            cpx         #PSG_REGS
            bcs         @next
            lda         iobuf + 1,Y
            sta         psg,X
            bit         t
            bpl         @next
            txa
            ora         #<PSG_ADDR
            sta         VERA_ADDR_L
            lda         psg,X
            sta         VERA_DATA1
@next:
            iny
            iny
            dec         n
            bne         @pair
            bit         t
            bpl         @parted
            jsr         a1_back
@parted:
            jsr         parted
            bra         @part

; /pcm: a write: below AFLOW's mark (a quarter full), its bytes into the PCM FIFO, the first 3K unchecked, then as
; many as it has room for (FULL looked at before each): a short write, the kernel sending the rest in its next
; request.  Above the mark: E_AGAIN (none taken), the writer waiting for the next frame's event; so the requests come
; three quarters of the FIFO at a time, not a byte or two as it drains (the kernel goes on while a server takes any).
; While another task has the chip claimed: E_AGAIN, till the release
h_pcm:
            cmp         #R_WRITE
            beq         :+
            clc
            rts
:
            jsr         others
            bcc         :+
            lda         #E_AGAIN
            rts
:
            jsr         counted
            lda         VERA_ISR                            ; Above a quarter full: none yet
            and         #VERA_IRQ_AFLOW
            bne         :+
            lda         #E_AGAIN
            sec
            rts
:
            lda         #PCM_FAST                           ; t: the parts that fit unchecked
            sta         t
@part:
            jsr         part
            beq         @end
            LDR         r0, iobuf
            jsr         CLIENT_READ
            ldy         #0
            lda         t
            beq         @check
            dec         t
@fast:
            lda         iobuf,Y
            sta         VERA_AUDIO_DATA
            iny
            cpy         r2                                  ; (r2 0: 256)
            bne         @fast
            bra         @parted

@check:
            bit         VERA_AUDIO_CTRL                     ; (Bit 7: full)
            bmi         @full
            lda         iobuf,Y
            sta         VERA_AUDIO_DATA
            iny
            cpy         r2
            bne         @check
@parted:
            jsr         parted
            bra         @part

@full:                                                      ; Full: what went in, or none (E_AGAIN)
            tya
            clc
            adc         done
            sta         TASK_INBOX + RQ_DONE
            lda         done + 1
            adc         #0
            sta         TASK_INBOX + RQ_DONE + 1
            ora         TASK_INBOX + RQ_DONE
            bne         @end
            lda         #E_AGAIN
            sec
            rts

@end:
            clc
            rts

; A pcmctl command's say: the PCM's task's, or anyone's while no task has /pcm.  OUT: C = 1, .A = E_BUSY: another
; task has it.  Sets owner.  Modifies .A, .X
pcm_may:
            ldx         z:srv_fid
            lda         srv_fid_aux,X
            sta         owner
            lda         pcm_owner
            beq         :+
            cmp         owner
            beq         :+
            lda         #E_BUSY
            sec
            rts
:
            clc
            rts

; The PCM's format, volume and rate to the chip (another task's claim: as it ends).  OUT: C = 0.  Modifies .A
pcm_apply:
            lda         claimer
            beq         :+
            cmp         owner
            bne         @done
:
            lda         pcm_ctl
            sta         VERA_AUDIO_CTRL
            lda         pcm_rate
            sta         VERA_AUDIO_RATE
@done:
            clc
            rts

; The command's first word a number?  OUT: C = 0 yes; C = 1, .A = E_INVAL, no (or none)
pcm_num:
            lda         z:srv_argn
            beq         @inval
            lda         srv_argp
            sta         z:srv_p
            lda         srv_argp + 1
            sta         z:srv_p + 1
            lda         (srv_p)
            cmp         #'-'
            beq         @inval
            lda         srv_nan
            lsr
            bcs         @inval
            rts

@inval:
            lda         #E_INVAL
            sec
            rts

; rate HZ: AUDIO_RATE the nearest, (HZ + 190) / 381 (128 at most; under 191 Hz, 0: stopped)
p_rate:
            jsr         pcm_may
            bcs         @done
            jsr         pcm_num
            bcs         @done
            clc
            lda         srv_arg
            adc         #<(PCM_STEP / 2)
            sta         t
            lda         srv_arg + 1
            adc         #>(PCM_STEP / 2)
            sta         t + 1
            ldx         #128
            bcs         @have                               ; (Past 65,535: the most)
            ldx         #0
@step:
            sec
            lda         t
            sbc         #<PCM_STEP
            tay
            lda         t + 1
            sbc         #>PCM_STEP
            bcc         @have
            sta         t + 1
            sty         t
            inx
            cpx         #128
            bcc         @step
@have:
            stx         pcm_rate
            jmp         pcm_apply

@done:
            rts

; bits 8 | 16
p_bits:
            jsr         pcm_may
            bcs         @done
            jsr         pcm_num
            bcs         @done
            lda         srv_arg + 1
            bne         @inval
            lda         srv_arg
            cmp         #8
            beq         @eight
            cmp         #16
            bne         @inval
            lda         pcm_ctl
            ora         #PCM_16
            bra         @set

@eight:
            lda         pcm_ctl
            and         #<~PCM_16
@set:
            sta         pcm_ctl
            jmp         pcm_apply

@inval:
            jmp         inval

@done:
            rts

; mono, stereo
p_mono:
            jsr         pcm_may
            bcs         :+
            lda         pcm_ctl
            and         #<~PCM_STEREO
            sta         pcm_ctl
            jmp         pcm_apply
:
            rts

p_stereo:
            jsr         pcm_may
            bcs         :+
            lda         pcm_ctl
            ora         #PCM_STEREO
            sta         pcm_ctl
            jmp         pcm_apply
:
            rts

; volume N (0-15)
p_volume:
            jsr         pcm_may
            bcs         @done
            jsr         pcm_num
            bcs         @done
            lda         srv_arg + 1
            bne         @inval
            lda         srv_arg
            cmp         #16
            bcs         @inval
            sta         t
            lda         pcm_ctl
            and         #PCM_16 | PCM_STEREO
            ora         t
            sta         pcm_ctl
            jmp         pcm_apply

@inval:
            jmp         inval

@done:
            rts

; reset: the FIFO emptied (what's in it not played)
p_reset:
            jsr         pcm_may
            bcs         @done
            lda         claimer
            beq         :+
            cmp         owner
            bne         @ok
:
            lda         pcm_ctl
            ora         #PCM_RESET
            sta         VERA_AUDIO_CTRL
@ok:
            clc
@done:
            rts

; drain: answered when the FIFO's empty (E_AGAIN till then: the writer waits for the frames' event; v0.9 has no
; empty flag: below a quarter full); at once if it's stopped.  Another task's claim: E_AGAIN, till it ends
p_drain:
            jsr         others
            bcs         @wait
            lda         pcm_rate
            beq         @done
            lda         version
            cmp         #$FF
            beq         @v09
            bit         VERA_AUDIO_CTRL                     ; (Bit 6: empty)
            bvs         @done
            bra         @wait

@v09:
            lda         VERA_ISR
            and         #VERA_IRQ_AFLOW
            bne         @done
@wait:
            lda         #E_AGAIN
            sec
            rts

@done:
            clc
            rts

; pcmctl's state: rate (in Hz: AUDIO_RATE * 381 + its half less its 32nd, as 48,828.125 / 128 has it), bits, mono or
; stereo, volume, claimed
gen_pcm:
            stz         t                                   ; The rate in Hz
            stz         t + 1
            ldx         pcm_rate
            beq         @hz
:
            clc
            lda         t
            adc         #<PCM_STEP
            sta         t
            lda         t + 1
            adc         #>PCM_STEP
            sta         t + 1
            dex
            bne         :-
            lda         pcm_rate
            lsr
            clc
            adc         t
            sta         t
            bcc         :+
            inc         t + 1
:
            lda         pcm_rate
            lsr
            lsr
            lsr
            lsr
            lsr
            sta         n
            sec
            lda         t
            sbc         n
            sta         t
            bcs         @hz
            dec         t + 1
@hz:
            lda         #<s_rate_sp
            ldx         #>s_rate_sp
            jsr         srv_tputs
            lda         t
            ldx         t + 1
            jsr         srv_tputdec
            lda         #<s_nl_bits
            ldx         #>s_nl_bits
            jsr         srv_tputs
            ldy         #8
            lda         pcm_ctl
            and         #PCM_16
            beq         :+
            ldy         #16
:
            tya
            ldx         #0
            jsr         srv_tputdec
            lda         #LF
            jsr         srv_tputc
            lda         pcm_ctl
            and         #PCM_STEREO
            bne         :+
            lda         #<s_mono
            ldx         #>s_mono
            bra         :++
:
            lda         #<s_stereo
            ldx         #>s_stereo
:
            jsr         srv_tputs
            lda         #<s_nl_volume
            ldx         #>s_nl_volume
            jsr         srv_tputs
            lda         pcm_ctl
            and         #$0F
            ldx         #0
            jsr         srv_tputdec
            lda         #<s_nl_claimed
            ldx         #>s_nl_claimed
            jsr         srv_tputs
            lda         pcm_owner
            beq         :+
            lda         #' '
            jsr         srv_tputc
            lda         pcm_owner
            dec         a
            ldx         #0
            jsr         srv_tputdec
:
            lda         #LF
            jsr         srv_tputc
            clc
            rts

; /frame: a read: the next frame (since this fid's last), then the frames counted; none yet: E_AGAIN (the irq
; entry's event, every frame).  IN: .X = the fid
h_frame:
            cmp         #R_READ
            beq         :+
            clc
            rts
:
            lda         frames                              ; (Its low byte: one look, as the irq entry changes it)
            cmp         fframe,X
            bne         :+
            lda         #E_AGAIN
            sec
            rts
:
            sta         fframe,X
            php                                             ; The count: its text
            sei
            ldx         #3
:
            lda         frames,X
            sta         num,X
            dex
            bpl         :-
            plp
            stz         z:srv_tlen
            jsr         tputdec32
            lda         #LF
            jsr         srv_tputc
            stz         TASK_INBOX + RQ_DONE                ; Its text whole, whatever the offset (an event)
            stz         TASK_INBOX + RQ_DONE + 1
            lda         z:srv_tlen
            sta         r2
            stz         r2 + 1
            lda         TASK_INBOX + RQ_COUNT + 1
            bne         :+
            lda         TASK_INBOX + RQ_COUNT
            cmp         r2
            bcs         :+
            sta         r2
:
            LDR         r0, srv_text
            jsr         srv_toclient
            clc
            rts

; /mouse: a read: the mouse, after a change (since this fid's last read: fframe), Plan 9's way; none yet: E_AGAIN
; (/mousein's event).  A write: m X Y, the mouse moved there.  IN: .X = the fid
h_mouse:
            cmp         #R_READ
            beq         @read
            cmp         #R_WRITE
            bne         :+
            jmp         @write
:
            clc
            rts

@read:
            stx         mfid
            lda         fq,X                                ; A change of the buttons queued, not yet read?
            cmp         mq_head
            beq         @now
            lda         mq_head                             ; (More than the queue holds: its oldest)
            sec
            sbc         fq,X
            cmp         #MQ_N + 1
            bcc         :+
            lda         mq_head
            sbc         #MQ_N
            sta         fq,X
:
            lda         fq,X
            inc         fq,X
            and         #MQ_N - 1                           ; Its record: rec
            asl
            sta         mt
            asl
            asl
            adc         mt
            tay
            ldx         #0
:
            lda         mq,Y
            sta         rec,X
            iny
            inx
            cpx         #MREC
            bcc         :-
            bra         @give

@now:                                                       ; Else the mouse now, if it's changed since
            lda         mseq
            cmp         fframe,X
            bne         :+
            lda         #E_AGAIN
            sec
            rts
:
            ldx         #MREC - 1
:
            lda         mx,X
            sta         rec,X
            dex
            bpl         :-
@give:
            ldx         mfid                                ; (Its change: this fid's from now)
            lda         rec + MREC - 1
            sta         fframe,X
            stz         z:srv_tlen
            lda         #'m'
            jsr         srv_tputc
            ldx         #0                                  ; x, y
            jsr         @field16
            ldx         #2
            jsr         @field16
            lda         rec + 4                             ; The buttons
            sta         num
            stz         num + 1
            stz         num + 2
            stz         num + 3
            jsr         tput11
            ldx         #3                                  ; The time
:
            lda         rec + 5,X
            sta         num,X
            dex
            bpl         :-
            jsr         tput11
            jmp         give_event

@field16:                                                   ; (rec + .X's 16 bits)
            lda         rec,X
            sta         num
            lda         rec + 1,X
            sta         num + 1
            stz         num + 2
            stz         num + 3
            jmp         tput11

@write:                                                     ; m X Y
            lda         #<mouse_cmds
            ldx         #>mouse_cmds
            jmp         srv_commands
m_move:
            lda         z:srv_argn
            cmp         #2
            bcc         @inval
            lda         srv_nan
            and         #%00000011
            bne         @inval
            ldx         #3
:
            lda         srv_arg,X
            sta         mx,X
            dex
            bpl         :-
            jsr         m_changed
            clc
            rts

@inval:
            jmp         inval

; srv_text (srv_tlen bytes) to the client whole, whatever the offset (an event's), as much as it asks for
give_event:
            stz         TASK_INBOX + RQ_DONE
            stz         TASK_INBOX + RQ_DONE + 1
            lda         z:srv_tlen
            sta         r2
            stz         r2 + 1
            lda         TASK_INBOX + RQ_COUNT + 1
            bne         :+
            lda         TASK_INBOX + RQ_COUNT
            cmp         r2
            bcs         :+
            sta         r2
:
            LDR         r0, srv_text
            jsr         srv_toclient
            clc
            rts

; num's 32 bits in decimal, right-aligned in 11 columns, then a space, to the text (Plan 9's mouse's fields).
; Modifies .A, .X, .Y, num, mt
tput11:
            ldx         z:srv_tlen                          ; 12 spaces ...
            ldy         #12
            lda         #' '
:
            sta         srv_text,X
            inx
            dey
            bne         :-
            stx         z:srv_tlen
            dex                                             ;   and the digits from the 11th back
            dex
            stx         mt
@digit:
            ldx         #32                                 ; num / 10: the remainder in .A
@high:
            lda         num + 3                             ; (Its high bytes 0, eight bits at a time passed over: a
            bne         @bits                               ;   mouse's place 6,000 cycles of its report's 14,600 less)
            cpx         #9
            bcc         @bits
            lda         num + 2
            sta         num + 3
            lda         num + 1
            sta         num + 2
            lda         num
            sta         num + 1
            stz         num
            txa
            sbc         #8                                  ; (C = 1: cpx's)
            tax
            bra         @high

@bits:
            lda         #0
@bit:
            asl         num
            rol         num + 1
            rol         num + 2
            rol         num + 3
            rol         a
            cmp         #10
            bcc         :+
            sbc         #10
            inc         num
:
            dex
            bne         @bit
            ora         #'0'
            ldx         mt
            sta         srv_text,X
            dec         mt
            lda         num
            ora         num + 1
            ora         num + 2
            ora         num + 3
            bne         @digit
            rts

; mousein's m DX DY B: the mouse moved, its buttons (swapped, with swap on: bits 0 and 2)
mi_move:
            lda         z:srv_argn
            cmp         #3
            bcc         @inval
            lda         srv_nan
            and         #%00000011
            ora         srv_arg + 5                         ; (B: a byte)
            bne         @inval
            clc
            lda         mx
            adc         srv_arg
            sta         mx
            lda         mx + 1
            adc         srv_arg + 1
            sta         mx + 1
            clc
            lda         my
            adc         srv_arg + 2
            sta         my
            lda         my + 1
            adc         srv_arg + 3
            sta         my + 1
            lda         srv_arg + 4
            ldx         mswap
            beq         @buttons
            tay                                             ; (Left for right)
            and         #<~5
            sta         mt
            tya
            and         #1
            asl
            asl
            ora         mt
            sta         mt
            tya
            and         #4
            lsr
            lsr
            ora         mt
@buttons:
            cmp         mb                                  ; (A change of the buttons: queued)
            beq         :+
            ldx         #1
            stx         mq_new
:
            sta         mb
            lda         #1
            sta         ptr_seen
            jsr         m_changed
            clc
            rts

@inval:
            jmp         inval

; The mouse changed: kept on the screen, the time, its readers told, the pointer there.  Modifies .A, .X, .Y
m_changed:
            jsr         m_clamp
            jsr         TICKS                               ; The time: the ticks (their wraps counted) x 5
            sta         mt
            stx         mt + 1
            cmp         mtk                                 ; (Fewer than the last: a wrap)
            txa
            sbc         mtk + 1
            bcs         :+
            inc         mtk + 2
            bne         :+
            inc         mtk + 3
:
            lda         mt
            sta         mtk
            lda         mt + 1
            sta         mtk + 1
            ldx         #3
:
            lda         mtk,X
            sta         mtime,X
            dex
            bpl         :-
            ldy         #2                                  ; (x 4 ...
:
            asl         mtime
            rol         mtime + 1
            rol         mtime + 2
            rol         mtime + 3
            dey
            bne         :-
            clc                                             ;   + 1)
            ldx         #0
            ldy         #4
:
            lda         mtime,X
            adc         mtk,X
            sta         mtime,X
            inx
            dey
            bne         :-
            inc         mseq
            lda         mq_new                              ; A change of the buttons: into the queue
            beq         @told
            stz         mq_new
            lda         mq_head
            and         #MQ_N - 1
            asl
            sta         mt
            asl
            asl
            adc         mt
            tay
            ldx         #0
:
            lda         mx,X
            sta         mq,Y
            iny
            inx
            cpx         #MREC
            bcc         :-
            inc         mq_head
@told:
            inc         TASK_EVENT                          ; (/mouse's readers look again)
            jmp         ptr_place

; The mouse kept on the screen: x 0 to cols x 8 - 1, y 0 to rows x 8 - 1 (as signed numbers).  Modifies .A, .X, mt
m_clamp:
            lda         cols
            ldx         #0
            jsr         @one
            lda         rows
            ldx         #2
@one:
            sta         mt                                  ; mt = .A x 8 - 1
            stz         mt + 1
            asl         mt
            rol         mt + 1
            asl         mt
            rol         mt + 1
            asl         mt
            rol         mt + 1
            lda         mt
            bne         :+
            dec         mt + 1
:
            dec         mt
            lda         mx + 1,X                            ; Below 0: 0
            bpl         :+
            stz         mx,X
            stz         mx + 1,X
            rts
:
            cmp         mt + 1                              ; Past mt: mt
            bcc         @ok
            bne         @max
            lda         mt
            cmp         mx,X
            bcs         @ok
@max:
            lda         mt
            sta         mx,X
            lda         mt + 1
            sta         mx + 1,X
@ok:
            rts

; The pointer (sprite 1) at the mouse: shown (z 3) if it has moved and mousectl's pointer is on, else off.  Nothing
; while the chip's claimed.  Modifies .A, .X
ptr_place:
            lda         claimer
            bne         @done
            lda         #<(SPRITE1 + 2)
            ldx         #>(SPRITE1 + 2)
            jsr         vseek1
            lda         mx
            sta         VERA_DATA0
            lda         mx + 1
            sta         VERA_DATA0
            lda         my
            sta         VERA_DATA0
            lda         my + 1
            sta         VERA_DATA0
            lda         ptr_mode
            and         ptr_seen
            beq         :+
            lda         #Z_FRONT
:
            sta         VERA_DATA0
@done:
            rts

; /keysin: a write, lines of d M C and u M C: a key pressed, or let go (C 0: a modifier).  Read here, not by
; srv_commands: a key comes in the middle of a game's frame, so it's to be quick (a line in a third of the time).  255
; bytes at most, whole lines; E_INVAL at a line that isn't one (those before it are done)
h_keysin:
            cmp         #R_WRITE
            beq         :+
            clc
            rts
:
            jsr         counted
            lda         cnt + 1
            bne         @inval
            jsr         part
            beq         @ok
            LDR         r0, iobuf
            jsr         CLIENT_READ
            ldx         r2
            stz         iobuf,X                             ; (A 0 after them)
            jsr         parted
            ldx         #0
@line:
            lda         iobuf,X
            beq         @ok
            inx
            cmp         #LF
            beq         @line
            sta         num                                 ; num: d or u ...
            cmp         #'d'
            beq         :+
            cmp         #'u'
            bne         @inval
:
            jsr         @number
            bcs         @inval
            cmp         #8
            bcs         @inval
            sta         num + 1                             ;   num + 1: M
            jsr         @number
            bcs         @inval
            ldy         iobuf,X
            beq         :+
            cpy         #LF
            bne         @inval
:
            ldy         num + 1
            sty         kmods
            tay                                             ; (C 0: M alone)
            beq         @line
            phx
            jsr         ki_key
            plx
            bra         @line
@ok:
            clc
            rts

@inval:
            jmp         inval

; Spaces and a number (0-255) at iobuf + .X.  OUT: C = 0, .A = it, .X past it; or C = 1.  Modifies .A, .X, num + 2 on
@number:
            lda         iobuf,X
            cmp         #' '
            bne         @bad
:
            inx
            lda         iobuf,X
            cmp         #' '
            beq         :-
            stz         num + 2
            sec
            sbc         #'0'
            cmp         #10
            bcs         @bad
@digit:
            sta         num + 3
            lda         num + 2
            cmp         #26
            bcs         @bad
            asl                                             ; * 10, and the digit
            asl
            adc         num + 2
            asl
            adc         num + 3
            bcs         @bad
            sta         num + 2
            inx
            lda         iobuf,X
            sec
            sbc         #'0'
            cmp         #10
            bcc         @digit
            lda         num + 2
            clc
            rts
@bad:
            sec
            rts

; The key .A pressed (num: d), or let go.  Modifies .A, .X
ki_key:
            jsr         ki_find
            lda         num
            cmp         #'d'
            bne         @up
            cpx         nheld
            bcc         @done                               ; (Down already: a repeat)
            cpx         #HELD_MAX
            bcs         @done
            lda         num + 2
            sta         held,X
            inc         nheld
@done:
            rts

@up:
            cpx         nheld
            bcs         @done
@shift:
            inx                                             ; Those pressed after it, down one
            cpx         nheld
            bcs         :+
            lda         held,X
            sta         held - 1,X
            bra         @shift
:
            dec         nheld
            rts

; The key .A in held.  OUT: .X = where; or nheld: it isn't.  Keeps .A
ki_find:
            ldx         #0
:
            cpx         nheld
            bcs         @done
            cmp         held,X
            beq         @done
            inx
            bra         :-
@done:
            rts

; /keys: the modifiers' digit, and the keys held
gen_keys:
            lda         kmods
            ora         #'0'
            jsr         srv_tputc
            ldx         #0
:
            cpx         nheld
            bcs         :+
            phx
            lda         held,X
            jsr         srv_tputc
            plx
            inx
            bra         :-
:
            clc
            rts

; mousectl's pointer on | off
c_pointer:
            lda         #<onoff_names
            ldx         #>onoff_names
            jsr         arg_which
            bcs         @done
            sta         ptr_mode
            jsr         ptr_place
            clc
@done:
            rts

; mousectl's swap on | off
c_swap:
            lda         #<onoff_names
            ldx         #>onoff_names
            jsr         arg_which
            bcs         @done
            sta         mswap
            clc
@done:
            rts

; mousectl's state: "pointer on", "swap off"
gen_mousectl:
            lda         #<s_pointer_sp
            ldx         #>s_pointer_sp
            jsr         srv_tputs
            lda         ptr_mode
            ldx         #<onoff_names
            ldy         #>onoff_names
            jsr         tput_name
            lda         #<s_nl_swap
            ldx         #>s_nl_swap
            jsr         srv_tputs
            lda         mswap
            ldx         #<onoff_names
            ldy         #>onoff_names
            jsr         tput_name
            lda         #LF
            jsr         srv_tputc
            clc
            rts

; num's 32 bits in decimal, to the text: each power of ten taken off as often as it goes (a quarter of the time of a
; division by ten a digit: a program's frame loop reads /frame 60 times a second).  Modifies .A, .X, .Y, num
tputdec32:
            ldx         #0
            ldy         #0                                  ; .Y: the digit; its bit 7, a digit's been written
@try:
            lda         num                                 ; Does it go?
            cmp         tens,X
            lda         num + 1
            sbc         tens + 1,X
            lda         num + 2
            sbc         tens + 2,X
            lda         num + 3
            sbc         tens + 3,X
            bcc         @digit
            sta         num + 3                             ; Off (C = 1)
            lda         num
            sbc         tens,X
            sta         num
            lda         num + 1
            sbc         tens + 1,X
            sta         num + 1
            lda         num + 2
            sbc         tens + 2,X
            sta         num + 2
            iny
            bra         @try
@digit:
            tya                                             ; (A leading 0: not written)
            beq         @next
            phx
            ora         #'0'
            and         #$7F
            jsr         srv_tputc
            plx
            ldy         #$80
@next:
            inx
            inx
            inx
            inx
            cpx         #TENS
            bcc         @try
            lda         num                                 ; The units
            ora         #'0'
            jmp         srv_tputc

tens:       .dword      1000000000, 100000000, 10000000, 1000000, 100000, 10000, 1000, 100, 10
TENS        = * - tens

; ****************************************************************************
; ctl

; ctl's state: vera, mode, cursor, border, bitmap, claimed
gen_ctl:
            lda         #<s_vera
            ldx         #>s_vera
            jsr         srv_tputs
            lda         version
            cmp         #$FF
            bne         :+
            lda         #<s_v09
            ldx         #>s_v09
            jsr         srv_tputs
            bra         @mode
:
            ldx         #0
            jsr         srv_tputdec
            lda         #'.'
            jsr         srv_tputc
            lda         version + 1
            ldx         #0
            jsr         srv_tputdec
            lda         #'.'
            jsr         srv_tputc
            lda         version + 2
            ldx         #0
            jsr         srv_tputdec
@mode:
            lda         #<s_nl_mode
            ldx         #>s_nl_mode
            jsr         srv_tputs
            lda         mode
            ldx         #<mode_names
            ldy         #>mode_names
            jsr         tput_name
            lda         #<s_nl_cursor
            ldx         #>s_nl_cursor
            jsr         srv_tputs
            lda         cur_mode
            ldx         #<cursor_names
            ldy         #>cursor_names
            jsr         tput_name
            lda         #<s_nl_border
            ldx         #>s_nl_border
            jsr         srv_tputs
            lda         border
            ldx         #0
            jsr         srv_tputdec
            lda         #<s_nl_bitmap
            ldx         #>s_nl_bitmap
            jsr         srv_tputs
            lda         bitmap
            bne         :+
            lda         #<s_off
            ldx         #>s_off
            jsr         srv_tputs
            bra         @claimed
:
            cmp         #2
            beq         :+
            lda         #<320
            ldx         #>320
            bra         @width
:
            lda         #<640
            ldx         #>640
@width:
            jsr         srv_tputdec
            lda         #' '
            jsr         srv_tputc
            ldx         bmdepth
            lda         depth_bits,X
            ldx         #0
            jsr         srv_tputdec
            lda         bmpal
            beq         @claimed
            lda         #' '
            jsr         srv_tputc
            lda         bmpal
            ldx         #0
            jsr         srv_tputdec
@claimed:
            lda         #<s_nl_text                         ; text on (off)
            ldx         #>s_nl_text
            jsr         srv_tputs
            lda         textoff
            eor         #1
            ldx         #<onoff_names
            ldy         #>onoff_names
            jsr         tput_name
            lda         #<s_nl_output                       ; output vga (ntsc mono 240p ...)
            ldx         #>s_nl_output
            jsr         srv_tputs
            lda         outv
            and         #3
            dec         a
            ldx         #<output_names
            ldy         #>output_names
            jsr         tput_name
            lda         outv
            and         #VERA_DC_CHROMA_OFF
            beq         :+
            lda         #<s_sp_mono
            ldx         #>s_sp_mono
            jsr         srv_tputs
:
            lda         outv
            and         #VERA_DC_240P
            beq         :+
            lda         #<s_sp_240p
            ldx         #>s_sp_240p
            jsr         srv_tputs
:
            lda         #<s_nl_claimed
            ldx         #>s_nl_claimed
            jsr         srv_tputs
            lda         claimer
            beq         @done
            lda         #' '
            jsr         srv_tputc
            lda         claimer
            dec         a
            ldx         #0
            jsr         srv_tputdec
            lda         claim_all
            beq         @done
            lda         #<s_sp_all
            ldx         #>s_sp_all
            jsr         srv_tputs
@done:
            lda         #LF
            jsr         srv_tputc
            clc
            rts

; Name .A of a table of strings (.X/.Y: its pointers) to the text.  Modifies .A, .X, .Y, p
tput_name:
            stx         p
            sty         p + 1
            asl
            tay
            lda         (p),Y
            pha
            iny
            lda         (p),Y
            tax
            pla
            jmp         srv_tputs

; Is word .Y of the command's (0: the first after it) the string .A/.X?  OUT: Z = 1 yes.  Modifies .A, .Y, p, t
arg_is:
            sta         t
            stx         t + 1
            tya
            asl
            tay
            lda         srv_argp,Y
            sta         p
            lda         srv_argp + 1,Y
            sta         p + 1
            ldy         #0
:
            lda         (t),Y
            cmp         (p),Y
            bne         @no
            iny
            cmp         #0
            bne         :-
            rts

@no:
            lda         #1
            rts

; The command's first word, one of a table of strings (.A/.X: its pointers, a 0 after the last)?  OUT: C = 0, .A =
; its index; C = 1, .A = E_INVAL (none of them, or no word).  Modifies .X, .Y, p, t, n
arg_which:
            sta         n
            stx         n + 1
            lda         z:srv_argn
            beq         @inval
            ldx         #0
@next:
            txa
            asl
            tay
            lda         (n),Y
            iny
            ora         (n),Y
            beq         @inval
            phx
            lda         (n),Y
            tax
            dey
            lda         (n),Y
            ldy         #0
            jsr         arg_is
            plx
            cmp         #0                                  ; (arg_is's .A: 0, the same; plx changed Z)
            beq         @found
            inx
            bra         @next

@found:
            txa
            clc
            rts

@inval:
            lda         #E_INVAL
            sec
            rts

; A command that changes the chip: the chip must be the console's (claimed by nobody).  OUT: C = 1, .A = E_BUSY if
; it's claimed.  Modifies .A
console_has:
            lda         claimer
            beq         :+
            lda         #E_BUSY
            sec
            rts
:
            clc
            rts

; output vga | ntsc [mono] [240p] | rgb [240p]: DC_VIDEO's output, with IRQs off (dcv)
c_output:
            jsr         console_has
            bcs         @done
            lda         #<output_names
            ldx         #>output_names
            jsr         arg_which
            bcs         @done
            inc         a                                   ; (VGA 1, NTSC 2, RGB 3)
            sta         pt
            ldy         #1                                  ; Its words after it: mono (NTSC's), 240p (not VGA's)
@word:
            cpy         z:srv_argn
            bcs         @set
            phy
            lda         #<s_mono
            ldx         #>s_mono
            jsr         arg_is
            ply
            cmp         #0                                  ; (arg_is's .A: ply changed Z)
            bne         :+
            lda         pt
            cmp         #VERA_DC_OUT_NTSC
            bne         @inval
            lda         #VERA_DC_CHROMA_OFF
            bra         @flag
:
            phy
            lda         #<s_240p
            ldx         #>s_240p
            jsr         arg_is
            ply
            cmp         #0
            bne         @inval
            lda         pt
            cmp         #VERA_DC_OUT_VGA
            beq         @inval
            lda         #VERA_DC_240P
@flag:
            ora         pt
            sta         pt
            iny
            bra         @word

@set:
            lda         pt
            sta         outv
            php
            sei
            lda         dcv
            and         #$F0
            ora         outv
            sta         dcv
            sta         VERA_DC_VIDEO
            plp
            clc
@done:
            rts

@inval:
            jmp         inval

; mode 80x60 | 80x30 | 40x30
c_mode:
            jsr         console_has
            bcs         @done
            lda         #<mode_names
            ldx         #>mode_names
            jsr         arg_which
            bcs         @done
            sta         mode
            stz         bitmap
            lda         #1                                  ; (The console's next write refused: it paints again)
            sta         t_stale
            jsr         mode_set
            jsr         layer0_off
            lda         #0                                  ; (The text shown again, as the bitmap goes)
            jsr         text_set
            jsr         cls
            jsr         cursor_show
            clc
@done:
            rts

; cursor off | on | blink
c_cursor:
            lda         #<cursor_names
            ldx         #>cursor_names
            jsr         arg_which
            bcs         @done
            sta         cur_mode
            jsr         cursor_show
            clc
@done:
            rts

; border N
c_border:
            jsr         console_has
            bcs         @done
            lda         z:srv_argn
            beq         inval
            lda         srv_arg + 1
            bne         inval
            lda         srv_arg
            sta         border
            sta         VERA_DC_BORDER
            clc
@done:
            rts

inval:
            lda         #E_INVAL
            sec
            rts

; bitmap off | 320 D [P] | 640 D [P]
c_bitmap:
            jsr         console_has
            bcc         :+
            rts
:
            lda         z:srv_argn
            bne         * + 5
            jmp         @inval
            ldy         #0
            lda         #<s_off
            ldx         #>s_off
            jsr         arg_is
            bne         @on
            stz         bitmap
            jsr         layer0_off
            lda         #0                                  ; (The text shown again)
            jsr         text_set
            clc
            rts

@on:
            lda         z:srv_argn
            cmp         #2
            bcc         @inval
            ldx         #1                                  ; 320 or 640
            lda         srv_arg + 1
            cmp         #>320
            bne         :+
            lda         srv_arg
            cmp         #<320
            beq         @w
:
            ldx         #2
            lda         srv_arg + 1
            cmp         #>640
            bne         @inval
            lda         srv_arg
            cmp         #<640
            bne         @inval
@w:
            lda         srv_arg + 3                         ; The depth: 1, 2, 4 or 8
            bne         @inval
            ldy         #3
            lda         srv_arg + 2
:
            cmp         depth_bits,Y
            beq         :+
            dey
            bpl         :-
            bra         @inval
:
            cpx         #2                                  ; (640 across: 1 or 2 bits a pixel, as 4 and 8 would be
            bne         :+                                  ;   more than the program's 108K of VRAM)
            cpy         #2
            bcs         @inval
:
            lda         z:srv_argn                          ; Its palette offset, if it's given
            cmp         #3
            lda         #0
            bcc         :+
            lda         srv_arg + 5
            bne         @inval
            lda         srv_arg + 4
            cmp         #16
            bcs         @inval
:
            sta         bmpal
            sty         bmdepth
            stx         bitmap
            lda         #1                                  ; (The console's next write refused: it paints again)
            sta         t_stale
            jsr         layer0_set
            jsr         mode_set
            php
            sei
            lda         dcv
            ora         #VERA_DC_LAYER0
            sta         dcv
            sta         VERA_DC_VIDEO
            plp
            jsr         cls
            jsr         cursor_show
            clc
@done:
            rts

@inval:
            jmp         inval

; Layer 0 off.  Modifies .A
layer0_off:
            php
            sei
            lda         dcv
            and         #<~VERA_DC_LAYER0
            sta         dcv
            sta         VERA_DC_VIDEO
            plp
            rts

; text off | on: layer 1, the console's text, hidden or shown (the console runs on under it)
c_textlayer:
            jsr         console_has
            bcs         @done
            lda         #<onoff_names
            ldx         #>onoff_names
            jsr         arg_which
            bcs         @done
            eor         #1                                  ; (off 0, on 1: textoff 1, 0)
            jsr         text_set
            clc
@done:
            rts

; textoff = .A (0 or 1): layer 1 on or off in DC_VIDEO, the cursor shown or hidden with it.  Modifies .A, .X
text_set:
            sta         textoff
            php
            sei
            lda         dcv
            ora         #VERA_DC_LAYER1
            ldx         textoff
            beq         :+
            and         #<~VERA_DC_LAYER1
:
            sta         dcv
            sta         VERA_DC_VIDEO
            plp
            jmp         cursor_show

; claim, claim all: the chip the writer's (E_BUSY if it's another's)
c_claim:
            jsr         others
            bcs         @done
            stz         claim_all
            lda         z:srv_argn
            beq         :+
            ldy         #0
            lda         #<s_all
            ldx         #>s_all
            jsr         arg_is
            bne         @inval
            lda         #1
            sta         claim_all
:
            lda         claimer                             ; (Its own already: as it is, all if it says so now)
            bne         @ok
            lda         #PAL_REGION                         ; The console's colours and font as they are, for the
            jsr         keep                                ;   release
            lda         #FONT_REGION
            jsr         keep
            php                                             ; The blink stopped, the cursor off (its sprite's z 0)
            sei
            stz         blinking
            plp
            lda         #<(SPRITE0 + 6)
            ldx         #>(SPRITE0 + 6)
            jsr         vseek1
            stz         VERA_DATA0
            stz         bz
            lda         #<(SPRITE1 + 6)                     ; (And the pointer: the claimer's to draw)
            ldx         #>(SPRITE1 + 6)
            jsr         vseek1
            stz         VERA_DATA0
            lda         owner
            sta         claimer
@ok:
            clc
@done:
            rts

@inval:
            jmp         inval

; The console's own put away (keep: VRAM read) or back (put_back: written): .A = PAL_REGION, its 16 colours, or
; FONT_REGION, its font.  Modifies .A, .X, .Y, p, n
put_back:
            sec
            .byte       $24                                 ; (bit zp: over the clc)
keep:
            clc
            php
            tax                                             ; (.X: 0 or 1)
            lda         kept_vl,X
            pha
            lda         kept_vm,X
            tay
            lda         kept_rl,X
            sta         p
            lda         kept_rh,X
            sta         p + 1
            lda         kept_n,X
            sta         n
            pla
            phx
            phy
            plx
            jsr         vseek1
            plx
            ldy         #0
            plp
            bcs         @out
:
            lda         VERA_DATA0
            sta         (p),Y
            iny
            tya
            cmp         kept_b,X
            bne         :-
            inc         p + 1
            dec         n
            bne         :-
            rts
@out:
            lda         (p),Y
            sta         VERA_DATA0
            iny
            tya
            cmp         kept_b,X
            bne         @out
            inc         p + 1
            dec         n
            bne         @out
            rts

; colours RGB...: the console's from 0 on, three hex digits each (16 at most; the rest as they are)
c_colours:
            jsr         console_has
            bcs         @done
            lda         z:srv_argn
            beq         @inval
            MOVR        p, srv_argp
            ldy         #0                                  ; Digits, and in threes?
            ldx         #0
@check:
            lda         (p),Y
            beq         @end
            jsr         hexdigit
            bcs         @inval
            iny
            inx
            cpx         #3
            bcc         @check
            ldx         #0
            bra         @check
@end:
            cpx         #0
            bne         @inval
            cpy         #3
            bcc         @inval
            cpy         #16 * 3 + 1
            bcs         @inval
            lda         #<PAL_ADDR
            ldx         #>PAL_ADDR
            jsr         vseek1
            ldy         #0
@colour:
            lda         (p),Y                               ; R G B: $GB, $0R
            beq         @ok
            jsr         hexdigit
            tax
            iny
            lda         (p),Y
            jsr         hexdigit
            asl
            asl
            asl
            asl
            sta         n
            iny
            lda         (p),Y
            jsr         hexdigit
            ora         n
            sta         VERA_DATA0
            stx         VERA_DATA0
            iny
            bra         @colour
@ok:
            clc
@done:
            rts
@inval:
            jmp         inval

; .A, a hex digit's character: its value.  OUT: C = 1: it isn't one.  Keeps .X, .Y
hexdigit:
            sec
            sbc         #'0'
            cmp         #10
            bcc         @ok
            ora         #$20                                ; (Small letters: 'a' - '0' = $31)
            sbc         #$31
            cmp         #6
            bcs         @done
            adc         #10
@ok:
            clc
@done:
            rts

; release: the chip the console's again (the claimer's; nobody's: nothing)
c_release:
            jsr         others
            bcs         :+
            jsr         release
            clc
:
            rts

; reset: the chip set up for the console again, the screen cleared (E_BUSY if it's claimed)
c_reset:
            jsr         console_has
            bcs         :+
            stz         textoff                             ; (The text shown again)
            jsr         setup_all
            jsr         irq_on
            jsr         cursor_show
            lda         #1                                  ; (The console's next write refused: it paints again)
            sta         t_stale
            clc
:
            rts

; The claim ended: the chip set up for the console (its font and map too after claim all: the claimer may have had
; all of VRAM), its colours and font as they were at the claim; the console paints its window there again (its writes were refused).  Modifies .A, .X, .Y, p, t, n,
; va
release:
            lda         claimer
            beq         @done
            stz         claimer
            lda         #1                                  ; (The console's next write refused: it paints again)
            sta         t_stale
            lda         claim_all
            beq         :+
            jsr         setup_all
            lda         #FONT_REGION
            jsr         put_back
            bra         @set
:
            jsr         setup
@set:
            lda         #PAL_REGION
            jsr         put_back
            jsr         irq_on
            jsr         cursor_show
@done:
            rts

; ****************************************************************************
; srvlib's hooks

; A fid made: its task's (R_OPEN: the client; R_DUP: the old fid's), counted; a /frame's last frame now's.  IN: .X =
; the fid.  Keeps .X
opened:
            lda         z:srv_rq
            cmp         #R_OPEN
            bne         :+
            lda         TASK_INBOX + RQ_CLIENT
            inc         a
            sta         srv_fid_aux,X
:
            lda         srv_fid_entry,X                     ; /pcm: one task's at a time (another's: E_BUSY, before
            cmp         #E_PCM                              ;   it's counted)
            bne         @count
            lda         pcm_owner
            beq         :+
            cmp         srv_fid_aux,X
            beq         :+
            lda         #E_BUSY
            sec
            rts
:
            lda         srv_fid_aux,X
            sta         pcm_owner
            inc         pcm_refs
@count:
            ldy         srv_fid_aux,X
            lda         refs - 1,Y
            inc         a
            sta         refs - 1,Y
            lda         frames
            sta         fframe,X
            lda         srv_fid_entry,X                     ; (A /mouse's: its first read at once, the queue's
            cmp         #E_MOUSE                            ;   changes from now)
            bne         :+
            lda         mseq
            dec         a
            sta         fframe,X
            lda         mq_head
            sta         fq,X
:
            clc
            rts

; A fid forgotten: its task's count down; with its last, its claim ended.  IN: .X = the fid
clunked:
            lda         z:srv_e                             ; (/pcm's last: nobody's)
            cmp         #E_PCM
            bne         :+
            dec         pcm_refs
            bne         :+
            stz         pcm_owner
:
            ldy         srv_fid_aux,X
            beq         @done
            lda         refs - 1,Y
            beq         @done
            dec         a
            sta         refs - 1,Y
            bne         @done
            cpy         claimer
            bne         @done
            jsr         release
@done:
            clc
            rts

; A stat record made: the files' lengths (the VRAM's regions'; term's: rows x (cols + 1); psg's, 64)
stat:
            lda         z:srv_e
            cmp         #E_TERM
            bne         @vram
            stz         t
            stz         t + 1
            ldx         rows
@add:
            sec                                             ; (+ cols + 1)
            lda         t
            adc         cols
            sta         t
            lda         t + 1
            adc         #0
            sta         t + 1
            dex
            bne         @add
            lda         t
            sta         srv_stat + SR_LENGTH
            lda         t + 1
            sta         srv_stat + SR_LENGTH + 1
            rts

@vram:
            cmp         #E_PSG
            bne         :+
            lda         #PSG_REGS
            sta         srv_stat + SR_LENGTH
            rts
:
            cmp         #E_VRAM
            bcc         @done
            cmp         #E_FRAME
            bcs         @done
            ldy         #SE_AUX
            lda         (srv_ent),Y
            asl
            asl
            asl
            tax
            lda         regions + 4,X
            sta         srv_stat + SR_LENGTH
            lda         regions + 5,X
            sta         srv_stat + SR_LENGTH + 1
            lda         regions + 6,X
            sta         srv_stat + SR_LENGTH + 2
@done:
            rts

; ****************************************************************************
.rodata

srv_tree:
            SRV_ENTRY   s_root,    $FF, SK_DIR,  0,          SM_READ,            0      ; 0
            SRV_ENTRY   s_ctl,     0,   SK_CTL,  ctl_cmds,   SM_READ | SM_WRITE, 11     ; 1 (reads as 11)
            SRV_ENTRY   s_term,    0,   SK_DATA, h_term,     SM_READ | SM_WRITE, 0      ; 2 (E_TERM)
            SRV_ENTRY   s_vram,    0,   SK_DATA, h_vram,     SM_READ | SM_WRITE, 0      ; 3 (E_VRAM: region 0)
            SRV_ENTRY   s_pal,     0,   SK_DATA, h_vram,     SM_READ | SM_WRITE, 1      ; 4
            SRV_ENTRY   s_sprites, 0,   SK_DATA, h_vram,     SM_READ | SM_WRITE, 2      ; 5
            SRV_ENTRY   s_font,    0,   SK_DATA, h_vram,     SM_READ | SM_WRITE, 3      ; 6
            SRV_ENTRY   s_frame,   0,   SK_DATA, h_frame,    SM_READ,            0      ; 7 (E_FRAME)
            SRV_ENTRY   s_psg,     0,   SK_DATA, h_psg,      SM_READ | SM_WRITE, 0      ; 8 (E_PSG)
            SRV_ENTRY   s_pcm,     0,   SK_DATA, h_pcm,      SM_WRITE,           0      ; 9 (E_PCM)
            SRV_ENTRY   s_pcmctl,  0,   SK_CTL,  pcm_cmds,   SM_READ | SM_WRITE, 12     ; 10 (reads as 12)
            SRV_ENTRY   s_ctl,     $FE, SK_TEXT, gen_ctl,    SM_READ,            0      ; 11 (ctl's state)
            SRV_ENTRY   s_pcmctl,  $FE, SK_TEXT, gen_pcm,    SM_READ,            0      ; 12 (pcmctl's)
            SRV_ENTRY   s_mouse,   0,   SK_DATA, h_mouse,    SM_READ | SM_WRITE, 0      ; 13 (E_MOUSE)
            SRV_ENTRY   s_mousein, 0,   SK_CTL,  mousein_cmds, SM_WRITE,         0      ; 14
            SRV_ENTRY   s_mousectl, 0,  SK_CTL,  mousectl_cmds, SM_READ | SM_WRITE, 16  ; 15 (reads as 16)
            SRV_ENTRY   s_mousectl, $FE, SK_TEXT, gen_mousectl, SM_READ,         0      ; 16 (mousectl's)
            SRV_ENTRY   s_draw,    0,   SK_CTL,  draw_cmds,  SM_READ | SM_WRITE, 18     ; 17 (E_DRAW; reads as 18)
            SRV_ENTRY   s_draw,    $FE, SK_TEXT, gen_draw,   SM_READ,            0      ; 18 (draw's)
            SRV_ENTRY   s_keys,    0,   SK_TEXT, gen_keys,   SM_READ,            0      ; 19
            SRV_ENTRY   s_keysin,  0,   SK_DATA, h_keysin,   SM_WRITE,           0      ; 20
            .word       0

ctl_cmds:
            .word       s_mode, c_mode
            .word       s_cursor, c_cursor
            .word       s_border, c_border
            .word       s_bitmap, c_bitmap
            .word       s_claim, c_claim
            .word       s_release, c_release
            .word       s_reset, c_reset
            .word       s_output, c_output
            .word       s_text, c_textlayer
            .word       s_colours, c_colours
            .word       0

; What keep and put_back move: the colours, the font: where in VRAM (bit 16 set), in RAM, the bytes a page (0: 256), pages
kept_vl:    .byte       <PAL_ADDR, <FONT_ADDR
kept_vm:    .byte       >PAL_ADDR, >FONT_ADDR
kept_rl:    .byte       <conpal, <confont
kept_rh:    .byte       >conpal, >confont
kept_b:     .byte       32, 0
kept_n:     .byte       1, 8

mouse_cmds:                                                 ; (h_mouse's: mouse, written)
            .word       s_m, m_move
            .word       0

mousein_cmds:
            .word       s_m, mi_move
            .word       0

draw_cmds:
            .word       s_pen, c_pen
            .word       s_plot, c_plot
            .word       s_line, c_line
            .word       s_box, c_box
            .word       s_bar, c_bar
            .word       s_circle, c_circle
            .word       s_disc, c_disc
            .word       s_clear, c_clear
            .word       s_text, c_text
            .word       0

mousectl_cmds:
            .word       s_pointer, c_pointer
            .word       s_swap, c_swap
            .word       0

pcm_cmds:
            .word       s_rate, p_rate
            .word       s_bits, p_bits
            .word       s_mono, p_mono
            .word       s_stereo, p_stereo
            .word       s_volume, p_volume
            .word       s_reset, p_reset
            .word       s_drain, p_drain
            .word       0

; The VRAM's regions (vram, pal, sprites, font): start (3 bytes), <> 0 the sprites', length (3 bytes), a byte spare
regions:
            .byte       $00, $00, $00, 0, $00, $00, $02, 0  ; vram: $00000, 128K
            .byte       $00, $FA, $01, 0, $00, $02, $00, 0  ; pal: $1FA00, 512
            .byte       $00, $FC, $01, 1, $00, $04, $00, 0  ; sprites: $1FC00, 1024
            .byte       $00, $F0, $01, 0, $00, $08, $00, 0  ; font: $1F000, 2048

; The DEC Special Graphics (glyphs $00-$1F) as /term's reads give them: the console's /text's ASCII (cons's vt.s,
; dec_ascii; ISO-8859-15)
dec_text:   .byte       ' ', '*', '#', 'H', 'F', 'C', 'L', $B0, $B1, 'N', 'V', '+', '+', '+', '+', '+'
            .byte       '-', '-', '-', '-', '_', '+', '+', '+', '+', '|', '<', '>', 'p', '#', $A3, $B7

; CSI's finals, and what they do
csi_final:
            .byte       "ABCDEFGdHfJKmsuhlr", 0
csi_go:
            .word       csi_up, csi_down, csi_right, csi_left, csi_next, csi_prev, csi_col, csi_row, csi_pos
            .word       csi_pos, csi_ed, csi_el, csi_sgr, save_cursor, restore_cursor, csi_set, csi_reset, csi_region

; The modes: their names, columns, rows, scales
mode_names:
            .word       s_80x60, s_80x30, s_40x30, 0
mode_cols:  .byte       80, 80, 40
mode_rows:  .byte       60, 30, 30
mode_hs:    .byte       128, 128, 64
mode_vs:    .byte       128, 64, 64
cursor_names:
            .word       s_off, s_on, s_blink, 0
onoff_names:
            .word       s_off, s_on, 0
output_names:
            .word       s_vga, s_ntsc, s_rgb, 0
depth_bits: .byte       1, 2, 4, 8

; Sprite 0, the cursor: its image at $1F800 (4 bits a pixel), z 3 (in front), 8 x 8, palette offset 0
cursor_attr:
            .byte       <(CURSOR_ADDR >> 5), ((CURSOR_ADDR | $10000) >> 13) & $0F, 0, 0, 0, 0, $0C, $00
; Its image: an underline in colour 15 (its rows 6 and 7)
cursor_img:
            .res        24, 0
            .res        8, $FF

; Sprite 1, the mouse's pointer: its image at $1F820 (4 bits a pixel), off till it's placed (ptr_place), 16 x 16,
; palette offset 1 (its colours 16 + n: the grey ramp's, 17 near black, 31 white)
pointer_attr:
            .byte       <(POINTER_ADDR >> 5), ((POINTER_ADDR | $10000) >> 13) & $0F, 0, 0, 0, 0, 0, $51
; Its image: an arrow, its tip at (0, 0) (the mouse's place): an outline in 1, filled with 15
pointer_img:
            .byte       $10, $00, $00, $00, $00, $00, $00, $00  ; X...............
            .byte       $11, $00, $00, $00, $00, $00, $00, $00  ; XX..............
            .byte       $1F, $10, $00, $00, $00, $00, $00, $00  ; X#X.............
            .byte       $1F, $F1, $00, $00, $00, $00, $00, $00  ; X##X............
            .byte       $1F, $FF, $10, $00, $00, $00, $00, $00  ; X###X...........
            .byte       $1F, $FF, $F1, $00, $00, $00, $00, $00  ; X####X..........
            .byte       $1F, $FF, $FF, $10, $00, $00, $00, $00  ; X#####X.........
            .byte       $1F, $FF, $FF, $F1, $00, $00, $00, $00  ; X######X........
            .byte       $1F, $FF, $FF, $FF, $10, $00, $00, $00  ; X#######X.......
            .byte       $1F, $FF, $FF, $FF, $F1, $00, $00, $00  ; X########X......
            .byte       $1F, $FF, $FF, $11, $11, $10, $00, $00  ; X#####XXXXX.....
            .byte       $1F, $F1, $FF, $10, $00, $00, $00, $00  ; X##X##X.........
            .byte       $1F, $10, $1F, $F1, $00, $00, $00, $00  ; X#X.X##X........
            .byte       $11, $00, $1F, $F1, $00, $00, $00, $00  ; XX..X##X........
            .byte       $10, $00, $01, $FF, $10, $00, $00, $00  ; X....X##X.......
            .byte       $00, $00, $00, $11, $00, $00, $00, $00  ; ......XX........

; The console's palette ($GB, $0R each): 0-15 the ANSI colours (conio's 0-15), 16-255 the VERA's own
palette:
            .byte       $00, $00, $00, $0A, $A0, $00, $50, $0A, $0A, $00, $0A, $0A, $AA, $00, $AA, $0A
            .byte       $55, $05, $55, $0F, $F5, $05, $F5, $0F, $5F, $05, $5F, $0F, $FF, $05, $FF, $0F
            .byte       $00, $00, $11, $01, $22, $02, $33, $03, $44, $04, $55, $05, $66, $06, $77, $07
            .byte       $88, $08, $99, $09, $AA, $0A, $BB, $0B, $CC, $0C, $DD, $0D, $EE, $0E, $FF, $0F
            .byte       $11, $02, $33, $04, $44, $06, $66, $08, $88, $0A, $99, $0C, $BB, $0F, $11, $02
            .byte       $22, $04, $33, $06, $44, $08, $55, $0A, $66, $0C, $77, $0F, $00, $02, $11, $04
            .byte       $11, $06, $22, $08, $22, $0A, $33, $0C, $33, $0F, $00, $02, $00, $04, $00, $06
            .byte       $00, $08, $00, $0A, $00, $0C, $00, $0F, $21, $02, $43, $04, $64, $06, $86, $08
            .byte       $A8, $0A, $C9, $0C, $EB, $0F, $11, $02, $32, $04, $53, $06, $74, $08, $95, $0A
            .byte       $B6, $0C, $D7, $0F, $10, $02, $31, $04, $51, $06, $62, $08, $82, $0A, $A3, $0C
            .byte       $C3, $0F, $10, $02, $30, $04, $40, $06, $60, $08, $80, $0A, $90, $0C, $B0, $0F
            .byte       $21, $01, $43, $03, $64, $05, $86, $07, $A8, $09, $C9, $0B, $FB, $0D, $21, $01
            .byte       $42, $03, $63, $04, $84, $06, $A5, $08, $C6, $09, $F7, $0B, $20, $01, $41, $02
            .byte       $61, $04, $82, $05, $A2, $06, $C3, $08, $F3, $09, $20, $01, $40, $02, $60, $03
            .byte       $80, $04, $A0, $05, $C0, $06, $F0, $07, $21, $01, $43, $03, $65, $04, $86, $06
            .byte       $A8, $08, $CA, $09, $FC, $0B, $21, $01, $42, $02, $64, $03, $85, $04, $A6, $05
            .byte       $C8, $06, $F9, $07, $20, $00, $41, $01, $62, $01, $83, $02, $A4, $02, $C5, $03
            .byte       $F6, $03, $20, $00, $41, $00, $61, $00, $82, $00, $A2, $00, $C3, $00, $F3, $00
            .byte       $22, $01, $44, $03, $66, $04, $88, $06, $AA, $08, $CC, $09, $FF, $0B, $22, $01
            .byte       $44, $02, $66, $03, $88, $04, $AA, $05, $CC, $06, $FF, $07, $22, $00, $44, $01
            .byte       $66, $01, $88, $02, $AA, $02, $CC, $03, $FF, $03, $22, $00, $44, $00, $66, $00
            .byte       $88, $00, $AA, $00, $CC, $00, $FF, $00, $12, $01, $34, $03, $56, $04, $68, $06
            .byte       $8A, $08, $AC, $09, $CF, $0B, $12, $01, $24, $02, $46, $03, $58, $04, $6A, $05
            .byte       $8C, $06, $9F, $07, $02, $00, $14, $01, $26, $01, $38, $02, $4A, $02, $5C, $03
            .byte       $6F, $03, $02, $00, $14, $00, $16, $00, $28, $00, $2A, $00, $3C, $00, $3F, $00
            .byte       $12, $01, $34, $03, $46, $05, $68, $07, $8A, $09, $9C, $0B, $BF, $0D, $12, $01
            .byte       $24, $03, $36, $04, $48, $06, $5A, $08, $6C, $09, $7F, $0B, $02, $01, $14, $02
            .byte       $16, $04, $28, $05, $2A, $06, $3C, $08, $3F, $09, $02, $01, $04, $02, $06, $03
            .byte       $08, $04, $0A, $05, $0C, $06, $0F, $07, $12, $02, $34, $04, $46, $06, $68, $08
            .byte       $8A, $0A, $9C, $0C, $BE, $0F, $11, $02, $23, $04, $35, $06, $47, $08, $59, $0A
            .byte       $6B, $0C, $7D, $0F, $01, $02, $13, $04, $15, $06, $26, $08, $28, $0A, $3A, $0C
            .byte       $3C, $0F, $01, $02, $03, $04, $04, $06, $06, $08, $08, $0A, $09, $0C, $0B, $0F

; The font: ISO-8859-15 (the X16 ROM's PXLfont, public domain), with the X16's graphics at $00-$1F and $80-$9F
font:
            .incbin     "iso8859-15.fnt"

s_root:     .byte       "/", 0
s_ctl:      .byte       "ctl", 0
s_term:     .byte       "term", 0
s_vram:     .byte       "vram", 0
s_pal:      .byte       "pal", 0
s_sprites:  .byte       "sprites", 0
s_font:     .byte       "font", 0
s_frame:    .byte       "frame", 0
s_psg:      .byte       "psg", 0
s_pcm:      .byte       "pcm", 0
s_pcmctl:   .byte       "pcmctl", 0
s_mouse:    .byte       "mouse", 0
s_mousein:  .byte       "mousein", 0
s_mousectl: .byte       "mousectl", 0
s_keys:     .byte       "keys", 0
s_keysin:   .byte       "keysin", 0
s_draw:     .byte       "draw", 0
s_pen:      .byte       "pen", 0
s_plot:     .byte       "plot", 0
s_line:     .byte       "line", 0
s_box:      .byte       "box", 0
s_bar:      .byte       "bar", 0
s_circle:   .byte       "circle", 0
s_disc:     .byte       "disc", 0
s_clear:    .byte       "clear", 0
s_text:     .byte       "text", 0
s_colours:  .byte       "colours", 0
s_m:        .byte       "m", 0
s_pointer:  .byte       "pointer", 0
s_swap:     .byte       "swap", 0
s_pointer_sp: .byte     "pointer ", 0
s_nl_swap:  .byte       LF, "swap ", 0
s_rate:     .byte       "rate", 0
s_bits:     .byte       "bits", 0
s_mono:     .byte       "mono", 0
s_stereo:   .byte       "stereo", 0
s_volume:   .byte       "volume", 0
s_drain:    .byte       "drain", 0
s_rate_sp:  .byte       "rate ", 0
s_nl_bits:  .byte       LF, "bits ", 0
s_nl_volume: .byte      LF, "volume ", 0
s_mode:     .byte       "mode", 0
s_cursor:   .byte       "cursor", 0
s_border:   .byte       "border", 0
s_bitmap:   .byte       "bitmap", 0
s_claim:    .byte       "claim", 0
s_release:  .byte       "release", 0
s_reset:    .byte       "reset", 0
s_all:      .byte       "all", 0
s_80x60:    .byte       "80x60", 0
s_80x30:    .byte       "80x30", 0
s_40x30:    .byte       "40x30", 0
s_off:      .byte       "off", 0
s_on:       .byte       "on", 0
s_blink:    .byte       "blink", 0
s_vera:     .byte       "vera ", 0
s_v09:      .byte       "0.9", 0
s_nl_mode:  .byte       LF, "mode ", 0
s_nl_cursor: .byte      LF, "cursor ", 0
s_nl_border: .byte      LF, "border ", 0
s_nl_bitmap: .byte      LF, "bitmap ", 0
s_nl_output: .byte      LF, "output ", 0
s_nl_text:  .byte       LF, "text ", 0
s_output:   .byte       "output", 0
s_vga:      .byte       "vga", 0
s_ntsc:     .byte       "ntsc", 0
s_rgb:      .byte       "rgb", 0
s_240p:     .byte       "240p", 0
s_sp_mono:  .byte       " mono", 0
s_sp_240p:  .byte       " 240p", 0
s_nl_claimed: .byte     LF, "claimed", 0
s_sp_all:   .byte       " all", 0

.include "draw.inc"
.include "srvlib.s"
