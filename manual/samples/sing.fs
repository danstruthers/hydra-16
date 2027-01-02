\ sing.fs - play frere.zsm in the background, and print its words in time:
\ at #tempo 120, a bar of four beats takes 2 seconds
lib hydra  lib facility
: bar ( addr n -- ) type cr 2000 ms ;
: sing ( -- )
  s" play frere.zsm &" sh drop
  2 0 do s" Frere Jacques," bar loop
  2 0 do s" Dormez-vous?" bar loop
  2 0 do s" Sonnez les matines," bar loop
  2 0 do s" Ding, dang, dong." bar loop ;

sing
