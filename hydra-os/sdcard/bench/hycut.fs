\ hycut.fs - HyBase and the power really cut (docs/04-drivers/hybase.md):
\   /> forth /sd/0/bench/hycut.fs [FILE]        FILE: /sd/0/cut.hdb.  Any key ends it
\ It looks a database over, then changes it, turn after turn, each turn a transaction, and says when each is saved.  Pull
\ the plug at any moment, put it back, and run it again: it must find the last turn that was said to be saved, or the one
\ after it, and all of a turn or none of it.  Money goes from one account to another, so their sum stays; and every fifth
\ turn writes 500 records at once
require double.fl
require facility.fl
require hydra.fl
require random.fl
require shell.fl
lib hybase

200 constant accounts  500 constant rows
create file 64 allot  variable filen
argc 1 > [if] 1 arg [else] s" /sd/0/cut.hdb" [then] dup filen ! file swap move
variable turn  variable bad
: wrong ( c-addr u -- ) ." WRONG: " type cr  1 bad +! ;
: num ( c-addr u -- n ) dup if evaluate else 2drop 0 then ;

\ ---- What's there
variable #n  2variable sum  variable lo  variable hi
: none ( -- ) 0 #n !  0. sum 2! ;
: account ( c-addr u -- ) num s>d sum 2@ d+ sum 2!  1 #n +! ;
: sums? ( -- flag ) #n @ accounts =  sum 2@ accounts 100 um* d= and ;
: row ( c-addr u -- ) num dup lo @ min lo !  hi @ max hi !  1 #n +! ;
: one ( c-addr u -- ) 2drop 1 #n +! ;
: look ( -- )
  0 bad !  s" last/1:turn" db-get num turn !
  none ['] account s" accounts/:money" db-each  sums? 0= if s" the accounts' sum" wrong then
  none ['] account s" accounts/money=:money" db-each  sums? 0= if s" the accounts' sum, by their index" wrong then
  none ['] one s" turns/:n" db-each  #n @ turn @ <> if s" how many turns there are" wrong then
  none 32767 lo ! 0 hi !  ['] row s" rows/:turn" db-each
  turn @ 5 / 5 * dup if
    dup lo @ <> over hi @ <> or #n @ rows <> or if s" the rows aren't all the last fifth turn's" wrong then
  else #n @ if s" there are rows already" wrong then then drop ;

\ ---- A turn
: money ( n -- c-addr u ) db< s" accounts/" db+ db+n s" :money" db+ db> ;
create text 32 allot  variable textn                \ (db-put makes a name of its own where db> has its)
: is ( n c-addr u -- c-addr2 u2 ) db< db+ db+n db> dup textn ! text swap move  text textn @ ;
create who 32 allot
: pay ( n account -- )                              \ n more in it
  dup money db-get num rot + s" money=" is 2>r
  db< s" accounts/" db+ db+n db> who swap 2dup 2>r move  2r> who swap rot drop 2r> db-put ;
: moved ( -- ) 30 random 1+ dup accounts random pay  negate accounts random pay ;
create out 640 allot  variable outn  variable fid
: many ( -- )
  s" rows/:id,turn" db-path w/o open-file throw fid !  0 outn !
  rows 0 do
    db< i db+n 9 db+c turn @ db+n 10 db+c db> out outn @ + swap dup outn +! move
    outn @ 511 > i rows 1- = or if out outn @ fid @ write-file throw 0 outn ! then
  loop  fid @ close-file throw ;
: turned ( -- )
  1 turn +!
  20 random 1+ 0 do moved loop
  turn @ 5 mod 0= if many then
  db< s" turns/" db+ turn @ db+n db> s" what=done" db-put
  s" last/1" turn @ s" turn=" is db-put ;
: turns ( -- )
  begin key? 0= while ." turn " turn @ 1+ . ['] turned db-save ." saved" cr repeat key drop ;

\ ---- The database, made if it isn't there
: made ( -- )
  s" table last id:number turn:number" db-do  s" table turns n:number what:text" db-do
  s" table rows id:number turn:number" db-do  s" index rows turn" db-do
  s" table accounts id:number money:number" db-do  s" index accounts money" db-do
  accounts 0 do db< s" accounts/" db+ i db+n db> s" money=100" db-put loop
  s" last/1" s" turn=0" db-put ;
: start ( -- )
  file filen @ r/o open-file if drop s" hybase -m " else close-file drop s" hybase " then
  db< db+ file filen @ db+ s"  cut" db+ db> sh if ." it can't be opened" cr bye then
  s" cut" db-open  s" last/1:turn" ['] db-get catch if 2drop ['] made db-save ." it's made" cr else 2drop then ;
: go ( -- )
  start look
  bad @ if ." it isn't as it should be: keep the file, and node pc/hybase.js check it" cr
  else ." it's as it should be, after turn " turn @ . cr turns then db-close ;
go bye
