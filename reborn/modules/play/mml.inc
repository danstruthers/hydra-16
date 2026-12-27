; ****************************************************************************
; mml.inc - play's scores (play song.mml): sim/tools/hysong.js's score language, compiled as the song plays into the
; stream hysong.js would write to a ZSM file (the same register writes at the same ticks; play -o writes it as one),
; which the player plays as it plays a file's.  Included by play.s.
;   A score (hysong.js's header has it whole): ';' a comment; #tempo N (quarter notes a minute; 120), #rate N (its
; ticks a second; 200), #title ...; @name { ... } an instrument (gm N, a patch of the driver's; or alg fb pms ams,
; then m1 m2 c1 c2 each with mul dt1 dt2 tl ks ar d1r d2r d1l rr am; a PSG instrument, wave W [WIDTH] and env A D S
; R); A ... to H ..., MML for channels 0-7 (the YM2151's), I ... to X ..., for 8-23 (the Vera X's PSG's voices 0-15),
; a channel's lines joined in order.  MML: notes (c-b, + # -, a length, dots, ^ ties), r rests, x drums, o > < l q v
; p @ k D M L N y, _ slides, & legato, | bars, [ ... ]N repeats (on the PSG's channels, x M L N errors).
;   How: the score is read whole into memory (past the BSS: BREAK), its comments and instruments blanked out (the
; instruments kept in a table), its lines checked.  Each channel's MML is a track: a cursor through its lines (a
; repeat's start and end on a stack), its settings, and its writes waiting (a FIFO, each with its tick).  A note
; queues its attack's writes (its instrument's registers, its pitch, its key on) and leaves its key off and a
; slide's steps for later, so each track's writes come in the order of their ticks; the tracks' are merged by tick
; (a track before the ones after it: hysong.js sorts them so), the same register and value twice in a row left out
; (but key on and off, $01 and $19), each tick's pairs in chunks of 63, then the delay.  A PSG track's writes are
; the PSG's (the stream's $00-$3F, at once), from FIFOs of their own (pf_): a note's attack its waveform (a new
; instrument's), its frequency (the sound driver's word for its pitch) and its volume; then, as they come due, its
; envelope's changes (a straight line each in the volume register: the attack's from 0 to the note's volume, the
; decay's down by S, the release's from the key off to 0), its slide's steps and its key off, the earliest first
; (psg_fill).  The song's end: the longest track's time, or the last write's if that's later (a release past it);
; every YM2151 channel keyed off, every PSG voice of the score's silent.  Times are in eighths of
; hysong.js's units (192 a whole note: a dot of a 64th is half of one), as 32-bit numbers; a tick is the time's,
; rounded (round (u * rate * 5 / (tempo * 32)), exactly), and a slide's steps' times and pitches the same way.
;   The compiled bytes go into a ring that the player's read ahead (stage_read: mml_stage) takes from, and that's
; filled as the player waits for its next tick (mml_idle), the time there is; at the start, all of it.  The ring is
; the RAM past the break (mml_start: whole pages, up to $7F00, 1K at least), some 15K, so a score of that much
; compiled plays from memory as a ZSM file does: a busy passage (fast notes on many tracks, slides, envelopes) takes
; longer to compile than to play, and a ring of 1K ran dry in it (the song slowed, then hurried).  -o fills it to a
; stage (256 bytes) before each write (mml_fill), not a step's byte or two a write.
;   The driver's patches and drum map are in the second bank (patches.s: RODATA2), copied into RAM when they're
; wanted (pt_copy, pt_drum): gm N into its instrument, I N into one of its own ("#" and N), a drum into m_dbuf.

MML_INSTS       = 32            ; Instruments a score may name (and each I N it uses: one each)
INST_NAME       = 16            ; An instrument's name: 15 characters at most, then 0
PATCH_SIZE      = 26            ; A patch: $20, $38, then $40-$F8 by 8 (patches.s's)
I_KIND          = PATCH_SIZE    ; Then its kind: 0 the YM2151's, 1 the PSG's (its bytes: 0 its waveform register, 1-4
                                ;   its envelope's A, D, S and R)
INST_SIZE       = INST_NAME + PATCH_SIZE + 1
FIFO            = 32            ; A track's writes waiting (a note's attack: 26 for its instrument, 2 its pitch, 2 key on)
PFIFO           = 8             ;   a PSG track's (a note's attack: its waveform, its pitch (2), its volume)
RP_DEPTH        = 8             ; Repeats inside repeats
TRACKS          = 24            ; The channels: 0-7 the YM2151's (A-H), 8-23 the PSG's voices 0-15 (I-X)
FM_TRACKS       = 8
PSG_TRACKS      = TRACKS - FM_TRACKS
E_ATTACK        = 1             ; An envelope's segments
E_DECAY         = 2
E_RELEASE       = 3
RING_MIN        = 4             ; The compiled bytes ahead of the player: pages of RAM past the break, 4 at least ...
RING_TOP        = $7F           ;   below this page
RING_ROOM       = 140           ; A step's bytes at most: a chunk of 63 pairs, and a delay

