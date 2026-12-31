\ gdsearch.fs - Gold Digger: the pursuers' search, in Forth, on gdrules.fs's maps and two tables of its own made from
\ them when a level starts (and again where the escape ladders appear).  Loaded by gd.fs, after gdrules.fs.
decimal
\ The search's words in one code bank, so their calls to each other are near: a fresh one if this one (the rules') has
\ less than 4K left for them (gdrules.fs's gd-pad)
: gd-pad2 [ 40960 here - dup 4096 < and 2047 - 0 max allot ] ;

\ ---- The search: the pursuer's tile gx gy, the miner's rx ry rf (falling) -> 0 none, 1 left, 2 right, 3 up, 4 down,
\ 6 the miner's tile.  The same row with nothing to fall through between: straight at the miner.  Else each column of
\ the pursuer's floor (out to where it would fall) is rated by the row a way down or up it reaches: in the miner's
\ row its distance, else the rows above the miner (or below, worse), then its distance; the least wins (its own
\ column first, down before up, then the left ones outwards, then the right).  A way down goes down the column to the
\ floor, or stops at the first row at or below the miner's with a way off to the side (an exit); a way up climbs the
\ ladder to its top, or stops at the first row at or above the miner's with an exit.
\
\ ---- The tables (built by tables, from fl), so that a column is rated in a few steps and the floor walked only where
\ something happens.  They're laid out as fl is (o = (x+1)*32 + y), each holding two tables: rows 0-15 one, and the
\ border rows 16-31 (never searched) the other, at o+16.
\ vt: at o, F*16 + T: F the row a fall or climb down column x from row y ends on (the floor), T the row a climb up the
\ ladder ends on; at o+16, NX*16 + PX: NX the first row at or below y with an exit (15: none), PX the last at or above
\ (0: none).  A way down from row y ends on min(F, NX(max(y+1, ry))), a way up on max(T, PX(min(y-1, ry))) (and the
\ min of the two packed bytes, ANDed with 240, is min(F, NX) times 16).
\ ht: at o, the step left to the next tile where the walk along the floor has something to do, and what it is; at
\ o+16, the same to the right.  Something: solid (32: stop before it), a way down or a ladder (64: rate it), not walk
\ (128: stop after it).  The step (1-28) is the low five bits.
create vt 960 allot  create ht 960 allot
vt fl - constant vt-fl   ht fl - constant ht-fl   ht fl - 16 + constant hr-fl
create n32  0 , 32 , 64 , 96 , 128 , 160 , 192 , 224 , 256 , 288 , 320 , 352 , 384 , 416 , 448 , 480 , 512 ,
  544 , 576 , 608 , 640 , 672 , 704 , 736 , 768 , 800 , 832 , 864 , 896 ,   \ (a step's bytes)

\ ---- Rating a column (qa its tile, qd its distance from the pursuer's): the best so far kept (best its rating, bcol
\ its tile, bdir the way: 3 up, 4 down), and once a column reaches the miner's row, the walks go no further than it
\ (plim).  A rating: the distance in the miner's row; else 1024 + 32 * the rows above it + the distance, or 2048 + 32 *
\ the rows below + the distance (the code word's numbers were others, their order the same)
variable a0  variable best  variable bcol  variable bdir  variable plim  variable dk  variable du  variable rt0
variable qa  variable qd
create rt 62 allot   \ the class of rating by the rows reached less the miner's, -15 to 15 (rt0: the miner's row's cell)
: rt-make ( -- ) 31 0 do i 15 - 32 * dup 0< if 1024 swap - else dup if 2048 + then then rt i 2* + ! loop ;  rt-make
: better ( v dir -- ) bdir !  dup best !  1024 < if qd @ else 99 then plim !  qa @ bcol ! ;
: cand ( -- )
  qa @ c@ dup 128 and if
    qa @ vt-fl + c@  qa @ dk @ + c@  min 240 and  2/ 2/ 2/ rt0 @ + @  qd @ +
    dup best @ < if 4 better else drop then
  then
  2 and if
    qa @ vt-fl + c@ 15 and  dup gy @ = if drop exit then
    qa @ du @ + c@ 15 and  max 2* rt0 @ + @  qd @ +
    dup best @ < if 3 better else drop then
  then ;

\ ---- Walking the floor left and right of the pursuer (a0 its tile): from step to step by ht, rating each way down or
\ ladder (a column like the one before it is passed by, already rated: see hrow), to a solid tile or after a tile not
\ walked on.
: lside ( -- )
  a0 @ qa !  0 qd !
  begin
    qa @ ht-fl + c@  dup 31 and  dup qd +!  2* n32 + @ negate qa +!
    dup 64 and if  qd @ plim @ < 0= if drop exit then  cand  qd @ plim @ = if drop exit then  then
    160 and
  until ;
: rside ( -- )
  a0 @ qa !  0 qd !
  begin
    qa @ hr-fl + c@  dup 31 and  dup qd +!  2* n32 + @ qa +!
    dup 64 and if  qd @ plim @ < 0= if drop exit then  cand  qd @ plim @ = if drop exit then  then
    160 and
  until ;
\ The miner on the pursuer's row: every tile from the pursuer's (not it) to the miner's (it too) walk.  n the tiles
\ still to go, the tile there the miner's (rm) and n steps back
variable rm
: row-l ( -- f )
  gx @ rx @ -  a0 @ over 2* n32 + @ - rm !
  begin  ( n )
    dup 2* n32 + @ rm @ + ht-fl + c@  tuck 31 and -
    dup 0< if 2drop true exit then  swap 128 and if drop false exit then  dup 0= if drop true exit then
  again ;
: row-r ( -- f )
  rx @ gx @ -  a0 @ over 2* n32 + @ + rm !
  begin  ( n )
    rm @ over 2* n32 + @ - hr-fl + c@  tuck 31 and -
    dup 0< if 2drop true exit then  swap 128 and if drop false exit then  dup 0= if drop true exit then
  again ;
: search ( -- dir )
  gx @ 2* cols0 + @ gy @ + a0 !   \ (fa, here: a call to another bank costs more)
  gy @ ry @ = if rf @ 0= if
    gx @ rx @ = if 6 exit then
    rx @ gx @ < if row-l if 1 exit then else row-r if 2 exit then then
  then then
  rt 30 + ry @ 2* - rt0 !  ry @ gy @ 1+ max gy @ - [ vt-fl 16 + ] literal + dk !
  ry @ gy @ 1- min gy @ - [ vt-fl 16 + ] literal + du !
  32767 best !  0 bdir !  29 plim !
  a0 @ qa ! 0 qd ! cand  lside rside
  best @ 32767 = if 0 exit then
  bcol @ a0 @ - ?dup if 0< if 1 else 2 then else bdir @ then ;
' better ' search in-bank

\ ---- The tables built
\ A column's vt: F and NX (times 16) from the bottom up, then T and PX added from the top down.  esc: the columns
\ (numbers x+1) beside or with an escape ladder not yet shown, which the walks never pass by (below)
variable vb  variable vf  variable vn  variable vr  create esc 30 allot
: escs ( a -- a )  \ tile a's column, if it's an escape ladder: it and the two beside it
  dup [ lv fl - ] literal + c@ 240 and 96 = if dup fl - 2/ 2/ 2/ 2/ 2/ esc + 1- 3 1 fill then ;
: vcol ( x -- )
  1+ 2* 2* 2* 2* 2* fl + 15 + vb !  240 vf !  240 vn !  240 vr !
  16 0 do
    vb @ escs dup 1+ c@ 1 and if vr @ vf ! then  dup c@ 48 and if vr @ vn ! then
    vf @ over vt-fl + c!  vn @ swap [ vt-fl 16 + ] literal + c!  -1 vb +!  -16 vr +!
  loop
  1 vb +!  0 vf !  0 vn !
  16 0 do
    vb @ dup 1- c@ dup 1 and if drop i else 2 and if vf @ else i 1- then then vf !
    dup c@ 48 and if i vn ! then
    dup vt-fl + dup c@ vf @ + swap c!  [ vt-fl 16 + ] literal + dup c@ vn @ + swap c!  1 vb +!
  loop ;
\ A row's ht: the steps left (worked out from the left), then right (from the right).  A column rated just as the
\ one before it on the walk was (same?: the same ways down and up, to the same rows for every miner row: the same floor
\ or ladder top, the same exits on the way) can never win (the same rating, further), so the walk passes it by, unless
\ it ends the walk (a rope's tiles, for one, are each a way down, and mostly all the same).  Not by an escape ladder
\ (esc), so that the ladders shown change only their own rows'.  hw: the row's somethings, by column number (x+1; 0
\ and 29 the borders); hp the last column with something; hy the row
variable hy  variable hp  variable hc  variable sa  variable sb  create hw 30 allot
: what ( f -- h ) dup 1 and if drop 160 exit then  dup 8 and if 130 and if 64 else 0 then exit then  drop 192 ;
: exits= ( i1 i0 -- f )  \ the tiles i0 to i1-1 rows below sa's and sb's alike: an exit or none
  ?do sa @ i + c@ 48 and 0= sb @ i + c@ 48 and 0= <> if false unloop exit then loop true ;
: same? ( a b -- f )
  sb ! sa !  sa @ c@ sb @ c@ xor 130 and if false exit then
  sa @ vt-fl + c@ sb @ vt-fl + c@ xor
  sa @ c@ 128 and if
    dup 240 and if drop false exit then
    sa @ vt-fl + c@ 4 rshift hy @ - 1+ 1 exits= 0= if drop false exit then
  then
  sa @ c@ 2 and if 15 and if false exit then  0 sa @ vt-fl + c@ 15 and hy @ - exits= exit then
  drop true ;
: pass? ( p c -- p f )  \ column c (a way down or a ladder) after p: p a walk candidate, neither by an escape ladder
  hw + c@ 64 and if dup hw + c@ 64 = if hc @ esc + c@ over esc + c@ or 0= exit then then false ;
: hrow ( y -- )
  hy !  160 hw c!  160 hw 29 + c!  hy @ fl + 32 +  29 1 do dup c@ what i hw + c! 32 + loop drop
  hy @ fl + 32 +   \ (column 0's tile)
  0 hp !  29 1 do  i hc !  ( a: column 0's tile on )
    hp @ i pass? if
      over i 2 pick - 2* 2* 2* 2* 2* -  dup >r  2 pick same? if r@ ht-fl + c@ 31 and - then r> drop then
    dup hw + c@ over i swap - or  2 pick ht-fl + c!  drop
    i hw + c@ if i hp ! then  32 +
  loop  32 -
  29 hp !  28 0 do  28 i - hc !  ( a: column 27's tile on )
    hp @ hc @ pass? if
      over over hc @ - 2* 2* 2* 2* 2* +  dup >r  2 pick same? if r@ hr-fl + c@ 31 and + then r> drop then
    dup hw + c@ over hc @ - or  2 pick hr-fl + c!  drop
    hc @ hw + c@ if hc @ hp ! then  32 -
  loop drop ;
\ A level's tables are built a part a tick (28 columns, then 16 rows) in its GET READY pause (gdplay.fs's tick1), what's
\ left at once as play begins (gdlevel.fs's load-level and mode-over); tnext the next part, 44 all built
variable tnext
: tpart ( -- ) tnext @ dup 0= if esc 30 0 fill then  dup 28 < if vcol else 28 - hrow then 1 tnext +! ;
: tables ( -- ) begin tnext @ 44 < while tpart repeat ;
: tables-tick ( -- ) tnext @ 44 < if tpart then ;
\ The tables made again where tiles changed (the escape ladders shown): a tile's column and those beside it (their
\ exits), its row and the one above (walk)
create cdirt 28 allot  create rdirt 16 allot  cdirt 28 0 fill  rdirt 16 0 fill
: mark ( i n a -- ) >r over u> if r> + 1 swap c! else r> 2drop then ;
: retile ( o -- ) 32 /mod 1-  dup 1- 28 cdirt mark  dup 28 cdirt mark  1+ 28 cdirt mark
  dup 1- 16 rdirt mark  16 rdirt mark ;
: retable ( -- ) 28 0 do cdirt i + c@ if i vcol then loop  16 0 do rdirt i + c@ if i hrow then loop
  cdirt 28 0 fill  rdirt 16 0 fill ;
' search 'search !
