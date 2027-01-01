\ gdscreen.fs - Gold Digger on the Vera X (claimed, lib vera's words): its art read from art.txt, its lettering made
\ from the console's font, the level's tiles and the actors' sprites drawn from the rules' state.  Loaded by
\ gd.fs, after gdlevel.fs.
decimal

\ ---- VRAM: layer 0's map at $00000 (64 x 32 cells, 16 x 16 tiles, 4 bits a pixel), its tiles at $01000 (128 bytes
\ each: 1-14 the art's, 32-95 the lettering, a character's code its tile), the sprites' images at $04000.  The
\ playfield's top left is the screen's tile 6, 5 (pixel 96, 80); the console's font at $1F000 stays (plain claim).
: vera-setup ( -- )
  0 5 vera-reg!  9 vera-reg@ 15 and 80 or 9 vera-reg!       \ layer 0 and the sprites on, layer 1 off
  128 10 vera-reg!  128 11 vera-reg!  0 12 vera-reg!         \ 640 x 480, no border
  18 13 vera-reg!  0 14 vera-reg!  11 15 vera-reg!           \ layer 0: a 64 x 32 map, 4 bits; map $0, tiles $1000, 16 x 16
  0 16 vera-reg! 0 17 vera-reg! 0 18 vera-reg! 0 19 vera-reg!
  0 0 1 vera-addr  0 4096 vera-fill  4096 0 1 vera-addr  0 128 vera-fill   \ (the map clear; tile 0 blank)
  16 0 do i vera-sprite-off loop ;

\ ---- The art (art.txt: "p N rgb ...", "t N" / "s N" and 16 rows of 16 hex digits; "-" between what the title wants,
\ which comes first, and the rest)
\ An art row: its 16 digits made 8 bytes (arow), by tables of the digits' values (hx, and hx16 the values times 16,
\ by the character's code)
create hx 128 allot  create hx16 128 allot  create arow 8 allot
: hx! ( c v -- ) 2dup swap hx + c!  16 * swap hx16 + c! ;
: hx-fill ( -- ) hx 128 0 fill  hx16 128 0 fill  10 0 do [char] 0 i + i hx! loop  6 0 do [char] A i + i 10 + hx! loop ;
hx-fill
: art-row ( -- ) arow  lbuf 16 + lbuf do  i c@ hx16 + c@  i 1+ c@ hx + c@ or  over c! 1+  2 +loop drop ;

: art-part ( -- )  \ the file's lines (fopen's) to the next "-", or to its end
  begin lline while
    lu @ if lbuf c@ case
      [char] - of exit endof
      [char] p of lbuf lu @ 1 adv num >r hex begin skip dup while num r@ swap vera-palette! r> 1+ >r repeat
        decimal 2drop r> drop endof
      [char] t of lbuf lu @ 1 adv num nip nip 128 * 4096 + 0 1 vera-addr endof
      [char] s of lbuf lu @ 1 adv num nip nip 128 * 16384 + 0 1 vera-addr endof
      [char] ; of endof
      lu @ 16 < 0= if art-row arow 8 vera-write then
    endcase then
  repeat ;
: art-open ( -- ) s" art.txt" fopen ;
: art-load ( -- ) art-open art-part art-part lclose ;
\ The lettering: the console's characters 32-95, each dot 2 x 2, colour 1 above and 2 below.  A character's tile is made
\ past HERE and sent whole: its dots four at a time, from a table of the 16 fours (dots4: a byte $FF or 0 a dot) and a
\ mask (m: $1111 or $2222, the colour)
create dots4 64 allot
: dots4-fill ( -- ) 64 0 do  i 2 rshift 3 i 3 and - rshift 1 and negate  dots4 i + c!  loop ;  dots4-fill
: fdots ( a n m -- a+4 ) >r 2* 2* dots4 +  dup @ r@ and swap 2 + @ r> and  2 pick 2 + !  over !  4 + ;
: font-row ( a b m -- a+16 )  \ a row's 8 bytes, twice
  over 15 and over 2>r  swap 4 rshift swap fdots  2r> fdots  dup 8 - over 8 move  8 + ;
