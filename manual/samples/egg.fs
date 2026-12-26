\ egg.fs - an egg timer, in HyForth: + adds ten seconds, q stops it
lib events  lib facility

variable left  10 left !

: tick ( -- )                   \ A second has gone
  -1 left +!  left @ .
  left @ 0= if cr ." Ding!" beep cr stop-events then ;

: typed ( source key -- )       \ A key has been pressed
  nip case
    [char] + of 10 left +! ." +10 " endof
    [char] q of cr ." Stopped." cr stop-events endof
  endcase ;

' tick 1000 every drop
' typed keys ev-press on-event
run-events
