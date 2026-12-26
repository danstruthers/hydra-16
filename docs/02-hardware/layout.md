# The board layout

Where everything is on each board.  The drawings and the tables are made from the PCB files by
`node docs/build/layout.js`: don't edit them by hand.

## Reading the drawings

* **The board** is drawn from its outline (the PCB's Edge.Cuts layer), seen from the front (the component side), with
  its top left corner at 0, 0.  The memory card has parts on both sides: it's drawn twice, its front and, below it, its
  back as seen when the card is turned over.
* **Each part** is the box its footprint's courtyard takes up, labelled with its reference: **ICs** dark grey,
  **connectors** light grey, **passive parts** (resistors, capacitors, the oscillators and the crystal) tan, anything
  else (the fuses, the battery holder) blue.  A part on the back of a board drawn once is drawn faint, with a dashed
  edge.
* **The labels** in pale yellow are the board's own silkscreen: the names of its areas ("Banked RAM ($8000-$9FFF)",
  "T Register ($FFF0)", the paged ROM's banks).
* **In the tables**, a part's place is its centre in millimetres from the top left corner (x across, y down), its side,
  and how far it's turned.  To find a part on the board, look it up in the table, then measure, or find it in the
  drawing: the references are there too, and a browser's search finds them in the SVG.

The drawings are SVG files beside this page; open one on its own to zoom in.

## Contents

1. [The main board](#the-main-board)
2. [The connectors and jumpers](#the-connectors-and-jumpers): [the memory slots](#the-memory-slots), [the switch
   register's header](#the-switch-registers-header-j8)
3. [The memory card](#the-memory-card)
4. [The bus breakout card](#the-bus-breakout-card)
5. [1.8D's memory daughter cards](#18ds-memory-daughter-card-through-hole), [surface
   mount](#18ds-memory-daughter-card-surface-mount)

---

## The main board

![The Hydra-16 main board, 2.0A](layout-main.svg)

The board's areas:

* **The top edge** is the back panel: the serial port (J3) and the audio jack (J26) stand over it.  Below them, the
  serial chips (U3, U5), the sound chips and the mixer (U38, U41, U42, IC1).
* **The top left** is the six slots, slot 5 (J17) at the edge and slot 0 (J12), the Vera X's, innermost, with F1 (the
  slots' +3.3 V fuse) beside slot 0.
* **The top middle** is the CPU (U1), its buffers (U18, U20, U44), the clocks (Y1 and the clock GAL U29, with J5, *slot
  0 fast*, beside U29; Y2, the ACIA's oscillator), U11, and F3 (the slots' +12 V fuse) by U5.
* **The right edge** is the SPI headers (J18 at the bottom, up to J25), the VIA (U2) with the SPI's GAL (U47) and its
  header J27 (and F2), the ATX connector (J11), the reset supervisor (U43) and the front panel (J10).  No case standoff
  goes under J11: the silkscreen says so.  Left of J11 is the time chip (U22) with its crystal (Y3, between C100 and
  C101) and the battery holder (BT1).
* **The middle** is the pseudo-registers (U12-U15, each labelled: `T`, `U`, `V`, `W`), the decoding (U8, U9; U19 and
  U10 below the slots), the bank registers (U16 and U17, "RAM Bank Selector"; U39 and U40, "ROM Bank Selector") and the
  vector RAM (U46, with U45), with the BIOS ROM (U6, "O/S ROM") and its paging GAL (U27).
* **The left edge, below the six slots,** is the switch register: its header (J8) at the edge, RN5 and U28.  Beside them
  are the memory slots' logic: U25, U21, U26 and U23.
* **The bottom** is the memory: the four memory slots at the left, memory slot 3 (J7) at the edge and memory slot 0
  (J1) innermost, labelled "M Slot 0" to "M Slot 3"; the task RAM (U7); and the eight paged ROMs, each labelled with
  its banks.

On a 1.8D board the areas are much the same, with 1.8D's chips: the shared RAM's four chips and the memory card
connectors (J1, J2) are where the memory slots are, and the clock jumpers (J5-J8) are in a row by Y1 ([the
quirks](quirks.md) say which).

<!-- layout:main:begin -->

The board is 304.8 mm wide and 243.8 mm high; a part's place is its centre, in millimetres from the board's top left corner (x across, y down), seen from the front.

| Part | Value | x | y | Side | Turned |
| :--- | :---- | --: | --: | :--- | --: |
| BT1 | CR2032 | 255.8 | 149.3 | front |  |
| C1 | 104 (100 nF) | 158.1 | 49.6 | front | 270° |
| C2 | 104 (100 nF) | 259.9 | 78.9 | front | 270° |
| C3 | 104 (100 nF) | 234.6 | 72.3 | front | 90° |
| C4 | 105 (1 µF) | 218.3 | 18.4 | front | 180° |
| C5 | 104 (100 nF) | 177.8 | 63.8 | front | 180° |
| C6 | 104 (100 nF) | 268.4 | 76.2 | front | 90° |
| C7 | 105 (1 µF) | 204.3 | 18.4 | front |  |
| C8 | 105 (1 µF) | 212.4 | 18.4 | front | 180° |
| C9 | 105 (1 µF) | 222.9 | 24.5 | front | 270° |
| C10 | 105 (1 µF) | 219.5 | 32.6 | front | 180° |
| C11 | 104 (100 nF) | 243.8 | 23.4 | front |  |
| C12 | 104 (100 nF) | 111.8 | 184.7 | front | 180° |
| C13 | 104 (100 nF) | 243.8 | 4.3 | front |  |
| C14 | 104 (100 nF) | 194.9 | 57.1 | front | 270° |
| C15 | 104 (100 nF) | 129.5 | 93.2 | front | 180° |
| C16 | 104 (100 nF) | 246.5 | 18.5 | front |  |
| C17 | 476 (47 µF) | 29.6 | 10.2 | front |  |
| C18 | 476 (47 µF) | 154.9 | 90.6 | front | 90° |
| C19 | 476 (47 µF) | 160.2 | 237.4 | front |  |
| C20 | 476 (47 µF) | 19.7 | 152.7 | front | 90° |
| C21 | 106 (10 µF) | 234.8 | 26.7 | front | 180° |
| C22 | 106 (10 µF) | 263.3 | 21.4 | front | 90° |
| C23 | 104 (100 nF) | 31.8 | 132.8 | front |  |
| C24 | 104 (100 nF) | 76.2 | 175.2 | front | 180° |
| C25 | 104 (100 nF) | 114.3 | 145.3 | front |  |
| C26 | 104 (100 nF) | 119.7 | 50.8 | front | 90° |
| C27 | 104 (100 nF) | 84.4 | 158.4 | front | 180° |
| C28 | 104 (100 nF) | 51.4 | 131.8 | front |  |
| C29 | 104 (100 nF) | 223.5 | 158.3 | front | 180° |
| C30 | 104 (100 nF) | 177.7 | 161.7 | front |  |
| C31 | 104 (100 nF) | 56.2 | 228.9 | front | 90° |
| C32 | 104 (100 nF) | 208.3 | 161.8 | front |  |
| C33 | 104 (100 nF) | 53.3 | 198.0 | front | 270° |
| C34 | 104 (100 nF) | 46.5 | 160.4 | front |  |
| C35 | 104 (100 nF) | 192.4 | 71.5 | front |  |
| C36 | 104 (100 nF) | 41.9 | 148.0 | front | 180° |
| C37 | 104 (100 nF) | 162.8 | 25.6 | front | 270° |
| C38 | 104 (100 nF) | 219.7 | 184.6 | front | 180° |
| C39 | 104 (100 nF) | 128.3 | 184.7 | front |  |
| C40 | 104 (100 nF) | 236.3 | 184.5 | front |  |
| C41 | 104 (100 nF) | 149.9 | 184.7 | front |  |
| C42 | 104 (100 nF) | 171.5 | 184.7 | front |  |
| C43 | 104 (100 nF) | 257.9 | 184.5 | front |  |
| C44 | 104 (100 nF) | 193.1 | 184.7 | front |  |
| C45 | 104 (100 nF) | 279.5 | 184.7 | front |  |
| C46 | 104 (100 nF) | 174.3 | 55.0 | front |  |
| C47 | 104 (100 nF) | 160.0 | 83.3 | front | 180° |
| C48 | 104 (100 nF) | 119.8 | 82.5 | front | 90° |
| C49 | 475 (4.7 µF) | 278.9 | 40.7 | front | 270° |
| C50 | 332 C0G (3.3 nF) | 264.0 | 27.8 | front | 180° |
| C51 | 107 (100 µF) | 285.8 | 144.7 | front | 90° |
| C52 | 332 C0G (3.3 nF) | 264.0 | 31.0 | front | 180° |
| C53 | 107 (100 µF) | 285.8 | 133.3 | front | 90° |
| C54 | 107 (100 µF) | 285.7 | 167.6 | front | 90° |
| C55 | 107 (100 µF) | 285.7 | 156.2 | front | 90° |
| C56 | 107 (100 µF) | 285.7 | 176.5 | front | 270° |
| C57 | 104 (100 nF) | 164.4 | 146.1 | front | 90° |
| C58 | 104 (100 nF) | 259.8 | 47.0 | front | 270° |
| C59 | 227 NP (220 µF) | 266.1 | 13.2 | front |  |
| C60 | 104 (100 nF) | 275.6 | 43.6 | front | 270° |
| C61 | 104 (100 nF) | 247.6 | 37.5 | front |  |
| C62 | 104 (100 nF) | 54.2 | 119.4 | front | 180° |
| C63 | 104 (100 nF) | 160.8 | 148.6 | front | 270° |
| C64 | 104 (100 nF) | 190.6 | 30.6 | front | 270° |
| C65 | 227 NP (220 µF) | 297.9 | 13.4 | front | 90° |
| C66 | 104 (100 nF) | 198.5 | 130.8 | front | 90° |
| C67 | 104 (100 nF) | 135.5 | 113.1 | front | 270° |
| C68 | 104 (100 nF) | 160.8 | 113.0 | front | 270° |
| C69 | 104 (100 nF) | 162.6 | 93.2 | front |  |
| C70 | 104 (100 nF) | 222.6 | 129.5 | front | 90° |
| C71 | 104 (100 nF) | 119.8 | 55.8 | front | 270° |
| C72 | 476 (47 µF) | 56.8 | 35.6 | front | 90° |
| C73 | 104 (100 nF) | 115.6 | 35.6 | front | 90° |
| C74 | 104 (100 nF) | 16.5 | 35.6 | front | 90° |
| C75 | 106 (10 µF) | 264.7 | 39.1 | front | 180° |
| C76 | 470 C0G (47 pF) | 242.6 | 37.5 | front | 180° |
| C77 | 471 C0G (470 pF) | 237.8 | 16.4 | front |  |
| C78 | 471 C0G (470 pF) | 238.5 | 10.0 | front | 90° |
| C79 | 226 (22 µF) | 263.5 | 45.1 | front |  |
| C80 | 226 (22 µF) | 269.9 | 5.7 | front | 180° |
| C81 | 103 (10 nF) | 292.1 | 206.4 | front | 90° |
| C82 | 104 (100 nF) | 261.1 | 125.1 | front | 270° |
| C83 | 104 (100 nF) | 101.1 | 30.4 | front | 90° |
| C84 | 104 (100 nF) | 100.7 | 96.5 | front | 270° |
| C85 | 104 (100 nF) | 80.8 | 30.4 | front | 90° |
| C86 | 104 (100 nF) | 80.4 | 96.5 | front | 270° |
| C87 | 104 (100 nF) | 60.5 | 25.4 | front | 270° |
| C88 | 104 (100 nF) | 60.2 | 96.6 | front | 270° |
| C89 | 104 (100 nF) | 40.1 | 30.4 | front | 90° |
| C90 | 104 (100 nF) | 39.9 | 96.5 | front | 270° |
| C91 | 104 (100 nF) | 19.8 | 30.5 | front | 90° |
| C92 | 104 (100 nF) | 19.7 | 96.5 | front | 270° |
| C93 | 104 (100 nF) | 13.0 | 30.6 | front | 90° |
| C94 | 104 (100 nF) | 13.1 | 96.6 | front | 270° |
| C95 | 476 (47 µF) | 159.4 | 45.1 | front |  |
| C96 | 104 (100 nF) | 158.1 | 40.0 | front |  |
| C97 | 476 (47 µF) | 125.1 | 21.0 | front |  |
| C98 | 104 (100 nF) | 131.4 | 22.9 | front |  |
| C99 | 104 (100 nF) | 251.2 | 150.9 | front | 90° |
| C100 | 5R6 C0G (5.6 pF) | 242.4 | 146.4 | front | 90° |
| C101 | 5R6 C0G (5.6 pF) | 234.3 | 146.4 | front | 180° |
| F1 | MF-RHT200 | 115.0 | 49.4 | front | 90° |
| F2 | MF-RHT070 | 274.7 | 131.8 | front | 90° |
| F3 | MF-RHT050 | 207.6 | 34.9 | front | 180° |
| H1 | MountingHole_Pad | 95.2 | 165.1 | front |  |
| H2 | MountingHole | 276.9 | 165.1 | front |  |
| H3 | MountingHole_Pad | 141.0 | 165.1 | front |  |
| H4 | MountingHole_Pad | 16.5 | 237.5 | front |  |
| H5 | MountingHole_Pad | 16.5 | 165.1 | front |  |
| H6 | MountingHole_Pad | 95.2 | 10.2 | front |  |
| H7 | MountingHole_Pad | 141.0 | 237.5 | front |  |
| H8 | MountingHole_Pad | 298.4 | 33.0 | front |  |
| H9 | MountingHole_Pad | 298.4 | 237.5 | front |  |
| H10 | MountingHole_Pad | 141.0 | 10.2 | front |  |
| H11 | MountingHole_Pad | 16.5 | 10.2 | front |  |
| IC1 | NJM4556AD | 243.8 | 15.2 | front | 90° |
| J1 | 5-5530843-4 | 44.6 | 201.4 | front | 90° |
| J2 | 5-5530843-4 | 31.9 | 201.4 | front | 90° |
| J3 | DSUB_9 | 204.0 | 11.1 | front | 180° |
| J4 | CTS | 212.0 | 53.1 | front |  |
| J5 | Slot 0 fast | 192.2 | 21.0 | front | 90° |
| J6 | 5-5530843-4 | 19.2 | 201.4 | front | 90° |
| J7 | 5-5530843-4 | 6.5 | 201.4 | front | 90° |
| J8 | Switch Register ($FFF4) | 8.8 | 153.7 | front | 180° |
| J9 | SND CT1/2 | 237.4 | 59.7 | front | 270° |
| J10 | Front Panel | 295.9 | 203.2 | front |  |
| J11 | ATX-24 | 293.4 | 178.2 | front | 90° |
| J12 | SLOT 0 | 107.8 | 63.5 | front | 270° |
| J13 | SLOT 1 | 87.5 | 63.5 | front | 270° |
| J14 | SLOT 2 | 67.2 | 63.5 | front | 270° |
| J15 | SLOT 3 | 46.9 | 63.5 | front | 270° |
| J16 | SLOT 4 | 26.6 | 63.5 | front | 270° |
| J17 | SLOT 5 | 6.2 | 63.5 | front | 270° |
| J18 | SPI Device 0 | 285.7 | 115.6 | front | 90° |
| J19 | SPI Device 1 | 285.7 | 103.0 | front | 90° |
| J20 | SPI Device 2 | 285.7 | 90.2 | front | 90° |
| J21 | SPI Device 3 | 285.7 | 77.4 | front | 90° |
| J22 | SPI Device 4 | 285.7 | 64.7 | front | 90° |
| J23 | SPI Device 5 | 285.7 | 52.0 | front | 90° |
| J24 | SPI Device 6 | 285.7 | 39.3 | front | 90° |
| J25 | SPI Device 7 | 285.7 | 26.6 | front | 90° |
| J26 | Audio Jack | 282.4 | 4.9 | front | 180° |
| J27 | VIA Port A | 278.5 | 122.0 | front | 180° |
| J28 | SP720APP | 268.7 | 122.2 | front | 180° |
| R1 | 0 (a link) | 279.1 | 27.1 | front | 270° |
| R2 | 471 (470 Ω) | 298.4 | 221.0 | front | 180° |
| R3 | 101 (100 Ω) | 263.1 | 34.3 | front | 180° |
| R4 | 103 (10K) | 259.2 | 16.1 | front | 180° |
| R5 | 103 (10K) | 229.0 | 26.7 | front | 90° |
| R6 | 101 (100 Ω) | 288.9 | 201.3 | front | 270° |
| R7 | 103 (10K) | 254.1 | 23.5 | front | 90° |
| R8 | 330 (33 Ω) | 255.7 | 13.2 | front |  |
| R9 | 330 (33 Ω) | 255.7 | 7.6 | front |  |
| R10 | 103 (10K) | 273.4 | 9.9 | front | 90° |
| R11 | 103 (10K) | 291.5 | 9.9 | front | 90° |
| R12 | 103 (10K) | 237.5 | 101.7 | front | 270° |
| R13 | 103 (10K) | 256.5 | 4.4 | front | 180° |
| R14 | 331 (330 Ω) | 222.4 | 116.2 | front | 90° |
| R15 | 473 (47K) | 222.5 | 96.5 | front | 270° |
| R16 | 330 (33 Ω) | 266.8 | 99.7 | front | 180° |
| R17 | 330 (33 Ω) | 237.5 | 120.7 | front | 270° |
| R18 | 103 (10K) | 237.5 | 136.0 | front | 90° |
| R19 | 220 (22 Ω) | 208.9 | 57.0 | front | 270° |
| R20 | 103 (10K) | 234.6 | 14.0 | front | 270° |
| R21 | 103 (10K) | 234.6 | 6.4 | front | 270° |
| R22 | 332 (3.3K) | 158.0 | 59.7 | front | 270° |
| R23 | 220 (22 Ω) | 190.2 | 57.1 | front | 270° |
| R24 | 220 (22 Ω) | 166.8 | 18.7 | front | 180° |
| R25 | 220 (22 Ω) | 166.8 | 21.8 | front | 180° |
| R26 | 220 (22 Ω) | 195.6 | 19.3 | front | 270° |
| R27 | 220 (22 Ω) | 222.9 | 119.4 | front | 180° |
| R28 | 103 (10K) | 257.8 | 23.5 | front | 90° |
| R29 | 103 (10K) | 259.1 | 4.4 | front |  |
| R30 | 103 (10K) | 212.0 | 62.6 | front | 270° |
| R31 | 103 (10K) | 195.6 | 17.1 | front |  |
| RN1 | 332 (3.3K) | 105.4 | 10.2 | front |  |
| RN2 | 332 (3.3K) | 67.3 | 114.3 | front | 180° |
| RN3 | 332 (3.3K) | 95.3 | 114.3 | front | 180° |
| RN4 | 103 (10K) | 115.6 | 115.6 | front | 270° |
| RN5 | 103 (10K) | 12.7 | 156.2 | front | 90° |
| U1 | WDC65C02S | 154.9 | 67.3 | front | 180° |
| U2 | W65C22 | 256.5 | 127.1 | front | 180° |
| U3 | W65C51 | 215.9 | 39.3 | front |  |
| U4 | 74F138 | 279.4 | 76.2 | front | 180° |
| U5 | MAX232 | 219.5 | 21.7 | front | 270° |
| U6 | SST39SF040 | 177.8 | 71.1 | front |  |
| U7 | HM628512BLP-5 | 96.5 | 188.0 | front |  |
| U8 | ATF22V10C-7 | 124.5 | 104.1 | front | 90° |
| U9 | ATF22V10C-7 | 114.3 | 156.2 | front | 90° |
| U10 | ATF22V10C | 57.1 | 127.0 | front | 90° |
| U11 | 74ACT08 | 205.7 | 62.1 | front | 180° |
| U12 | 74F543 | 209.6 | 130.8 | front | 180° |
| U13 | 74F543 | 124.5 | 113.0 | front |  |
| U14 | 74F543 | 149.9 | 113.0 | front |  |
| U15 | 74F543 | 162.6 | 104.1 | front | 90° |
| U16 | CY7C199C-15PXC | 84.4 | 147.3 | front | 270° |
| U17 | 74ACT541 | 51.4 | 142.7 | front | 90° |
| U18 | 74F541 | 130.8 | 82.5 | front | 180° |
| U19 | 74LS154 | 36.8 | 114.3 | front | 270° |
| U20 | 74ACT245 | 130.8 | 50.8 | front | 180° |
| U21 | 74F541 | 76.2 | 164.2 | front | 270° |
| U22 | MCP7940N-I/P | 240.2 | 150.4 | front |  |
| U23 | 74LS154 | 74.8 | 228.9 | front | 180° |
| U24 | 74F138 | 208.3 | 172.7 | front | 90° |
| U25 | 74ACT157 | 43.7 | 152.8 | front | 270° |
| U26 | 74F139 | 60.9 | 195.2 | front | 180° |
| U27 | ATF22V10C-7 | 187.8 | 86.0 | front | 90° |
| U28 | 74ACT541 | 41.9 | 137.2 | front | 270° |
| U29 | ATF22V10C-7 | 187.4 | 36.7 | front | 180° |
| U30 | SST39SF040 | 204.5 | 188.0 | front |  |
| U31 | SST39SF040 | 118.1 | 188.0 | front |  |
| U32 | SST39SF040 | 139.7 | 188.0 | front |  |
| U33 | SST39SF040 | 226.1 | 188.0 | front |  |
| U34 | SST39SF040 | 161.3 | 188.0 | front |  |
| U35 | SST39SF040 | 247.7 | 188.0 | front |  |
| U36 | SST39SF040 | 182.9 | 188.0 | front |  |
| U37 | SST39SF040 | 269.2 | 188.0 | front |  |
| U38 | YM2151 | 241.3 | 41.9 | front |  |
| U39 | CY7C199C-15PXC | 223.5 | 147.3 | front | 270° |
| U40 | 74ACT541 | 177.8 | 172.7 | front | 90° |
| U41 | YM3012 | 275.6 | 40.6 | front | 180° |
| U42 | TL074 | 240.0 | 34.3 | front | 90° |
| U43 | DS1813-5 | 294.5 | 192.5 | front |  |
| U44 | 74F541 | 160.0 | 72.4 | front | 270° |
| U45 | 74F157 | 149.9 | 148.6 | front |  |
| U46 | CY7C199C-15PXC | 175.3 | 146.1 | front | 180° |
| U47 | ATF22V10C | 233.7 | 129.5 | front | 180° |
| Y1 | 14.31818MHz | 181.9 | 50.5 | front | 90° |
| Y2 | 1.8432MHz | 167.6 | 34.0 | front |  |
| Y3 | 32.768kHz | 238.6 | 146.4 | front | 180° |

<!-- layout:main:end -->

---

## The connectors and jumpers

What each connector on the main board is for, and where its pins are described.  Pin 1 of each header is marked on the
silkscreen with a square pad.

| Ref | What | Its pins |
| :-- | :--- | :------- |
| J1, J2, J6, J7 | Memory slots 0-3, for the memory card (memory slot 0 is needed) | [The memory slots](#the-memory-slots), below |
| J3 | The serial port, a DE-9 female socket | [The devices](devices.md#the-acia-65c51-and-the-serial-port) |
| J4 | The ACIA's CTS: **1-2** (fit) or 2-3 (on a 1.8D board, J30) | [The devices](devices.md#the-acia-65c51-and-the-serial-port) |
| J5 | *Slot 0 fast* (fit): slot 0's ports ($FF20-$FF3F, the Vera X's) run at 7.16 MHz; off, at 3.58 MHz | [The architecture](architecture.md#clocks) |
| J9 | The YM2151's CT1 and CT2 outputs | [The devices](devices.md#the-ym2151-and-the-audio-path) |
| J10 | The front panel: reset, power switch, power LED | [The architecture](architecture.md#reset-power-and-the-bus) |
| J11 | ATX-24 power (pin 20, -5 V, not connected) | The ATX standard's |
| J12-J17 | Slots 0-5 | [The devices](devices.md#the-expansion-slots) |
| J18-J25 | SPI devices 0-7 (an SD card module on J18) | [The devices](devices.md#the-spi-bus) |
| J26 | Audio out, a 3.5 mm stereo jack | [The devices](devices.md#the-ym2151-and-the-audio-path) |
| J27 | The VIA's port A: GPIO, I2C, CA1, CA2 | [The devices](devices.md#the-via-65c22) |
| J28 | The SP720 ESD array (a chip, in a socket) | [The devices](devices.md#the-via-65c22) |
| J8 | The switch register's header ($FFF4), 2 x 8 | [The switch register's header](#the-switch-registers-header-j8), below |
| F1-F3 | Resettable fuses: the slots' +3.3 V, the +5 V on cables, the slots' +12 V | [The architecture](architecture.md#reset-power-and-the-bus) |
| BT1 | The time chip's battery holder (a CR2032, + side up) | [The devices](devices.md) |

On a 1.8D board J1 and J2 are the memory card connectors (1 x 32 and 1 x 24 pin sockets), J5-J8 the CPU clock jumpers
(fit J7, 3.58 MHz), J29 the mixer's line input (pin 1 left, pin 2 right, no ground pin), and J30 the CTS jumper; it has no switch
register header.

**The jumpers to fit** on a new board: **J4 1-2** and **J5** (on a 1.8D board, J30 1-2 and J7).  Nothing on J8
(HydraOS reads no switch), and nothing on J9.  A memory card goes in memory slot 0.

### The memory slots

J1, J2, J6 and J7 are memory slots 0-3: 40-contact card slots (TE 5-5530843-4), the odd contacts on one row and the
even ones on the other, contact 1 at the bottom (its pad square).  Every slot has the same contacts but the chip
selects: each card's four chips each have one, from U23.

| Contact | Signal | Contact | Signal |
| :-- | :-- | :-- | :-- |
| 1 | +5 V | 2 | GND |
| 3 | A0 | 4 | D0 |
| 5 | A1 | 6 | D1 |
| 7 | A2 | 8 | D2 |
| 9 | A3 | 10 | D3 |
| 11 | A4 | 12 | D4 |
| 13 | A5 | 14 | D5 |
| 15 | A6 | 16 | D6 |
| 17 | A7 | 18 | D7 |
| 19 | A8 | 20 | GND |
| 21 | A9 | 22 | `nWOE`: /OE, a read of $8000-$9FFF while PHI2 is high (U27) |
| 23 | A10 | 24 | `RAMB_M0`: the chips' A17 |
| 25 | A11 | 26 | `RAMB_M1`: A18 |
| 27 | A12 | 28 | `RAMB_M2`: A19 |
| 29 | `TU_M0`: the chips' A13 (U0 for the shared RAM, else T0) | 30 | `RAMB_M3`: A20 |
| 31 | `TU_M1`: A14 | 32 | chip 0's /CE |
| 33 | `TU_M2`: A15 | 34 | chip 1's /CE |
| 35 | `TU_M3`: A16 | 36 | chip 2's /CE |
| 37 | `nWWE`: /WE, a write of $8000-$9FFF while PHI2 is high (U27) | 38 | chip 3's /CE |
| 39 | GND | 40 | +5 V |

`RAMB_M0-3` are the RAM bank register's low nibble (through U21), and `TU_M0-3` are U25's (`U` or `T`).

| Memory slot | Ref | Chip 0 | Chip 1 | Chip 2 | Chip 3 |
| :-- | :-- | :-- | :-- | :-- | :-- |
| 0 (needed) | J1 | `nBRC15_S`: the shared RAM, banks $F0-$FF | `nBRC0_S`: module 0 | `nBRC1_S`: module 1 | `nBRC2_S`: module 2 |
| 1 | J2 | `nBRC3_S`: module 3 | `nBRC4_S` | `nBRC5_S` | `nBRC6_S` |
| 2 | J6 | `nBRC7_S`: module 7 | `nBRC8_S` | `nBRC9_S` | `nBRC10_S` |
| 3 | J7 | `nBRC11_S`: module 11 | `nBRC12_S` | `nBRC13_S` | `nBRC14_S`: module 14 |

A card put in backwards keeps its power (contacts 1 and 40 are both +5 V, 2 and 39 both GND), but its other contacts
meet the wrong signals.  The card's front (printed "FRONT": U1, U2 and the even contacts) faces away from the
slot's contact 1, the square pad.

### The switch register's header (J8)

J8 is a 2 x 8 header (2.54 mm).  Each odd contact is a bit of the switch register, read at $FFF4: a shunt (or a
switch) from it to the even contact beside it, on +5 V, makes that bit 1.  RN5 (10K) pulls each bit low, and U28 puts
the eight bits on the data bus.

| Contact | Bit | Contact | Bit |
| :-- | :-- | :-- | :-- |
| 1 | bit 7 | 9 | bit 3 |
| 3 | bit 6 | 11 | bit 2 |
| 5 | bit 5 | 13 | bit 1 |
| 7 | bit 4 | 15 | bit 0 |

Contacts 2, 4, ... 16 are +5 V.

---

## The memory card

![The memory card, front and back](layout-memory-card.svg)

The card goes into a memory slot fingers first, its front (printed "FRONT": U1, U2 and the even contacts) facing away
from the slot's contact 1.  U1 and U2 are chips 0 and 1 (in memory slot 0, the shared RAM and module 0), and U3 and U4,
behind them on the back, chips 2 and 3.  [The parts](parts.md#the-memory-card) list it.

<!-- layout:memory-card:begin -->

The board is 53.0 mm wide and 32.0 mm high; a part's place is its centre, in millimetres from the board's top left corner (x across, y down), seen from the front.

| Part | Value | x | y | Side | Turned |
| :--- | :---- | --: | --: | :--- | --: |
| C1 | 100nF | 5.1 | 16.5 | front |  |
| C2 | 100nF | 13.1 | 16.5 | front | 180° |
| C3 | 100nF | 21.9 | 16.5 | front |  |
| C4 | 100nF | 22.7 | 1.3 | front | 180° |
| C5 | 100nF | 5.9 | 1.3 | front | 180° |
| C6 | 100nF | 30.3 | 16.5 | front |  |
| C7 | 100nF | 38.3 | 16.5 | front | 180° |
| C8 | 100nF | 47.1 | 16.5 | front |  |
| C9 | 100nF | 47.9 | 1.3 | front | 180° |
| C10 | 100nF | 31.1 | 1.3 | front | 180° |
| C11 | 100nF | 22.7 | 16.5 | back | 180° |
| C12 | 100nF | 13.1 | 16.5 | back | 180° |
| C13 | 100nF | 5.9 | 16.5 | back | 180° |
| C14 | 100nF | 5.1 | 1.3 | back |  |
| C15 | 100nF | 21.9 | 1.3 | back |  |
| C16 | 100nF | 47.9 | 16.5 | back | 180° |
| C17 | 100nF | 38.3 | 16.5 | back | 180° |
| C18 | 100nF | 31.1 | 16.5 | back | 180° |
| C19 | 100nF | 30.3 | 1.3 | back |  |
| C20 | 100nF | 47.1 | 1.3 | back |  |
| C21 | 10uF | 26.5 | 8.9 | front | 90° |
| C22 | 10uF | 26.5 | 8.9 | back | 90° |
| J1 | Bus_Hydra_Mem40 | 2.4 | 32.0 | front |  |
| R1 | 22R (22 Ω) | 48.1 | 21.2 | front | 90° |
| R2 | 22R (22 Ω) | 45.5 | 21.2 | front | 90° |
| R3 | 22R (22 Ω) | 43.0 | 21.2 | front | 90° |
| R4 | 22R (22 Ω) | 40.5 | 21.2 | front | 90° |
| R5 | 22R (22 Ω) | 37.9 | 21.2 | front | 90° |
| R6 | 22R (22 Ω) | 35.4 | 21.2 | front | 90° |
| R7 | 22R (22 Ω) | 32.8 | 21.2 | front | 90° |
| R8 | 22R (22 Ω) | 30.3 | 21.2 | front | 90° |
| U1 | CY7C1069G-10ZSXI | 13.9 | 8.9 | front | 90° |
| U2 | CY7C1069G-10ZSXI | 39.1 | 8.9 | front | 90° |
| U3 | CY7C1069G-10ZSXI | 13.9 | 8.9 | back | 90° |
| U4 | CY7C1069G-10ZSXI | 39.1 | 8.9 | back | 90° |

<!-- layout:memory-card:end -->

---

## The bus breakout card

![The bus breakout card](layout-breakout.svg)

<!-- layout:breakout:begin -->

The board is 106.7 mm wide and 105.4 mm high; a part's place is its centre, in millimetres from the board's top left corner (x across, y down), seen from the front.

| Part | Value | x | y | Side | Turned |
| :--- | :---- | --: | --: | :--- | --: |
| H1 | MountingHole_3.2mm_M3 | 101.6 | 92.7 | front |  |
| H2 | MountingHole_3.2mm_M3_ISO7380_Pad_TopBottom | 101.6 | 80.0 | front |  |
| H3 | MountingHole_3.2mm_M3 | 101.6 | 19.1 | front |  |
| H4 | MountingHole_3.2mm_M3 | 101.6 | 5.1 | front |  |
| J1 | Bus_Hydra_8bit | 46.8 | 102.1 | front |  |
| J2 | Data Bus | 83.7 | 59.7 | front | 270° |
| J3 | Address Bus | 48.1 | 59.7 | front | 270° |
| J4 | SPI | 29.1 | 15.2 | front | 90° |
| J5 | Interrupts & I/O | 27.8 | 40.6 | front | 270° |
| J6 | Clocks | 46.4 | 40.6 | front | 270° |
| J7 | Bus Control | 80.0 | 40.6 | front | 270° |
| J8 | Reset | 90.0 | 40.6 | front | 180° |
| J9 | Audio | 59.6 | 40.6 | front | 270° |
| J10 | I2C | 64.8 | 15.2 | front | 270° |
| J11 | Power | 90.0 | 69.8 | front |  |

<!-- layout:breakout:end -->

The Vera X glue board has no PCB: it's built on a protoboard ([the cards](cards.md#the-vera-x)).

---

## 1.8D's memory daughter card, through-hole

The memory daughter cards plug into a 1.8D board's J1 and J2; they don't fit a 2.0A board.

![1.8D's memory daughter card, through-hole](layout-memory.svg)

<!-- layout:memory:begin -->

The board is 87.0 mm wide and 67.0 mm high; a part's place is its centre, in millimetres from the board's top left corner (x across, y down), seen from the front.

| Part | Value | x | y | Side | Turned |
| :--- | :---- | --: | --: | :--- | --: |
| C1 | .1uF | 4.9 | 60.0 | front |  |
| C2 | .1uF | 75.0 | 14.5 | front |  |
| C3 | .1uF | 46.3 | 60.0 | front |  |
| C4 | .1uF | 66.7 | 60.0 | front |  |
| C5 | .1uF | 25.5 | 60.1 | front |  |
| IC1 | HM628512LP-7 | 81.9 | 56.7 | front | 180° |
| IC2 | HM628512LP-7 | 61.5 | 56.7 | front | 180° |
| IC3 | HM628512LP-7 | 40.7 | 56.7 | front | 180° |
| IC4 | HM628512LP-7 | 20.1 | 56.7 | front | 180° |
| J1 | Conn_01x32 | 82.6 | 3.1 | front | 270° |
| J2 | Conn_01x24 | 72.5 | 64.6 | front | 270° |
| J3 | E  D  C  B  A  9  8   7  6  5  4  3  2  1  0 | 39.4 | 8.5 | front | 270° |
| U1 | 74F139 | 72.4 | 6.9 | front | 270° |

<!-- layout:memory:end -->

## 1.8D's memory daughter card, surface mount

![1.8D's memory daughter card, surface mount](layout-memory-smd.svg)

<!-- layout:memory-smd:begin -->

The board is 88.9 mm wide and 67.3 mm high; a part's place is its centre, in millimetres from the board's top left corner (x across, y down), seen from the front.

| Part | Value | x | y | Side | Turned |
| :--- | :---- | --: | --: | :--- | --: |
| C1 | .1uF | 3.5 | 59.7 | front | 90° |
| C2 | .1uF | 48.4 | 59.7 | front | 180° |
| C3 | .1uF | 48.4 | 38.1 | front | 180° |
| C4 | .1uF | 3.5 | 38.1 | front | 90° |
| C5 | .1uF | 46.3 | 6.5 | front | 270° |
| IC1 | HM628512LFP-7 | 13.1 | 28.6 | front | 180° |
| IC2 | HM628512LFP-7 | 32.2 | 28.6 | front | 180° |
| IC3 | HM628512LFP-7 | 58.1 | 28.6 | front | 180° |
| IC4 | HM628512LFP-7 | 77.1 | 28.6 | front | 180° |
| IC5 | HM628512LFP-7 | 13.1 | 50.2 | front | 180° |
| IC6 | HM628512LFP-7 | 32.2 | 50.2 | front | 180° |
| IC7 | HM628512LFP-7 | 58.1 | 50.2 | front | 180° |
| IC8 | HM628512LFP-7 | 77.1 | 50.2 | front | 180° |
| J1 | Conn_01x32 | 84.7 | 2.7 | front | 270° |
| J2 | Conn_01x24 | 74.6 | 64.1 | front | 270° |
| J3 | Conn_02x15_Odd_Even | 40.3 | 9.3 | front | 270° |
| J4 | Conn_01x15_Pin | 40.3 | 6.7 | front | 270° |
| U1 | 74F139 | 49.8 | 14.1 | front | 90° |

<!-- layout:memory-smd:end -->
