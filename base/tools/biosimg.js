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
//   A 2.0A board's image has the pages one after another (its W pages 4K, page 0 always at $F000).  from18(image) makes
// one, 128K, of a 1.8D board's: the emulator's 2.0A boots it, till the build makes the board's own.
'use strict';
const romimg = require('./romimg.js');

const PAGE = 0x1000, PAGES18 = 16, SUMFIX = 0x1EFE;

// The link's page p (its number in it); $FF if it has none
function page(link, p) {
  const out = Buffer.alloc(PAGE, 0xFF);
  link.subarray(p * PAGE, (p + 1) * PAGE).copy(out);
  out[PAGE - 1] = p;
  return out;
}

function image18(link) {
  if (link.length % PAGE || link.length > PAGES18 * PAGE) throw new Error('the BIOS: ' + link.length + ' bytes, not pages of 4K, 16 at most');
  if (link.readUInt16LE(SUMFIX - PAGE) !== 0) throw new Error('the BIOS: $FEFE is not the checksum fix (bios.cfg)');
  const out = Buffer.concat([...Array(PAGES18).keys()].flatMap(p => [page(link, p), page(link, 0)]));
  for (let at = 0; at < out.length; at += 2 * PAGE) {
    out.writeUInt16BE(romimg.crc16(i => out[at + i], SUMFIX), at + SUMFIX);
    if (romimg.crc16(i => out[at + i], SUMFIX + 2) !== 0) throw new Error('BIOS page ' + at / PAGE / 2 + ': its checksum is not 0');
  }
  return out;
}

function from18(image) {
  return Buffer.concat([...Array(32).keys()].map(p => {
    const b = page(image.subarray(p * 2 * PAGE, p * 2 * PAGE + PAGE), 0);
    b[PAGE - 1] = p;
    return b;
  }));
}

module.exports = { image18, from18, page, PAGE };
