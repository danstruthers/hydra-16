\ gdplay.fs - Gold Digger's keys, title and loop; and the replays and checks its tests use.  Loaded by gd.fs, last.
decimal

\ ---- The rules' tick with its markers (the tests time a tick of play between them, not the ticks of the pauses that
\ start a level: the emulator watches their code); in a pause, a part of the search's tables built (gdsearch.fs)
: m-tick 0 drop ;  : m-end 0 drop ;  : m-draw 0 drop ;  : m-dend 0 drop ;
: tick1 ( act -- ) mode @ if tables-tick tick exit then m-tick tick m-end ;

\ ---- The keys held (/dev/vid/keys: a digit, the modifiers, then the keys in the order they were pressed): the
\ action is the last pressed of the game's keys.  Arrows run and climb, z and x dig left and right, r gives up the
\ level (a life), Esc ends the game.
variable kfd  create kbuf 16 allot  variable esc
: keys ( -- c-addr u ) kfd @ 0= if s" /dev/vid/keys" r/o bin open-file throw kfd ! then
  0. kfd @ reposition-file throw  kbuf 16 kfd @ read-file throw  kbuf 1+ swap 1- 0 max ;
: key>act ( c -- act ) case 131 of 1 endof 130 of 2 endof 128 of 3 endof 129 of 4 endof [char] z of 5 endof
  [char] x of 6 endof [char] r of 7 endof 27 of true esc ! 0 endof 0 swap endcase ;
: action ( -- act ) 0 keys 0 ?do dup i + c@ key>act ?dup if rot drop swap then loop drop ;
: held ( c -- f ) keys 0 ?do 2dup i + c@ = if 2drop true unloop exit then loop 2drop false ;

\ ---- The frames (/dev/vid/frame: a read waits for the next, then gives the count)
variable ffd  variable lastf
: frame ( -- n ) ffd @ 0= if s" /dev/vid/frame" r/o open-file throw ffd ! then
  kbuf 16 ffd @ read-file throw kbuf swap 0. 2swap >number 2drop drop ;
: frames ( n -- ) 0 ?do frame drop loop ;

\ ---- A replay: a log of (count, action) byte pairs fed to the ticks in place of the keys (rlog, rlen, rpos, rleft)
create rlog 2048 allot  variable rlen  variable rpos  variable rleft  variable replaying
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

\ ---- The screen of a level: its tiles, frame, status
: level-screen ( -- ) 0 0 1 vera-addr 0 4096 vera-fill  frame-draw draw-all -1 shown ! status  sprites-off ;
: draw ( -- ) m-draw draw-tiles draw-sprites status sound-pass m-dend ;

\ ---- Play: a tick a frame from the keys (or a replay); a frame late, the ticks owed run and its drawing is left
\ for the next (the rules are never put off)
variable demo
: demo-ticks ( n -- f )  \ a replay's: each tick its own action from the log; true at the log's end
  0 ?do log-act dup 0< if drop true unloop exit then tick1 loop false ;
: play-ticks ( n -- f )  \ the keys': the action held, recorded if asked; true at Esc
  action esc @ if 2drop true exit then
  recording @ if 2dup rec-acts then  swap 0 ?do dup tick1 loop drop false ;
: playing ( -- )  \ till the game's over, Esc or a replay's end
  frame lastf !  level-screen
  begin
    frame dup lastf @ - 1 max 4 min swap lastf !
    dup demo @ if demo-ticks else play-ticks then if drop exit then
    redraw @ if level-screen then
    1 = if draw then
    mode @ 3 = mode @ 4 = or
  until status sound-pass 180 frames ;

\ ---- The title: the name, the keys, a level to start at (left and right), space to begin
variable start-level  1 start-level !  variable own   \ (own: a levels' file was given, gd-args)
: title-draw ( -- )
  0 0 1 vera-addr 0 4096 vera-fill  frame-draw  sprites-off
  4 tpal ! s" GOLD  DIGGER" 7 centre  5 tpal !
  s" DIG, TRAP, AND FIND THE GOLD" 10 centre
  s" ARROWS" 8 13 text  s" RUN AND CLIMB" 16 13 text  s" Z  X" 8 15 text  s" DIG LEFT, RIGHT" 16 15 text
  s" R" 8 17 text  s" GIVE UP THE LEVEL" 16 17 text  s" ESC" 8 19 text  s" QUIT" 16 19 text
  4 tpal ! s" SPACE TO START" 24 centre
  own @ if lfile count dup 28 - 0 max adv 18 centre then ;   \ (another levels' file: its name, or the end of it)
: title ( -- f )  \ true: play; false: Esc
  title-draw
  begin 27 held while frame drop repeat
  begin
    5 tpal ! s" START AT LEVEL" 11 22 text start-level @ 2 26 22 .num
    frame drop
    27 held if false exit then
    32 held if frame seed ! true exit then
    131 held if start-level @ 1- 1 max start-level ! 10 frames then
    130 held if start-level @ 1+ nlev @ min start-level ! 10 frames then
  again ;

\ ---- The game: the Vera X claimed (given back however it ends), the art read, the sound, the title and play
: gd-run ( -- )
  false vera-claim vera-setup art-load make-font snd-open count-levels
  begin title while 0 esc ! start-level @ new-game playing repeat ;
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
  false vera-claim vera-setup art-load make-font snd-open count-levels
  title if 0 esc ! start-level @ new-game 0 rpos ! true recording ! playing then ;
: gd-record ( c-addr u -- )
  ['] gd-rec-run catch gd-end false recording ! throw
  w/o bin create-file throw >r rlog rpos @ r@ write-file throw r> close-file throw
  ." recorded: level " start-level @ . ." seed " seed @ . ." ticks " now @ . cr ;
\ A replay shown on the screen: the log file played from a level and seed, then the game ends
: gd-show-run ( level seed -- )
  false vera-claim vera-setup art-load make-font snd-open count-levels
  seed ! new-game true demo ! playing ;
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
