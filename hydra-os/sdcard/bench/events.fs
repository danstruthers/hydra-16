\ events.fs - HyForth's side of the events' benchmarks (events.hl, hylang's, says what each is; events.bas is BASIC's).
\ forth events.fs [name...]: each of them (all, if none's named), a line for each,
\   ev forth NAME COUNT TICKS
\ how many events it gave, and the ticks they took (200 a second).

require hydra.fl                                  \ sys-ticks, argc, arg
decimal
variable t0
sys-ticks t0 !  require events.fl  sys-ticks t0 @ - constant loaded

: s= ( a1 u1 a2 u2 -- f )
  rot over <> if 2drop drop false exit then
  0 ?do over i + c@ over i + c@ <> if 2drop unloop false exit then loop 2drop true ;
: chosen? ( c-addr u -- f )
  argc 2 < if 2drop true exit then
  argc 1 ?do 2dup i arg s= if 2drop unloop true exit then loop 2drop false ;
: say ( n ticks c-addr u -- ) ." ev forth " type space swap u. u. cr ;
\ before: what's to be there first; xt ( n -- ), timed
: bench ( n before xt c-addr u -- )
  2dup chosen? 0= if 2drop 2drop drop clear-events exit then
  2>r >r execute 1 r@ execute r>                  \ ( n xt )
  sys-ticks t0 ! over swap execute sys-ticks t0 @ -  2r> say clear-events ;

event: x
1 constant a
: nop ( source data -- ) 2drop ;
: none ;
: on-a ['] nop a x on-event ;
: rounds ( n -- ) 0 ?do i a x signal run-events loop ;
: bursts ( n -- ) 20 / 0 ?do 20 0 do i a x signal loop run-events loop ;
: fanned 8 0 do on-a loop ;
: widely 23 0 do ['] nop i 10 + x on-event loop on-a ;
: next ( source data -- ) dup 1 > if 1- swap x signal else 2drop then ;
: chained ['] next a x on-event ;
: chains ( n -- ) a x signal run-events ;
: timers ( n -- ) 8 / 0 ?do 8 0 do ['] none 0 after drop loop run-events loop ;
: pend on-a 8 0 do ['] none 60000 i + after drop loop ;
: rounds0 ( n -- ) 0 ?do i a x signal 0 run-events-for loop ;
: waits ( n -- ) 0 ?do i a x signal true a x await-event 2drop loop ;

s" load" chosen? [if] 1 loaded s" load" say [then]
2000 ' on-a ' rounds s" round" bench
4000 ' on-a ' bursts s" burst" bench
4000 ' none ' bursts s" unasked" bench
500 ' fanned ' rounds s" fan" bench
2000 ' widely ' rounds s" wide" bench
2000 ' chained ' chains s" chain" bench
1600 ' none ' timers s" timed" bench
2000 ' pend ' rounds0 s" pending" bench
2000 ' none ' waits s" waits" bench
.( ev forth done) cr
