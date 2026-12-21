#!/usr/bin/env node
// ****************************************************************************
// romimg.js - the paged ROM image: the module directory in bank 0, the modules, run in place
// (docs/design/reimplementation-from-scratch.md, §11), and a ROM disk's volume after them, if the system has one
// (HydraOS's: its tools/romfs.js, given as romfsLib; reborn/tools/romimg.js gives it).
//
//   bank 0, $A000-$A1FF   block 0: a signature line, and the ROM disk's partition table (romfs.js)
//   bank 0, $A200-$A9FF   the module directory (include/layout.inc: MD_*, ME_*): "HYMD", its version (2), the count,
//                         init's entry, whether bank 1 has the hardware test, then 16 bytes a module: its bank,
//                         banks, type, flags, name (10 characters at most) and page.  The system's modules alone: a
//                         game's are in U36's own list (below), never here
//   bank 1                the hardware test (os_rom/hwtest, unchanged: its $A000-$DEFF copied from the old
//                         system's paged ROM image), with the ROMs' checksums at $DF00 (as os_rom/tools/romsum.js
//                         makes them: a CRC-16 of each BIOS ROM page and paged ROM bank, here of reborn's images)
//   banks 2 ...           the modules (place): one of two banks or more at $A000 of its first, its banks in a row;
//                         one of a bank at $A000 + 256 * its page (where it's linked: its header's load address),
//                         in bank 0 after the directory, the free top of another's bank, or a bank of its own
//   the banks after them  the ROM disk's HydraFS volume (/rom), as big as its files need (whole banks)
//   banks $60-$7F         a game's modules (build's game: their names, rom.txt's "game" lines), in a chip of their
//                         own, U36 (GAME_CHIP: the board's 74F138, U24, selects it for bank bits 7-5 011, its ~Y3,
//                         nBROMC3_S, at U36's ~CE: board/BankedROM.kicad_sch, ZPMirrorRAM.kicad_sch).  Each at its
//                         page of a bank of its own (its banks in a row), in their order from bank $60 (from $61 if
//                         the first reaches the list's page or has banks of its own).  U36's own list of them at
//                         $DF00-$DFFF of bank $60 (GD_*): "HYGD", its version (1), the count, zeros to $DF10, then 16
//                         bytes a module as the directory's (ME_*), 15 at most, zeros after the last (an empty
//                         socket's all $FF: no name that's a module's).  The
//                         game finds its modules there (games/dq0/dq0lib.inc), not in the module directory, which
//                         names none of them: so every game change is U36's bytes alone, a new module or one grown
//                         into another bank too (the user's, 2026-12-21: DECISIONS.md; 2026-12-09's a1b before it).
//                         The system's modules and its ROM disk stay below it, in the first three sockets; the
//                         hardware test's sums leave it out
// A small module isn't a bank's: plan() finds each one that's linked at $A000 (and may move) the first bank with room,
// at the lowest page there, and the build links it at that page; build() then places it there again (the same way).
// Banks in socket order: the Nth bank used is the CPU's bank N (socketBank, once a swap of bits 6 and 7 that the
// board turned out not to make), so what's there fills the sockets (512K chips, 32 banks each) in turn, and the
// storage driver reads the ROM disk the same way (rom_read).
//
// The image is the chips' view, not the CPU's: the board swaps A13 (each bank's $C000 half comes first), and on
// the V1 board a bank number's bits 2 and 3 trade places before they reach the chips (bits 6 and 7 reach the
// chip select straight: measured on the board, 2026-10-13), so bank b sits at bank swap(b)'s place
// (sim/lib/machine.js: romBank).  It's whole chips, as many as what's there needs: chip k
// is its 512K from k * 512K (build.js writes each to bin/promK.bin, the game's chip to bin/gamerom.bin: images.js's
// chipFile).
//
// Usage: node tools/romimg.js OUT.bin --init NAME [--hwtest OLD_PAGED_ROM.bin --bios BIOS.bin] [--romfs MANIFEST
//        --romfs-lib ROMFS.js] [--game NAME ...] MODULE.bin ...  (--list: what's where)
// From Node: build({ modules: [Buffer, ...], init: 'name', hwtest, bios, romfs: romfs.js's files, romfsLib: romfs.js,
// game: [the game's modules' names] }) gives { image, entries, disk, banks, chips, sysChips } (disk: the ROM disk,
// its files read back from the image: romfs.js's readBack, or null; banks: the system's banks used, in socket order;
// chips: the image's 512K chips, U36's with a game; sysChips: the system's, from chip 0).
'use strict';
const fs = require('fs');
const path = require('path');

