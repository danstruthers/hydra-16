; ****************************************************************************
; input.inc - the Vera X's input controller's driver (docs/design/plans/VIDEO.md, step 6), in kdev (kdevx.inc includes
; this, in a scope of its own, input: it was a program, and took a task).  srvlib's servers run only when a request
; comes, and this polls: so it's the end of kdev's init, which doesn't return while there's a controller, but waits
; between its looks with SRV_NAP (kdev serves its calls meanwhile, and is busy during a look).  The controller is the
; X16's SMC (an ATtiny861 with the X16 community's firmware, x16-smc; a PS/2 keyboard and mouse on it) on the I2C
; bus at $42, reached by gpio.inc's i2c_put and i2c_get (not #i/42: a request to kdev itself).  It's looked for half
; a second after kdev starts (the console's and the screen's drivers have started by then), and twice more, a
; second apart; with no controller kdev's init ends then, and kdev is a driver as any other (and PA0 and PA1 are
; #g's to use: nothing touches them again).
;   The controller: a write of a register alone ($30: its version; $22: the mouse's mode) makes it the next read's;
; a register and a value are a command ($40 V: the default request; $20 V: the mouse's mode asked for; $1A $ED V:
; the keyboard's LEDs).  A read that names no register gets the default request's answer: $41, a key code; $43, a
; key code (0: none) and a mouse packet (0: none).  With nothing to give, it doesn't answer its address (E_IO here),
; so a look that finds nothing costs an address byte.  Its key codes are the IBM PC/AT's key numbers (bit 7: a
; release), its packets the PS/2 mouse's.
;   It's read till it has nothing (DRAIN reads at most), every POLL ticks (100 times a second) while someone's at it: for
; QUIET looks after a key (2 s), QUIET_MOUSE after a move (1/4 s).  After those, and at once after an Enter, every
; POLL_IDLE (20 times a second), till something comes: a line's given then, and the program's at work on it (its first
; words the sooner: a look costs it some 2,000 cycles, more than half the scheduler's); the next key waits a twentieth of a
; second at most, and the controller holds five letters.  A look that finds nothing costs an address byte on the bus.
; Then:
;   * The keys go to the console's keyboard, #k/kbin, as a PC terminal (xterm) sends them: the characters (the US
;     layout: km_plain, km_shift), with Shift and Caps Lock; Ctrl (a letter's control character; Ctrl-Space and
;     Ctrl-2 NUL, Ctrl-3 to Ctrl-7 ESC to US, Ctrl-8 and Ctrl-? DEL, Ctrl-/ US); Alt, either, an ESC first; Enter CR,
;     Backspace DEL (Ctrl-Backspace BS), Tab, Shift-Tab CSI Z, Ctrl-Tab CSI 9;5u and Ctrl-Shift-Tab CSI 9;6u; the
;     cursor keys, Home, End, Insert, Delete, Page Up and Down and F1-F12 as xterm's (CSI A, CSI 2~, SS3 P, CSI 15~
;     ...; with Shift, Alt or Ctrl CSI 1;M A, CSI 2;M~, CSI 1;M P: M is 1, + 1 Shift, + 2 Alt, + 4 Ctrl); the
;     keypad's digits with Num Lock on (as it starts), its cursor keys with it off; Scroll Lock the console's hold
;     (Ctrl-] h).  The locks' LEDs follow them.  A key's repeat is the keyboard's own.
;   * Each key pressed or let go to the screen's driver too, #v/keysin (d M C, u M C: the modifiers held, the key's
;     byte with none), which keeps those held (/dev/vid/keys): a game's.  A key's repeats aren't sent.
;   * The mouse (a wheel's asked for, mode 3, as it starts; its answer read MOUSE_POLLS polls on): its moves summed,
;     written to /dev/vid/mousein as m DX DY B (y down; the buttons Plan 9's: 1 left, 2 middle, 4 right), one as
;     the buttons change and one for the rest; the wheel as button 8 (up) or 16 (down), pressed and let go.  With no
;     mouse, or no /dev/vid, the keys alone.
;   * The mouse's buttons to the console's windows too (W8), as xterm reports them: after a change sent, vid's records
;     of it read (#v/mouse, a fid of its own: each change queued with where the pointer was), each press and release
;     to #k/kbin as CSI < B ; X ; Y M (pressed) or m (let go): B 0 left, 1 middle, 2 right, 64 and 65 the wheel up and
;     down (pressed alone), + 4 Shift, 8 Alt, 16 Ctrl; X and Y its cell (the pixels / 8, from 1).  The console
;     focuses the window clicked, and gives the reports to a program that asks for them (?1000).
;   * Its activity light (the SMC's LED, register 5: #i/ctl's act lights it, gpio.inc's) off as it's found, and after
;     each look once it's been on ACT_HOLD since the last act.
;   The controller holds 15 codes, some five letters (a capital is four codes), and loses what comes after them: so with
; one found, kdev's looks are in the foreground (TF_FORE: base/kernel/sched.s), and the drivers' work for them, vid's and
; the console's.  A program there (dq0) works 8 ticks of 9, and the rest is shared by all the others: kdev, one of them,
; looked as seldom as every 1,900,000 cycles, and keys typed ahead were lost (a Shift's release among them: capitals from
; then on).  The flag alone, set here: TASKFORE is a program's (E_PERM for a driver), and tells the scheduler that there's
; a foreground to look for first; kdev's isn't one by itself, so with no program in it the round robin's as it was.

SMC_ADDR        = $42           ; The controller's address on the I2C bus
LOOKS           = 3             ; Times the controller is looked for as kdev starts, before it's taken as not there
                                ;   (half a second, 1.5 and 2.5 seconds on: done before the first prompt)
POLL            = 2             ; Ticks between looks (100 a second) ...
POLL_IDLE       = 10            ;   and after QUIET of them with nothing, or an Enter (20 a second)
QUIET           = 200           ; (2 s of looks: a key's) ...
QUIET_MOUSE     = 25            ;   (1/4 s: a mouse's move's)
KBD_WAIT        = 50            ; Ticks between looks for the console's keyboard, till there is one
DRAIN           = 16            ; Reads at most a look (a key code and a packet each)
MOUSE_POLLS     = 50            ; Looks before the mouse's mode is read (half a second: it resets itself)
WHEEL_MAX       = 6             ; The wheel's clicks taken from a packet, at most
KOUT_MAX        = 64            ; The keys' bytes, a write to #k/kbin at most
LINE_MAX        = 32            ;   and a line's to /dev/vid (a few keys' together)
R_MOUSE_MODE    = $20           ; The controller's registers: the mouse's mode asked for (0, 3 a wheel, 4 five
R_MOUSE_ID      = $22           ;   buttons) ... and given ...
R_VERSION       = $30           ;   its version (major) ...
R_DEFAULT       = $40           ;   the default request ...
R_KEYS          = $41           ;   a key code ...
R_PS2           = $43           ;   a key code and a mouse packet ...
R_KBD_CMD2      = $1A           ;   a command of two bytes to the keyboard
KBD_LEDS        = $ED           ; The keyboard's command: its LEDs
L_SCROLL        = $01           ; The locks (the LEDs' bits): Scroll Lock ...
L_NUM           = $02           ;   Num Lock ...
L_CAPS          = $04           ;   Caps Lock
M_SHIFT         = $03           ; The modifiers (km_mod's bits, left and right): Shift ...
M_CTRL          = $0C           ;   Ctrl ...
M_ALT           = $30           ;   Alt
K_CAPS          = 30            ; Key numbers: Caps Lock ...
K_ENTER         = 43            ;   Enter ...
K_PAD_ENTER     = 108           ;   the keypad's ...
K_NUM           = 90            ;   Num Lock ...
K_SCROLL        = 125           ;   Scroll Lock
BS              = $08
ESC             = $1B
DEL             = $7F
CTRL_RB         = $1D           ; Ctrl-]: the console's windows' key
TK_FLAGS        = $82           ; This task's flags (the kernel's: base/include/layout.inc)

.zeropage
fd_kbd:     .res        1                                   ; #k/kbin ...
fd_mouse:   .res        1                                   ;   /dev/vid/mousein ($FF: none)
msize:      .res        1                                   ; The mouse's packet: 3 or 4 bytes (0: no mouse)
mid:        .res        1                                   ;   its mode (0, 3, 4)
mwait:      .res        1                                   ;   looks till its mode's read (0: read)
mods:       .res        1                                   ; The modifiers down (M_*)
locks:      .res        1                                   ; The locks on (L_*)
kn:         .res        1                                   ; kout's bytes
drains:     .res        1                                   ; Reads left this look
quiet:      .res        1                                   ; Looks left before the idle rate (0: at it)
mbtn:       .res        1                                   ; The mouse's buttons (Plan 9's) ...
mpend:      .res        1                                   ;   <> 0: a change to send ...
mdx:        .res        2                                   ;   its moves since the last sent ...
mdy:        .res        2
t:          .res        2                                   ; Scratch
u:          .res        2
ln:         .res        1                                   ; line's bytes

.bss
ibuf:       .res        8                                   ; A read's answer
cmd:        .res        4                                   ; A command to the controller
kout:       .res        KOUT_MAX                            ; The keys' bytes, for #k/kbin
line:       .res        LINE_MAX                            ; A line (or a few) for /dev/vid/mousein or keysin
fd_keys:    .res        1                                   ; #v/keysin ($FF: none) ...
klast:      .res        1                                   ;   and the last code seen (a repeat's the same again)
fd_mrd:     .res        1                                   ; #v/mouse, read (its records: the buttons' changes; $FF none)
rbtn:       .res        1                                   ; The buttons as the reports have them (Plan 9's) ...
kwait:      .res        1                                   ; Ticks till the console's keyboard is looked for again
mlast:      .res        1                                   ;   and as the last line to mousein had them
mrec:       .res        49                                  ; A record of #v/mouse's: m, x, y, the buttons, the time
mz:         .res        1                                   ; The wheel's clicks still to send, its button
mzb:        .res        1
mx:         .res        1                                   ; (Its cell, from 1)
my:         .res        1
digits:     .res        6

.code
main:
            ldx         #ln - fd_kbd                        ; (Its zero page: all 0)
:
            stz         fd_kbd,X
            dex
            bpl         :-
            lda         #LOOKS                              ; The controller: there?  Looked for LOOKS times, the
            sta         drains                              ;   first half a second on (the other drivers have
            lda         #<(TICK_HZ / 2)                     ;   started: kdev serves its calls meanwhile), then a
            ldx         #>(TICK_HZ / 2)                     ;   second apart: one slow to start is found
@look:
            jsr         SRV_NAP
            jsr         @there
            bcc         @found
            dec         drains
            beq         @none
            lda         #<TICK_HZ
            ldx         #>TICK_HZ
            bra         @look
@there:
            lda         #R_VERSION                          ; (Its version: the register alone, then a read)
            sta         cmd
            lda         #1
            jsr         command
            bcs         :+
            jsr         read1
:
            rts
@found:
            lda         #TF_FORE                            ; (Looks and all in the foreground's turns: above)
            tsb         TK_FLAGS
            lda         #$FF                                ; (No console's keyboard yet: kbd_open's, in the looks)
            sta         fd_kbd
            sta         fd_mouse
            sta         fd_keys
            stz         klast
            stz         kwait
            lda         #R_KEYS                             ; Keys alone, till the mouse answers
            jsr         default
            lda         #R_MOUSE_MODE                       ; The mouse: a wheel's asked for
            sta         cmd
            lda         #3
            sta         cmd + 1
            lda         #2
            jsr         command
            lda         #MOUSE_POLLS
            sta         mwait
            lda         #QUIET                              ; (At POLL as it starts)
            sta         quiet
            lda         #L_NUM                              ; Num Lock on
            sta         locks
            jsr         leds
            jsr         gpio::act_found                     ; (Its activity light: off, and act's now)
@loop:
            jsr         kbd_open
            jsr         look
            jsr         gpio::act_check                     ; (Off, if it's been on long enough)
            lda         #POLL                               ; (Every POLL ticks, or POLL_IDLE when it's been quiet)
            ldx         quiet
            bne         :+
            lda         #POLL_IDLE
:
            sta         t                                   ; (kbd_open's wait, less as many)
            pha
            sec
            lda         kwait
            sbc         t
            bcs         :+
            lda         #0
:
            sta         kwait
            pla
            ldx         #0
            jsr         SRV_NAP
            bra         @loop

@none:                                                      ; No controller: kdev's init ends (act: E_NODEV from now
            jsr         gpio::act_none                      ;   on)
            clc
            rts

; The screen's console's keyboard, #k/kbin, opened once there is one, looked for every KBD_WAIT ticks: /lib/boot
; starts that console when it likes, or never (the mouse and the activity light are for any program all the same).
; The keys typed till then go nowhere.  And the screen's driver's /keysin, the same way
kbd_open:
            lda         fd_kbd
            ora         fd_keys
            bpl         @done                               ; (Both open)
            lda         kwait
            bne         @done
            lda         #KBD_WAIT
            sta         kwait
            lda         fd_keys
            bpl         :+
            LDR         r0, s_keysin
            lda         #O_WRITE
            jsr         OPEN
            bcs         :+
            sta         fd_keys
:
            lda         fd_kbd
            bpl         @done
            LDR         r0, s_kbin
            lda         #O_WRITE
            jsr         OPEN
            bcs         @done
            sta         fd_kbd
@done:
            rts

; ****************************************************************************
; The controller

; A look: read till there's nothing (DRAIN reads at most), each key and packet acted on; then the keys and the
; mouse's moves sent.  A key pressed: QUIET looks more at POLL, or none (Enter); a move: QUIET_MOUSE at least; nothing
; (or a key let go): one less.  (The mouse's mode read
; MOUSE_POLLS looks on)
look:
            lda         mwait
            beq         :+
            dec         mwait
            bne         :+
            jsr         mouse_mode
:
            lda         quiet
            beq         :+
            dec         quiet
:
            lda         #DRAIN
            sta         drains
@read:
            jsr         fetch
            bcs         @sent
            lda         ibuf
            beq         @packet
            bmi         @key
            ldx         #QUIET
            cmp         #K_ENTER
            beq         @enter
            cmp         #K_PAD_ENTER
            bne         :+
@enter:
            ldx         #0
:
            stx         quiet
@key:
            jsr         key
            jsr         k_held
@packet:
            lda         msize
            beq         :+
            lda         ibuf + 1
            beq         :+
            lda         #QUIET_MOUSE
            cmp         quiet
            bcc         @moved
            sta         quiet
@moved:
            jsr         k_lines
            jsr         packet
:
            dec         drains
            bne         @read
@sent:
            jsr         k_lines
            jsr         m_flush
            jmp         k_flush

; The default request's answer, into ibuf: a key code (0: none), and with a mouse its packet (ibuf + 1: 0, none).
; OUT: C = 0; or C = 1: nothing (the controller didn't answer)
fetch:
            stz         ibuf + 1
            ldy         msize
            iny
            bra         get

; A byte read from the controller (a register's, written alone before), into ibuf.  OUT: C = 0; or C = 1
read1:
            ldy         #1

; .Y bytes read from the controller into ibuf (gpio.inc's i2c_get, and its iobuf).  OUT: C = 0; or C = 1
get:
            phy
            lda         #SMC_ADDR
            jsr         gpio::i2c_get
            ply
            bcs         @done
:
            dey
            lda         gpio::iobuf,Y
            sta         ibuf,Y
            tya
            bne         :-
            clc
@done:
            rts

; cmd's first .A bytes written to the controller (gpio.inc's i2c_put).  OUT: C = 0; or C = 1
command:
            tay
            pha
:
            dey
            lda         cmd,Y
            sta         gpio::iobuf,Y
            tya
            bne         :-
            ply
            lda         #SMC_ADDR
            jmp         gpio::i2c_put

; The default request .A
default:
            sta         cmd + 1
            lda         #R_DEFAULT
            sta         cmd
            lda         #2
            jmp         command

; The keyboard's LEDs, as locks has them
leds:
            lda         #R_KBD_CMD2
            sta         cmd
            lda         #KBD_LEDS
            sta         cmd + 1
            lda         locks
            sta         cmd + 2
            lda         #3
            jmp         command

; The mouse's mode, read: 3 or 4 (a wheel): packets of 4; 0: 3; else no mouse.  With one (and /dev/vid/mousein),
; the default request a key code and a packet
mouse_mode:
            lda         #R_MOUSE_ID
            sta         cmd
            lda         #1
            jsr         command
            bcs         @none
            jsr         read1
            bcs         @none
            lda         ibuf
            sta         mid
            ldx         #3
            cmp         #0
            beq         @mouse
            ldx         #4
            cmp         #3
            beq         @mouse
            cmp         #4
            bne         @none
@mouse:
            phx
            LDR         r0, s_mousein
            lda         #O_WRITE
            jsr         OPEN
            plx
            bcs         @later
            sta         fd_mouse
            stx         msize
            lda         #$FF                                ; (Its records, for the console's reports: the first, as
            sta         fd_mrd                              ;   it is now, read at once)
            LDR         r0, s_mouse
            lda         #O_READ | O_NONBLOCK
            jsr         OPEN
            bcs         :+
            sta         fd_mrd
            jsr         m_rec
            jsr         m_btns
            sta         rbtn
            sta         mlast
:
            lda         #R_PS2
            jmp         default

@later:                                                     ; (No screen's driver yet: /lib/boot starts it when it
            lda         #MOUSE_POLLS                        ;   likes, or never)
            sta         mwait
@none:
            rts

; ****************************************************************************
; The keys

; Key code .A (bit 7: a release): a modifier's state, a lock's, or its bytes into kout
key:
            tax
            and         #$7F
            tay
            lda         km_mod,Y                            ; A modifier: down or up
            beq         @other
            cpx         #$80
            bcs         :+
            tsb         mods
            rts
:
            trb         mods
            rts

@other:
            cpx         #$80                                ; (A release: nothing)
            bcs         @done
            cpy         #K_CAPS
            beq         @caps
            cpy         #K_NUM
            beq         @num
            cpy         #K_SCROLL
            beq         @scroll
            lda         locks                               ; The keypad, Num Lock off: its cursor keys
            and         #L_NUM
            bne         @plain
            lda         km_pad,Y
            beq         @plain
            cmp         #$FF
            beq         @done
            bra         @special

@plain:
            lda         mods
            and         #M_SHIFT
            beq         :+
            lda         km_shift,Y
            bra         @got
:
            lda         km_plain,Y
@got:
            beq         @done
            cmp         #$80
            bcc         k_char
@special:
            jmp         k_special

@caps:
            lda         #L_CAPS
            bra         @lock

@num:
            lda         #L_NUM
            bra         @lock

@scroll:
            lda         #CTRL_RB                            ; (Hold: the console's Ctrl-] h)
            jsr         k_put
            lda         #'h'
            jsr         k_put
            lda         #L_SCROLL
@lock:
            eor         locks
            sta         locks
            jmp         leds

@done:
            rts

; A character (.A, the layout's): Caps Lock's case, Tab's sequences, Ctrl's control character, Alt's ESC first
k_char:
            sta         t
            lda         locks                               ; Caps Lock: a letter's case turned
            and         #L_CAPS
            beq         @tab
            lda         t
            and         #$DF
            cmp         #'A'
            bcc         @tab
            cmp         #'Z' + 1
            bcs         @tab
            lda         t
            eor         #$20
            sta         t
@tab:
            lda         t
            cmp         #TAB
            bne         @ctrl
            lda         mods
            bit         #M_CTRL
            beq         @shtab
            jsr         k_csi                               ; Ctrl-Tab: CSI 9;5u (Ctrl-Shift-Tab: 6)
            lda         #'9'
            jsr         k_put
            lda         #';'
            jsr         k_put
            lda         mods
            and         #M_SHIFT
            beq         :+
            lda         #1
:
            clc
            adc         #'5'
            jsr         k_put
            lda         #'u'
            jmp         k_put

@shtab:
            and         #M_SHIFT                            ; Shift-Tab: CSI Z
            beq         @ctrl
            jsr         k_csi
            lda         #'Z'
            jmp         k_put

@ctrl:
            lda         mods
            and         #M_CTRL
            beq         @alt
            lda         t
            jsr         ctrl_of
            sta         t
@alt:
            lda         mods
            and         #M_ALT
            beq         :+
            lda         #ESC
            jsr         k_put
:
            lda         t
            jmp         k_put

; Ctrl and the character .A: its control character (xterm's).  OUT: .A
ctrl_of:
            cmp         #DEL                                ; (Ctrl-Backspace: BS)
            beq         @bs
            cmp         #'?'
            beq         @del
            cmp         #'@'
            bcs         @low                                ; @ to ~: its low 5 bits
            cmp         #' '
            beq         @nul
            cmp         #'/'
            beq         @us
            cmp         #'2'
            beq         @nul
            cmp         #'8'
            beq         @del
            cmp         #'3'
            bcc         @same
            cmp         #'8'
            bcs         @same
            adc         #<(ESC - '3')                       ; (3-7: ESC to US; C = 0)
            rts

@low:
            and         #$1F
            rts

@nul:
            lda         #0
            rts

@us:
            lda         #$1F
            rts

@bs:
            lda         #BS
            rts

@del:
            lda         #DEL
@same:
            rts

; A cursor or function key (.A, its KEY_* code) as xterm sends it: with no modifiers ESC, then [ or O, then its
; number if it has one (CSI 2~ ...), and its final; with them, CSI, its number (or 1), ;, M and its final
k_special:
            sec
            sbc         #KEY_UP
            tay
            jsr         k_m                                 ; M: 1, none
            sta         u
            lda         #ESC
            jsr         k_put
            lda         u
            cmp         #1
            bne         @mod
            lda         sp_lead,Y                           ; No modifiers: [ or O, its number, its final
            jsr         k_put
            lda         sp_n,Y
            beq         :+
            jsr         k_dec
:
            lda         sp_final,Y
            jmp         k_put

@mod:
            lda         #'['
            jsr         k_put
            lda         sp_n,Y
            bne         :+
            lda         #1
:
            jsr         k_dec
            lda         #';'
            jsr         k_put
            lda         u
            jsr         k_dec
            lda         sp_final,Y
            jmp         k_put

; xterm's modifier number: 1, + 1 Shift, + 2 Alt, + 4 Ctrl.  OUT: .A.  Keeps .Y
k_m:
            lda         #1
            sta         t
            lda         mods
            and         #M_SHIFT
            beq         :+
            inc         t
:
            lda         mods
            and         #M_ALT
            beq         :+
            inc         t
            inc         t
:
            lda         mods
            and         #M_CTRL
            beq         :+
            lda         t
            clc
            adc         #4
            sta         t
:
            lda         t
            rts

; ESC [ into kout
k_csi:
            lda         #ESC
            jsr         k_put
            lda         #'['
            jmp         k_put

; .A (0-99) in decimal into kout.  Keeps .Y
k_dec:
            ldx         #0
:
            cmp         #10
            bcc         :+
            sbc         #10
            inx
            bra         :-
:
            pha
            txa
            beq         :+
            ora         #'0'
            jsr         k_put
:
            pla
            ora         #'0'
            ; (k_put)

; .A into kout (full: sent first).  Keeps .X, .Y
k_put:
            phx
            ldx         kn
            cpx         #KOUT_MAX
            bcc         :+
            pha
            phy
            jsr         k_flush
            ply
            pla
            ldx         kn
:
            sta         kout,X
            inc         kn
            plx
            rts

; kout's bytes to the console's keyboard (#k/kbin)
k_flush:
            lda         kn
            beq         @done
            sta         r1
            stz         r1 + 1
            stz         kn
            LDR         r0, kout
            lda         fd_kbd
            bmi         @done                               ; (No console: dropped)
            jmp         WRITE
@done:
            rts

; The key code just acted on (ibuf), if it isn't a repeat, into line, for #v/keysin: d (or u, let go), the modifiers held
; now, its byte with none (0: a modifier; one with no byte, a lock's: not sent).  A look's keys go in one write (k_lines)
k_held:
            lda         ibuf
            cmp         klast
            beq         @done
            sta         klast
            and         #$7F
            tay
            lda         km_mod,Y
            beq         :+
            lda         #0
            bra         @send
:
            lda         locks                               ; (The keypad, Num Lock off: its cursor keys)
            and         #L_NUM
            bne         :+
            lda         km_pad,Y
            bne         @send                               ; ($FF, its 5: as any other)
:
            lda         km_plain,Y
            beq         @done
@send:
            pha
            lda         ln                                  ; (No room for another: those before sent)
            cmp         #LINE_MAX - 8 + 1
            bcc         :+
            jsr         k_lines
:
            lda         #'d'
            bit         ibuf
            bpl         :+
            lda         #'u'
:
            jsr         l_put
            jsr         l_sp
            jsr         k_m                                 ; (xterm's number, less 1)
            dec         a
            jsr         l_byte
            jsr         l_sp
            pla
            jsr         l_byte
            lda         #LF
            jmp         l_put
@done:
            rts

; k_held's lines, if there are any, to #v/keysin
k_lines:
            lda         ln
            beq         @done
            lda         fd_keys
            bmi         :+
            jmp         l_out
:
            stz         ln
@done:
            rts

; ****************************************************************************
; The mouse

; A packet (ibuf + 1 on): its buttons (a change: the moves before it sent first), its moves summed (y down), its
; wheel as button 8 or 16 pressed and let go, once a click
packet:
            lda         ibuf + 1                            ; Its buttons, Plan 9's: left 1, middle 2, right 4
            and         #1
            sta         t
            lda         ibuf + 1
            and         #2
            asl
            ora         t
            sta         t
            lda         ibuf + 1
            and         #4
            lsr
            ora         t
            cmp         mbtn
            beq         @moves
            pha
            jsr         m_flush
            pla
            sta         mbtn
            lda         #1
            sta         mpend
@moves:
            lda         ibuf + 2                            ; x: 9 bits, its sign in byte 0's bit 4
            ldx         #0
            jsr         @sign4
            clc
            adc         mdx
            sta         mdx
            txa
            adc         mdx + 1
            sta         mdx + 1
            lda         ibuf + 3                            ; y: its sign in bit 5, up (so it's taken away)
            ldx         #0
            sta         t
            lda         ibuf + 1
            and         #$20
            beq         :+
            dex
:
            sec
            lda         mdy
            sbc         t
            sta         mdy
            stx         t
            lda         mdy + 1
            sbc         t
            sta         mdy + 1
            lda         ibuf + 1                            ; (A move: its bytes, or its signs)
            and         #$30
            ora         ibuf + 2
            ora         ibuf + 3
            beq         :+
            lda         #1
            sta         mpend
:
            lda         msize                               ; The wheel
            cmp         #4
            bne         @done
            lda         ibuf + 4
            ldx         mid
            cpx         #4
            bne         :+
            and         #$0F                                ; (Mode 4: 4 bits, signed)
            bit         #$08
            beq         :+
            ora         #$F0
:
            ldx         #16                                 ; (Its button, and its clicks: more than one if it's
            cmp         #0                                  ;   turned fast; WHEEL_MAX at most)
            beq         @done
            bpl         :+
            eor         #$FF
            inc         a
            ldx         #8
:
            cmp         #WHEEL_MAX
            bcc         :+
            lda         #WHEEL_MAX
:
            sta         mz
            stx         mzb
            jsr         m_flush                             ; (The moves first)
@click:
            lda         mbtn                                ; Pressed ...
            ora         mzb
            jsr         m_send0
            lda         mbtn                                ;   and let go
            jsr         m_send0
            dec         mz
            bne         @click

@done:
            rts

@sign4:                                                     ; (x's sign, byte 0's bit 4: .X $FF)
            pha
            lda         ibuf + 1
            and         #$10
            beq         :+
            dex
:
            pla
            rts

; The moves and buttons waiting sent: m DX DY B
m_flush:
            lda         mpend
            beq         @done
            stz         mpend
            lda         mbtn
            jsr         m_line
            stz         mdx
            stz         mdx + 1
            stz         mdy
            stz         mdy + 1
@done:
            rts

; m 0 0 .A sent (the buttons .A, no move: m_flush has just sent the moves)
m_send0:
            ; (m_line)

; m mdx mdy .A, a line, to /dev/vid/mousein
m_line:
            pha
            pha
            stz         ln
            lda         #'m'
            jsr         l_put
            jsr         l_sp
            lda         mdx
            ldx         mdx + 1
            jsr         l_dec
            jsr         l_sp
            lda         mdy
            ldx         mdy + 1
            jsr         l_dec
            jsr         l_sp
            pla
            jsr         l_byte
            lda         fd_mouse
            jsr         l_send
            pla                                             ; (The buttons changed: the reports)
            cmp         mlast
            beq         :+
            sta         mlast
            jmp         m_reports
:
            rts

; vid's records of the mouse (#v/mouse) read till there are none: each change of the buttons as reports to the
; console's keyboard (kout: CSI < B ; X ; Y M or m)
m_reports:
            jsr         m_rec
            bcs         @done
            ldx         #1                                  ; Its cell: x / 8 + 1, y / 8 + 1
            jsr         m_cell
            sta         mx
            ldx         #13
            jsr         m_cell
            sta         my
            ldx         #25                                 ; Its buttons, those changed
            jsr         m_num
            lda         t
            and         #$1F
            pha
            eor         rbtn
            sta         u
            pla
            sta         rbtn
            ldy         #0                                  ; (Each button: Plan 9's bit, xterm's number)
@btn:
            lda         u
            and         m_bit,Y
            beq         @next
            lda         rbtn
            and         m_bit,Y
            beq         @up
            lda         #'M'
            bra         @rep
@up:
            cpy         #3                                  ; (The wheel's let go: nothing)
            bcs         @next
            lda         #'m'
@rep:
            pha
            jsr         k_csi
            lda         #'<'
            jsr         k_put
            jsr         m_mods
            ora         m_code,Y
            jsr         k_dec
            lda         #';'
            jsr         k_put
            lda         mx
            jsr         k_dec
            lda         #';'
            jsr         k_put
            lda         my
            jsr         k_dec
            pla
            jsr         k_put
@next:
            iny
            cpy         #5
            bcc         @btn
            bra         m_reports
@done:
            rts

; A record of #v/mouse's into mrec (none: C = 1)
m_rec:
            LDR         r0, mrec
            LDR         r1, 49
            lda         fd_mrd
            bmi         :+
            jmp         READ
:
            sec
            rts

; .A = the field at mrec + .X (11 columns: a number, right-aligned) / 8 + 1: a cell's column or row
m_cell:
            jsr         m_num
            lsr         t + 1
            ror         t
            lsr         t + 1
            ror         t
            lsr         t + 1
            ror         t
            lda         t
            inc         a
            rts

; t = the number in the field at mrec + .X (11 columns).  Modifies .A, .X, u + 1
m_num:
            stz         t
            stz         t + 1
            lda         #11
            sta         u + 1
@digit:
            lda         mrec,X
            cmp         #'0'
            bcc         @skip
            cmp         #'9' + 1
            bcs         @skip
            pha
            asl         t                                   ; (t * 10: * 2, + * 8)
            rol         t + 1
            lda         t
            ldy         t + 1
            asl         t
            rol         t + 1
            asl         t
            rol         t + 1
            clc
            adc         t
            sta         t
            tya
            adc         t + 1
            sta         t + 1
            pla
            and         #$0F
            clc
            adc         t
            sta         t
            bcc         @skip
            inc         t + 1
@skip:
            inx
            dec         u + 1
            bne         @digit
            rts

; .A = the buttons of the record's field's last digits (the mouse_mode's first record)
m_btns:
            ldx         #25
            jsr         m_num
            lda         t
            and         #$1F
            rts

; .A = the modifiers' bits, xterm's (4 Shift, 8 Alt, 16 Ctrl)
m_mods:
            lda         #0
            sta         u + 1
            lda         mods
            and         #M_SHIFT
            beq         :+
            lda         #4
            tsb         u + 1
:
            lda         mods
            and         #M_ALT
            beq         :+
            lda         #8
            tsb         u + 1
:
            lda         mods
            and         #M_CTRL
            beq         :+
            lda         #16
            tsb         u + 1
:
            lda         u + 1
            rts

; line, and an LF, to fd .A
l_send:
            pha
            lda         #LF
            jsr         l_put
            pla
; line as it is, to fd .A: empty then
l_out:
            pha
            LDR         r0, line
            lda         ln
            sta         r1
            stz         r1 + 1
            stz         ln
            pla
            jmp         WRITE

; A space into line
l_sp:
            lda         #' '
; .A into line
l_put:
            ldy         ln
            sta         line,Y
            inc         ln
            rts

; .A (0-255) in decimal into line
l_byte:
            stz         t                                   ; (<> 0: a digit written)
            ldx         #'0'
:
            cmp         #100
            bcc         :+
            sbc         #100
            inx
            bra         :-
:
            jsr         @digit
            ldx         #'0'
:
            cmp         #10
            bcc         :+
            sbc         #10
            inx
            bra         :-
:
            jsr         @digit
            ora         #'0'
            bra         l_put
@digit:                                                     ; .X, unless it's a leading 0.  Keeps .A
            cpx         #'0'
            bne         :+
            ldy         t
            beq         :++
:
            pha
            txa
            sta         t
            jsr         l_put
            pla
:
            rts

; .A/.X (16 bits, signed) in decimal into line
l_dec:
            sta         t
            stx         t + 1
            txa
            bpl         :+
            lda         #'-'
            jsr         l_put
            sec
            lda         #0
            sbc         t
            sta         t
            lda         #0
            sbc         t + 1
            sta         t + 1
:
            ldy         #0                                  ; Its digits, the last first (t / 10 till 0)
@digit:
            ldx         #16
            lda         #0
@bit:
            asl         t
            rol         t + 1
            rol         a
            cmp         #10
            bcc         :+
            sbc         #10
            inc         t
:
            dex
            bne         @bit
            ora         #'0'
            sta         digits,Y
            iny
            lda         t
            ora         t + 1
            bne         @digit
:
            dey
            lda         digits,Y
            phy
            jsr         l_put
            ply
            tya
            bne         :-
            rts

.rodata
s_kbin:     .byte       "#k/kbin", 0
s_keysin:   .byte       "#v/keysin", 0
s_mousein:  .byte       "#v/mousein", 0
s_mouse:    .byte       "#v/mouse", 0
m_bit:      .byte       1, 2, 4, 8, 16                      ; The buttons: Plan 9's bits, xterm's numbers
m_code:     .byte       0, 1, 2, 64, 65

; The cursor and function keys (KEY_UP to KEY_F12), as xterm sends them: [ or O, a number (0: none), the final
sp_lead:    .byte       "[[[[[[[[[[OOOO[[[[[[[["
sp_n:       .byte       0, 0, 0, 0, 0, 0, 2, 3, 5, 6, 0, 0, 0, 0, 15, 17, 18, 19, 20, 21, 23, 24
sp_final:   .byte       "ABCDHF~~~~PQRS~~~~~~~~"

; Each key's character (US), or its KEY_* code ($80-$95), or 0: none
km_plain:
            .byte       $00, $60, $31, $32, $33, $34, $35, $36, $37, $38, $39, $30, $2D, $3D, $00, $7F  ; 0-15
            .byte       $09, $71, $77, $65, $72, $74, $79, $75, $69, $6F, $70, $5B, $5D, $5C, $00, $61  ; 16-31
            .byte       $73, $64, $66, $67, $68, $6A, $6B, $6C, $3B, $27, $5C, $0D, $00, $5C, $7A, $78  ; 32-47
            .byte       $63, $76, $62, $6E, $6D, $2C, $2E, $2F, $00, $00, $00, $00, $00, $20, $00, $00  ; 48-63
            .byte       $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $86, $87, $00, $00, $83  ; 64-79
            .byte       $84, $85, $00, $80, $81, $88, $89, $00, $00, $82, $00, $37, $34, $31, $00, $2F  ; 80-95
            .byte       $38, $35, $32, $30, $2A, $39, $36, $33, $2E, $2D, $2B, $00, $0D, $00, $1B, $00  ; 96-111
            .byte       $8A, $8B, $8C, $8D, $8E, $8F, $90, $91, $92, $93, $94, $95, $00, $00, $00, $00  ; 112-127

; With Shift
km_shift:
            .byte       $00, $7E, $21, $40, $23, $24, $25, $5E, $26, $2A, $28, $29, $5F, $2B, $00, $7F  ; 0-15
            .byte       $09, $51, $57, $45, $52, $54, $59, $55, $49, $4F, $50, $7B, $7D, $7C, $00, $41  ; 16-31
            .byte       $53, $44, $46, $47, $48, $4A, $4B, $4C, $3A, $22, $7C, $0D, $00, $7C, $5A, $58  ; 32-47
            .byte       $43, $56, $42, $4E, $4D, $3C, $3E, $3F, $00, $00, $00, $00, $00, $20, $00, $00  ; 48-63
            .byte       $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $86, $87, $00, $00, $83  ; 64-79
            .byte       $84, $85, $00, $80, $81, $88, $89, $00, $00, $82, $00, $37, $34, $31, $00, $2F  ; 80-95
            .byte       $38, $35, $32, $30, $2A, $39, $36, $33, $2E, $2D, $2B, $00, $0D, $00, $1B, $00  ; 96-111
            .byte       $8A, $8B, $8C, $8D, $8E, $8F, $90, $91, $92, $93, $94, $95, $00, $00, $00, $00  ; 112-127

; The keypad's keys with Num Lock off: a KEY_* code, $FF none (0: not the keypad's, or as with it on)
km_pad:
            .byte       $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00  ; 0-15
            .byte       $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00  ; 16-31
            .byte       $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00  ; 32-47
            .byte       $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00  ; 48-63
            .byte       $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00  ; 64-79
            .byte       $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $84, $83, $85, $00, $00  ; 80-95
            .byte       $80, $FF, $81, $86, $00, $88, $82, $89, $87, $00, $00, $00, $00, $00, $00, $00  ; 96-111
            .byte       $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00  ; 112-127

; The modifiers' bits (M_*)
km_mod:
            .byte       $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00  ; 0-15
            .byte       $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00  ; 16-31
            .byte       $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $01, $00, $00, $00  ; 32-47
            .byte       $00, $00, $00, $00, $00, $00, $00, $00, $00, $02, $04, $40, $10, $00, $20, $80  ; 48-63
            .byte       $08, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00  ; 64-79
            .byte       $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00  ; 80-95
            .byte       $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00  ; 96-111
            .byte       $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00, $00  ; 112-127

