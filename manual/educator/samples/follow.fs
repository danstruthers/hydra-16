\ follow.fs - a square that follows the mouse; press the left button to stop
include square.fs
variable across   variable down

: look ( -- buttons ) mouse-wait  rot across !  swap down ! ;
: put ( -- ) 2  across @ 8 +  down @ 8 +  sprite-at ;
: follow ( -- )
  2 0 0 2 make-square
  begin look put 1 = until
  2 sprite-off
  ." Clicked at " across @ . down @ . cr ;

follow
