// fatimg.js - a disk image as a PC formats and writes one, for the fat tool's test: FAT12, FAT16 or FAT32, with a table of
// partitions before it or none, its files' clusters in a row or scattered.  make(options) gives its bytes:
//   bits      12, 16 or 32 (the clusters are as many as that takes: the image isn't small for 32, but it's nearly all 0s)
//   mbr       true: a partition, from sector 2048 on
//   scatter   true: each file's clusters apart from each other, and backwards
//   files     [path, bytes (null: a directory)], in order; a directory before what's in it
'use strict';

const SECTOR = 512;
const DATE = (26 + 20) << 9 | 12 << 5 | 25, TIME = 13 << 11 | 45 << 5;      // 2026-12-25 13:45
const PLACES = [1, 3, 5, 7, 9, 14, 16, 18, 20, 22, 24, 28, 30];

// A name's short one, not one of those in taken: as it is if it can be (in one case each side of its .), or LETTER~1.TXT
function shorten(name, taken) {
  const m = /^([^.]{1,8})(?:\.([^.]{1,3}))?$/.exec(name);
  const one = s => s === s.toUpperCase() || s === s.toLowerCase();
  if (m && /^[\w~-]+$/.test(m[1]) && one(m[1]) && (!m[2] || (/^\w+$/.test(m[2]) && one(m[2])))) {
    const flags = (m[1] !== m[1].toUpperCase() ? 0x08 : 0) | (m[2] && m[2] !== m[2].toUpperCase() ? 0x10 : 0);
    return { short: m[1].toUpperCase().padEnd(8) + (m[2] || '').toUpperCase().padEnd(3), flags, long: false };
  }
  const dot = name.lastIndexOf('.'), clean = s => s.toUpperCase().replace(/[^A-Z0-9_-]/g, '');
  const a = clean(dot > 0 ? name.slice(0, dot) : name), b = clean(dot > 0 ? name.slice(dot + 1) : '').slice(0, 3);
  for (let i = 1; ; i++) {
    const s = (a.slice(0, 7 - String(i).length) + '~' + i).padEnd(8) + b.padEnd(3);
    if (!taken.has(s)) return { short: s, flags: 0, long: true };
  }
}

// One entry: its short name's 11 characters
function entry(short, flags, attr, first, size) {
  const e = Buffer.alloc(32);
  e.write(short, 0, 'latin1'); e[11] = attr; e[12] = flags;
  e.writeUInt16LE(first >>> 16, 20); e.writeUInt16LE(TIME, 22); e.writeUInt16LE(DATE, 24);
  e.writeUInt16LE(first & 0xFFFF, 26); e.writeUInt32LE(size, 28);
  return e;
}

// name's entries in a directory (the long name's pieces, the last first, then its own)
function entries(name, taken, attr, first, size) {
  const { short, flags, long } = shorten(name, taken);
  taken.add(short);
  const out = [];
  if (long) {
    let sum = 0;
    for (let i = 0; i < 11; i++) sum = ((sum & 1) << 7 | sum >> 1) + short.charCodeAt(i) & 255;
    const n = Math.ceil(name.length / 13);
    for (let i = n; i > 0; i--) {
      const e = Buffer.alloc(32, 0xFF);
      e[0] = i | (i === n ? 0x40 : 0); e[11] = 0x0F; e[12] = 0; e[13] = sum; e.writeUInt16LE(0, 26);
      for (let j = 0; j < 13; j++) {
        const at = (i - 1) * 13 + j;
        if (at <= name.length) e.writeUInt16LE(at < name.length ? name.charCodeAt(at) : 0, PLACES[j]);
      }
      out.push(e);
    }
  }
  out.push(entry(short, flags, attr, first, size));
  return Buffer.concat(out);
}

