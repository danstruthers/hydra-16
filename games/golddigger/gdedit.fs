\ gdedit.fs - Gold Digger's level editor: a level drawn with the game's own art, its tiles put by their letters in the
\ levels' file or with the mouse, played on the spot, and kept in the player's own file, mylevels.txt.  Loaded by gd.fs,
\ last, in gdplay.fs's place (the gdedit script's ed-main runs it).
decimal

\ ---- The level being made: its letters, as in the file (lt: 16 rows of 28), its name and pace (lname, mpace, ppace)
create lt 448 allot
variable elev      \ its number (nlev + 1: a new one, not in the file yet)
variable changed   \ since it was read or saved
variable have      \ the file is there
variable cx  variable cy  variable dx  variable dy   \ the cursor, and the way it last went
variable pen       \ the tile in hand (its letter)
create kinds  10 c, char . c, char # c, char = c, char ~ c, char H c, char - c, char $ c, char ^ c, char M c, char G c,
: kind# ( c -- i )  \ a letter's place in kinds; one that's no tile's, a cave's
  kinds count 0 do 2dup i + c@ = if 2drop i unloop exit then loop 2drop 0 ;
: erow ( u y -- )  \ a row of the file (lbuf): a short one filled up with cave
  28 * lt + dup 28 [char] . fill  swap 28 min 0 ?do lbuf i + c@ kind# kinds 1+ + c@ over i + c! loop drop ;
: tally ( c -- n ) 0 448 0 do over lt i + c@ = if 1+ then loop nip ;

