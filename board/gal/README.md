# The board's GALs (2.0A)

| Part | Chip | Source | Fuse map | Replaces (1.8D), or what it does |
| :--- | :--- | :--- | :--- | :--- |
| U8 | ATF22V10C-7 | `deca.pld` | `DECA.jed` | the decode from A15-A4: 1.8D's U8, U9, U10, U12, U13, U14, U15, U16 (with U9); the RAMs' /WE, gated with PHI2 (1.8D's U61B); the data transceiver U20's direction (U11B's, but held after PHI2 falls in a write until RWB rises, so U20 drives D through the write's hold) |
| U9 | ATF22V10C-7 | `decb.pld` | `DECB.jed` | the selects in $FFFx (`nVEC_S`, $FFFE-$FFFF, for the vector SRAM U46, in place of 1.8D's `nFFFE_S` and `nFFFF_S`), the OS ROM's, the bank registers' writes: 1.8D's U20, U56 and the rest of the above; the RAMs' /OE, gated with PHI2 (1.8D's U61C); the FFF registers' write strobes (`nFFF0_W`-`nFFF3_W`, the 74F543s' /LEAB) and read select (`nFFFR_S`: on 2.0A $FFF4 too, the switch register, which U26A splits off on A2; U26B's enable), in place of 1.8D's `nFFF0_S`-`nFFF3_S` and U57's NOR gates (74F02) |
| U10 | ATF22V10C | `irq.pld` | `IRQ.jed` | the IRQ priority encoder: 1.8D's U17, U18 (74LS148), U44 (74F00); `DMA` from `DMAB` (pins 17 and 23), and `nIRQ` low while any line is asserted (U45's select, and IRQB through U11B): 1.8D's U22 (74ACT240) sections |
| U47 | ATF22V10C | `spi.pld` | `SPI.jed` | the SPI glue: 1.9A's 74HCT00 and 74HCT126; and a copy of the VIA's ACR bit 4, latched from the bus, for the shift register's direction; the CPU's RWB onto the bus, off during DMA (1.8D's U61A, a 74F125); PHI1, PHI2 inverted (pin 20, to the slots through R27: 1.8D's U22 section) |
| U29 | ATF22V10C-7 | `clk.pld` | `CLK.jed` | new in 2.0A: the clocks, from Y1's 14.31818 MHz (in place of 1.9A's U22, a 74ACT161, and its speed jumpers J5-J8; J5 is now *slot 0 fast*): PHI2 for the CPU (through U11), the memory and the slots, 7.16 MHz, holding a slow access ($FF10-$FFEF but slot 0's ports with J5) to one 3.58 MHz cycle, or 3.58 MHz in slow mode (W7) and DMA; PHI1, PHI2 inverted; VIA_PHI2, the VIA's steady 7.16 MHz; IO_PHI2, the ACIA's steady 3.58 MHz; SND_CLK_SRC; and VIA_EN, the VIA's CS1 (see PLAN-2.0A-CLOCK.md) |
| U27 | ATF22V10C-7 | `mem.pld` | `MEM.jed` | new in 2.0A: the BIOS ROM's address, U6's A12-A18 ($F000-$FFFF always the ROM's first 4K, page 0; $E000-$EFFF the 4K page W0-W6 pick, 1-127); and the memory slots' /OE and /WE (`nWOE`, `nWWE`: a read or a write of $8000-$9FFF while PHI2 is high) |

On 2.0A, with the clock GAL U29: U8's nIO_S (pin 23) is ports 1-14 only, $FF10-$FFEF, and its pin 22 is nIOU,
$FF00-$FFEF not gated (U29's slow-access decision, the VIA's CS2B, U47); its nROMH_S and nSYS_S are not gated, and U9
gates OSR, FFFR and VEC with PHI2 instead (one GAL delay from PHI2 to the OS ROM's /OE). U47 runs on VIA_PHI2, takes
U29's VIA_EN (pin 3, active high) and nIOU (pin 20) for the VIA's select, and no longer makes PHI1.

The selects are the same addresses as 1.8D's, so no software changes. They are gated with PHI2 as 1.8D's were, but for
the banked RAMs' (`nBRA_S`), which follows the address: their writes are timed by the gated /WE, as the task RAM's are.
On 2.0A U8's pin 22 is `nIOU`, not `nBRA_S`: the memory slots' selects come from the RAM bank register alone (U23's
~E0 is on GND), and U27's `nWOE` and `nWWE` time each access. The BIOS ROM's 4K pages are a software change (1.9A's
W0-W5 paged all of $E000-$FFFF, 8K at a time).
**U8 and U27 must be ATF22V10C-7s** (DIP: -7PX): the RAMs' /WE, on some 150 pF, has to rise within the 65C02's 10 ns of
address and data hold after PHI2 falls. **U9 must be a -7 too:** the FFF registers (74F543s) close on its write
strobes, which rise one GAL delay after PHI2 falls (7.5 ns at most, on one input), and the 543 wants the data held up
to 3 ns after that: inside the 65C02's 10 ns. And the RAMs' /OE, low only for a read while PHI2 is high (so no two RAMs
drive the bus as the address changes), has to let their data reach the CPU before PHI2 falls. U10 and U47 -10 or -15
(a card that times anything off PHI1 would want U47 a -7 or -10: PHI1 lags PHI2's edges by U47's delay); one part for
all six: -7PX. **U29 must be a -7**: its outputs are clocks, and at 7.16 MHz it has some 8 ns to spare deciding a
slow access.

U47's latch (`SR_OUT`, pin 19) takes D4 while the CPU writes the ACR ($FF0B) with PHI2 high and holds it after PHI2
falls, as the VIA does; RESB clears it, as the VIA's reset clears the ACR. Consensus terms keep it, and `SPI_MOSI`, free
of static hazards.

U47 also drives RWB (pin 18) from the CPU's `P_RWB` (pin 17) while `DMAB` (pin 16) is high, and lets go of it
while a DMA master has the bus, as 1.8D's U61A did; R18 pulls RWB up then. Its delay (7.5 ns at most for a -7) is
some 1.5 ns more than the F125's, against an RWB that settles some 30 ns before PHI2 rises.

## Building

With WinCUPL installed in `C:\Wincupl`:

```
C:\Wincupl\Shared\cupl.exe -jaxfl -m1 -u C:\Wincupl\Shared\cupl.dl deca.pld
```

and the same for `decb.pld`, `irq.pld`, `spi.pld`, `mem.pld` and `clk.pld`. `-j` writes the `.jed`; `-x` writes the `.doc` with the
equations after minimizing (`-m1` keeps the consensus terms). The device name is CUPL's `g22v10` (the ATF part's JEDEC
files are the GAL ones). Program the `.jed` files with any programmer that takes the ATF22V10C (a TL866II+ or T48 does).

## Checking

```
node verify.js          # the .jed fuse maps
node verify.js --doc    # the equations in CUPL's .doc files
```

Both evaluate the five parts over every input combination and print `all match`: the decode pair (2^19, U8's `DDIR`
fed back as an input; U9's FFF reads through U26A and U26B, and 2.0A's $FFF4) and the IRQ encoder (2^16) against a gate-by-gate model of the 1.8D logic they replace (and 1.9A's
held `DDIR`), the SPI glue (2^17, its latch's state fed
back as an input) against the VIA's ACR as the VIA keeps it, and its RWB buffer against 1.8D's; and U27 (2^13) against the ROM's pages (page 0 fixed at $F000, page W at $E000) and the window's
strobes. On the fuse maps, `verify.js` also checks that `DDIR`, the SPI's
latch and `SPI_MOSI` have no static hazard: for each change of one input that leaves the output 1, one product term is
true before and after. And it runs U29's fuse map tick by tick (with or without `--doc`): some 40,000 CPU cycles of
random accesses with J5 on and off, W7 changing, DMA in and out, slow mode, and power-up from every state of its
registers, checking each clock's shape, each fast and slow cycle, and that the VIA sees exactly one access in each of
its cycles, its select held past its clock's fall (PLAN-2.0A-CLOCK.md has the list). `jedsim.js` reads a 22V10 fuse
map and evaluates it at the pins, its registers too (`g22v10seq`: a registered macrocell feeds back its /Q).
