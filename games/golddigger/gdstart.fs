\ ****************************************************************************
\ gdstart.fs - how a script over gd.fs starts quickly: from its image (lib image), if that's good; or its files loaded as
\ text, and the image made for the next time.  The script (golddigger) says first:
\   gd-image ( -- c-addr u )   its image's name, a file of the game's folder (games/lib/golddigger)
\   gd-main ( -- c-addr u )    what it starts with, a word of the files it loads
\ includes this, and runs gd-start.  Each script has an image of its own (image.js makes them for the card).
\ load-image only comes back if the image isn't good: made by another HyForth, damaged, or one of the files that were
\ loaded changed since.  On a card that can't be written, or with no room for lib image, the files are just loaded.
marker gd-fresh
s" loadimage.fl" ' required catch [if] 2drop [then]   \ (ROMs older than it haven't got it)
[defined] load-image [if]
: gd-quick ( c-addr u -- )  \ gd-image in that folder (the two names put together at pad)
  >r pad r@ move  gd-image dup r@ + r> swap >r pad + swap move  pad r> load-image drop ;
s" /sd/0/games/lib/golddigger/" gd-quick
s" /sd/1/games/lib/golddigger/" gd-quick
s" /sd/2/games/lib/golddigger/" gd-quick
s" /games/lib/golddigger/" gd-quick
[then]
gd-fresh
: gd-load ( -- )  \ gd.fs, from the first card that has it
  s" /sd/0/games/lib/golddigger/gd.fs" 2dup r/o open-file 0= if close-file drop included exit then drop 2drop
  s" /sd/1/games/lib/golddigger/gd.fs" 2dup r/o open-file 0= if close-file drop included exit then drop 2drop
  s" /sd/2/games/lib/golddigger/gd.fs" 2dup r/o open-file 0= if close-file drop included exit then drop 2drop
  s" /games/lib/golddigger/gd.fs" included ;
gd-load
: gd-start ( -- ) cr gd-main evaluate bye ;   \ (what it starts with, loaded either way, then forth ended)
marker gd-made
s" image.fl" ' required catch [if] 2drop [then]
[defined] save-image [if] ' gd-start gd-image path save-image drop [then]
gd-made