function make({ bits, mbr, scatter, files, per = bits === 12 ? 4 : 1 }) {
  const clusters = bits === 12 ? 700 : bits === 16 ? 4300 : 65600;
  const reserved = bits === 32 ? 32 : 1, rootents = bits === 32 ? 0 : 112;
  const perfat = Math.ceil((clusters + 2) * bits / 8 / SECTOR), start = mbr ? 2048 : 0;
  const root = reserved + 2 * perfat, data = root + rootents / 16, total = data + clusters * per;
  const img = Buffer.alloc((start + total) * SECTOR);
  const disk = img.subarray(start * SECTOR), fat = Buffer.alloc(perfat * SECTOR);
  const EOC = 0x0FFFFFFF & (bits === 32 ? 0x0FFFFFFF : (1 << bits) - 1);
  const set = (c, v) => {
    if (bits === 32) fat.writeUInt32LE(v >>> 0, c * 4);
    else if (bits === 16) fat.writeUInt16LE(v, c * 2);
    else {
      const at = c + (c >> 1), w = fat.readUInt16LE(at);
      fat.writeUInt16LE(c & 1 ? (w & 0x000F) | v << 4 : (w & 0xF000) | v, at);
    }
  };
  set(0, EOC & ~7); set(1, EOC);
  let next = 2;
  const write = bytes => {                              // Its first cluster
    const n = Math.ceil(bytes.length / (per * SECTOR));
    if (!n) return 0;
    const at = [];
    for (let i = 0; i < n; i++) at.push(scatter ? next + 2 * (n - 1 - i) + 1 : next + i);
    next += scatter ? 2 * n : n;
    if (next > clusters + 2) throw new Error('fatimg: full');
    at.forEach((c, i) => {
      bytes.copy(disk, (data + (c - 2) * per) * SECTOR, i * per * SECTOR, (i + 1) * per * SECTOR);
      set(c, i + 1 < n ? at[i + 1] : EOC);
    });
    return at[0];
  };
  // The tree: each directory made once what's in it is
  const tree = { kids: [] }, dirs = new Map([['', tree]]);
  for (const [p, bytes] of files) {
    const i = p.lastIndexOf('/'), node = { name: p.slice(i + 1), bytes, kids: bytes ? null : [] };
    dirs.get(i < 0 ? '' : p.slice(0, i)).kids.push(node);
    if (!bytes) dirs.set(p, node);
  }
  const build = (dir, parent, own) => {                 // A directory's bytes (own, parent: its cluster and its parent's)
    const taken = new Set(), out = [];
    if (dir !== tree) {
      out.push(entry('.          ', 0, 0x10, own, 0), entry('..         ', 0, 0x10, parent, 0));
    } else out.push(entry('HYDRACARD  ', 0, 0x08, 0, 0));
    out.push(entry('\xE5EMOVED TXT', 0, 0x20, 0, 9));       // (One removed)
    for (const k of dir.kids) {
      if (k.bytes) k.first = write(k.bytes);
      else {                                            // (Its length first, to have its clusters: its own number's in it)
        const size = build(k, 0, 0).length, n = Math.max(1, Math.ceil(size / (per * SECTOR)));
        const kept = next; k.first = write(Buffer.alloc(n * per * SECTOR));
        const bytes2 = Buffer.alloc(n * per * SECTOR); build(k, dir === tree ? 0 : own, k.first).copy(bytes2);
        const after = next; next = kept; write(bytes2); next = after;
      }
      out.push(entries(k.name, taken, k.bytes ? 0x20 : 0x10, k.first, k.bytes ? k.bytes.length : 0));
    }
    return Buffer.concat(out);
  };
  let rootat = 0;
  if (bits === 32) {
    rootat = 2; next = 2;
    const n = 4, room = Buffer.alloc(n * SECTOR), was = scatter;
    scatter = false; write(room); scatter = was;
    const bytes = build(tree, 0, 2); bytes.copy(room);
    const kept = next; next = 2; scatter = false; write(room); scatter = was; next = kept;
  } else build(tree, 0, 0).copy(disk, root * SECTOR);
  // The boot sector
  const b = disk;
  b.set([0xEB, bits === 32 ? 0x58 : 0x3C, 0x90]); b.write('MSDOS5.0', 3); b.writeUInt16LE(SECTOR, 11); b[13] = per; b.writeUInt16LE(reserved, 14);
  b[16] = 2; b.writeUInt16LE(rootents, 17); b[21] = 0xF8; b.writeUInt16LE(63, 24); b.writeUInt16LE(255, 26); b.writeUInt32LE(start, 28);
  if (total < 65536) b.writeUInt16LE(total, 19); else b.writeUInt32LE(total, 32);
  if (bits === 32) {
    b.writeUInt32LE(perfat, 36); b.writeUInt32LE(rootat, 44); b.writeUInt16LE(1, 48); b.writeUInt16LE(6, 50);
    b[64] = 0x80; b[66] = 0x29; b.write('HYDRACARD  FAT32   ', 71);
  } else {
    b.writeUInt16LE(perfat, 22); b[36] = 0x80; b[38] = 0x29; b.write('HYDRACARD  FAT' + bits + '   ', 43);
  }
  b.writeUInt16LE(0xAA55, 510);
  if (bits === 32) {                                    // (Its information sector, and the copies of both)
    b.writeUInt32LE(0x41615252, 512); b.writeUInt32LE(0x61417272, 996); b.writeUInt32LE(0xFFFFFFFF, 1000);
    b.writeUInt32LE(0xFFFFFFFF, 1004); b.writeUInt32LE(0xAA550000, 1020);
    b.copy(b, 6 * SECTOR, 0, 2 * SECTOR);
  }
  fat.copy(disk, reserved * SECTOR); fat.copy(disk, (reserved + perfat) * SECTOR);
  if (mbr) {
    img[446] = 0x80; img[450] = bits === 32 ? 0x0C : bits === 16 ? 0x0E : 0x01;
    img.writeUInt32LE(start, 454); img.writeUInt32LE(total, 458); img.writeUInt16LE(0xAA55, 510);
  }
  return img;
}

module.exports = { make };
