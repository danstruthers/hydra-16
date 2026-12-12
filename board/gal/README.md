# The 1.9A board's GALs

| Part | Chip | Source | Fuse map | Replaces (1.8D) |
| :--- | :--- | :--- | :--- | :--- |
| U8 | ATF22V10C-7 | `deca.pld` | `DECA.jed` | the decode from A15-A4: 1.8D's U8, U9, U10, U12, U13, U14, U15, U16 (with U9); the RAMs' /WE, gated with PHI2 (1.8D's U61B); the data transceiver U20's direction (U11B's) |
| U9 | ATF22V10C-7 | `decb.pld` | `DECB.jed` | the selects in $FFFx (`nVEC_S`, $FFFE-$FFFF, for the vector SRAM U46, in place of 1.8D's `nFFFE_S` and `nFFFF_S`), the OS ROM's, the bank registers' writes: 1.8D's U20, U56 and the rest of the above; the RAMs' /OE, gated with PHI2 (1.8D's U61C) |
| U10 | ATF22V10C | `irq.pld` | `IRQ.jed` | the IRQ priority encoder: 1.8D's U17, U18 (74LS148), U44 (74F00) |
| U47 | ATF22V10C | `spi.pld` | `SPI.jed` | the SPI glue: 1.9A's 74HCT00 and 74HCT126; and a copy of the VIA's ACR bit 4, latched from the bus, for the shift register's direction; the CPU's RWB onto the bus, off during DMA (1.8D's U61A, a 74F125) |

The selects are the same addresses as 1.8D's, so no software changes. They are gated with PHI2 as 1.8D's were, but for
the banked RAMs' (`nBRA_S`), which follows the address: their writes are timed by the gated /WE, as the task RAM's are.
**U8 must be an ATF22V10C-7** (DIP: -7PX): the RAMs' /WE, on some 150 pF, has to rise within the 65C02's 10 ns of
address and data hold after PHI2 falls. U9 should be a -7 too: the RAMs' /OE, low only for a read while PHI2 is
high (so no two RAMs drive the bus as the address changes), has to let their data reach the CPU before PHI2 falls.
U10 and U47 -10 or -15; one part for all four: -7PX.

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

and the same for `decb.pld`, `irq.pld` and `spi.pld`. `-j` writes the `.jed`; `-x` writes the `.doc` with the
equations after minimizing (`-m1` keeps the consensus terms). The device name is CUPL's `g22v10` (the ATF part's JEDEC
files are the GAL ones). Program the `.jed` files with any programmer that takes the ATF22V10C (a TL866II+ or T48 does).

## Checking

```
node verify.js          # the .jed fuse maps
node verify.js --doc    # the equations in CUPL's .doc files
```

Both evaluate the four parts over every input combination and print `all match`: the decode pair (2^18) and the IRQ
encoder (2^16) against a gate-by-gate model of the 1.8D logic they replace, the SPI glue (2^17, its latch's state fed
back as an input) against the VIA's ACR as the VIA keeps it, and its RWB buffer against 1.8D's. On the fuse maps, `verify.js` also checks that the SPI's
latch and `SPI_MOSI` have no static hazard: for each change of one input that leaves the output 1, one product term is
true before and after. `jedsim.js` reads a 22V10 fuse map and evaluates it at the pins.