.zeropage
cp:         .res        2                                   ; The track's cursor: its next character ...
cl:         .res        2                                   ;   and its line (its first 2 bytes the next line's place)
mp:         .res        2                                   ; A pointer (an instrument, a patch, the text)
m_x:        .res        4                                   ; Scratch (32 bits), and a pointer
m_y:        .res        4                                   ; The same
m_save:     .res        2                                   ; A place in the text kept ...
m_savel:    .res        2                                   ;   and its line
trk:        .res        1                                   ; The track (its channel)
nv:         .res        2                                   ; num's number (signed)
dl:         .res        2                                   ; len's length (eighths of units)

.bss
mml:        .res        1                                   ; <> 0: the song is a score
m_buf:      .res        2                                   ; The score's text (a LF before it, a 0 after it) ...
m_end:      .res        2                                   ;   and its end
m_tempo:    .res        2
m_rate:     .res        2
m_rate10:   .res        2                                   ; rate * 10 ...
m_c:        .res        2                                   ;   tempo * 32 ...
m_d:        .res        2                                   ;   and tempo * 64 (a tick: round (u * rate10 / d))
m_mask:     .res        3                                   ; The channels with MML: the YM2151's, the PSG's (2)
m_top:      .res        1                                   ; The last one, + 1
m_ninst:    .res        1                                   ; The instruments ...
m_insts:    .res        MML_INSTS * INST_SIZE               ;   their names and patches
m_letter:   .res        1                                   ; The track's letter (getc's)
m_pk:       .res        1                                   ; (peek's)
m_cmd:      .res        1                                   ; The command's character
m_neg:      .res        1
m_add:      .res        2                                   ; (len's)
m_div:      .res        1                                   ; (len's)
m_at:       .res        3                                   ; A write's tick
m_reg:      .res        1                                   ; (A register ...
m_r:        .res        1                                   ;   and a count)
m_bit:      .res        1
m_slot:     .res        1                                   ; (put's)
m_carr:     .res        1                                   ; The carriers (a bit each: M1, M2, C1, C2)
m_att:      .res        1                                   ; The volume's attenuation
m_kc:       .res        1                                   ; kcf's key code ...
m_kf:       .res        1                                   ;   and fraction
m_pv:       .res        2                                   ; A pitch (64ths of a semitone, signed)
m_drum:     .res        1                                   ; 1: a drum note (its key code m_dkc)
m_dkc:      .res        1
m_glide:    .res        1                                   ; (play_note's)
m_er:       .res        1                                   ; (emit's: the register ...
m_ev:       .res        1                                   ;   and value)
m_now:      .res        3                                   ; The stream's tick
m_np:       .res        1                                   ; Pairs waiting for the stream ...
m_pairs:    .res        126                                 ;   and them
m_known:    .res        32                                  ; The registers written (a bit each) ...
m_shadow:   .res        256                                 ;   their values
p_known:    .res        64                                  ; The PSG's registers written (<> 0) ...
p_shadow:   .res        64                                  ;   their values
m_h:        .res        3                                   ; A FIFO's head's tick
m_dbuf:     .res        PATCH_SIZE                          ; A drum's patch (the driver's, from the second bank)
m_iname:    .res        4                                   ; I N's instrument's name
m_kind:     .res        1                                   ; (define's: 1 the YM2151's words, 2 the PSG's)
m_dig:      .res        2                                   ; (track_msg's: the channel's digits)
m_lim:      .res        1                                   ; (-c's: the channel past the chip's last)
m_pick:     .res        1                                   ; (psg_fill's: the write it takes ...
m_pt:       .res        3                                   ;   and its tick)
m_k:        .res        2                                   ; (A slide's step's k)
m_ef:       .res        1                                   ; (An envelope's segment: from ...
m_eto:      .res        1                                   ;   to ...
m_en:       .res        1                                   ;   over so many ticks)
m_ea:       .res        1                                   ; (mul8's, div8's)
m_eb:       .res        1
m_ek:       .res        2
m_px:       .res        2                                   ; (psg_word's: the pitch ...
m_pw:       .res        2                                   ;   a semitone's width / 4 ...
m_pr:       .res        2                                   ;   the word ...
m_ps:       .res        1                                   ;   and the octaves it's halved)
m_longest:  .res        4                                   ; The longest track's time
m_ending:   .res        1                                   ; <> 0: every track done (the end's tick m_endt)
m_endt:     .res        3
m_done:     .res        1                                   ; The song's end in the stream
m_best:     .res        1                                   ; (m_next's: the track ...
m_bt:       .res        3                                   ;   and its head's tick ...
m_fast:     .res        1                                   ;   <> 0: they're the last chosen, the scan's or after)
m_msg:      .res        64                                  ; An error's text
m_a:        .res        4                                   ; tick's: the time (32 bits) ...
m_rem:      .res        2                                   ;   its fraction's numerator ...
m_q:        .res        2                                   ;   and denominator
m_w:        .res        2                                   ; mul's multiplier
m_len:      .res        1                                   ; (A word's length)
m_atpos:    .res        2                                   ; (instruments': the @)
m_line:     .res        1                                   ; <> 0: a line (-m) or a chord (-c): no instrument needed
m_x16:      .res        1                                   ; <> 0: the X16's MML (-x)
m_ch:       .res        1                                   ; (-m's and -c's channel ...
m_plen:     .res        1                                   ;   -c's commands before a note: their length ...
m_prefix:   .res        200                                 ;   and them ...
m_text:     .res        256                                 ;   the arguments joined)
m_rbase:    .res        1                                   ; The ring: its first page ...
m_rpages:   .res        1                                   ;   its pages (0: none yet) ...
m_rh:       .res        2                                   ;   the oldest byte's place in it ...
m_rt:       .res        2                                   ;   the next's place ...
m_rn:       .res        2                                   ;   and how many there are
m_tick:     .res        2                                   ; (mml_idle's: the system tick to stop at)

; Each track's (TRACKS of each)
tk_cur_lo:  .res        TRACKS                              ; Its cursor ...
tk_cur_hi:  .res        TRACKS
tk_line_lo: .res        TRACKS                              ;   and its line
tk_line_hi: .res        TRACKS
tk_first_lo: .res       TRACKS                              ; Its first line (0: none)
tk_first_hi: .res       TRACKS
tk_end:     .res        TRACKS                              ; <> 0: its MML done
tk_u0:      .res        TRACKS                              ; Its time (32 bits)
tk_u1:      .res        TRACKS
tk_u2:      .res        TRACKS
tk_u3:      .res        TRACKS
tk_t0:      .res        TRACKS                              ; Its time's tick
tk_t1:      .res        TRACKS
tk_t2:      .res        TRACKS
tk_oct:     .res        TRACKS                              ; o
tk_len:     .res        TRACKS                              ; l
tk_gate:    .res        TRACKS                              ; q
tk_vol:     .res        TRACKS                              ; v
tk_pan:     .res        TRACKS                              ; p ($20's RL)
tk_inst_lo: .res        TRACKS                              ; Its instrument (a patch; 0: none) ...
tk_inst_hi: .res        TRACKS
tk_pend_lo: .res        TRACKS                              ;   the one for its next note ...
tk_pend_hi: .res        TRACKS
tk_name_lo: .res        TRACKS                              ;   and the one @ named last
tk_name_hi: .res        TRACKS
tk_lfo:     .res        TRACKS                              ; M's sensitivities ...
tk_lfoset:  .res        TRACKS                              ;   <> 0: set
tk_tr:      .res        TRACKS                              ; k
tk_det_lo:  .res        TRACKS                              ; D
tk_det_hi:  .res        TRACKS
tk_p_lo:    .res        TRACKS                              ; Its last note's pitch ...
tk_p_hi:    .res        TRACKS
tk_haspitch: .res       TRACKS                              ;   1: there is one
tk_legato:  .res        TRACKS                              ; &
tk_slide:   .res        TRACKS                              ; _
tk_artic0:  .res        TRACKS                              ; (X16) S0: legato always
tk_katk:    .res        TRACKS                              ; (X16) K: the next note keyed on
tk_rp:      .res        TRACKS                              ; Its repeats' depth
tk_fh:      .res        TRACKS                              ; Its FIFO: the head ...
tk_fn:      .res        TRACKS                              ;   and the writes in it
tk_koff:    .res        TRACKS                              ; <> 0: a key off to come ...
tk_k0:      .res        TRACKS                              ;   at this tick
tk_k1:      .res        TRACKS
tk_k2:      .res        TRACKS
tk_sl:      .res        TRACKS                              ; <> 0: a slide's steps to come: the next's tick ...
tk_sc0:     .res        TRACKS
tk_sc1:     .res        TRACKS
tk_sc2:     .res        TRACKS
tk_s00:     .res        TRACKS                              ;   its first's ...
tk_s01:     .res        TRACKS
tk_s02:     .res        TRACKS
tk_s10:     .res        TRACKS                              ;   its end's ...
tk_s11:     .res        TRACKS
tk_s12:     .res        TRACKS
tk_sq_lo:   .res        TRACKS                              ;   its ticks (at least 1) ...
tk_sq_hi:   .res        TRACKS
tk_sf_lo:   .res        TRACKS                              ;   the pitch from ...
tk_sf_hi:   .res        TRACKS
tk_st_lo:   .res        TRACKS                              ;   and to ...
tk_st_hi:   .res        TRACKS
tk_su0:     .res        TRACKS                              ;   the note's time ...
tk_su1:     .res        TRACKS
tk_su2:     .res        TRACKS
tk_su3:     .res        TRACKS
tk_sd_lo:   .res        TRACKS                              ;   and its length
tk_sd_hi:   .res        TRACKS
; Each PSG track's (PSG_TRACKS of each, at name - FM_TRACKS,X for track .X)
tk_pk:      .res        PSG_TRACKS                          ; Its notes' volume (0-63: v's, or the X16's V)
tk_cur:     .res        PSG_TRACKS                          ; Its voice's volume, as its envelope left it
tk_ea:      .res        PSG_TRACKS                          ; Its last attack's envelope: A ...
tk_ed:      .res        PSG_TRACKS                          ;   D ...
tk_es:      .res        PSG_TRACKS                          ;   S ...
tk_er:      .res        PSG_TRACKS                          ;   R ...
tk_ep:      .res        PSG_TRACKS                          ;   and the volume
tk_eph:     .res        PSG_TRACKS                          ; The envelope's segment (0: none; E_ATTACK ...): from ...
tk_ef:      .res        PSG_TRACKS
tk_eneg:    .res        PSG_TRACKS                          ;   <> 0: down ...
tk_ead:     .res        PSG_TRACKS                          ;   by so much ...
tk_en:      .res        PSG_TRACKS                          ;   over so many ticks ...
tk_eT0:     .res        PSG_TRACKS                          ;   from this one ...
tk_eT1:     .res        PSG_TRACKS
tk_eT2:     .res        PSG_TRACKS
tk_ej:      .res        PSG_TRACKS                          ;   its next change's number ...
tk_et0:     .res        PSG_TRACKS                          ;   that one's tick ...
tk_et1:     .res        PSG_TRACKS
tk_et2:     .res        PSG_TRACKS
tk_eq:      .res        PSG_TRACKS                          ;   and the volume's change by then
; Each track's FIFO (FIFO each: track * FIFO + its place; a PSG track's PFIFO, in pf_: (track - 8) * PFIFO + its
; place) and repeats (RP_DEPTH each: track * RP_DEPTH + depth)
pf_t0:      .res        PSG_TRACKS * PFIFO
pf_t1:      .res        PSG_TRACKS * PFIFO
pf_t2:      .res        PSG_TRACKS * PFIFO
pf_reg:     .res        PSG_TRACKS * PFIFO
pf_val:     .res        PSG_TRACKS * PFIFO
fi_t0:      .res        FM_TRACKS * FIFO
fi_t1:      .res        FM_TRACKS * FIFO
fi_t2:      .res        FM_TRACKS * FIFO
fi_reg:     .res        FM_TRACKS * FIFO
fi_val:     .res        FM_TRACKS * FIFO
rp_s_lo:    .res        TRACKS * RP_DEPTH                   ; Its start (past the [) ...
rp_s_hi:    .res        TRACKS * RP_DEPTH
rp_e_lo:    .res        TRACKS * RP_DEPTH                   ;   its end (past the ] and its count) ...
rp_e_hi:    .res        TRACKS * RP_DEPTH
rp_sl_lo:   .res        TRACKS * RP_DEPTH                   ;   their lines ...
rp_sl_hi:   .res        TRACKS * RP_DEPTH
rp_el_lo:   .res        TRACKS * RP_DEPTH
rp_el_hi:   .res        TRACKS * RP_DEPTH
rp_n:       .res        TRACKS * RP_DEPTH                   ;   and the times it's still to be played
.code

; ****************************************************************************
; Loading the score

; Is the song's name a score's (it ends in .mml, in either case)?  OUT: mml
mml_name:
            stz         mml
            MOVR        mp, song
            ldy         #0
:
            lda         (mp),Y
            beq         :+
            iny
            bne         :-
:
            cpy         #4
            bcc         @no
            ldx         #3
@char:
            dey
            lda         (mp),Y
            ora         #$20
            cmp         s_mml,X
            bne         @no
            dex
            bpl         @char
            inc         mml
@no:
            rts

; The score (fd) read whole into memory past the BSS, a LF before it and a 0 after it; its comments blanked, its
; instruments read and blanked, its lines checked: #tempo, #rate, the channels with MML (m_mask).  A score that's
; wrong: fail's message (and the end)
mml_load:
            stz         r0                                  ; The break, and the text from it
            stz         r0 + 1
            jsr         BREAK
            MOVR        m_buf, r0
            MOVR        m_end, r0
            jsr         @room
            MOVR        mp, m_end
            lda         #LF
            sta         (mp)
            inc         m_end
            bne         @read
            inc         m_end + 1
@read:
            MOVR        r0, m_end
            LDR         r1, 256
            lda         fd
            jsr         READ
            bcc         :+
            jmp         fail_os
:
            stx         t + 1
            sta         t
            ora         t + 1
            beq         @all
            clc
            lda         m_end
            adc         t
            sta         m_end
            lda         m_end + 1
            adc         t + 1
            sta         m_end + 1
            jsr         @room
            bra         @read
@all:
            MOVR        mp, m_end
            lda         #0
            sta         (mp)
            jmp         prep

; (The break: room for 256 more bytes and a 0 past m_end, below $8000)
@room:
            clc
            lda         m_end
            adc         #<258
            sta         r0
            lda         m_end + 1
            adc         #>258
            sta         r0 + 1
            bcs         @big
            cmp         #>$8000
            bcs         @big
            jsr         BREAK
            bcs         @big
            rts
@big:
            LDR         r0, s_big
            jmp         fail

; The text from m_buf to m_end (its 0) read as a score: hysong.js's defaults, its comments, its instruments, its
; lines
prep:
            lda         #120
            sta         m_tempo
            stz         m_tempo + 1
            lda         #200
            sta         m_rate
            stz         m_rate + 1
            stz         m_ninst
            stz         m_mask
            stz         m_mask + 1
            stz         m_mask + 2
            jsr         uncomment
            jsr         instruments
            jsr         lines
            jmp         scale

; ; to the line's end: blanks
uncomment:
            MOVR        mp, m_buf
@char:
            lda         (mp)
            beq         @done
            cmp         #';'
            bne         @next
@blank:
            lda         (mp)
            beq         @done
            cmp         #LF
            beq         @next
            lda         #' '
            sta         (mp)
            jsr         mp_inc
            bra         @blank
@next:
            jsr         mp_inc
            bra         @char
@done:
            rts

mp_inc:
            inc         mp
            bne         :+
            inc         mp + 1
:
            rts

cp_inc:
            inc         cp
            bne         :+
            inc         cp + 1
:
            rts

; Is .A a name's character (a letter, a digit, _)?  OUT: C = 1 yes.  Keeps .A, .X, .Y
is_word:
            cmp         #'_'
            beq         @yes
            cmp         #'0'
            bcc         @no
            cmp         #'9' + 1
            bcc         @yes
            pha
            ora         #$20
            cmp         #'a'
            bcc         @not
            cmp         #'z' + 1
            bcs         @not
            pla
@yes:
            sec
            rts
@not:
            pla
@no:
            clc
            rts

; Is .A a blank (space, tab, CR, LF)?  OUT: Z = 1 yes.  Keeps .A, .X, .Y
is_blank:
            cmp         #' '
            beq         :+
            cmp         #TAB
            beq         :+
            cmp         #CR
            beq         :+
            cmp         #LF
:
            rts

; The instruments, @name { ... } (anywhere: hysong.js takes them out of the text before its lines), each read into
; m_insts and blanked
instruments:
            MOVR        cp, m_buf
@find:
            lda         (cp)
            bne         :+
            rts
:
            cmp         #'@'
            beq         :+
            jsr         cp_inc
            bra         @find
:
            MOVR        m_atpos, cp                         ; (The @: blanked from here if it's a definition)
            jsr         cp_inc
            lda         (cp)                                ; Its name
            jsr         is_word
            bcc         @find
            MOVR        m_save, cp
:
            jsr         cp_inc
            lda         (cp)
            jsr         is_word
            bcs         :-
:
            lda         (cp)                                ; Blanks, then {: a definition
            jsr         is_blank
            bne         :+
            jsr         cp_inc
            bra         :-
:
            cmp         #'{'
            bne         @find
            jsr         define
            bra         @find

; An instrument defined: its name at m_save (to the first character that isn't a name's), its body from cp (the
; {) to the }; then all of it, from the @ (m_atpos), blanked
define:
            lda         m_ninst
            cmp         #MML_INSTS
            bcc         :+
            LDR         r0, s_toomany
            jmp         fail
:
            jsr         inst_ptr                            ; m_x: its place
            ldy         #0
@name:
            lda         (m_save),Y
            jsr         is_word
            bcc         :+
            cpy         #INST_NAME - 1
            bcs         @bad
            sta         (m_x),Y
            iny
            bra         @name
:
            lda         #0
            sta         (m_x),Y
            ldy         #INST_NAME                          ; The patch: zeros, the TLs 127 (silent: hysong.js's)
:
            lda         #0
            sta         (m_x),Y
            iny
            cpy         #INST_SIZE
            bcc         :-
            ldy         #INST_NAME + 6
:
            lda         #127
            sta         (m_x),Y
            iny
            cpy         #INST_NAME + 10
            bcc         :-
            stz         m_kind                              ; (Its chip: not known yet)
            jsr         cp_inc                              ; Its body: words
            lda         #$FF                                ; (The operator: none yet)
            sta         m_r
@word:
            jsr         body_word
            bcs         @end
            jsr         voice_word
            bra         @word
@end:
            lda         m_kind                              ; (The PSG's: its kind)
            cmp         #2
            bne         :+
            ldy         #INST_NAME + I_KIND
            lda         #1
            sta         (m_x),Y
:
            inc         m_ninst
            MOVR        mp, m_atpos
@blank:                                                     ; From the @ to the }: blanks
            lda         #' '
            sta         (mp)
            lda         mp
            cmp         cp
            bne         :+
            lda         mp + 1
            cmp         cp + 1
            beq         @blanked
:
            jsr         mp_inc
            bra         @blank
@blanked:
            jmp         cp_inc

@bad:
            LDR         r0, s_badinst
            jmp         fail

; m_x = instrument .A's place in m_insts
inst_ptr:
            sta         m_x
            stz         m_x + 1
            lda         #INST_SIZE
            sta         m_w
            stz         m_w + 1
            jsr         mul16
            clc
            lda         m_x
            adc         #<m_insts
            sta         m_x
            lda         m_x + 1
            adc         #>m_insts
            sta         m_x + 1
            rts

; The body's next word: m_y = its start, .Y its length (cp past it).  OUT: C = 1 at the } (cp on it); a body with no
; } (the text's end): the instrument's error
body_word:
@skip:
            lda         (cp)
            bne         :+
            LDR         r0, s_badinst
            jmp         fail
:
            cmp         #'}'
            bne         :+
            sec
            rts
:
            jsr         is_blank
            bne         @word
            jsr         cp_inc
            bra         @skip
@word:
            MOVR        m_y, cp
            ldy         #0
:
            lda         (cp),Y
            beq         :+
            cmp         #'}'
            beq         :+
            jsr         is_blank
            beq         :+
            iny
            bne         :-
:
            tya                                             ; (cp past it)
            clc
            adc         cp
            sta         cp
            bcc         :+
            inc         cp + 1
:
            clc
            rts

; A word of an instrument's body (at m_y, .Y long), with its number after it if it takes one: gm N (the driver's
; patch N, all of it), alg, fb, pms, ams, an operator (m1 m2 c1 c2), or one of its settings (mul dt1 dt2 tl ks ar
; d1r d2r d1l rr am)
voice_word:
            sty         m_len
            ldx         #0
@try:
            lda         voice_lo,X                          ; Each name in turn
            sta         mp
            lda         voice_hi,X
            beq         @bad                                ; (None: not one)
            sta         mp + 1
            ldy         #0
:
            lda         (mp),Y
            beq         @end
            cmp         (m_y),Y
            bne         @next
            iny
            bra         :-
@end:
            cpy         m_len
            beq         @found
@next:
            inx
            bra         @try
@bad:
            LDR         r0, s_badinst
            jmp         fail

@found:
            cpx         #V_WAVE                             ; (The PSG's words)
            bcc         :+
            jmp         psg_def
:
            lda         #1                                  ; (The YM2151's)
            jsr         kind_is
            cpx         #V_M1                               ; An operator: the settings after it its
            bcc         :+
            cpx         #V_C2 + 1
            bcs         :+
            txa
            sec
            sbc         #V_M1
            sta         m_r
            rts
:
            phx                                             ; Its number
            jsr         body_word
            bcs         @nonum
            jsr         word_num
@nonum:
            plx
            bcs         @bad
            cpx         #V_GM
            beq         @gm
            lda         voice_reg,X                         ; Its byte: the voice's, or its operator's
            bpl         @set
            ldy         m_r                                 ; (An operator's setting: none chosen, an error)
            bmi         @bad
            and         #$7F
            clc
            adc         m_r
@set:
            tay
            lda         voice_mask,X                        ; The field: (byte & ~mask) | (n << shift) & mask
            eor         #$FF
            and         (m_x),Y
            sta         m_reg
            lda         nv
            phx
            pha
            lda         voice_shift,X
            tax
            pla
            cpx         #0
            beq         :++
:
            asl
            dex
            bne         :-
:
            plx
            and         voice_mask,X
            ora         m_reg
            sta         (m_x),Y
            rts

@gm:
            lda         nv + 1                              ; gm N: the driver's patch N, copied
            bne         @bad
            lda         nv
            cmp         #163
            bcs         @bad
            lda         m_x
            pha
            lda         m_x + 1
            pha
            clc
            lda         m_x
            adc         #INST_NAME
            sta         m_x
            bcc         :+
            inc         m_x + 1
:
            lda         nv
            FAR2        pt_copy
            pla
            sta         m_x + 1
            pla
            sta         m_x
            rts

; ****************************************************************************
; The driver's patches and drum map (patches.s), in the second bank

.pushseg
.segment "CODE2"

; Patch .A copied to m_x (26 bytes).  Modifies mp, m_w, m_rem
pt_copy:
            jsr         patch_of
            ldy         #PATCH_SIZE - 1
:
            lda         (mp),Y
            sta         (m_x),Y
            dey
            bpl         :-
            rts

; Drum .X's patch (its General MIDI note's) copied to m_dbuf; .A its key code.  Modifies mp, m_x, m_w, m_rem
pt_drum:
            phx
            LDR         m_x, m_dbuf
            lda         drum_patch,X
            jsr         pt_copy
            plx
            lda         drum_kc,X
            rts

; mp = the driver's patch .A (patches + .A * 26).  Keeps .X
patch_of:
            sta         m_w
            stz         m_w + 1
            lda         #PATCH_SIZE
            sta         mp
            stz         mp + 1
            stz         m_rem
            stz         m_rem + 1
            phx
            ldx         #8
:
            lsr         m_w
            bcc         :+
            clc
            lda         m_rem
            adc         mp
            sta         m_rem
            lda         m_rem + 1
            adc         mp + 1
            sta         m_rem + 1
:
            asl         mp
            rol         mp + 1
            dex
            bne         :--
            plx
            clc
            lda         m_rem
            adc         #<patches
            sta         mp
            lda         m_rem + 1
            adc         #>patches
            sta         mp + 1
            rts

.popseg

; An instrument's words all one chip's: .A this one's (1 the YM2151's, 2 the PSG's).  Keeps .X
kind_is:
            ldy         m_kind
            beq         :+
            cmp         m_kind
            beq         :+
            jmp         psg_bad
:
            sta         m_kind
            rts

; wave W [WIDTH] (W pulse, saw, triangle, noise, or 0-3; WIDTH 0-63: 63 if none) or env A D S R (0-255 each, S
; 0-63): a PSG instrument's words (voice_word's, .X which; its patch's byte 0 its waveform register, 1-4 its
; envelope)
psg_def:
            phx
            lda         m_kind                              ; (The first: a square, no envelope)
            bne         :+
            ldy         #INST_NAME
            lda         #$3F
            sta         (m_x),Y
:
            lda         #2
            jsr         kind_is
            plx
            cpx         #V_ENV
            beq         @env
            jsr         body_word                           ; wave: its waveform ...
            bcs         psg_bad
            jsr         wave_of
            bcs         psg_bad
            lsr                                             ;   (bits 7-6)
            ror
            ror
            and         #$C0
            sta         m_reg
            jsr         body_word                           ;   and its width, if a number's next
            bcs         @square
            jsr         word_num
            bcs         @unread
            lda         nv + 1
            bne         psg_bad
            lda         nv
            cmp         #64
            bcs         psg_bad
            bra         @wave
@unread:
            MOVR        cp, m_y
@square:
            lda         #$3F
@wave:
            ora         m_reg
            ldy         #INST_NAME
            sta         (m_x),Y
            rts
@env:
            lda         #1
            sta         m_slot
@num:
            jsr         body_word
            bcs         psg_bad
            jsr         word_num
            bcs         psg_bad
            lda         nv + 1
            bne         psg_bad
            lda         m_slot                              ; (S: 0-63)
            cmp         #3
            bne         :+
            lda         nv
            cmp         #64
            bcs         psg_bad
:
            lda         m_slot
            clc
            adc         #INST_NAME
            tay
            lda         nv
            sta         (m_x),Y
            inc         m_slot
            lda         m_slot
            cmp         #5
            bcc         @num
            rts

psg_bad:
            LDR         r0, s_badinst
            jmp         fail

; The waveform at m_y (.Y long): pulse, saw, triangle, noise, or 0-3.  OUT: C = 0, .A; or C = 1, not one
wave_of:
            jsr         word_num
            bcs         @name
            lda         nv + 1
            bne         @no
            lda         nv
            cmp         #4
            rts
@name:
            ldx         #0
@try:
            lda         wave_lo,X
            sta         mp
            lda         wave_hi,X
            beq         @no
            sta         mp + 1
            ldy         #0
:
            lda         (mp),Y
            beq         @end
            cmp         (m_y),Y
            bne         @next
            iny
            bra         :-
@end:
            cpy         m_len
            beq         @found
@next:
            inx
            bra         @try
@found:
            txa
            clc
            rts
@no:
            sec
            rts

; nv = the number at m_y (.Y long: decimal, a - before it allowed).  OUT: C = 1, not one.  Keeps .X
word_num:
            stz         nv
            stz         nv + 1
            stz         m_neg
            sty         m_len
            cpy         #0
            beq         @no
            ldy         #0
            lda         (m_y)
            cmp         #'-'
            bne         @digit
            inc         m_neg
            iny
            cpy         m_len
            beq         @no
@digit:
            cpy         m_len
            beq         @end
            lda         (m_y),Y
            sec
            sbc         #'0'
            cmp         #10
            bcs         @no
            jsr         nv_digit
            iny
            bra         @digit
@end:
            lda         m_neg
            beq         :+
            jsr         nv_neg
:
            clc
            rts
@no:
            sec
            rts

; nv = nv * 10 + .A.  Keeps .X, .Y
nv_digit:
            pha
            lda         nv
            sta         m_w
            lda         nv + 1
            sta         m_w + 1
            asl         nv
            rol         nv + 1
            asl         nv
            rol         nv + 1
            clc
            lda         nv
            adc         m_w
            sta         nv
            lda         nv + 1
            adc         m_w + 1
            sta         nv + 1
            asl         nv
            rol         nv + 1
            pla
            clc
            adc         nv
            sta         nv
            bcc         :+
            inc         nv + 1
:
            rts

nv_neg:
            sec
            lda         #0
            sbc         nv
            sta         nv
            lda         #0
            sbc         nv + 1
            sta         nv + 1
            rts

; The lines: each, its blanks trimmed, empty; #tempo N, #rate N or #title ...; or A-X, blanks, its MML (the channel's
; bit in m_mask).  Anything else: "what is this line?"  A channel's lines are linked, its first in tk_first: each
; one's letter and the blank after it become the place of the channel's next line (0 after its last), so its
; cursor goes from one to the next at once
lines:
            ldx         #TRACKS - 1
:
            stz         tk_first_lo,X
            stz         tk_first_hi,X
            stz         tk_line_lo,X                        ; (Each one's last so far: none)
            stz         tk_line_hi,X
            dex
            bpl         :-
            MOVR        cp, m_buf
            jsr         @lines
            ldx         #TRACKS - 1                         ; Each one's last line: 0, the end
@ends:
            lda         tk_line_hi,X
            beq         :+
            sta         mp + 1
            lda         tk_line_lo,X
            sta         mp
            lda         #0
            sta         (mp)
            ldy         #1
            sta         (mp),Y
:
            dex
            bpl         @ends
            rts

@lines:
@line:
            jsr         cp_inc                              ; (Past the LF)
@blank:
            lda         (cp)
            bne         :+
            rts
:
            cmp         #LF
            beq         @line
            jsr         is_blank
            bne         :+
            jsr         cp_inc
            bra         @blank
:
            cmp         #'#'
            beq         @hash
            sec
            sbc         #'A'
            cmp         #TRACKS
            bcs         @what
            tax
            ldy         #1
            lda         (cp),Y
            cmp         #' '
            beq         :+
            cmp         #TAB
            bne         @what
:
            jsr         mask_of
            ora         m_mask,Y
            sta         m_mask,Y
            lda         tk_line_hi,X                        ; Linked: the last one's place, or the first
            beq         @first
            sta         mp + 1
            lda         tk_line_lo,X
            sta         mp
            lda         cp
            sta         (mp)
            ldy         #1
            lda         cp + 1
            sta         (mp),Y
            bra         @last
@first:
            lda         cp
            sta         tk_first_lo,X
            lda         cp + 1
            sta         tk_first_hi,X
@last:
            lda         cp
            sta         tk_line_lo,X
            lda         cp + 1
            sta         tk_line_hi,X
@skip:                                                      ; To the line's end
            lda         (cp)
            beq         @done
            cmp         #LF
            beq         @line
            jsr         cp_inc
            bra         @skip
@done:
            rts

@what:
            LDR         r0, s_what
            jmp         fail

@hash:
            jsr         cp_inc
            MOVR        m_y, cp
            ldy         #0
:
            lda         (cp),Y
            jsr         is_word
            bcc         :+
            iny
            bra         :-
:
            sty         m_len
            ldx         #0                                  ; Which: tempo, rate or title
@which:
            lda         hash_lo,X
            sta         mp
            lda         hash_hi,X
            beq         @hashbad
            sta         mp + 1
            ldy         #0
:
            lda         (mp),Y
            beq         :+
            cmp         (m_y),Y
            bne         @nextword
            iny
            bra         :-
:
            cpy         m_len
            beq         @found
@nextword:
            inx
            bra         @which
@hashbad:
            LDR         r0, s_hash
            jmp         fail
@found:
            cpx         #2                                  ; (#title: the rest ignored)
            beq         @skip
            phx
            tya                                             ; Its number, after blanks
            clc
            adc         cp
            sta         cp
            bcc         :+
            inc         cp + 1
:
            lda         (cp)
            cmp         #' '
            beq         :+
            cmp         #TAB
            bne         :++
:
            jsr         cp_inc
            bra         :--
:
            MOVR        m_y, cp
            ldy         #0
:
            lda         (cp),Y
            cmp         #'0'
            bcc         :+
            cmp         #'9' + 1
            bcs         :+
            iny
            bra         :-
:
            jsr         word_num
            plx
            bcs         @hashbad
            lda         nv                                  ; (0: hysong.js's would divide by it)
            ora         nv + 1
            beq         @hashbad
            lda         nv
            ldy         nv + 1
            cpx         #0
            bne         :+
            sta         m_tempo
            sty         m_tempo + 1
            jmp         @skip
:
            sta         m_rate
            sty         m_rate + 1
            jmp         @skip

; rate * 10, tempo * 32 and * 64 (tick's), and the header's rate
scale:
            lda         m_rate
            sta         hdr + H_RATE
            sta         m_x
            lda         m_rate + 1
            sta         hdr + H_RATE + 1
            sta         m_x + 1
            lda         #10
            sta         m_w
            stz         m_w + 1
            jsr         mul16
            MOVR        m_rate10, m_x
            lda         m_tempo
            sta         m_c
            lda         m_tempo + 1
            sta         m_c + 1
            ldx         #5
:
            asl         m_c
            rol         m_c + 1
            dex
            bne         :-
            lda         m_c
            asl
            sta         m_d
            lda         m_c + 1
            rol
            sta         m_d + 1
            rts

; m_x = m_x * m_w (16 bits).  Keeps .X, .Y
mul16:
            phx
            lda         m_x
            sta         m_y
            lda         m_x + 1
            sta         m_y + 1
            stz         m_x
            stz         m_x + 1
            ldx         #16
:
            asl         m_x
            rol         m_x + 1
            asl         m_w
            rol         m_w + 1
            bcc         :+
            clc
            lda         m_x
            adc         m_y
            sta         m_x
            lda         m_x + 1
            adc         m_y + 1
            sta         m_x + 1
:
            dex
            bne         :--
            plx
            rts

; tl_num = tl_num * m_w (32 bits by 16; the low 32 kept; m_y used, m_w 0 after).  Keeps .Y.  A tl_num of 16 bits
; (every one of the compiler's but a tick's time): 16 steps of 16 bits in the zero page, the product shifted down as
; m_w's bits go out of it; else m_w's bits from the lowest, till none are left (rate10's are 11 or so, not 16)
mul32:
            phx
            lda         tl_num + 2
            ora         tl_num + 3
            bne         @long
            lda         m_w                                 ; m_y: the product's high 16 (0) and m_w
            sta         m_y
            lda         m_w + 1
            sta         m_y + 1
            stz         m_y + 2
            stz         m_y + 3
            ldx         #16
@b16:
            lda         m_y                                 ; m_w's next bit: tl_num into the high 16
            lsr
            bcc         :+
            clc
            lda         m_y + 2
            adc         tl_num
            sta         m_y + 2
            lda         m_y + 3
            adc         tl_num + 1
            sta         m_y + 3
:
            ror         m_y + 3                             ; (The sum's carry in at the top)
            ror         m_y + 2
            ror         m_y + 1
            ror         m_y
            dex
            bne         @b16
            ldx         #3
:
            lda         m_y,X
            sta         tl_num,X
            dex
            bpl         :-
            stz         m_w
            stz         m_w + 1
            plx
            rts
@long:
            ldx         #3
:
            lda         tl_num,X
            sta         m_y,X
            stz         tl_num,X
            dex
            bpl         :-
@bit:
            lda         m_w                                 ; None left: done
            ora         m_w + 1
            beq         @done
            lsr         m_w + 1
            ror         m_w
            bcc         @next
            clc
            lda         tl_num
            adc         m_y
            sta         tl_num
            lda         tl_num + 1
            adc         m_y + 1
            sta         tl_num + 1
            lda         tl_num + 2
            adc         m_y + 2
            sta         tl_num + 2
            lda         tl_num + 3
            adc         m_y + 3
            sta         tl_num + 3
@next:
            asl         m_y
            rol         m_y + 1
            rol         m_y + 2
            rol         m_y + 3
            bra         @bit
@done:
            plx
            rts

; tl_num = tl_num / tl_den, tl_rem the remainder (4 bytes each), as tl_div gives them (div_q).  Quickly when the quotient
; fits 16 bits (tl_den of 16 bits, and tl_num's high 16 below it: a tick's, a slide's): 16 steps of 16 bits, not
; tl_div's 32 of 32 (a quarter of the time).  Keeps .Y
div_q:
            lda         tl_den + 2
            ora         tl_den + 3
            bne         @slow
            lda         tl_num + 2                          ; tl_num's high 16 >= tl_den: tl_div's
            cmp         tl_den
            lda         tl_num + 3
            sbc         tl_den + 1
            bcc         :+
@slow:
            jmp         tl_div
:
            lda         tl_num + 2                          ; The remainder from tl_num's high 16 ...
            sta         tl_rem
            lda         tl_num + 3
            sta         tl_rem + 1
            stz         tl_num + 2
            stz         tl_num + 3
            stz         tl_rem + 2
            stz         tl_rem + 3
            ldx         #16                                 ;   and the low 16's bits into it, the quotient's
@bit:                                                       ;   into tl_num as they go out
            asl         tl_num
            rol         tl_num + 1
            rol         tl_rem
            rol         tl_rem + 1
            bcs         @sub                                ; (17 bits: past tl_den)
            lda         tl_rem
            cmp         tl_den
            lda         tl_rem + 1
            sbc         tl_den + 1
            bcc         @next
@sub:
            sec
            lda         tl_rem
            sbc         tl_den
            sta         tl_rem
            lda         tl_rem + 1
            sbc         tl_den + 1
            sta         tl_rem + 1
            inc         tl_num
@next:
            dex
            bne         @bit
            rts

; ****************************************************************************
; Ticks

; tl_num = m_a * rate10, divided by d: tl_num the quotient, tl_rem the remainder
tick_q:
            ldx         #3
:
            lda         m_a,X
            sta         tl_num,X
            dex
            bpl         :-
            MOVR        m_w, m_rate10
            jsr         mul32
            lda         m_d
            sta         tl_den
            lda         m_d + 1
            sta         tl_den + 1
            stz         tl_den + 2
            stz         tl_den + 3
            jmp         div_q

; m_at = the tick of time m_a (whole eighths): round (m_a * rate10 / d) = q + (r + c >= d), as c is d / 2
tick_at:
            jsr         tick_q
            lda         tl_num
            sta         m_at
            lda         tl_num + 1
            sta         m_at + 1
            lda         tl_num + 2
            sta         m_at + 2
            clc                                             ; r + c >= d?
            lda         tl_rem
            adc         m_c
            tax
            lda         tl_rem + 1
            adc         m_c + 1
            tay
            txa
            cmp         m_d
            tya
            sbc         m_d + 1
            bcc         @done
            inc         m_at
            bne         @done
            inc         m_at + 1
            bne         @done
            inc         m_at + 2
@done:
            rts

; m_at = the tick of time m_a + m_rem / m_q (m_q at least 1), exactly: q, r = (m_a * rate10) divmod d, then
; q + (r * m_q + m_rem * rate10 + c * m_q) / (d * m_q).  That's q + (r + c + m_rem * rate10 / m_q) / d (each a
; floor: a floor of a floor's quotient is the floor of the whole's, and (r + c) * m_q / m_q has no fraction): two
; quotients of 16 bits by 16 (div_q's quick ones), not one of 32 bits by 32 and four products
tick_of:
            jsr         tick_q
            lda         tl_num                              ; m_at = q
            sta         m_at
            lda         tl_num + 1
            sta         m_at + 1
            lda         tl_num + 2
            sta         m_at + 2
            clc                                             ; m_x = r + c ...
            lda         tl_rem
            adc         m_c
            sta         m_x
            lda         tl_rem + 1
            adc         m_c + 1
            sta         m_x + 1
            lda         #0
            adc         #0
            sta         m_x + 2
            stz         m_x + 3
            lda         m_rem                               ;   + m_rem * rate10 / m_q (below rate10) ...
            sta         tl_num
            lda         m_rem + 1
            sta         tl_num + 1
            stz         tl_num + 2
            stz         tl_num + 3
            MOVR        m_w, m_rate10
            jsr         mul32
            lda         m_q
            sta         tl_den
            lda         m_q + 1
            sta         tl_den + 1
            stz         tl_den + 2
            stz         tl_den + 3
            jsr         div_q
            jsr         x_add
            ldx         #3                                  ;   / d
:
            lda         m_x,X
            sta         tl_num,X
            dex
            bpl         :-
            lda         m_d
            sta         tl_den
            lda         m_d + 1
            sta         tl_den + 1
            stz         tl_den + 2
            stz         tl_den + 3
            jsr         div_q
            clc
            lda         m_at
            adc         tl_num
            sta         m_at
            lda         m_at + 1
            adc         tl_num + 1
            sta         m_at + 1
            lda         m_at + 2
            adc         tl_num + 2
            sta         m_at + 2
            rts

; m_x += tl_num (32 bits)
x_add:
            clc
            ldx         #0
:
            lda         m_x,X
            adc         tl_num,X
            sta         m_x,X
            inx
            txa                                             ; (C kept: cpx would change it)
            eor         #4
            bne         :-
            rts

; m_a = track trk's time
u_to_a:
            ldx         trk
            lda         tk_u0,X
            sta         m_a
            lda         tk_u1,X
            sta         m_a + 1
            lda         tk_u2,X
            sta         m_a + 2
            lda         tk_u3,X
            sta         m_a + 3
            rts

; m_a += tl_num's low 2 bytes
a_add:
            clc
            lda         m_a
            adc         tl_num
            sta         m_a
            lda         m_a + 1
            adc         tl_num + 1
            sta         m_a + 1
            bcc         :+
            inc         m_a + 2
            bne         :+
            inc         m_a + 3
:
            rts

; Track trk's time += dl, and its tick worked out again
u_add:
            ldx         trk
            clc
            lda         tk_u0,X
            adc         dl
            sta         tk_u0,X
            lda         tk_u1,X
            adc         dl + 1
            sta         tk_u1,X
            lda         tk_u2,X
            adc         #0
            sta         tk_u2,X
            lda         tk_u3,X
            adc         #0
            sta         tk_u3,X
            jsr         u_to_a
            jsr         tick_at
            ldx         trk
            lda         m_at
            sta         tk_t0,X
            lda         m_at + 1
            sta         tk_t1,X
            lda         m_at + 2
            sta         tk_t2,X
            rts

; m_at = track trk's time's tick
t_to_at:
            ldx         trk
            lda         tk_t0,X
            sta         m_at
            lda         tk_t1,X
            sta         m_at + 1
            lda         tk_t2,X
            sta         m_at + 2
            rts

; ****************************************************************************
; A track's text

; Every track at its start: its cursor at its first line's MML, its settings hysong.js's; the stream at its start
mml_reset:
            stz         m_top
            ldx         #TRACKS - 1
@track:
            lda         tk_first_lo,X
            sta         tk_line_lo,X
            clc
            adc         #2
            sta         tk_cur_lo,X
            lda         tk_first_hi,X
            sta         tk_line_hi,X
            adc         #0
            sta         tk_cur_hi,X
            jsr         mask_of                             ; (A channel with no MML: done)
            sta         m_bit
            and         m_mask,Y
            eor         m_bit
            sta         tk_end,X
            bne         :+
            lda         m_top                               ; (The last with MML: m_top)
            bne         :+
            txa
            inc         a
            sta         m_top
:
            lda         #4
            sta         tk_oct,X
            sta         tk_len,X
            lda         #7
            sta         tk_gate,X
            lda         #100
            sta         tk_vol,X
            lda         #$C0
            sta         tk_pan,X
            stz         tk_u0,X
            stz         tk_u1,X
            stz         tk_u2,X
            stz         tk_u3,X
            stz         tk_t0,X
            stz         tk_t1,X
            stz         tk_t2,X
            stz         tk_inst_lo,X
            stz         tk_inst_hi,X
            stz         tk_pend_lo,X
            stz         tk_pend_hi,X
            stz         tk_name_lo,X
            stz         tk_name_hi,X
            stz         tk_lfoset,X
            stz         tk_tr,X
            stz         tk_det_lo,X
            stz         tk_det_hi,X
            stz         tk_haspitch,X
            stz         tk_legato,X
            stz         tk_slide,X
            stz         tk_artic0,X
            stz         tk_katk,X
            stz         tk_rp,X
            stz         tk_fh,X
            stz         tk_fn,X
            stz         tk_koff,X
            stz         tk_sl,X
            cpx         #FM_TRACKS                          ; A PSG track's: its notes' volume (v 100's; a line's,
            bcc         @next                               ;   the most: the channel's own level makes it less)
            lda         #63
            ldy         m_line
            bne         :+
            lda         #100
            jsr         psg_vol
:
            sta         tk_pk - FM_TRACKS,X
            stz         tk_cur - FM_TRACKS,X
            stz         tk_eph - FM_TRACKS,X
            stz         tk_ea - FM_TRACKS,X
            stz         tk_ed - FM_TRACKS,X
            stz         tk_es - FM_TRACKS,X
            stz         tk_er - FM_TRACKS,X
            stz         tk_ep - FM_TRACKS,X
@next:
            dex
            bmi         :+
            jmp         @track
:
            stz         m_now
            stz         m_now + 1
            stz         m_now + 2
            stz         m_np
            stz         m_done
            stz         m_ending
            stz         m_fast
            ldx         #3
:
            stz         m_longest,X
            dex
            bpl         :-
            ldx         #31
:
            stz         m_known,X
            dex
            bpl         :-
            ldx         #63
:
            stz         p_known,X
            dex
            bpl         :-
            rts

; Track .X's bit in m_mask: .A, in its byte .Y (0 the YM2151's, 1 and 2 the PSG's).  Keeps .X
mask_of:
            txa
            lsr
            lsr
            lsr
            tay
            txa
            and         #7
            phx
            tax
            lda         bits,X
            plx
            rts

; The header's channels, the score's (play's, -o's): the YM2151's and the PSG's
mml_hdr:
            lda         m_mask
            sta         hdr + H_FM
            lda         m_mask + 1
            sta         hdr + H_PSG
            lda         m_mask + 2
            sta         hdr + H_PSG + 1
            rts

; cp and cl: track trk's cursor and line
cur_get:
            ldx         trk
            lda         tk_cur_lo,X
            sta         cp
            lda         tk_cur_hi,X
            sta         cp + 1
            lda         tk_line_lo,X
            sta         cl
            lda         tk_line_hi,X
            sta         cl + 1
            rts

cur_put:
            ldx         trk
            lda         cp
            sta         tk_cur_lo,X
            lda         cp + 1
            sta         tk_cur_hi,X
            lda         cl
            sta         tk_line_lo,X
            lda         cl + 1
            sta         tk_line_hi,X
            rts

; The track's next character (cp on past it), its lines joined by a blank: at a line's end (a LF, or the text's), on
; to the track's next line (its place at this one's start).  OUT: .A, Z = 1 at its end (0: cp on the text's 0).
; Keeps .X, .Y
getc:
            lda         (cp)
            beq         @line
            cmp         #LF
            beq         @line
            jsr         cp_inc
            cmp         #0                                  ; (Z = 0)
            rts

@line:
            phy
            lda         (cl)
            pha
            ldy         #1
            lda         (cl),Y
            bne         @next
            pla                                             ; (None: the end)
            ply
            lda         m_end
            sta         cp
            lda         m_end + 1
            sta         cp + 1
            lda         #0
            rts
@next:
            sta         cl + 1
            sta         cp + 1
            pla
            sta         cl
            clc                                             ; (Its MML: past the 2 bytes)
            adc         #2
            sta         cp
            bcc         :+
            inc         cp + 1
:
            ply
            lda         #' '                                ; (Z = 0)
            rts

; The next character, cp left where it was.  OUT: .A (0 at the end), Z.  Keeps .X, .Y
peek:
            lda         cp
            pha
            lda         cp + 1
            pha
            lda         cl
            pha
            lda         cl + 1
            pha
            jsr         getc
            sta         m_pk
            pla
            sta         cl + 1
            pla
            sta         cl
            pla
            sta         cp + 1
            pla
            sta         cp
            lda         m_pk
            rts

; Past the blanks.  Keeps .X, .Y
ws:
            jsr         peek
            beq         @done
            cmp         #' ' + 1
            bcs         @done
            jsr         getc
            bra         ws
@done:
            rts

; A number after the blanks: decimal or $hex, a - before it.  OUT: C = 0, nv (signed); or C = 1: none (cp past
; the blanks only)
num:
            jsr         ws
            MOVR        m_save, cp
            MOVR        m_savel, cl
            stz         m_neg
            stz         nv
            stz         nv + 1
            jsr         peek
            cmp         #'-'
            bne         :+
            jsr         getc
            inc         m_neg
:
            ldx         #0
            jsr         peek
            cmp         #'$'
            beq         @hex
@dec:
            jsr         peek
            sec
            sbc         #'0'
            cmp         #10
            bcs         @end
            jsr         nv_digit
            jsr         getc
            inx
            bra         @dec
@hex:
            jsr         getc
@hexdigit:
            jsr         peek
            jsr         hexval
            bcs         @end
            asl         nv
            rol         nv + 1
            asl         nv
            rol         nv + 1
            asl         nv
            rol         nv + 1
            asl         nv
            rol         nv + 1
            ora         nv
            sta         nv
            jsr         getc
            inx
            bra         @hexdigit
@end:
            cpx         #0
            beq         @none
            lda         m_neg
            beq         :+
            jsr         nv_neg
:
            clc
            rts
@none:
            MOVR        cp, m_save
            MOVR        cl, m_savel
            sec
            rts

; .A's value as a hex digit.  OUT: C = 0, .A; or C = 1, not one
hexval:
            cmp         #'0'
            bcc         @no
            cmp         #'9' + 1
            bcs         :+
            sbc         #'0' - 1                            ; (C = 0: one less)
            clc
            rts
:
            ora         #$20
            cmp         #'a'
            bcc         @no
            cmp         #'f' + 1
            bcs         @no
            sbc         #'a' - 11                           ; (C = 0: one less)
            clc
            rts
@no:
            sec
            rts

; A number there must be (the track's error if not)
num_must:
            jsr         num
            bcc         :+
            LDR         r0, s_nonum
            jmp         track_fail
:
            rts

; A length: a number (the track's l if none: 1-192, dividing 192, a whole note's units), dots (each half the last
; added: eighths of a unit at least), ^ and another length tied on.  OUT: dl (eighths of units)
len:
            jsr         num
            bcc         :+
            ldx         trk
            lda         tk_len,X
            sta         nv
            stz         nv + 1
:
            lda         nv + 1
            bne         @bad
            lda         nv
            beq         @bad
            cmp         #193
            bcs         @bad
            sta         m_div                               ; 192 / n: none left over
            lda         #192
            ldx         #0
:
            cmp         m_div
            bcc         :+
            sbc         m_div
            inx
            bra         :-
:
            cmp         #0
            bne         @bad
            stx         dl                                  ; * 8
            stz         dl + 1
            asl         dl
            rol         dl + 1
            asl         dl
            rol         dl + 1
            asl         dl
            rol         dl + 1
            MOVR        m_add, dl
@dot:
            jsr         peek
            cmp         #'.'
            bne         @tie
            jsr         getc
            lsr         m_add + 1
            ror         m_add
            bcs         @bad                                ; (Finer than an eighth of a unit)
            clc
            lda         dl
            adc         m_add
            sta         dl
            lda         dl + 1
            adc         m_add + 1
            sta         dl + 1
            bra         @dot
@tie:
            jsr         ws
            jsr         peek
            cmp         #'^'
            bne         @done
            jsr         getc
            lda         dl
            pha
            lda         dl + 1
            pha
            jsr         len
            pla
            tax
            pla
            clc
            adc         dl
            sta         dl
            txa
            adc         dl + 1
            sta         dl + 1
@done:
            rts

@bad:
            LDR         r0, s_badlen
            jmp         track_fail

; ****************************************************************************
; A track's writes

; Register .A = .Y at tick m_at into track trk's FIFO
put:
            pha
            ldx         trk
            lda         tk_fn,X
            cpx         #FM_TRACKS
            bcs         @psg
            cmp         #FIFO
            bcc         :+
@full:
            LDR         r0, s_toomuch
            jmp         track_fail
@psg:
            cmp         #PFIFO
            bcs         @full
            clc
            adc         tk_fh,X
            and         #PFIFO - 1
            sta         m_slot
            txa
            sec
            sbc         #FM_TRACKS
            asl
            asl
            asl
            ora         m_slot
            tax
            pla
            sta         pf_reg,X
            tya
            sta         pf_val,X
            lda         m_at
            sta         pf_t0,X
            lda         m_at + 1
            sta         pf_t1,X
            lda         m_at + 2
            sta         pf_t2,X
            ldx         trk
            inc         tk_fn,X
            rts
:
            clc
            adc         tk_fh,X
            and         #FIFO - 1
            sta         m_slot
            txa
            asl
            asl
            asl
            asl
            asl
            ora         m_slot
            tax
            pla
            sta         fi_reg,X
            tya
            sta         fi_val,X
            lda         m_at
            sta         fi_t0,X
            lda         m_at + 1
            sta         fi_t1,X
            lda         m_at + 2
            sta         fi_t2,X
            ldx         trk
            inc         tk_fn,X
            rts

; The same at the track's time
put_now:
            pha
            phy
            jsr         t_to_at
            ply
            pla
            jmp         put

; m_att = the attenuation of track trk's volume (0-127: hysong.js's atten)
att_of:
            ldx         trk
            lda         tk_vol,X
            tax
            lda         volume_atten,X
            sta         m_att
            rts

; The pending instrument into the channel at its time (hysong.js's patch): $20 (the pan, and the patch's feedback and
; algorithm), $38 (M's sensitivities, or the patch's), then $40-$F8, the carriers' levels with the volume's
; attenuation
load_inst:
            ldx         trk
            lda         tk_pend_lo,X
            sta         mp
            sta         tk_inst_lo,X
            lda         tk_pend_hi,X
            sta         mp + 1
            sta         tk_inst_hi,X
            stz         tk_pend_lo,X
            stz         tk_pend_hi,X
            cpx         #FM_TRACKS                          ; (A PSG track's: its waveform register)
            bcc         :+
            lda         (mp)
            tay
            lda         #3
            jsr         preg
            jmp         put_now
:
            lda         (mp)
            and         #$3F
            ora         tk_pan,X
            tay
            lda         trk
            ora         #$20
            jsr         put_now
            ldx         trk
            lda         tk_lfoset,X
            beq         :+
            lda         tk_lfo,X
            bra         :++
:
            ldy         #1
            lda         (mp),Y
:
            tay
            lda         trk
            ora         #$38
            jsr         put_now
            jsr         att_of
            lda         (mp)
            and         #7
            tax
            lda         carriers,X
            sta         m_carr
            stz         m_r                                 ; r: 0-23
@reg:
            lda         m_r                                 ; $40 + (r >> 2) * $20 + (r & 3) * 8 + ch
            lsr
            lsr
            tax
            lda         reg_rows,X
            sta         m_reg
            lda         m_r
            and         #3
            asl
            asl
            asl
            ora         m_reg
            ora         trk
            sta         m_reg
            lda         m_r
            clc
            adc         #2
            tay
            lda         (mp),Y
            cpx         #1                                  ; (TL, a carrier's: the attenuation added)
            bne         @put
            pha
            lda         m_r
            and         #3
            tax
            lda         bits,X
            and         m_carr
            beq         @plain
            pla
            clc
            adc         m_att
            bpl         @put
            lda         #127
            bra         @put
@plain:
            pla
@put:
            tay
            lda         m_reg
            jsr         put_now
            inc         m_r
            lda         m_r
            cmp         #24
            bcc         @reg
            rts

; The carriers' levels again (a new volume), if the track has an instrument
levels:
            ldx         trk
            lda         tk_inst_hi,X
            bne         :+
            rts
:
            sta         mp + 1
            lda         tk_inst_lo,X
            sta         mp
            jsr         att_of
            lda         (mp)
            and         #7
            tax
            lda         carriers,X
            sta         m_carr
            ldx         #0
@slot:
            lda         bits,X
            and         m_carr
            beq         @next
            phx
            txa                                             ; $60 + slot * 8 + ch = TL[slot] + atten
            asl
            asl
            asl
            ora         #$60
            ora         trk
            sta         m_reg
            txa
            clc
            adc         #6
            tay
            lda         (mp),Y
            clc
            adc         m_att
            bpl         :+
            lda         #127
:
            tay
            lda         m_reg
            jsr         put_now
            plx
@next:
            inx
            cpx         #4
            bne         @slot
            rts

; m_kc, m_kf: pitch m_pv (64ths of a semitone, MIDI's) as a key code and fraction (hysong.js's kcf: below 13, 13;
; past 108, 108 and 63 64ths)
kcf:
            lda         m_pv                                ; n = pitch >> 6 (signed), kf = pitch & 63
            and         #$3F
            sta         m_kf
            lda         m_pv
            sta         m_x
            lda         m_pv + 1
            sta         m_x + 1
            ldx         #6
:
            lda         m_x + 1
            cmp         #$80
            ror         m_x + 1
            ror         m_x
            dex
            bne         :-
            lda         m_x + 1
            bmi         @low
            bne         @high
            lda         m_x
            cmp         #13
            bcc         @low
            cmp         #109
            bcs         @high
            bra         @code
@low:
            lda         #13
            stz         m_kf
            bra         @code
@high:
            lda         #63
            sta         m_kf
            lda         #108
@code:
            sec
            sbc         #13
            ldx         #0
:
            cmp         #12
            bcc         :+
            sbc         #12
            inx
            bra         :-
:
            tay
            txa
            asl
            asl
            asl
            asl
            ora         note_codes,Y
            sta         m_kc
            asl         m_kf
            asl         m_kf
            rts

; A note (hysong.js's play): pitch m_pv, length dl; a drum if m_drum (its key code m_dkc).  Its instrument first if
; one's pending; its pitch (or a slide's steps, for later); its key on, unless it's legato or a slide; & after it:
; legato; its key off, for later (at its length's q eighths, rounded: a unit at least), unless legato
play_note:
            ldx         trk                                 ; A glide: a slide, from a pitch, not a drum
            lda         tk_slide,X
            and         tk_haspitch,X
            beq         :+
            lda         m_drum
            eor         #1
:
            sta         m_glide
            lda         tk_pend_hi,X
            beq         :+
            jsr         load_inst
:
            lda         m_glide
            beq         @pitch
            jsr         slide_start
            bra         @attack
@pitch:
            ldx         trk                                 ; (A PSG track's: its frequency)
            cpx         #FM_TRACKS
            bcc         :+
            jsr         t_to_at
            jsr         psg_fput
            bra         @attack
:
            lda         m_drum
            beq         :+
            lda         m_dkc
            sta         m_kc
            stz         m_kf
            bra         :++
:
            jsr         kcf
:
            ldy         m_kc
            lda         trk
            ora         #$28
            jsr         put_now
            ldy         m_kf
            lda         trk
            ora         #$30
            jsr         put_now
@attack:
            ldx         trk                                 ; Key on: not legato or a glide (a drum, or after K,
            lda         m_drum                              ;   always)
            ora         tk_katk,X
            bne         :+
            lda         tk_legato,X
            ora         m_glide
            bne         @pitched
:
            stz         tk_katk,X
            cpx         #FM_TRACKS                          ; (A PSG track's: its envelope)
            bcc         :+
            jsr         env_attack
            bra         @pitched
:
            ldy         trk
            lda         #$08
            jsr         put_now
            lda         trk
            ora         #$78
            tay
            lda         #$08
            jsr         put_now
@pitched:
            ldx         trk                                 ; Its pitch (a drum: none)
            stz         tk_haspitch,X
            lda         m_drum
            bne         :+
            lda         m_pv
            sta         tk_p_lo,X
            lda         m_pv + 1
            sta         tk_p_hi,X
            inc         tk_haspitch,X
:
            stz         tk_legato,X                         ; & after it
            jsr         ws
            jsr         peek
            cmp         #'&'
            bne         :+
            jsr         getc
            ldx         trk
            inc         tk_legato,X
:
            ldx         trk                                 ; (X16: S0, legato always)
            lda         tk_artic0,X
            beq         :+
            sta         tk_legato,X
:
            stz         tk_slide,X
            lda         tk_legato,X
            bne         @on
            lda         dl                                  ; Its key off: at round (dl * q / 64) units (1 at least)
            sta         tl_num
            lda         dl + 1
            sta         tl_num + 1
            stz         tl_num + 2
            stz         tl_num + 3
            lda         tk_gate,X
            sta         m_w
            stz         m_w + 1
            jsr         mul32
            clc
            lda         tl_num
            adc         #32
            sta         tl_num
            bcc         :+
            inc         tl_num + 1
            bne         :+
            inc         tl_num + 2
:
            ldx         #6                                  ; (/ 64)
:
            lsr         tl_num + 2
            ror         tl_num + 1
            ror         tl_num
            dex
            bne         :-
            lda         tl_num
            ora         tl_num + 1
            bne         :+
            inc         tl_num
:
            ldx         #3                                  ; (Eighths: * 8)
:
            asl         tl_num
            rol         tl_num + 1
            dex
            bne         :-
            jsr         u_to_a
            jsr         a_add
            jsr         tick_at
            ldx         trk
            lda         m_at
            sta         tk_k0,X
            lda         m_at + 1
            sta         tk_k1,X
            lda         m_at + 2
            sta         tk_k2,X
            lda         #1
            sta         tk_koff,X
@on:
            jmp         u_add                               ; Its time on

; A slide from the last pitch to m_pv over the note's length (dl), its steps for later: every 2 ticks from the
; note's tick to its end's (hysong.js's: each step's time and pitch rounded as it rounds them)
slide_start:
            ldx         trk
            lda         tk_p_lo,X
            sta         tk_sf_lo,X
            lda         tk_p_hi,X
            sta         tk_sf_hi,X
            lda         m_pv
            sta         tk_st_lo,X
            lda         m_pv + 1
            sta         tk_st_hi,X
            lda         dl
            sta         tk_sd_lo,X
            lda         dl + 1
            sta         tk_sd_hi,X
            lda         tk_u0,X
            sta         tk_su0,X
            lda         tk_u1,X
            sta         tk_su1,X
            lda         tk_u2,X
            sta         tk_su2,X
            lda         tk_u3,X
            sta         tk_su3,X
            lda         tk_t0,X                             ; t0 (and the first step's) ...
            sta         tk_s00,X
            sta         tk_sc0,X
            lda         tk_t1,X
            sta         tk_s01,X
            sta         tk_sc1,X
            lda         tk_t2,X
            sta         tk_s02,X
            sta         tk_sc2,X
            jsr         u_to_a                              ;   t1: the end's tick
            lda         dl
            sta         tl_num
            lda         dl + 1
            sta         tl_num + 1
            jsr         a_add
            jsr         tick_at
            ldx         trk
            lda         m_at
            sta         tk_s10,X
            sec                                             ; Q = t1 - t0, 1 at least
            sbc         tk_s00,X
            sta         tk_sq_lo,X
            lda         m_at + 1
            sta         tk_s11,X
            sbc         tk_s01,X
            sta         tk_sq_hi,X
            lda         m_at + 2
            sta         tk_s12,X
            lda         tk_sq_lo,X
            ora         tk_sq_hi,X
            bne         :+
            inc         tk_sq_lo,X
:
            lda         #1
            sta         tk_sl,X
            rts

; The slide's next step into the FIFO (its key code and fraction at its tick); none left: the slide done.  A key off
; due before the step's tick goes first
slide_step:
            jsr         slide_at
            bcc         :+
            rts
:
            ldx         trk                                 ; A key off due before it: first
            lda         tk_koff,X
            beq         @step
            lda         tk_k0,X
            cmp         m_at
            lda         tk_k1,X
            sbc         m_at + 1
            lda         tk_k2,X
            sbc         m_at + 2
            bcs         @step
            lda         m_at
            pha
            lda         m_at + 1
            pha
            lda         m_at + 2
            pha
            jsr         koff_put
            pla
            sta         m_at + 2
            pla
            sta         m_at + 1
            pla
            sta         m_at
@step:
            jmp         slide_put

; The slide's next step's tick in m_at (k in m_k, Q in m_q), if it has one (t < t1): C = 0; or C = 1, the slide done
slide_at:
            ldx         trk
            lda         tk_sc0,X                            ; t < t1?
            cmp         tk_s10,X
            lda         tk_sc1,X
            sbc         tk_s11,X
            lda         tk_sc2,X
            sbc         tk_s12,X
            bcc         :+
            stz         tk_sl,X
            sec
            rts
:
            sec                                             ; k = t - t0 (16 bits)
            lda         tk_sc0,X
            sbc         tk_s00,X
            sta         m_w
            sta         m_k
            lda         tk_sc1,X
            sbc         tk_s01,X
            sta         m_w + 1
            sta         m_k + 1
            lda         tk_sd_lo,X                          ; k * dur divmod Q
            sta         tl_num
            lda         tk_sd_hi,X
            sta         tl_num + 1
            stz         tl_num + 2
            stz         tl_num + 3
            jsr         mul32
            ldx         trk
            lda         tk_sq_lo,X
            sta         tl_den
            sta         m_q
            lda         tk_sq_hi,X
            sta         tl_den + 1
            sta         m_q + 1
            stz         tl_den + 2
            stz         tl_den + 3
            jsr         div_q
            lda         tl_rem
            sta         m_rem
            lda         tl_rem + 1
            sta         m_rem + 1
            ldx         trk                                 ; m_a = u + the quotient
            clc
            lda         tk_su0,X
            adc         tl_num
            sta         m_a
            lda         tk_su1,X
            adc         tl_num + 1
            sta         m_a + 1
            lda         tk_su2,X
            adc         tl_num + 2
            sta         m_a + 2
            lda         tk_su3,X
            adc         tl_num + 3
            sta         m_a + 3
            jsr         tick_of                             ; m_at: the step's tick
            clc
            rts

; The slide's step (slide_at's) into the FIFO at m_at: its pitch's key code and fraction (a PSG track's: its
; frequency); and t on by 2
slide_put:
            lda         m_k
            sta         m_w
            lda         m_k + 1
            sta         m_w + 1
            jsr         slide_pitch                         ; m_pv: the step's pitch
            ldx         trk
            cpx         #FM_TRACKS
            bcc         :+
            jsr         psg_fput
            bra         @next
:
            jsr         kcf
            ldy         m_kc
            lda         trk
            ora         #$28
            jsr         put
            ldy         m_kf
            lda         trk
            ora         #$30
            jsr         put
@next:
            ldx         trk                                 ; t += 2
            clc
            lda         tk_sc0,X
            adc         #2
            sta         tk_sc0,X
            bcc         :+
            inc         tk_sc1,X
            bne         :+
            inc         tk_sc2,X
:
            rts

; m_pv = from + round ((to - from) * k / Q) (k in m_w, Q in m_q): floor ((2 (to - from) k + Q) / 2Q), signed: for a
; negative delta, -floor ((2 |delta| k + Q - 1) / 2Q).  With q, r = |delta| k divmod Q (div_q's quick quotient, not
; one by 2Q's 17 bits), that's q + (2r >= Q), or for a negative delta q + (2r > Q)
slide_pitch:
            ldx         trk
            sec                                             ; Delta, its sign kept apart
            lda         tk_st_lo,X
            sbc         tk_sf_lo,X
            sta         tl_num
            lda         tk_st_hi,X
            sbc         tk_sf_hi,X
            sta         tl_num + 1
            stz         m_neg
            bpl         :+
            inc         m_neg
            sec
            lda         #0
            sbc         tl_num
            sta         tl_num
            lda         #0
            sbc         tl_num + 1
            sta         tl_num + 1
:
            stz         tl_num + 2
            stz         tl_num + 3
            jsr         mul32                               ; |delta| k divmod Q
            lda         m_q
            sta         tl_den
            lda         m_q + 1
            sta         tl_den + 1
            stz         tl_den + 2
            stz         tl_den + 3
            jsr         div_q
            lda         tl_rem                              ; m_x: 2r (17 bits)
            asl
            sta         m_x
            lda         tl_rem + 1
            rol
            sta         m_x + 1
            lda         #0
            rol
            sta         m_x + 2
            lda         m_neg                               ; 2r - Q (- 1 for a negative delta: C = 0) >= 0:
            eor         #1                                  ;   q + 1
            lsr
            lda         m_x
            sbc         m_q
            lda         m_x + 1
            sbc         m_q + 1
            lda         m_x + 2
            sbc         #0
            bcc         :+
            inc         tl_num
            bne         :+
            inc         tl_num + 1
:
            ldx         trk
            lda         m_neg
            beq         :+
            sec                                             ; (Negative: the quotient's negation)
            lda         #0
            sbc         tl_num
            sta         tl_num
            lda         #0
            sbc         tl_num + 1
            sta         tl_num + 1
:
            clc
            lda         tk_sf_lo,X
            adc         tl_num
            sta         m_pv
            lda         tk_sf_hi,X
            adc         tl_num + 1
            sta         m_pv + 1
            rts

; The track's key off, due: into the FIFO at its tick
koff_put:
            ldx         trk
            stz         tk_koff,X
            lda         tk_k0,X
            sta         m_at
            lda         tk_k1,X
            sta         m_at + 1
            lda         tk_k2,X
            sta         m_at + 2
            cpx         #FM_TRACKS                          ; (A PSG track's: its envelope's release)
            bcc         :+
            jmp         env_release
:
            ldy         trk
            lda         #$08
            jmp         put

; ****************************************************************************
; A track's MML, a command at a time

; Track trk's FIFO filled, if it can be: a slide's next step (a key off before it if it's due first), a key off, or
; the MML's next command, till there's a write.  OUT: C = 0, writes waiting; or C = 1: the track's done
tk_fill:
            ldx         trk
            lda         tk_fn,X
            beq         :+
            clc
            rts
:
            cpx         #FM_TRACKS
            bcc         :+
            jmp         psg_fill
:
            lda         tk_sl,X
            beq         :+
            jsr         slide_step
            bra         tk_fill
:
            lda         tk_koff,X
            beq         :+
            jsr         koff_put
            bra         tk_fill
:
            lda         tk_end,X
            beq         :+
            sec
            rts
:
            jsr         cur_get
            jsr         command
            jsr         cur_put
            bra         tk_fill

; A PSG track's FIFO filled (tk_fill's): the earliest of its slide's next step, its key off and its envelope's next
; change (that one to the track's time only, till its MML's done; a slide's first at a tie, then a key off); or, none
; of them, the MML's next command; till there's a write (hysong.js's compilePsg's fill).  OUT: C = 0, writes
; waiting; or C = 1: the track's done
psg_fill:
            ldx         trk
            lda         tk_fn,X
            beq         :+
            clc
            rts
:
            stz         m_pick                              ; (1 the slide, 2 the key off, 3 the envelope)
            lda         tk_sl,X
            beq         @koff
            jsr         slide_at
            bcs         psg_fill                            ; (Done: again)
            lda         #1
            sta         m_pick
            lda         m_at
            sta         m_pt
            lda         m_at + 1
            sta         m_pt + 1
            lda         m_at + 2
            sta         m_pt + 2
            ldx         trk
@koff:
            lda         tk_koff,X
            beq         @env
            lda         m_pick
            beq         :+
            lda         tk_k0,X                             ; (Before the slide's?)
            cmp         m_pt
            lda         tk_k1,X
            sbc         m_pt + 1
            lda         tk_k2,X
            sbc         m_pt + 2
            bcs         @env
:
            lda         #2
            sta         m_pick
            lda         tk_k0,X
            sta         m_pt
            lda         tk_k1,X
            sta         m_pt + 1
            lda         tk_k2,X
            sta         m_pt + 2
@env:
            lda         tk_eph - FM_TRACKS,X
            beq         @go
            lda         m_pick
            beq         :+
            lda         tk_et0 - FM_TRACKS,X                ; (Before the others?)
            cmp         m_pt
            lda         tk_et1 - FM_TRACKS,X
            sbc         m_pt + 1
            lda         tk_et2 - FM_TRACKS,X
            sbc         m_pt + 2
            bcs         @go
:
            lda         tk_end,X                            ; (To the track's time, till its MML's done)
            bne         :+
            lda         tk_t0,X
            cmp         tk_et0 - FM_TRACKS,X
            lda         tk_t1,X
            sbc         tk_et1 - FM_TRACKS,X
            lda         tk_t2,X
            sbc         tk_et2 - FM_TRACKS,X
            bcc         @go
:
            lda         #3
            sta         m_pick
@go:
            lda         m_pick
            beq         @command
            cmp         #2
            bcc         @slide
            beq         @key
            jsr         env_step
            jmp         psg_fill
@key:
            jsr         koff_put
            jmp         psg_fill
@slide:
            jsr         slide_put                           ; (slide_at's m_at, m_k and m_q kept)
            jmp         psg_fill
@command:
            lda         tk_end,X
            beq         :+
            sec
            rts
:
            jsr         cur_get
            jsr         command
            jsr         cur_put
            jmp         psg_fill

; ****************************************************************************
; A PSG track's voice: its registers, its frequency, its volume and envelope

; Register .A (0-3) of track trk's voice: 4 (trk - 8) + .A.  Keeps .X, .Y
preg:
            sta         m_reg
            lda         trk
            sec
            sbc         #FM_TRACKS
            asl
            asl
            ora         m_reg
            rts

; The voice's volume register, its speakers (tk_pan) and volume .A, into the FIFO at tick m_at
vol_put:
            ldx         trk
            ora         tk_pan,X
            tay
            lda         #2
            jsr         preg
            jmp         put

; The voice's frequency for pitch m_pv, its two registers into the FIFO at tick m_at
psg_fput:
            jsr         psg_word
            ldy         m_pr
            lda         #0
            jsr         preg
            jsr         put
            ldy         m_pr + 1
            lda         #1
            jsr         preg
            jmp         put

; m_pr = the PSG's frequency word for pitch m_pv (64ths of a semitone over MIDI note 0, taken as 0 to 131 and 63
; 64ths), as the sound driver works it out (snd.s's psg_pitch; hysong.js's psgWord): the octave C9-C10's words
; (psg_tab), the 64ths between its semitones a straight line, halved to the note's octave, rounded
psg_word:
            lda         m_pv + 1
            bmi         @low
            cmp         #>(132 * 64)
            bcs         @high
            sta         m_px + 1
            lda         m_pv
            sta         m_px
            bra         @ok
@low:
            stz         m_px
            stz         m_px + 1
            bra         @ok
@high:
            lda         #<(132 * 64 - 1)
            sta         m_px
            lda         #>(132 * 64 - 1)
            sta         m_px + 1
@ok:
            lda         m_px                                ; The note (px / 64) ...
            asl
            rol         m_px + 1
            asl
            rol         m_px + 1
            lda         m_px
            and         #$3F
            sta         m_px                                ;   and its 64ths
            lda         m_px + 1
            ldx         #0                                  ; The octaves below the table's
@octave:
            cmp         #120
            bcs         :+
            adc         #12                                 ; (C = 0)
            inx
            bra         @octave
:
            stx         m_ps
            sbc         #120                                ; (C = 1) The semitone in it, 0-11
            asl
            tax
            sec                                             ; Its width to the next / 4
            lda         psg_tab + 2,X
            sbc         psg_tab,X
            sta         m_pw
            lda         psg_tab + 3,X
            sbc         psg_tab + 1,X
            lsr
            ror         m_pw
            lsr
            ror         m_pw
            sta         m_pw + 1
            stz         m_pr                                ; * the 64ths (6 bits) / 16
            stz         m_pr + 1
            ldy         #6
@multiply:
            lsr         m_px
            bcc         :+
            clc
            lda         m_pr
            adc         m_pw
            sta         m_pr
            lda         m_pr + 1
            adc         m_pw + 1
            sta         m_pr + 1
:
            asl         m_pw
            rol         m_pw + 1
            dey
            bne         @multiply
            ldy         #4
:
            lsr         m_pr + 1
            ror         m_pr
            dey
            bne         :-
            clc                                             ; + the semitone's word
            lda         m_pr
            adc         psg_tab,X
            sta         m_pr
            lda         m_pr + 1
            adc         psg_tab + 1,X
            sta         m_pr + 1
            ldx         m_ps                                ; Halved to the note's octave, rounded (the last
            beq         @done                               ;   bit out added)
:
            lsr         m_pr + 1
            ror         m_pr
            dex
            bne         :-
            lda         m_pr
            adc         #0
            sta         m_pr
            lda         m_pr + 1
            adc         #0
            sta         m_pr + 1
@done:
            rts

; The PSG's volume (0-63) for v .A (0-127): 63 less 1.5 of its attenuation (att_of's), 0 at least (the sound
; driver's 1.5 of its 0.5 dB steps a TL step); v 0, 0.  Keeps .X
psg_vol:
            cmp         #0
            beq         @done
            phx
            tax
            lda         volume_atten,X
            plx
            sta         m_att
            lsr
            clc
            adc         m_att
            sta         m_att
            lda         #63
            sec
            sbc         m_att
            bcs         @done
            lda         #0
@done:
            rts

; A note's attack on the voice (play_note's, at the track's time): its instrument's envelope (none: a line's with
; none) and its volume kept for the note; its volume register (0 if it rises, else the note's), and the envelope's
; first segment
env_attack:
            jsr         t_to_at
            ldx         trk
            lda         tk_pk - FM_TRACKS,X
            sta         tk_ep - FM_TRACKS,X
            stz         tk_eph - FM_TRACKS,X
            stz         tk_ea - FM_TRACKS,X
            stz         tk_ed - FM_TRACKS,X
            stz         tk_es - FM_TRACKS,X
            stz         tk_er - FM_TRACKS,X
            lda         tk_inst_hi,X
            beq         @set
            sta         mp + 1
            lda         tk_inst_lo,X
            sta         mp
            ldy         #1
            lda         (mp),Y
            sta         tk_ea - FM_TRACKS,X
            iny
            lda         (mp),Y
            sta         tk_ed - FM_TRACKS,X
            iny
            lda         (mp),Y
            sta         tk_es - FM_TRACKS,X
            iny
            lda         (mp),Y
            sta         tk_er - FM_TRACKS,X
@set:
            lda         tk_ea - FM_TRACKS,X
            beq         @full
            sta         m_en                                ; Rising: from 0 over A
            stz         tk_cur - FM_TRACKS,X
            lda         #0
            jsr         vol_put
            ldx         trk
            stz         m_ef
            lda         tk_ep - FM_TRACKS,X
            sta         m_eto
            lda         #E_ATTACK
            jmp         env_seg
@full:
            lda         tk_ep - FM_TRACKS,X                 ; At once: then the decay
            sta         tk_cur - FM_TRACKS,X
            jsr         vol_put
            jmp         env_decay

; The key off (koff_put's, at tick m_at): the envelope's release, from the volume now over R ticks; R 0 (or
; silent already), the volume 0 at once
env_release:
            ldx         trk
            stz         tk_eph - FM_TRACKS,X
            lda         tk_er - FM_TRACKS,X
            beq         @now
            sta         m_en
            lda         tk_cur - FM_TRACKS,X
            beq         @now
            sta         m_ef
            stz         m_eto
            lda         #E_RELEASE
            jmp         env_seg
@now:
            stz         tk_cur - FM_TRACKS,X
            lda         #0
            jmp         vol_put

; The decay, from tick m_at: from the note's volume down by S (to 0 at most) over D ticks, if both are more than 0
env_decay:
            ldx         trk
            lda         tk_ed - FM_TRACKS,X
            beq         @none
            sta         m_en
            lda         tk_ep - FM_TRACKS,X
            sta         m_ef
            sec
            sbc         tk_es - FM_TRACKS,X
            bcs         :+
            lda         #0
:
            sta         m_eto
            cmp         m_ef
            beq         @none
            lda         #E_DECAY
            jmp         env_seg
@none:
            rts

; The envelope's segment: .A its kind, from m_ef to m_eto over m_en ticks (1 at least) from tick m_at, its next
; change worked out; none to make (the same volume): the next segment at once (env_done)
env_seg:
            ldx         trk
            sta         tk_eph - FM_TRACKS,X
            lda         m_ef
            sta         tk_ef - FM_TRACKS,X
            lda         m_en
            sta         tk_en - FM_TRACKS,X
            lda         m_at
            sta         tk_eT0 - FM_TRACKS,X
            lda         m_at + 1
            sta         tk_eT1 - FM_TRACKS,X
            lda         m_at + 2
            sta         tk_eT2 - FM_TRACKS,X
            lda         #1
            sta         tk_ej - FM_TRACKS,X
            stz         tk_eneg - FM_TRACKS,X
            sec                                             ; |to - from|, and down or up
            lda         m_eto
            sbc         m_ef
            bcs         :+
            eor         #$FF
            inc         a
            inc         tk_eneg - FM_TRACKS,X
:
            sta         tk_ead - FM_TRACKS,X
            bne         env_next
; The segment done: after the attack, the decay (from the attack's end, T + n); else none
env_done:
            ldx         trk
            lda         tk_eph - FM_TRACKS,X
            stz         tk_eph - FM_TRACKS,X
            cmp         #E_ATTACK
            bne         @none
            clc
            lda         tk_eT0 - FM_TRACKS,X
            adc         tk_en - FM_TRACKS,X
            sta         m_at
            lda         tk_eT1 - FM_TRACKS,X
            adc         #0
            sta         m_at + 1
            lda         tk_eT2 - FM_TRACKS,X
            adc         #0
            sta         m_at + 2
            jmp         env_decay
@none:
            rts

; The segment's next change, its jth (of |d|): at tick T + k, k = ceil (j n / |d|); the volume's change by then,
; q = floor (|d| k / n) (several at one tick: the last)
env_next:
            ldx         trk
            lda         tk_ej - FM_TRACKS,X                 ; k = (j n + |d| - 1) / |d|
            sta         m_ea
            lda         tk_en - FM_TRACKS,X
            jsr         mul8
            ldx         trk
            clc
            lda         m_ek
            adc         tk_ead - FM_TRACKS,X
            sta         m_ek
            bcc         :+
            inc         m_ek + 1
:
            lda         m_ek
            bne         :+
            dec         m_ek + 1
:
            dec         m_ek
            lda         tk_ead - FM_TRACKS,X
            jsr         div8
            ldx         trk
            lda         m_ek                                ; (k: n at most)
            sta         m_ea
            clc
            adc         tk_eT0 - FM_TRACKS,X
            sta         tk_et0 - FM_TRACKS,X
            lda         tk_eT1 - FM_TRACKS,X
            adc         #0
            sta         tk_et1 - FM_TRACKS,X
            lda         tk_eT2 - FM_TRACKS,X
            adc         #0
            sta         tk_et2 - FM_TRACKS,X
            lda         tk_ead - FM_TRACKS,X                ; q = |d| k / n
            jsr         mul8
            ldx         trk
            lda         tk_en - FM_TRACKS,X
            jsr         div8
            ldx         trk
            lda         m_ek
            sta         tk_eq - FM_TRACKS,X
            rts

; The envelope's next change into the FIFO (the volume register at its tick); the segment done at its last
env_step:
            ldx         trk
            lda         tk_et0 - FM_TRACKS,X
            sta         m_at
            lda         tk_et1 - FM_TRACKS,X
            sta         m_at + 1
            lda         tk_et2 - FM_TRACKS,X
            sta         m_at + 2
            lda         tk_eneg - FM_TRACKS,X
            bne         :+
            clc
            lda         tk_ef - FM_TRACKS,X
            adc         tk_eq - FM_TRACKS,X
            bra         :++
:
            sec
            lda         tk_ef - FM_TRACKS,X
            sbc         tk_eq - FM_TRACKS,X
:
            sta         tk_cur - FM_TRACKS,X
            jsr         vol_put
            ldx         trk
            lda         tk_eq - FM_TRACKS,X
            cmp         tk_ead - FM_TRACKS,X
            bne         :+
            jmp         env_done
:
            inc         a
            sta         tk_ej - FM_TRACKS,X
            jmp         env_next

; m_ek = .A * m_ea (8 bits by 8).  Keeps .X
mul8:
            sta         m_ek
            lda         #0
            ldy         #8
            lsr         m_ek
:
            bcc         :+
            clc
            adc         m_ea
:
            ror
            ror         m_ek
            dey
            bne         :--
            sta         m_ek + 1
            rts

; m_ek = m_ek / .A (16 bits by 8; .A not 0), the remainder in .A.  Keeps .X.  A quotient of 8 bits (m_ek's high
; byte below .A, as an envelope's are): 8 steps, from that byte
div8:
            sta         m_eb
            lda         m_ek + 1
            cmp         m_eb
            bcs         @all
            stz         m_ek + 1
            ldy         #8
@bit8:
            asl         m_ek
            rol
            bcs         @sub8
            cmp         m_eb
            bcc         @next8
@sub8:
            sbc         m_eb                                ; (C = 1)
            inc         m_ek
@next8:
            dey
            bne         @bit8
            rts
@all:
            lda         #0
            ldy         #16
@bit:
            asl         m_ek
            rol         m_ek + 1
            rol
            bcs         @sub
            cmp         m_eb
            bcc         @next
@sub:
            sbc         m_eb                                ; (C = 1)
            inc         m_ek
@next:
            dey
            bne         @bit
            rts

; Not on a PSG track (x, M, L, N: the YM2151's)
fm_only:
            lda         trk
            cmp         #FM_TRACKS
            bcs         :+
            rts
:
            LDR         r0, s_ymonly
            jmp         track_fail

; The track's next command (cp at it)
command:
            jsr         ws
            jsr         getc
            bne         :+
            jmp         track_end
:
            sta         m_cmd
            lda         m_x16                               ; The X16's: its letters in either case
            beq         @hy
            lda         m_cmd
            cmp         #'a'
            bcc         :+
            cmp         #'z' + 1
            bcs         :+
            and         #$DF
:
            ldx         #0
@xfind:
            ldy         x16_chars,X
            beq         @what
            cmp         x16_chars,X
            beq         @xfound
            inx
            bra         @xfind
@xfound:
            lda         x16_hi,X
            pha
            lda         x16_lo,X
            pha
            rts
@hy:
            lda         m_cmd
            ldx         #0                                  ; Which: the commands' characters
@find:
            ldy         cmd_chars,X
            beq         @what
            cmp         cmd_chars,X
            beq         @found
            inx
            bra         @find
@found:
            lda         cmd_hi,X
            pha
            lda         cmd_lo,X
            pha
            rts                                             ; (Its routine)
@what:
            lda         m_cmd
; "what is C" (.A), the track's
what_cmd:
            pha
            LDR         r0, s_whatis
            jsr         msg_start
            pla
            jsr         msg_char
            jmp         track_msg

; The track's MML done: its time the longest's, if it's past it
track_end:
            ldx         trk
            lda         #1
            sta         tk_end,X
            lda         m_longest                           ; longest < u?
            cmp         tk_u0,X
            lda         m_longest + 1
            sbc         tk_u1,X
            lda         m_longest + 2
            sbc         tk_u2,X
            lda         m_longest + 3
            sbc         tk_u3,X
            bcs         :+
            lda         tk_u0,X
            sta         m_longest
            lda         tk_u1,X
            sta         m_longest + 1
            lda         tk_u2,X
            sta         m_longest + 2
            lda         tk_u3,X
            sta         m_longest + 3
:
            rts

; c-b: a note (+ or # sharp, - flat; a length): ((o + 1) * 12 + its semitone + k) * 64 + D
c_note:
            lda         m_cmd
            sec
            sbc         #'a'
            tax
            lda         semis,X
            sta         m_pv                                ; (The semitone, then the accidentals)
            stz         m_pv + 1
@acc:
            jsr         peek
            cmp         #'+'
            beq         @up
            cmp         #'#'
            beq         @up
            cmp         #'-'
            bne         @len
            jsr         getc
            lda         m_pv
            bne         :+
            dec         m_pv + 1
:
            dec         m_pv
            bra         @acc
@up:
            jsr         getc
            inc         m_pv
            bne         @acc
            inc         m_pv + 1
            bra         @acc
@len:
            jsr         len
            ldx         trk                                 ; An instrument there must be (a line's or a chord's:
            lda         m_line                              ;   the channel's own plays)
            bne         :+
            lda         tk_inst_hi,X
            ora         tk_pend_hi,X
            bne         :+
            LDR         r0, s_noinst
            jmp         track_fail
:
            lda         tk_oct,X                            ; (o + 1) * 12 (o signed) ...
            clc
            adc         #1
            sta         m_x
            lda         #0
            bit         m_x
            bpl         :+
            lda         #$FF
:
            sta         m_x + 1
            lda         #12
            sta         m_w
            stz         m_w + 1
            jsr         mul16
            clc                                             ;   + the semitone
            lda         m_x
            adc         m_pv
            sta         m_pv
            lda         m_x + 1
            adc         m_pv + 1
            sta         m_pv + 1
            ldx         trk                                 ;   + k
            lda         tk_tr,X
            jsr         pv_add_s
            ldx         #6                                  ;   * 64
:
            asl         m_pv
            rol         m_pv + 1
            dex
            bne         :-
            ldx         trk                                 ;   + D
            clc
            lda         m_pv
            adc         tk_det_lo,X
            sta         m_pv
            lda         m_pv + 1
            adc         tk_det_hi,X
            sta         m_pv + 1
            stz         m_drum
            jmp         play_note

; m_pv += .A (signed)
pv_add_s:
            ldy         #0
            cmp         #$80
            bcc         :+
            dey
:
            clc
            adc         m_pv
            sta         m_pv
            tya
            adc         m_pv + 1
            sta         m_pv + 1
            rts

; r: a rest
c_rest:
            jsr         len
            jmp         u_add

; x N: a General MIDI drum (the driver's patch and key code); the instrument @ named last for the notes after it
c_drum:
            jsr         fm_only
            jsr         num_must
            lda         nv + 1
            bne         @bad
            lda         nv
            cmp         #128
            bcs         @bad
            tax
            FAR2        pt_drum
            sta         m_dkc
            ldx         trk
            lda         #<m_dbuf
            sta         tk_pend_lo,X
            lda         #>m_dbuf
            sta         tk_pend_hi,X
            stz         tk_slide,X
            stz         tk_legato,X
            jsr         len
            lda         #1
            sta         m_drum
            jsr         play_note
            ldx         trk
            stz         tk_inst_lo,X
            stz         tk_inst_hi,X
            lda         tk_name_lo,X
            sta         tk_pend_lo,X
            lda         tk_name_hi,X
            sta         tk_pend_hi,X
            rts
@bad:
            LDR         r0, s_nodrum
            jmp         track_fail

; o N, > <, l N, q N, k N, D N
c_oct:
            jsr         num_must
            lda         nv
            ldx         trk
            sta         tk_oct,X
            rts

c_up:
            ldx         trk
            inc         tk_oct,X
            rts

c_down:
            ldx         trk
            dec         tk_oct,X
            rts

c_l:
            jsr         num_must
            lda         nv
            ldx         trk
            sta         tk_len,X
            rts

c_q:
            jsr         num_must
            lda         nv
            ldx         trk
            sta         tk_gate,X
            rts

c_k:
            jsr         num_must
            lda         nv
            ldx         trk
            sta         tk_tr,X
            rts

c_detune:
            jsr         num_must
            ldx         trk
            lda         nv
            sta         tk_det_lo,X
            lda         nv + 1
            sta         tk_det_hi,X
            rts

; v N: the volume (the carriers' levels at once, if there's an instrument; its attenuation hysong.js's: 0 or
; less, 127; past 127, 127's)
c_vol:
            jsr         num_must
            lda         nv + 1
            bmi         @zero
            bne         @top
            lda         nv
            bpl         :+
@top:
            lda         #127
            bra         :+
@zero:
            lda         #0
:
            ldx         trk
            sta         tk_vol,X
; The volume now: the carriers' levels (an instrument's), or, a line's or a chord's with none (the channel's own),
; the driver's SND_R_VOL
vol_set:
            ldx         trk
            lda         tk_inst_hi,X
            bne         :+
            lda         m_line
            bne         @cmd
:
            cpx         #FM_TRACKS                          ; (A PSG track's: its notes' volume, from the next on)
            bcc         :+
            lda         tk_vol,X
            jsr         psg_vol
            sta         tk_pk - FM_TRACKS,X
            rts
:
            jmp         levels
@cmd:
            ldy         trk
            lda         #SND_R_CH
            jsr         put_now
            ldx         trk
            ldy         tk_vol,X
            lda         #SND_R_VOL
            jmp         put_now

; p l|r|c|0: the speakers (now, if there's an instrument)
c_pan:
            jsr         ws
            jsr         getc
            ldx         #3
:
            cmp         pan_chars,X
            beq         :+
            dex
            bpl         :-
            LDR         r0, s_badpan
            jmp         track_fail
:
            lda         pan_bits,X
; The speakers (.A, $20's RL bits) now: an instrument's $20; or, a line's or a chord's with none, the driver's SND_R_PAN
pan_set:
            ldx         trk
            sta         tk_pan,X
            cpx         #FM_TRACKS                          ; (A PSG track's: its volume register now, if it has an
            bcc         @fm                                 ;   instrument or it's a line's)
            lda         tk_inst_hi,X
            ora         m_line
            beq         :+
            jsr         t_to_at
            ldx         trk
            lda         tk_cur - FM_TRACKS,X
            jmp         vol_put
:
            rts
@fm:
            lda         tk_inst_hi,X
            bne         @inst
            lda         m_line
            bne         :+
            rts
:
            ldy         trk
            lda         #SND_R_CH
            jsr         put_now
            ldx         trk
            lda         tk_pan,X                            ; (Its bits 7-6: 1 left, 2 right, 3 both)
            lsr
            lsr
            lsr
            lsr
            lsr
            lsr
            tay
            lda         #SND_R_PAN
            jmp         put_now
@inst:
            sta         mp + 1
            lda         tk_inst_lo,X
            sta         mp
            lda         (mp)
            and         #$3F
            ora         tk_pan,X
            tay
            lda         trk
            ora         #$20
            jmp         put_now

; @name: the instrument for the next note on
c_inst:
            ldy         #0                                  ; Its name: name characters, from here
:
            lda         (cp),Y
            jsr         is_word
            bcc         :+
            iny
            bne         :-
:
            cpy         #0
            beq         @none
            sty         m_len
            stz         m_r                                 ; Each instrument's name
@try:
            lda         m_r
            cmp         m_ninst
            bcs         @none
            jsr         inst_ptr
            ldy         #0
:
            lda         (m_x),Y
            beq         @end
            cmp         (cp),Y
            bne         @next
            iny
            bra         :-
@end:
            cpy         m_len
            beq         @found
@next:
            inc         m_r
            bra         @try
@found:
            tya                                             ; (cp past the name)
            clc
            adc         cp
            sta         cp
            bcc         :+
            inc         cp + 1
:
            ldy         #INST_NAME + I_KIND                 ; The right chip's: its kind (0, 1) + C (1: a PSG
            lda         (m_x),Y                             ;   track) 1, the wrong one's
            ldx         trk
            cpx         #FM_TRACKS
            adc         #0
            cmp         #1
            beq         @kind
            clc                                             ; Its patch: past the name
            lda         m_x
            adc         #INST_NAME
            sta         tk_pend_lo,X
            sta         tk_name_lo,X
            lda         m_x + 1
            adc         #0
            sta         tk_pend_hi,X
            sta         tk_name_hi,X
            rts
@none:
            LDR         r0, s_unknown
            jmp         track_fail
@kind:
            LDR         r0, s_kind
            jmp         track_fail

; M pms,ams: the channel's LFO sensitivities
c_sens:
            jsr         fm_only
            jsr         num_must
            lda         nv
            and         #7
            asl
            asl
            asl
            asl
            pha
            jsr         getc                                ; (A character between: hysong.js's i++)
            jsr         num_must
            pla
            sta         m_reg
            lda         nv
            and         #3
            ora         m_reg
            ldx         trk
            sta         tk_lfo,X
            tay
            lda         #1
            sta         tk_lfoset,X
            lda         trk
            ora         #$38
            jmp         put_now

; L rate,pmd,amd,wave: the LFO
c_lfo:
            jsr         fm_only
            jsr         num_must
            ldy         nv
            lda         #$18
            jsr         put_now
            jsr         getc
            jsr         num_must
            lda         nv
            ora         #$80
            tay
            lda         #$19
            jsr         put_now
            jsr         getc
            jsr         num_must
            ldy         nv
            lda         #$19
            jsr         put_now
            jsr         getc
            jsr         num_must
            lda         nv
            and         #3
            tay
            lda         #$1B
            jmp         put_now

; N n, N-: the noise
c_noise:
            jsr         fm_only
            jsr         peek
            cmp         #'-'
            bne         :+
            jsr         getc
            ldy         #0
            bra         :++
:
            jsr         num_must
            lda         nv
            and         #31
            ora         #$80
            tay
:
            lda         #$0F
            jmp         put_now

; y reg,val: a register (a PSG track's: the PSG's, 0-63)
c_reg:
            jsr         num_must
            ldx         trk
            cpx         #FM_TRACKS
            bcc         @num
            lda         nv + 1
            bne         @bad
            lda         nv
            cmp         #64
            bcc         @num
@bad:
            LDR         r0, s_badreg
            jmp         track_fail
@num:
            lda         nv
            pha
            jsr         getc
            jsr         num_must
            ldy         nv
            pla
            jmp         put_now

; I N: the instrument for the next note on (hysong.js's too): on a YM2151 channel the driver's patch N (0-162); on
; the PSG's, waveform N (0-3, as wave: width 63; the X16's, -x, its waveform register N, 0-255).  Each an instrument
; of its own, "#" or "%" and N (made the first time)
c_inum:
            jsr         num_must
            lda         nv + 1
            bne         @bad
            ldx         trk
            cpx         #FM_TRACKS
            bcs         @psg
            lda         nv
            cmp         #163
            bcs         @bad
            lda         #'#'
            jsr         inst_named
            bcc         @set                                ; (Made: the patch copied in)
            lda         nv
            FAR2        pt_copy
            bra         @set
@psg:
            lda         m_x16
            bne         :+
            lda         nv
            cmp         #4
            bcs         @bad
:
            lda         #'%'
            jsr         inst_named
            bcc         @set
            lda         nv                                  ; Made: its waveform register (the X16's: N) ...
            ldx         m_x16
            bne         :+
            lsr                                             ;   (N to bits 7-6, width 63)
            ror
            ror
            and         #$C0
            ora         #$3F
:
            sta         (m_x)
            ldy         #I_KIND                             ;   and its kind
            lda         #1
            sta         (m_x),Y
@set:
            ldx         trk
            lda         m_x
            sta         tk_pend_lo,X
            sta         tk_name_lo,X
            lda         m_x + 1
            sta         tk_pend_hi,X
            sta         tk_name_hi,X
            rts
@bad:
            LDR         r0, s_nopatch
            jmp         track_fail

; I N's instrument: named .A and N (nv's low byte, as two letters), found or made (its name, the rest 0).  OUT: m_x
; its patch (past its name); C = 0 found, or C = 1 made.  None left: the track's error
inst_named:
            sta         m_iname
            lda         nv
            lsr
            lsr
            lsr
            lsr
            clc
            adc         #'A'
            sta         m_iname + 1
            lda         nv
            and         #$0F
            clc
            adc         #'A'
            sta         m_iname + 2
            stz         m_iname + 3
            stz         m_r
@try:
            lda         m_r
            cmp         m_ninst
            bcs         @new
            jsr         inst_ptr
            ldy         #0
:
            lda         (m_x),Y
            cmp         m_iname,Y
            bne         @next
            iny
            cmp         #0
            bne         :-
            jsr         @patch
            clc
            rts
@next:
            inc         m_r
            bra         @try
@new:
            cmp         #MML_INSTS
            bcc         :+
            LDR         r0, s_toomany
            jmp         track_fail
:
            jsr         inst_ptr
            inc         m_ninst
            ldy         #0
:
            lda         m_iname,Y
            sta         (m_x),Y
            iny
            cpy         #4
            bcc         :-
            lda         #0
:
            sta         (m_x),Y
            iny
            cpy         #INST_SIZE
            bcc         :-
            jsr         @patch
            sec
            rts
@patch:
            clc
            lda         m_x
            adc         #INST_NAME
            sta         m_x
            bcc         :+
            inc         m_x + 1
:
            rts

; t N (a line's or a chord's; the X16's T): the tempo, quarter notes a minute, before any time has passed
c_tempo:
            lda         m_line
            bne         :+
            lda         m_cmd
            jmp         what_cmd
:
            jsr         num_must
            ldx         trk
            lda         tk_u0,X
            ora         tk_u1,X
            ora         tk_u2,X
            ora         tk_u3,X
            bne         @late
            lda         nv + 1
            bmi         @late
            lda         nv
            ora         nv + 1
            beq         @late
            lda         nv
            sta         m_tempo
            lda         nv + 1
            sta         m_tempo + 1
            jmp         scale
@late:
            LDR         r0, s_tempo1
            jmp         track_fail

; The X16's: a note (its letter in lower case: hysong.js's), V 0-63 (doubled: 0-126), P 1-3 (1 left, 2 right, 3
; both), S 0-7 (the gap before the next note: q 8 - S; S0 legato), K (the next note keyed on, legato or not)
c_xnote:
            lda         m_cmd
            ora         #$20
            sta         m_cmd
            jmp         c_note

c_xvol:
            jsr         num_must
            lda         nv + 1
            bne         @top
            lda         nv
            cmp         #64
            bcs         @top
            asl
            bra         :+
@top:
            lda         #126
:
            ldx         trk
            sta         tk_vol,X
            cpx         #FM_TRACKS                          ; (A PSG track's: V its notes' volume, the X16's)
            bcc         :+
            lsr
            sta         tk_pk - FM_TRACKS,X
            rts
:
            jmp         vol_set

c_xpan:
            jsr         num_must
            lda         nv + 1
            bne         @bad
            lda         nv
            cmp         #4
            bcs         @bad
            ror
            ror
            ror                                             ; (Bits 1-0 to 7-6)
            and         #$C0
            jmp         pan_set
@bad:
            LDR         r0, s_badpan
            jmp         track_fail

c_artic:
            jsr         num_must
            lda         nv + 1
            bne         @bad
            ldx         trk
            stz         tk_artic0,X
            lda         nv
            beq         @legato
            cmp         #8
            bcs         @bad
            eor         #$FF                                ; (8 - S)
            sec
            adc         #8
            sta         tk_gate,X
            rts
@legato:
            inc         tk_artic0,X
            rts
@bad:
            LDR         r0, s_badlen
            jmp         track_fail

c_katk:
            ldx         trk
            lda         #1
            sta         tk_katk,X
            rts

; _ a slide to the next note, & legato, | a bar (nothing)
c_slide:
            ldx         trk
            lda         #1
            sta         tk_slide,X
            rts

c_legato:
            ldx         trk
            lda         #1
            sta         tk_legato,X
            rts

c_bar:
            rts

; [ : a repeat: its ] found (the track's lines followed, repeats inside counted), its count after it (none: 2); 0
; times: past it at once; else its start and end kept, and the count
c_repeat:
            MOVR        m_save, cp                          ; (The start: past the [)
            MOVR        m_savel, cl
            ldx         #0                                  ; (.X: repeats inside)
@scan:
            jsr         getc
            bne         :+
            LDR         r0, s_whatis                        ; (No ]: "what is ["?)
            jsr         msg_start
            lda         #'['
            jsr         msg_char
            jmp         track_msg
:
            cmp         #'['
            bne         :+
            inx
            bra         @scan
:
            cmp         #']'
            bne         @scan
            dex
            bpl         @scan
            jsr         count                               ; nv: the count
            lda         nv
            ora         nv + 1
            bne         :+
            rts                                             ; (0 times: cp past it)
:
            ldx         trk                                 ; Kept: start, end, count
            lda         tk_rp,X
            cmp         #RP_DEPTH
            bcc         :+
            LDR         r0, s_deep
            jmp         track_fail
:
            inc         tk_rp,X
            sta         m_r
            txa
            asl
            asl
            asl
            ora         m_r
            tay
            lda         m_save
            sta         rp_s_lo,Y
            lda         m_save + 1
            sta         rp_s_hi,Y
            lda         m_savel
            sta         rp_sl_lo,Y
            lda         m_savel + 1
            sta         rp_sl_hi,Y
            lda         cp
            sta         rp_e_lo,Y
            lda         cp + 1
            sta         rp_e_hi,Y
            lda         cl
            sta         rp_el_lo,Y
            lda         cl + 1
            sta         rp_el_hi,Y
            lda         nv                                  ; (Past 255: 255)
            ldx         nv + 1
            beq         :+
            lda         #255
:
            sta         rp_n,Y
            MOVR        cp, m_save
            MOVR        cl, m_savel
            rts

; The digits after a ] (none: 2).  OUT: nv
count:
            stz         nv
            stz         nv + 1
            ldx         #0
:
            jsr         peek
            sec
            sbc         #'0'
            cmp         #10
            bcs         :+
            jsr         nv_digit
            jsr         getc
            inx
            bra         :-
:
            cpx         #0
            bne         :+
            lda         #2
            sta         nv
:
            rts

; ] : the repeat's end: again from its start, or (its count done) on past its end
c_endrep:
            ldx         trk
            lda         tk_rp,X
            bne         :+
            LDR         r0, s_whatis
            jsr         msg_start
            lda         #']'
            jsr         msg_char
            jmp         track_msg
:
            dec         a
            sta         m_r
            txa
            asl
            asl
            asl
            ora         m_r
            tay
            lda         rp_n,Y
            dec         a
            sta         rp_n,Y
            beq         @done
            lda         rp_s_lo,Y
            sta         cp
            lda         rp_s_hi,Y
            sta         cp + 1
            lda         rp_sl_lo,Y
            sta         cl
            lda         rp_sl_hi,Y
            sta         cl + 1
            rts
@done:
            dec         tk_rp,X
            lda         rp_e_lo,Y
            sta         cp
            lda         rp_e_hi,Y
            sta         cp + 1
            lda         rp_el_lo,Y
            sta         cl
            lda         rp_el_hi,Y
            sta         cl + 1
            rts

; ****************************************************************************
; The stream: the tracks' writes merged, as ZSM bytes, into the ring

; The ring empty, and the score from its start.  Once a run
mml_start:
            jsr         ring_open
            jmp         mml_reset

; The ring (the RAM past the break, its pages below RING_TOP; RING_MIN at least, or fail's "too big"), empty: a
; score's compiled bytes, or a ZSM file's read ahead (play.s: zsm_chunk).  Once a run: the break moves past it
ring_open:
            stz         r0                                  ; The break, up to a page
            stz         r0 + 1
            jsr         BREAK
            lda         r0
            beq         :+
            inc         r0 + 1
:
            lda         r0 + 1
            sta         m_rbase
            sec                                             ; Its pages: those below RING_TOP
            lda         #RING_TOP
            sbc         m_rbase
            bcc         @big
            cmp         #RING_MIN
            bcc         @big
            sta         m_rpages
            stz         r0                                  ; The break past them
            lda         #RING_TOP
            sta         r0 + 1
            jsr         BREAK
            bcs         @big
            stz         m_rh
            stz         m_rh + 1
            stz         m_rt
            stz         m_rt + 1
            stz         m_rn
            stz         m_rn + 1
            rts
@big:
            LDR         r0, s_big
            jmp         fail

; The song's next step into the ring, if there's room for one and the song isn't done.  OUT: C = 1, no room or done
m_step:
            lda         m_done
            bne         @no
            sec                                             ; Room: its size - m_rn >= RING_ROOM
            lda         #0
            sbc         m_rn
            tax
            lda         m_rpages
            sbc         m_rn + 1
            bne         :+
            cpx         #RING_ROOM
            bcc         @no
:
            jsr         m_next
            clc
            rts
@no:
            sec
            rts

; stage_read's, for a score: the ring's bytes into stage (256 at most), compiled first if it's empty; at the song's
; end, from its start again if it's to be played again (rloops), as a file is read on from its loop point
mml_stage:
            lda         staged
            ora         staged + 1
            ora         eof
            bne         @done
@fill:
            lda         m_rn                                ; Something there?
            ora         m_rn + 1
            bne         @move
            lda         m_done                              ; Empty: compiled now, or the end
            beq         @compile
            lda         rloops
            beq         @end
            cmp         #FOREVER
            beq         :+
            dec         rloops
:
            jsr         mml_reset
@compile:
            jsr         m_step
            bra         @fill
@end:
            lda         #1
            sta         eof
@done:
            rts
@move:
            jmp         ring_take

; The ring's oldest bytes into stage, 256 if it has them, else all of them (not none): staged their count.  A page
; of the ring at a time through mp, its place in .Y (some 23 cycles a byte, not a call's 75).  Modifies .A, .X, .Y
ring_take:
            lda         m_rn + 1                            ; t: the count
            beq         :+
            stz         t
            lda         #1
            sta         t + 1
            bra         :++
:
            lda         m_rn
            sta         t
            stz         t + 1
:
            sec                                             ; Taken from the ring's count ...
            lda         m_rn
            sbc         t
            sta         m_rn
            lda         m_rn + 1
            sbc         t + 1
            sta         m_rn + 1
            lda         t                                   ;   and staged
            sta         staged
            lda         t + 1
            sta         staged + 1
            stz         mp                                  ; mp: the oldest byte's page, .Y its place in it
            clc
            lda         m_rh + 1
            adc         m_rbase
            sta         mp + 1
            ldy         m_rh
            ldx         #0
@byte:
            lda         (mp),Y
            sta         stage,X
            inx
            iny
            bne         @same
            inc         m_rh + 1                            ; The next page (the ring's first, after its last)
            lda         m_rh + 1
            cmp         m_rpages
            bne         :+
            stz         m_rh + 1
:
            clc
            lda         m_rh + 1
            adc         m_rbase
            sta         mp + 1
@same:
            cpx         t                                   ; (256: .X round to 0)
            bne         @byte
            sty         m_rh
            rts

; .A into the ring.  Keeps .X, .Y
rout:
            phy
            pha
            lda         m_rt
            sta         mp
            clc
            lda         m_rt + 1
            adc         m_rbase
            sta         mp + 1
            pla
            sta         (mp)
            inc         m_rt
            bne         :+
            inc         m_rt + 1
            pha
            lda         m_rt + 1
            cmp         m_rpages
            bne         @in
            stz         m_rt + 1
@in:
            pla
:
            inc         m_rn
            bne         :+
            inc         m_rn + 1
:
            ply
            rts

; As the player waits for its next tick: steps compiled, till the ring's full or the song's done, or the system's
; tick reaches m_tick (the next song tick's: a step's lateness at most)
mml_idle:
            jsr         TICKS
            sec
            sbc         m_tick
            txa
            sbc         m_tick + 1
            bpl         @done                               ; (Reached: now - m_tick >= 0)
            jsr         m_step
            bcc         mml_idle
@done:
            rts

; The song's next step into the ring: the tracks' FIFOs' earliest write (the lowest track's of those at the same
; tick); if its tick is past now, the waiting pairs out and a delay toward it (127 ticks at most) instead.  None
; left: the end (every channel keyed off at the longest track's time, then $80)
;   The writes come a tick at a time, so the last one chosen (m_best, at m_bt: m_fast) says where the next is
; without a scan of every track (half the compiling's time, with 24 tracks): every track below it has a later
; head, and none a sooner one, while only its own FIFO's been taken from.  So its own head, if no later (refilled:
; the scan's tk_fill, in the same place), is the next; else the first track above it whose head is at that tick;
; else the scan, a tick on
m_next:
            lda         m_ending
            beq         :+
            jmp         @ending
:
            lda         m_fast
            beq         @scan
            lda         m_best
            sta         trk
            jsr         tk_fill
            bcs         @above
            ldx         trk                                 ; Its own head: no later than m_bt?
            jsr         fifo_head
            lda         m_bt
            cmp         m_h
            lda         m_bt + 1
            sbc         m_h + 1
            lda         m_bt + 2
            sbc         m_h + 2
            bcc         @above
            lda         m_h
            sta         m_bt
            lda         m_h + 1
            sta         m_bt + 1
            lda         m_h + 2
            sta         m_bt + 2
            jmp         @chosen
@above:
            inc         trk                                 ; A track above it at m_bt?
            lda         trk
            cmp         m_top
            bcs         @scan
            jsr         tk_fill
            bcs         @above
            ldx         trk
            jsr         fifo_head
            lda         m_h
            cmp         m_bt
            bne         @above
            lda         m_h + 1
            cmp         m_bt + 1
            bne         @above
            lda         m_h + 2
            cmp         m_bt + 2
            bne         @above
            lda         trk
            sta         m_best
            jmp         @chosen
@scan:
            lda         #$FF
            sta         m_best
            stz         trk
@track:
            jsr         tk_fill
            bcs         @next
            ldx         trk                                 ; Its head's tick
            jsr         fifo_head
            ldy         m_best                              ; Earlier than the best so far?
            bmi         @take
            lda         m_h
            cmp         m_bt
            lda         m_h + 1
            sbc         m_bt + 1
            lda         m_h + 2
            sbc         m_bt + 2
            bcs         @next
@take:
            lda         m_h
            sta         m_bt
            lda         m_h + 1
            sta         m_bt + 1
            lda         m_h + 2
            sta         m_bt + 2
            lda         trk
            sta         m_best
@next:
            inc         trk
            lda         trk
            cmp         m_top
            bcc         @track
            ldx         m_best
            bmi         @last
            lda         #1
            sta         m_fast
@chosen:
            lda         m_bt
            sta         m_at
            lda         m_bt + 1
            sta         m_at + 1
            lda         m_bt + 2
            sta         m_at + 2
            jsr         delay_to                            ; Its time yet?
            bcs         @out
            ldx         m_best                              ; Taken from its FIFO (a PSG track's: the PSG's)
            jsr         fifo_take
            bcs         :+
            jmp         emit
:
            jmp         emit_psg
@out:
            rts

@last:                                                      ; Every track done: the end's tick
            ldx         #3
:
            lda         m_longest,X
            sta         m_a,X
            dex
            bpl         :-
            jsr         tick_at
            lda         m_at                                ; (Or now, if that's later: an envelope's last step)
            cmp         m_now
            lda         m_at + 1
            sbc         m_now + 1
            lda         m_at + 2
            sbc         m_now + 2
            bcs         :+
            lda         m_now
            sta         m_at
            lda         m_now + 1
            sta         m_at + 1
            lda         m_now + 2
            sta         m_at + 2
:
            lda         m_at
            sta         m_endt
            lda         m_at + 1
            sta         m_endt + 1
            lda         m_at + 2
            sta         m_endt + 2
            lda         #1
            sta         m_ending
@ending:
            lda         m_endt
            sta         m_at
            lda         m_endt + 1
            sta         m_at + 1
            lda         m_endt + 2
            sta         m_at + 2
            jsr         delay_to
            bcs         @out
            stz         m_r                                 ; Every channel keyed off
:
            ldy         m_r
            lda         #$08
            jsr         emit
            inc         m_r
            lda         m_r
            cmp         #FM_TRACKS
            bcc         :-
            ldx         #FM_TRACKS                          ; Every PSG voice of the score's silent
@voice:
            jsr         mask_of
            and         m_mask,Y
            beq         :+
            phx
            txa
            sec
            sbc         #FM_TRACKS
            asl
            asl
            ora         #2
            ldy         tk_pan,X
            jsr         emit_psg
            plx
:
            inx
            cpx         #TRACKS
            bcc         @voice
            jsr         flush_pairs
            lda         #$80
            jsr         rout
            lda         #1
            sta         m_done
            rts

; m_at past now?  The waiting pairs out, and a delay toward it (127 ticks at most).  OUT: C = 1 a delay went out;
; C = 0 it's now
delay_to:
            sec                                             ; d = at - now
            lda         m_at
            sbc         m_now
            sta         m_x
            lda         m_at + 1
            sbc         m_now + 1
            sta         m_x + 1
            lda         m_at + 2
            sbc         m_now + 2
            ora         m_x + 1
            bne         @most
            lda         m_x
            bne         :+
            clc
            rts
:
            cmp         #127
            bcc         :+
@most:
            lda         #127
:
            pha
            jsr         flush_pairs
            pla
            pha
            ora         #$80
            jsr         rout
            pla
            clc
            adc         m_now
            sta         m_now
            bcc         :+
            inc         m_now + 1
            bne         :+
            inc         m_now + 2
:
            sec
            rts

; PSG register .A = .Y into the stream at once (its own command: the register, then the value), unless the same
; value as the register's last
emit_psg:
            tax
            lda         p_known,X
            beq         @new
            tya
            cmp         p_shadow,X
            bne         @put
            rts
@new:
            inc         p_known,X
@put:
            tya
            sta         p_shadow,X
            txa
            jsr         rout
            tya
            jmp         rout

; Track .X's FIFO's head: its tick in m_h, .Y its place (C = 1: in the PSG tracks' FIFOs, pf_).  Keeps .X
fifo_head:
            cpx         #FM_TRACKS
            bcs         @psg
            txa
            asl
            asl
            asl
            asl
            asl
            ora         tk_fh,X
            tay
            lda         fi_t0,Y
            sta         m_h
            lda         fi_t1,Y
            sta         m_h + 1
            lda         fi_t2,Y
            sta         m_h + 2
            clc
            rts
@psg:
            txa
            sbc         #FM_TRACKS                          ; (C = 1)
            asl
            asl
            asl
            ora         tk_fh,X
            tay
            lda         pf_t0,Y
            sta         m_h
            lda         pf_t1,Y
            sta         m_h + 1
            lda         pf_t2,Y
            sta         m_h + 2
            sec
            rts

; Track .X's FIFO's head taken: .A its register, .Y its value (C = 1: a PSG track's)
fifo_take:
            jsr         fifo_head
            bcs         @psg
            lda         tk_fh,X
            inc         a
            and         #FIFO - 1
            sta         tk_fh,X
            dec         tk_fn,X
            lda         fi_val,Y
            pha
            lda         fi_reg,Y
            ply
            clc
            rts
@psg:
            lda         tk_fh,X
            inc         a
            and         #PFIFO - 1
            sta         tk_fh,X
            dec         tk_fn,X
            lda         pf_val,Y
            pha
            lda         pf_reg,Y
            ply
            sec
            rts

; Register .A = .Y into the stream's pairs (now's): the same value as the register's last left out (but $08, $01,
; $19); 63 pairs at most in a chunk
emit:
            sta         m_er
            sty         m_ev
            cmp         #$08
            beq         @put
            cmp         #$01
            beq         @put
            cmp         #$19
            beq         @put
            cmp         #$0F                                ; (The driver's commands, $02-$0E: never left out)
            bcs         :+
            cmp         #$02
            bcs         @put
:
            lsr                                             ; Written before, the same?
            lsr
            lsr
            tax
            lda         m_er
            and         #7
            tay
            lda         bits,Y
            sta         m_bit
            and         m_known,X
            beq         @new
            ldy         m_er
            lda         m_shadow,Y
            cmp         m_ev
            bne         @put
            rts
@new:
            lda         m_bit
            ora         m_known,X
            sta         m_known,X
@put:
            ldx         m_er
            lda         m_ev
            sta         m_shadow,X
            ldy         m_np
            lda         m_er
            sta         m_pairs,Y
            lda         m_ev
            sta         m_pairs + 1,Y
            iny
            iny
            sty         m_np
            cpy         #126
            bcs         flush_pairs
            rts

; The waiting pairs into the stream: $40 + their count, then them
flush_pairs:
            lda         m_np
            beq         @done
            lsr
            ora         #$40
            jsr         rout
            ldx         #0
:
            lda         m_pairs,X
            jsr         rout
            inx
            cpx         m_np
            bcc         :-
            stz         m_np
@done:
            rts

; ****************************************************************************
; play -m CH mml...: a line of MML on channel CH; play -c CH notes...: a chord, its notes at once, each on the next
; channel from CH (a line each: the commands before it, and the note); -x either, the X16's MML.  The text is the
; arguments after the channel, joined by blanks, made a score in memory and read as a score's lines are; m_line: a
; note needs no instrument (the channel's own plays), v and p with none are the driver's commands, t sets the tempo

mml_line:
            stz         m_x16
            lda         tl_flags
            and         #F_X16
            beq         :+
            inc         m_x16
:
            lda         #1
            sta         m_line
            sta         mml
            stz         loops
            lda         tl_flags
            and         #F_LOOP
            beq         :+
            lda         #FOREVER
            sta         loops
:
            lda         (tl_arg)                            ; The channel
            beq         @usage
            MOVR        r0, tl_arg
            jsr         tl_atoi
            bcs         @usage
            lda         tl_num + 1
            ora         tl_num + 2
            ora         tl_num + 3
            bne         @usage
            lda         tl_num
            cmp         #TRACKS
            bcs         @usage
            sta         m_ch
            jsr         tl_next
            bne         :+
@usage:
            jmp         tl_badusage
:
            MOVR        song, tl_arg                        ; (Its errors: about the text)
            ldx         #0                                  ; The arguments, joined
@arg:
            ldy         #0
:
            lda         (tl_arg),Y
            beq         :+
            sta         m_text,X
            inx
            beq         @big
            iny
            bra         :-
:
            jsr         tl_next
            beq         :+
            lda         #' '
            sta         m_text,X
            inx
            beq         @big
            bra         @arg
:
            stz         m_text,X
            stz         r0                                  ; The score's room: 4K past the break
            stz         r0 + 1
            jsr         BREAK
            MOVR        m_buf, r0
            clc
            lda         r0 + 1
            adc         #>4096
            sta         r0 + 1
            jsr         BREAK
            bcs         @big
            MOVR        mp, m_buf
            lda         #LF
            jsr         m_put
            lda         tl_flags
            and         #F_CHORD
            bne         @chord
            lda         m_ch                                ; -m: a line, the channel's
            jsr         line_start
            ldx         #0
:
            lda         m_text,X
            beq         :+
            jsr         m_put
            inx
            bra         :-
:
            lda         #LF
            jsr         m_put
            jmp         @made
@big:
            LDR         r0, s_big
            jmp         fail

@chord:                                                     ; -c: each word a note (a line) or a command (kept)
            stz         m_plen
            lda         m_ch
            sta         m_r
            ldx         #FM_TRACKS                          ; (Its notes on its first channel's chip's)
            cmp         #FM_TRACKS
            bcc         :+
            ldx         #TRACKS
:
            stx         m_lim
            ldx         #0
@word:
            lda         m_text,X                            ; (Past blanks)
            beq         @made
            cmp         #' ' + 1
            bcs         :+
            inx
            bra         @word
:
            jsr         is_note
            bcs         @note
:
            lda         m_text,X                            ; A command: into the prefix, a blank after it
            cmp         #' ' + 1
            bcc         :+
            ldy         m_plen
            cpy         #199
            bcs         @big
            sta         m_prefix,Y
            inc         m_plen
            inx
            bra         :-
:
            ldy         m_plen
            lda         #' '
            sta         m_prefix,Y
            inc         m_plen
            bra         @word
@note:
            lda         m_r                                 ; A note: its line, on the next channel
            cmp         m_lim
            bcc         :+
            LDR         r0, s_toomanyn
            jmp         fail
:
            jsr         line_start
            inc         m_r
            ldy         #0                                  ; (The commands so far)
:
            cpy         m_plen
            beq         :+
            lda         m_prefix,Y
            jsr         m_put
            iny
            bra         :-
:
            lda         m_text,X                            ; (The note)
            cmp         #' ' + 1
            bcc         :+
            jsr         m_put
            inx
            bra         :-
:
            lda         #LF
            jsr         m_put
            bra         @word
@made:
            lda         #0                                  ; Its end, and read as a score
            sta         (mp)
            MOVR        m_end, mp
            jsr         prep
            jsr         mml_hdr
            stz         loop + 1
            stz         loop + 2
            lda         #HDR_SIZE
            sta         loop
            jmp         play_sound

; A line's start, channel .A's: its letter and a blank
line_start:
            clc
            adc         #'A'
            jsr         m_put
            lda         #' '
; .A at mp, mp on.  Keeps .X, .Y
m_put:
            sta         (mp)
            jmp         mp_inc

; Does the word at m_text + .X start with a note (a-g; the X16's, either case)?  OUT: C = 1 yes.  Keeps .X
is_note:
            lda         m_text,X
            ldy         m_x16
            beq         :+
            ora         #$20
:
            cmp         #'a'
            bcc         @no
            cmp         #'g' + 1
            bcs         @no
            sec
            rts
@no:
            clc
            rts

; ****************************************************************************
; -o: the score compiled into a ZSM file (its name the argument after the score's)

mml_out:
            MOVR        r0, tl_arg                          ; The file, made (or emptied)
            lda         #O_WRITE | O_TRUNC
            ldx         #0
            jsr         CREATE
            bcc         @made
            cmp         #E_EXIST
            bne         @fail
            MOVR        r0, tl_arg
            lda         #O_WRITE | O_TRUNC
            jsr         OPEN
            bcc         @made
@fail:
            pha
            MOVR        r0, tl_arg
            pla
            jsr         tl_err
            jmp         tl_end
@made:
            sta         snd                                 ; (Its fd: snd's place)
            ldx         #HDR_SIZE - 1                       ; The header: "zm", 1, no loop, the channels, the rate
:
            stz         hdr,X
            dex
            bpl         :-
            lda         #'z'
            sta         hdr
            lda         #'m'
            sta         hdr + 1
            lda         #1
            sta         hdr + 2
            jsr         mml_hdr
            lda         m_rate
            sta         hdr + H_RATE
            lda         m_rate + 1
            sta         hdr + H_RATE + 1
            LDR         r0, hdr
            LDR         r1, HDR_SIZE
            jsr         @write
            stz         rloops
            stz         eof
            jsr         mml_start
@stage:
            jsr         mml_fill                            ; (A stage's worth compiled: a write each, not a step)
            stz         staged
            stz         staged + 1
            jsr         mml_stage
            lda         staged
            ora         staged + 1
            beq         @end
            LDR         r0, stage
            MOVR        r1, staged
            jsr         @write
            bra         @stage
@end:
            lda         snd                                 ; (The last of it can fail as late as this)
            jsr         CLOSE
            bcc         :+
            jmp         @fail
:
            jmp         tl_end
@write:
            lda         snd
            jsr         tl_wrall
            bcc         :+
            jmp         @fail
:
            rts

; -o's: steps compiled till the ring holds a stage (256 bytes) or the song's done
mml_fill:
            lda         m_rn + 1
            bne         @done
            jsr         m_step
            bcc         mml_fill
@done:
            rts

; ****************************************************************************
; Errors

; "channel N: " and the message at r0 (fail's: "play: song: channel N: ...")
track_fail:
            MOVR        m_save, r0
            ldy         #0
            sty         m_r
            LDR         r0, s_channel
            jsr         msg_add
            jsr         ch_digits
            cpx         #0
            beq         :+
            pha
            txa
            jsr         msg_char
            pla
:
            jsr         msg_char
            lda         #':'
            jsr         msg_char
            lda         #' '
            jsr         msg_char
            MOVR        r0, m_save
            jsr         msg_add
            jmp         fail_msg

; The track's message in m_msg (msg_start's ...): "channel N: " before it, and fail
track_msg:
            lda         #0
            jsr         msg_char
            jsr         ch_digits
            sta         m_dig
            stx         m_dig + 1
            ldy         #63 - 11                            ; (Moved along for "channel N: ", or NN)
            cpx         #0
            beq         :+
            dey
:
            ldx         #63
:
            lda         m_msg,Y
            sta         m_msg,X
            dex
            dey
            bpl         :-
            ldy         #0
:
            lda         s_channel,Y
            beq         :+
            sta         m_msg,Y
            iny
            bra         :-
:
            lda         m_dig + 1
            beq         :+
            sta         m_msg,Y
            iny
:
            lda         m_dig
            sta         m_msg,Y
            lda         #':'
            sta         m_msg + 1,Y
            lda         #' '
            sta         m_msg + 2,Y
            LDR         r0, m_msg
            jmp         fail

; Track trk's number as digits: .A its units', .X its tens' (0: none).  Keeps .Y
ch_digits:
            lda         trk
            ldx         #0
            cmp         #10
            bcc         @units
            ldx         #'0'
:
            inx
            sbc         #10                                 ; (C = 1)
            cmp         #10
            bcs         :-
@units:
            ora         #'0'
            rts

; The message at r0 started in m_msg (msg_add: added); msg_char adds .A; fail_msg ends it and fails
msg_start:
            stz         m_r
msg_add:
            ldy         #0
:
            lda         (r0),Y
            beq         :+
            phy
            jsr         msg_char
            ply
            iny
            bra         :-
:
            rts

msg_char:
            ldy         m_r
            cpy         #63
            bcs         :+
            sta         m_msg,Y
            inc         m_r
:
            rts

fail_msg:
            ldy         m_r
            lda         #0
            sta         m_msg,Y
            LDR         r0, m_msg
            jmp         fail

; The system's error .A, about the song
fail_os:
            pha
            MOVR        r0, song
            pla
            jsr         tl_err
            jmp         tl_end

.rodata
s_mml:      .byte       ".mml"
s_big:      .byte       "too big a score", 0
s_toomany:  .byte       "too many instruments", 0
s_badinst:  .byte       "an instrument it can't read", 0
s_what:     .byte       "what is this line?", 0
s_hash:     .byte       "a # line it doesn't know", 0
s_nonum:    .byte       "a number wanted", 0
s_badlen:   .byte       "a length it can't play", 0
s_toomuch:  .byte       "too much at once", 0
s_noinst:   .byte       "a note before an instrument", 0
s_nodrum:   .byte       "no such drum", 0
s_badpan:   .byte       "p takes l, r, c or 0", 0
s_unknown:  .byte       "no such instrument", 0
s_deep:     .byte       "repeats too deep", 0
s_nopatch:  .byte       "no such patch", 0
s_ymonly:   .byte       "the YM2151's only", 0
s_badreg:   .byte       "a PSG register is 0-63", 0
s_kind:     .byte       "the other chip's instrument", 0
s_tempo1:   .byte       "t is a tempo, before any notes", 0
s_toomanyn: .byte       "more notes than channels", 0
s_whatis:   .byte       "what is ", 0
s_channel:  .byte       "channel ", 0
s_tempo:    .byte       "tempo", 0
s_rate:     .byte       "rate", 0
s_title:    .byte       "title", 0
hash_lo:    .lobytes    s_tempo, s_rate, s_title, 0
hash_hi:    .hibytes    s_tempo, s_rate, s_title, 0
bits:       .byte       $01, $02, $04, $08, $10, $20, $40, $80
; The carriers by algorithm (a bit each: M1 1, M2 2, C1 4, C2 8)
carriers:   .byte       $08, $08, $08, $08, $0C, $0E, $0E, $0F
reg_rows:   .byte       $40, $60, $80, $A0, $C0, $E0
note_codes: .byte       0, 1, 2, 4, 5, 6, 8, 9, 10, 12, 13, 14
semis:      .byte       9, 11, 0, 2, 4, 5, 7                ; a b c d e f g
pan_chars:  .byte       "lrc0"
pan_bits:   .byte       $40, $80, $C0, $00
; The MML's commands and their routines (- 1, for rts)
cmd_chars:  .byte       "cdefgabrxo><lqvp@kDMLNy_&|[]It", 0
cmd_lo:     .lobytes    c_note - 1, c_note - 1, c_note - 1, c_note - 1, c_note - 1, c_note - 1, c_note - 1, c_rest - 1
            .lobytes    c_drum - 1, c_oct - 1, c_up - 1, c_down - 1, c_l - 1, c_q - 1, c_vol - 1, c_pan - 1
            .lobytes    c_inst - 1, c_k - 1, c_detune - 1, c_sens - 1, c_lfo - 1, c_noise - 1, c_reg - 1
            .lobytes    c_slide - 1, c_legato - 1, c_bar - 1, c_repeat - 1, c_endrep - 1, c_inum - 1, c_tempo - 1
cmd_hi:     .hibytes    c_note - 1, c_note - 1, c_note - 1, c_note - 1, c_note - 1, c_note - 1, c_note - 1, c_rest - 1
            .hibytes    c_drum - 1, c_oct - 1, c_up - 1, c_down - 1, c_l - 1, c_q - 1, c_vol - 1, c_pan - 1
            .hibytes    c_inst - 1, c_k - 1, c_detune - 1, c_sens - 1, c_lfo - 1, c_noise - 1, c_reg - 1
            .hibytes    c_slide - 1, c_legato - 1, c_bar - 1, c_repeat - 1, c_endrep - 1, c_inum - 1, c_tempo - 1
; The X16's MML (-x): its commands, their letters in upper case, and their routines
x16_chars:  .byte       "ABCDEFGROL<>TVPSKI&|", 0
x16_lo:     .lobytes    c_xnote - 1, c_xnote - 1, c_xnote - 1, c_xnote - 1, c_xnote - 1, c_xnote - 1, c_xnote - 1
            .lobytes    c_rest - 1, c_oct - 1, c_l - 1, c_down - 1, c_up - 1, c_tempo - 1, c_xvol - 1, c_xpan - 1
            .lobytes    c_artic - 1, c_katk - 1, c_inum - 1, c_legato - 1, c_bar - 1
x16_hi:     .hibytes    c_xnote - 1, c_xnote - 1, c_xnote - 1, c_xnote - 1, c_xnote - 1, c_xnote - 1, c_xnote - 1
            .hibytes    c_rest - 1, c_oct - 1, c_l - 1, c_down - 1, c_up - 1, c_tempo - 1, c_xvol - 1, c_xpan - 1
            .hibytes    c_artic - 1, c_katk - 1, c_inum - 1, c_legato - 1, c_bar - 1
; An instrument's words: gm, the voice's, the operators, the operators' (each: its patch byte, or $80 + its row's
; first, the operator added; its field's mask and shift)
V_GM        = 0
V_M1        = 5
V_C2        = 8
V_WAVE      = 20
V_ENV       = 21
s_gm:       .byte       "gm", 0
s_alg:      .byte       "alg", 0
s_fb:       .byte       "fb", 0
s_pms:      .byte       "pms", 0
s_ams:      .byte       "ams", 0
s_m1:       .byte       "m1", 0
s_m2:       .byte       "m2", 0
s_c1:       .byte       "c1", 0
s_c2:       .byte       "c2", 0
s_mul:      .byte       "mul", 0
s_dt1:      .byte       "dt1", 0
s_dt2:      .byte       "dt2", 0
s_tl:       .byte       "tl", 0
s_ks:       .byte       "ks", 0
s_ar:       .byte       "ar", 0
s_d1r:      .byte       "d1r", 0
s_d2r:      .byte       "d2r", 0
s_d1l:      .byte       "d1l", 0
s_rr:       .byte       "rr", 0
s_am:       .byte       "am", 0
s_wave:     .byte       "wave", 0                           ; (The PSG's: V_WAVE, V_ENV)
s_env:      .byte       "env", 0
voice_lo:   .lobytes    s_gm, s_alg, s_fb, s_pms, s_ams, s_m1, s_m2, s_c1, s_c2, s_mul, s_dt1, s_dt2, s_tl, s_ks
            .lobytes    s_ar, s_d1r, s_d2r, s_d1l, s_rr, s_am, s_wave, s_env, 0
voice_hi:   .hibytes    s_gm, s_alg, s_fb, s_pms, s_ams, s_m1, s_m2, s_c1, s_c2, s_mul, s_dt1, s_dt2, s_tl, s_ks
            .hibytes    s_ar, s_d1r, s_d2r, s_d1l, s_rr, s_am, s_wave, s_env, 0
; The PSG's waveforms (0-3), and the octave C9-C10's frequency words (Hz * 2^17 / 48,828.125: the sound driver's
; psg_freq)
s_pulse:    .byte       "pulse", 0
s_saw:      .byte       "saw", 0
s_tri:      .byte       "triangle", 0
s_noise:    .byte       "noise", 0
wave_lo:    .lobytes    s_pulse, s_saw, s_tri, s_noise, 0
wave_hi:    .hibytes    s_pulse, s_saw, s_tri, s_noise, 0
psg_tab:    .word       22473, 23810, 25226, 26726, 28315, 29998, 31782, 33672, 35674, 37796, 40043, 42424, 44947
; (The patch's bytes from INST_NAME: 0 $20 (FB, CON), 1 $38 (PMS, AMS), 2-5 DT1/MUL, 6-9 TL, 10-13 KS/AR, 14-17
; AM/D1R, 18-21 DT2/D2R, 22-25 D1L/RR)
voice_reg:  .byte       0, INST_NAME, INST_NAME, INST_NAME + 1, INST_NAME + 1, 0, 0, 0, 0
            .byte       $80 + INST_NAME + 2, $80 + INST_NAME + 2, $80 + INST_NAME + 18, $80 + INST_NAME + 6
            .byte       $80 + INST_NAME + 10, $80 + INST_NAME + 10, $80 + INST_NAME + 14, $80 + INST_NAME + 18
            .byte       $80 + INST_NAME + 22, $80 + INST_NAME + 22, $80 + INST_NAME + 14
voice_mask: .byte       0, $07, $38, $70, $03, 0, 0, 0, 0
            .byte       $0F, $70, $C0, $7F, $C0, $1F, $1F, $1F, $F0, $0F, $80
voice_shift: .byte      0, 0, 3, 4, 0, 0, 0, 0, 0
            .byte       0, 4, 6, 0, 6, 0, 0, 0, 4, 0, 7
.code