const BANK = 0x4000, WINDOW = 0xA000, PAGE = 0x2000;
const MD_BASE = 0xA200, MD_VERSION = 2, MD_MAX = 127, ME_SIZE = 16, NAME_LEN = 12, ME_PAGE = 15, DIR_NAME_MAX = 10;
const PAGES = 64, MD_PAGES = Math.ceil((MD_BASE + 8 + MD_MAX * ME_SIZE - 0xA000) / 256);   // (A bank's 256-byte pages; bank 0's the directory's)
const HX = { MAGIC: 0, HSIZE: 4, TYPE: 5, FLAGS: 6, ABI: 7, LOAD: 8, LENGTH: 10, BANKS: 33, NAME: 36, SIZE: 48 };
const TYPES = { 1: 'program', 2: 'driver', 3: 'library' };
const SIGNATURE = 'Hydra-16 reborn paged ROM: block 0 this and the ROM disk\'s partition table, then the module directory; ' +
  'bank 1 the hardware test; the modules from bank 2, then the ROM disk\'s volume\r\n';
const BLOCKS_PER_BANK = BANK / 512, ROM_BANKS = 256, CHIP = 32 * BANK;
const HWT_BANK = 1, HWT_SUMS = 0xDF00, HWT_SUMS_SIZE = 256, FIRST_MODULE_BANK = 2;
const GAME_CHIP = 3, GAME_BANK = GAME_CHIP * 32, GAME_BANKS = 32;   // (A game's modules: U36, banks $60-$7F)
const GD_BANK = GAME_BANK, GD_BASE = 0xDF00, GD_ENTRIES = 16, GD_VERSION = 1, GD_MAX = 15;   // (U36's own list of them: its bank, its page)
const romBank = b => (b & 0xF3) | ((b & 0x04) << 1) | ((b & 0x08) >> 1);     // (Bank b's place in the chips: bits 2 and 3 crossed)
const socketBank = n => n;                                  // (The Nth bank in socket order is the CPU's bank N: bits 6 and 7 go straight)

// CRC-16/CCITT-FALSE (polynomial $1021, from $FFFF), of n bytes from get(i): the hardware test's (hwt_rom.s)
function crc16(get, n) {
  let c = 0xFFFF;
  for (let i = 0; i < n; i++) {
    c ^= get(i) << 8;
    for (let k = 0; k < 8; k++) c = c & 0x8000 ? ((c << 1) ^ 0x1021) & 0xFFFF : (c << 1) & 0xFFFF;
  }
  return c;
}

