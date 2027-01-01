\ gdsound.fs - Gold Digger's sound: the YM2151 claimed (channels 4-7 the effects', 0-3 the music's), the effects, and
\ the music's player.  What it writes a frame, music and effects, goes out together: one write to /dev/snd.  Loaded by
\ gd.fs, after gdscreen.fs.
decimal

\ ---- The effects: notes (a key code and its ticks, 0 the end), stepped a frame at a time
variable sfd   create sbat 240 allot  variable sn
create fx-dig    7 c, 22 c, 4 c, 0 c, 2 c, 18 c, 5 c, 0 c,
create fx-gold   4 c, 100 c, 4 c, 109 c, 4 c, 116 c, 10 c, 0 c,
create fx-fall   6 c, 94 c, 5 c, 93 c, 5 c, 92 c, 5 c, 90 c, 5 c, 89 c, 5 c, 88 c, 5 c, 86 c, 5 c, 85 c, 5 c, 84 c, 5 c,
                 78 c, 5 c, 77 c, 5 c, 76 c, 5 c, 74 c, 5 c, 73 c, 5 c, 72 c, 5 c, 70 c, 30 c, 0 c,
create fx-trap   5 c, 72 c, 4 c, 68 c, 10 c, 0 c,
create fx-reveal 4 c, 88 c, 6 c, 94 c, 6 c, 100 c, 6 c, 104 c, 6 c, 110 c, 14 c, 0 c,
create fx-caught 5 c, 94 c, 10 c, 90 c, 10 c, 86 c, 10 c, 78 c, 24 c, 0 c,
create fx-done   5 c, 78 c, 6 c, 84 c, 6 c, 88 c, 6 c, 94 c, 6 c, 100 c, 16 c, 0 c,
create fxs  fx-dig , fx-gold , fx-fall , 0 , fx-trap , fx-reveal , fx-caught , fx-done ,
create fptr 8 cells allot  create fwait 8 cells allot   \ (each channel 4-7's effect: where it is, its ticks left)
variable fxon   \ (any under way)
: sw ( reg val -- ) sbat sn @ 2* + tuck 1+ c! c! 1 sn +! ;
: koff ( ch -- ) 8 swap sw ;
: fx-start ( a -- ) dup c@ 4 - cells >r 1+ fptr r@ + ! 0 fwait r> + !  true fxon ! ;
: fx-step ( -- )
  0 fxon !  4 0 do fptr i cells + @ ?dup if  true fxon !
    fwait i cells + @ ?dup if 1- fwait i cells + ! drop else
      dup c@ ?dup 0= if drop 0 fptr i cells + ! i 4 + koff else
        i 4 + koff  i 3 = if 128 or 15 swap sw else 40 i + 4 + swap sw then  8 i 4 + 120 or sw
        1+ c@ 1- fwait i cells + !  2 fptr i cells + +!
      then then then loop ;
: snd-writes ( c-addr n -- ) ?dup if 2* sfd @ write-file throw else drop then ;
: sflush ( -- ) sfd @ if sbat sn @ snd-writes then 0 sn ! ;
: hush ( lo hi -- ) 1+ swap do i koff loop sflush ;   \ (channels lo to hi: their notes off)

\ ---- The music: the scores (music/*.mml) as pack.js made them (music.js says how: music.dat), read into the end of
\ this bank of code as the game starts, mus-at, where the words that step them read it as it is (so they're all in
\ this bank: checked below).  A step: the frames till it, its register pairs' count, the pairs.
\ tune: the one to play (1 the title, 2 a level's start, 3-5 under play, 6 the game over, 7 won; 0 the instruments;
\ -1 none); mptr its next step's count (0: none playing); mwait the frames till it; mowed the frames gone since the
\ last sound-pass; music-on the player's choice (key M)
: gd-pad4 [ here negate 40960 + 2047 - 0 max allot ] ;
6880 constant mus-size   40960 mus-size - constant mus-at
variable mptr  variable mwait  variable mowed  variable tune  variable music-on  true music-on !  variable mus-there
: mus-to ( a -- )  \ on to the step at a (its frames); a tune's end: where it goes on, or nothing more
  dup c@ 0= if 1+ @ ?dup 0= if 0 mptr ! exit then mus-at + then  dup c@ mwait ! 1+ mptr ! ;
: mus-step ( -- )  \ a frame: the step's pairs put with the frame's others, if it's due
  mptr @ ?dup 0= if exit then
  mwait @ 1- dup mwait ! if drop exit then
  dup 1+ swap c@ ?dup if
    2dup 2* sbat sn @ 2* + swap move  dup sn +!  2* +
  then mus-to ;
: mus-play ( n -- )  \ tune n from its start (-1: none); nothing heard with the music off
  0 mptr !  0 3 hush  dup tune !
  dup 0< 0= music-on @ and mus-there @ and if 2* mus-at + @ mus-at + mus-to else drop then ;
: mus-load ( -- )  \ music.dat read, the instruments sent; no file: no music
  0 mus-there !  s" music.dat" path r/o bin open-file if drop exit then
  >r mus-at mus-size r@ read-file r> close-file or 0= swap 15 > and mus-there !
  music-on @ true music-on !  0 mus-play begin mptr @ while mus-step sflush repeat  music-on !  -1 tune ! ;
\ The frame's sound: the music's steps for the frames gone, the effects the rules asked for, sent
: sound-pass ( -- )
  sfd @ 0= if 0 sfx ! 0 mowed ! exit then
  mowed @ ?dup if 1 = if mus-step else mowed @ 0 do mus-step loop then 0 mowed ! then
  sfx @ ?dup if 8 0 do dup 1 i lshift and if fxs i cells + @ ?dup if fx-start then then loop
    8 and if 0 fptr 2 cells + ! 6 koff then 0 sfx ! then
  fxon @ if fx-step then  sn @ if sflush then ;
' sound-pass ' mus-load in-bank  ' sound-pass ' mus-to in-bank
\ (the next words in another bank: the music fills the rest of this one)
: mus-fits ( -- ) here mus-at u> abort" Gold Digger: no room for the music" ;
: gd-pad5 [ mus-fits  here negate 40960 + 2047 - 0 max allot ] ;
: mus-flip ( -- ) music-on @ 0= music-on !  tune @ mus-play ;
\ The music for the rules' mode, as it changes: a level's start, play (three tunes in turn by the level), the end
variable mmode
: mus-mode ( -- )   \ (called when mode isn't mmode)
  mode @ dup mmode !
  case 0 of level @ 1- 3 mod 3 + endof 5 of 2 endof 3 of 6 endof 4 of 7 endof -1 swap endcase mus-play ;

\ ---- The chip claimed, the patches set, the music read; and let go, every channel off
: op ( ch slot mul tl ar d1r d2r d1l/rr -- )  \ an operator's registers (slot 0 M1, 1 M2, 2 C1, 3 C2)
  >r >r >r >r >r >r 8 * +  dup 64 + r> sw  dup 96 + r> sw  dup 128 + r> sw  dup 160 + r> sw  dup 192 + r> sw  224 + r> sw ;
: bell ( ch -- ) dup 32 + 196 sw
  dup 0 2 30 31 10 4 56 op  dup 2 1 6 31 9 3 54 op  dup 1 6 44 31 12 4 56 op  3 2 18 31 9 3 54 op ;
: noise ( ch -- ) dup 32 + 199 sw
  dup 0 0 127 31 0 0 15 op  dup 1 0 127 31 0 0 15 op  dup 2 0 127 31 0 0 15 op  3 0 0 31 14 6 41 op ;
: snd-open ( -- )
  fptr 8 cells 0 fill   \ (no effect left from the last time)
  s" /dev/snd" w/o bin open-file if drop 0 sfd ! exit then sfd !
  s" /dev/sndctl" w/o open-file if drop else >r s" claim 255" r@ write-file drop r> close-file drop then
  4 bell 5 bell 6 bell 7 noise  15 128 20 + sw  sflush  mus-load ;
: snd-close ( -- ) sfd @ if 0 sn ! 0 mptr ! 0 7 hush sfd @ close-file drop 0 sfd ! then ;
\ A frame of a menu, with its sound; and frames till every key's let go
' draw-sprites ' sbytes in-bank  ' draw-sprites ' spray in-bank  ' draw-sprites ' draw-tiles in-bank   \ (gdscreen.fs's)
: wait1 ( -- ) gone mowed +!  sound-pass ;
: let-go ( -- ) begin last-key while wait1 repeat 0 klast ! ;
