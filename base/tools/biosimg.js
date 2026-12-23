#!/usr/bin/env node
// ****************************************************************************
// biosimg.js - the BIOS ROM's image from the kernel's link (kernel/bios.cfg: pages of 4K, page 0 the fixed one).
//   Each 4K page's last byte is its number, at $EFFF when W picks it (POST reads it to test the W lines); page 0's is
// at $FFFF otherwise, a byte of the vector RAM's, never read from the ROM.
//   A 1.8D board's W pages 8K, all of $E000-$FFFF: its image (image18) has, in each 8K page n, the link's page n at
// $E000 and page 0 at $F000, the same on all sixteen.  So W changes only what's at $E000-$EFFF, as on a 2.0A, whose
// address decoding does it (docs/design/plans/BOARD_2.0A.md).  A page the kernel has nothing in is $FF, but its number.
//   And each 8K page's checksum (romimg's CRC of $E000-$FEFF, the hardware test's) is made 0: its last two bytes
// (BIOS_SUMFIX, $FEFE) the CRC of the rest, high first.  So the paged ROM's table of them is the same for every BIOS.
//   A 2.0A board's image (image20) has the pages one after another, from the chip's first byte: its W pages 4K, page 0
// always at $F000.  It's 512K, an SST39SF040's 128 pages; a smaller chip takes its first 128K or 256K.
'use strict';
const romimg = require('./romimg.js');

const PAGE = 0x1000, PAGES18 = 16, PAGES20 = 128, SUMFIX = 0x1EFE;

// The link's page p (its number in it); $FF if it has none
function page(link, p) {
  const out = Buffer.alloc(PAGE, 0xFF);
  link.subarray(p * PAGE, (p + 1) * PAGE).copy(out);
  out[PAGE - 1] = p;
  return out;
}

// (Both boards' images have the kernel's pages alone to hold: PAGES18 at most, so each is in the smallest chip)
function sized(link) {
  if (link.length % PAGE || link.length > PAGES18 * PAGE) throw new Error('the BIOS: ' + link.length + ' bytes, not pages of 4K, 16 at most');
}

function image18(link) {
  sized(link);
  if (link.readUInt16LE(SUMFIX - PAGE) !== 0) throw new Error('the BIOS: $FEFE is not the checksum fix (bios.cfg)');
  const out = Buffer.concat([...Array(PAGES18).keys()].flatMap(p => [page(link, p), page(link, 0)]));
  for (let at = 0; at < out.length; at += 2 * PAGE) {
    out.writeUInt16BE(romimg.crc16(i => out[at + i], SUMFIX), at + SUMFIX);
    if (romimg.crc16(i => out[at + i], SUMFIX + 2) !== 0) throw new Error('BIOS page ' + at / PAGE / 2 + ': its checksum is not 0');
  }
  return out;
}

function image20(link) {
  sized(link);
  return Buffer.concat([...Array(PAGES20).keys()].map(p => page(link, p)));
}

module.exports = { image18, image20, page, PAGE };