// A module's header, checked.  OUT: { name, type, flags, banks, length (its last bank's), page, data }
function readHeader(data, what) {
  const fail = msg => { throw new Error(what + ': ' + msg); };
  if (data.length < HX.SIZE || data.toString('latin1', 0, 4) !== 'HYX2') fail('not a HYX2 module');
  if (data[HX.HSIZE] !== HX.SIZE) fail('a header of ' + data[HX.HSIZE] + ' bytes (48 expected)');
  if (!TYPES[data[HX.TYPE]]) fail('type ' + data[HX.TYPE] + '?');
  const banks = data[HX.BANKS], length = data.readUInt16LE(HX.LENGTH), load = data.readUInt16LE(HX.LOAD);   // (Its length in its last bank)
  if (banks < 1 || banks > 8) fail(banks + ' banks: one to eight');
  if (length < 1 || length > BANK || (banks - 1) * BANK + length !== data.length)
    fail('its header says ' + banks + ' banks, the last ' + length + ' bytes long; the file has ' + data.length);
  const page = (load - WINDOW) / 256;                         // (A module of a bank may be linked at a page of one)
  if (load !== WINDOW && (banks > 1 || !Number.isInteger(page) || page < 0 || page * 256 + length > BANK))
    fail('not built to run in place (load address $' + load.toString(16) + ')');
  const raw = data.subarray(HX.NAME, HX.NAME + NAME_LEN), end = raw.indexOf(0);
  if (end < 1) fail('no name');
  if (end > DIR_NAME_MAX) fail('a name of ' + end + ' characters: the module directory\'s are ' + DIR_NAME_MAX + ' at most');
  const name = raw.toString('latin1', 0, end);
  return { name, type: data[HX.TYPE], flags: data[HX.FLAGS], banks, length, page, data };
}

// Where each module goes: e.bank (the CPU's: socketBank of its place in socket order) and e.page (its header's page
// there).  The modules of two banks or more first, in turn from bank 2, each at $A000 of its first (its banks not
// straddling the 64th); then the modules of a bank, the biggest first, each in the first bank with room at its page:
// bank 0 after the directory, one of those before it (the top of a module's last bank, or of a module of a bank's),
// or a new one.  plan: a module with e.pack gets the lowest page with room, in the first bank that has it (so, linked
// there, it's placed there again).  Only the room after each module's end is used: a module's banks before its last
// are filled out to 16K by the link, and their ends can't be told.  A game's module (e.game) isn't the system's: each
// in turn from GAME_BANK (U36's first), at its page of a bank of its own, its banks in a row; the first in GD_BANK
// only if it's of a bank and ends before U36's list (GD_BASE), else from the bank after.  OUT: the system's banks
// used (socket order)
function place(entries, plan = false) {
  const banks = [];                                           // Each bank's pages in use: { n (socket order), used }
  const open = n => { const b = { n, used: new Uint8Array(PAGES) }; banks.push(b); return b; };
  const take = (b, page, pages) => b.used.fill(1, page, page + pages);
  const fits = (b, page, pages) => page + pages <= PAGES && !b.used.subarray(page, page + pages).some(x => x);
  take(open(0), 0, MD_PAGES);
  let next = FIRST_MODULE_BANK;
  const sys = entries.filter(e => !e.game);
  for (const e of sys.filter(e => e.banks > 1)) {
    if (next % 64 + e.banks > 64) next += 64 - next % 64;    // (Banks N, N + 1 ... to the CPU as well: in a 64)
    e.bank = socketBank(next);
    if (e.page) throw new Error(e.name + ': a module of ' + e.banks + ' banks is at $A000');
    take(open(next + e.banks - 1), 0, Math.ceil(e.length / 256));
    next += e.banks;
  }
  const small = sys.filter(e => e.banks === 1).sort((a, b) => b.length - a.length || (a.name < b.name ? -1 : 1));
  for (const e of small) {
    const pages = Math.ceil(e.length / 256);
    let to = null;
    for (const b of banks) {
      if (plan && e.pack) {
        for (let p = 0; !to && p + pages <= PAGES; p++) if (fits(b, p, pages)) { to = b; e.page = p; }
      } else if (fits(b, e.page, pages)) to = b;
      if (to) break;
    }
    if (!to) { to = open(next++); if (plan && e.pack) e.page = 0; }
    take(to, e.page, pages);
    e.bank = socketBank(to.n);
  }
  let g = GAME_BANK;
  for (const e of entries.filter(e => e.game)) {
    if (e.banks > 1 && e.page) throw new Error(e.name + ': a module of ' + e.banks + ' banks is at $A000');
    if (g === GD_BANK && (e.banks > 1 || e.page * 256 + e.length > GD_BASE - WINDOW)) g++;   // (U36's list's bank: its top the list's)
    e.bank = socketBank(g);
    g += e.banks;
  }
  if (g > GAME_BANK + GAME_BANKS) throw new Error('the game\'s modules need ' + (g - GAME_BANK) + ' banks: its chip (U36) has ' + GAME_BANKS);
  return next;
}

