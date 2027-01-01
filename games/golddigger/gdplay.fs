\ gdplay.fs - Gold Digger's keys, title, pause and loop; and the replays and checks its tests use.  Loaded by gd.fs, last.
decimal

\ ---- The rules' tick with its markers (the tests time a tick of play between them, not the ticks of the pauses that
\ start a level: the emulator watches their code); in a pause, a part of the search's tables built (gdsearch.fs)
: m-tick 0 drop ;  : m-end 0 drop ;  : m-draw 0 drop ;  : m-dend 0 drop ;
: tick1 ( act -- ) mode @ if tables-tick tick exit then m-tick tick m-end ;

\ ---- The game's keys: the action is the last pressed of them.  Arrows run and climb, z and x dig left and right, r
\ gives up the level (a life), Esc ends the game.  p and m, which the rules never see: their bits in hk as they're held
\ (1 p, 2 m; hk0 the last frame's), fresh the ones just pressed
variable esc  variable hk  variable hk0
: key>act ( c -- act ) case 131 of 1 endof 130 of 2 endof 128 of 3 endof 129 of 4 endof [char] z of 5 endof
  [char] x of 6 endof [char] r of 7 endof 27 of true esc ! 0 endof
  [char] p of 1 hk +! 0 endof  [char] m of 2 hk +! 0 endof  0 swap endcase ;
: action ( -- act ) 0 hk !  0 keys 0 ?do dup i + c@ key>act ?dup if rot drop swap then loop drop ;
: fresh ( -- bits ) hk @ dup hk0 @ invert and  swap hk0 ! ;

\ ---- A replay: a log of (count, action) byte pairs fed to the ticks in place of the keys (rlog, rlen, rpos, rleft)
\ The log is the last 2K of this bank of code (not the dictionary's: room there is short), so the words that read and
\ write it, rlog's, are all in this bank, which this file's code must not fill (checked at its end)
: gd-pad7 [ here negate 40960 + 2047 - 0 max allot ] ;
40960 2048 - constant rlog  variable rlen  variable rpos  variable rleft  variable replaying
: log-load ( c-addr u -- ) r/o bin open-file throw >r rlog 2048 r@ read-file throw rlen ! r> close-file throw
  0 rpos ! 0 rleft ! ;
: log-act ( -- act | -1 )  \ the next tick's action, -1 at the log's end
  begin rleft @ 0= while rpos @ rlen @ < 0= if -1 exit then
    rlog rpos @ + dup c@ rleft ! 1+ c@ replaying ! 2 rpos +! repeat
  -1 rleft +! replaying @ ;
\ A game recorded (gd-record): each tick's action added to rlog, a pair a run of the same (at most 255)
variable recording
: rec-acts ( n act -- ) swap 0 ?do
    rpos @ if rlog rpos @ + 1- c@ over = rlog rpos @ + 2 - c@ 255 < and else false then
    if rlog rpos @ + 2 - dup c@ 1+ swap c! else rpos @ 2046 < if 1 rlog rpos @ + c! dup rlog rpos @ + 1+ c! 2 rpos +! then then
  loop drop ;

: log-save ( c-addr u -- ) w/o bin create-file throw >r rlog rpos @ r@ write-file throw r> close-file throw ;
' log-save ' log-load in-bank  ' log-save ' log-act in-bank

\ ---- The screen of a level: its tiles, frame, status
: level-screen ( -- ) 0 0 1 vera-addr 0 4096 vera-fill  frame-draw draw-all -1 shown ! status  sprites-off ;
: draw ( -- ) m-draw draw-tiles draw-sprites status sound-pass m-dend ;

\ ---- Play: a tick a frame from the keys (or a replay); a frame late, the ticks owed run and its drawing is left
\ for the next (the rules are never put off)
variable demo
\ Paused (p): no ticks, no music, every channel off, till p again or an arrow newly pressed (or Esc); the frames gone
\ meanwhile aren't owed, and a recording has nothing of it
: paused ( -- )
  0 7 hush  4 tpal ! 40 0 2 blank s" PAUSED" 2 centre
  action begin
    frame drop  action  tuck <> over 1 5 within and   \ ( the action now, whether it's an arrow just pressed )
    fresh dup 2 and if mus-flip then  1 and or  esc @ or
  until drop  -1 shown ! status  frame lastf ! ;
: hot-keys ( -- ) fresh dup 2 and if mus-flip then  1 and if paused then ;
: demo-ticks ( n -- f )  \ a replay's: each tick its own action from the log; true at the log's end
  0 ?do log-act dup 0< if drop true unloop exit then tick1 loop false ;
: play-ticks ( n -- f )  \ the keys': the action held, recorded if asked; true at Esc
  action esc @ if 2drop true exit then
  recording @ if 2dup rec-acts then  swap 0 ?do dup tick1 loop drop
  hk @ hk0 @ <> if hot-keys then  false ;
: over-wait ( -- )  \ the game's end: its tune played out (3 s without one), or a key pressed after the first second
  600 0 do wait1  i 60 > if newkey 0<> demo @ 0= and  i 180 > mptr @ 0= and or if leave then then loop ;
: playing ( -- )  \ till the game's over, Esc or a replay's end
  frame lastf !  level-screen  -1 mmode !  true hk0 !
  begin
    gone dup mowed +!
    dup demo @ if demo-ticks else play-ticks then if drop exit then
    redraw @ if level-screen then
    mode @ mmode @ <> if mus-mode then  1 = if draw then
    mode @ 3 = mode @ 4 = or
  until status over-wait ;

\ ---- The title: the name, the keys, a level to start at (left and right), space to begin; h the ten best, m the music
variable start-level  1 start-level !  variable own   \ (own: a levels' file was given, gd-args)
: key-line ( c-addr u c-addr u y -- ) >r 2swap 4 tpal ! 8 r@ text  5 tpal ! 16 r> text ;
: .start ( -- ) 5 tpal ! s" START AT LEVEL" 11 22 text start-level @ 2 26 22 .num ;
: title-draw ( -- )
  bare  4 tpal ! s" GOLD  DIGGER" 7 centre  5 tpal ! s" DIG, TRAP, AND FIND THE GOLD" 9 centre
  s" ARROWS" s" RUN AND CLIMB" 11 key-line  s" Z  X" s" DIG LEFT, RIGHT" 12 key-line
  s" R" s" GIVE UP THE LEVEL" 13 key-line  s" P" s" PAUSE" 14 key-line
  s" H" s" THE TEN BEST" 16 key-line  s" M" s" MUSIC ON, OFF" 17 key-line
  s" ESC" s" QUIT" 19 key-line
  own @ if lfile count dup 28 - 0 max adv 18 centre then ;   \ (another levels' file: its name, or the end of it)
: title-ready ( -- ) .start  4 tpal ! s" SPACE TO START" 24 centre ;   \ (shown once the keys are read)
: title-keys ( -- f )  \ true: play; false: Esc
  title-ready  1 mus-play  let-go
  begin
    wait1 newkey case
      27 of false exit endof
      32 of frame seed ! true exit endof
      131 of start-level @ 1- 1 max start-level ! .start endof
      130 of start-level @ 1+ nlev @ min start-level ! .start endof
      [char] h of hs-show title-draw title-ready endof
      [char] m of mus-flip endof
    endcase
  again ;
: title ( -- f ) title-draw title-keys ;

\ ---- The game: the Vera X claimed (given back however it ends), the art read, the sound, the title and play.  The
\ title's drawn as soon as it can be (the art's first part and the lettering): the rest is read while it's looked at
: gd-open ( -- ) false vera-claim vera-setup art-load make-font snd-open count-levels ;
: gd-run ( -- )
  false vera-claim vera-setup art-open art-part make-font title-draw  art-part lclose snd-open count-levels hs-read
  begin title-keys while 0 esc ! start-level @ dup begun ! new-game playing hs-enter title-draw repeat ;
\ The keys typed while it ran read, so that the shell doesn't get them: the console raw for a moment and its keys read
\ without waiting (/dev/cons opened O_NONBLOCK, 64), as key? does (so the start needn't load lib facility)
: gd-drain ( -- ) s" /dev/consctl" w/o open-file if drop exit then >r  s" rawon" r@ write-file drop
  s" /dev/cons" r/o 64 or open-file 0= if >r begin kbuf 16 r@ read-file swap 0= or until r> close-file then drop
  r> close-file drop ;
: gd-end ( -- ) snd-close vera-release
  kfd @ ?dup if close-file drop 0 kfd ! then  ffd @ ?dup if close-file drop 0 ffd ! then  gd-drain ;
\ golddigger FILE [LEVEL]: another levels' file to play (gdedit's mylevels.txt, say), and the level to start at.  False,
\ and said: there are no levels in it
: gd-args ( -- f )
  gd-argv 0= if drop true exit then
  true own !  ['] count-levels catch if 0 nlev ! then  1 max nlev @ min start-level !
  nlev @ dup 0= if lfile count type ." : no levels to play in it" cr then ;
: gd-play ( -- ) gd-args if ['] gd-run catch gd-end throw then ;
\ A game recorded: played as gd-play's first game, its ticks' actions written to the file (for gd-replay and gd-show,
\ with the level and seed it says)
: gd-rec-run ( -- )
  gd-open title if 0 esc ! start-level @ new-game 0 rpos ! true recording ! playing then ;
: gd-record ( c-addr u -- )
  ['] gd-rec-run catch gd-end false recording ! throw
  log-save
  ." recorded: level " start-level @ . ." seed " seed @ . ." ticks " now @ . cr ;
\ A replay shown on the screen: the log file played from a level and seed, then the game ends
: gd-show-run ( level seed -- )
  gd-open seed ! new-game true demo ! playing ;
: gd-show ( c-addr u level seed -- ) 2swap log-load ['] gd-show-run catch false demo ! gd-end throw ;

\ ---- For the tests: the state printed; a replay with no screen; a level's rules run with no screen
: .actor ( n -- ) rec dup @ 0 .r [char] , emit dup 2 + @ 0 .r [char] , emit 4 + @ 0 .r space ;
: .gd ( -- ) ." T=" now @ 0 .r ."  L=" level @ 0 .r ."  M=" 0 .actor ." P=" npur @ 1+ 1 ?do i .actor loop
  ." G=" gold-left @ 0 .r ."  S=" score @ 0 .r ."  V=" lives @ 0 .r ."  X=" mode @ 0 .r ;
: gd-replay ( c-addr u level seed -- )  \ the log's ticks from level's start, the seed set; then the state
  2swap log-load  count-levels  >r new-game r> seed !
  begin log-act dup 0< 0= while tick1 repeat drop  .gd ;
: gd-ticks ( n act -- ) swap 0 ?do dup tick1 loop drop ;
variable wseed  variable wact
: gd-wander ( n -- )  \ n ticks, the miner's action changed every 40 (a run of its own numbers: the timing test's)
  0 ?do i 40 mod 0= if wseed @ 31421 * 6927 + dup wseed ! 8 rshift 6 mod 1+ wact ! then wact @ tick1 loop ;
\ (this file's code ends below the log, in its bank)
: gd-fits [ here rlog u> throw ] ;  ' gd-fits ' log-load in-bank
