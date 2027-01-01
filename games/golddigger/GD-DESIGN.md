# Gold Digger: the design note (phase 1)

Gold Digger is a dig-and-trap platform puzzle for the Hydra-16 with a Vera X, written in HyForth. A miner with a
lamp works through a mine of earth, rock and timber. The gloomers, creatures of the deep dark, chase it. The miner
collects every nugget, then climbs out by an escape ladder that only appears once the last nugget is found. The
miner can't fight. It digs a hole beside itself in the earth, and a gloomer that walks into the hole is trapped
there for a while. Only the genre's general rules are shared with older games of the kind: the name, the
characters, the art, the palette, the levels, the sound and the code are all Gold Digger's own.

## Starting it

The game is on the SD card image (`hydra-os/bin/sdcard.img`, through `games/sdcard.txt`), not on the ROM disk:

    /sd/0/games/golddigger              (at rc or HyForth's shell: a #!/bin/forth script)
    forth /sd/0/games/golddigger        (the same, by hand)

The script prints `Gold Digger: loading ` and starts the game from its image, `games/lib/golddigger/gd.img` (the quick
start, below). If there's none that's good it loads `gd.fs` from the first card that has it (/sd/0, 1, 2, then /games),
a dot for each file, makes the image for the next time, and runs `gd-play`. That claims the Vera X, shows the title,
plays, and hands the chip and the console back when the player presses Esc, or after an error. The keys typed during
play are read before the shell gets them. From HyForth, `include /sd/0/games/lib/golddigger/gd.fs` then `gd-play` does
the same.

    /sd/0/games/golddigger FILE [LEVEL] (another levels' file, and the level to start at)
    /sd/0/games/gdedit [FILE] [LEVEL]   (the level editor: "The level editor", below)

A FILE's name alone is in the game's folder (`mylevels.txt`, the editor's); one that starts with `/` or `.` is taken as it
is. The title shows its name. A file with no levels, or none there: `FILE: no levels to play in it`. The name is at most
48 letters.

### The quick start (gd.img)

HyForth's lib image saves what's been loaded (the dictionary, the code banks whole, the compiler's state) and lib loadimage
reads it back in place of the forth that runs it (hydra-os/forthlib/image.inc says what's in the file). The image's first
word is `gd-start`, so nothing of the game's has run when it's saved: no file is open, no chip claimed, no
bank taken. `art.txt` and `levels.txt` aren't in it: the game reads them as it starts, so they can be edited freely.

- **When it's refused**, and the source loaded: an image of other ROMs' HyForth (the core or any of its libraries
  changed), a damaged or cut file, or a source file whose length, time or version isn't as it was. The files noted are
  all those included, the script too, whatever gd.fs loads.
- **The build makes it** (`image.js`, called by `games/dq0/tools/task.js`'s `card` once the ROMs and the card are made): the
  script run in the emulator on them, the file it leaves packed tighter by `base/tools/pack.js`, and the card made again
  with it. The same bytes each build. It's only run when HyForth, the game's files or the tools have changed.
- **Each script has its own.** `gdstart.fs` does all of it, for any script over `gd.fs`: the script says its image's name
  (`gd-image`) and what it starts with (`gd-main`, a line of Forth), includes `gdstart.fs` and runs `gd-start`
  (`golddigger` is the example). For the card to have the image as built, the script is a line of `image.js`'s IMAGES and the
  image one of `games/sdcard.txt`.
- **Made on the Hydra** after an edit, or with new ROMs and an old card: the source's start, 7.4 s more on a 1.8D for the
  save (once). On a card that can't be written, or with no room for lib image, the game's just played.

Seconds from Enter to the title, and till the keys are read (the emulator, from /sd/0, the card as built):

| board | phase 1, from the source | phase 1, the quick start | phase 2, the quick start | the editor, its screen up |
|---|---|---|---|---|
| 1.8D (3.58 MHz) | 16.7, 16.7 | 6.0, 7.5 | 7.6, 10.5 | 10.0 |
| 2.0A (7.16 MHz) | 7.3, 7.3 | 2.5, 3.0 | 3.1, 4.1 | 4.0 |

(Phase 2 from the source, with its music and scores, was about 20 on the 1.8D. Its image is 36K, 105K unpacked; the editor's
41K. After the title it reads the rest of the art, music.dat, levels.txt and the scores.)

Phase 1's on the 1.8D: 1.0 s till forth has its start's libraries and opens the script; 0.55 the script, gdstart.fs (0.3 of a second,
the price of sharing it) and lib loadimage; 0.4 the image opened and its 8 files looked up; 3.3 the image read (73K, from 24K of the card: half is the card's 222 cycles a
byte, half unpacking); 0.1 put in place; 0.65 the Vera X, the art's first part and the lettering. The title is drawn as
soon as it can be (`art.txt`'s first part, to its "-", is all it wants), and the rest of the art, the sound and the
levels' count come while it's looked at: START AT LEVEL and SPACE TO START appear when the keys are read.

## The look

- **Colours**: warm earth tones on a near-black cave (palette 0-15: deep browns, ochre, rust, timber gold, grey
  stone, a bright gold for nuggets). No blue bricks.
- **Tiles** (16 x 16, 4 bits, drawn by hand in `art.txt`): crumbly red-brown earth (two variants), grey squared
  rock, timber ladders, a sagging hemp rope, gold nuggets, loose earth (looks like earth but gives way), three
  stages of earth crumbling in as a hole fills, dark bedrock under the bottom row, and a timber frame (beams and
  corner posts) round the playfield.
- **The miner** (palette 16-31): a small figure in a yellow helmet with a lamp, blue overalls, boots and a pick.
  Sprites for standing, two running steps, climbing, hanging, falling and digging, flipped for left.
- **The gloomers** (palette 32-47): hunched, dark-purple, glowing-eyed cave things with claws. Their eyes turn gold
  (palette 48-63) while they carry a nugget. Sprites for creeping (3), climbing, hanging and falling or trapped.
- **The screen**: 640 x 480, layer 0 a 64 x 32 tile map. The 28 x 16 playfield sits at screen tile (6,5) inside the
  timber frame. Under it, a gold lettering line (SCORE, LIVES, LEVEL) and the level's name in pale stone. Above
  it, a message line (GET READY, CAUGHT!, ALL THE GOLD! LEVEL DONE, GAME OVER, THE MINE IS EMPTIED - WELL DUG!). The
  lettering is the Vera X's own font, expanded at start into 16 x 16 tiles (tiles 32-95).
- **The title**: the name, a tagline ("DIG, TRAP, AND FIND THE GOLD"), the keys, and a level to start at (left and
  right change it), then SPACE TO START.

Screenshots: /f/.claude/hydra-2/gd-forth/shots (title.png, level1-*.png, level3-*.png, level8-*.png,
start-title.png, start-esc.png).

## The keys

Held keys come from `/dev/vid/keys` (lib video's held keys; the game reads the file itself). The action is the
game key pressed most recently among those held.

| key        | action                          |
|------------|---------------------------------|
| arrows     | run left/right, climb up/down (down also drops off a rope) |
| Z, X       | dig left, dig right             |
| R          | give up the level (costs a life) |
| P          | pause; P again, or an arrow newly pressed, goes on |
| M          | the music on and off (title and play; kept till the game's left) |
| Esc        | the game ended, back to the title; at the title, quit to the shell |
| left/right | (title) the level to start at   |
| space      | (title) start                   |
| H          | (title) the ten best            |

## The rules as built

Everything moves on a game tick, one per video frame (60 Hz). The rules read one action byte per tick and nothing
else, so a game is exactly reproducible from its seed, its start level and its list of actions.

- **Speed**: each level gives the miner's and the gloomers' pace in sixteenths of a pixel per tick (`pace 12 5`:
  the miner moves 12 ticks in 16, the gloomers 5). The pace is summed per actor each tick, so moves come evenly.
- **Moving**: an actor runs along a floor (earth, rock, bedrock, the top of a ladder, or a gloomer's head), climbs a
  ladder, hangs and moves hand over hand along a rope, and falls when nothing holds it up. Moves sideways and up or
  down first bring the actor to the middle of its tile in the other direction. Walls (earth or rock not dug) stop
  everyone. Gloomers also stop each other.
- **Digging**: Z or X digs the tile below and beside the miner, but only when the miner stands centred, the tile
  beside it is open (no wall, ladder, rope, gold or actor), and the tile under that is earth (not rock, not already
  a hole, no actor in it). Digging takes 16 of the miner's moves and stops if a gloomer comes into the tile or onto
  the one above it.
- **Holes**: a hole stays open 420 ticks (7 seconds), then fills in three stages of 12 ticks each. A short list of
  holes with the tick of each one's next change means a tick looks at the holes only when one is due.
- **Trapped**: a gloomer that falls into a hole (or walks into one) is pulled to its centre and trapped for 150
  ticks (50 points). If it carried gold, the gold is left on the tile above the hole when that tile is free, and is
  otherwise lost (it counts as found). After 150 ticks it climbs out and steps off sideways, towards the miner when
  it can. It doesn't fall back into the same hole while it's still in that hole's column.
- **Lost in a hole**: a gloomer still in a hole when it fills is gone (100 points). After 120 ticks it comes back
  on the top rows, at the first free tile from a random column, and falls from there.
- **Gold**: the miner takes a nugget by coming near its tile's middle (100 points). A gloomer that walks over a
  nugget picks it up, carries it for 20 to 59 tile centres (a random count), then drops it on the next free tile
  with a floor under it. Gold carried still counts as gold to find.
- **The way out**: when the last nugget is found, the escape ladders (`^` in the level) appear and the gloomers'
  remembered answers are cleared. The miner standing on the top row with no gold left ends the level (1,000
  points). After a two-second pause the next level starts and the miner gains a life. After the last level the
  game is won.
- **Death**: a gloomer's touch (the same tile), or a hole filling with the miner in it. CAUGHT! shows for 1.5
  seconds, the miner loses a life and the level starts again from its beginning. With no lives left the game is
  over. Each level starts with a one-second GET READY pause. The game starts with 5 lives.
- **The gloomers' search**: each gloomer keeps its last answer (which way to go) and a "dirty" flag. The flag is
  set when the gloomer enters a new tile, or when the miner changes tile on a row the answer depended on (the miner
  changing row marks every gloomer). At most one gloomer searches again per tick. The search goes straight along
  the row when the gloomer and the miner are on the same row with clear floor between them. Otherwise it rates
  the ladders and drops to the left and right and picks the column that gets nearest the miner's row, then the
  nearest column (see "The gloomers' search" below: plain Forth on tables made when a level starts).
- **The seed**: the random numbers (where a lost gloomer returns, how long gold is carried) come from a 16-bit
  generator seeded from the frame count when space is pressed on the title (fixed for tests and replays).
- **Never put off**: every tick's rules run. If a frame comes late, the ticks owed (at most 4) run back to back and
  that frame's drawing is skipped. The rules never depend on how fast the board is.

## The gloomers' search (gdsearch.fs, plain Forth)

`search` takes the gloomer's tile (gx, gy) and the miner's (rx, ry, and rf: falling) and gives 0 (no way), 1 left,
2 right, 3 up, 4 down or 6 (the miner's tile: step towards its pixels).

1. **The same row**, the miner not falling: straight at it, if every tile from the gloomer's (not counted) to the
   miner's (counted) is one an actor can walk on (the flags' walk bit).
2. **Otherwise the columns are rated.** The gloomer's own column first, then the floor is walked left and then right
   (out to the first solid tile, which is left out, or the first tile with no floor, which is the last). Each column
   with a way down (the tile below isn't solid) or a ladder is rated by the row each way reaches:
   - **down**: down the column to the floor, but stopping at the first row at or below the miner's with an exit (a
     neighbour left or right an actor can walk on);
   - **up**: up the ladder to its top, but stopping at the first row at or above the miner's with an exit.

   A way that reaches the miner's row is rated by its distance from the gloomer; one that ends above the miner by
   the rows above, then the distance; one below, worse, by the rows below, then the distance. The least wins; on a
   tie, the first rated (its own column, down before up, then the left side outwards, then the right). Once a column
   reaches the miner's row, the walks go no further than it. The answer: left or right towards the winning column,
   or up or down in its own; 0 when no column has a way.

**Tables, so that nothing is scanned at search time.** The flags (`fl`) change only when a level starts and when the
escape ladders appear, so the scans are worked out then, into two 960-byte tables laid out as `fl` is (o = (x+1)*32
+ y), each holding two: rows 0-15 one, and at o+16 (the border rows, never searched) the other.

- `vt`: at o, F*16 + T: F the row a way down column x from row y ends on with no exit to stop it (the floor), T the
  row a climb up the ladder ends on; at o+16, NX*16 + PX: NX the first row at or below y with an exit (15: none),
  PX the last at or above (0: none). A way down from row y then ends on min(F, NX(max(y+1, ry))) and a way up on
  max(T, PX(min(y-1, ry))): two table reads each, whatever the column's height. (The min of the two packed bytes,
  ANDed with 240, is the min of their high nibbles times 16.)
- `ht`: at o, the step left to the next tile where the walk along the floor has something to do and what it is; at
  o+16, the same to the right. Something: solid (32: stop before it), a way down or a ladder (64: rate it), no
  floor (128 with 64: rate it, then stop); the step (1-28) in the low five bits. The walks, and the same-row check,
  step from one such tile to the next and never look at the tiles between.
- **Columns passed by.** A column rated just as the one rated before it on the same walk (`same?`: the same ways
  down and up, ending on the same floor or ladder top, with the same exits on the way, so the same rows for every
  miner row) can never win: the same rating, further away, and a tie goes to the first. So `ht`'s step from a
  column goes past the columns like it, unless one ends the walk. A rope's tiles, for one, are each a way down and
  mostly all alike: without this a gloomer by a long rope rated every tile of it (up to some 37,000 cycles, where
  the code word's worst was 9,400). Not past a column by an escape ladder not yet shown (`esc`), so that
  the ladders shown change only their own rows' steps.

The tables are built a part a tick (`tpart`: 28 columns' `vcol`, about 20,000 cycles each, then 16 rows' `hrow`,
45,000-95,000) in a level's GET READY pause (`tick1` in gdplay.fs), and whatever's left at once as play begins
(`mode-over`). `reveal` marks, for each escape ladder shown, its column and the two beside it (their exits) and its
row and the one above (walk), and `retable` builds those again.

The answers are the same as the earlier search's (the 65C02 code word `gdscan` that scanned the columns tile by
tile, 2026-12-29): checked for every open tile of every level, before and after the escape ladders appear, for
every miner row (and every miner column on the gloomer's row, falling and not), so the replays and every test's
numbers are unchanged. Only the ratings' numbers differ (the order they give is the same): the miner's row d, else
1024 + 32 * the rows above + d, or 2048 + 32 * the rows below + d, the class read from a 31-cell table (`rt`, by the
rows reached less the miner's) so a column costs two table reads and a compare.

## The level format (levels.txt)

Plain text, editable by hand. Lines starting with `;` are notes. Each level is:

    level N NAME            (the name shown under the playfield, at most 31 characters)
    pace M P                (optional: the miner's and the gloomers' pace, sixteenths; 12 6 if missing)
    16 rows of 28 letters

| letter | tile |
|---|---|
| `.` | open cave |
| `#` | earth (can be dug) |
| `=` | rock (can't be dug) |
| `~` | loose earth (looks like earth, but you fall through it) |
| `H` | timber ladder |
| `-` | rope (hang from it) |
| `$` | gold |
| `^` | escape ladder (appears when all the gold is found) |
| `M` | the miner's start |
| `G` | a gloomer's start (6 at most) |

The bottom row stands on bedrock. A level's start must be fair (the gdstart test): the miner, reacting within half a
second, must reach the first way up before the nearest gloomer, and standing still it mustn't be caught in 2 s. A new
level wants a winning log in `tests/wins.txt` (`tools/check.js --wins`: "The PC's tools", below). `count-levels` counts the
`level` lines and keeps where each starts (`lpos`, 99 at most), so levels can be added at the end, and a level far down
the file is read as quickly as the first.
The file is read 512 bytes at a time and cut into lines by `lscan` (plain Forth since 2026-12-30: it looks for the LF,
an LF put after the bytes read stopping it, then `move`s the line; the CR of a CR LF is left out). `read-line` took
far longer.

### The levels

| # | name | gloomers | gold | pace | what it teaches |
|---|---|---|---|---|---|
| 1 | First Light | 1 | 7 | 12 5 | running, ladders, a gap to drop through, the escape ladder |
| 2 | Rope Walk | 2 | 8 | 12 5 | ropes: hanging, moving along, dropping off |
| 3 | Rock Bottom | 2 | 8 | 12 6 | rock pockets: dig in from above, dig out through the floor |
| 4 | Loose Ground | 3 | 11 | 12 6 | loose earth that gives way; a rope to the top-left gold |
| 5 | Gold Rush | 3 | 18 | 12 6 | a lot of gold spread wide; trapping to get past |
| 6 | Deep Shaft | 4 | 10 | 12 7 | a long central shaft; faster gloomers |
| 7 | The Warren | 5 | 16 | 12 7 | tunnels and pockets; digging under pressure |
| 8 | Mother Lode | 6 | 16 | 12 7 | the busiest: six gloomers, ropes, rock and loose earth |
| 9 | Over the Chasm | 2 | 9 | 12 5 | the ropes are the only floor: let go above each ledge |
| 10 | Trapdoors | 3 | 9 | 12 6 | loose patches lead into the pockets; the pockets' own earth leads out |
| 11 | Ladder Maze | 3 | 12 | 12 6 | short ladders, each to another floor: find the way |
| 12 | Layer Cake | 3 | 9 | 12 5 | tunnels entered through the roof and left through the floor |
| 13 | Grand Staircase | 2 | 10 | 12 5 | a breather: down the steps, into the burrows, a long ladder and a rope back |
| 14 | Stepping Stones | 4 | 7 | 12 6 | gloomers in rock pits never get out: walk over their heads |
| 15 | The Long Way Home | 2 | 10 | 12 6 | the way out is at the far end from the only way to it |
| 16 | Split Seam | 3 | 10 | 12 6 | a wall down the middle: over it or under it |
| 17 | The Web | 3 | 9 | 12 6 | no floors, only planks: fall from rope to rope |
| 18 | Switchback | 3 | 11 | 12 6 | one long road with no way past a gloomer but to trap it and walk over it |
| 19 | Light Fingers | 5 | 10 | 12 6 | the gloomers pick the gold up: trap them to get it back |
| 20 | Heart of the Mine | 6 | 11 | 12 7 | a vault in the middle, and six gloomers |

Level 5 had a nugget that can't be got (phase 1's row 10, the left of two over loose earth reached only from the left: the
miner falls past it, a pixel short). Its pair is one tile further left since.

What the rules mean for a level's maker, found while making these:

- The miner can't dig beside a tile that's earth, even one just dug, so a floor two tiles thick can't be dug through.
- A hole traps a gloomer even with nothing under it, and a gloomer in a rock pit never gets out: its head is a floor.
- Gold over loose earth is caught from the right and missed from the left.

## The PC's tools (tools/, plain Node)

- **`model.js`**: the rules again in JavaScript, tick for tick the same as the game (the random numbers, the search, the
  holes). The Forth is right where they differ. `prove.js [RUNS] [TICKS] [FILE]` plays made-up games on both, the game's in the
  emulator, and compares the whole state after every tick; the gdmodel test does it for every level and the rules' scenes.
- **`check.js [FILE] [LEVEL]`** is the level checker. It says whether a level's form is right, whether it can be won and
  whether its start is fair. A bot (`bot.js`) plays it on the model, the miner not safe, its first key 45 ticks (3/4 s) after GO
  and no change of key needing to be right within 6 ticks, on six seeds; then with unsteady hands (each key up to 6 ticks
  late, one life), which says how hard the level is. All 20 in two minutes. `--log` prints the winning keys, `--wins FILE`
  writes them for the tests.
- **`timing.js [LEVELS] [--board 1.8D]`** times the tick on each level as gdtime does on level 8, and over its winning log.

A new level: put it in a levels file, `node games/golddigger/tools/check.js FILE N`, then, once it's in levels.txt, the same
with `--wins games/golddigger/tests/wins.txt`, and `timing.js N`.

## The level editor (gdedit, gdedit.fs)

A program of its own, so it takes nothing of the game's room: the script defines `gd-editor` and loads `gd.fs`, which then
loads `gdedit.fs` in `gdplay.fs`'s place. It shares the rules, the level reader and the art. It edits `mylevels.txt` beside
`levels.txt` (or the FILE named; the game's own `levels.txt` is refused).

| key | what |
|---|---|
| arrows, Enter | move the cursor; Enter goes to the next row's start |
| `. # = ~ H - $ ^ M G` | put that tile (L is ~ too; capitals or not) and go on the way the cursor last went; from a row's end to the next, so rows can be typed as they are in the file |
| space | put the tile in hand again |
| Backspace | make the tile before cave |
| U | undo, a change at a time (the last 128 tiles) |
| T | try the level: Esc comes back |
| S | save |
| N, P | the name; the pace (left and right the miner's, up and down the gloomers') |
| [ ], PgUp PgDn | the level before, the next |
| A, C, D | add a level, copy this one as a new one (both at the end), delete it (asks) |
| Esc | leave (asks, if something's changed) |

The mouse's left button puts the tile in hand, a line of them while it's held, or takes one from those at the right; the
right button makes cave. Everything can be done without it. A second miner takes the first one's place, and a seventh
gloomer is refused. Under the level is what's wrong with it as it stands: NO MINER, NO GOLD, NO WAY OUT, G OVER 6
(`check.js`'s rules of form; whether it can be won is for `check.js`, or a try, to say).

- **Keys**: `/dev/cons` raw and read without waiting, so it works at either console. Trying a level needs the Vera X's keyboard
  (held keys).
- **Saving**: the whole file is written again as `FILE.new`, the other levels' bytes as they are (only their numbers put right),
  this level's notes kept. Only when that's all written is `FILE` deleted and the new one renamed. A full or read-only card: NOT
  SAVED, the work still on the screen and the file as it was. `FILE.new` alone on the card (the power gone between the two) is
  taken as `FILE` at the next start.
- **Files it won't touch**, said plainly: `levels.txt`, one with a level that hasn't 16 rows, one with other text in it, more
  than 99 levels.
- Notes after a level's rows count as that level's, so they go with it if it's deleted.


## The files

| file | what |
|---|---|
| `gdsound.fs` | the YM2151: the effects, and the music's player (`music.dat`, [below](#the-play-part-phase-2-music-pause-the-ten-best-small-animations)) |
| `gdscores.fs` | the ten best: the table, its file, the initials typed, the table shown |
| `music/*.mml`, `music.js` | the scores as text, and what makes `music.dat` of them on the PC (pack.js calls it) |
| `golddigger` | the one-word start (a #!/bin/forth script) |
| `gdstart.fs` | how a script over `gd.fs` starts: from its image, or from the files and the image made |
| `image.js` | the build step that makes the scripts' images (`gd.img`), the quick starts |
| `gd.fs` | loads lib native (HyForth's native code library: the byte and address words compiled as 65C02 code) and the rest from the game's folder (`gd-home`: the first of /sd/0-3/games/lib/golddigger/, /games/lib/golddigger/, ./ with a levels.txt) |
| `gdrules.fs` | the rules run every tick: the maps (a flag byte per tile, built at load; a live byte per tile: kind, hole bit, actor), the actors, the holes, the tick; the gloomers' pace and in-tile steps (`pursuers`: each one's next step worked out ahead, `due`, so a tick looks only at those due; the steps that need no search made on the record, `pfast`); the tile lookups, the walls and floors and moving an actor in and out of the work record (`tile@` by tables, `t16` kept in the busy words' code bank). All Forth, compiled by lib native |
| `gdsearch.fs` | the gloomers' search, in plain Forth, and its tables (`vt`, `ht`: built by `tables` when a level starts, again in part by `retable` when the escape ladders appear) |
| `gdlevel.fs` | the rules seldom run: trapping, digging begun and ended, holes filling, the flags built, the way out, a lost gloomer back, a level read, the next life or level |
| `gdscreen.fs` | the Vera X: its setup, the art read (`art.txt`), the font, tiles and sprites drawn (only what changed: a ring of changed tiles; an actor's sprite bytes (`sbytes`, plain Forth) made and sent again only when its record may have changed, `sdirt`), the status line, the small animations, the keys held and the frames |
| `gdplay.fs` | the game's keys, pause, the frame loop, the title, the game, a replay (`gd-show`, `gd-replay`), a recording (`gd-record`), the tests' words |
| `art.txt` | the palette, 14 tiles and 21 sprite images as hex digits; what the title wants (the palette, the frame's tiles) first, then a "-" |
| `gdedit`, `gdedit.fs` | the level editor: its one-word start, and the rest of it |
| `levels.txt` | the 20 levels |
| `tools/` | the PC's tools: the rules' model, the level checker, the tick's times by level |
| `gdstart.fs`, `image.js` | the quick start: a script over `gd.fs` started from its image (`golddigger`, `gdedit`); the images made by the build |
| `pack.js` | the build step that packs the .fs files for the card (comments, stack comments and indentation out, short lines joined, at most 120 characters), and takes the comments and blank lines out of `art.txt` and `levels.txt`. The build calls it from `games/dq0/tools/task.js` (generate), into `hydra-os/obj/games/golddigger` |
| `tests/` | the tests (`golddigger.js`), the rules' scenes (`rules.txt`), the made-up key logs (`mklog.js`), the levels' winning logs (`wins.txt`) |

There is no assembly: lib native compiles every word after it as 65C02 code of its own where it can. The busy
words, `tile@` to `tick`, share one 8K code bank (bank 2), so their calls to each other are near (a call to a word
in another bank costs some 90 cycles more); `in-bank` checks this at load time and aborts if not.
The search's words share one bank (after the rules', bank 3: `gd-pad2` starts a fresh bank only if less than 4K is
left, and `in-bank` checks), so their calls to each other are near.

## Sound

The YM2151's channels 4-7 are claimed from the sound driver (`/dev/sndctl`, claim 240): channels 4-6 get a bell
patch, channel 7 a noise patch (claim 255 now: channels 0-3 are the music's). The effects:
- digging: two short bursts of noise, a scrape;
- gold: three quick rising bell notes;
- a fall: a long sliding drop, cut off on landing;
- a gloomer trapped or lost: two falling notes;
- the escape ladder shown: a five-note rising run;
- caught: four slow falling notes;
- the level done: a brighter five-note rising run.

Each effect is a short list of notes stepped a frame at a time. Each frame's register writes go out together as one `snd-writes` (one write to /dev/snd). The
music is below.

## Recording and replaying

- `gd-record ( c-addr u -- )`: plays one game from the title as `gd-play` does, records every tick's action, and
  writes the log to the file (kept in the last 2K of gdplay.fs's code bank, not the dictionary; pairs of count and action, a run of the same action at most 255). It then prints the
  level, seed and tick count to replay it with. The log holds up to 1,024 runs (2,048 bytes).
- `gd-replay ( c-addr u level seed -- )`: replays a log with no screen and prints the state (`.gd`).
- `gd-show ( c-addr u level seed -- )`: replays a log on the screen, a tick a frame (ticks a frame owes run from the
  log each). Shown or not, a log reaches the same state.
- `.gd` prints `T=tick L=level M=x,y,state P=... G=gold-left S=score/10 V=lives X=mode`.
- `1 safe !` makes the miner uncatchable (the timing test's, and the two steered logs').

## Timing (emulator cycles; a 1.8D board, 3.58 MHz: a frame is 59,659 cycles)

The rules' budget in the brief is about 20,000 cycles a tick, leaving room for drawing, keys and sound.

**Rules per tick**, the game task's own cycles between the markers `m-tick` and `m-end` (play ticks only):

| run | ticks | mean | 99th | worst |
|---|---|---|---|---|
| level 8, 6 gloomers, miner safe (all six pile on it), 3,000 ticks (the gdtime test) | 2,940 | 10,866 | 17,346 | 19,465 |
| level 8, miner not safe, made-up run till the game was over | 309 | 6,440 | 15,104 | 16,205 |
| level 7, 5 gloomers, not safe | 1,152 | 6,983 | 14,547 | 16,142 |
| level 5, 3 gloomers, not safe | 1,632 | 5,434 | 10,857 | 13,991 |

On the 2.0A board (the suite's default) the gdtime run gives 10,877, 15,557 and 17,257 (since the level starts were
mended, 2026-12-30: level 8's miner starts elsewhere; before, 10,737, 16,970 and 19,466): the same code, a different BIOS. The plain-Forth version of the rules (before the code words and the in-asm fast paths) averaged about 28,900 a
tick on the same safe level-8 run.

**The rules' small words in Forth, compiled by lib native** (2026-12-31, step 4: `tile@`, `xc`, `yc`, `kind@`, `wall?`,
`blocked?`, `floor?`, `stand?`, `hits?`, `get`, `put`, `vacate`, `marks`; gdcode keeps `ptask`). gd.fs loads `lib native`
(HyForth's native code library), so every word compiled after it, the game's all, has its byte and address
sequences as 65C02 code (fetches and stores by address, a table and an index, tests joined with IF, short moves as a
loop). gdtime: on the 2.0A 9,917, 14,675 and 16,073; on the 1.8D 10,038, 14,842 and 16,464 (step 3, the code words:
11,138, 15,890, 17,871 and 11,271, 16,062, 17,989; the same words in Forth without lib native: 13,902, 20,753,
22,317 and 14,073, 20,910, 22,723). Play is the same tick by tick (the rules' state and the sprites' bytes hashed over
the replays, the start logs, the scenes and a wander on every level, against step 3's). Loading gd.fs: 48.45 million cycles on a 1.8D
(13.5 s; step 3, 41.65 million, 11.6 s: lib native's compiling costs more than the core's). The dictionary: 4,354
bytes free after the load (step 3: 4,467), 52 under forth -l (165): lib native keeps 37 bytes of it, and its
compiler a RAM bank of the task's.

**ptask in Forth** (2026-12-31, step 5: the last code word gone, and `lib asm` with it). The gloomers' pace and
in-tile steps are Forth words: each gloomer's next step is worked out ahead (`resched`: `due`, from the tables `pk`
and `pnx` that `pace-tables` makes for the level's pace), a tick looks only at those due (`pursuers`, `pstep`), and
the steps within a tile that need no search are made on the record (`pfast`: `pfall`, `phorz`, `pvert`); `bury`
reschedules a gloomer it buries. gdtime: on the 2.0A 11,554, 16,000 and 17,813; on the 1.8D 11,692, 16,354 and
17,812 (step 4 with lib native as it is now: 9,130, 13,608, 15,311 and 9,242, 13,794, 15,309; the first try at
this step, with the library as it was then: 13,034, 17,970, 19,743 and 13,190, 18,159, 19,741). Most of a tick
is now `get` and `put` (some 1,200 each: the 24-byte record copied in and out), `pursuers`, `pstep` and
`resched` (some 750-900 each), then `pmove`, `pfast` and `phorz` (400-500). Play is the same tick by tick (the
rules' state but the pace sums, and the sprites' bytes, hashed over the replays, the start logs, the scenes and a
wander on every level, against step 3's). Loading gd.fs: 46.25 million cycles on a 1.8D (12.9 s; 41.95 million on
the 2.0A). The dictionary: 5,796 bytes free after the load, 5,653 under the start script, 1,494 under forth -l
(lib asm's room given back). Code: 7 code banks. Drawing: 6,191 a frame (the same run as below; `fptr` and
`fwait` are now cleared at load: `allot` had left whatever was there, so a different dictionary had sent noise
through the effects for a while).

**The search in Forth** (2026-12-30; before, the code word `gdscan`). gdtime: on the 2.0A 10,892, 15,634 and 17,546
(was 10,877, 15,557 and 17,257); on the 1.8D 11,020, 15,737 and 17,664 (was 11,007, 15,722 and 17,664). The same
wander, 3,000 ticks safe, on every level (the emulator's profile, the search timed inside each tick; 1.8D):

| level | searches | a search, mean / worst (code word) | a search, mean / worst (Forth) | tick worst (code word / Forth) |
|---|---|---|---|---|
| 1 | 77 | 988 / 1,666 | 1,018 / 1,944 | 9,607 / 9,677 |
| 2 | 138 | 1,105 / 1,803 | 1,117 / 1,944 | 11,040 / 11,040 |
| 3 | 164 | 1,070 / 1,999 | 1,188 / 2,369 | 11,447 / 11,447 |
| 4 | 232 | 1,056 / 1,899 | 1,058 / 1,944 | 13,090 / 13,008 |
| 5 | 223 | 1,140 / 2,373 | 1,232 / 2,776 | 14,128 / 14,128 |
| 6 | 299 | 1,091 / 1,967 | 1,072 / 1,944 | 15,367 / 15,367 |
| 7 | 360 | 1,307 / 4,651 | 1,418 / 5,647 | 18,191 / 18,259 |
| 8 | 366 | 1,156 / 2,685 | 1,278 / 4,765 | 17,752 / 17,752 |

Most searches end early (the same row, or a ladder close by), and those cost what the code word's did; the ticks'
worst on level 8 has no search in it (the rules alone). The worst cases are slower: timing every tile a gloomer can
stand on, against every miner row (and every miner column on its own row), the Forth search's mean is 3,700-4,900
a level (the code word's 2,800-3,400) and its worst 6,100-15,800 (5,300-9,100). The worst of all is level 5's
middle rope with the miner on the same row but not reachable along it: the walk to see that, then every column
under the rope that differs from the one before it rated. At most one gloomer searches a tick, so such a tick
costs the rules plus one search.

**Drawing** (`draw`: changed tiles, sprites, status, sound), per drawn frame on level 8: mean 6,313 with lib native
(the same run without it: 9,834; tprof's made-up level-8 log on the 2.0A); before, 9,325 (9,495 on the
same made-up run measured again, 2026-12-30, while `sbytes` was a code word). The sprites in plain Forth: 10,189.
`sbytes` costs some 1,100 cycles an actor in Forth (some 400 as code), so the miner's sprite is made every frame
drawn but a gloomer's only when its record may have changed (`sdirt`: set by `put`, by a step made on the record
itself, for all at the escape ladders shown and at a redraw) or while it's trapped (it shakes); the bytes are sent
without comparing them with what was sent last (comparing costs more in Forth than sending). The full
redraw at a level's start costs about 81,600 (one frame late; its ticks are run up next frame).

**A video frame** while playing level 8, every task's cycles averaged over 1,435 frames: the game's task 27,126,
the kernel 3,692, the console's 6,436, storage 4,238, the rest under 1,000: about 42,500 of 59,659 (71%).

**Loading from the source** (the packed files; the quick start's times are in "Starting it"; the font is 1.1M since, its dots
made four at a time): `gd.fs` about 46.3 million cycles on a 1.8D (12.9 s; with code words, 46.7 million,
mostly `lib asm` assembling their lines; now mostly lib native compiling). Starting the game: claim 0.45M,
setup 0.35M, art 4.25M, font 2.65M, sound 0.55M, counting the levels 2.05M, a new game 2.85M, the first screen 1.1M:
about 14M (4 s). The search's tables (about 1.55M: a column's `vcol` about 20,000 cycles, a row's `hrow`
45,000-95,000) are built a part a tick during GET READY, so a level's start costs no more than before. The escape
ladders shown (`reveal`) cost about 0.48M on level 8 with the tables made again where they changed (0.30M before).

## Room used

(The play part's own figures, and the two parts' together, are in its section at the end.)

- With 20 levels, a levels' file to choose and the editor's hooks (December 2026): 5,100 bytes free under the start script
  (553 less than before, 200 of them the levels' places in their file), 938 under `forth -l` (only the tests run it so). The
  editor: 4,146 under its own script. `lib args` (argc and arg without the rest of lib hydra, which takes 3,987) is read,
  used and forgotten again. As it was before:
- HyForth's dictionary: 20,665 bytes free at start, 5,796 after the game is loaded (lib native's 37 bytes and lib
  vera included; the search's tables take about 2,000), 5,653 under the start script (its own words), and
  1,494 under `forth -l`. The brief asks for at least
  2,048. The keys typed during play are drained by the game's `gd-drain` (in `gd-end`: the console raw for a moment,
  /dev/cons read without waiting, as `key?` does), not by the start script with lib facility's `key?` (lib facility
  cost about 2,200 of the dictionary, which left 2,230). (Before the search was Forth: 6,965 and 4,735.)
- With the quick start: 5,417 free under the start script from the source, 5,378 from the image (the faster font's
  table and words, the script's). lib image, which saves it, wants some 1,950 more while it does (THROW -8 if there isn't
  that, and the game's played unsaved); it's gone again before play.
- Code: 7 of the task's 8K code banks (bank 1 the cold words and data words, 2 the per-tick words, 3 the
  seldom-run rules and the search's words, the rest the level, screen and play words); lib native's compiler one
  RAM bank more while loading and after.
- SD card: 29K for the image; about 50K packed (gdrules 15K, art 9K, levels 4.7K; the rest under 6K each).
- ROM: nothing. Main RAM outside the dictionary: nothing.

## The tests (games/golddigger/tests/golddigger.js, run with the games' tests)

`node sim/test.js gdreplay gdsaved gdrules gdmodel gdtime gdshow gdstart gdwin1 gdwin2 gdwin3 gdwin4 gdwin5 gdedit gdmine gdrefuse
gdfull gdcard gdimage gdmusic gdpause gdscores` from hydra-os/ (all run in the whole suite; their area is `golddigger`).

- **gdreplay**: three key logs replayed with no screen from a fixed seed, each to the exact state it reached when
  it was made (tick, level, positions of the miner and every gloomer, gold left, score, lives, mode).
  - Level 1, steered through all its gold, the escape ladder and the top (level 2 begun), miner safe.
  - Level 3, digging into both rock pockets and out through their floors (a gloomer took the last nugget), miner
    safe.
  - Level 7, a made-up run (mklog.js) where the miner is caught until the game is over.
- **gdrules**: five scenes (`tests/rules.txt`), tick by tick:
  - A dig into rock refused, one into earth made; the hole open, filling in stages, filled. The miner in a hole as
    it fills: a life lost.
  - A gloomer picks up gold, falls into the miner's hole (trapped, 50 points) and leaves its gold above the hole.
    It climbs out after 150 ticks, then its touch catches the miner.
  - A gloomer trapped late is lost as the hole fills (100 points), then comes back at the top 120 ticks later.
  - The last gold taken shows the escape ladder; climbing it ends the level (1,000 points); the next level begins
    with a life more.
  - A gloomer carries gold and drops it on a free floor, then catches the miner: a life lost.
- **gdtime**: the rules' tick on level 8 with six gloomers, 3,000 ticks, the game task's own cycles (the emulator's
  profile). Budget: mean 12,000, 99th percentile 20,000, worst 20,000.
- **gdshow**: on a Vera X, 871 ticks of the level-1 log replayed with no screen and then shown (`gd-show-run`).
  Both reach the same state. The screen's frame, earth, ladder and gold tiles, and the miner's and the gloomer's
  sprite positions, are checked against the rules' state.
- **gdstart**: each level's start is fair. For levels 1-8, the miner not safe, a key log waits out GET READY and 45
  more ticks (3/4 s: a half second to react and a quarter more), then takes the obvious route up the nearest ladder
  (level 8: on along the middle floor to its two nuggets); the miner must get there with its lives unchanged. And a
  miner standing still must not be caught in the first 120 ticks (2 s). The latest starts that still got away when it
  was made: 145, 300+, 300+, 95, 140, 100, 75, 120 ticks after GO (levels 1-8). Levels 9-20: the first 300 ticks of their winning
  logs, which start as late.
- **gdmodel**: the PC's model against the game, the whole state after every tick, on every level and in the rules' scenes.
- **gdwin1** to **gdwin5**: every level's winning log (`tests/wins.txt`), the miner not safe, from its start to the next level's,
  no life lost; four levels each.
- **gdedit**, **gdmine**, **gdrefuse**, **gdfull**: the editor. A level typed in, undone, tried and saved, the file as it was typed;
  that file read again, copied, played by the game to its end and named to it; the files it refuses; a full card.

- **gdcard**: the one-word start from the SD card image as built (`bin/sdcard.img`), on a board with no Vera X:
  the build's quick start is taken (no dots), the Vera X claim is refused (no /dev/vid), and the shell comes back.
- **gdimage**: the same on a card with no image: the source loaded and the image made; the image taken; a source file
  changed: the source again and a new image; that taken. Then a second script over the same files, with an image and a start
  of its own, both ways, and the first's image still taken.
- **gdsaved**: gdreplay's logs with the game started from an image of itself, to the same states.

With `GD_IMAGE=1` in the environment gdreplay, gdrules, gdtime, gdshow and gdstart run from an image too (by hand: all
pass on both boards, 2026-12-31; gdtime's mean 11,553, 99th percentile 16,148, worst 17,595).

Not in the suite (done by hand in the emulator; screenshots start-title.png and start-esc.png): the one-word start
typed at the Vera X's keyboard brings up the title, and Esc hands the chip back with the shell's prompt.

The tick by level (`tools/timing.js`, a 1.8D board, gdtime's made-up run), its mean and worst: 9 to 20 from 4,721 (13) to 10,855
and 19,503 (20), under level 8's 11,693 and the budget's 20,000. Over the winning logs the means are lower, but the single worst
ticks higher (a pursuer trapped or gone): up to 28,066 on level 8 and 32,516 on level 20, about half a frame.

## Faults found and fixed while testing

- The holes never refilled: the soonest hole time (`hnext!`) kept the latest instead of the earliest.
- Two code-word entries fell through into the next: `lscan` at a buffer's end ran into `art-row`, and `art-row`
  ran into `sbytes`. A level line split across two 512-byte reads came out wrong (level 5 of the test scenes lost
  its bottom-right tiles). Each entry now ends in `rts`.
- The message line and the level name were never blanked (`blank` gave `vera-fill` its arguments the wrong way
  round), so GET READY stayed on through play.
- A shown replay ran the ticks a frame owed with one log entry, so it drifted from the headless replay. Each tick
  now takes its own action from the log.
- Tile 0 (the map's empty tile) is cleared at setup, and the title's lines fit inside the frame.

## What the manuals and docs will need (not written: docs/ and manual/ wait for the utilities work)

- A games section entry: how to start it (`/sd/0/games/golddigger`), the keys, the goal, the rules in a paragraph,
  the level format for players who want to make their own levels (`levels.txt` in /sd/0/games/lib/golddigger).
- HyForth's chapter could use it as a worked example. Some HyForth points it relies on are not yet in the docs:
  - `lib native` (the native code library): what it compiles and what it costs to load and compile with it.
  - Padding a definition to start a fresh code bank (`[ here negate 40960 + 2047 - 0 max allot ]`), and checking
    that words share a bank (`in-bank`: a word's code bank is the byte at its xt + 3).
  - Reading a text file in 512-byte blocks and cutting lines yourself, because `read-line` is slow.
  - Held keys read straight from `/dev/vid/keys`, and frames read from `/dev/vid/frame`.
- `docs/04-drivers/video.md` could note that `vera-release` repaints the console and puts back its sprites, so a
  program that wants its last screen kept must look before releasing.
- The SD card's contents list (where the card's games are described) needs the golddigger lines.

## Phase 2

- **Music, pause, high scores, small animations**: done (2026-12-31), the next section.
- **More levels**: done, 9 to 20.
- **A level editor** and a PC-side checker: done (`gdedit`, `tools/check.js`). Left out: putting the levels in another order.
- **Polish**:
  - Joystick or SNES pad support through lib input.
  - The 2.0A board's speed for a "fast" mode.
- **Faster loading**: done, the quick start ("Starting it"). Left: the three seconds from the title to its keys on a 1.8D
  (art.txt's sprites as bytes rather than hex digits would save about one).
- **Recording from play**: `gd-record` exists. A recorded log of a real player's game could replace the steered
  logs in the replay test.
- **Smarter gloomers**: the search looks one ladder or drop ahead, so a gloomer can walk into a dead end, and
  gloomers never work together. A distance map from the miner (a breadth-first walk of the flag map), shared by all
  six, would fix that. In Forth a whole walk is some 200,000 cycles, so it would have to be spread over ticks (or
  kept up as the miner moves); the tables' way of working out the static part once would help.

## The play part (phase 2): music, pause, the ten best, small animations

Drawing, sound and menus only: the rules are as they were (one change in gdrules.fs: `points` stops the score at its
most). Emulator only so far.

### Music

Composed for this game, in MML (`music/*.mml`, the driver's score language: `play` plays them as they are on the
Hydra). D minor for the most part, low and swung: a walking bass, wooden bars, a reed, a far-off pick.

| tune | score | where | length |
|---|---|---|---|
| 1 | `title.mml`, The Gloomer's Walk | the title | 38 s, round and round |
| 2 | `start.mml`, Lamps Lit | GET READY | 1 s |
| 3, 4, 5 | `loop1.mml` Lamplight, `loop2.mml` Timber and Rope, `loop3.mml` The Deep Dark | under play, in turn by the level | 29, 34, 32 s, round and round |
| 6 | `end.mml`, Lamp Out | the game over | 7 s |
| 7 | `won.mml`, Daylight | the mine emptied | 8.5 s |

- **The chip**: channels 0-3 of the YM2151 (the effects keep 4-7). One chip, so music and effects are one list of register
  pairs a frame and one write to /dev/snd; the PSG would have been a second request, and a third inside the driver.
- **music.js** compiles the scores on the PC (hysong.js, `#rate 60`: a tick is a frame) and packs them into `music.dat`
  (6.8K): the four instruments (sent once as the game starts), then each tune as steps, "after W frames, these N register pairs",
  only the registers that change. The file's form is described at the top of music.js. There's room for 6,880 bytes.
- **The player** (gdsound.fs): `mus-step` counts a frame down and, when a step is due, moves its pairs into the
  frame's list. music.dat is read into the last 6,880 bytes of the code bank the player's own words are in (as gdrules.fs's
  `t16` is), so it's read with no bank changed and takes nothing of the dictionary; `in-bank` and `mus-fits` check it at
  load. With no music.dat the game plays without music.
- **Frames late**: the steps owed are made with the next drawn frame (`mowed`), so the time holds.
- **Loudness** (emulator, loudest 0.1 s, RMS of 32,767): the tunes under play 1,430-1,470 (mean 770-860); the effects
  3,670-4,270, the dig's scrape 1,650 (its noise 4.5 dB up from before).
- `mus-mode` picks the tune when the rules' mode changes; nothing in the rules knows of it. The music stops while the
  miner's caught and when the level's done, for their effects.

### Pause

`paused` keys every channel off and waits with no ticks run. As it ends the frame count is taken afresh, so none are
owed, and a recording has nothing of it. Esc ends the game from it, M turns the music on or off.

### The ten best

- **The file**: text beside the levels' file, a line a score: `ABC 12340 8 1` (the initials, the score, the level
  reached, the level begun at). It can be edited by hand. Lines that can't be read are passed over, and the rest sorted.
- **Fairness**: a score is only what was earned from the level begun at, so a later start has fewer points to find and needs no
  penalty; the table says it (`03-07`: begun at 3, reached 7). Each levels' file has a table of its own, named from
  it (`levels.txt`: `levels.hi`; `mine.txt`: `mine.hi`), so a player's own levels never mix with the game's.
  It is beside that file wherever it is (`/sd/0/my.box/caves`: `/sd/0/my.box/caves.hi`), and never the file itself
  (a levels' file named `x.hi`: `x.hi.hi`).
  Whatever changes `lfile` calls `hs-read` after. A game ended with Esc counts too. A tie goes below.
- **Writing**: `levels.hn` is written and closed, `levels.hi` removed, `levels.hn` renamed. The power gone at any
  point leaves one whole, and `hs-read` takes levels.hn when there's no levels.hi. Can't be written: the table is
  kept till the game's left, and the table's screen says NOT SAVED: THE CARD CAN'T BE WRITTEN.
- The card is shipped with no scores file.
- **The score's size**: kept in tens in 16 bits, so 655,350 is the most. Twenty levels give some 40,000-80,000 played
  straight through, but trapping gloomers over and over has no end, so it could be reached (an hour and a half or so
  of nothing else) and would have gone round to 0. `points` now stops there.

### The small animations

A sprite each (7-10), drawn from the rules' state, in gdscreen.fs; their images are at the end of art.txt.

- 7: the earth flying as the miner digs (three images by the dig's progress).
- 8, 9: dust as a hole closes (from the last stage of its filling, 24 frames, rising; two at once at most).
- 10: a star round the miner's head, caught (it tumbles: no longer blinks) or the level done (it jumps, arms up).
- A gloomer's eyes flash white for 24 frames when it's on the miner's row, facing it, with no wall between (`glint`:
  one gloomer looked at a frame; again only after one of them has left the row). Palette 96-111.

### What it costs (a 1.8D, emulator cycles; a frame is 59,659)

| level 8, six gloomers, the miner safe | before | now, music on |
|---|---|---|
| a replay shown, 1,440 play ticks: all tasks a frame | 40,152 | 41,162 |
| frames dropped | 0 | 0 |
| played at the keyboard, three runs of some 1,750 ticks: all tasks a frame | 51,239-51,560 | 52,242-52,636 |
| frames dropped | 5, 2, 2 | 6, 2, 2 |

Of it the music is some 730 a frame (the player and the write 350, the driver 380). The effects' stepping is now
skipped when none is under way, which pays for part of the rest. What's drawn each frame has a bank of its own (`gd-pad6`): over two
banks, the far calls dropped frames.

### Room and loading

| a 1.8D | before | now |
|---|---|---|
| dictionary free after the load (`forth`, 20,662 at start) | 5,796 | 6,218 |
| under the start script | 5,652 | 6,075 |
| `gd.fs` loaded | 46.25M cycles, 12.9 s | 59.55M, 16.6 s |
| the start script, typed to the game started | 59.35M, 16.6 s | 71.60M, 20.0 s |

(62.20M, 8.7 s, on the 2.0A.) The dictionary has more room though the words are more, as the log of keys (2,048 bytes) is now at the end of
its words' code bank (`gd-pad7`), as t16 and music.dat are at the ends of theirs: whatever saves the
compiled banks must save all 8K of each (music.dat's bytes needn't be: `snd-open` reads the file each time the game starts).

### Tests

- **gdmusic**: a replay shown with the music on and off: the same state; notes on channels 0-3 only when it's on; the
  effects the same; every channel off after, and after a THROW.
- **gdpause**: a game at the keyboard: paused (silence, no ticks, none owed), M, Esc; its recording replayed to the same
  state; initials typed, the table written.
- **gdscores**: a damaged file, sorting, ten and no more, the file written and read, the one a power cut leaves, a folder that can't be
  written, a levels' file's own table, the score's most.
