// ****************************************************************************
// cards.js - SD cards for the tests' machines (sim/lib/sd.js): made in memory, or an image file's.  The base's tests' and
// HydraOS's (hydra-os/tests/lib/common.js gives its suites imageCard).
'use strict';
const fs = require('fs');

// An SD card for the emulator (sim/lib/sd.js) on SPI device dev, its blocks in memory: byte i of block n is fill(n, i)
function card(dev, blocks, sdsc, fill) {
  const data = new Uint8Array(blocks * 512);
  for (let n = 0; n < blocks; n++) for (let i = 0; i < 512; i++) data[n * 512 + i] = fill(n, i) & 0xFF;
  return { dev, blocks, sdsc, data, read: n => data.slice(n * 512, n * 512 + 512), write: (n, b) => data.set(b, n * 512) };
}

// An SD card on SPI device dev from an image file, claiming blocks (those past the file's end read as zeros); its
// writes kept, and save() puts them in the file (for the PC tool to look at)
function imageCard(dev, file, blocks) {
  const base = fs.readFileSync(file), written = new Map();
  return { dev, blocks, file,
    read: n => written.get(n) || Buffer.concat([n * 512 < base.length ? base.subarray(n * 512, n * 512 + 512) : Buffer.alloc(0)], 512),
    write: (n, b) => written.set(n, Buffer.from(b)),
    save() { const fd = fs.openSync(file, 'r+'); for (const [n, b] of written) fs.writeSync(fd, b, 0, 512, n * 512); fs.closeSync(fd); },
    // (Its blocks written, and put back: a test scene's, games/dq0/tests/lib/scenes.js, the machine's snapshot's)
    state: () => [...written].map(([n, b]) => [n, Uint8Array.from(b)]),
    restore(s) { written.clear(); for (const [n, b] of s) written.set(n, Buffer.from(b)); } };
}

module.exports = { card, imageCard };
