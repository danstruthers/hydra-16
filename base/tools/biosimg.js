#!/usr/bin/env node
// ****************************************************************************
// biosimg.js - the BIOS ROM's image from the kernel's link (kernel/bios.cfg: pages of 4K, page 0 the fixed one).
//   Each 4K page's last byte is its number, at $EFFF when W picks it (POST reads it to test the W lines); page 0's is
// at $FFFF otherwise, a byte of the vector RAM's, never read from the ROM.
//   A 1.8D board's W pages 8K, all of $E000-$FFFF: its image (image18) has, in each 8K page n, the link's page n at
// $E000 and page 0 at $F000, the same on all sixteen.  So W changes only what's at $E000-$EFFF, as on a 2.0A, whose
// address decoding does it (docs/design/plans/BOARD_2.0A.md).  A page the kernel has nothing in is $FF, but these bytes.
//   And each 4K page's checksum (romimg's CRC, the hardware test's: base/hwtest/hwt_rom.s) is made 0, by two bytes that are
// the CRC of those before them, high first: the last two before its number ($EFFD), so the CRC is of all the page but
// the number; the fixed page's at $FEFE (BIOS_SUMFIX), of what the CPU can see of it from $F000, $F000-$FEFF.  So the test
// needs no table of them, and it's the same for every BIOS.
//   A 2.0A board's image (image20) has the pages one after another, from the chip's first byte: its W pages 4K, page 0
// always at $F000.  It's 512K, an SST39SF040's 128 pages; a smaller chip takes its first 128K or 256K.
'use strict';
const romimg = require('./romimg.js');

const PAGE = 0x1000, PAGES18 = 16, PAGES20 = 128, SUMFIX0 = 0xEFE, SUMFIX = 0xFFD;
const PAGE_ROOM = SUMFIX;                                     // (What the kernel may use of a page, but the fixed one)

// The link's page p (its number and its checksum's fix in it); $FF if it has none
function page(link, p) {
  const out = Buffer.alloc(PAGE, 0xFF), fix = p ? SUMFIX : SUMFIX0;
  link.subarray(p * PAGE, (p + 1) * PAGE).copy(out);
  if (out.readUInt16LE(fix) !== (p ? 0xFFFF : 0)) throw new Error('BIOS page ' + p + ': its checksum\'s fix is in use (bios.cfg)');
  out[PAGE - 1] = p;
  out.writeUInt16BE(romimg.crc16(i => out[i], fix), fix);
  if (romimg.crc16(i => out[i], fix + 2) !== 0) throw new Error('BIOS page ' + p + ': its checksum is not 0');
  return out;
}

// (Both boards' images have the kernel's pages alone to hold: PAGES18 at most, so each is in the smallest chip)
function sized(link) {
  if (link.length % PAGE || link.length > PAGES18 * PAGE) throw new Error('the BIOS: ' + link.length + ' bytes, not pages of 4K, 16 at most');
}

function image18(link) {
  sized(link);
  return Buffer.concat([...Array(PAGES18).keys()].flatMap(p => [page(link, p), page(link, 0)]));
}

function image20(link) {
  sized(link);
  return Buffer.concat([...Array(PAGES20).keys()].map(p => page(link, p)));
}

module.exports = { image18, image20, page, PAGE, PAGE_ROOM };
