\ lend.fs - who has which book, in HyForth and HyBase
\ forth lend.fs 4 Ada     lend book 4 to Ada
\ forth lend.fs 4         book 4 is back
\ forth lend.fs           say who has what
require hydra.fl
lib hybase

: loan ( -- c-addr u ) db< s" loans/" db+ 1 arg db+ db> ;
: book ( -- c-addr u ) db< s" books/" db+ 1 arg db+ db> ;
: times ( -- n ) db< s" books/" db+ 1 arg db+ s" :lent" db+ db>
  db-get dup if evaluate else 2drop 0 then ;
: has ( -- c-addr u )
  db< s" loans/book=" db+ 1 arg db+ s" :who" db+ db> db-get ;

\ The lines to write are made with db< and db> too
create line 128 allot
: keep ( c-addr u -- c-addr2 u ) tuck line swap move line swap ;

: lend-it ( -- )
  db< s" who=" db+ 2 arg db+ db> keep loan 2swap db-put
  times 1+  db< s" lent=" db+ db+n db> keep book 2swap db-put ;
: lend ( -- )
  has dup if type ."  has it" cr else 2drop ['] lend-it db-save then ;

: show ( c-addr u -- )
  2dup 2 db-field type ."  has "
  db< s" books/" db+ 1 db-field db+ s" :title" db+ db> db-get type cr ;

s" library" db-open
argc 3 = [if] lend [then]
argc 2 = [if] loan db-drop [then]
' show s" loans/:book,who" db-each
db-close
