\ quick.fs - who's quickest? A against L, at one keyboard: three points win
lib events  lib facility  lib random  lib hydra
variable a-points   0 a-points !
variable l-points   0 l-points !
3 constant goal

: points ( player -- addr )     \ Where that player's points are kept
  [char] A = if a-points else l-points then ;
: other ( player -- player' )
  [char] A = if [char] L else [char] A then ;
: player ( key -- player|0 )    \ Whose key is it?  0: neither player's
  case
    [char] a of [char] A endof  [char] A of [char] A endof
    [char] l of [char] L endof  [char] L of [char] L endof
    0 swap
  endcase ;

: first-key ( ms -- player|0 )  \ Who presses first?  0: nobody, in that time
  keys ev-press await-event if player else drop 0 then ;

: score ( player -- )           \ A point for that player
  1 swap points +!
  ."   A: " a-points @ . ."   L: " l-points @ . cr ;

: dot ( -- ) ." ." ;
: late-keys ( -- ) begin key? while key drop repeat ;

: go ( -- )                     \ GO!, and who's first?
  ."  GO!" cr  sys-ticks
  3000 first-key dup if
    sys-ticks rot - 5 *         \ ( player milliseconds )
    over emit ."  in " . ." thousandths of a second" cr  score
  else 2drop ." Is anybody there?" cr then ;

: round ( n -- )
  late-keys                     \ (Keys pressed too late don't count)
  ." Round " 0 .r ." : wait for it "
  ['] dot 500 every             \ ( timer )
  4 random 1+ 1000 * first-key
  swap cancel
  ?dup if ."  Too soon, " dup emit cr other score else go then ;

: won? ( -- flag ) a-points @ goal =  l-points @ goal =  or ;

: game ( -- )
  ." When you see GO!, press your key: A or L." cr
  0 begin 1+  2000 ms  dup round  won? until drop
  a-points @ goal = if ." A" else ." L" then ."  wins!" cr ;

game
