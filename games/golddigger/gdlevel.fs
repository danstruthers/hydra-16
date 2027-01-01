\ gdlevel.fs - Gold Digger's rules, the part seldom run: a level's flags built, the escape ladders shown, a gone
\ pursuer back at the top, a level read from levels.txt and started, the next life or level, a new game.  The vectors
\ gdrules.fs calls these through are set at the end.  Loaded by gd.fs, after gdsearch.fs.
decimal

\ ---- The holes: a free one; the soonest change
: hole-free ( -- i | -1 ) 16 0 do hole-o i cells + @ 0= if i unloop exit then loop -1 ;
: hole-stage ( o -- s ) 16 0 do hole-o i cells + @ over = if drop hole-s i cells + @ unloop exit then loop drop 0 ;
: hnext! ( -- )
  now @ 30000 + 16 0 do hole-o i cells + @ if hole-t i cells + @ 2dup - 0< if drop else nip then then loop hnext ! ;

\ ---- Gold: gold-left counts what's still to be found (on the ground or carried); at none the escape ladders appear
variable 'reveal   \ (reveal, below)
: found ( -- ) gold-left @ 1- 0 max dup gold-left ! 0= if 'reveal @ execute then ;

\ ---- A pursuer trapped: falling into a hole, or into one's centre (score; the gold it carried left above the hole, or
\ lost)
: trapped ( -- )
  3 st !  now @ trap-time + wake !  go @ hole !  pull-x pull-y  5 points  16 sound
  gold @ 0> if go @ 1- dup kind@ 0= over wall? 0= and if 5 swap kind! go @ 1- dirty else drop found then then
  0 gold ! ;

\ ---- Digging begun: beside the miner a free tile (not solid, no ladder, rope, gold or pursuer), below that earth not
\ dug; centred first.  Ended: the hole made.
: dig ( d -- )
  py @ 15 and if drop pull-y exit then  px @ 15 and if drop pull-x exit then
  dup 0< 1 and face !  0< if -32 else 32 then go @ +
  dup fl + c@ 7 and if drop exit then  dup lv + c@ 247 and if drop exit then
  1+ dup fl + c@ 64 and 0= if drop exit then  dup lv + c@ 15 and if drop exit then
  hole-free 0< if drop exit then
  dup dig-o ! 0 dig-t ! 2 st ! dirty 1 sound ;
: dug ( -- )
  hole-free  dig-o @ dup lv + dup c@ 8 or swap c!  over cells hole-o + !
  now @ hole-open + over cells hole-t + !  0 swap cells hole-s + !  hnext!
  dig-o @ dirty 0 dig-o ! 0 st ! ;

\ ---- The holes' changes: a stage of filling drawn, and at the last whatever's in it: the miner caught, a pursuer gone
: bury ( o -- )
  7 1 do i rec dup 4 + @ 5 < swap 22 + @ 2 pick = and if
    i get 5 st ! now @ gone-time + wake ! o @ vacate 0 o ! 10 points 16 sound put i resched then loop drop ;
: holes ( -- )
  now @ hnext @ - 0< if exit then
  16 0 do hole-o i cells + @ ?dup if
    hole-t i cells + @ now @ - 0> if drop else
      hole-s i cells + dup @ 3 < if 1 swap +! hole-fill hole-t i cells + +! dirty else
        drop dup lv + dup c@ 247 and swap c! dup dirty
        dup mo @ = if caught then  bury  0 hole-o i cells + !
      then then then loop hnext! ;

\ ---- The flags from the kinds: a tile's own, then its walk and down bits (the tile below), then its exits (the
\ neighbours left and right)
: base! ( o -- ) dup kind@ kf + c@ swap fl + c! ;
: walk! ( o -- )
  fl + dup c@ 71 and
  dup 1 and 0= if
    over 1+ c@ 1 and 0= if 128 or then
    dup 6 and  2 pick 1+ c@ 3 and  or if 8 or then
  then swap c! ;
: exits! ( o -- )
  fl + dup c@ 207 and
  dup 8 and if
    over 32 - c@ 8 and if 16 or then
    over 32 + c@ 8 and if 32 or then
  then swap c! ;
