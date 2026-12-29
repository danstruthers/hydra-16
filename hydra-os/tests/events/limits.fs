\ limits.fs - the test evlimits': one more than there's room for, of each table; refused, and what was there as it was
require events.fl
event: e
variable n  : h 2drop 1 n +! ;  : tk 1 n +! ;
: fill-h ( -- k ) 0 begin ['] h 1 e ['] on-event catch 0= while 1+ repeat 2drop drop ;
fill-h .( handlers: ) . depth .  0 1 e signal run-events n @ . cr
1 e off-event  ' h 1 e on-event  0 n !
: fill-q ( -- k ) 0 begin 0 1 e ['] signal catch 0= while 1+ repeat 2drop drop ;
fill-q .( signals: ) dup .  run-events n @ = . depth . cr
clear-events 0 n !
: fill-t ( -- k ) 0 begin ['] tk 10 ['] after catch 0= while drop 1+ repeat 2drop ;
fill-t .( timers: ) dup .  run-events n @ = . depth . cr
clear-events
\ Errors in a handler: the run's; or its source's ev-error, if that's asked for; and the rest goes on
: bad 2drop -99 throw ;  : caught ( source code -- ) ." caught " . . ;
' bad 3 e on-event  0 3 e signal  ' run-events catch .( error: ) . depth . cr
' caught 3 ev-error on-event  ' h 1 e on-event  0 n !
0 3 e signal 0 1 e signal run-events n @ . depth . cr
\ A run in a handler, 3 deep, and what's signalled inside
variable deep
: inner 2drop 1 deep +! deep @ 3 < if 0 5 e signal run-events then deep @ . ;
clear-events ' inner 5 e on-event  0 5 e signal run-events depth . cr
bye
