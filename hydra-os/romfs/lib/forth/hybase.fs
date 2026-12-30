\ hybase.fs - HyBase's databases (/db, the driver hybase; docs/04-drivers/hybase.md): lib hybase.  A name here is one of the
\ database's own: students/ann, students/ann:grade, students/grade=90..:name,grade; or a link as it's read: ../students/ann.
\ A failure THROWs; what a transaction did is undone by one.
\   s" school" db-open                      the database /db/school from now on (or a path: /n/x); db-close
\   s" students/ann:grade" db-get type      its answer's first line ("": none), till the next
\   ' xt s" students/:name,grade" db-each   xt ( i*x c-addr u -- j*x ) for each line; it can ask too (and nest)
\   2 db-field                              a line's second column: they've a tab between them
\   s" students/ann" s" grade=97" db-put    that column changed, or the record made (more: a new line between them)
\   s" students/ann" db-drop                it's removed
\   ' xt db-save                            all that xt does is saved together, or none of it
\   s" index students grade" db-do          a line to its ctl
\   db< s" students/" db+ key db+key s" :grade" db+ db>     a name made, a key as it's written in one; 5 db+n a number
\   s" log" db-path r/o open-file           the file a name is

require string.fl

640 constant db-max                               \ A line's length at most
create db-buf 128 allot  variable db-n            \ A name being made
create db-out db-max allot                        \ db-get's
create db-root 128 allot  variable db-rn          \ The database's folder
variable db-fid                                   \ its ask (0: none's open)
variable db-at  0 db-at !                         \ db-each's: where its own are (the one round it, its file, its xt,
create db-lf 10 c,                                \   what's left of what was read; and that)

: db< ( -- ) 0 db-n ! ;
: db> ( -- c-addr u ) db-buf db-n @ ;
: db+ ( c-addr u -- ) dup db-n @ + 127 > if -18 throw then  tuck db-buf db-n @ + swap move  db-n +! ;
: db+c ( char -- ) db-n @ 126 > if -18 throw then  db-buf db-n @ + c!  1 db-n +! ;
: db+n ( n -- ) base @ >r decimal dup abs 0 <# #s rot sign #> db+ r> base ! ;
: db-odd? ( char -- flag )
  dup 32 <  swap s" %/=:,*." over + swap do i c@ over = if nip true swap then loop drop ;
: db+key ( c-addr u -- )                          \ What a name can't have: % and two hex digits
  over + swap ?do i c@ dup db-odd? if
    [char] % db+c  base @ >r hex 0 <# # # #> db+ r> base ! else db+c then loop ;

: db-here ( c-addr u -- c-addr2 u2 )              \ (A link's is from a table: from here, without its ../)
  begin 2dup 3 min s" ../" compare 0= while 3 /string repeat ;
: db-path ( c-addr u -- c-addr2 u2 )              \ (c-addr u may be db>'s)
  db-here  pad swap 2dup 2>r move  db< db-root db-rn @ db+ s" /" db+ 2r> db+ db> ;
: db-ask ( -- fid ) s" ask" db-path r/w open-file throw ;
: db-close ( -- ) db-fid @ ?dup if close-file drop then  0 db-fid ! ;
: db-to ( c-addr u -- ) dup db-rn ! db-root swap move ;
: db-there? ( -- flag ) db-root db-rn @ r/o open-file if drop false else close-file drop true then ;
: db-open ( c-addr u -- )
  db-close  over c@ [char] / = if db-to else
    db< s" /db/" db+ 2dup db+ db> db-to  db-there? if 2drop else db< s" #h/" db+ db+ db> db-to then then
  db-ask db-fid ! ;

: db-get ( c-addr u -- c-addr2 u2 )
  db-fid @ write-file throw  db-out dup db-max 2 - db-fid @ read-line throw drop ;
: db-left ( -- c-addr u ) db-at @ 3 cells + dup @ swap cell+ @ ;
: db-left! ( c-addr u -- ) db-at @ 3 cells + tuck cell+ ! ! ;
: db-more ( -- flag )                             \ 512 bytes more after what's left (read-line would go back, and
  db-left dup db-max > if -18 throw then          \   have the driver make them again for each line)
  db-at @ 5 cells + swap 2dup 2>r move  2r> 2dup + 512 db-at @ cell+ @ read-file throw
  dup >r + db-left!  r> 0<> ;
: db-line ( -- c-addr u true | false )
  begin db-left 2dup db-lf 1 search if over 1+ over 1- db-left!  drop nip over - true exit then
    2drop 2drop  db-more 0= until
  db-left dup if over 0 db-left! true else nip then ;
: db-rows ( i*x -- j*x ) begin db-line while db-at @ 2 cells + @ execute repeat ;
: db-each ( i*x xt c-addr u -- j*x )              \ (A file of its own, and room at here while it runs)
  db-ask >r  r@ write-file ?dup if r> close-file drop throw then
  here db-at @ , r> , swap , db-at !  0 , 0 ,  db-max 512 + allot
  ['] db-rows catch
  db-at @ dup cell+ @ close-file drop  dup @ db-at !  here - allot  throw ;
: db-tab ( c-addr u -- c-addr u2 )                \ Up to its first tab
  2dup begin dup if over c@ 9 <> else false then while 1 /string repeat nip - ;
: db-field ( c-addr u n -- c-addr2 u2 ) 1 ?do 2dup db-tab nip 1+ over min /string loop db-tab ;

: db-write ( c-addr u fid -- ) dup >r write-file r> close-file swap throw throw ;
: db-put ( name text -- )
  2swap db-path 2dup w/o open-file if drop w/o create-file throw else nip nip then db-write ;
: db-do ( c-addr u -- ) s" ctl" db-path w/o open-file throw db-write ;
: db-drop ( c-addr u -- ) db-path delete-file throw ;

: db-in ( i*x xt -- j*x ) execute s" save" db-do ;
: db-save ( i*x xt -- j*x )
  s" new" db-path r/o open-file throw >r  db-out 10 r@ read-line throw 2drop          \ Its number: 4 digits
  db-fid @ >r  db-rn @ >r
  s" /" db-root db-rn @ + swap move  db-out db-root db-rn @ + 1+ 4 move  5 db-rn +!
  db-ask db-fid !  ['] db-in catch
  db-fid @ close-file drop  r> db-rn !  r> db-fid !  r> close-file drop  throw ;
