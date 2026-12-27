# The IDML tour

Test pages for all that `textsurf` and `surf` can show. Each says what you ought to see, so that you can tell when it
isn't so. They're written to be read as well: press `t` on any of them, or open the files.

`textsurf` shows them on any terminal; `surf` on the Vera X's screen, with their pictures and the mouse.

## To open them

**From the SD card**: HydraOS's card has them, and so does the emulator in a browser (`hydra-os/bin/hydra-16.html`):

    textsurf /sd/0/pages
    surf /sd/0/pages
    surf /sd/0/pages/gallery

The rest of this is for the folder itself, to change the pages or to try those of a host, which aren't on the card.

**In the emulator**, from the repository's top:

    node hydra-os/sim/run.js -i --vera --smc --view --grid --pc-dir hydra-os/sdk/idml

Your terminal is its serial console: press Enter there for a shell. The Vera X's screen is at http://localhost:8016,
with a shell of its own: click on it and type.

**On a board**, whose serial port is COM3, say:

    node hydra-os/sim/tools/hydrapc.js COM3 hydra-os/sdk/idml

**Make the line faster first**: it starts at 9600 baud, and a page takes ten seconds or more at that, but two to four at
115200. At the terminal:

    echo b115200 >/dev/serctl

On a board, then quit `hydrapc.js` with Ctrl-A x, and start it again with `--baud 115200`.

Either way the folder is `/pc` on the Hydra. On the terminal, and then on the Vera X's screen:

    textsurf /pc/index.idml
    surf /pc/index.idml

`?` has the keys, and `q` ends it.

**The page on a host** and the guest book need one, on the PC, while the PC carries the grid (both commands above do):

    node hydra-os/sdk/idml/host.js

Then they're at `localhost/host.idml`, and all the others are at `localhost` too.

## What's what

| Page | Has |
| :-- | :-- |
| `index` | The contents |
| `text`, `blocks` | Styles, characters, headings, paragraphs, quotes, lists, tables |
| `links` | Every kind of link, and every way for one to fail (`room/` and `place/` are what they lead to) |
| `inputs` | Texts, checks, buttons, forms |
| `pictures` | BMX files of 1, 2, 4 and 8 bits, and five that can't be shown |
| `gallery/` | Six scenes, each in four colours and in 240; one picture in the four depths; eight patterns; three as big as the screen |
| `long` | 200 paragraphs, with four needles to find |
| `looks`, `layout`, `colours`, `night` | Every property of a look, blocks side by side, palettes |
| `yours` | A reader's own looks and code, for `/sram/grid` (`yours/`) |
| `elements`, `events`, `waits` | What a page's code can do |
| `faults` | Mistakes, and code that has to be stopped (`faults/`) |
| `oxo` | A game |
| `host`, `guests` | The grid's five verbs, and forms that a program answers |

`tour.idml` has the looks they share. `pics.js` made the pictures, `gallery/pics.js` the gallery's (`gallery/scenes.js` has the scenes), and `host.js` is the host: a program of 9P on port 4743,
for this PC alone. Its pages are the files as they are now, so you can change one and press `r`.

## Writing pages for a real board

A page's code has ten seconds for each run, and a Hydra-16 of 3.6 MHz does half as much in them as one of 7.2. There,
a line of `~code` with an `on` takes about a tenth of a second, `set-value` two or three (the whole page is laid out and drawn again), and
`idml-read` two or three. So a page that asks for many events does it a few at a time, each lot in an `(after 0 ...)`, which has a run of its own,
and one that shows what's happening gathers it for a moment and sets it once: `events.idml` shows both. A page that does too much is stopped, and says `Out of time`.
