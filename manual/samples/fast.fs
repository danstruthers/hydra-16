\ fast.fs - the same job in HyForth and in machine code: count to 10,000.
\ It loads the routine from the file count, which as -b count.s makes
lib hydra

create code 32 allot                    \ Room for the routine's bytes
: load-code ( -- )
  s" count" r/o open-file throw >r
  code 32 r@ read-file throw drop  r> close-file throw ;

: count-up ( n -- count ) 0 swap 0 do 1+ loop ;

: forth-race ( -- )
  sys-ticks  10000 count-up
  ." HyForth counted to " .  ." in " sys-ticks swap - . ." ticks" cr ;

: code-race ( -- )
  sys-ticks  code 0 0 0 sys             \ ( ticks a x y p )
  drop 256 * +  nip                     \ ( ticks count ): X and Y made one
  ." Machine code counted to " .  ." in " sys-ticks swap - . ." ticks" cr ;

load-code  forth-race  code-race