: make-font ( -- )
  96 32 do
    i 8 * 61440 + 1 1 vera-addr  lbuf 8 vera-read
    here 64 +  8 0 do  lbuf i + c@  i 4 < if 4369 else 8738 then  font-row  loop drop
    i 128 * 4096 + 0 1 vera-addr  here 64 + 128 vera-write
  loop ;

\ ---- Text in the lettering: tpal its palette (4 gold, 5 stone); lower case shown as capitals
variable tpal  4 tpal !
: text ( c-addr u x y -- ) 64 * + 2* 0 1 vera-addr
  0 ?do dup i + c@ dup [char] a [char] z 1+ within if 32 - then vera! tpal @ 4 lshift vera! loop drop ;
: blank ( n x y -- ) 64 * + 2* 0 1 vera-addr 0 swap 2* vera-fill ;
: centre ( c-addr u y -- ) >r 40 over - 2/ r> text ;

\ (what's drawn every frame, and the effects, in a bank of their own: their calls to each other near)
: gd-pad6 [ here negate 40960 + 2047 - 0 max allot ] ;

\ ---- The small animations (only drawing: they read the rules' state): a sprite each, its image, place and attributes
\ (fsprite); 7 the earth flying as the miner digs, 8 and 9 the puffs as holes close, 10 a star over the miner caught
\ or done; and a gloomer's eyes alight (glw: which; glt: its frames left) as it catches sight of the miner on its row
create sbuf 8 allot
: fsprite ( n img x y attr -- ) sbuf 6 + !  sbuf 4 + !  sbuf 2 + !  2* 2* 512 + sbuf !  sbuf vera-sprite! ;
: ox ( o -- x ) 992 and 2/ 80 + ;  : oy ( o -- y ) 31 and 16 * 80 + ;   \ (a tile's place on the screen)
20492 constant plain   \ (in front, 16 x 16, the tiles' palette)
variable sprayed
: spray ( -- )
  dig-o @ ?dup if  7 dig-t @ 3 * 4 rshift 2 min 13 + rot dup ox swap oy 16 - plain fsprite  true sprayed !
  else sprayed @ if 0 sprayed ! 7 vera-sprite-off then then ;
create puffo 4 allot  create pufft 4 allot  variable puffs   \ (their tiles, their frames left; puffs: any)
: puff ( o -- ) pufft @ pufft 2 + @ > 2 and  tuck puffo + !  24 swap pufft + !  true puffs ! ;
: puff-draw ( -- )
  puffs @ 0= if exit then  0 puffs !
  4 0 do i pufft + @ ?dup if
    1- dup i pufft + !  i 2/ 8 + swap ?dup if   \ ( sprite frames )
      true puffs !  23 over - 3 rshift 16 + swap 2/ 20 - i puffo + @ tuck oy + swap ox swap plain fsprite
    else vera-sprite-off then
  then 2 +loop ;
variable glw  variable glt  create gseen 8 allot
: sight? ( o o2 -- f )  \ no wall between two tiles of a row
  2dup > if swap then 1+ swap ?do i wall? if false unloop exit then 32 +loop true ;
: glint ( -- )  \ a gloomer a frame looked at: on the miner's row now, facing it with nothing between
  glt @ ?dup if 1- dup glt ! 0= if 1 sdirt glw @ + c! 0 glw ! then then
  now @ 7 and dup 0= over npur @ > or if drop exit then
  dup 2* recs + @  dup 2 + @ actors 2 + @ <> over 4 + @ or if drop gseen + 0 swap c! exit then
  over gseen + c@ if 2drop exit then
  dup 6 + @ 1 and 0<> over @ actors @ > <> if 2drop exit then
  22 + @ mo @ sight? if 1 over gseen + c!  1 over sdirt + c!  glw @ ?dup if 1 swap sdirt + c! then  glw ! 24 glt ! else drop then ;
\ The miner caught (tumbling, stars about its head) or the level done (jumping for joy)
create hops 0 c, 3 c, 5 c, 6 c, 6 c, 5 c, 3 c, 0 c,
create orbit 8 c, 12 c, 16 c, 12 c, 8 c, 4 c, 0 c, 4 c,
: miner-end ( -- )
  now @ 2/ 2/ 7 and  >r
  0  mode @ 1 = if 5 0 else 4 r@ hops + c@ negate then  >r   \ ( 0 img, r: step dy )
  actors @ 96 +  actors 2 + @ 80 + r> +  20748 r@ 2/ 1 and + fsprite
  10  r@ 1 and 19 +  actors @ 88 + r@ orbit + c@ +  actors 2 + @ 68 + r> 2 and +  plain fsprite ;

\ ---- The level's tiles: what a tile looks like (dug, filling, or its kind), drawn; the frame round the playfield
create ktile 0 c, 1 c, 3 c, 4 c, 5 c, 6 c, 0 c, 3 c, 7 c,
: look ( o -- t )
  dup dig-o @ = if drop dig-t @ 5 / 8 + 10 min exit then
  dup lv + c@ 8 and if dup hole-stage ?dup if dup 3 = if over puff then 11 swap - else 0 then nip exit then
  dup kind@ dup 1 = if drop dup 5 rshift + 1 and 1+ exit then nip ktile + c@ ;
: ptile ( o -- ) dup look over 5 rshift 5 + rot 31 and 5 + 0 vera-tile! ;
: frame-draw ( -- )
  34 6 do 12 i 4 0 vera-tile!  11 i 21 0 vera-tile! loop
  21 5 do 13 5 i 0 vera-tile!  13 34 i 0 vera-tile! loop
  14 5 4 0 vera-tile!  14 34 4 0 vera-tile!  11 5 21 0 vera-tile!  11 34 21 0 vera-tile! ;
: draw-all ( -- ) 928 32 do i 31 and 16 < if i ptile then loop  dq-in @ dq-out !  0 redraw ! ;
: draw-tiles ( -- )
  redraw @ if draw-all exit then
  begin dq-out @ dq-in @ <> while dq-out @ dup cells dq + @ ptile 1+ 63 and dq-out ! repeat ;

\ ---- The sprites: 0 the miner, 1-6 the gloomers; each from its record's state.  The miner's is made and sent every
\ frame drawn; a gloomer's when its record may have changed (gdrules.fs's sdirt, set by put and pfast's steps; all at
\ the escape ladders shown and the sprites turned off) or while it's trapped (it shakes).
\ sbytes: actor n's 8 bytes in sbuf (its image from its state, its place, its palette), true; false: not shown (gone,
\ or not in the level).  A free actor hangs from a rope, climbs (a ladder, or
\ between rows on a rope or ladder) or runs (runs4: the running images in turn, by its steps' 12 and); its tile's
\ flags, only wanted on a row, are its record's tile's (o: a step within a tile never changes it; the miner's mo).
\ Climbing and hanging flip in turn as it moves, the rest face its way.  sn sa sf: the actor, its record, the flip
variable sn  variable sa  variable sf
create runs4 1 c, 0 c, 0 c, 0 c, 0 c, 0 c, 0 c, 0 c, 2 c, 0 c, 0 c, 0 c, 0 c,
: sbytes ( n -- f )
  dup sn ! 2* recs + @ sa !
  sa @ 4 + @  dup 5 < 0= if drop false exit then
  ?dup if  dup 2 = if drop 6 else 4 = if 3 else 5 then then
  else
    sa @ 2 + @ 15 and if  sa @ 6 + @ 2 and if 3 else -1 then
    else  sn @ if sa @ 22 + @ else mo @ then fl + c@
      dup 4 and if drop 4 else  sa @ 6 + @ 2 and if 2 and if 3 else -1 then else drop -1 then  then
    then
    dup 0< if drop sa @ 8 + @ 12 and runs4 + c@ then
  then   \ (its image: 0-2 running, 3 climbing, 4 hanging, 5 falling or trapped, 6 digging)
  dup 3 - 2 u< if sa @ 8 + @ 4 and else sa @ 6 + @ 1 and then 0<> 1 and sf !
  sn @ if 7 + then 2* 2* 512 + sbuf !   \ (its image's address: $4000 + 128 an image; a gloomer's after the miner's 7)
  sa @ @ 96 +  sa @ 4 + @ 3 = if sa @ 10 + @ now @ - 40 < if now @ 2 and if 1+ else 1- then then then  sbuf 2 + !
  sa @ 2 + @ 80 + sbuf 4 + !   \ (x: a trapped gloomer shakes as its time runs out; y)
  sn @ if sn @ glw @ = if 22028 else sa @ 12 + @ 0> if 21260 else 21004 then then else 20748 then sf @ + sbuf 6 + !  true ;
  \ (in front; palettes 1 the miner, 2 a gloomer, 3 with gold, 6 its eyes alight)
: sprite ( n -- ) dup sbytes if sbuf vera-sprite! else vera-sprite-off then ;
: draw-sprites ( -- )
  mode @ 1- 2 u< if miner-end else 0 sprite then  glint spray puff-draw  npur @ 1+ 1 ?do
    sdirt i + c@ if 0 sdirt i + c!  i sprite else  i 2* recs + @ 4 + @ 3 = if i sprite then  then
  loop ;
: sprites-off ( -- )
  sdirt 7 1 fill  11 0 do i vera-sprite-off loop  0 sprayed !  pufft 4 0 fill  0 glw ! 0 glt !  gseen 8 0 fill ;

\ ---- The status: score, lives, level (drawn when one changes), and a message under the playfield
variable shown  -1 shown !
: .num ( n width x y -- ) 2>r >r 0 <# r> 0 ?do # loop #> 2r> text ;
variable shown2
: status ( -- )
  score @ shown @ = lives @ 8 lshift level @ or mode @ 12 lshift or dup shown2 @ = rot and if drop exit then
  shown2 !  score @ shown !
  4 tpal !  s" SCORE" 4 23 text  score @ 5 10 23 .num  s" 0" 15 23 text
  s" LIVES" 18 23 text  lives @ 99 min 2 24 23 .num  s" LEVEL" 28 23 text  level @ 2 34 23 .num
  5 tpal !  40 0 25 blank  lname count 25 centre  40 0 2 blank
  mode @ case 1 of s" CAUGHT!" endof 2 of s" ALL THE GOLD!  LEVEL DONE" endof 3 of s" GAME OVER" endof
    4 of s" THE MINE IS EMPTIED - WELL DUG!" endof 5 of s" GET READY" endof 0 0 rot endcase
  4 tpal ! 2 centre ;

\ ---- The keys held (/dev/vid/keys: a digit, the modifiers, then the keys in the order they were pressed).  For the
\ menus: newkey, the key newly pressed since the last look (0: none), or held down a while (20 frames, then every 8)
variable kfd  create kbuf 16 allot  variable klast  variable krep
: keys ( -- c-addr u ) kfd @ 0= if s" /dev/vid/keys" r/o bin open-file throw kfd ! then
  0. kfd @ reposition-file throw  kbuf 16 kfd @ read-file throw  kbuf 1+ swap 1- 0 max ;
: last-key ( -- c ) keys dup if + 1- c@ else nip then ;
: newkey ( -- c )
  last-key dup klast @ <> if dup klast ! 20 krep ! exit then
  dup if -1 krep +! krep @ if drop 0 else 8 krep ! then then ;

\ ---- The frames (/dev/vid/frame: a read waits for the next, then gives the count); gone: those since the last look
variable ffd  variable lastf
: frame ( -- n ) ffd @ 0= if s" /dev/vid/frame" r/o open-file throw ffd ! then
  kbuf 16 ffd @ read-file throw kbuf swap 0. 2swap >number 2drop drop ;
: gone ( -- n ) frame dup lastf @ - 1 max 4 min  swap lastf ! ;   \ (1 to 4)
