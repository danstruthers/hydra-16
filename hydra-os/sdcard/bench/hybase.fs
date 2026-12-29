\ hybase.fs - how fast HyBase is on this Hydra, with this card (docs/04-drivers/hybase.md):
\   /> forth /sd/0/bench/hybase.fs [FOLDER [N]] it makes bench.hdb and bench.txt there (/sd/0), and removes them at its end
\ 5,000 records (or N) are made, asked for and changed: some five minutes on a 2.0A, a quarter of an hour on a 1.8.  Beside each
\ time is the most it should be (docs/design/plans/HYBASE.md, section 13): on a 2.0A, and on a 1.8
require hydra.fl
require facility.fl
require shell.fl
lib hybase

argc 2 > [if] 2 arg evaluate [else] 5000 [then] constant many
create dir 64 allot  variable dirn
: at-dir ( c-addr u -- c-addr2 u2 ) db< dir dirn @ db+ db+ db> ;
argc 1 > [if] 1 arg [else] s" /sd/0" [then] dup dirn ! dir swap move

\ ---- The clocks: ticks of 5 ms for what's short, seconds for what isn't (the ticks come round after 5 minutes)
: secs ( -- n ) time&date 2drop drop drop 60 * + ;
: timed ( xt -- u ) sys-ticks >r execute sys-ticks r> - ;
: long ( xt -- n ) secs >r execute secs r> - 3600 + 3600 mod ;
: most ( a b -- ) swap 9 u.r 7 u.r cr ;
: says ( c-addr u -- ) tuck type 34 swap - spaces ;

\ ---- The records: id, name, town, grade, all in 40 bytes or so
variable t#  variable g#  variable n#
create buf 640 allot  variable bufn  variable fid
: flush ( -- ) buf bufn @ fid @ write-file throw  0 bufn ! ;
: tab ( -- ) 9 db+c ;
: record ( id -- )
  db< db+n tab s" person-" db+ n# @ db+n tab s" a town called " db+ t# @ db+n tab g# @ db+n 10 db+c
  db> buf bufn @ + swap dup bufn +! move  bufn @ 511 > if flush then
  n# @ 2919 + many mod n# !  t# @ 31 + 97 mod t# !  g# @ 37 + 101 mod g# ! ;
: text ( -- )
  s" /bench.txt" at-dir w/o create-file throw fid !  0 bufn !  0 t# ! 0 g# ! 0 n# !
  many 0 do i record loop  flush  fid @ close-file throw ;
: load ( -- )
  s" /bench.txt" at-dir r/o open-file throw fid !  s" people/:id,name,town,grade" db-path w/o open-file throw >r
  begin buf 512 fid @ read-file throw dup while buf swap r@ write-file throw repeat drop
  r> close-file throw  fid @ close-file throw ;

\ ---- What's timed.  Each key is in another page than the last
variable k
: key+ ( -- n ) k @ 1777 + many mod dup k ! ;
: named ( c-addr u -- c-addr2 u2 ) db< s" people/" db+ key+ db+n db+ db> ;
: names ( n -- ) 0 do s" :name" named 2drop loop ;
: gets ( n -- ) 0 do s" :name" named db-get 2drop loop ;
: opens ( n -- )
  0 do s" :name" named db-path r/o open-file throw >r buf 100 r@ read-file throw drop r> close-file throw loop ;
: puts ( n -- ) 0 do s" :name" named s" somebody" db-put loop ;
: grades ( n -- ) 0 do s" :grade" named s" 77" db-put loop ;
: drops ( n -- ) 0 do s" " named db-drop loop ;
: through ( -- )
  s" people/:" db-path r/o open-file throw >r begin buf 512 r@ read-file throw 0= until r> close-file throw ;

: 100names 100 names ;  : 100gets 100 gets ;  : 100opens 100 opens ;
: 50names 50 names ;  : 50puts 50 puts ;  : 50grades 50 grades ;  : 50drops 50 drops ;
\ Each one's ms, less the making of its name
: each-ms ( u n -- ) >r 5 um* r> um/mod nip 8 u.r ."  ms" ;
variable off
: per100 ( c-addr u xt -- ) >r says r> timed off @ 2* - 100 each-ms ;
: per50 ( c-addr u xt -- ) >r says r> timed off @ - 50 each-ms ;
: in-secs ( c-addr u xt -- ) >r says r> long 8 u.r ."  s " ;

: index ( -- ) s" index people town" db-do ;
: table ( -- ) s" table people id:number name:text town:text grade:number" db-do s" index people grade" db-do ;
: shell ( c-addr u -- ) sh drop ;
: made ( -- )
  db< s" rm -f " db+ dir dirn @ db+ s" /bench.hdb" db+ db> shell
  db< s" hybase -m " db+ dir dirn @ db+ s" /bench.hdb" db+ db> sh if ." it can't be made there" cr bye then ;
: done ( -- )
  db-close  s" #h/ctl" w/o open-file throw s" close bench" rot db-write
  s" /bench.hdb" at-dir delete-file drop  s" /bench.txt" at-dir delete-file drop ;
: go ( -- )
  made  s" bench" db-open  table
  ." making the text" cr text
  cr many . ." records" 32 spaces ." most:  2.0A    1.8" cr
  ['] 50names timed off !
  s" all of them loaded" ['] load in-secs 60 240 most
  s" all of them read through" ['] through in-secs 10 40 most
  s" a value, on ask" ['] 100gets per100 15 50 most
  s" a value, opened by its name" ['] 100opens per100 20 60 most
  s" a value changed" ['] 50puts per50 60 300 most
  s" a value changed, with an index" ['] 50grades per50 120 650 most
  s" a record removed" ['] 50drops per50 200 900 most
  s" an index of the towns made" ['] index in-secs 60 240 most
  done ;
go bye