// The pages the modules of a bank that may move are to be linked at (each with pack set: build.js's), for a paged
// ROM of these modules, in this order (game: the game's modules' names, never moved).  OUT: { name: page }
function plan(modules, game = []) {
  const entries = modules.map((m, i) => {
    const e = readHeader(m.data, m.file || 'module ' + i);
    return Object.assign(e, { game: game.includes(e.name), pack: !!m.pack && !game.includes(e.name) });
  });
  for (const e of entries) if (e.pack) { if (e.banks !== 1) throw new Error(e.name + ': only a module of a bank moves'); e.page = 0; }
  place(entries, true);
  return Object.fromEntries(entries.filter(e => e.pack).map(e => [e.name, e.page]));
}

// Write bytes at a CPU address in a bank, the chips' way
function put(image, bank, addr, bytes) {
  for (let i = 0; i < bytes.length; i++) {
    const a = addr + i - WINDOW, b = bank + Math.floor(a / BANK);
    image[romBank(b) * BANK + ((a % BANK) ^ 0x2000)] = bytes[i];
  }
}

// hwtest: the old system's paged ROM image (its bank 1 is the hardware test), or none; bios: the BIOS ROM image,
// for the checksums (with hwtest)
function build({ modules, init, hwtest, bios, romfs: files, romfsLib: romfs, game = [] }) {
  if (files && !romfs) throw new Error('a ROM disk needs its builder (romfsLib: HydraOS\'s tools/romfs.js)');
  const entries = modules.map((m, i) => readHeader(m.data || m, m.file || 'module ' + i));
  for (const e of entries) e.game = game.includes(e.name);
  const games = entries.some(e => e.game), top = games ? GAME_BANK : ROM_BANKS;   // (The system's banks end at U36's)
  const sys = entries.filter(e => !e.game), gms = entries.filter(e => e.game);  // (The directory's, U36's list's)
  if (sys.length > MD_MAX) throw new Error(sys.length + ' modules: ' + MD_MAX + ' at most');
  if (gms.length > GD_MAX) throw new Error(gms.length + ' game modules: U36\'s list has room for ' + GD_MAX);
  const names = new Set();
  for (const e of entries) { if (names.has(e.name)) throw new Error('two modules named ' + e.name); names.add(e.name); }
  let initIndex = 0xFF;
  if (init) { initIndex = sys.findIndex(e => e.name === init); if (initIndex < 0) throw new Error('no module ' + init + ' for init (a system\'s)'); }
  if (initIndex !== 0xFF && sys[initIndex].type !== 1) throw new Error(init + ' is not a program');
  let bank = place(entries);                                  // (The system's banks used, in socket order)
  let disk = null;                                           // The ROM disk: its volume in the banks after them,
  if (files && bank < top) {                                  //   whole banks, as many as its files need
    const start = bank * BLOCKS_PER_BANK, most = top * BLOCKS_PER_BANK - start;   // (From the blocks written: a
    let blocks = Math.ceil(romfs.volume(files, most).length / BANK) * BLOCKS_PER_BANK, volume = null;  //   file's last
    while (!volume) {                                         //   zeros aren't, but they're its)
      try { volume = romfs.volume(files, blocks); }
      catch (e) { if (!/full/.test(e.message) || blocks >= most) throw e; blocks = Math.min(blocks + BLOCKS_PER_BANK, most); }
    }
    disk = { start, blocks, volume };
    bank += blocks / BLOCKS_PER_BANK;
  }
  if (bank > top) throw new Error('the modules and the ROM disk need ' + bank + ' banks: ' + top + ' at most' +
    (games ? ' (from bank ' + GAME_BANK + ', U36, the game\'s)' : ''));
  const sysChips = Math.ceil(bank * BANK / CHIP), chips = games ? GAME_CHIP + 1 : sysChips;
  const image = Buffer.alloc(chips * CHIP, 0xFF);
  const block0 = disk ? romfs.table(disk.start, disk.blocks) : Buffer.alloc(512, 0);
  if (SIGNATURE.length > 0x1BE) throw new Error('the signature reaches the partition table');
  block0.write(SIGNATURE, 'latin1');
  put(image, 0, WINDOW, block0);
  const list = (magic, version, es, max, at = 8) => {          // (A directory: its header, 16 bytes a module from at)
    const d = Buffer.alloc(at + max * ME_SIZE, 0);
    d.write(magic, 0, 'latin1');
    d[4] = version; d[5] = es.length;
    es.forEach((e, i) => {
      const o = at + i * ME_SIZE;
      d[o] = e.bank; d[o + 1] = e.banks; d[o + 2] = e.type; d[o + 3] = e.flags;
      d.write(e.name, o + 4, 'latin1');
      d[o + ME_PAGE] = e.page;
    });
    return d;
  };
  const md = list('HYMD', MD_VERSION, sys, MD_MAX);
  md[6] = initIndex; md[7] = hwtest ? 1 : 0;
  put(image, 0, MD_BASE, md);
  if (games) put(image, GD_BANK, GD_BASE, list('HYGD', GD_VERSION, gms, GD_MAX, GD_ENTRIES));   // (U36's own: the game's modules, its page)
  for (const e of entries) put(image, e.bank, WINDOW + e.page * 256, e.data);
  if (disk)                                                   // (A bank at a time: socket order)
    for (let i = 0; i * BANK < disk.volume.length; i++)
      put(image, socketBank(disk.start / BLOCKS_PER_BANK + i), WINDOW, disk.volume.subarray(i * BANK, (i + 1) * BANK));
  if (hwtest) {
    const code = Buffer.alloc(HWT_SUMS - WINDOW);
    for (let a = WINDOW; a < HWT_SUMS; a++) code[a - WINDOW] = read(hwtest, HWT_BANK, a);
    if (code[0] !== 0x78) throw new Error('the old paged ROM\'s bank 1 isn\'t the hardware test (no sei at $A000)');
    put(image, HWT_BANK, WINDOW, code);
    if (!bios) throw new Error('the hardware test\'s checksums need the BIOS ROM image');
    put(image, HWT_BANK, HWT_SUMS, sums(bios, image, bank));
  }
  if (disk) {                                                 // Every file read back, as the CPU sees the disk
    const block = n => { const b = Buffer.alloc(512); for (let i = 0; i < 512; i++) b[i] = read(image, socketBank(Math.floor(n / BLOCKS_PER_BANK)), WINDOW + (n % BLOCKS_PER_BANK) * 512 + i); return b; };
    disk.files = romfs.readBack(block, disk.start + disk.volume.length / 512, files);
  }
  return { image, entries, disk, banks: bank, chips, sysChips };
}

