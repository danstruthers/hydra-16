\ gdrules.fs - Gold Digger's rules, the part run every tick: the maps, the state, the actors and their moves, the
\ holes, the tick.  They run from an action a tick and write only the game's state (and the tiles to draw again, the
\ sounds to start); drawing reads the state.  The words here are kept together, so that they're in one code bank (a
\ call to a word in another bank costs some 90 cycles more), the busiest as code words; what's seldom wanted (the
\ search, a level's start, the escape ladders shown, a pursuer back at the top) is called through a vector, set by
\ gdsearch.fs and gdlevel.fs.  Loaded by gd.fs, first.
decimal

\ ---- The maps: 30 columns (-1 to 28) of 32 bytes, rows 0-15 the level's and 16-31 a border (solid), so a tile's
\ offset is o = (x+1)*32 + y, the tile below is o+1 and the one to the right o+32.
\ fl: the flag bytes, made from the kinds: 1 solid, 2 ladder, 4 rope, 8 walk (an actor here stands: a ladder or a rope,
\ or solid or a ladder below), 16 / 32 an exit left / right (the neighbour is walk), 64 earth (diggable), 128 down
\ (the tile below isn't solid).  lv: the live layer, a byte a tile: the kind * 16, 8 a hole dug, and the pursuer there
\ (1-6, 0 none).
create fl 960 allot   create lv 960 allot
create cols 30 cells allot
: init-cols 30 0 do fl i 5 lshift + cols i cells + ! loop ; init-cols
cols 2 + constant cols0
: fa ( x y -- a ) swap 2* cols0 + @ + ;
variable gx  variable gy    \ the moving actor's tile (tile@'s)
variable rx  variable ry  variable rf   \ the miner's tile, and whether it's falling (the search's)
\ ---- Kinds of tile (levels.txt's letters) and their flag bytes: 0 empty . 1 earth # 2 rock = 3 ladder H 4 rope -
\ 5 gold $ 6 escape ladder ^ (hidden till the gold's all found) 7 the border 8 loose earth ~ (falls through)
create kf 0 c, 65 c, 1 c, 2 c, 4 c, 0 c, 0 c, 1 c, 0 c,
: kind! ( k o -- ) lv + dup c@ 15 and rot 4 lshift or swap c! ;

\ The tiles to draw again (a ring of 64 offsets; full: all drawn) and the sounds to start (a bit each)
create dq 128 allot   variable dq-in  variable dq-out  variable redraw  variable sfx
: dirty ( o -- ) dq-in @ dup 1+ 63 and dup dq-out @ = if 2drop drop true redraw ! exit then
  dq-in ! cells dq + ! ;
: sound ( bit -- ) sfx @ or sfx ! ;

\ ---- The game's state
variable seed  variable now  variable score  variable lives  variable level  variable gold-left
variable mode       \ 0 play, 1 the miner caught, 2 the level done, 3 the game over, 4 won, 5 getting ready
variable mtimer     \ ticks left in modes 1, 2 and 5
variable npur  variable mpace  variable ppace  variable sbud  variable mo  variable dig-o  variable dig-t
variable macc  variable safe   \ (safe: for the timing test, the miner can't be caught)
create lname 32 allot
: rnd ( -- u ) seed @ 31421 * 6927 + dup seed ! ;
: rnd-n ( n -- 0..n-1 ) rnd 8 rshift swap mod ;
: points ( n -- ) score +! ;   \ (in tens: 10 is 100 points)
variable 'search  variable 'found  variable 'respawn  variable 'over  variable 'dig  variable 'dug  variable 'trapped
variable 'holes   \ the vectors (gdsearch.fs's and gdlevel.fs's words)

\ ---- The actors: 0 the miner, 1-6 the pursuers.  A record of 24 bytes each; the one moving is copied into cur.
\ px py its place in pixels (a tile's centre at 16 times its number), st its state (0 free: running, climbing,
\ hanging; 1 falling; 2 digging; 3 trapped; 4 climbing out; 5 gone; 6 not in this level), face (0 right, 1 left; 2
\ on a ladder or a rope), anim its steps, wake the tick a trapped or gone pursuer wakes, gold (a pursuer's: >0
\ carrying, the moves till it drops it; <0 just dropped), hole (the hole it's in), acc its pace's sum, ans and dirty
\ its remembered search, o its tile's offset
create actors 168 allot   create cur 24 allot   variable who   variable go   \ (go: its tile's offset, tile@'s)
cur constant px  cur 2 + constant py  cur 4 + constant st  cur 6 + constant face  cur 8 + constant anim
cur 10 + constant wake  cur 12 + constant gold  cur 14 + constant hole  cur 16 + constant acc  cur 18 + constant ans
cur 20 + constant dirty?  cur 22 + constant o
create recs  actors , actors 24 + , actors 48 + , actors 72 + , actors 96 + , actors 120 + , actors 144 + ,
: rec ( n -- a ) 2* recs + @ ;
\ ---- The holes: 16 at most, each its offset (0: free), the tick of its next change and its stage (0 open, 1-3
\ filling).  hnext is the soonest change, so a tick looks at them only then.
create hole-o 32 allot  create hole-t 32 allot  create hole-s 32 allot  variable hnext
420 constant hole-open   12 constant hole-fill   150 constant trap-time   120 constant gone-time
\ ---- The miner caught (not in the timing test)
: caught ( -- ) mode @ 0= safe @ 0= and if 1 mode ! 90 mtimer ! 64 sound then ;

\ ---- The pursuers' tiles (lv's low bits): vacated (another there taking it), occupied
: occupy ( o -- ) lv + dup c@ 248 and who @ or swap c! ;

\ The text files' lines (gdlevel.fs's lline: the files read 512 bytes at a time, cut into lines by lscan)
create lbuf 82 allot  variable lfid  variable lu  create fbuf 512 allot  variable fpos  variable flen
\ The art's rows (gdscreen.fs's): a line's 16 digits' values (hx, and hx16 the values times 16, by the character's
\ code) made 8 bytes, arow, by art-row
create hx 128 allot  create hx16 128 allot  create arow 8 allot
\ The sprites' bytes (gdscreen.fs's): sbytes makes an actor's 8 in sbuf, and says whether they differ from what's
\ shown (sshown, 8 a sprite; a first byte of 255: off); runs, the running images in turn
create sbuf 8 allot  create sshown 56 allot  create runs 1 c, 0 c, 2 c, 0 c,
: hx! ( c v -- ) 2dup swap hx + c!  16 * swap hx16 + c! ;
: hx-fill ( -- ) hx 128 0 fill  hx16 128 0 fill  10 0 do [char] 0 i + i hx! loop  6 0 do [char] A i + i 10 + hx! loop ;
hx-fill

\ The busy words start a code bank of their own: what's left of this one taken (a definition starts in the next bank
\ when less than 2K is left; HERE is the bank's while a definition is compiled)
: gd-pad [ here negate 40960 + 2047 - 0 max allot ] ;
\ (The names of a code word's entries jump into its code, so they must be in its bank: checked)
: in-bank ( xt xt2 -- ) 3 + c@ swap 3 + c@ <> abort" Gold Digger: a code word's names aren't in its bank" ;
code gdcode ( -- )  \ the code words, a jump table first (each name below jumps to its entry)
 jmp e_vacate
 jmp e_kindat
 jmp e_get
 jmp e_put
 jmp e_tileat
 jmp e_ptask
 jmp e_xc
 jmp e_yc
 jmp e_marks
 jmp e_wallq
 jmp e_blockedq
 jmp e_floorq
 jmp e_standq
 jmp e_hitsq
e_vacate:
 clc
 lda $22,x
 adc #<{lv}
 sta $62
 lda $42,x
 adc #>{lv}
 sta $63
 lda ($62)
 and #248
 sta ($62)
 ldy #24
 lda #1
 sta $64
@lp: lda $64
 cmp {who}
 beq @nx
 lda {actors}+5,y
 bne @nx
 lda {actors}+4,y
 cmp #5
 bcs @nx
 lda {actors}+22,y
 cmp $22,x
 bne @nx
 lda {actors}+23,y
 cmp $42,x
 bne @nx
 lda ($62)
 and #248
 ora $64
 sta ($62)
@nx: inc $64
 tya
 clc
 adc #24
 tay
 cpy #168
 bcc @lp
 inx
 rts
e_fo:
 clc
 lda $22,x
 adc #<{fl}
 sta $62
 lda $42,x
 adc #>{fl}
 sta $63
 clc
 lda $22,x
 adc #<{lv}
 sta $64
 lda $42,x
 adc #>{lv}
 sta $65
 rts
e_kindat:
 jsr e_fo
 lda ($64)
 lsr a
 lsr a
 lsr a
 lsr a
 sta $22,x
 stz $42,x
 rts
e_get:
 lda $22,x
 sta {who}
 stz {who}+1
 inx
 asl a
 asl a
 asl a
 sta $62
 asl a
 adc $62
 adc #<{actors}
 sta $62
 lda #0
 adc #>{actors}
 sta $63
 ldy #23
@lp: lda ($62),y
 sta {cur},y
 dey
 lda ($62),y
 sta {cur},y
 dey
 bpl @lp
 rts
e_put:
 lda {who}
 asl a
 asl a
 asl a
 sta $62
 asl a
 adc $62
 adc #<{actors}
 sta $62
 lda #0
 adc #>{actors}
 sta $63
 ldy #23
@lp: lda {cur},y
 sta ($62),y
 dey
 lda {cur},y
 sta ($62),y
 dey
 bpl @lp
 rts
e_tileat:
 clc
 lda {px}
 adc #8
 sta $62
 lda {px}+1
 adc #0
 lsr a
 ror $62
 lsr a
 ror $62
 lsr a
 ror $62
 lsr a
 ror $62
 lda $62
 sta {gx}
 stz {gx}+1
 inc a
 stz $63
 asl a
 rol $63
 asl a
 rol $63
 asl a
 rol $63
 asl a
 rol $63
 asl a
 rol $63
 sta $62
 clc
 lda {py}
 adc #8
 sta $64
 lda {py}+1
 adc #0
 lsr a
 ror $64
 lsr a
 ror $64
 lsr a
 ror $64
 lsr a
 ror $64
 lda $64
 sta {gy}
 stz {gy}+1
 clc
 adc $62
 sta {go}
 lda $63
 adc #0
 sta {go}+1
 rts
e_ptask:
 lda $22,x
 asl a
 asl a
 asl a
 sta $62
 asl a
 adc $62
 tay
 lda {actors}+4,y
 cmp #3
 beq @wait
 cmp #5
 beq @wait
 cmp #6
 beq @none
 clc
 lda {actors}+16,y
 adc {ppace}
 cmp #16
 bcc @no
 sbc #16
 sta {actors}+16,y
 jmp @fast
@no: sta {actors}+16,y
@none: stz $22,x
 stz $42,x
 rts
@wait: sec
 lda {actors}+10,y
 sbc {now}
 lda {actors}+11,y
 sbc {now}+1
 bpl @none
 lda #2
 bra @out
@slow: lda #1
@out: sta $22,x
 stz $42,x
 rts
@fast: lda {actors}+4,y
 beq @free
 cmp #1
 bne @slow
 lda {actors},y
 and #15
 bne @slow
 lda {actors}+2,y
 and #15
 beq @slow
 cmp #7
 beq @slow
 cmp #15
 beq @slow
 lda {actors}+2,y
 inc a
 sta {actors}+2,y
 bra @none
@free: lda {actors}+20,y
 ora {actors}+21,y
 beq @clean
 lda {sbud}
 bne @slow
@clean: lda {actors}+18,y
 cmp #3
 bcc @horz
 jmp @vert
@horz: cmp #1
 bcc @slow
 lda {actors}+2,y
 and #15
 bne @slow
 lda {actors},y
 and #15
 beq @slow
 sta $66
 lda {actors}+18,y
 cmp #1
 bne @right
 lda $66
 cmp #1
 beq @slow
 cmp #8
 beq @slow
 lda #255
 sta $67
 lda #1
 bra @hgo
@right: lda $66
 cmp #15
 beq @slow
 cmp #7
 beq @slow
 lda #1
 sta $67
 lda #0
@hgo: sta $68
 clc
 lda {actors}+22,y
 adc #<{fl}
 sta $62
 lda {actors}+23,y
 adc #>{fl}
 sta $63
 clc
 lda {actors}+22,y
 adc #<{lv}
 sta $64
 lda {actors}+23,y
 adc #>{lv}
 sta $65
 lda ($64)
 and #8
 bne @slow2
 lda ($62)
 and #6
 bne @stands
 phy
 ldy #1
 lda ($62),y
 sta $69
 lda ($64),y
 sta $6a
 ply
 lda $69
 and #1
 beq @nw
 lda $6a
 and #8
 beq @stands
@nw: lda $69
 and #2
 bne @stands
 lda $6a
 and #7
 beq @slow2
@stands: lda $67
 bmi @hl
 lda {actors},y
 inc a
 bra @hs
@hl: lda {actors},y
 dec a
@hs: sta {actors},y
 lda $68
 sta {actors}+6,y
 lda #0
 sta {actors}+7,y
@anim: lda {actors}+8,y
 inc a
 sta {actors}+8,y
 bne @done
 lda {actors}+9,y
 inc a
 sta {actors}+9,y
@done: stz $22,x
 stz $42,x
 rts
@slow2: jmp @slow
@vert: cmp #5
 bcs @slow2
 lda {actors},y
 and #15
 bne @slow2
 lda {actors}+2,y
 and #15
 beq @slow2
 sta $66
 lda {actors}+18,y
 cmp #3
 bne @down
 lda $66
 cmp #1
 beq @slow2
 cmp #8
 beq @slow2
 lda {actors}+2,y
 dec a
 bra @vs
@down: lda $66
 cmp #15
 beq @slow2
 cmp #7
 beq @slow2
 lda {actors}+2,y
 inc a
@vs: sta {actors}+2,y
 lda {actors}+6,y
 ora #2
 sta {actors}+6,y
 bra @anim
e_xc:
 dex
 lda {px}
 and #15
 sta $22,x
 stz $42,x
 rts
e_yc:
 dex
 lda {py}
 and #15
 sta $22,x
 stz $42,x
 rts
e_marks:
 ldy #24
@lp: lda $42,x
 bmi @all
 lda {actors}+22,y
 and #31
 cmp $22,x
 bne @nx
@all: lda #255
 sta {actors}+20,y
 sta {actors}+21,y
@nx: tya
 clc
 adc #24
 tay
 cpy #168
 bcc @lp
 inx
 rts
e_wallq:
 jsr e_fo
 lda ($62)
 and #1
 beq @no
 lda ($64)
 and #8
 bne @no
 lda #255
 sta $22,x
 sta $42,x
 rts
@no: stz $22,x
 stz $42,x
 rts
e_blockedq:
 jsr e_fo
 lda ($62)
 and #1
 beq @nw
 lda ($64)
 and #8
 beq @yes
@nw: lda {who}
 beq @no
 lda ($64)
 and #7
 beq @no
 cmp {who}
 beq @no
@yes: lda #255
 sta $22,x
 sta $42,x
 rts
@no: stz $22,x
 stz $42,x
 rts
e_floorq:
 jsr e_fo
 lda ($62)
 tay
 and #1
 beq @nw
 lda ($64)
 and #8
 beq @yes
@nw: tya
 and #2
 bne @yes
 lda ($64)
 and #7
 bne @yes
 stz $22,x
 stz $42,x
 rts
@yes: lda #255
 sta $22,x
 sta $42,x
 rts
e_standq:
 dex
 lda {go}
 sta $22,x
 lda {go}+1
 sta $42,x
 jsr e_fo
 lda ($62)
 and #6
 bne @yes
 inc $22,x
 bne @s1
 inc $42,x
@s1: jmp e_floorq
@yes: lda #255
 sta $22,x
 sta $42,x
 rts
e_hitsq:
 ldy #24
@lp: lda {actors}+5,y
 bne @nx
 lda {actors}+4,y
 cmp #5
 bcs @nx
 lda {actors}+22,y
 cmp $22,x
 bne @nx
 lda {actors}+23,y
 cmp $42,x
 beq @yes
@nx: tya
 clc
 adc #24
 tay
 cpy #168
 bcc @lp
 stz $22,x
 stz $42,x
 rts
@yes: lda #255
 sta $22,x
 sta $42,x
 rts
end-code
' gdcode 4 + @ constant gdc   \ (its code, in this bank: the jumps at 3 bytes each)
: vacate ( o -- )  [ 76 c, gdc 0 + , ] ;
: kind@ ( o -- k )  [ 76 c, gdc 3 + , ] ;
: get ( n -- )  [ 76 c, gdc 6 + , ] ;
: put ( -- )  [ 76 c, gdc 9 + , ] ;
: tile@ ( -- )  [ 76 c, gdc 12 + , ] ;
: ptask ( n -- t )  [ 76 c, gdc 15 + , ] ;
: xc ( -- n )  [ 76 c, gdc 18 + , ] ;
: yc ( -- n )  [ 76 c, gdc 21 + , ] ;
: marks ( y -- )  [ 76 c, gdc 24 + , ] ;
: wall? ( o -- f )  [ 76 c, gdc 27 + , ] ;
: blocked? ( o -- f )  [ 76 c, gdc 30 + , ] ;
: floor? ( o -- f )  [ 76 c, gdc 33 + , ] ;
: stand? ( -- f )  [ 76 c, gdc 36 + , ] ;
: hits? ( o -- f )  [ 76 c, gdc 39 + , ] ;
' gdcode ' hits? in-bank


\ A pursuer's work this tick: 0 none, 1 a move (its pace summed), 2 its wait over (trapped or gone).  A step within
\ its tile that needs no search (running, climbing or falling) is made here, at once, and gives 0: only the steps
\ to or across a tile's centre or edge need pmove.

\ ---- Moving.  A tile is a wall if it's solid and not a hole; the miner is stopped by walls, a pursuer by walls and
\ other pursuers.  An actor stands if it's on a ladder or a rope, or on a wall, a ladder or a pursuer below.
: pull-x ( -- ) xc ?dup if 8 < if -1 else 1 then px +! then ;
: pull-y ( -- ) yc ?dup if 8 < if -1 else 1 then py +! then ;
: hstep ( d -- )  \ a pixel left (-1) or right (1): centred up and down first; at a tile's centre, not into a wall
  dup 0< 1 and face !
  yc if drop pull-y exit then
  xc 0= if dup 0< if -32 else 32 then go @ + blocked? if drop exit then then
  px +! 1 anim +! ;
: ustep ( -- )  \ up: on a ladder, or finishing a climb off its top
  xc if pull-x exit then
  yc 0= if go @ fl + c@ 2 and 0= if exit then  go @ 1- blocked? if exit then then
  -1 py +! 1 anim +! face @ 2 or face ! ;
: dstep ( -- )  \ down a ladder; off a rope or into a hole, a fall
  xc if pull-x exit then
  yc 0= if
    go @ 1+ blocked? if exit then
    go @ fl + c@ go @ 1+ fl + c@ or 2 and 0= if 1 st ! who @ 0= if 4 sound then then
  then 1 py +! 1 anim +! face @ 2 or face ! ;
: land ( -- ) 0 st ! who @ 0= if 8 sound then ;

\ ---- The pursuers.  Trapped: falling into a hole, or into one's centre (score; the gold it carried left above the
\ hole, or lost).  Climbing out: up out of the hole, then off sideways, not falling till it's left the hole's column.
\ Gone: in a hole as it filled; back at the top after a while (gdlevel.fs's trapped and respawn).
: trap? ( -- f )  \ in a hole: pulled to its centre, then trapped
  go @ lv + c@ 8 and 0= if false exit then
  xc if pull-x else 'trapped @ execute then true ;
: climb-out ( -- )
  tile@ go @ hole @ = if
    pull-x  yc 0= if go @ 1- blocked? if exit then then  -1 py +! 1 anim +! exit then
  yc if -1 py +! 1 anim +! exit then
  gx @ hole @ 5 rshift 1- = if
    rx @ gx @ < if -1 else 1 then  dup 0< if -32 else 32 then go @ + blocked? if negate then hstep exit then
  xc if face @ 1 and if -1 else 1 then hstep exit then
  0 st ! ;
: pgold ( -- )  \ a pursuer's gold: taken at a tile's centre, carried a while, dropped on a free floor
  px @ py @ or 15 and if exit then
  gold @ 0< if 1 gold +! exit then
  gold @ 0= if go @ kind@ 5 = if 0 go @ kind! go @ dirty 20 40 rnd-n + gold ! then exit then
  gold @ 1 > if -1 gold +! exit then
  go @ kind@ 0=  go @ fl + c@ 6 and 0= and  go @ 1+ floor? and if 5 go @ kind! go @ dirty -20 gold ! then ;
: pmoved ( -- )
  tile@ go @ o @ <> if o @ vacate go @ occupy go @ o ! -1 dirty? ! then
  st @ 0= if pgold then
  go @ mo @ = if caught then ;
: decide ( -- dir )  \ the answer remembered, searched again when its inputs changed (one search a tick at most)
  dirty? @ 0= if ans @ exit then  sbud @ 0= if ans @ exit then
  0 sbud !  0 dirty? !  tile@ 'search @ execute dup ans ! ;
: pmove ( -- )
  o @ go !
  st @ 1 = if pull-x yc 0= if trap? if pmoved exit then stand? if land pmoved exit then then 1 py +! pmoved exit then
  st @ 4 = if climb-out pmoved exit then
  yc 0= if trap? if pmoved exit then  stand? 0= if 1 st ! 1 py +! pmoved exit then then
  decide case
    1 of -1 hstep endof  2 of 1 hstep endof  3 of ustep endof  4 of dstep endof
    6 of actors @ px @ - dup if 0< if -1 else 1 then hstep else drop then endof
  endcase pmoved ;
: pursuers ( -- )  \ each on its pace; a trapped one climbing out, a gone one back, when its time's up
  npur @ 1+ 1 ?do i ptask ?dup if
    i get 1 = if pmove else st @ 3 = if 4 st ! else 'respawn @ execute then then put
  then loop ;

\ ---- The miner.  Digging (gdlevel.fs's dig begins it, dug ends it): 16 of its moves, stopped if a pursuer comes into
\ the tile or above it.
: dig-step ( -- )
  1 dig-t +!
  dig-o @ dup 1- lv + c@ swap lv + c@ or 7 and if dig-o @ 0 dig-o ! dirty 0 st ! exit then
  dig-t @ 3 and 0= if dig-o @ dirty then
  dig-t @ 16 < if exit then  'dug @ execute ;
: near? ( -- f ) px @ 4 + 15 and 9 <  py @ 4 + 15 and 9 < and ;
: mmoved ( -- )  \ its tile (the pursuers' answers that depended on it marked), gold, a pursuer met, the way out
  tile@  st @ 1 =
  gy @ ry @ <> if -1 marks else go @ mo @ <> over rf @ <> or if gy @ marks then then
  rf !  gx @ rx !  gy @ ry !  go @ mo !
  go @ kind@ 5 = near? and if 0 go @ kind! go @ dirty 10 points 2 sound 'found @ execute then
  go @ hits? if caught then
  gold-left @ 0= gy @ 0= and yc 0= and mode @ 0= and if 2 mode ! 120 mtimer ! 100 points 128 sound then ;
: mmove ( act -- )
  0 get tile@
  st @ 2 = if drop dig-step put exit then
  st @ 1 = if drop pull-x yc 0= if stand? if land then then st @ if 1 py +! then mmoved put exit then
  yc 0= if stand? 0= if drop 1 st ! 4 sound 1 py +! mmoved put exit then then
  case 1 of -1 hstep endof 2 of 1 hstep endof 3 of ustep endof 4 of dstep endof
    5 of -1 'dig @ execute endof 6 of 1 'dig @ execute endof endcase
  mmoved put ;

\ ---- The tick: the miner on its pace (its action), the pursuers on theirs, the holes; or the caught miner's, the
\ finished level's or the start's time (then the next life or level: gdlevel.fs's).  Action: 0 none, 1 left, 2 right,
\ 3 up, 4 down, 5 dig left, 6 dig right, 7 give up.
: tick ( act -- )
  1 now +!
  mode @ if drop mode @ 3 = mode @ 4 = or if exit then
    -1 mtimer +! mtimer @ 0= if 'over @ execute then exit then
  dup 7 = if drop caught exit then
  1 sbud !
  macc @ mpace @ + dup 15 > if 16 - macc ! mmove else macc ! drop then
  mode @ 0= if pursuers then  now @ hnext @ - 0< 0= if 'holes @ execute then ;

\ ---- The code words the files and the screen use (not every tick's: in another code word, as the assembler takes a
\ word's lines in one RAM bank): a text file's next line cut from its buffer (lscan), an art row's digits made bytes
\ (art-row), an actor's sprite bytes (sbytes)
: gd-pad3 [ here negate 40960 + 2047 - 0 max allot ] ;
code gdmore ( -- )
 jmp e_lscan
 jmp e_artrow
 jmp e_sbytes
e_lscan:
 dex
@lp: lda {fpos}
 cmp {flen}
 bne @go
 lda {fpos}+1
 cmp {flen}+1
 beq @no
@go: clc
 lda {fpos}
 adc #<{fbuf}
 sta $62
 lda {fpos}+1
 adc #>{fbuf}
 sta $63
 inc {fpos}
 bne @n1
 inc {fpos}+1
@n1: lda ($62)
 cmp #10
 beq @yes
 cmp #13
 beq @lp
 ldy {lu}
 cpy #80
 bcs @lp
 sta {lbuf},y
 inc {lu}
 bra @lp
@yes: lda #255
 sta $22,x
 sta $42,x
 rts
@no: stz $22,x
 stz $42,x
 rts
e_artrow:
 phx
 ldx #0
 ldy #0
@lp: phy
 lda {lbuf},y
 tay
 lda {hx16},y
 ply
 iny
 sta $62
 phy
 lda {lbuf},y
 tay
 lda {hx},y
 ply
 iny
 ora $62
 sta {arow},x
 inx
 cpx #8
 bne @lp
 plx
 rts
e_sbytes:
 lda $22,x
 sta $6c
 asl a
 asl a
 asl a
 sta $62
 asl a
 adc $62
 tay
 lda {actors}+4,y
 cmp #5
 bcc @in
 jmp @off
@in: lda {mode}
 cmp #1
 bne @on
 lda $6c
 bne @on
 lda {mtimer}
 and #8
 bne @on
 jmp @off
@on: lda {actors}+4,y
 cmp #1
 beq @fallj
 cmp #3
 beq @fallj
 cmp #2
 beq @digj
 cmp #4
 beq @climbj
 bra @free
@fallj: jmp @fall
@digj: jmp @dig
@climbj: jmp @climb
@free: clc
 lda {actors},y
 adc #8
 sta $62
 lda {actors}+1,y
 adc #0
 lsr a
 ror $62
 lsr a
 ror $62
 lsr a
 ror $62
 lsr a
 ror $62
 lda $62
 inc a
 stz $63
 asl a
 rol $63
 asl a
 rol $63
 asl a
 rol $63
 asl a
 rol $63
 asl a
 rol $63
 sta $62
 clc
 lda {actors}+2,y
 adc #8
 sta $64
 lda {actors}+3,y
 adc #0
 lsr a
 ror $64
 lsr a
 ror $64
 lsr a
 ror $64
 lsr a
 ror $64
 clc
 lda $64
 adc $62
 sta $62
 lda $63
 adc #0
 sta $63
 clc
 lda $62
 adc #<{fl}
 sta $62
 lda $63
 adc #>{fl}
 sta $63
 lda ($62)
 sta $68
 and #4
 beq @nh
 lda {actors}+2,y
 and #15
 bne @nh
 lda #4
 bra @flk
@nh: lda {actors}+6,y
 and #2
 beq @run
 lda $68
 and #2
 bne @climb
 lda {actors}+2,y
 and #15
 bne @climb
@run: lda {actors}+8,y
 lsr a
 lsr a
 and #3
 phy
 tay
 lda {runs},y
 ply
 bra @fce
@fall: lda #5
 bra @fce
@dig: lda #6
 bra @fce
@climb: lda #3
@flk: sta $66
 lda {actors}+8,y
 lsr a
 lsr a
 and #1
 sta $67
 bra @img
@fce: sta $66
 lda {actors}+6,y
 and #1
 sta $67
@img: lda $6c
 beq @i0
 lda $66
 clc
 adc #7
 sta $66
@i0: lda $66
 asl a
 asl a
 sta {sbuf}
 lda #2
 sta {sbuf}+1
 clc
 lda {actors},y
 adc #96
 sta {sbuf}+2
 lda {actors}+1,y
 adc #0
 sta {sbuf}+3
 lda {actors}+4,y
 cmp #3
 bne @nj
 sec
 lda {actors}+10,y
 sbc {now}
 sta $68
 lda {actors}+11,y
 sbc {now}+1
 bmi @jg
 bne @nj
 lda $68
 cmp #40
 bcs @nj
@jg: lda {now}
 and #2
 bne @jp
 lda {sbuf}+2
 bne @jd
 dec {sbuf}+3
@jd: dec {sbuf}+2
 bra @nj
@jp: inc {sbuf}+2
 bne @nj
 inc {sbuf}+3
@nj: clc
 lda {actors}+2,y
 adc #80
 sta {sbuf}+4
 lda {actors}+3,y
 adc #0
 sta {sbuf}+5
 lda $67
 ora #12
 sta {sbuf}+6
 lda $6c
 beq @p1
 lda {actors}+13,y
 bmi @p2
 ora {actors}+12,y
 beq @p2
 lda #3
 bra @pp
@p2: lda #2
 bra @pp
@p1: lda #1
@pp: ora #80
 sta {sbuf}+7
 lda $6c
 asl a
 asl a
 asl a
 tay
 phx
 ldx #0
 stz $69
@cl: lda {sbuf},x
 cmp {sshown},y
 beq @cs
 sta {sshown},y
 inc $69
@cs: iny
 inx
 cpx #8
 bne @cl
 plx
 lda $69
 beq @same
 lda #1
 bra @ret
@same: lda #0
@ret: sta $22,x
 stz $42,x
 rts
@off: lda $6c
 asl a
 asl a
 asl a
 tay
 lda {sshown},y
 cmp #255
 beq @same
 lda #255
 sta {sshown},y
 lda #2
 bra @ret
end-code
' gdmore 4 + @ constant gdm
: lscan ( -- f )  [ 76 c, gdm 0 + , ] ;
: art-row ( -- )  [ 76 c, gdm 3 + , ] ;
: sbytes ( n -- t )  [ 76 c, gdm 6 + , ] ;
' gdmore ' sbytes in-bank
