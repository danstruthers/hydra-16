\ double.fs - how many doublings to ten thousand?
variable n       1 n !
variable times   0 times !

: double ( -- ) n @ 2* n !  1 times +! ;
: doublings ( -- )
  begin n @ 10000 < while
    double
  repeat
  times @ . ." doublings make " n @ . cr ;

doublings