// The hardware test's table of the ROMs' checksums (os_rom/tools/romsum.js): the BIOS pages (1 byte), the paged
// banks (1), then a CRC of each page ($E000-$FEFF) and of each bank as the CPU sees it ($A000-$DEFF), low first.
// The banks are 0 to banks - 1, as the CPU selects them: every bank of the system's used, in every socket (the old
// test counts banks in a row, and the sockets' banks are in a row, bits 6 and 7 going straight; till 2026-12-18 it was
// the first two sockets' alone, 64 banks); never a game's chip's (U36, from bank $60), so the table, and prom0, are
// the same for any game
function sums(bios, image, banks) {
  const pages = bios.length / PAGE;
  if (2 + 2 * (pages + banks) > HWT_SUMS_SIZE) throw new Error('too many pages and banks for the hardware test\'s table');
  const table = Buffer.alloc(HWT_SUMS_SIZE);
  table[0] = pages;
  table[1] = banks;
  let at = 2;
  for (let p = 0; p < pages; p++, at += 2) table.writeUInt16LE(crc16(i => bios[p * PAGE + i], 0x1F00), at);
  for (let b = 0; b < banks; b++, at += 2) table.writeUInt16LE(crc16(i => read(image, b, WINDOW + i), HWT_SUMS - WINDOW), at);
  return table;
}