\ ---- The screen: the level in the game's frame, the tiles and their letters at its right, lines above and below
create etiles  0 , 1 , 3 , 16 , 4 , 5 , 6 , 94 16384 + , 96 4096 + , 103 8192 + ,   \ (each kind's tile and its palette,
: .cell ( n -- )  \ tile n of the 448                                                   \ the last two the sprites' images)
  dup lt + c@ kind# dup 2* etiles + @ swap 1 = if over 28 /mod + 1 and + then  swap 28 /mod 5 + swap 6 + swap 0 vera-tile! ;
: .pens ( -- )  \ the tiles to choose from, the one in hand marked
  10 0 do
    i 2* etiles + @ 36 i 2* 4 + 0 vera-tile!
    kinds 1+ i + c@ dup pen @ = if [ 62 16384 + ] literal else 0 then 35 i 2* 4 + 0 vera-tile!
    dup [char] ~ = if drop [char] L then [ 5 4096 * ] literal or 38 i 2* 4 + 0 vera-tile!
  loop ;
variable said
: say ( c-addr u -- ) 40 0 3 blank  4 tpal ! 3 centre  true said ! ;   \ what's been done, or what's asked
: unsay ( -- ) said @ if 40 0 3 blank false said ! then ;
: tail ( c-addr u -- c-addr2 u2 )  \ a path's last part
  0 over 0 ?do 2 pick i + c@ [char] / = if drop i 1+ then loop adv ;
: .top ( -- )
  40 0 1 blank  5 tpal ! lfile count tail 1 centre
  40 0 2 blank  4 tpal ! s" LEVEL" 6 2 text elev @ 2 12 2 .num  elev @ nlev @ > if s" (NEW)" 15 2 text else s" OF" 15 2 text nlev @ 2 18 2 .num then
  changed @ if s" CHANGED" 27 2 text then ;
: .name ( -- ) 35 0 22 blank  5 tpal ! lname count 22 centre ;
: same? ( c-addr u c-addr2 u2 -- f )
  rot over <> if 2drop drop false exit then
  0 ?do 2dup i + c@ swap i + c@ <> if 2drop false unloop exit then loop 2drop true ;
variable wx
: warn ( c-addr u f -- ) if dup wx @ + 1+ >r wx @ 24 text r> wx ! else 2drop then ;
: way-out? ( -- f )  \ a ladder (an escape ladder or one that's always there) up into the top row
  28 0 do lt i + dup 28 + c@ dup [char] ^ = swap [char] H = or
    swap c@ dup [char] # = swap [char] = = or 0= and if true unloop exit then loop false ;
: .info ( -- )  \ how much is in it, and what would keep it from being played (the checker's rules of form)
  5 tpal ! 40 0 23 blank
  s" GOLD" 4 23 text [char] $ tally 3 9 23 .num  s" GLOOMERS" 14 23 text [char] G tally 2 23 23 .num
  s" PACE" 27 23 text mpace @ 2 32 23 .num ppace @ 2 35 23 .num
  4 tpal ! 40 0 24 blank  1 wx !
  s" NO MINER." [char] M tally 0= warn  s" NO GOLD." [char] $ tally 0= warn
  s" NO WAY OUT." way-out? 0= warn  s" G OVER 6." [char] G tally 6 > warn ;
: .help ( -- ) 5 tpal !
  s" ARROWS MOVE  LETTERS PUT  ESC LEAVE" 26 centre  s" T TRY  U UNDO  S SAVE  N NAME  P PACE" 27 centre
  s" [ ] LEVEL  A ADD  C COPY  D DELETE" 28 centre ;
: screen ( -- )
  sprites-off  0 0 1 vera-addr 0 4096 vera-fill  frame-draw  448 0 do i .cell loop
  .pens .top .name .info .help ;

\ ---- The editor's own art: loose earth shown as half there (tile 16), the cursor and the mouse's pointer (sprites 8 and
\ 9, their images at $08000)
: pointer-dot ( x y -- c ) 2dup > over 11 > or if 2drop 0 exit then  dup 11 = >r over = over 0= or nip r> or if 2 else 1 then ;
: make-art ( -- )
  4992 0 1 vera-addr fbuf 128 vera-read  128 0 do fbuf i + dup c@ i 8 and if 15 else 240 then and swap c! loop
  6144 0 1 vera-addr fbuf 128 vera-write
  32768 0 1 vera-addr  16 0 do  8 0 do
    j 2 < j 13 > or i 0= or i 7 = or if 17 else 0 then vera! loop loop
  16 0 do 8 0 do i 2* j pointer-dot 4 lshift i 2* 1+ j pointer-dot or vera! loop loop ;
create sb 8 allot
: own-sprite ( n image x y palette -- )  8 lshift [ 80 256 * 12 + ] literal or sb 6 + !  sb 4 + !  sb 2 + !
  2* 2* 1024 + sb !  sb vera-sprite! ;
: cursor ( frame -- )  \ it blinks
  48 and 48 = if 8 vera-sprite-off else 8 0 cx @ 16 * 96 + cy @ 16 * 80 + 4 own-sprite then ;

\ ---- Changes, each kept to be undone (ulog: the last 128 tiles changed, its place and what was there; the place's bit 15:
\ it went with the one before).  Places 448 the pace, 449 the name (the last one's: lname0), 450 a name since lost
create ulog 384 allot  variable un  variable more   \ (more: the next goes with the one before)
create lname0 32 allot
: log+ ( old n -- )
  un @ 128 = if ulog 192 + ulog 192 move 64 un ! then
  more @ 32768 and or  ulog un @ 3 * + tuck ! 2 + c!  1 un +!  true more ! true changed ! ;
: put ( c n -- ) 2dup lt + c@ = if 2drop exit then  dup lt + c@ over log+  tuck lt + c! .cell ;
: paces ( -- b ) mpace @ 1- 4 lshift ppace @ 1- or ;
: name-swap ( -- ) lname fbuf 32 move lname0 lname 32 move fbuf lname0 32 move ;
: put-back ( old n -- )
  dup 448 < if tuck lt + c! .cell exit then
  448 = if 16 /mod 1+ mpace ! 1+ ppace ! exit then  drop ;
: undo ( -- )
  un @ 0= if s" NOTHING MORE TO UNDO" say exit then
  begin -1 un +!  ulog un @ 3 * + dup 2 + c@ swap @  dup 32767 and
    dup 449 = if name-swap .name then  rot swap put-back  0< 0= un @ 0= or until
  true changed ! .info ;
: place ( c n -- )  \ a tile put: a miner's the only one, a gloomer's no more than the sixth
  2dup lt + c@ = if 2drop exit then
  over [char] G = if [char] G tally 5 > if 2drop s" SIX GLOOMERS AT MOST" say exit then then
  over [char] M = if 448 0 do lt i + c@ [char] M = if [char] . i put then loop then
  put .info ;
: here# ( -- n ) cy @ 28 * cx @ + ;
: go ( dx dy -- ) 2dup dy ! dx !  cy @ + 0 max 15 min cy !  cx @ + 0 max 27 min cx ! ;
: on ( -- )  \ on the way the cursor last went; from a row's end to the next one's start, as the file is typed
  cx @ 27 = dx @ 1 = and if cy @ 15 < if 0 cx ! 1 cy +! then else dx @ dy @ go then ;
: put-pen ( c -- ) dup pen @ <> if dup pen ! .pens then  false more !  here# place on ;
: rub ( -- )  \ the one before made cave
  here# if here# 1- 28 /mod cy ! cx ! then  1 dx ! 0 dy !  false more !  [char] . here# place ;

\ The frames (/dev/vid/frame: a read waits for the next, then gives the count)
variable ffd  create ib 16 allot
: frame ( -- n ) ffd @ 0= if s" /dev/vid/frame" r/o open-file throw ffd ! then
  ib 16 ffd @ read-file throw ib swap 0. 2swap >number 2drop drop ;

\ ---- What's typed: /dev/cons raw and read without waiting (O_NONBLOCK, 64), so that the cursor blinks and the mouse
\ moves; the arrows and the other named keys (ESC [ ...) as one number each
variable cfd  variable ctl  create tb 16 allot  variable ip  variable il
: typed-byte ( -- c true | false )
  ip @ il @ = if tb 16 cfd @ read-file if drop 0 then il ! 0 ip ! then
  ip @ il @ = if false else tb ip @ + c@ 1 ip +! true then ;
: soon-byte ( -- c true | false ) 4 0 do typed-byte if true unloop exit then frame drop loop false ;
128 constant k-up  129 constant k-down  130 constant k-right  131 constant k-left  134 constant k-prev  135 constant k-next
: typed-key ( -- k | 0 )
  typed-byte 0= if 0 exit then  dup 27 <> if exit then drop
  soon-byte 0= if 27 exit then  dup [char] [ = swap [char] O = or 0= if 0 exit then
  0 begin soon-byte 0= if drop 0 exit then  dup 64 < while  15 and swap 10 * + repeat   \ ( number letter )
  case [char] A of drop k-up endof [char] B of drop k-down endof [char] C of drop k-right endof [char] D of drop k-left endof
    [char] ~ of dup 5 = if drop k-prev else 6 = if k-next else 0 then then endof  2drop 0 0 endcase ;
: lower ( k -- k' ) dup [char] A [char] Z 1+ within if 32 + then ;
: ask ( -- k ) begin frame cursor typed-key ?dup until lower unsay ;   \ (the next key, waited for)

\ ---- The name and the pace
variable first   \ (a letter typed first starts the name again; Backspace first goes on with the one it has)
: edit-name ( -- )
  lname lbuf 32 move  s" THE NAME: ENTER TO KEEP IT, ESC NOT TO" say  true first !
  begin
    .name  [ 95 16384 + ] literal 40 lname c@ - 2/ lname c@ + 22 0 vera-tile!
    begin frame drop typed-key ?dup until
    dup 32 127 within if first @ if 0 lname c! then  lname c@ 31 < if lname c@ 1+ dup lname c! lname + c! else drop then 0 else
      dup 8 = over 127 = or if drop lname c@ 1- 0 max lname c! 0 then then  false first !
    dup 27 = if lbuf lname 32 move then
  dup 27 = over 13 = or swap 10 = or until  unsay
  lname count lbuf count same? 0= if
    un @ 0 ?do ulog i 3 * + dup @ 32767 and 449 = if 450 swap ! else drop then loop
    lbuf lname0 32 move  false more ! 0 449 log+ then  .name .pens .top ;
: edit-pace ( -- )
  s" PACE: < > THE MINER'S, UP DOWN THE G'S" say  false more !  paces 448 log+
  begin .info frame drop begin frame drop typed-key ?dup until
    dup k-left = if -1 mpace +! then  dup k-right = if 1 mpace +! then
    dup k-down = if -1 ppace +! then  dup k-up = if 1 ppace +! then
    mpace @ 1 max 16 min mpace !  ppace @ 1 max 16 min ppace !
  128 132 within 0= until unsay .top ;

\ ---- The file.  A save writes the whole of it again, beside it (FILE.new), the other levels as they are; only once that's
\ all written is the old one deleted and the new one given its name: a card that's full or taken out costs nothing
create names 84 allot  variable nl
: file$ ( -- c-addr u ) names nl @ ;
: new$ ( -- c-addr u ) names nl @ 4 + ;
: set-names ( -- ) lfile count path dup nl ! names swap move  s" .new" names nl @ + swap move ;
: there? ( c-addr u -- f ) r/o open-file if drop false else close-file drop true then ;
variable wfid  variable wn  variable upto  variable rows-done
: out ( c-addr u -- ) wfid @ write-file throw ;
create lf 10 c,
: line-out ( c-addr u -- ) out lf 1 out ;
: num-out ( n -- ) 0 <# #s #> out ;
: head-out ( c-addr u -- )  \ a level's first line, its number the next
  s" level " out  1 wn +! wn @ num-out  s"  " out  line-out ;
: refill ( -- f ) flen @ fbase +!  fbuf 512 lfid @ read-file throw dup flen ! 0 fpos ! 0<> ;
: rest-out ( -- )  \ the old file's bytes from here to upto
  begin upto @ fhere - while
    flen @ fpos @ = if refill 0= if fhere upto ! then then
    flen @ fpos @ -  upto @ fhere -  2dup u< if drop else nip then
    fbuf fpos @ + over out  fpos +! repeat
  fpos @ if fbuf fpos @ + 1- c@ 10 <> if lf 1 out then then ;   \ (its last line with no end: given one)
: level-out ( n -- )  \ another level of the file, as it is but for its number
  dup lseek  2* lpos + @ upto !  lbuf lu @ 6 adv num drop skip head-out  rest-out  lclose ;
: rows-out ( -- )
  rows-done @ if exit then  true rows-done !
  s" pace " out mpace @ num-out s"  " out ppace @ num-out s" " line-out
  16 0 do lt i 28 * + 28 line-out loop  s" " line-out ;
variable note
: notes-out ( -- )  \ the level's notes (the lines from a ;), and its rows where they were
  10 begin fhere upto @ u< while  fpos @ flen @ = if refill 0= if drop rows-out exit then then
    fbuf fpos @ + c@ 1 fpos +!  swap 10 = if dup [char] ; = note !  dup 32 > note @ 0= and if rows-out then then
    note @ if dup lbuf c! lbuf 1 out then
  repeat 10 <> note @ and if lf 1 out then rows-out ;
: this-out ( -- )  \ the level being made
  lname count head-out  false rows-done !
  elev @ nlev @ > if rows-out else elev @ lseek elev @ 2* lpos + @ upto ! notes-out lclose then ;
: all-out ( without -- )  \ the whole file written (without: leaving out the level being made)
  new$ w/o bin create-file throw wfid !  0 wn !
  have @ if lopen lpos @ upto ! rest-out lclose
    else s" ; Gold Digger's levels, made with gdedit; golddigger FILE plays them" line-out s" " line-out then
  nlev @ 1+ 1 ?do i elev @ = if dup 0= if this-out then else i level-out then loop
  0= elev @ nlev @ > and if this-out then
  wfid @ 0 wfid ! close-file throw ;
: store ( without -- f )  \ true: it's in the file
  ['] all-out catch ?dup if 2drop
    wfid @ ?dup if close-file drop 0 wfid ! then  lfid @ ?dup if close-file drop 0 lfid ! then  new$ delete-file drop
    s" NOT SAVED: THE CARD'S FULL OR READ-ONLY" say false exit then
  have @ if file$ delete-file if new$ delete-file drop s" NOT SAVED: THE OLD FILE CAN'T BE CHANGED" say false exit then then
  new$ file$ rename-file if s" SAVED, BUT AS A FILE NAMED ...NEW" say else s" SAVED" say then
  true have !  count-levels  false changed !  true ;
: save ( -- f ) false store .top ;

\ ---- Going from a level to another
: fresh ( -- ) lt 448 [char] . fill  12 mpace ! 6 ppace !  s" MY LEVEL" dup lname c! lname 1+ swap move ;
: start-edit ( n -- ) elev !  0 un !  0 cx ! 0 cy ! 1 dx ! 0 dy !  screen ;
: open-level ( n -- )
  false changed !  nlev @ 1+ min 1 max  dup nlev @ > if fresh else dup read-level then  start-edit ;
: settled ( -- f )  \ the level saved, or its changes given up; false: stay
  changed @ 0= if true exit then
  s" CHANGED: S SAVE, D DROP IT, ESC STAY" say
  ask case [char] s of save endof [char] d of true endof false swap endcase ;
: to-level ( n -- ) dup 1 nlev @ 1+ within if settled if open-level exit then else s" NO MORE LEVELS" say then drop ;
: room? ( -- f ) nlev @ 99 < dup 0= if s" 99 LEVELS AT MOST" say then ;
: add ( -- ) room? if settled if nlev @ 1+ open-level s" A NEW LEVEL" say then then ;
: copy ( -- ) room? if settled if nlev @ 1+ start-edit true changed ! .top s" A COPY, AS A NEW LEVEL" say then then ;
: delete ( -- )
  s" DELETE THIS LEVEL?  Y OR N" say  ask [char] y <> if exit then
  elev @ nlev @ > 0= if true store 0= if exit then then
  elev @ nlev @ min open-level s" DELETED" say ;

\ ---- The level tried: played from the letters, as the game plays it, again each time the miner's caught, till it's done or
\ Esc.  The sound if its words are there (snds: snd-open, sound-pass, snd-close)
: silence ( -- ) 0 sfx ! ;
: or-silence ( c-addr -- ) find 0= if drop ['] silence then , ;
create snds  bl word snd-open or-silence  bl word sound-pass or-silence  bl word snd-close or-silence
variable tried
: to-rules ( -- ) no-level  16 0 do lt i 28 * + lbuf 28 move  28 i lrow loop  begin-level ;
: try-over ( -- ) mode @ case 1 of to-rules endof 2 of true tried ! endof 5 of tables 0 mode ! endof endcase ;
variable kf  create kb 16 allot
: held-keys ( -- c-addr u )
  kf @ 0= if kb 0 exit then  0. kf @ reposition-file drop  kb 16 kf @ read-file if drop 0 then  kb 1+ swap 1- 0 max ;
variable quit-try
: act ( c -- act ) case k-left of 1 endof k-right of 2 endof k-up of 3 endof k-down of 4 endof [char] z of 5 endof
  [char] x of 6 endof [char] r of 7 endof 27 of true quit-try ! 0 endof 0 swap endcase ;
: acting ( -- act ) 0 held-keys 0 ?do dup i + c@ act ?dup if rot drop swap then loop drop ;
: try-screen ( -- ) 0 0 1 vera-addr 0 4096 vera-fill  frame-draw draw-all -1 shown ! status  sprites-off ;
variable before
: try-loop ( -- )
  frame before !  try-screen
  begin
    frame dup before @ - 1 max 4 min swap before !
    acting over 0 ?do mode @ if tables-tick then dup tick loop drop
    redraw @ if try-screen then
    1 = if draw-tiles draw-sprites status [ snds 2 + ] literal @ execute then
  typed-key 27 = quit-try @ or tried @ or until ;
: try ( -- )
  [char] M tally 0= if s" IT NEEDS A MINER FIRST (M)" say exit then
  s" /dev/vid/keys" r/o bin open-file if drop 0 then kf !
  8 vera-sprite-off 9 vera-sprite-off
  ['] try-over 'over !  0 now ! 0 sfx ! 0 score ! 0 macc ! 5 lives ! elev @ level !  frame seed !
  false tried ! false quit-try !  snds @ execute  to-rules try-loop  [ snds 4 + ] literal @ execute
  begin 27 held-keys 0 ?do dup i + c@ 27 = if nip 0 swap then loop drop 0= while frame drop repeat   \ (Esc let go)
  kf @ ?dup if close-file drop 0 kf ! then  begin typed-key 0= until
  screen  tried @ if s" DONE: IT CAN BE WON" say then ;

\ ---- The mouse, if there is one: the left button puts the tile in hand (held down, a line of them) or takes one from
\ those at the right, the right button makes cave
variable mfd  create mb 50 allot  variable mx  variable my  variable buttons  variable was  variable at#
: mouse? ( -- f )  \ a change read
  mfd @ 0= if false exit then  mb 49 mfd @ read-file 0= swap 49 = and dup if
    mb 1+ 48 num mx ! num my ! num buttons ! 2drop then ;
: spot ( -- n | -1 )  \ the level's tile under it
  mx @ 96 - dup 448 u< 0= if drop -1 exit then  my @ 80 - dup 256 u< 0= if 2drop -1 exit then
  4 rshift 28 * swap 4 rshift + ;
: pick-pen ( -- )
  mx @ 560 < if exit then  my @ 64 - dup 320 u< if 5 rshift kinds 1+ + c@ pen ! .pens else drop then ;
: mouse ( -- )
  begin mouse? while
    mx @ 320 <> my @ 240 <> or if 9 1 mx @ my @ 5 own-sprite then   \ (shown once it's moved)
    buttons @ 5 and if
      was @ 5 and 0= if false more ! -1 at# ! unsay  buttons @ 1 and if pick-pen then then
      spot dup 0< over at# @ = or if drop else
        dup at# !  dup 28 /mod cy ! cx !  buttons @ 4 and if [char] . else pen @ then swap place .top then
    then  buttons @ was !
  repeat ;

\ ---- The keys, and the editor itself
: tile-of ( k -- c | 0 )  \ a key's tile
  case [char] l of [char] ~ endof [char] h of [char] H endof [char] m of [char] M endof [char] g of [char] G endof
    dup kind# if dup else dup [char] . = if dup else 0 then then swap endcase ;
variable leaving
: do-key ( k -- )
  unsay lower  dup tile-of ?dup if nip put-pen .top exit then
  case
    k-left of -1 0 go endof  k-right of 1 0 go endof  k-up of 0 -1 go endof  k-down of 0 1 go endof
    13 of 0 cx ! 0 1 go 1 dx ! 0 dy ! endof
    bl of pen @ put-pen .top endof  8 of rub .top endof  127 of rub .top endof
    [char] u of undo .top endof  [char] t of try endof  [char] s of save drop endof
    [char] n of edit-name endof  [char] p of edit-pace endof
    [char] [ of elev @ 1- to-level endof  [char] ] of elev @ 1+ to-level endof
    k-prev of elev @ 1- to-level endof  k-next of elev @ 1+ to-level endof
    [char] a of add endof  [char] c of copy endof  [char] d of delete endof
    27 of settled leaving ! endof
  endcase ;
: edit ( n -- )
  false vera-claim vera-setup art-load make-font make-art  true said !  [char] # pen !
  ['] erow 'row !  open-level  false leaving !
  begin frame cursor mouse  begin leaving @ 0= if typed-key else 0 then ?dup while do-key repeat  leaving @ until ;

\ ---- The start: gdedit [FILE] [LEVEL].  The file looked over first: one that isn't a levels' file is left alone
variable rows
: sound-file? ( -- f )  \ every level in the file with its 16 rows, and nothing else there (said, if not)
  0 nlev !  -1 rows !  lopen
  begin lline while
    lu @ 0= lbuf c@ [char] ; = or s" pace" word? or 0= if
      s" level " word? if rows @ dup 0< swap 16 = or 0= if lclose false exit then  0 rows ! 1 nlev +!
      else rows @ 0< if lclose false exit then 1 rows +! then
    then repeat lclose  rows @ dup 0< swap 16 = or ;
: .file ( -- ) lfile count type ." : " ;
: mine? ( -- f )  \ the levels' file one of the player's, whole or not there yet (said, if not)
  lfile count tail s" levels.txt" same? if
    .file ." the game's own levels; yours go in another file (mylevels.txt)" cr false exit then
  set-names  file$ there? 0= if new$ there? if new$ file$ rename-file drop then then   \ (a save that was cut short)
  file$ there? dup have ! 0= if 0 nlev ! true exit then
  sound-file? 0= if
    .file nlev @ if ." its level " nlev @ . ." hasn't 16 rows" else ." not a file of levels" then cr false exit then
  nlev @ 99 > if .file ." more than 99 levels" cr false exit then
  count-levels true ;
: ed-open ( -- )
  s" /dev/consctl" w/o open-file throw dup ctl ! s" rawon" rot write-file drop
  s" /dev/cons" r/o 64 or open-file throw cfd !
  s" /dev/vid/mouse" r/o 64 or open-file if drop 0 then mfd ! ;
: ed-close ( -- )
  [ snds 4 + ] literal @ execute  vera-release
  cfd @ ?dup if close-file drop then  ctl @ ?dup if close-file drop then  mfd @ ?dup if close-file drop then
  ffd @ ?dup if close-file drop then ;
: ed-run ( n -- ) ed-open edit ;
: ed-main ( -- )
  s" mylevels.txt" gd-levels  gd-argv drop  mine? 0= if drop exit then
  s" /dev/vid/frame" there? 0= if drop ." gdedit: it needs the Vera X's screen" cr exit then
  ['] ed-run catch ed-close throw
  .file nlev @ . ." level" nlev @ 1 <> if ." s" then cr ;
