\ lights.fs - a traffic light on pins 2 (red), 3 (amber) and 4 (green).
\ An LED lights when its pin is 0
lib gpio  lib facility
2 constant red-pin
3 constant amber-pin
4 constant green-pin

: light-on  ( pin -- ) 0 gpio! ;
: light-off ( pin -- ) 1 gpio! ;
: seconds ( n -- ) 1000 * ms ;

: all-off ( -- ) red-pin light-off  amber-pin light-off  green-pin light-off ;

: stop-go ( -- )                \ Once round
  red-pin light-on  4 seconds
  amber-pin light-on  1 seconds
  red-pin light-off  amber-pin light-off  green-pin light-on  4 seconds
  green-pin light-off  amber-pin light-on  1 seconds
  amber-pin light-off ;

: lights ( -- ) all-off  begin stop-go again ;

lights
