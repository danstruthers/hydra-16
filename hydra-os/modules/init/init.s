; ****************************************************************************
; init - the first program (the kernel starts it as the boot ends, in task 1, with no argument, or a letter typed as
; POST ran: S, the ROM's boot script and not a card's), and each window's
; first: the kernel starts it again, in a task of its own, with a window's number as its argument (INIT_RUN: the
; console asks for window N's when the user makes one, Ctrl-] c; and the kernel for 0's when the task init was in for
; window 0 ends).  It sets a shell up and becomes it (EXEC), so no task is spent on an init that only waits:
;   * its fds 0-2 on its window's console (#c/cons, the console driver's window 0; #cN/cons; without a console
;     driver none, and the bring-up console's), and, with a number as its argument, $window N in its environment;
;     the boot's, till there's a console: #n/null and #n/kmesg (the serial port, and the kernel's messages);
;   * the boot's only: the RAM disks started (r: 256K, s: 512K, each halved till it fits);
;   * its namespace from the namespace file (nslib.s's ns_default: its own area of the RAM disk, /rom/lib/namespace,
;     a card's /lib/namespace; with no /rom/lib/namespace, the one built in here: the devices at their places);
;   * the boot's only: the boot script run with rc and waited for, which starts the console and the other drivers
;     (/lib/boot, a card's before the ROM's); if there's no console then, the ROM's (/rom/lib/boot), and if there's
;     still none, the console driver alone.  Its fds on the console, what was said since it started shown there, and
;     its namespace built again (the devices the script started);
;   * the boot's only: the windows' chrome (/lib/windows's lines written to #c/wctl, a card's before the ROM's), the
;     settings setup kept (/sd/0/lib/settings, run with rc; not with an S typed), the tasks listed, and hello run and
;     waited for;
;   * $home (cd's, and where the shell starts): /sd/0, or with no card there /ram;
;   * then the shell, in its place (EXEC: the task, its fds, its namespace, its environment and its note group
;     are the shell's): /lib/shell's line, if there is one (its program and arguments: /bin/forth -l, HyForth as a
;     shell; a card's /lib/shell, or the shared RAM disk's, /sram/lib/shell), else rc -l.  The shell's -l builds its
;     namespace again, from an empty one, and its profile puts its window at /dev and its notes in its group.
; A shell that can't be started is said, rc -l tried in its place, and a second later init tries again (window 0's)
; or ends (another window's).  When window 0's shell ends, the kernel starts init again (it does for a task init
; EXECed in).  Nothing waits for a task whose parent has ended: the kernel lets it go as it ends.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"

            HYX2_PROGRAM "init", main

.zeropage
child:      .res        1
fd:         .res        1
banks:      .res        1                                   ; A RAM disk's size, in 8K banks
wfd:        .res        1                                   ; /lib/windows: #c/wctl's fd ...
wn:         .res        1                                   ;   wbuf's bytes ...
wi:         .res        1                                   ;   a line's start, its end
wj:         .res        1
boot:       .res        1                                   ; <> 0: the boot's (no argument)
argn:       .res        1                                   ; Its argument's digits (0: none)
safe:       .res        1                                   ; <> 0: an S typed at the boot: the ROM's boot script
said:       .res        2                                   ; The boot's: where in the kernel's messages its own start
held:       .res        2                                   ;   and how many are held

KBD_BY      = 4 * TICK_HZ                                   ; The tick a keyboard's there by, or it isn't
SH_MAX      = 64                                            ; /lib/shell's bytes read, at most

.bss
msg:        .res        32                                  ; An exit message, an error's text
shraw:      .res        SH_MAX                              ; /lib/shell, as read ...
shline:     .res        SH_MAX + 2                          ;   its line's words: the shell's program, then its
shargs:     .res        2                                   ;   arguments (shargs: where), SPAWN's way (each one
                                                            ;   zero-terminated, an empty one after the last)
wbuf:       .res        256                                 ; /lib/windows, a part at a time
arg:        .res        3                                   ; Its argument: the window, a digit or two
cname:      .res        12                                  ; "#cN/cons", or the screen's, "#kN/cons"
wname:      .res        8                                   ; "#c/wctl", or "#k/wctl"

.code
main:
            ldy         #0                                  ; Its argument: a window's number, or none (the boot's)
:
            lda         (r0),Y
            cmp         #'0'
            bcc         :+
            cmp         #'9' + 1
            bcs         :+
            sta         arg,Y
            iny
            cpy         #2
            bcc         :-
:
            sty         argn
            stz         boot
            stz         safe
            tya
            bne         :+
            inc         boot
            lda         (r0)
            cmp         #'S'
            bne         :+
            inc         safe
:
            LDR         r0, notes                           ; (Notes don't end it)
            jsr         NOTIFY
            lda         #'#'                                ; Fds 0-2: its window's console, "#cN/cons" ("#c/cons":
            sta         cname                               ;   window 0's); from 16 on, the screen's window N - 16,
            lda         #'c'                                ;   "#kN/cons"
            sta         cname + 1
            jsr         which
            ldx         #2
            ldy         argn
            beq         @cons
            lda         arg
            cpy         #2
            beq         :+
            cmp         #'0'
            beq         @cons
:
            ldy         #0
:
            lda         arg,Y
            sta         cname,X
            inx
            iny
            cpy         argn
            bcc         :-
@cons:
            ldy         #0
:
            lda         s_cons,Y                            ; ("/cons", and its zero)
            sta         cname,X
            inx
            iny
            cpy         #6
            bcc         :-
            lda         boot
            beq         :+
            jsr         no_console                          ; (The boot's: no console yet)
            bra         @fds
:
            jsr         console                             ; (No console driver: the bring-up console's)
@fds:
            lda         argn                                ; $window: its window
            beq         :+
            sta         r2
            stz         r2 + 1
            stz         r3
            stz         r3 + 1
            LDR         r0, s_window
            LDR         r1, arg
            lda         #$FF
            jsr         ENV_PUT
            jsr         set_console                         ; $console
:
            lda         boot
            beq         :+
            jsr         ramdisks
:
            jsr         ns_default                          ; Its namespace: the file's
            bcc         :+
            PRINT       s_builtin                           ; (None: the one built in)
            jsr         namespace
:
            lda         boot
            bne         :+
            jmp         shell
:
            jsr         script                              ; The boot script: the console's there after it (the
            lda         cname + 1                           ;   screen's, if there is one: all that's been said
            cmp         #'k'                                ;   shown there, not just since init's start)
            bne         :+
            stz         said
            stz         said + 1
:
            jsr         console
            jsr         show_said
            jsr         ns_default                          ; (With the devices it started; said already if it can't)
            jsr         windows                             ; The windows' chrome: /lib/windows
            jsr         settings                            ; What setup kept
            PRINT       s_up
            jsr         GETPID
            jsr         PUTHEX
            PRINT       s_crlf
            jsr         DBG_PS
            LDR         r0, s_hello                         ; hello, with arguments, and its end
            LDR         r1, s_args
            lda         #0
            jsr         SPAWN
            bcs         @failed
            sta         child
            LDR         r0, msg
            lda         child
            jsr         WAIT
            bcs         @failed
            phx
            PRINT       s_ended                             ; hello ended: code $07 ("bye")
            pla
            jsr         PUTHEX
            PRINT       s_open
            PRINT       msg
            PRINT       s_close
            bra         shells

@failed:
            jsr         error

; The boot's end: the consoles' shells.  The screen's, if there's one, asked of the kernel (init again, for 16: its
; window 0).  The serial port's: in init's place; but with a screen and a keyboard, when Enter's typed there (cons
; asks for it, told to wait: consctl's wait), and init ends
shells:
            lda         cname + 1
            cmp         #'k'
            bne         @serial
            lda         #16
            jsr         INIT_RUN
            lda         #'c'
            sta         cname + 1
            jsr         console
            bcs         @end                                ; (No serial console)
            jsr         keyboard
            bcs         @serial
            PRINT       s_press
            LDR         r0, s_cctl
            lda         #O_WRITE
            jsr         OPEN
            bcs         @serial
            sta         fd
            LDR         r0, s_wait
            LDR         r1, 4
            lda         fd
            jsr         WRITE
@end:
            stz         r0
            stz         r0 + 1
            lda         #0
            jmp         EXITS
@serial:
            jsr         set_console
            jmp         shell

; Its argument from 16 on: the screen's console's window, less 16 (arg, argn, cname)
which:
            lda         argn
            cmp         #2
            bne         @done
            lda         arg                                 ; (Two digits: 10-31)
            and         #$0F
            tax
            lda         arg + 1
            and         #$0F
            clc
:
            adc         #10
            dex
            bne         :-
            cmp         #16
            bcc         @done
            sbc         #16
            ldx         #'k'
            stx         cname + 1
            ldx         #0
            cmp         #10
            bcc         :+
            sbc         #10
            ldy         #'1'
            sty         arg
            inx
:
            ora         #'0'
            sta         arg,X
            inx
            stx         argn
@done:
            rts

; $console: its console's device, #c or #k
set_console:
            LDR         r0, s_console
            LDR         r1, cname
            LDR         r2, 2
            stz         r3
            stz         r3 + 1
            lda         #$FF
            jmp         ENV_PUT

; Has the screen's console a keyboard (its consctl says)?  Asked till kdev would have found the controller (it looks
; for the last time 2.5 seconds after it starts).  OUT: C = 0 yes
keyboard:
            lda         #<(TICK_HZ / 2)
            ldx         #>(TICK_HZ / 2)
            jsr         SLEEP
            LDR         r0, s_kctl
            lda         #O_READ
            jsr         OPEN
            bcs         @no
            sta         fd
            LDR         r0, wbuf
            LDR         r1, 255
            lda         fd
            jsr         READ
            bcc         :+
            lda         #0
:
            tay
            lda         #0
            sta         wbuf,Y
            lda         fd
            jsr         CLOSE
            ldx         #0                                  ; (A line that starts keyb)
@at:
            ldy         #0
            phx
:
            lda         s_keyb,Y
            beq         @yes
            cmp         wbuf,X
            bne         :+
            inx
            iny
            bra         :-
:
            plx
            inx
            lda         wbuf,X
            bne         @at
            jsr         TICKS
            cmp         #<KBD_BY
            txa
            sbc         #>KBD_BY
            bcc         keyboard
@no:
            sec
            rts
@yes:
            plx
            clc
            rts

; Fds 0-2 on its console (cname), in place of what they are.  OUT: C = 1: there's none, and they're as they were
console:
            LDR         r0, cname
            lda         #O_RDWR
            jsr         OPEN
            bcs         @done
            sta         fd
            cmp         #0                                  ; (Fd 0: none were open)
            beq         @dup
            lda         #0
            jsr         CLOSE
            lda         #1
            jsr         CLOSE
            lda         #2
            jsr         CLOSE
            lda         fd                                  ; (The lowest free: 0)
            jsr         DUP
            lda         fd
            jsr         CLOSE
@dup:
            lda         #0
            jsr         DUP
            lda         #0
            jsr         DUP
            clc
@done:
            rts

; The boot's fds till there's a console: 0 null, 1 and 2 the kernel's messages, and on the serial port.  said: where
; its own start in them
no_console:
            LDR         r0, s_null
            lda         #O_READ
            jsr         OPEN
            LDR         r0, s_kmesg
            lda         #O_WRITE
            jsr         OPEN
            lda         #1
            jsr         DUP
            stz         r2
            stz         r2 + 1
            jsr         messages
            MOVR        said, held
            rts

; The kernel's messages from r2, 255 at most, to wbuf.  OUT: held = the bytes held
messages:
            LDR         r0, wbuf
            LDR         r1, 255
            jsr         KMESG
            sta         held
            stx         held + 1
            rts

; What's been said since no_console, on the console: it was on the serial port alone, before the screen was cleared.
; (The messages' ring full: where it starts is lost, so all there is)
show_said:
            stz         r2
            stz         r2 + 1
            jsr         messages
            lda         held + 1
            cmp         #>KMESG_SIZE
            bcc         @part
            stz         said
            stz         said + 1
@part:
            MOVR        r2, said
            jsr         messages
            sec                                             ; r1: as many as there are after it, 255 at most
            lda         held
            sbc         said
            sta         r1
            lda         held + 1
            sbc         said + 1
            bcc         @done
            beq         :+
            lda         #255
            sta         r1
:
            stz         r1 + 1
            lda         r1
            beq         @done
            clc
            adc         said
            sta         said
            bcc         :+
            inc         said + 1
:
            LDR         r0, wbuf
            lda         #1
            jsr         WRITE
            bcc         @part
@done:
            rts

; The boot script: /lib/boot, or with an S typed the ROM's.  No console after it: the ROM's (if it wasn't), then the
; console driver alone
script:
            lda         safe
            beq         :+
            PRINT       s_safe
            bra         @rom
:
            LDR         r1, s_boot
            jsr         run_script
            jsr         have_console
            bcc         @done
            PRINT       s_nocons
@rom:
            LDR         r1, s_romboot
            jsr         run_script
            jsr         have_console
            bcc         @done
            LDR         r0, s_driver
            LDR         r1, s_none
            jsr         DRIVER_START
            bcc         @done
            jmp         error
@done:
            rts

; The settings setup kept, if there are any (the program setup writes the new ones to settings.new, which then takes the
; other's place: a power cut between the two leaves it alone there).  Not with an S typed
settings:
            lda         safe
            bne         @done
            LDR         r0, s_settings
            LDR         r1, wbuf
            jsr         STAT
            LDR         r1, s_settings
            bcc         run_script
            LDR         r0, s_setnew
            LDR         r1, wbuf
            jsr         STAT
            LDR         r1, s_setnew
            bcc         run_script
@done:
            rts

; rc run on the script r1 (its arguments' list), and waited for
run_script:
            LDR         r0, s_rcl
            lda         #0
            jsr         SPAWN
            bcs         @error
            sta         child
            LDR         r0, msg
            lda         child
            jsr         WAIT
            bcs         @error
            rts
@error:
            jmp         error

; Is there a console?  The screen's, or else the serial port's: cname.  OUT: C = 0: yes
have_console:
            lda         #'k'
            sta         cname + 1
            jsr         @there
            bcc         @done
            lda         #'c'
            sta         cname + 1
@there:
            LDR         r0, cname
            lda         #O_RDWR
            jsr         OPEN
            bcs         :+
            jsr         CLOSE
            clc
:
@done:
            rts

; ****************************************************************************
; The shell, in init's place: /lib/shell's, or rc -l; if neither starts, init ends, a second on
shell:
            jsr         home
            jsr         shell_line
            LDR         r0, shline
            lda         shargs
            sta         r1
            lda         shargs + 1
            sta         r1 + 1
            jsr         EXEC
            jsr         error                               ; (Back: it couldn't be started)
            LDR         r0, s_rcl
            LDR         r1, s_rcl + S_RC_LEN
            jsr         EXEC
            jsr         error
            lda         #<TICK_HZ
            ldx         #>TICK_HZ
            jsr         SLEEP
            lda         argn                                ; (Window 0's, or the boot's: again, till there is one)
            beq         shell
            cmp         #1
            bne         :+
            lda         arg
            cmp         #'0'
            beq         shell
:
            stz         r0
            stz         r0 + 1
            lda         #1
            jmp         EXITS

; $home, where the shell starts and cd goes: the card in slot 0, if there is one, or the shell's own area of the RAM disk
home:
            LDR         r0, s_card
            LDR         r1, wbuf
            jsr         STAT
            LDR         r1, s_card
            LDR         r2, S_CARD_LEN
            bcc         :+
            LDR         r1, s_ram
            LDR         r2, S_RAM_LEN
:
            lda         r1                                  ; (Where it is, for CHDIR)
            pha
            lda         r1 + 1
            pha
            LDR         r0, s_home
            stz         r3
            stz         r3 + 1
            lda         #$FF
            jsr         ENV_PUT
            pla
            sta         r0 + 1
            pla
            sta         r0
            jmp         CHDIR

; The shell (shline, shargs): /lib/shell's first line's words, or, with no /lib/shell or none in it, rc -l
shell_line:
            LDR         r0, s_lshell
            lda         #O_READ
            jsr         OPEN
            bcs         @default
            sta         fd
            LDR         r0, shraw
            LDR         r1, SH_MAX
            lda         fd
            jsr         READ
            php
            pha
            lda         fd
            jsr         CLOSE
            pla
            plp
            bcs         @default
            sta         r2                                  ; (Its bytes)
            ldy         #0                                  ; Its words, to its line's end (.Y in, .X out)
            ldx         #0
            stz         shargs
@skip:
            jsr         @at
            bcs         @end
            cmp         #' ' + 1
            bcs         @word
            iny
            bra         @skip
@word:
            jsr         @at
            bcs         @ended
            cmp         #' ' + 1
            bcc         @ended
            sta         shline,X
            inx
            iny
            bra         @word
@ended:
            stz         shline,X                            ; (A word's 0; after the first, its arguments)
            inx
            lda         shargs
            bne         @skip
            stx         shargs
            bra         @skip
@end:
            lda         shargs
            beq         @default
            stz         shline,X                            ; (The empty one after the last)
            clc
            lda         shargs
            adc         #<shline
            sta         shargs
            lda         #>shline
            adc         #0
            sta         shargs + 1
            rts
@default:
            ldx         #S_RCL_LEN - 1
:
            lda         s_rcl,X
            sta         shline,X
            dex
            bpl         :-
            LDR         shargs, shline + S_RC_LEN
            rts
@at:                                                        ; (Byte .Y, if it's on the first line and there's room
            cpy         r2                                  ;   for it: C = 0; else C = 1)
            bcs         :+
            cpx         #SH_MAX - 1
            bcs         :+
            lda         shraw,Y
            cmp         #LF
            beq         :+
            cmp         #CR
            beq         :+
            clc
            rts
:
            sec
            rts

; The RAM disks started: the RAM disk (r: 256K of the storage driver's banks) and the shared one (s: 512K of shared
; RAM), each halved till it fits (a machine with less); each gets an empty HydraFS, and the shared one bin and lib
; (the shared caches).  One that can't start is said
ramdisks:
            LDR         r0, s_ctlr
            lda         #32
            jsr         ramdisk
            LDR         r0, s_ctls
            lda         #64
            jsr         ramdisk
            LDR         r0, s_sbin                          ; The shared caches: its bin and lib
            jsr         mkdir
            LDR         r0, s_slib

; Make directory r0 (there already, or no disk: as it is)
mkdir:
            lda         #O_READ
            ldx         #DM_DIR
            jsr         CREATE
            bcs         :+
            jmp         CLOSE
:
            rts

; RAM disk ctl file r0 started, .A banks, or half that ... (one started already: as it is)
ramdisk:
            sta         banks
            lda         #O_WRITE
            jsr         OPEN
            bcs         @error
            sta         fd
@try:
            ldx         #0                                  ; "start N"
:
            lda         s_start,X
            sta         msg,X
            inx
            cpx         #6
            bne         :-
            lda         banks
            cmp         #10
            bcc         @one
            ldy         #'0' - 1                            ; (Its tens)
:
            iny
            sec
            sbc         #10
            bcs         :-
            adc         #10
            pha
            tya
            sta         msg,X
            inx
            pla
@one:
            ora         #'0'
            sta         msg,X
            inx
            stx         r1
            stz         r1 + 1
            LDR         r0, msg
            lda         fd
            jsr         WRITE
            bcc         @done
            cmp         #E_BUSY                             ; (Started already)
            beq         @done
            cmp         #E_NOMEM
            bne         @failed
            lsr         banks                               ; (Too big: half)
            bne         @try
            lda         #E_NOMEM
@failed:
            pha
            lda         fd
            jsr         CLOSE
            pla
@error:
            jmp         error

@done:
            lda         fd
            jmp         CLOSE

; The windows' chrome: /lib/windows's lines (a card's before the ROM's: /lib's union) written to each console's wctl,
; #k/wctl and #c/wctl, a write each; an empty line, or one starting #, skipped; one longer than wbuf dropped.  No file: the console's own (the
; ROM's file says the same)
windows:
            lda         #'k'
            jsr         @console
            lda         #'c'
@console:
            pha
            ldx         #7
:
            lda         s_wctl,X
            sta         wname,X
            dex
            bpl         :-
            pla
            sta         wname + 1
            LDR         r0, s_windows
            lda         #O_READ
            jsr         OPEN
            bcc         :+
            rts
:
            sta         fd
            LDR         r0, wname
            lda         #O_WRITE
            jsr         OPEN
            bcs         @close
            sta         wfd
            stz         wn
@read:
            clc                                             ; As much more as wbuf has room for
            lda         #<wbuf
            adc         wn
            sta         r0
            lda         #>wbuf
            adc         #0
            sta         r0 + 1
            sec
            lda         #255
            sbc         wn
            sta         r1
            stz         r1 + 1
            lda         fd
            jsr         READ
            bcs         @last
            cmp         #0
            beq         @last
            clc
            adc         wn
            sta         wn
            stz         wi
@line:
            ldy         wi                                  ; A line: to its LF
:
            cpy         wn
            bcs         @part
            lda         wbuf,Y
            cmp         #LF
            beq         :+
            iny
            bra         :-
:
            sty         wj
            jsr         wline
            ldy         wj
            iny
            sty         wi
            bra         @line
@part:
            ldx         #0                                  ; (Its start, not its end: to wbuf's start)
            ldy         wi
            bne         :+
            cpy         wn                                  ; (None of it: the next)
            beq         @read
            lda         wn                                  ; (wbuf full of one line: dropped)
            cmp         #255
            bcc         @read
            stz         wn
            bra         @read
:
            cpy         wn
            bcs         :+
            lda         wbuf,Y
            sta         wbuf,X
            inx
            iny
            bra         :-
:
            stx         wn
            bra         @read
@last:
            stz         wi                                  ; (The last, with no LF)
            lda         wn
            sta         wj
            jsr         wline
            lda         wfd
            jsr         CLOSE
@close:
            lda         fd
            jsr         CLOSE
@done:
            rts

; wbuf's line wi to wj: to #c/wctl, unless it's empty or a comment (#)
wline:
            ldy         wi
            cpy         wj
            bcs         @done
            lda         wbuf,Y
            cmp         #'#'
            beq         @done
            cmp         #CR
            beq         @done
            clc
            tya
            adc         #<wbuf
            sta         r0
            lda         #>wbuf
            adc         #0
            sta         r0 + 1
            sec
            lda         wj
            sbc         wi
            sta         r1
            stz         r1 + 1
            lda         wfd
            jsr         WRITE
            bcc         @done
            jmp         error
@done:
            rts

; The namespace, built in (a bind each: its flags, new, old): what can't be bound is said, and the rest goes on
namespace:
            ldx         #0
@entry:
            lda         ns_table,X
            cmp         #$FF
            beq         @done
            pha
            lda         ns_table + 1,X
            sta         r0
            lda         ns_table + 2,X
            sta         r0 + 1
            lda         ns_table + 3,X
            sta         r1
            lda         ns_table + 4,X
            sta         r1 + 1
            pla
            phx
            jsr         BIND
            bcc         :+
            jsr         error
:
            pla
            clc
            adc         #5
            tax
            bra         @entry

@done:
            rts

; The error .A, said: "init: its text"
error:
            pha
            PRINT       s_error
            LDR         r0, msg
            pla
            jsr         ERRSTR
            PRINT       msg
            PRINT       s_crlf
            rts

; The note handler: init goes on, whatever the note (but a kill, which isn't caught)
notes:
            clc
            rts

.rodata
s_cons:     .byte       "/cons", 0
s_window:   .byte       "window", 0
s_console:  .byte       "console", 0
s_home:     .byte       "home", 0
s_card:     .byte       "/sd/0", 0
S_CARD_LEN  = * - s_card - 1
s_ram:      .byte       "/ram", 0
S_RAM_LEN   = * - s_ram - 1
s_cctl:     .byte       "#c/consctl", 0
s_kctl:     .byte       "#k/consctl", 0
s_wait:     .byte       "wait"
s_keyb:     .byte       LF, "keyb", 0
s_press:    .byte       "press Enter for a shell", CR, LF, 0
s_null:     .byte       "#n/null", 0
s_kmesg:    .byte       "#n/kmesg", 0
s_boot:     .byte       "/lib/boot", 0, 0
s_romboot:  .byte       "/rom/lib/boot", 0, 0
s_settings: .byte       "/sd/0/lib/settings", 0, 0
s_setnew:   .byte       "/sd/0/lib/settings.new", 0, 0
s_none:     .byte       0, 0
s_driver:   .byte       "cons", 0
s_safe:     .byte       "init: /rom/lib/boot (S typed)", LF, 0
s_nocons:   .byte       "init: no console from /lib/boot: /rom/lib/boot", LF, 0
s_up:       .byte       "HydraOS 2.0 for the Hydra-16", CR, LF, "init: up in task ", 0   ; (The kernel's banner is the base's)
s_hello:    .byte       "#fx/bin/hello", 0
s_args:     .byte       "from init", 0, 0
s_ended:    .byte       "init: hello ended: code $", 0
s_open:     .byte       " (", 0
s_close:    .byte       ")"
s_crlf:     .byte       CR, LF, 0
s_error:    .byte       "init: ", 0
s_rcl:      .byte       "#m/rc", 0                          ; The shell with no /lib/shell: rc -l
S_RC_LEN    = * - s_rcl
            .byte       "-l", 0, 0
S_RCL_LEN   = * - s_rcl
s_lshell:   .byte       "/lib/shell", 0
s_windows:  .byte       "/lib/windows", 0
s_wctl:     .byte       "#c/wctl", 0
s_builtin:  .byte       "init: no /rom/lib/namespace: the one built in", CR, LF, 0
s_ctlr:     .byte       "#d/r/ctl", 0
s_ctls:     .byte       "#d/s/ctl", 0
s_sbin:     .byte       "#fs/bin", 0
s_slib:     .byte       "#fs/lib", 0
s_start:    .byte       "start "
ns_table:   .byte       MREPL                               ; bind '#/' /
            .word       s_hroot, s_root
            .byte       MAFTER                              ; bind -a '#c' /dev
            .word       s_hcons, s_dev
            .byte       MAFTER                              ; bind -a '#n' /dev
            .word       s_hnull, s_dev
            .byte       MAFTER                              ; bind -a '#t' /dev
            .word       s_htime, s_dev
            .byte       MREPL                               ; bind '#m' /dev/mod
            .word       s_hmod, s_devmod
            .byte       MREPL                               ; bind '#p' /proc
            .word       s_hproc, s_proc
            .byte       MREPL                               ; bind '#d' /dev/sd
            .word       s_hsd, s_devsd
            .byte       MREPL                               ; bind '#S' /dev/spi
            .word       s_hspi, s_devspi
            .byte       $FF
s_hroot:    .byte       "#/", 0
s_hcons:    .byte       "#c", 0
s_hnull:    .byte       "#n", 0
s_htime:    .byte       "#t", 0
s_hmod:     .byte       "#m", 0
s_hproc:    .byte       "#p", 0
s_hsd:      .byte       "#d", 0
s_hspi:     .byte       "#S", 0
s_root:     .byte       "/", 0
s_dev:      .byte       "/dev", 0
s_devmod:   .byte       "/dev/mod", 0
s_proc:     .byte       "/proc", 0
s_devsd:    .byte       "/dev/sd", 0
s_devspi:   .byte       "/dev/spi", 0

.include "nslib.s"
