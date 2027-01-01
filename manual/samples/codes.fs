\ codes.fs - secret messages in Caesar's code: each letter moves along the
\ alphabet by the key.  forth codes.fs 3 'Meet me at noon' puts a message
\ into code, and the key -3 takes it out again
lib args
variable places   0 places !            \ The key: how far each letter moves

: capital? ( c -- flag ) [char] A [char] Z 1+ within ;
: small?   ( c -- flag ) [char] a [char] z 1+ within ;

: round ( n -- n' )                     \ Past Z, back to A: 0 to 25
  26 mod  dup 0< if 26 + then ;
: move-from ( c a -- c' )               \ a: the code of A, or of a
  >r  r@ -                              \ The letter's place: 0 for A ... 25 for Z
  places @ +  round  r> + ;

: shift ( c -- c' )                     \ One character, moved if it's a letter
  dup capital? if [char] A move-from exit then
  dup small?   if [char] a move-from then ;

: encode ( addr n -- )                  \ A whole message, where it is in memory
  over + swap ?do  i c@ shift i c!  loop ;

: number-of ( addr n -- n )             \ "-3" to -3
  over c@ [char] - = dup >r             \ Is there a minus sign?
  if 1- swap 1+ swap then
  0 0 2swap >number 2drop drop
  r> if negate then ;

: codes ( -- )
  argc 3 = if
    1 arg number-of places !
    2 arg 2dup encode type cr
  else ." usage: forth codes.fs key 'message'" cr then ;

codes
