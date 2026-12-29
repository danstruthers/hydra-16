\ metro.fs - a metronome, in HyForth: a timer that keeps its time, and keys that change it
\   0:/> forth /sd/0/sample/events/metro.fs
\ + and - its speed, 1 to 9 the beats in a bar, space stops and starts it, q ends.  every's turns are from when the last
\ one was due, not from when its word was done: so it doesn't drift
require events.fl
require facility.fl
variable tempo  100 tempo !                     \ beats a minute
variable beats  4 beats !
variable beat   0 beat !
variable timer  0 timer !                       \ 0: stopped

: tick ( -- )  beat @ 0= if cr beep ." ONE " else ." tick " then
  beat @ 1+ beats @ mod beat ! ;
: halt ( -- )  timer @ ?dup if cancel 0 timer ! then ;
: go ( -- )  halt  ['] tick  30000 tempo @ / 2*  every timer ! ;   \ (60000's too big for /)
: faster ( n -- )  tempo @ + 30 max 300 min tempo !  cr tempo @ . ." a minute" go ;

: typed ( source key -- ) nip
  case
    [char] + of 10 faster endof
    [char] - of -10 faster endof
    bl of timer @ if halt else go then endof
    [char] q of cr stop-events endof
    dup [char] 1 [char] 9 1+ within if dup [char] 0 - beats !  0 beat ! then
  endcase ;

' typed keys ev-press on-event
go run-events
bye
