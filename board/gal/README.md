# The 1.9A board's GALs

| Part | Chip | Source | Fuse map | Replaces (1.8D) |
| :--- | :--- | :--- | :--- | :--- |
| U63 | ATF22V10C | `deca.pld` | `DECA.jed` | the decode from A15-A4: U8, U9, U10, U12, U13, U14, U15, U16 (with U64); the RAMs' /WE, gated with PHI2 |
| U64 | ATF22V10C | `decb.pld` | `DECB.jed` | the selects in $FFFx, the OS ROM's, the bank registers' writes: U20, U56 and the rest of the above |
| U65 | ATF22V10C | `irq.pld` | `IRQ.jed` | the IRQ priority encoder: U17, U18 (74LS148), U44 (74F00) |
| U62 | ATF16V8B | `spi.pld` | `SPI.jed` | the SPI glue: 1.9A's 74HCT00 and 74HCT126 |

The selects are the same addresses at the same times as 1.8D's, so no software changes. A 22V10 of 10 ns or quicker
(ATF22V10C-7 or -10) and a 16V8 of 15 ns or quicker will do; the -7 gives the most margin on the RAMs' /WE, which has to
rise within the 65C02's 10 ns of address and data hold after PHI2 falls.

## Building

With WinCUPL installed in `C:\Wincupl`:

```
C:\Wincupl\Shared\cupl.exe -jaxfl -m1 -u C:\Wincupl\Shared\cupl.dl deca.pld
```

and the same for `decb.pld`, `irq.pld` and `spi.pld`. `-j` writes the `.jed`; `-x` writes the `.doc` with the
equations after minimizing. The device names are CUPL's `g22v10` and `g16v8` (the ATF parts' JEDEC files are the GAL
ones). Program the `.jed` files with any programmer that takes the ATF22V10C and ATF16V8B (a TL866II+ or T48 does).

## Checking

```
node verify.js          # the .jed fuse maps
node verify.js --doc    # the equations in CUPL's .doc files
```

Both evaluate the four parts over every input combination (2^18 for the decode pair, 2^16 for the IRQ encoder, 2^6 for
the SPI glue) against a gate-by-gate model of the 1.8D logic they replace, and print `all match`. `jedsim.js` reads a
22V10 or 16V8 (complex mode) fuse map and evaluates it at the pins.
