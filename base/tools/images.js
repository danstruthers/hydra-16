// ****************************************************************************
// images.js - a system's ROM images in its bin folder, for the two serial chips the Hydra-16 can have in U3:
// Rockwell's R65C51 and WDC's W65C51N (whose transmitter needs the kernel's workaround: ACIA_CHIP).  build.js builds
// the system once for each, and an image that comes out the same both times has one file, NAME.bin (prom0.bin); one
// that doesn't, a file for each, NAME_rockwell.bin and NAME_wdc.bin (the BIOS ROM's, the one that does).  And the
// BIOS ROM's image is each board's own: bios (bios_rockwell.bin, bios_wdc.bin) a 2.0A board's, 512K; bios18
// (bios18_rockwell.bin, bios18_wdc.bin) a 1.8D board's, 128K.  The emulators and the tests read them through here, for
// the chip and the board they model; an older tree's (bios_rockwell.bin or bios.bin, 128K: a 1.8D board's) too.
//   file(root, name, acia)      the path of image NAME (bios, prom0 ...) for acia ('rockwell' or 'wdc'), or null
//   biosFile(root, acia, board) the BIOS ROM's image for a board ('1.8D' or '2.0A'): its path
//   bios(root, acia, board)     its bytes
//   chipList(root, acia)        the paged ROM's chips, socket 0 on: [Buffer] (an empty socket before the last
//                               chip there, the game's U36 after the system's two: all $FF, as the board reads it)
//   chipFile(k)                 chip k's image's name: promK, or gamerom for the game's chip (U36, romimg.js's
//                               GAME_CHIP: a game's modules, rom.txt's "game" lines)
//   built(root)                 the chip the last build left its objects for (obj/build.json's acia: the tests')
//   write(dir, made, names)     made: { rockwell: { file: Buffer }, wdc: { ... } } (each build's images, by their
//                               plain file names): each written as one file, or a file for each chip if they
//                               differ; the files of names (a RegExp) that aren't the build's any more removed
//   retry(fn)                   fn () (a read, a write or a removal of an image), tried again a few times over some
//                               seconds while Windows says the file's held (UNKNOWN, EBUSY, EPERM, EACCES: a lock
//                               that passes, a scanner's or a reader's); its result
'use strict';
const fs = require('fs');
const path = require('path');

const ACIAS = ['rockwell', 'wdc'];
const { GAME_CHIP, CHIP } = require('./romimg.js'), SOCKETS = 8;

function chipFile(k) {
  return k === GAME_CHIP ? 'gamerom' : 'prom' + k;
}

const HELD = new Set(['UNKNOWN', 'EBUSY', 'EPERM', 'EACCES']);
function retry(fn, tries = 20) {
  for (let k = 1; ; k++) {
    try { return fn(); } catch (e) {
      if (k >= tries || !HELD.has(e.code)) throw e;
      Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, 250);   // (A quarter of a second, then again)
    }
  }
}

function file(root, name, acia = 'rockwell') {
  for (const f of [name + '_' + acia + '.bin', name + '.bin']) {
    const p = path.join(root, 'bin', f);
    if (fs.existsSync(p)) return p;
  }
  return null;
}

const SIZE18 = 0x20000;                                         // (A 1.8D's image, and an older tree's)
const nameOf = board => board === '2.0A' ? 'bios' : 'bios18';
function biosFile(root, acia, board = '2.0A') {
  let p = file(root, nameOf(board), acia);
  if (!p && board !== '2.0A' && (p = file(root, 'bios', acia)) && fs.statSync(p).size !== SIZE18) p = null;
  if (!p || (board === '2.0A' && fs.statSync(p).size === SIZE18))
    throw new Error('no ' + path.join('bin', nameOf(board) + '_' + (acia || 'rockwell') + '.bin') + ' for a ' + board + ' board: node build.js');
  return p;
}
const bios = (root, acia, board) => fs.readFileSync(biosFile(root, acia, board));

function chipList(root, acia) {
  const out = [];
  for (let k = 0; k < SOCKETS; k++) {
    const p = file(root, chipFile(k), acia);
    out.push(p ? fs.readFileSync(p) : null);
  }
  while (out.length && !out[out.length - 1]) out.pop();
  if (!out[0]) throw new Error('no ' + path.join('bin', 'prom0.bin') + ': node build.js');
  return out.map(c => c || Buffer.alloc(CHIP, 0xFF));
}

function built(root) {
  try { return JSON.parse(fs.readFileSync(path.join(root, 'obj', 'build.json'), 'utf8')).acia || 'rockwell'; }
  catch (e) { return 'rockwell'; }
}

function write(dir, made, names) {
  const keep = new Set();
  const all = [...new Set(ACIAS.flatMap(a => Object.keys(made[a] || {})))].sort();
  for (const f of all) {
    const [r, w] = ACIAS.map(a => made[a] && made[a][f]);
    const ext = path.extname(f), stem = f.slice(0, -ext.length);
    if (r && w && r.equals(w)) { retry(() => fs.writeFileSync(path.join(dir, f), r)); keep.add(f); continue; }
    ACIAS.forEach((a, i) => {
      const data = i ? w : r;
      if (!data) return;
      const g = stem + '_' + a + ext;
      retry(() => fs.writeFileSync(path.join(dir, g), data));
      keep.add(g);
    });
  }
  for (const f of fs.readdirSync(dir)) if (names.test(f) && !keep.has(f)) retry(() => fs.rmSync(path.join(dir, f)));
  return [...keep].sort();
}

module.exports = { ACIAS, file, biosFile, bios, chipList, chipFile, built, write, retry };
