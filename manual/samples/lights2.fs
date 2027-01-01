\ lights2.fs - a traffic light whose order is in a table.  Each row has the
\ seconds to wait, and then a 1 for each light that's on: red, amber, green
lib gpio  lib facility
create steps
\ seconds  red  amber  green
  4 ,      1 ,  0 ,    0 ,
  1 ,      1 ,  1 ,    0 ,
  4 ,      0 ,  0 ,    1 ,
  1 ,      0 ,  1 ,    0 ,
4 constant rows

: item ( row column -- n ) swap 4 * + cells steps + @ ;
: set-light ( row light -- )            \ Light 1 is on pin 2, and so on
  2dup item  0=  1 and                  \ An LED lights when its pin is 0
  swap 1+ swap gpio!  drop ;
: step ( row -- )
  4 1 do dup i set-light loop
  0 item 1000 * ms ;
: lights ( -- ) begin rows 0 do i step loop again ;

lights
