# Hydra-16 V1.9A: what changed from 1.8D

Two things:

* **The SPI bus can run through the VIA's shift register** (CB1 its clock, CB2 its data) in both directions, as well as
  bit-banged on port B as before. A byte takes about 16 PHI2 cycles in the shift register, against some 130-170
  bit-banged. With CA2 left as an input (as at reset), the SPI is wired as 1.8D's.
* **GALs replace the glue logic:** the address decode, the IRQ priority encoder and the SPI glue are four programmable
  parts (three ATF22V10C, one ATF16V8B) in place of thirteen TTL chips. They give the same selects at the same
  addresses and the same IRQ priorities and vectors, so the same ROMs and software run on both boards. The RAMs' /WE is
  now gated with PHI2.

Everything else is 1.8D's.

## The GALs

The sources, fuse maps and a checker are in `gal/` (see `gal/README.md`).

| Part | Chip | Source | Sheet | Replaces (1.8D) |
| :--- | :--- | :--- | :--- | :--- |
| U63 | ATF22V10C | `deca.pld` | AddressDecode | the decode from A15-A4 and PHI2: U8, U9 (74LS260), U10 (74F20), U12 (74F86), U13 (74F32), U14 (74F30), U15 (74F00), U16 (74F32), U20 (74F138); also drives `RWB_M` |
| U64 | ATF22V10C | `decb.pld` | AddressDecode | with U63: the selects in $FFFx, the OS ROM's select and the bank registers' write strobes, and U56 (74F32) |
| U65 | ATF22V10C | `irq.pld` | IRQ_P_E | the IRQ priority encoder: U17, U18 (74LS148) and U44 (74F00) |
| U62 | ATF16V8B | `spi.pld` | SPI | the SPI glue (a 74HCT00 and a 74HCT126 in the first 1.9A draft) |

`node gal/verify.js` checks each fuse map over every input combination against a gate-by-gate model of the 1.8D logic it
replaces (2^18 cases for the decode pair, 2^16 for the IRQ encoder, 2^6 for the SPI glue).

**Parts gone:** U8, U9, U10, U12, U13, U14, U15, U16, U17, U18, U20, U44 and U56, and the capacitors C17, C18, C20, C21,
C22 and C72. C13 and C16 (AddressDecode) stay as U63's and U64's decoupling, C59 (IRQ_P_E) as U65's, and C94 (SPI) is
U62's.

### Signals

* **U63** makes `nIO_S`, `nBRA_S` and `nBRO_S` (as U8-U16 did), and three partial selects that only U64 uses: `nROMH`
  (PHI2 high, $E000-$FEFF), `nSYS` (PHI2 high, $FFF0-$FFFF) and `nZPW` (a write to $0000-$000F, PHI2 high).
* **U64** makes `nOSR_S`, `nFFF0_S`-`nFFF3_S`, `nFFFE_S` and `nFFFF_S` (as U20 and U56 did) and `nZPR0_W` and `nZPR1_W`,
  the bank registers' write strobes on ZPMirrorRAM (U16's units 2 and 4 in 1.8D). Its spare inputs are tied low; pin 14
  is unused.
* **U65** takes `nIRQ0`-`nIRQ15` and gives `IRQ` (high while any line is asserted, as U44 gave it) and `IRQE0`-`IRQE3`,
  the vector index (the most urgent line's number XOR 7), into U45 (74F157) as U17's and U18's outputs went.
* **U62** (SPI): `SPI_CLK = VIA_SCLK AND CB1`; `SPI_MOSI` is `VIA_MOSI` while `SPI_DIR` is high, else CB2;
  `MISO_BUF` (to CB2 through R36) is `SPI_MISO`, driven only while `SPI_DIR` is high.
* **U22**'s !A0 and !A3 outputs are unused now (no-connect marks). U22 still inverts RWB, DMAB, PHI2 and IRQ.
* **U11C and U11D** (74ACT08) are spares: inputs to GND, outputs unconnected.
* **`nIOP15_S`**, U19's last output, went to U16 in 1.8D only to be ORed away. It is a dangling label now, kept for a later
  I/O device.
* The address lines reach U63 and U64 as they reached the 1.8D chips: A15-A4 by local labels off the `A[0..15]` bus, A3-A0
  by global labels.

### The RAMs' /WE

In 1.8D, `RWB_M`, the RAMs' /WE (U7, U25, U27, U28, U29 and the memory card's J1 pin 13), was RWB through U61B (74F125).
Now U63 drives it directly: `/WE = NOT (PHI2 AND NOT RWB)`, so a write happens only while PHI2 is high and the address
is stable. U61B is a spare (input to GND, output unconnected).

The 65C02 holds the address and data for 10 ns after PHI2 falls (tAH, tDHW), and /WE has to be back high by then. An
ATF22V10C-7 (7.5 ns) does that with some margin; a -10 is at the limit. **Fit a -7 in U63.** U64's selects come through
U63 and then U64 (15 ns with two -7s), so a -7 is the safe choice there too. U65 can be a -10 or -15, and U62 an
ATF16V8B-15 or quicker.

The memory card (`MemoryDaughterCard`) uses J1 pin 13 only as its RAMs' /WE, so it takes the gated signal unchanged.

### Levels

The GALs' outputs are TTL-level (2.4 V minimum high). Everything they drive takes that: the 74LS, 74F and 74ACT parts,
the HM628512 RAMs, the SST39SF ROMs and the W65C22N. A **W65C22S** (CMOS inputs, 0.8 VDD for a high) on CB2 would want
`MISO_BUF` checked on a scope. At so light a load the GAL's output goes close to 5 V, but that is not guaranteed.