// The image as the CPU reads it: bank b, address a (for checks)
function read(image, bank, addr) {
  const off = romBank(bank) * BANK + ((addr - WINDOW) ^ 0x2000);
  return off < image.length ? image[off] : 0xFF;
}

// U36's own list of the game's modules, read from an image: its count at GD_BASE + 5, its entries from GD_BASE +
// GD_ENTRIES (the game reads every one of its 15, an empty one's name none: games/dq0/dq0lib.inc).  OUT: [{ name,
// bank, banks, type, flags, page }], or null (no list: "HYGD" not there)
function gameList(image) {
  const at = a => read(image, GD_BANK, a);
  if (String.fromCharCode(...[0, 1, 2, 3].map(i => at(GD_BASE + i))) !== 'HYGD') return null;
  const out = [];
  for (let i = 0; i < at(GD_BASE + 5); i++) {
    const o = GD_BASE + GD_ENTRIES + i * ME_SIZE;
    let name = '';
    for (let k = 4; k < ME_PAGE && at(o + k); k++) name += String.fromCharCode(at(o + k));
    out.push({ name, bank: at(o), banks: at(o + 1), type: at(o + 2), flags: at(o + 3), page: at(o + ME_PAGE) });
  }
  return out;
}

function main(argv) {
  const out = argv[0], mods = [];
  let init = null, list = false, hwtest = null, bios = null, files = null, romfs = null;
  const game = [];
  for (let i = 1; i < argv.length; i++) {
    if (argv[i] === '--init') init = argv[++i];
    else if (argv[i] === '--list') list = true;
    else if (argv[i] === '--hwtest') hwtest = fs.readFileSync(argv[++i]);
    else if (argv[i] === '--bios') bios = fs.readFileSync(argv[++i]);
    else if (argv[i] === '--romfs') files = argv[++i];
    else if (argv[i] === '--romfs-lib') romfs = require(path.resolve(argv[++i]));
    else if (argv[i] === '--game') game.push(argv[++i]);
    else mods.push(argv[i]);
  }
  if (!out || !mods.length) { console.error('usage: romimg.js OUT.bin [--init NAME] [--hwtest OLD.bin --bios BIOS.bin] [--romfs MANIFEST --romfs-lib ROMFS.js] [--game NAME ...] [--list] MODULE.bin ...'); process.exit(2); }
  if (files && !romfs) throw new Error('--romfs: with --romfs-lib (HydraOS\'s tools/romfs.js)');
  const { image, entries, disk } = build({ modules: mods.map(f => ({ file: f, data: fs.readFileSync(f) })), init, hwtest, bios,
    romfs: files && romfs.manifest(files), romfsLib: romfs, game });
  fs.writeFileSync(out, image);
  if (list) for (const e of entries)
    console.log('bank ' + e.bank.toString(16).padStart(2, '0') + (e.page ? ' +$' + (e.page * 256).toString(16).toUpperCase().padStart(4, '0') : '       ') + '  ' + TYPES[e.type].padEnd(8) + e.name.padEnd(12) + e.data.length + ' bytes' + (e.name === init ? '  (init)' : '') + (e.game ? '  (U36\'s list, not the directory)' : ''));
  if (list && disk) for (const f of disk.files)
    console.log('/rom' + f.path.padEnd(24) + String(f.size).padStart(7) + ' bytes, banks ' + f.banks.map(b => b.toString(16).padStart(2, '0')).join(','));
}

if (require.main === module) {
  try { main(process.argv.slice(2)); } catch (e) { console.error('romimg: ' + e.message); process.exit(1); }
}
module.exports = { build, plan, place, read, readHeader, romBank, socketBank, sums, crc16, gameList, CHIP, PAGE, GAME_CHIP, GAME_BANK, GD_BANK, GD_BASE };
