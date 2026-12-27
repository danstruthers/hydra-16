# vidscroll: the Vera X's window scrolled by the card (2026-12-26; as built, for review)

OPEN.md's W21, "Scrolling the Vera X's window is slow", and the user's "push it when the tests pass, then fix the slow
scrolling". Base 907bde5f. U31 (prom0) alone of the chips; the SD card's image is as it was.

## What was built

1. **A region that's most of the screen scrolls by VSCROLL** (modules/vid/vid.s: region_most, region_up, region_down).
   The console's map has 64 rows and the screen 60 or 30, so a row is always hidden. The few rows outside the region
   are copied a row on, and the whole picture then moves. A region that's a smaller part of the screen is copied as
   before, when that's less work. Both ways: a line feed at the bottom, ESC M at the top.
2. **vid's top row set as it starts**: `top` was left as the memory had it (195 in one run), so VSCROLL began with bits
   above the map's 64 rows. The card ignores them; nothing was seen wrong.

| A line scrolled in a console window | 1.8D | 2.0A |
|---|---|---|
| Before | about 110,000 cycles | about 150,000 |
| Now | 10,283 | 10,093 |

## Tests changed

- **vidregion** (new): 17 regions at 80x60 and 40x30, scrolled both ways past the map's end, each compared with a
  model's characters and colours; a console window's line under 25,000 cycles.
- **surf-pic** wanted VSCROLL the same at the end as at the start. A window's scroll now moves it. The test wants the
  layer's other registers unchanged, VSCROLL a whole row of the map in each screen, and the last screen's text right.
- **dq0helpless** looked for OUT on the status line only after "Everything goes black.". With the faster screen the
  status line is drawn just before it. At each fall the line standing then, or the next drawn, must say OUT.

## Tests

| | 1.8D | 2.0A |
|---|---|---|
| The whole suite | 735 of 735 | 735 of 735 |
| The game's on the Vera X (SCREEN=1) | 403 of 427 (was 400 of 428) | 421 of 427 (was 418 of 428) |
| Its tests with a late first letter | 18 (was 25) | 0 (was 7) |
| Its late lines | 90 (was 663) | 0 (was 17) |

veraplay's report gives 460 and 238 as all the game's and the system's tests. They were a list's: 36 tests weren't on
it (dq0airdead, dq0fightpace and 34 of the kernel's and the hardware checks'). They're run here, on both boards.

## Not mended (OPEN.md's W21)

1. **First letters still late on a 1.8D's Vera X**: most by less than 28%, the worst 1,830,088 cycles of 720,000.
2. **Keys typed ahead lost**: six tests on each board (dq0throwheld, dq0lookstir, dq0lookwhole, dq0keptfirst,
   dq0keptahead, dq0saveout).
3. **dq0aheadden on a 1.8D's Vera X**: a chunk isn't made ahead in time.
