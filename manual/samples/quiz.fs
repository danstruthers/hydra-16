\ quiz.fs - a quiz: each question and its answer are a line of the word quiz
variable score   0 score !
variable asked   0 asked !

: upper ( c -- C )              \ A letter's capital
  dup [char] a [char] z 1+ within if 32 - then ;

: same? ( addr1 n1 addr2 n2 -- flag )   \ Are they the same, capitals or not?
  rot over <> if 2drop drop false exit then     \ (Different lengths)
  0 ?do  over i + c@ upper  over i + c@ upper
    <> if 2drop false unloop exit then
  loop 2drop true ;

: reply ( -- addr n ) pad  pad 40 accept ;      \ What somebody types

\ Ask one question, and check the answer
: ask ( question n answer n -- )
  1 asked +!  asked @ .  2swap type cr
  ."    Your answer: " reply
  2over same? if
    ."    Right!" 1 score +!  2drop
  else
    ."    No: it's " type ." ."
  then cr ;

: quiz ( -- )
  s" What chip is the Hydra's processor?"     s" 65C02"   ask
  s" How many tasks can a Hydra run at once?" s" 16"      ask
  s" CTRL and which key stops a program?"     s" C"       ask
  s" What is your Hydra's shell called?"      s" HyForth" ask
  cr ." You scored " score @ . ." out of " asked @ . cr ;

quiz
