// ****************************************************************************
// romfs.js - the ROM disk (docs/design/reimplementation-from-scratch.md, §8.3; phase 3.5): the paged ROM as one disk (x, the
// storage driver's), with a partition table in its block 0, the system's banks (the module directory, the hardware
// test, the modules) a partition of their own, and a read-only HydraFS volume in the banks after the modules, which
// a system mounts where it likes (HydraOS at /rom: mount '#f' /rom x).  Its files come from a manifest (HydraOS's:
// hydra-os/romfs/romfs.txt); the volume is made with the HydraFS PC tool (hydrafs.js), stamped 2000-01-01, so each
// build makes the same; romimg.js puts it in the paged ROM image, then reads every file back as the CPU sees it (readBack).
//
//   block 0               bank 0's first block: romimg.js's signature line, then the partition table (an MBR)
//   blocks 1 ... S-1      partition 1, type $DA (not a file system): the module directory, the hardware test, the
//                         modules
//   blocks S ...          partition 2, type $7F: the HydraFS volume, from the bank after the modules, as many whole
//                         banks as its files need
// The disk is the paged ROM in socket order (romimg.js: socketBank).  Only the blocks the volume uses are in the
// image: the rest of it reads as erased ($FF), and nothing reads it.
//
// Files can be compressed (a manifest's ".compress" line), read by HydraOS as any other: each that takes fewer clusters so.
//
// From Node: manifest(file) gives the files ([{ path, data, src, packed }]); volume(files, blocks) the volume's blocks up to
// its last used one (a Buffer); table(start, blocks) block 0's partition table; readBack(read, blocks, files) checks
// each file.
'use strict';
const fs = require('fs');
const os = require('os');
const path = require('path');
const hydrafs = require('./hydrafs.js');

const BLOCK = 512, LABEL = 'ROM', PART_SYSTEM = 0xDA;
const CLUSTER_SHIFT = 1;                                      // Its clusters: 1K (a card's 4K left half of each file's last
                                                              //   one empty on average: 14 banks of the paged ROM)

// An assembler source without its comments and empty lines, and with one space where there were several: as makes the
// same program of it, and reads it sooner.  Its first line says so, and where the whole of it is.  A Lisp's or Forth's
// source (.hl, .fs), without the lines that are only a comment, or empty (but in a string)
function bare(text, whole) {
  if (/\.(hl|fs)$/.test(whole)) return bareLines(text, whole);
  const out = ['; Without its comments: ' + whole + ' has them'];
  for (const l of text.split(/\r?\n/)) {
    let i = 0, q = '', s = '';
    for (; i < l.length; i++) {
      if (!q && l[i] === '\'' && l[i + 2] === '\'') { s += l.slice(i, i + 3); i += 2; continue; }  // (A character: ';' too)
      if (!q && l[i] === ';') break;
      if (q) { if (l[i] === q) q = ''; }
      else if (l[i] === '"') q = '"';
      if (q || !/\s/.test(l[i])) s += l[i];
      else if (s[s.length - 1] !== ' ') s += ' ';
    }
    if (s.trim()) out.push(s.trimEnd());
  }
  return out.join('\n') + '\n';
}
function bareLines(text, whole) {
  const forth = whole.endsWith('.fs'), out = [(forth ? '\\' : ';') + ' Without its comments: ' + whole + ' has them'];
  let q = false;                                              // (In a string, which can go on from one line to the next: hylang's)
  for (const l of text.replace(/\r?\n$/, '').split(/\r?\n/)) {
    if (!q && (forth ? /^\s*(\\(\s|$)|$)/ : /^\s*(;|$)/).test(l)) continue;
    out.push(l);
    for (let i = 0; !forth && i < l.length; i++) {
      if (l[i] === '\\') i++;
      else if (l[i] === '"') q = !q;
      else if (l[i] === ';' && !q) break;
    }
  }
  if (q) throw new Error(whole + ': a string with no end');
  return out.join('\n') + '\n';
}

