\ ready.fs - the test evready: a file's ev-ready.  Several commands' output at once, a timer meanwhile; await-event for one,
\ with a limit, with data, at the end; two handlers for one file; one taken away; more than one read's worth
require events.fl
require shell.fl
: ended ( file task -- ) swap close-file drop wait ;

\ One command's output, by its handler, and a timer while it's quiet
variable f  variable t  variable ticks
: more ( file n -- ) nip dup 0= if drop f @ t @ ended ." end" stop-events else ." <" ev-buf swap type ." >" then ;
s" echo one; sleep 1; echo two" sh-open f ! t !
' more f @ ev-ready on-event
: tk 1 ticks +! ; ' tk 100 every drop
run-events cr .( timer: ) ticks @ 8 > . depth . cr
clear-events

\ await-event: nothing in time, then what's come, then the end
s" sleep 1; echo late" sh-open constant g constant h
.( 200 ms: ) 200 g ev-ready await-event . . cr
.( then: ) true g ev-ready await-event . ev-buf swap type
.( and: ) true g ev-ready await-event . . cr
g h ended

\ Three at once: every byte of each, whatever their order
variable open  3 open !
create sums 3 cells allot  sums 3 cells erase
create files 3 cells allot  create tasks 3 cells allot
: which ( file -- i ) 3 0 do dup files i cells + @ = if drop i unloop exit then loop drop 0 ;
: add ( file n -- ) swap which swap  dup 0= if drop cells dup files + @ swap tasks + @ ended -1 open +! open @ 0= if stop-events then
  else swap cells sums + swap ev-buf + ev-buf ?do i c@ over +! loop drop then ;
: job ( c-addr u i -- ) >r sh-open dup files r@ cells + ! ['] add swap ev-ready on-event tasks r> cells + ! ;
s" for (i in 1 2 3) {echo aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa; sleep 1}" 0 job
s" cat text" 1 job
s" sleep 1; echo b" 2 job
run-events .( sums: ) sums @ u. sums cell+ @ u. sums 2 cells + @ u. depth . cr
clear-events

\ Two handlers of one file, and one taken off
: a1 ." a" 2drop ;  : a2 ." b" 2drop ;
s" echo x; sleep 2; echo y" sh-open constant p constant q
' a1 p ev-ready on-event  ' a2 p ev-ready on-event
1500 run-events-for
p ev-ready off-event  1500 run-events-for .( : both once, then neither) cr
p q ended
.( ready: done, ) depth . cr
bye
