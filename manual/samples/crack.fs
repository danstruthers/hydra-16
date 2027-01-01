\ crack.fs - guess the key of a message in Caesar's code.  The commonest letter
\ in English is E, so the commonest in a long secret is probably E, moved on
lib args
create counts 26 cells allot   counts 26 cells erase
variable best   0 best !                \ The commonest letter's place: 0 for A ... 25 for Z

: upper ( c -- C ) dup [char] a [char] z 1+ within if 32 - then ;
: tally ( c -- )                        \ One more of that letter
  upper [char] A -  dup 0 26 within if cells counts + 1 swap +! else drop then ;
: many ( place -- n ) cells counts + @ ;
: find-best ( -- ) 26 0 do i many best @ many > if i best ! then loop ;

: crack ( addr n -- )
  over + swap ?do i c@ tally loop  find-best
  ." The commonest letter is " best @ [char] A + emit cr
  ." So the key is probably " best @ 4 - 26 + 26 mod . cr ;

1 arg crack