// The manifest: [{ path, data, src, packed }], from its "path source" lines (the source relative to the manifest's folder);
// "path source bare WHERE": the source without its comments, WHERE the directory that has the whole of it (as the Hydra
// names it).  ".compress PATH ...", before them: the files at these paths, and those in the directories, packed: compressed
function manifest(file) {
  const base = path.dirname(file), files = [], seen = new Set(), packed = [];
  fs.readFileSync(file, 'latin1').split(/\r?\n/).forEach((raw, n) => {
    const line = raw.replace(/;.*/, '').trim();
    if (!line) return;
    if (/^\.compress\s/.test(line)) { packed.push(...line.split(/\s+/).slice(1).map(p => '/' + p)); return; }
    const [where, src, how, whole] = line.split(/\s+/);
    if (!src) throw new Error(file + ':' + (n + 1) + ': a path on the ROM disk, then its source');
    if (how && (how !== 'bare' || !whole)) throw new Error(file + ':' + (n + 1) + ': ' + how + ': bare and a directory, or nothing');
    const names = where.split('/').filter(x => x), p = '/' + names.join('/');
    for (const name of names) if (name.length > 31) throw new Error(where + ': "' + name + '" is longer than 31 characters');
    if (seen.has(p)) throw new Error(where + ': twice');
    seen.add(p);
    const data = fs.readFileSync(path.join(base, src));
    files.push({ path: p, src, packed: packed.some(x => p === x || p.startsWith(x + '/')), data: how ? Buffer.from(bare(data.toString('latin1'), whole + '/' + names[names.length - 1]), 'latin1') : data });
  });
  return files;
}

// A HydraFS volume of `blocks` blocks with the files in it (their directories made for them; each directory's
// entries by name), stamped 2000-01-01.  OUT: its blocks up to its last used one (those after are all zeros, and
// needn't be in the image)
function volume(files, blocks) {
  const tmp = path.join(os.tmpdir(), 'hydraos-romfs-' + process.pid + '.img');
  try {
    hydrafs.setNow(0);
    hydrafs.mkfs(tmp, 0, LABEL, blocks, false, -1, CLUSTER_SHIFT);
    const v = new hydrafs.Volume(tmp);
    const sorted = [...files].sort((a, b) => (a.path < b.path ? -1 : 1));
    for (const f of sorted) {                                 // Every entry first, empty, so each directory's
      const dir = f.path.split('/').slice(0, -1).join('/');   //   clusters are in a row (a directory read in
      if (dir) v.mkdir(dir);                                  //   pieces, with an extent block, made ls /bin a
      v.put(f.path, Buffer.alloc(0));                         //   third slower); then the files' data
    }
    for (const f of sorted) {
      const size = n => Math.ceil(n / v.cluster);             // (No clusters saved: plain, which is quicker)
      v.put(f.path, f.data, undefined, f.packed && size(hydrafs.pieces(f.data).raw.length) < size(f.data.length));
    }
    v.close();
    const img = fs.readFileSync(tmp);
    let used = img.length / BLOCK;
    while (used > 0 && !img.subarray((used - 1) * BLOCK, used * BLOCK).some(x => x)) used--;
    return Buffer.from(img.subarray(0, used * BLOCK));
  } finally { fs.rmSync(tmp, { force: true }); }
}

// Block 0's partition table: partition 1 the system's banks (blocks 1 to start - 1), partition 2 the volume (`blocks`
// from `start`).  OUT: 512 bytes (the table at $1BE, $55 $AA at the end, zeros before: room for a signature line)
function table(start, blocks) {
  return hydrafs.mbrMake([{ type: PART_SYSTEM, start: 1, blocks: start - 1 }, { type: hydrafs.PART_TYPE, start, blocks }]);
}

// Every file read back from the disk's first `blocks` blocks (read(n): block n, as the CPU sees it), as a HydraFS
// found through block 0's partition table, as the Hydra finds it: each must be its source, byte for byte, wherever
// its blocks are.  OUT: [{ path, size, src, banks }]; throws if one differs
function readBack(read, blocks, files) {
  const tmp = path.join(os.tmpdir(), 'hydraos-romfs-check-' + process.pid + '.img'), disk = Buffer.alloc(blocks * BLOCK);
  for (let n = 0; n < blocks; n++) read(n).copy(disk, n * BLOCK);
  fs.writeFileSync(tmp, disk);
  try {
    const v = new hydrafs.Volume(tmp), out = [];
    for (const f of files) {
      const e = v.walk(f.path), got = v.read(e);
      if (!got.equals(f.data)) throw new Error('the ROM disk\'s ' + f.path + ' doesn\'t read back as ' + f.src);
      const banks = new Set();
      for (const x of v.extents(e)) for (let c = x.start; c < x.start + x.len; c++) banks.add(Math.floor((v.base + v.clusterBlock(c)) / 32));
      out.push({ path: f.path, size: f.data.length, packed: e.packed, src: f.src, banks: [...banks].sort((a, b) => a - b) });
    }
    v.close();
    return out;
  } finally { fs.rmSync(tmp, { force: true }); }
}

module.exports = { manifest, volume, table, readBack };
