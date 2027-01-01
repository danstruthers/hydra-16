\ gdscores.fs - Gold Digger's ten best: the table, its file on the card, a game's score entered, the table shown.
\ Loaded by gd.fs, after gdsound.fs.
\   Each levels' file has a table of its own beside it, named from it (levels.txt: levels.hi), so a player's own levels
\ never mix with the game's.  It's text: a line a score, "ABC 12340 8 1" (the initials, the score, the level reached and
\ the level begun at); lines starting ; are notes.  Lines that can't be read are passed over and the rest put in order,
\ so a damaged or hand-edited file does no harm.  It's written as levels.hn, then the old one is removed and the new one
\ takes its name: if the power goes, one of them is whole (levels.hn is read when there's no levels.hi).
decimal

\ ---- The table: 8 bytes a score, best first: the initials, the level reached, the level begun at, 0, the score in tens
create hs 80 allot  variable hn  variable hnew   \ (hn: how many; hnew: the one just made, -1 none)
variable hbad   \ (the table can't be written: said under it)
create hini 4 allot
variable begun   \ (the level the game was begun at: new-game's)
: hr ( i -- a ) 8 * hs + ;
: hplace ( score -- i )  \ where a score goes: after those as good or better (10: off the table)
  hn @ 0 ?do dup i hr 6 + @ u> if drop i unloop exit then loop drop hn @ ;
: hput ( from level score -- i )  \ a score put in the table, its initials from hini, and where (10: not good enough)
  dup hplace dup 9 > if nip nip nip exit then  >r
  r@ hr dup 8 + 72 r@ 8 * - move   \ (those below it down a place, the last off)
  r@ hr 6 + !  r@ hr 3 + c!  r@ hr 4 + c!  0 r@ hr 5 + c!  hini r@ hr 3 move
  hn @ 1+ 10 min hn !  r> ;
: ini-c ( c -- c' )  \ an initial: a letter (made a capital) or a digit; anything else -
  dup [char] a [char] z 1+ within if 32 - then
  dup [char] A [char] Z 1+ within over [char] 0 [char] 9 1+ within or 0= if drop [char] - then ;

\ ---- Its file
create hname 56 allot
: stem ( -- u )  \ the levels' file's name without its ending; whole if it has none, or one like the table's own (.h)
  lfile c@ dup begin dup while 1-  lfile 1+ over + dup c@  dup [char] / = if 2drop drop exit then
    [char] . = if 1+ c@ [char] h = if drop else nip then exit then  drop repeat drop ;
: hfile ( c -- c-addr u )  \ its name: the levels' file's with .h and c for its ending (i the table, n one being written)
  stem >r  lfile 1+ hname r@ move  hname r@ +  [char] . over c!  [char] h over 1+ c!  2 + c!  hname r> 3 + ;
: hpath ( c -- c-addr u ) hfile path ;
: hline ( -- )  \ a line of the file (lbuf, lu) put in the table, if it's a score
  lu @ 7 < if exit then  lbuf c@ [char] ; = if exit then
  3 0 do lbuf i + c@ ini-c hini i + c! loop
  lbuf lu @ 3 adv skip 0. 2swap >number 2swap   \ ( a u d: the score )
  dup 9 u> if 2drop 2drop exit then  10 um/mod nip ?dup 0= if 2drop exit then  >r   \ (in tens; too big or none: passed over)
  num 1 max 99 min >r  num 1 max 99 min nip nip  r> r> hput drop ;   \ (the level begun at, the level, the score)
: hload ( c-addr u -- ) fopen begin lline while hline repeat lclose ;
: hs-read ( -- )  \ the levels' file's table read (no file: none yet).  Again whenever lfile names another
  0 hn !  -1 hnew !  0 hbad !
  [char] i hfile ['] hload catch if 2drop  [char] n hfile ['] hload catch if 2drop then then ;
: +f ( c-addr u -- ) fbuf fpos @ + swap dup fpos +! move ;
: +n ( n -- ) 0 <# #s bl hold #> +f ;
: +lf ( -- ) 10 hini 3 + c! hini 3 + 1 +f ;
: hwrite ( -- )  \ the table made (in fbuf) and written as the new file
  0 fpos !  s" ; Gold Digger: initials, score, level reached, level begun at" +f +lf
  hn @ 0 ?do i hr  dup 3 +f  dup 6 + @ 0 <# [char] 0 hold #s bl hold #> +f  dup 3 + c@ +n  4 + c@ +n  +lf loop
  [char] n hpath w/o bin create-file throw >r  fbuf fpos @ r@ write-file  r> close-file  or throw ;
: hs-write ( -- )  \ the table written; it can't be: kept till the game's left, and that said (hbad)
  ['] hwrite catch if [char] n hpath delete-file drop  true hbad ! exit then
  [char] i hpath delete-file drop  [char] n hpath [char] i hfile rename-file 0<> hbad ! ;

\ ---- The table shown: the place, the initials, the score, the level reached (3-8: begun at level 3), the new one gold
: hs-row ( i -- )
  dup hnew @ = if 4 else 5 then tpal !  dup 9 + swap   \ ( y i )
  dup 1+ 2 8 4 pick .num  hr  dup 3 13 4 pick text
  dup 6 + @ 5 18 4 pick .num  s" 0" 23 4 pick text
  dup 3 + c@ 2 29 4 pick .num  4 + c@ dup 1 > if 2 26 3 pick .num  s" -" 28 3 pick text else drop then drop ;
: bare ( -- ) 0 0 1 vera-addr 0 4096 vera-fill  frame-draw  sprites-off ;   \ (the screen with only the frame)
: hs-screen ( -- )
  bare  4 tpal ! s" THE TEN BEST" 5 centre  5 tpal ! s" SCORE" 18 7 text  s" LEVEL" 26 7 text
  hn @ 0 ?do i hs-row loop  hn @ 0= if s" NO SCORES YET" 12 centre then
  hbad @ if 5 tpal ! s" NOT SAVED: THE CARD CAN'T BE WRITTEN" 26 centre then ;
: hs-show ( -- )
  hs-screen  4 tpal ! s" SPACE TO GO ON" 24 centre  let-go
  begin wait1 newkey dup 32 = over 13 = or swap 27 = or until let-go ;
\ A new score's initials typed, in its place in the table: letters and digits, Backspace; Enter (or Esc) ends them
: initials ( i -- )
  s" YOUR INITIALS, THEN ENTER" 23 4 tpal ! centre  let-go  0   \ ( i n )
  begin
    wait1 newkey  dup 13 = over 27 = or if drop 2drop exit then
    ?dup if
      dup 127 = over 8 = or if drop 1- 0 max [char] - 2 pick hr 2 pick + c!
      else ini-c  over 2 > over [char] - = or if drop else 2 pick hr 2 pick + c! 1+ then then
      over hs-row
    then
  again ;
: hs-enter ( -- )  \ a game over: its score, if it's one of the ten best, entered and the table written and shown
  score @ 0= safe @ or if exit then  hini 3 [char] - fill
  begun @ level @ score @ hput dup 9 > if drop exit then
  dup hnew !  hs-screen initials  hs-write hs-show  -1 hnew ! ;
