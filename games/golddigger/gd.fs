\ gd.fs - Gold Digger, in HyForth: its parts loaded (its folder found: gd-home).  The game's own start is the
\ golddigger script beside its folder (/sd/0/games/golddigger); gd-play runs it once this file is loaded.
\   gdrules.fs   the rules run every tick: the maps, the actors, the holes, the tick (no drawing)
\   gdsearch.fs  the pursuers' search (in Forth, on tables made when a level starts)
\   gdlevel.fs   the rules seldom run: a level read and started, the flags built, the next life or level
\   gdscreen.fs  the Vera X claimed: the art (art.txt), the tiles and sprites drawn, the sound
\   gdplay.fs    the keys, the title, the game's loop; the replays and checks the tests use
require vera.fl
lib native   \ (the byte and address words compiled as 65C02 code: the rules' speed)
here unused erase   \ (what the libraries' loading left there: the tables kept in zeros make the game's image small)
decimal

\ The game's folder: the first of these with its levels.txt
create gd-home 40 allot   create fname 80 allot
: path ( c-addr u -- c-addr2 u2 )  \ a file of the game's folder
  gd-home count fname swap move  gd-home c@ fname + swap dup >r move  fname gd-home c@ r> + ;
: gd-try ( c-addr u -- f ) dup gd-home c! gd-home 1+ swap move
  s" levels.txt" path r/o open-file if drop false else close-file throw true then ;
: gd-find ( -- )
  s" /sd/0/games/lib/golddigger/" gd-try if exit then  s" /sd/1/games/lib/golddigger/" gd-try if exit then
  s" /sd/2/games/lib/golddigger/" gd-try if exit then  s" /sd/3/games/lib/golddigger/" gd-try if exit then
  s" /games/lib/golddigger/" gd-try if exit then  s" ./" gd-try if exit then
  cr ." golddigger: its folder (games/lib/golddigger) isn't on a card" cr -38 throw ;
gd-find
: gd-part ( c-addr u -- ) path included  s" ." 1 write-file drop ;   \ (a dot as each is loaded, at once: not emit's)
s" gdrules.fs" gd-part  s" gdsearch.fs" gd-part  s" gdlevel.fs" gd-part  s" gdscreen.fs" gd-part  s" gdplay.fs" gd-part