## SPI: the new sheet (`SPI.kicad_sch`)

| Part | Value | What |
| :--- | :--- | :--- |
| U62 | ATF16V8B | `SPI_CLK`, `SPI_MOSI` and `MISO_BUF`, as above. |
| R34 | 10K | CB1 pulled up: while the shift register is off, CB1 is an input and `SPI_CLK` follows PB0. |
| R35 | 10K | `SPI_DIR` (CA2) pulled up: 1 at reset, and while a 1.8D ROM leaves CA2 an input. |
| R36 | 470 | `MISO_BUF` to CB2. Its only job is to limit the current if CB2 drives while U62 does (a software mistake). |
| R37 | 10K | `SPI_MISO` pulled up: an idle line reads 1, and U62's input never floats. |
| C94 | 100 nF | U62's decoupling. |

The ATF16V8B's inputs have TTL thresholds, so a 3.3 V card's MISO reads as a 1.

### How it works

| `SPI_DIR` (CA2) | Shift register (ACR bits 4-2) | `SPI_CLK` | `SPI_MOSI` | CB2 | |
| :--- | :--- | :--- | :--- | :--- | :--- |
| 1 | off (000) | PB0 | PB2 | `SPI_MISO` | bit-banged, as 1.8D (MISO read on PB7) |
| 1 | shift in under PHI2 (010) | CB1 | PB2 (held 1: the card is sent $FF) | `SPI_MISO` | a read |
| 0 | shift out under PHI2 (110) | CB1 | CB2 | the VIA drives it | a write |

* In both shift modes PB0 is held high, so `SPI_CLK` is CB1. CB1 idles high, so the shift register runs SPI mode 3. SD cards
  take mode 0 or 3; bit-banging stays mode 0.
* **Switching direction:** to write, take CA2 low first, then set the ACR to shift out. To read, set the ACR to shift in
  first, then take CA2 high. Done in the other order, U62 and CB2 drive each other for a moment, through R36.
* **Switching between bit-banging and the shift register:** do it only with every device deselected (PB1 high). Bit-banging
  leaves PB0 low, and PB0 going high is a rising edge on `SPI_CLK`.
* Card start-up (400 kHz or less) can stay bit-banged, or use the T2-controlled shift modes (001, 101).
* A full-duplex device, one that answers during the bits it is still being sent (an MCP3008-style ADC), still works
  bit-banged.

### Wiring

* U2's PB0 is `VIA_SCLK` and its PB2 `VIA_MOSI`, both only into the SPI sheet. `SPI_CLK` and `SPI_MOSI` are U62's
  outputs.
* U2's CB1 and CB2 (unconnected in 1.8D) go to the SPI sheet.
* U2's CA2 is `SPI_DIR`. It no longer goes to the user port: **J27 pin 12 and J28 pin 11 are unconnected** (no-connect
  marks on Connectors).
* `SPI_MISO` still goes to PB7.
* Every sheet's revision is 1.9A. The root sheet has an SPI box, between SharedMemory and FFF_Registers.

## Checked

* The netlist differs from 1.8D's only by the changes above, checked net by net (every kept part's pins keep their
  partners; each GAL pin is on the net it should be on).
* ERC: 121 messages against 1.8D's 127. Gone: CB1's and CB2's dangling labels and CB1's undriven pin (the SPI), and the
  `nIOB12_S` and `nIOB13_S` dangling labels and U8's and U9's library mismatches (the decode). New: the `nIOP15_S`
  dangling label (above). None names U62-U65.

## Not changed

* **The PCB** (`hydra-16.kicad_pcb`) isn't updated. In KiCad, *Tools > Update PCB from Schematic* removes the parts listed
  above and brings in U62 (DIP-20), U63, U64 and U65 (DIP-24), R34-R37 and C94, to be placed and routed, with C13, C16
  and C59 moved next to U63, U64 and U65. It also removes J27 pin 12's and J28 pin 11's track to CA2. The BOM
  (`hydra-16-1.8D.csv`) comes from the PCB, so it is made again after that.
* **SPI timing:** at 7.16 MHz a shift-register bit is 2 PHI2 cycles (280 ns), and the card's MISO has to reach CB2 in
  time for the VIA's shift-in set-up: the clock out through U62, the card, and MISO back through U62 and R36. That should
  leave a good margin, but check it on a scope at 7.16 MHz with the card on its cable. If it is short, the T2-controlled
  modes are slower but use the same wiring.

## Software

Nothing has to change: the decode and the IRQs are 1.8D's, and with CA2 an input the SPI is 1.8D's too. To use the shift
register:

* **The storage driver** needs a shift-register path for reads and writes. It must also find out whether the board has
  one. CB1 and CB2 float on a 1.8D board, so a check that just reads the shift register isn't safe. One way: after the
  card starts (bit-banged), send CMD8 bit-banged and read its five-byte answer ($01 $00 $00 $01 $AA) through the
  shift register. Only a 1.9A board gives it back.
* **gpio** must stop offering `ca2 0` / `ca2 1` / `ca2 in` on a 1.9A board: CA2 is the SPI's direction now. Driving it low
  while something is bit-banged would hand `SPI_MOSI` to CB2.
* **The emulator** would need the VIA's shift register and the SPI glue to test a 1.9A path.
* **The docs:** `docs/02-hardware/devices.md` says CB1 and CB2 aren't brought out and lists CA2 on J27 pin 12;
  `docs/04-drivers/gpio.md` describes the `ca2` commands; `docs/02-hardware/architecture.md` says the board has no
  programmable logic and lists the TTL decode chips.