: build ( -- ) 960 0 do i base! loop  960 0 do i walk! loop  960 0 do i exits! loop ;
: refix ( o -- )  \ a tile's kind changed: its flags, and its neighbours' that depend on it
  dup base!  dup 1- walk!  dup walk!
  dup 33 - exits! dup 31 + exits! dup 1- exits! dup 32 - exits! dup exits! 32 + exits! ;

\ ---- The gold all found: the escape ladders shown (the pursuers' answers searched again)
: reveal ( -- )
  32 sound  928 32 do lv i + c@ 240 and 96 = if 3 i kind! i refix i dirty i retile then loop  retable
  7 1 do -1 i rec 20 + ! loop  sdirt 7 1 fill ;

\ ---- A gone pursuer back: the first free tile from a random column, the top row first
: respawn ( -- )
  28 rnd-n  4 0 do 28 0 do
    dup i + 28 mod 1+ 32 * j +
    dup wall? over fl + c@ 6 and or over lv + c@ or over mo @ = or 0= if
      nip dup 32 /mod 1- 16 * px ! 16 * py !  1 st !  0 gold !  -1 dirty? !  dup o ! occupy unloop unloop exit
    then drop
  loop loop drop  now @ 60 + wake ! ;

\ ---- A level: read from levels.txt ("level N name", "pace M P" (the miner's and the pursuers' speeds, sixteenths of
\ a pixel a tick), then 16 rows of 28 letters; ; a comment) into lv, its flags built, the actors put at their places
\ The text files are read 512 bytes at a time (fbuf: fpos the next byte, flen the bytes read, an LF after them) and
\ cut into lines here (read-line, a line at a time, takes far longer): a line in lbuf, lu its length (at most 80, the
\ CR of a CR LF left out).  nlev the levels in it (99 at most), lpos where each one's line starts, and the file ends
\ (count-levels's), so that a level far down is read without the ones before it; fbase where the buffer starts in the file
variable nlev  create lpos 200 allot  variable fbase
create lbuf 82 allot  variable lfid  variable lu  create fbuf 513 allot  variable fpos  variable flen
: lscan ( -- f )  \ the buffer's bytes up to an LF added to the line: true at its end (the LF), false with the buffer used
  fpos @ flen @ = if false exit then
  fpos @ fbuf + dup begin dup c@ 10 <> while 1+ repeat   \ (the LF after the bytes stops it)
  2dup swap - 80 lu @ - min 0 max >r swap lbuf lu @ + r@ move r> lu +!
  fbuf - dup flen @ = if fpos ! false exit then  1+ fpos !
  lu @ if lbuf lu @ + 1- c@ 13 = if -1 lu +! then then true ;
: fopen ( c-addr u -- ) path r/o open-file throw lfid !  0 fpos ! 0 flen ! 0 fbase ! ;
create lfile 50 allot   \ (the levels' file)
: gd-levels ( c-addr u -- )
  dup 48 > abort" Gold Digger: a file's name of more than 48 letters"  dup lfile c! lfile 1+ swap move ;
s" levels.txt" gd-levels
: lopen ( -- ) lfile count fopen ;
: lclose ( -- ) lfid @ 0 lfid ! close-file throw ;
: lline ( -- flag )  \ the next line in lbuf (lu its length, at most 80); false at the file's end
  0 lu ! begin lscan if true exit then
    flen @ fbase +!  fbuf 512 lfid @ read-file throw dup flen ! 0 fpos !  10 over fbuf + c!  0= if lu @ 0<> exit then again ;
: word? ( c-addr u -- f )  \ the line starts with it
  dup lu @ > if 2drop false exit then  over c@ lbuf c@ <> if 2drop false exit then
  0 ?do dup i + c@ lbuf i + c@ <> if drop false unloop exit then loop drop true ;
: adv ( a u n -- a+n u-n ) tuck - >r + r> ;
: skip ( a u -- a' u' ) begin dup if over c@ bl = else false then while 1 adv repeat ;
: num ( a u -- a' u' n ) skip 0. 2swap >number 2swap drop ;
: fhere ( -- u ) fbase @ fpos @ + ;   \ (where the next line starts)
: count-levels ( -- ) 0 lopen begin fhere over 2* lpos + ! lline while
    s" level " word? if dup 99 < if 1+ then then
  repeat lclose nlev ! ;
: lseek ( n -- ) lopen  1- 2* lpos + @ dup fbase !  0 lfid @ reposition-file throw  lline drop ;   \ (level n's line read)
: kind-of ( c -- k ) case [char] # of 1 endof [char] = of 2 endof [char] H of 3 endof [char] - of 4 endof
  [char] $ of 5 endof [char] ^ of 6 endof [char] ~ of 8 endof 0 swap endcase ;
\ The script's arguments, FILE [LEVEL]: the file's the levels' file now, if one was given (f: a name alone is in the game's
\ folder); n the level, 0 if none was.  (Lib args is read, used and forgotten: nothing of it stays.)
: gd-argv ( -- n f )
  s" marker gd-none  require args.fl  1 arg 2 arg  gd-none" evaluate  num >r 2drop
  dup if gd-levels true else 2drop false then  r> swap ;
variable starts   \ (the next pursuer's number as they're read)
: start-actor ( x y -- )  \ pursuer number starts at tile x y
  starts @ rec >r  r@ 24 0 fill  16 * r@ 2 + !  16 * r@ !  -1 r> 20 + !  1 starts +! ;
: lrow ( u y -- )
  dup 32 + rot 28 min 0 ?do  \ (y o: the tile's offset)
    lbuf i + c@
    dup [char] M = if drop 0 rec >r i 16 * r@ ! over 16 * r> 2 + ! 0 else
    dup [char] G = if drop starts @ 7 < if i 2 pick start-actor then 0 else kind-of then then
    over kind!  32 +
  loop 2drop ;
variable 'row  ' lrow 'row !   \ (what a row's read by: ( u y ): the editor's another)
: read-level ( n -- )
  lseek
  lbuf lu @ 6 adv num drop skip 31 min dup lname c! lname 1+ swap move
  12 mpace ! 6 ppace !
  0 begin lline 0= if lclose true abort" Gold Digger: a level without its 16 rows" then
    lu @ 0= lbuf c@ [char] ; = or 0= if
      s" pace" word? if lbuf lu @ 4 adv num mpace ! num ppace ! 2drop else lu @ over 'row @ execute 1+ then
    then
  dup 16 = until drop lclose ;
\ The pursuers' pace tables (gdrules.fs's pk and pnx: from each sum, the ticks to the next step and the sum then),
\ for the level's pace (1 to 16)
: pace-tables ( -- ) ppace @ 1 max 16 min  16 0 do  i 0 begin 1+ swap 2 pick + swap over 15 > until  pk i + c!  16 - pnx i + c!  loop drop ;
\ A level started: no tiles and no actors (no-level), its rows read (lrow), then its flags, actors and gold; the holes and
\ the dig gone (begin-level)
: no-level ( -- ) lv 960 112 fill  928 32 do 0 lv i + c!  i 31 and 15 = if 17 else 1 then +loop
  actors 168 0 fill  7 1 do 6 i rec 4 + ! loop  1 starts ! ;
: begin-level ( -- )
  pace-tables  true resched? !  build  0 tnext !
  0 gold-left !  928 32 do i kind@ 5 = if 1 gold-left +! then loop
  starts @ 1- npur !  hole-o 32 0 fill  0 dig-o !  hnext!  5 mode ! 60 mtimer !  0 sbud !
  npur @ 1+ 1 ?do i get i 1- 16 * npur @ / acc ! tile@ go @ o ! go @ occupy put loop
  0 get tile@ go @ mo ! gx @ rx ! gy @ ry ! 0 rf ! put  0 who !
  true redraw ! ;
: load-level ( n -- ) no-level read-level begin-level ;

\ ---- A mode's time up: the next life (or the game over), the next level (or the game won), or play begun
: next-life ( -- ) -1 lives +! lives @ 0= if 3 mode ! else level @ load-level then ;
: next-level ( -- ) 1 lives +! level @ 1+ dup nlev @ > if drop 4 mode ! else dup level ! load-level then ;
: mode-over ( -- ) mode @ case 1 of next-life endof 2 of next-level endof 5 of tables 0 mode ! endof endcase ;
: new-game ( level -- ) 0 now ! 0 sfx ! dup level ! 5 lives ! 0 score ! 0 macc ! load-level ;

' reveal 'reveal !  ' found 'found !  ' respawn 'respawn !  ' mode-over 'over !  ' dig 'dig !  ' dug 'dug !
' trapped 'trapped !  ' holes 'holes !
