\ ticket.fs - what a cinema ticket costs
: price ( age -- dollars ) 18 < if 6 else 9 then ;

create name 20 allot                    \ Room for a name of 20 letters
variable length                         \ How many letters it has

: ask-name ( -- )   ." What's your name? " name 20 accept length ! ;
: ask-number ( -- n ) pad 8 accept  0 0 rot pad swap >number 2drop drop ;
: ask-age ( -- n )  ." How old are you? " ask-number ;

: ticket ( -- )
  ask-name ask-age
  name length @ type ." , that's " price . ." dollars, please." cr ;

ticket
