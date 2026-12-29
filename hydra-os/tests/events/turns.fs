\ A handler that signals itself, a timer and a key: each has its turn
require events.fl
event: work
variable n variable ticks variable keyed
: w 2drop 1 n +! n @ 30000 > if ." starved" ticks ? keyed ? stop-events exit then
  ticks @ 5 < keyed @ 0= or if 0 1 work signal else stop-events then ;
' w 1 work on-event
: tick 1 ticks +! ; ' tick 100 every drop
: k 2drop 1 keyed ! ; ' k keys ev-press on-event
.( go) cr
0 1 work signal
run-events
.( over) ticks @ 5 < 0= . n @ 50 > . keyed @ . cr
