# The games

Programs for the Hydra-16 that aren't part of its system.  HydraOS (`../hydra-os`) builds and tests them with itself when
this folder is beside it: they're on the SD card, in `/sd/0/games`, with their shared code in a ROM chip of their own.
Without this folder HydraOS is built and tested alone, with no `gamerom.bin` and no `games/` on the card.

* **Dingus Quest Zero** (`dq0`): a text adventure in dungeons made at random, told in prose, which doesn't wait for you.
  [Its README](dq0/README.md) is a newcomer's map of it.
* **`hmchar`**: a HârnMaster character made: in C, and the same in HyForth and hylang.

## Build, run, test

From `../hydra-os`, as HydraOS is ([its README](../hydra-os/README.md)):

```
node build.js                       everything, the games too
node build.js games                 only what the games are made of, on the last whole build
node sim/run.js -i                  the Hydra's console: then /sd/0/games/dq0
node sim/test.js --near fight       the game's tests of one kind (../hydra-os/tests/TESTING.md)
node ../games/dq0/tools/soak.js     the game played at random, for faults (each tool's top says its options)
```

## What's here

| Folder or file | What |
| :--- | :--- |
| `dq0/` | Dingus Quest Zero: the screen, the keys and the words, and what all its tasks share: its documents, words and data; `tools/`, the build's steps for it, the checks and the soaks; `tests/`; `bank/`, the bank programs that make a world; `modules/`, its library in the paged ROM |
| `dq0c/` ... `dq0w/` | Its other tasks, and what runs between its dungeons ([the tasks](dq0/README.md#1-the-tasks)) |
| `themegen/`, `themec/` | What makes a dungeon's history and theme, and what compiles one |
| `hmchar/` | The character generator, in three languages |
| `lib/` | HârnMaster's rules: `c/`, `harn.h` and its sources, in the C library (`hydra.lib`) and its samples when the games are there; `forth/` and `hylang/`, `harn.fs`, `harn.hl` and `harntest.hl` on the ROM disk (without their comments: whole on the card, in `games/lib/harn`) |
| `hydraos.js` | What HydraOS is told of all this: the one file here it looks for |
| `rom.txt`, `romfs.txt`, `sdcard.txt` | The games' lines of the paged ROM's list, the ROM disk's and the SD card's |
| `where.js` | Where this folder and HydraOS's are, for the tools here |

## Another program here

A folder of `games/` with `.c` or `.s` files in it is a RAM program, built into
`../hydra-os/obj/games/NAME.hyx` with the C or the assembly SDK.  A line in `sdcard.txt` puts it on the card:

```
games/NAME  ../hydra-os/obj/games/NAME.hyx
```

A program can have more: a `make.js` for data of its own, a module in the game ROM chip (a line in `rom.txt`), tests
(`dq0/tests/tests.js`), or steps in the build.  `hydraos.js` says where each is, and the top of
`../hydra-os/tools/addon.js` what each may be.  HydraOS names nothing that's here, so something new needs no change there.
