\ quizf.fs - a quiz from a file: each line a question, a | and its answer
\ forth quizf.fs questions.txt
lib args  lib string
variable score   0 score !
variable asked   0 asked !
variable file
create line 120 allot

: upper ( c -- C ) dup [char] a [char] z 1+ within if 32 - then ;
: same? ( addr1 n1 addr2 n2 -- flag )
  rot over <> if 2drop drop false exit then
  0 ?do  over i + c@ upper  over i + c@ upper
    <> if 2drop false unloop exit then
  loop 2drop true ;

: ask ( question n answer n -- )
  1 asked +!  asked @ .  2swap type cr
  ."    Your answer: " pad pad 40 accept
  2over same? if ."    Right!" 1 score +!  2drop
  else ."    No: it's " type ." ." then cr ;

: split ( addr n -- question n answer n )       \ At the |
  2dup s" |" search drop  dup >r  2swap r> -  2swap 1 /string ;

: quiz ( -- )
  1 arg r/o open-file throw file !
  begin line 120 file @ read-line throw while
    line swap  2dup s" |" search nip nip
    if split ask else 2drop then        \ (No |: not a question)
  repeat drop
  file @ close-file throw
  cr ." You scored " score @ . ." out of " asked @ . cr ;

quiz
