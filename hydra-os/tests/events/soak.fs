\ soak.fs - the test evsoak's: thousands of events, and the stack and the dictionary as they were; keys typed in a burst, none
\ lost; as many timers as there are, over and over
require events.fl
event: go
variable n  variable sum
: down ( source data -- ) 1 n +!  dup sum +!  dup if 1- swap go signal else 2drop then ;
' down 1 go on-event
: pass ( k -- ) 10 0 do dup 1 go signal loop drop run-events ;
unused constant was
: passes 60 0 do 99 pass loop ;  passes
.( signals: ) n @ u. sum @ u. depth . cr

variable late  variable last
: due ( -- ) 1 n +! ;
: sixteen 16 0 do ['] due 100 i 7 * 16 mod 10 * + after drop loop run-events ;
0 n !  : again 5 0 do sixteen loop ;  again
.( timers: ) n @ . depth . cr

: gone ( source data -- ) drop go off-event 1 n +! ;
0 n !  : many 500 0 do ['] gone i 2 + go on-event  0 i 2 + go signal run-events loop ;  many
.( handlers: ) n @ . depth . cr

clear-events
variable keyed  variable check
: k ( source key -- ) nip dup [char] . = if drop stop-events else 1 keyed +! check @ 3 * + check ! then ;
' k keys ev-press on-event
.( type) cr
run-events
.( keys: ) keyed @ . check @ u. depth . cr
bye
