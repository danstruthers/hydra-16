\ catch.fs - catch the falling stars in a basket: J moves it left, L right; Q stops the game
lib facility  lib random
30 constant w
14 constant h
variable x       15 x !         \ The basket's column
variable score    0 score !
variable lives    3 lives !
variable speed  300 speed !     \ Milliseconds between a star's steps

\ The basket, \_/, at column x of row h (the line cleared first)
: basket ( -- )
  0 h at-xy clear-line
  x @ 1- h at-xy ." \_/" ;

: left  ( -- ) x @ 2 >     if -1 x +! basket then ;
: right ( -- ) x @ w 1- <  if  1 x +! basket then ;

: press ( key -- )              \ What a key does
  case
    [char] j of left endof   [char] J of left endof
    [char] l of right endof  [char] L of right endof
    [char] q of 0 lives ! endof
  endcase ;

: play ( ms -- )                \ Look at the keys until that long has gone
  10 / 0 ?do  key? if key press then  10 ms  loop ;

: fall ( col -- )               \ A star falls down that column
  h 3 do
    dup i at-xy ." *"  speed @ play
    dup i at-xy space
    lives @ 0= if leave then
  loop drop ;

: caught? ( col -- flag ) x @ - abs 2 < ;       \ Is the basket under it?
: land ( col -- )
  caught? if 1 score +! beep else -1 lives +! then ;

: show ( -- ) 0 h 2 + at-xy ." Score: " score @ . ."   Lives: " lives @ . ;

: game ( -- )
  page ." Catch the stars!  J: left   L: right   Q: stop"
  basket
  begin
    w 4 - random 2 +  dup fall
    lives @ if land else drop then
    speed @ 9 * 10 / speed !
    show
  lives @ 0= until
  0 h 4 + at-xy ." Game over! You caught " score @ . ." stars." cr ;

game
