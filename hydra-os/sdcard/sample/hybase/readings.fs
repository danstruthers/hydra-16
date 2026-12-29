\ readings.fs - a sensor's readings kept, one a second, in HyForth and HyBase.  watch.hl shows them as they come
\   /> hybase -m /sd/0/lab.hdb                                  (a new database; hybase /sd/0/lab.hdb the next time)
\   /> forth /sd/0/sample/hybase/readings.fs 30 &               30 readings, in the background
\   /> hylang /sd/0/sample/hybase/watch.hl
\ A reading's key is its time, so they're in its order, and a time of day is a question:
\   /> cat '/db/lab/readings/time=2026-12-29 09..:'
require events.fl
require random.fl
require hydra.fl
lib hybase

variable value  200 value !                     \ tenths of a degree
variable left
create now 32 allot  create line 32 allot

\ In place of a sensor: put your own word here (the voltage of an I2C converter, a pin's level ...)
: sensor ( -- n ) value @ 11 random + 5 - 150 max 300 min dup value ! ;

: clock ( -- c-addr u ) s" /dev/time" r/o open-file throw >r  now 19 r@ read-file throw drop  r> close-file drop  now 19 ;
: row ( n -- c-addr u )                         \ value=21.4
  0 <# # [char] . hold #s #>  s" value=" line swap move  tuck line 6 + swap move  line swap 6 + ;
: reading ( -- )
  sensor row  db< s" readings/" db+ clock db+key db> 2swap db-put
  -1 left +!  left @ 0= if stop-events then ;
: make ( -- ) s" table readings time:text value:number" db-do ;

s" lab" db-open
' make catch drop                               \ (It's there already, the next time)
argc 1 > [if] 1 arg evaluate [else] 10 [then] left !
' reading 1000 every drop
run-events
db-close bye
