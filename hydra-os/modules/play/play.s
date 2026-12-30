; ****************************************************************************
; play [-l] song ... - each song in turn, as a program of its own (one that can't be played: said, and on to the next);
; -l, all of them again and again.
; play [-l] song [n] - a song (a ZSM file: the Commander X16's format, which Furnace exports) on the YM2151 and the
; Vera X's PSG, through /dev/zsm: to its end once; with n, its loop n more times; -l, its loop till it's stopped
; (Ctrl-C).  The old system's player (os_rom/sound/player.s), a program now.  A song whose name ends in .mml is a
; score (hysong.js's language: mml.inc; the YM2151's channels and the Vera X's PSG's), compiled as it plays into the
; stream hysong.js would make of it; play -o score.mml song.zsm writes that stream to a ZSM file instead.  play [-x]
; -m ch mml ... plays a line of MML on a channel (its own
; instrument, if the line doesn't name one; ch 8-23, the PSG's: its own waveform), play [-x] -c ch notes ... a chord
; (a note a channel, from ch, on its chip's); -x, the X16's MML (FMPLAY's, FMCHORD's; PSGPLAY's on the PSG: I its
; waveform register, V its volume).  A WAV file ("RIFF") plays on the Vera X's PCM (the second bank: pcm.inc).
;   The header (16 bytes): "zm", a version, the loop point (3 bytes: an offset in the file; 0: none, and a loop is
; the whole song), the PCM table's (its instruments: pcm.inc), the FM channels it uses and the PSG's (claimed:
; /dev/sndctl's claim),
; the tick rate (Hz; 0: 60), 2 reserved.  Then the stream: $00-$3F a PSG write (the register, then its value: the
; Vera X's PSG; with no card, dropped by snd), $40 an extension (the PCM's, channel 0, to pcm.inc; the
; others skipped), $41-$7F n register/value pairs, $80 the end (or the loop), $81-$FF a delay of n ticks.  While a
; PCM instrument plays, a delay sleeps a song tick at a time, the FIFO fed before each.
;   Each tick's writes, both chips', go to /dev/zsm in one write, ZSM's bytes as they are (another program's can't
; come between them); then it sleeps to the next tick by the system's tick (TICK_HZ a second: SLEEP_UNTIL), keeping
; a fraction, so the tempo is exact on average, if not each tick.  It holds the CPU for the song (PREEMPT_OFF): a
; task switch comes only as it sleeps or waits, so a tick's work isn't cut in two by another task's slice.  It reads
; the file ahead into the RAM past it (mml.inc's ring, some 15K: a score's compiled bytes go there): till that's full
; before the song's time starts, then 512 bytes at a time as it waits, when there's the time (zsm_idle).  Its end, or
; Ctrl-C, closes /dev/zsm, which gives its channels back, keyed off.
;   Its status: none; "usage"; the song's error ("play: song: why"); "not a song", "no sound", "channels busy"; a
; score's error ("channel 2: a note before an instrument" ...).

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "toollib.inc"

            HYX2_PROGRAM "play", main, 2

            .import     patches, drum_patch, drum_kc, volume_atten

HDR_SIZE        = 16            ; The header ...
H_LOOP          = 3             ;   its loop point (3) ...
H_PCM           = 6             ;   its PCM table's place (3) ...
H_FM            = 9             ;   the FM channels ...
H_PSG           = 10            ;   the PSG's (2) ...
H_RATE          = 12            ;   the tick rate (2)
FRAME_MAX       = 255           ; A tick's ZSM bytes, a write's at most
ZSM_CHUNK       = 512           ; A ZSM file's read into the ring (as it plays: zsm_idle) ...
ZSM_GAP         = TICK_HZ / 20  ;   with the next tick this far away (50 ms), if the ring's above a quarter
FOREVER         = $FF           ; loops: the loop till it's stopped
F_LOOP          = $01           ; -l
F_OUT           = $02           ; -o
F_LINE          = $04           ; -m
F_CHORD         = $08           ; -c
F_X16           = $10           ; -x
W_NOTSONG       = 1             ; wav_play's failures: not a song ...
W_NOSOUND       = 2             ;   no PCM (no Vera X) ...
W_BUSY          = 3             ;   another program has it

.zeropage
next:       .res        4                                   ; The next tick's time: a fraction (2), then the tick
period:     .res        3                                   ; A song tick in system ticks (8.16 fixed point)
in_left:    .res        2                                   ; inbuf: the bytes left ...
in_pos:     .res        1                                   ;   and the next one's place
staged:     .res        2                                   ; stage: the bytes read ahead (0: none yet)
t:          .res        2                                   ; Scratch

.bss
song:       .res        2                                   ; The song's name (its argument)
why:        .res        2                                   ; What's wrong (fail's)
fd:         .res        1                                   ; The song's fd ...
snd:        .res        1                                   ;   /dev/zsm's ...
ctl:        .res        1                                   ;   and /dev/sndctl's
loops:      .res        1                                   ; The loop's times to come (FOREVER: forever) ...
rloops:     .res        1                                   ;   and the read ahead's count of them
eof:        .res        1                                   ; <> 0: the file's end (or an error), read ahead
out:        .res        1                                   ; frame's bytes
loop:       .res        3                                   ; The loop point
hdr:        .res        HDR_SIZE
words:      .res        16                                  ; sndctl's claim
inbuf:      .res        256                                 ; The file, played from here ...
stage:      .res        256                                 ;   and read ahead into here
frame:      .res        FRAME_MAX                           ; A tick's writes (ZSM's commands, as they are)
xhead:      .res        1                                   ; An extension: its channel and count ...
xlen:       .res        1                                   ;   its bytes' count ...
xbuf:       .res        64                                  ;   and its bytes

.code
main:
            HYX2_BANKS_INIT
            jsr         tl_start
            lda         (tl_arg)                            ; The song
            bne         :+
            jmp         tl_badusage
:
            lda         tl_flags                            ; -m ch mml, -c ch notes: made a score
            and         #F_LINE | F_CHORD
            beq         :+
            jmp         mml_line
:
            MOVR        song, tl_arg
            jsr         mml_name
            stz         loops
            lda         tl_flags                            ; -o score song: the score compiled into a file
            and         #F_OUT
            beq         @times
            lda         mml
            beq         @usage
            jsr         tl_next
            beq         @usage
            jsr         open_song
            jsr         mml_load
            jmp         mml_out
@usage:
            jmp         tl_badusage
@times:
            jsr         tl_next                             ; n: the loop's times more
            beq         @args
            MOVR        r0, tl_arg
            jsr         tl_atoi
            bcc         :+
            jmp         list                                ; (Not a number: another song)
:
            lda         tl_num + 1
            ora         tl_num + 2
            ora         tl_num + 3
            bne         :+
            lda         tl_num
            cmp         #FOREVER
            bcc         :++
:
            lda         #FOREVER - 1                        ; (254 at most: 255 is forever)
:
            sta         loops
            jsr         tl_next
            beq         @args
            jmp         tl_badusage

@args:
            lda         tl_flags
            and         #F_LOOP
            beq         :+
            lda         #FOREVER
            sta         loops
:
            jsr         open_song                           ; The song, and its header (a score: read whole)
            lda         mml
            beq         :+
            jsr         mml_load
            jsr         mml_hdr
            stz         loop + 1
            stz         loop + 2
            lda         #HDR_SIZE
            sta         loop
            bra         play_sound
:
            jsr         head                                ; (A WAV file: played there)
            bcs         not_song
play_sound:
            LDR         r0, s_snd                           ; The sound driver's files
            lda         #O_WRITE
            jsr         OPEN
            bcs         no_sound
            sta         snd
            LDR         r0, s_sndctl
            lda         #O_WRITE
            jsr         OPEN
            bcs         no_sound
            sta         ctl
            jsr         open_pcm
            bcs         busy
            jsr         claim                               ; Its channels, its alone
            bcs         busy
            stz         out
            jsr         start                               ; (The song's start read before its time starts)
            jsr         rate                                ; A song tick: period
            jsr         PREEMPT_OFF                         ; (The CPU held: a switch only as it sleeps)
            jsr         TICKS                               ; The first tick: the system's next but one, so
            clc                                             ;   every song tick is timed from the start of one
            adc         #2
            bcc         :+
            inx
:
            sta         next + 2
            stx         next + 3
            jsr         SLEEP_UNTIL
            stz         next                                ; (The fraction from a half: each time rounds to the
            lda         #$80                                ;   nearest system tick, not down)
            sta         next + 1
            jmp         stream

not_song:
            LDR         r0, s_notsong
            bra         fail

no_sound:
            LDR         r0, s_nosound
            bra         fail

busy:
            LDR         r0, s_busy
; "play: song: why" on fd 2 (why at r0), and the end, why its status
fail:
            MOVR        why, r0
            jsr         tl_flush
            LDR         r0, s_name
            jsr         puts2
            MOVR        r0, song
            jsr         puts2
            LDR         r0, s_colon
            jsr         puts2
            MOVR        r0, why
            jsr         puts2
            LDR         r0, s_nl
            jsr         puts2
            MOVR        r0, why
            lda         #1
            jmp         EXITS

; The string at r0 on fd 2
puts2:
            ldy         #0
:
            lda         (r0),Y
            beq         :+
            iny
            bne         :-
:
            sty         r1
            stz         r1 + 1
            lda         #2
            jmp         WRITE

; Several songs (from song on): each played by a play of its own, and waited for.  -l: over again, if any could be
list:
            stz         t
            MOVR        tl_arg, song
@song:
            ldy         #$FF                                ; Its argument, alone
:
            iny
            lda         (tl_arg),Y
            sta         inbuf,Y
            bne         :-
            sta         inbuf + 1,Y
            LDR         r0, s_self
            LDR         r1, inbuf
            lda         #0
            jsr         SPAWN
            bcs         @cant
            pha
            LDR         r0, stage
            pla
            jsr         WAIT
            bcs         @end                                ; (A note)
            lda         stage
            bne         :+
            txa
            bne         :+
            inc         t
            bra         @next
:
            lda         #1
            sta         tl_code
            bra         @next
@cant:
            pha
            MOVR        r0, tl_arg
            pla
            jsr         tl_err
@next:
            jsr         tl_next
            bne         @song
            lda         tl_flags
            and         #F_LOOP
            beq         @end
            lda         t
            bne         list
@end:
            jmp         tl_end

; The song (its name at song) opened: fd.  Not: its error, and the end
open_song:
            MOVR        r0, song
            lda         #O_READ
            jsr         OPEN
            bcc         :+
            pha                                             ; (MOVR changes .A)
            MOVR        r0, song
            pla
            jsr         tl_err
            jmp         tl_end
:
            sta         fd
            rts

; The song's header read and looked at: a ZSM's, its loop point (none: the stream's start); or a WAV file's
; ("RIFF"), played by the second bank (wav_play), and the end.  OUT: C = 1, not a song
head:
            LDR         r0, hdr
            LDR         r1, HDR_SIZE
            lda         fd
            jsr         READ
            bcs         @not
            cmp         #HDR_SIZE
            bne         @not
            lda         hdr
            cmp         #'R'
            beq         @wav
            cmp         #'z'
            bne         @not
            lda         hdr + 1
            cmp         #'m'
            bne         @not
            ldx         #2
:
            lda         hdr + H_LOOP,X
            sta         loop,X
            dex
            bpl         :-
            lda         loop
            ora         loop + 1
            ora         loop + 2
            bne         :+
            lda         #HDR_SIZE
            sta         loop
:
            clc
            rts

@wav:
            FAR2        wav_play
            bcc         @played
            cmp         #W_NOSOUND
            bne         :+
            jmp         no_sound
:
            cmp         #W_BUSY
            bne         @not
            jmp         busy

@not:
            sec
            rts

@played:
            jmp         tl_end

; A ZSM's PCM instruments, if it has a PCM table (the second bank's: zpcm_open).  OUT: C = 0; or C = 1: another
; program has the PCM
open_pcm:
            lda         hdr + H_PCM
            ora         hdr + H_PCM + 1
            ora         hdr + H_PCM + 2
            beq         :+
            FAR2        zpcm_open
            rts
:
            clc
            rts

; sndctl's "claim $NN $PPPP": the song's FM channels and its PSG's.  OUT: C = 0; or C = 1: another program has one
claim:
            ldx         #0
:
            lda         s_claim,X
            sta         words,X
            beq         :+
            inx
            bra         :-
:
            lda         hdr + H_FM
            jsr         @byte
            lda         #' '
            sta         words,X
            inx
            lda         #'$'
            sta         words,X
            inx
            lda         hdr + H_PSG + 1
            jsr         @byte
            lda         hdr + H_PSG
            jsr         @byte
            LDR         r0, words
            stx         r1
            stz         r1 + 1
            lda         ctl
            jmp         WRITE

@byte:
            pha
            lsr
            lsr
            lsr
            lsr
            jsr         @hex
            pla
@hex:
            and         #$0F
            ora         #'0'
            cmp         #'9' + 1
            bcc         :+
            adc         #'a' - '9' - 2                      ; (C = 1)
:
            sta         words,X
            inx
            rts

; ****************************************************************************
; The stream

; The stream, to its end (and its loop, as many times as loops says): then the end (its fds closed, so its channels
; keyed off)
stream:
            jsr         byte
            bcs         @end                                ; (The file's end)
            cmp         #$40
            bcs         :+
            jmp         psg_write
:
            beq         @ext
            cmp         #$80
            bcc         @fm
            beq         @eof
            and         #$7F                                ; A delay: n ticks
            jsr         delay
            bra         stream

@ext:                                                       ; An extension
            jsr         byte
            bcs         @end
            jmp         extension

@fm:                                                        ; n register/value pairs: the command as it is, for
            pha                                             ;   the tick (the frame written first, if it hasn't
            and         #$3F                                ;   room for them)
            tax
            asl
            sec
            adc         out
            bcc         :+
            jsr         flush
:
            pla
            jsr         fput
@pair:
            jsr         byte
            bcs         @end
            jsr         fput
            jsr         byte
            bcs         @end
            jsr         fput
            dex
            bne         @pair
            bra         stream

@eof:                                                       ; The end: the loop again?
            lda         loops
            beq         @end
            cmp         #FOREVER
            beq         stream
            dec         loops
            bra         stream                              ; (The read ahead went on into the loop already)

@end:
            jsr         flush
            jmp         tl_end

; An extension (.A: its channel, bits 7-6, and its bytes' count): its bytes into xbuf; the PCM's (channel 0), with
; its instruments playable, to the second bank (zpcm_cmds).  Then the stream again (or its end)
extension:
            sta         xhead
            and         #$3F
            sta         xlen
            ldy         #0
:
            cpy         xlen
            bcs         :+
            jsr         byte
            bcs         @end
            sta         xbuf,Y
            iny
            bra         :-
:
            lda         xhead
            and         #$C0
            bne         @next
            lda         zok
            beq         @next
            FAR2        zpcm_cmds
@next:
            jmp         stream

@end:
            jsr         flush
            jmp         tl_end

; A PSG write: its register (.A), then its value, for the tick; then the stream again (or its end)
psg_write:
            ldy         out
            cpy         #FRAME_MAX - 1
            bcc         :+
            pha
            jsr         flush
            pla
:
            jsr         fput
            jsr         byte
            bcs         :+
            jsr         fput
            jmp         stream
:
            jsr         flush
            jmp         tl_end

; .A into the tick's frame
fput:
            ldy         out
            sta         frame,Y
            inc         out
            rts

; The song's next byte (inbuf filled from what was read ahead as it runs out, or from the file, waiting for it, if
; nothing was).  OUT: C = 0, .A = the byte; or C = 1: the file's end (or an error).  Keeps .X, .Y
byte:
            lda         in_left
            ora         in_left + 1
            bne         @have
            phx
            phy
            lda         staged
            ora         staged + 1
            bne         :+
            jsr         stage_read                          ; (Nothing read ahead: read it now)
            lda         staged
            ora         staged + 1
            beq         @none
:
            jsr         unstage
            ply
            plx
@have:
            lda         in_left
            bne         :+
            dec         in_left + 1
:
            dec         in_left
            phy
            ldy         in_pos
            lda         inbuf,Y
            inc         in_pos
            ply
            clc
            rts

@none:
            ply
            plx
            sec
            rts

; The song from the file's offset as it is (just past the header): nothing played yet; its first 512 bytes read
; before its time starts (a song's first tick sets its voices up)
start:
            stz         in_left
            stz         in_left + 1
            stz         staged
            stz         staged + 1
            stz         eof
            lda         loops
            sta         rloops
            lda         mml                                 ; (A score: compiled ahead, the ring full or the song
            beq         @zsm                                ;   done, before its time starts; then as it plays)
            jsr         mml_start
:
            jsr         m_step
            bcc         :-
            bra         @staged
@zsm:
            jsr         ring_open                           ; (A ZSM file: read ahead the same way, as a score's
:                                                           ;   compiled, then as it plays: zsm_idle)
            jsr         zsm_chunk
            bcc         :-
@staged:
            jsr         stage_read
            jsr         unstage
            jmp         stage_read

; What was read ahead (stage) into inbuf, which is empty: its bytes only (a score behind its time stages a step's
; few bytes at a time, and 256 copied for each took a quarter of the CPU: the song fell further behind)
unstage:
            ldx         #0
            lda         staged + 1                          ; (256: all of it)
            beq         @some
:
            lda         stage,X
            sta         inbuf,X
            inx
            bne         :-
            bra         @copied
@some:
            lda         stage,X
            sta         inbuf,X
            inx
            cpx         staged
            bne         @some
@copied:
            MOVR        in_left, staged
            stz         in_pos
            stz         staged
            stz         staged + 1
            rts

; Read ahead into stage, 256 bytes at most, if nothing's there yet: from the ring (a score's compiled, mml_stage;
; a ZSM file's read, zsm_chunk: from the file now only if the ring's empty).  OUT: staged (0: the end)
stage_read:
            lda         mml
            beq         :+
            jmp         mml_stage
:
            lda         staged
            ora         staged + 1
            bne         @done
@fill:
            lda         m_rn                                ; Something there?
            ora         m_rn + 1
            beq         :+
            jmp         ring_take
:
            lda         eof                                 ; Empty: read now, or the end
            bne         @done
            jsr         zsm_chunk
            bra         @fill
@done:
            rts

; As the player waits for its next tick, with a ZSM file: a chunk of it read into the ring, if there's room for one
; and the ring's below a quarter full, or the tick's ZSM_GAP or more away (a read's time: a card's block some 25 ms,
; /pc's longer).  A song of up to the ring's size (some 15K) was read whole before its time started
zsm_idle:
            lda         eof
            bne         @done
            lda         m_rpages                            ; Below a quarter?
            lsr
            lsr
            cmp         m_rn + 1
            bcs         zsm_chunk
            jsr         TICKS                               ; The tick ZSM_GAP or more away?
            sta         t
            stx         t + 1
            sec
            lda         next + 2
            sbc         t
            tax
            lda         next + 3
            sbc         t + 1
            bmi         @done                               ; (Late already)
            bne         zsm_chunk
            cpx         #ZSM_GAP
            bcs         zsm_chunk
@done:
            rts

; A chunk of the ZSM file (ZSM_CHUNK bytes, or to the ring's end) read into the ring at its newest, if there's room
; for one; at the file's end, on from the loop point if the loop is to be played again (rloops: so the stream finds
; it there after its $80, with no wait for a seek and a read).  OUT: C = 0, read (or the loop's seek); C = 1, no room,
; or the file's end (eof; or an error)
zsm_chunk:
            lda         eof
            bne         @no
            sec                                             ; Room: its size - m_rn >= ZSM_CHUNK?
            lda         #0
            sbc         m_rn
            lda         m_rpages
            sbc         m_rn + 1
            cmp         #>ZSM_CHUNK
            bcc         @no
            LDR         r1, ZSM_CHUNK                       ; r1: ZSM_CHUNK, or the bytes to the ring's end
            sec
            lda         #0
            sbc         m_rt
            sta         t
            lda         m_rpages
            sbc         m_rt + 1
            sta         t + 1
            cmp         #>ZSM_CHUNK
            bcs         :+
            MOVR        r1, t
:
            lda         m_rt                                ; r0: the newest's place
            sta         r0
            clc
            lda         m_rt + 1
            adc         m_rbase
            sta         r0 + 1
            lda         fd
            jsr         READ
            bcs         @end
            sta         t
            stx         t + 1
            ora         t + 1
            beq         @eof
            clc                                             ; Read: the ring on by it
            lda         m_rn
            adc         t
            sta         m_rn
            lda         m_rn + 1
            adc         t + 1
            sta         m_rn + 1
            clc
            lda         m_rt
            adc         t
            sta         m_rt
            lda         m_rt + 1
            adc         t + 1
            cmp         m_rpages                            ; (At its end: its start)
            bcc         :+
            lda         #0
:
            sta         m_rt + 1
            clc
            rts
@no:
            sec
            rts
@eof:
            lda         rloops                              ; The file's end: on at the loop point, if it's
            beq         @end                                ;   played again
            cmp         #FOREVER
            beq         :+
            dec         rloops
:
            lda         loop                                ; (SEEK from the start: r0, r1 the offset)
            sta         r0
            lda         loop + 1
            sta         r0 + 1
            lda         loop + 2
            sta         r1
            stz         r1 + 1
            ldx         #0
            lda         fd
            jsr         SEEK
            bcs         @end
            clc
            rts
@end:
            lda         #1
            sta         eof
            sec
            rts

; The tick's writes, both chips', to /dev/zsm in one write, if there are any.  Keeps .X
flush:
            lda         out
            beq         @done
            phx
            sta         r1
            stz         r1 + 1
            LDR         r0, frame
            lda         snd
            jsr         WRITE
            stz         out
            plx
@done:
            rts

; A delay of .A song ticks (1-127): the tick's writes out, the file read ahead, then a sleep till the time n song
; ticks after the last one (next += period, n times)
delay:
            tax
            jsr         flush
@tick:
            clc
            lda         next
            adc         period
            sta         next
            lda         next + 1
            adc         period + 1
            sta         next + 1
            lda         next + 2
            adc         period + 2
            sta         next + 2
            lda         next + 3
            adc         #0
            sta         next + 3
            cpx         #1                                  ; (A PCM instrument playing: fed, and slept to, a
            beq         @last                               ;   song tick at a time)
            lda         zon
            beq         @next
            phx
            FAR2        zpcm_feed
            lda         next + 2
            ldx         next + 3
            jsr         SLEEP_UNTIL
            plx
@next:
            dex
            bra         @tick

@last:
            lda         zon
            beq         :+
            FAR2        zpcm_feed
:
            jsr         stage_read                          ; (Read ahead: this is the time for it)
            lda         mml                                 ; (A score: compiled ahead till the tick before; a
            bne         :+                                  ;   ZSM file: a chunk read, if there's the time)
            jsr         zsm_idle
            bra         :++
:
            sec
            lda         next + 2
            sbc         #1
            sta         m_tick
            lda         next + 3
            sbc         #0
            sta         m_tick + 1
            jsr         mml_idle
:
            lda         next + 2
            ldx         next + 3
            jmp         SLEEP_UNTIL                         ; (A time that's passed: at once)

; A song tick in system ticks, 8.16 fixed point: period = TICK_HZ * 65536 / the rate (0: 60 Hz)
rate:
            lda         hdr + H_RATE
            sta         t
            lda         hdr + H_RATE + 1
            sta         t + 1
            ora         t
            bne         :+
            lda         #60
            sta         t
:
            stz         period                              ; The dividend, shifted out as the quotient's shifted
            stz         period + 1                          ;   in ...
            lda         #TICK_HZ
            sta         period + 2
            stz         next                                ;   and the remainder (17 bits: next isn't set yet)
            stz         next + 1
            stz         next + 2
            ldx         #24
@bit:
            asl         period
            rol         period + 1
            rol         period + 2
            rol         next
            rol         next + 1
            rol         next + 2
            lda         next
            sec
            sbc         t
            tay
            lda         next + 1
            sbc         t + 1
            pha
            lda         next + 2
            sbc         #0
            bcc         @less
            sta         next + 2
            pla
            sta         next + 1
            sty         next
            inc         period
            bra         @next

@less:
            pla
@next:
            dex
            bne         @bit
            rts

.rodata
s_snd:      .byte       "/dev/zsm", 0
s_sndctl:   .byte       "/dev/sndctl", 0
s_claim:    .byte       "claim $", 0
s_notsong:  .byte       "not a song", 0
s_nosound:  .byte       "no sound", 0
s_busy:     .byte       "channels busy", 0
s_name:     .byte       "play: ", 0
s_colon:    .byte       ": ", 0
s_nl:       .byte       LF, 0
tl_name:    .byte       "play", 0
tl_flagset: .byte       "lomcx", 0
s_self:     .byte       "#m/play", 0
tl_usage:   .byte       "play [-l] song [n]; play [-l] song ...; play -o score.mml song.zsm; play [-lx] -m|-c ch mml", 0

.include "mml.inc"
.include "toollib.s"

; ****************************************************************************
; The second bank: PCM, the Vera X's (WAV files, a ZSM's PCM instruments)

.segment "CODE2"
.include "pcm.inc"
