#!/usr/bin/env node
// ****************************************************************************
// hydrafs.js - HydraFS card images on the PC (the format: docs/design/plans/HYDRAFS.md).  Makes test cards for the
// emulator (--sd), and moves files to and from a real card's image (written or read with a disk imager).
//
// Usage: node hydrafs.js COMMAND IMAGE [ARGS]
//   mkfs IMAGE MB [LABEL] [-q] [-p FATMB]  a new, empty HydraFS image of MB megabytes (an existing file is
//                               replaced); -q: as the Hydra's quick format makes one (version 2: no free map
//                               written); -p: in a partition (a partition table in block 0), after a FAT
//                               one of FATMB megabytes from block 2048, left unformatted (0: none)
//   info IMAGE                  the label, size, and free space
//   ls IMAGE [-l] [PATH]        a directory's entries ("name size", "name/" for a directory), as the
//                               Hydra's text directory read gives them; or one file's.  -l: with each
//                               one's stamp as a date and time, as the Hydra's ls -l shows it
//   put IMAGE [-z] FILE PATH    copy a PC file in (PATH: the new name, or a directory to put it in); -z: compressed
//   get IMAGE PATH FILE         copy a file out to the PC
//   mkdir IMAGE PATH            make a directory (and any missing ones above it)
//   rm IMAGE PATH               remove a file, or an empty directory
//   import IMAGE [-z] FOLDER [PATH]  copy a whole PC folder tree in (to PATH, default the root); -z: compressed
//   compress IMAGE [-d] PATH    compress a file; -d: make it plain again.  A directory: all that's in it, and what's
//                               made in it from now on
//   check IMAGE                 check the free map against the files (lost or doubly used clusters), and the compressed
//                               files' pieces
// Paths on the card start at its root: /games/star.frt (the Hydra sees it as /sd/N/games/star.frt); the
// first / can be left out (in Git Bash, leave it out: it turns /games into a Windows path).
//
// A compressed file reads, and is written, as any other here (a write packs the whole of it again); its size is its
// bytes', unpacked.  A card with one on it is version 3, which an older HydraOS doesn't read.  A directory can be marked as
// compressed: the files and directories made in it are.
//
// A card with a partition table has its HydraFS in its partition of type PART_TYPE ($7F), which the other
// commands find, as the Hydra does.
//
// As a module: require('./hydrafs.js') gives { mkfs, Volume }, e.g. for the tests' cards; setNow(s) stamps
// everything with s (seconds since 2000) instead of the PC's time, for an image that builds the same each time.
// A Volume also serves an image to a Hydra as /pc (HydraOS's pc/lib/pcfs.js: the PC tool's FOLDER can be an image): for that it
// reads and writes at any offset (into a hole too), sets a file's length, renames, and sets the read-only bit;
// what it can't do it says with a Node.js error's code (ENOENT, ENOTDIR, EEXIST, ENOTEMPTY, ENOSPC, EINVAL,
// ENAMETOOLONG, EPERM), which pcfs.js makes the Hydra's error.
// ****************************************************************************
'use strict';
const fs = require('fs');
const path = require('path');
const { packPiece, unpackPiece } = require('./pack.js');

const BLOCK = 512, CLUSTER_SHIFT = 3;                        // (A card's clusters: 4K.  A volume's own are its superblock's, 1K-4K)
const ENTRY = 64, NAME_MAX = 31, MAP_BITS = BLOCK * 8, EXT_PER_BLOCK = 84, EXT_MAX = 0xFFFF;
const MAGIC = 'HYDRAFS1', VERSION_FULL = 1, VERSION = 2, VERSION_PACKED = 3, ROOT_LOC = { block: 0, off: 64 };
const MODE_DIR = 0x80, MODE_APPEND = 0x40, MODE_PACKED = 0x20, MODE_RO = 0x01;
// A compressed file (MODE_PACKED): pieces of 4K, each packed on its own and in blocks of its own, or as it is if that
// takes no more.  A piece's form: its blocks (0: none, its bytes all zeros), and F_PACKED.  With one piece, its form is in
// the entry, with where it is, block 0 or 8 of the file's (F_PLACE: that * 2); with more, the entry has F_MAP, and every
// MAP_GAP'th block of the file, from its first, is kept for the map: block k * MAP_GAP has pieces k * MAP_GAP to
// k * MAP_GAP + MAP_GAP - 1, 4 bytes each: the piece's first block in the file (3), and its form.  A file cut short has the
// pieces it had: what's past its end, in one of them or in the map, means nothing
const PIECE = 4096, F_PACKED = 0x80, F_MAP = 0x40, F_PLACE = 0x30, F_BLOCKS = 0x0F, MAP_GAP = BLOCK / 4;
const mapAt = n => Math.floor(n / MAP_GAP) * MAP_GAP * BLOCK + n % MAP_GAP * 4;   // (Piece n's place in the map)
const PART_TYPE = 0x7F, PART_FAT32 = 0x0C, PART_ALIGN = 2048;
// A hole: an extent whose first cluster is HOLE: its clusters read as zeros, and aren't the card's
const HOLE = 0xFFFFFFFF, isHole = x => x.start === HOLE;

// A stamp is the Hydra clock's time: seconds since 2000-01-01 00:00:00, local time (as the Hydra's clock is
// set).  Now, on the PC; and a stamp as the Hydra shows it (/dev/time, ls -l)
const EPOCH = Date.UTC(2000, 0, 1) / 1000;
let fixedNow = null;                                           // (setNow: a fixed time, for images that must build the same)
const hydraNow = () => fixedNow !== null ? fixedNow : Math.max(0, Math.floor(Date.now() / 1000 - new Date().getTimezoneOffset() * 60 - EPOCH));
const setNow = s => { fixedNow = s; };
// An error with a Node.js error's code, for a caller that answers by it (pcfs.js)
const fail = (msg, code) => Object.assign(new Error(msg), { code });
const stampText = s => new Date((s + EPOCH) * 1000).toISOString().slice(0, 19).replace('T', ' ');

// A partition table in block 0 (a Buffer), as the Hydra reads one: $55 $AA, and each entry's status $00 or
// $80.  Its entries ({ type, start, blocks }), or null
function mbrParts(b0) {
  if (b0[510] !== 0x55 || b0[511] !== 0xAA) return null;
  const parts = [];
  for (let i = 0; i < 4; i++) {
    const o = 446 + i * 16;
    if (b0[o] !== 0 && b0[o] !== 0x80) return null;
    parts.push({ type: b0[o + 4], start: b0.readUInt32LE(o + 8), blocks: b0.readUInt32LE(o + 12) });
  }
  return parts;
}

// A partition table: the entries ({ type, start, blocks }) in a block 0
function mbrMake(parts) {
  const b0 = Buffer.alloc(BLOCK);
  parts.forEach((p, i) => {
    const o = 446 + i * 16;
    b0.set([0xFE, 0xFF, 0xFF, p.type, 0xFE, 0xFF, 0xFF], o + 1);
    b0.writeUInt32LE(p.start, o + 8); b0.writeUInt32LE(p.blocks, o + 12);
  });
  b0[510] = 0x55; b0[511] = 0xAA;
  return b0;
}

// A compressed file's blocks, its bytes `data`: { form: its entry's, raw: them, in a row }
function pieces(data) {
  const list = [], many = data.length > PIECE;
  let at = many ? 1 : 0;                                             // (The next free block)
  for (let pos = 0; pos < data.length; pos += PIECE) {
    const plain = data.subarray(pos, pos + PIECE), all = Math.ceil(plain.length / BLOCK);
    let bytes = plain, form = all;
    if (!plain.some(x => x)) form = 0;
    else { const p = packPiece(plain), n = Math.ceil(p.length / BLOCK); if (n < all) { bytes = p; form = F_PACKED | n; } }
    const n = form & F_BLOCKS;
    if (many && n && (at % MAP_GAP === 0 || at % MAP_GAP + n > MAP_GAP)) at = Math.ceil(at / MAP_GAP) * MAP_GAP + 1;
    list.push({ block: n ? at : 0, form, bytes });
    at += n;
  }
  const map = many ? Math.floor((list.length - 1) / MAP_GAP) * MAP_GAP + 1 : 0;   // (The map's end)
  const raw = Buffer.alloc(Math.max(at, map) * BLOCK);
  list.forEach((p, i) => {
    if (p.form) raw.set(p.bytes, p.block * BLOCK);
    if (many) raw.writeUInt32LE(p.block + p.form * 0x1000000, mapAt(i));
  });
  return { form: many ? F_MAP : list.length ? list[0].form : 0, raw };
}

// A directory entry (64 bytes, at loc: its block and offset)
class Entry {
  constructor(buf, loc) { this.buf = buf; this.loc = loc; }
  get name() { const n = this.buf.indexOf(0); return this.buf.toString('latin1', 0, n < 0 || n > 32 ? 32 : n); }
  set name(s) { this.buf.fill(0, 0, 32); this.buf.write(s, 0, 'latin1'); }
  get free() { return this.buf[0] === 0; }
  get mode() { return this.buf[32]; } set mode(v) { this.buf[32] = v; }
  get isDir() { return (this.mode & MODE_DIR) !== 0; }
  get packed() { return !this.isDir && (this.mode & MODE_PACKED) !== 0; }
  get form() { return this.buf[33]; } set form(v) { this.buf[33] = v; }
  get qver() { return this.buf.readUInt16LE(34); } set qver(v) { this.buf.writeUInt16LE(v & 0xFFFF, 34); }
  get qid() { return this.buf.readUInt32LE(36); } set qid(v) { this.buf.writeUInt32LE(v >>> 0, 36); }
  get size() { return this.buf.readUInt32LE(40); } set size(v) { this.buf.writeUInt32LE(v >>> 0, 40); }
  get stamp() { return this.buf.readUInt32LE(44); } set stamp(v) { this.buf.writeUInt32LE(v >>> 0, 44); }
  ext(i) { return { start: this.buf.readUInt32LE(48 + i * 6), len: this.buf.readUInt16LE(52 + i * 6) }; }
  setExt(i, e) { this.buf.writeUInt32LE(e ? e.start : 0, 48 + i * 6); this.buf.writeUInt16LE(e ? e.len : 0, 52 + i * 6); }
  get extBlock() { return this.buf.readUInt32LE(60); } set extBlock(v) { this.buf.writeUInt32LE(v >>> 0, 60); }
}

// Make an empty HydraFS image: MB megabytes (or blocks, if given), with a label.  quick: as the Hydra's quick
// format: version 2, with none of the free map written (it reads as all free until it's used).  fatMb >= 0:
// in a partition, after a FAT one of fatMb megabytes (0: none) from block PART_ALIGN (unformatted)
function mkfs(file, mb, label = '', blocks = Math.floor(mb * 1024 * 1024 / BLOCK), quick = false, fatMb = -1, shift = CLUSTER_SHIFT) {
  if (shift < 1 || shift > 3) throw new Error('clusters of 1 to 4K (a shift of 1 to 3)');
  const CLUSTER_BLOCKS = 1 << shift;
  if (label.length > NAME_MAX) throw new Error('the label is longer than ' + NAME_MAX + ' characters');
  const mapBlocks = Math.ceil(Math.floor((blocks - 1) / CLUSTER_BLOCKS) / MAP_BITS);
  const dataStart = 1 + mapBlocks, clusters = Math.floor((blocks - dataStart) / CLUSTER_BLOCKS);
  if (clusters < 2) throw new Error('too small for HydraFS');
  const fd = fs.openSync(file, 'w+');
  let base = 0;
  if (fatMb >= 0) {                                                  // The partition table
    const fatBlocks = fatMb * 2048, parts = [];
    if (fatBlocks) parts.push({ type: PART_FAT32, start: PART_ALIGN, blocks: fatBlocks });
    base = Math.ceil((PART_ALIGN + fatBlocks) / PART_ALIGN) * PART_ALIGN;
    parts.push({ type: PART_TYPE, start: base, blocks });
    fs.writeSync(fd, mbrMake(parts), 0, BLOCK, 0);
  }
  fs.ftruncateSync(fd, (base + blocks) * BLOCK);
  const sb = Buffer.alloc(BLOCK);
  sb.write(MAGIC, 0, 'latin1');
  sb[8] = quick ? VERSION : VERSION_FULL; sb[9] = shift;
  sb.writeUInt32LE(clusters, 12); sb.writeUInt32LE(1, 16); sb.writeUInt32LE(mapBlocks, 20);
  sb.writeUInt32LE(dataStart, 24); sb.writeUInt32LE(clusters, 28); sb.writeUInt32LE(0, 32);
  sb.writeUInt32LE(2, 36); sb.writeUInt32LE(hydraNow(), 40);        // Next qid (the root has 1), the latest stamp
  const root = new Entry(sb.subarray(64, 128), ROOT_LOC);
  root.name = '/'; root.mode = MODE_DIR; root.qid = 1;
  sb.write(label, 128, 'latin1');
  fs.writeSync(fd, sb, 0, BLOCK, base * BLOCK);
  const zero = Buffer.alloc(BLOCK);                                  // The free map: all free
  if (!quick) for (let b = 0; b < mapBlocks; b++) fs.writeSync(fd, zero, 0, BLOCK, (base + 1 + b) * BLOCK);
  fs.closeSync(fd);
}

class Volume {
  // readOnly: the image opened for reading only (nothing's written to it: no flush as it's closed).  now: this
  // volume's stamps (seconds since 2000), whatever setNow says: a test's /pc image, built before the ROM disk is.  file: an
  // image's name, or a card, { read(n) -> 512 bytes, write(n, bytes) }, such as the emulator's (sim/lib/sd.js)
  constructor(file, { readOnly = false, now } = {}) {
    this.readOnly = readOnly;
    this.now = now;
    this.card = typeof file === 'string' ? null : file;
    this.fd = this.card ? -1 : fs.openSync(file, readOnly ? 'r' : 'r+');
    this.base = 0;                                                   // (Its first block: its partition's)
    this.sb = this.readBlock(0);
    const part = this.sb.toString('latin1', 0, 8) !== MAGIC && (mbrParts(this.sb) || []).find(p => p.type === PART_TYPE);
    if (part) { this.base = part.start; this.sb = this.readBlock(0); }
    if (this.sb.toString('latin1', 0, 8) !== MAGIC) throw new Error((this.card ? 'the card' : file) + ' isn\'t a HydraFS image');
    if (this.sb[8] < VERSION_FULL || this.sb[8] > VERSION_PACKED || this.sb[9] < 1 || this.sb[9] > 3) throw new Error('HydraFS version ' + this.sb[8] + ' isn\'t supported');
    this.cblocks = 1 << this.sb[9]; this.cluster = BLOCK * this.cblocks;   // (Its clusters: blocks, bytes)
    this.map = new Map();                                            // Free map blocks read so far
  }
  close() { if (!this.readOnly) this.flush(); if (!this.card) fs.closeSync(this.fd); }

  readBlock(b) { if (this.card) return Buffer.from(this.card.read(this.base + b)); const buf = Buffer.alloc(BLOCK); fs.readSync(this.fd, buf, 0, BLOCK, (this.base + b) * BLOCK); return buf; }
  writeBlock(b, buf) { if (this.card) this.card.write(this.base + b, Buffer.from(buf)); else fs.writeSync(this.fd, buf, 0, BLOCK, (this.base + b) * BLOCK); }

  // The superblock's numbers
  get clusters() { return this.sb.readUInt32LE(12); }
  get mapStart() { return this.sb.readUInt32LE(16); }
  get mapBlocks() { return this.sb.readUInt32LE(20); }
  get version() { return this.sb[8]; }
  // It has a compressed file on it, or is about to
  packedVersion() {
    if (this.version === VERSION_FULL) this.sb.writeUInt32LE(this.mapBlocks, 44);
    this.sb[8] = VERSION_PACKED;
  }
  // The free map's blocks written (version 2 and on: the rest read as all free; version 1: all of them)
  get mapInit() { return this.version === VERSION_FULL ? this.mapBlocks : this.sb.readUInt32LE(44); }
  set mapInit(n) { this.sb.writeUInt32LE(n, 44); }
  get dataStart() { return this.sb.readUInt32LE(24); }
  get freeCount() { return this.sb.readUInt32LE(28); } set freeCount(v) { this.sb.writeUInt32LE(v, 28); }
  get hint() { return this.sb.readUInt32LE(32); } set hint(v) { this.sb.writeUInt32LE(v >>> 0, 32); }
  get label() { const n = this.sb.indexOf(0, 128); return this.sb.toString('latin1', 128, Math.min(n, 160)); }
  nextQid() { const q = this.sb.readUInt32LE(36); this.sb.writeUInt32LE(q + 1, 36); return q; }
  nextStamp() { const s = this.now !== undefined ? this.now : hydraNow(); this.sb.writeUInt32LE(s, 40); return s; }   // (The superblock keeps the latest)
  flush() {
    for (const [b, buf] of this.map) if (buf.dirty) { this.writeBlock(b, buf); buf.dirty = false; }
    this.sb.set(this.root.buf, 64);
    this.writeBlock(0, this.sb);
  }

  // The free map: 1 bit per cluster (1 = in use)
  mapBlock(c) {
    const i = Math.floor(c / MAP_BITS), b = this.mapStart + i;
    if (!this.map.has(b)) {                                          // (Not written yet: all free, not read)
      const buf = i >= this.mapInit ? Object.assign(Buffer.alloc(BLOCK), { fresh: true }) : this.readBlock(b);
      this.map.set(b, buf);
    }
    return this.map.get(b);
  }
  // A map block about to change that isn't on the card yet: zeros on the card for it and the unwritten ones
  // before it, and the count takes them in (as the Hydra's HFS_MAP_WRITTEN does)
  mapWritten(c) {
    const i = Math.floor(c / MAP_BITS), zero = Buffer.alloc(BLOCK);
    for (let j = this.mapInit; j <= i; j++) {
      this.writeBlock(this.mapStart + j, zero);
      const m = this.map.get(this.mapStart + j); if (m) m.fresh = false;
    }
    this.mapInit = i + 1;
  }
  used(c) { return (this.mapBlock(c)[(c % MAP_BITS) >> 3] >> (c & 7)) & 1; }
  setUsed(c, on) {
    const m = this.mapBlock(c), i = (c % MAP_BITS) >> 3;
    if (m.fresh) this.mapWritten(c);
    m[i] = on ? m[i] | (1 << (c & 7)) : m[i] & ~(1 << (c & 7)); m.dirty = true;
  }
  // A run of up to n free clusters: at `near` if it's free, else the first one from the hint
  alloc(n, near = -1) {
    let start = -1;
    if (near >= 0 && near < this.clusters && !this.used(near)) start = near;
    for (let i = 0; start < 0 && i < this.clusters; i++) {
      const c = (this.hint + i) % this.clusters;
      if (!this.used(c)) start = c;
    }
    if (start < 0) throw fail('the card is full', 'ENOSPC');
    let len = 0;
    while (len < n && len < EXT_MAX && start + len < this.clusters && !this.used(start + len)) this.setUsed(start + len++, true);
    this.freeCount -= len; this.hint = (start + len) % this.clusters;
    return { start, len };
  }
  release(start, len) {
    for (let c = start; c < start + len; c++) { if (!this.used(c)) throw new Error('cluster ' + c + ' was free already'); this.setUsed(c, false); }
    this.freeCount += len;
  }
  clusterBlock(c) { return this.dataStart + c * this.cblocks; }

  // Entries
  get root() { if (!this._root) this._root = new Entry(Buffer.from(this.sb.subarray(64, 128)), ROOT_LOC); return this._root; }
  readEntry(loc) {
    if (loc.block === 0) return this.root;
    return new Entry(this.readBlock(loc.block).subarray(loc.off, loc.off + ENTRY), loc);
  }
  writeEntry(e) {
    if (e.loc.block === 0) return;                                   // The root: in the superblock (flush)
    const b = this.readBlock(e.loc.block);
    b.set(e.buf, e.loc.off);
    this.writeBlock(e.loc.block, b);
  }
  touch(e) { e.qver = e.qver + 1; e.stamp = this.nextStamp(); }

  // A file's extents: the entry's two, then its extent blocks'
  extents(e) {
    const list = [];
    for (let i = 0; i < 2; i++) { const x = e.ext(i); if (x.len) list.push(x); }
    for (let b = e.extBlock; b; ) {
      const buf = this.readBlock(b), n = buf.readUInt16LE(4);
      for (let i = 0; i < n; i++) list.push({ start: buf.readUInt32LE(8 + i * 6), len: buf.readUInt16LE(12 + i * 6) });
      b = buf.readUInt32LE(0);
    }
    return list;
  }
  extentBlocks(e) {
    const list = [];
    for (let b = e.extBlock; b; b = this.readBlock(b).readUInt32LE(0)) list.push(b);
    return list;
  }
  // Store a file's extents: the first two in the entry, the rest in a chain of extent blocks (a cluster
  // each, its first block)
  setExtents(e, list) {
    for (const b of this.extentBlocks(e)) this.release((b - this.dataStart) / this.cblocks, 1);
    e.setExt(0, list[0]); e.setExt(1, list[1]); e.extBlock = 0;
    const rest = list.slice(2), blocks = [];
    for (let i = 0; i < rest.length; i += EXT_PER_BLOCK) blocks.push(this.clusterBlock(this.alloc(1).start));
    blocks.forEach((b, j) => {
      const buf = Buffer.alloc(BLOCK), part = rest.slice(j * EXT_PER_BLOCK, (j + 1) * EXT_PER_BLOCK);
      buf.writeUInt32LE(blocks[j + 1] || 0, 0); buf.writeUInt16LE(part.length, 4);
      part.forEach((x, i) => { buf.writeUInt32LE(x.start, 8 + i * 6); buf.writeUInt16LE(x.len, 12 + i * 6); });
      this.writeBlock(b, buf);
    });
    if (blocks.length) e.extBlock = blocks[0];
  }
  // The block holding byte `pos` of a file (-1: it's in a hole)
  fileBlock(e, pos, list = this.extents(e)) {
    let c = Math.floor(pos / this.cluster);
    for (const x of list) {
      if (c < x.len) return isHole(x) ? -1 : this.clusterBlock(x.start + c) + Math.floor((pos % this.cluster) / BLOCK);
      c -= x.len;
    }
    throw new Error('offset ' + pos + ' is past the file\'s clusters');
  }

  read(e, pos = 0, len = e.size - pos) {
    const want = Math.max(0, Math.min(len, e.size - pos));
    if (!e.packed) return this.readRaw(e, pos, want);
    const out = [];
    for (let n = Math.floor(pos / PIECE); n * PIECE < pos + want; n++) out.push(this.readPiece(e, n));
    return Buffer.from(Buffer.concat(out).subarray(pos % PIECE, pos % PIECE + want));
  }
  // A compressed file's piece n: where it is ({ block: its first in the file, form }), and its bytes
  piece(e, n) {
    if (!(e.form & F_MAP)) return { block: (e.form & F_PLACE) >> 1, form: e.form & ~F_PLACE };
    const m = this.readRaw(e, mapAt(n), 4);
    return { block: m.readUIntLE(0, 3), form: m[3] };
  }
  readPiece(e, n) {
    const len = Math.min(PIECE, e.size - n * PIECE), { block, form } = this.piece(e, n), blocks = form & F_BLOCKS;
    if (!blocks) return Buffer.alloc(len);
    const b = this.readRaw(e, block * BLOCK, blocks * BLOCK);
    if (form & F_PACKED) return unpackPiece(b, len);
    if (blocks * BLOCK < len) throw fail(e.name + ': piece ' + n + ' is damaged', 'EIO');
    return Buffer.from(b.subarray(0, len));
  }
  // A compressed file's bytes made `data`, all of them
  writePacked(e, data) {
    const { form, raw } = pieces(data);
    this.packedVersion();
    this.empty(e);
    e.mode |= MODE_PACKED;
    e.form = form;
    if (raw.length) this.writeRaw(e, 0, raw);
    e.size = data.length;
    this.touch(e);
    this.writeEntry(e);
  }
  // A file made compressed, or plain, its bytes the same; a directory, all in it, and what's made in it
  setPacked(e, on) {
    if (e.isDir) {
      if (on) this.packedVersion();
      e.mode = on ? e.mode | MODE_PACKED : e.mode & ~MODE_PACKED;
      this.touch(e);
      this.writeEntry(e);
      for (const x of [...this.entries(e)]) if (!x.free) this.setPacked(x, on);
      return;
    }
    if (e.packed === !!on) return;
    const data = this.read(e);
    if (on) { this.writePacked(e, data); return; }
    this.empty(e);
    e.mode &= ~MODE_PACKED;
    if (data.length) this.write(e, 0, data);
    else { this.touch(e); this.writeEntry(e); }
  }
  // The bytes in a file's clusters, whatever they are
  readRaw(e, pos, len) {
    const out = Buffer.alloc(len), list = this.extents(e);
    for (let done = 0; done < out.length; ) {
      const p = pos + done, off = p % BLOCK, n = Math.min(BLOCK - off, out.length - done);
      const b = this.fileBlock(e, p, list);
      if (b >= 0) this.readBlock(b).copy(out, done, off, off + n);    // (A hole's: zeros)
      done += n;
    }
    return out;
  }
  // A file's extents with no hole among its clusters c0 to c1 - 1 (those written next): a hole's part there
  // becomes clusters of the card's, zeros in them, the rest of it a hole still
  unhole(list, c0, c1) {
    const out = [], zero = Buffer.alloc(BLOCK);
    let c = 0;
    for (const x of list) {
      const a = Math.max(c0, c), b = Math.min(c1, c + x.len);
      if (!isHole(x) || a >= b) out.push(x);
      else {
        if (a > c) out.push({ start: HOLE, len: a - c });
        for (let need = b - a; need > 0; ) {
          const got = this.alloc(need);
          for (let k = 0; k < got.len * this.cblocks; k++) this.writeBlock(this.clusterBlock(got.start) + k, zero);
          out.push(got);
          need -= got.len;
        }
        if (b < c + x.len) out.push({ start: HOLE, len: c + x.len - b });
      }
      c += x.len;
    }
    return out;
  }
  // Write data at pos (growing the file: its last extent if the next cluster is free, else new extents; past
  // the end, zeros before it, written: this tool makes no holes; one it writes into gets its clusters)
  write(e, pos, data) {
    if (e.packed) {
      const was = this.read(e), all = Buffer.alloc(Math.max(was.length, pos + data.length));
      was.copy(all);
      data.copy(all, pos);
      this.writePacked(e, all);
      return;
    }
    if (pos > e.size) { data = Buffer.concat([Buffer.alloc(pos - e.size), data]); pos = e.size; }
    this.writeRaw(e, pos, data);
    if (pos + data.length > e.size) e.size = pos + data.length;
    this.touch(e);
    this.writeEntry(e);
  }
  writeRaw(e, pos, data) {
    const end = pos + data.length;
    const list = this.unhole(this.extents(e), Math.floor(pos / this.cluster), Math.ceil(end / this.cluster));
    let have = list.reduce((s, x) => s + x.len, 0), need = Math.ceil(end / this.cluster);
    while (have < need) {
      const last = list[list.length - 1];
      const got = this.alloc(need - have, last && !isHole(last) ? last.start + last.len : -1);
      if (last && !isHole(last) && got.start === last.start + last.len && last.len + got.len <= EXT_MAX) last.len += got.len;
      else list.push(got);
      have += got.len;
    }
    this.setExtents(e, list);
    for (let done = 0; done < data.length; ) {
      const p = pos + done, off = p % BLOCK, n = Math.min(BLOCK - off, data.length - done);
      const b = this.fileBlock(e, p, list);
      if (b < 0) throw new Error('this tool can\'t write into a hole');
      const buf = n === BLOCK ? Buffer.alloc(BLOCK) : this.readBlock(b);
      data.copy(buf, off, done, done + n);
      this.writeBlock(b, buf);
      done += n;
    }
  }
  // A file's clusters given back, and nothing in it (a compressed one's still that); truncate: its entry written too
  empty(e) {
    for (const x of this.extents(e)) if (!isHole(x)) this.release(x.start, x.len);
    this.setExtents(e, []);
    e.size = 0; e.form = 0;
  }
  truncate(e) {
    this.empty(e);
    this.touch(e);
    this.writeEntry(e);
  }
  // A file's length set: cut (the clusters past its new end given back), or longer (zeros written to its new end,
  // 64K at a time)
  resize(e, len) {
    if (e.packed) {
      const all = Buffer.alloc(len);
      if (len !== e.size) { this.read(e).copy(all); this.writePacked(e, all); }
      return;
    }
    while (e.size < len) this.write(e, e.size, Buffer.alloc(Math.min(len - e.size, 65536)));
    if (len >= e.size) return;
    const keep = Math.ceil(len / this.cluster), list = [];
    let have = 0;
    for (const x of this.extents(e)) {
      const n = Math.min(x.len, keep - have);
      if (n < x.len && !isHole(x)) this.release(x.start + n, x.len - n);
      if (n > 0) list.push({ start: x.start, len: n });
      have += n;
    }
    this.setExtents(e, list);
    e.size = len;
    this.touch(e);
    this.writeEntry(e);
  }
  // A file or directory renamed, in its directory (its stamp kept; the directory's is new).  replace: a file that has the
  // name already goes, once this one (a file) has it, as the Hydra's does (base/modules/storage/hfs/onto.s)
  rename(dir, e, name, replace = false) {
    if (name.length > NAME_MAX) throw fail('the name is longer than ' + NAME_MAX + ' characters: "' + name + '"', 'ENAMETOOLONG');
    if (!name.length || name.includes('/')) throw fail('bad name: "' + name + '"', 'EINVAL');
    const there = this.lookup(dir, name), other = there && (there.loc.block !== e.loc.block || there.loc.off !== e.loc.off);
    if (other && !replace) throw fail('there\'s a ' + name + ' already', 'EEXIST');
    if (other && (there.isDir || e.isDir)) throw fail((there.isDir ? name : e.name) + ' is a directory', 'EISDIR');
    e.name = name;
    this.writeEntry(e);
    if (other) this.drop(there);
    this.touch(dir); this.writeEntry(dir);
  }
  // A file read-only, or not
  setReadOnly(e, ro) {
    e.mode = ro ? e.mode | MODE_RO : e.mode & ~MODE_RO;
    this.writeEntry(e);
  }

  // Directories: arrays of 64-byte entries
  entries(dir) {
    const list = [], ext = this.extents(dir);
    for (let pos = 0; pos < dir.size; pos += ENTRY) {
      const b = this.fileBlock(dir, pos, ext), off = pos % BLOCK;
      list.push(new Entry(this.readBlock(b).subarray(off, off + ENTRY), { block: b, off }));
    }
    return list;
  }
  lookup(dir, name) { return this.entries(dir).find(e => !e.free && e.name === name); }
  walk(p) {
    let e = this.root;
    for (const name of parts(p)) {
      if (!e.isDir) throw fail(e.name + ' isn\'t a directory', 'ENOTDIR');
      e = this.lookup(e, name);
      if (!e) throw fail('not found: ' + p, 'ENOENT');
    }
    return e;
  }
  // A new entry in a directory (a free one, or at its end)
  create(dir, name, mode) {
    if (name.length > NAME_MAX) throw fail('the name is longer than ' + NAME_MAX + ' characters: "' + name + '"', 'ENAMETOOLONG');
    if (!name.length || name.includes('/')) throw fail('bad name: "' + name + '"', 'EINVAL');
    if (!dir.isDir) throw fail(dir.name + ' isn\'t a directory', 'ENOTDIR');
    if (this.lookup(dir, name)) throw fail('there\'s a ' + name + ' already', 'EEXIST');
    let e = this.entries(dir).find(x => x.free);
    if (!e) {
      const pos = dir.size;
      this.write(dir, pos, Buffer.alloc(ENTRY));
      const b = this.fileBlock(dir, pos);
      e = new Entry(Buffer.alloc(ENTRY), { block: b, off: pos % BLOCK });
    } else this.touch(dir), this.writeEntry(dir);
    e.buf.fill(0);
    if (dir.mode & MODE_PACKED) { mode |= MODE_PACKED; this.packedVersion(); }
    e.name = name; e.mode = mode; e.qid = this.nextQid(); e.stamp = this.nextStamp();
    this.writeEntry(e);
    return e;
  }
  remove(p) {
    const ps = parts(p);
    if (!ps.length) throw fail('the root can\'t be removed', 'EPERM');
    const dir = this.walk(ps.slice(0, -1).join('/'));
    if (!dir.isDir) throw fail(dir.name + ' isn\'t a directory', 'ENOTDIR');
    const e = this.lookup(dir, ps[ps.length - 1]);
    if (!e) throw fail('not found: ' + p, 'ENOENT');
    if (e.isDir && this.entries(e).some(x => !x.free)) throw fail(p + ' isn\'t empty', 'ENOTEMPTY');
    this.drop(e);
    this.touch(dir); this.writeEntry(dir);
  }
  // An entry freed, its clusters too
  drop(e) {
    this.truncate(e);
    e.buf.fill(0);
    this.writeEntry(e);
  }
  mkdir(p) {
    let e = this.root;
    for (const name of parts(p)) {
      const next = this.lookup(e, name);
      if (next && !next.isDir) throw fail(name + ' isn\'t a directory', 'ENOTDIR');
      e = next || this.create(e, name, MODE_DIR);
    }
    return e;
  }
  // Put data in a file (made, or emptied if it's there): p is its path, or a directory to put `name` in; packed:
  // compressed (one that's there stays as it was)
  put(p, data, name, packed = false) {
    let dir, file;
    const target = this.tryWalk(p);
    if (target && target.isDir) { dir = target; file = name; }
    else { const ps = parts(p); dir = this.walk(ps.slice(0, -1).join('/')); file = ps[ps.length - 1]; }
    let e = this.lookup(dir, file);
    if (e && e.isDir) throw new Error(file + ' is a directory');
    if (e) this.truncate(e); else e = this.create(dir, file, 0);
    if (packed || e.packed) this.writePacked(e, data);
    else if (data.length) this.write(e, 0, data);
    return e;
  }
  tryWalk(p) { try { return this.walk(p); } catch { return null; } }
  // A directory's text listing, as the Hydra's text directory read gives it
  list(e, long = false) {
    const line = x => (x.isDir ? x.name + '/' : x.name + ' ' + x.size) + (long ? ' ' + stampText(x.stamp) : '');
    return (e.isDir ? this.entries(e).filter(x => !x.free).map(line) : [line(e)]).join('\r\n') + '\r\n';
  }
  // A compressed file's pieces: each in the file's blocks, in no other's and not in the map's, and good
  checkPieces(e, blocks, p, problems) {
    const used = new Set(), pieces = Math.ceil(e.size / PIECE);
    if (e.size > PIECE && !(e.form & F_MAP)) { problems.push(p + ': no map of its pieces'); return; }
    if (e.form & F_MAP) for (let n = 0; n < pieces; n += MAP_GAP) used.add(n);
    for (const b of used) if (b >= blocks) { problems.push(p + ': its map is past its end'); return; }
    for (let n = 0; n < pieces; n++) {
      const { block, form } = this.piece(e, n), count = form & F_BLOCKS;
      let bad = '';
      for (let b = block; b < block + count; b++) {
        if (b >= blocks) bad = 'past its end';
        else if (used.has(b)) bad = 'on another';
        used.add(b);
      }
      if (!bad) try { this.readPiece(e, n); } catch { bad = 'damaged'; }
      if (bad) problems.push(p + ': piece ' + n + ' is ' + bad);
    }
  }
  // Check the free map against the files: every cluster in use is in the map once, and nothing else is
  check() {
    const owner = new Map(), problems = [];
    const claim = (c, who) => {
      if (c >= this.clusters) problems.push(who + ': cluster ' + c + ' is past the end');
      else if (owner.has(c)) problems.push(who + ': cluster ' + c + ' is used by ' + owner.get(c) + ' too');
      else owner.set(c, who);
    };
    const visit = (e, p) => {
      for (const x of this.extents(e)) if (!isHole(x)) for (let c = x.start; c < x.start + x.len; c++) claim(c, p);
      for (const b of this.extentBlocks(e)) claim((b - this.dataStart) / this.cblocks, p + ' (extents)');
      const clusters = this.extents(e).reduce((s, x) => s + x.len, 0);
      if (e.packed) this.checkPieces(e, clusters * this.cblocks, p, problems);
      else if (clusters * this.cluster < e.size) problems.push(p + ': ' + e.size + ' bytes in ' + clusters + ' clusters');
      if (e.isDir) for (const x of this.entries(e)) if (!x.free) visit(x, (p === '/' ? '' : p) + '/' + x.name);
    };
    visit(this.root, '/');
    let free = 0;
    for (let c = 0; c < this.clusters; c++) {
      const u = this.used(c);
      if (!u) free++;
      if (u && !owner.has(c)) problems.push('cluster ' + c + ' is marked in use, but nothing uses it (lost)');
      if (!u && owner.has(c)) problems.push('cluster ' + c + ' is used by ' + owner.get(c) + ', but marked free');
    }
    if (free !== this.freeCount) problems.push('the superblock says ' + this.freeCount + ' clusters are free; ' + free + ' are');
    return problems;
  }
}

// A card path's names.  (Git Bash turns an argument like /games into C:/Program Files/Git/games: refuse
// those, rather than making directories called C: and Program Files.)
function parts(p) {
  if (/^[A-Za-z]:[\\/]/.test(p)) throw new Error('"' + p + '" looks like a PC path: in Git Bash, leave out the card path\'s first / (games/star.frt), or set MSYS_NO_PATHCONV=1');
  return String(p).split('/').filter(s => s && s !== '.');
}

// ---- the command line
function main(argv) {
  const [cmd, image, ...args] = argv;
  const usage = () => { console.error(fs.readFileSync(__filename, 'utf8').split('\n').slice(4, 23).map(l => l.slice(3)).join('\n')); process.exit(1); };
  if (!cmd || !image) usage();
  if (cmd === 'mkfs') {
    const q = args.includes('-q'), pi = args.indexOf('-p'), fat = pi < 0 ? -1 : +args[pi + 1];
    const a = args.filter((x, i) => x !== '-q' && (pi < 0 || (i !== pi && i !== pi + 1)));
    if (!(+a[0] > 0) || !(fat >= -1)) usage();
    mkfs(image, +a[0], a[1] || '', undefined, q, fat); return;
  }
  const v = new Volume(image);
  try {
    switch (cmd) {
      case 'info':
        console.log((v.base ? 'partition at block ' + v.base + ', ' : '') + 'label "' + v.label + '", ' + v.clusters + ' clusters of ' + v.cluster + ' bytes (' +
          (v.clusters * v.cluster / 1048576).toFixed(1) + ' MB), ' + v.freeCount + ' free (' + (v.freeCount * v.cluster / 1048576).toFixed(1) + ' MB); version ' + v.version + ', free map ' +
          v.mapInit + ' of ' + v.mapBlocks + ' blocks written');
        break;
      case 'ls': { const l = args[0] === '-l', p = args[l ? 1 : 0]; process.stdout.write(v.list(v.walk(p || '/'), l)); break; }
      case 'put': { const z = args[0] === '-z'; if (z) args.shift(); if (args.length < 2) usage();
        v.put(args[1], fs.readFileSync(args[0]), path.basename(args[0]), z); break; }
      case 'compress': { const d = args[0] === '-d'; if (d) args.shift(); if (!args[0]) usage(); v.setPacked(v.walk(args[0]), !d); break; }
      case 'get': { if (args.length < 2) usage(); const e = v.walk(args[0]); if (e.isDir) throw new Error(args[0] + ' is a directory');
        fs.writeFileSync(args[1], v.read(e)); break; }
      case 'mkdir': if (!args[0]) usage(); v.mkdir(args[0]); break;
      case 'rm': if (!args[0]) usage(); v.remove(args[0]); break;
      case 'import': {
        const z = args[0] === '-z';
        if (z) args.shift();
        if (!args[0]) usage();
        const copy = (from, to) => {
          v.mkdir(to);
          for (const d of fs.readdirSync(from, { withFileTypes: true })) {
            const src = path.join(from, d.name), dst = to.replace(/\/$/, '') + '/' + d.name;
            if (d.isDirectory()) copy(src, dst); else if (d.isFile()) v.put(dst, fs.readFileSync(src), undefined, z);
          }
        };
        copy(args[0], args[1] || '/');
        break;
      }
      case 'check': { const p = v.check(); console.log(p.length ? p.join('\n') : 'ok'); if (p.length) process.exitCode = 1; break; }
      default: usage();
    }
  } finally { v.close(); }
}

// (hydra-os/sim/tools/hydrafs.js, where it was, runs this too)
function cli(argv) {
  try { main(argv); } catch (e) { console.error('hydrafs: ' + e.message); process.exit(1); }
}
if (require.main === module) cli(process.argv.slice(2));
module.exports = { cli, mkfs, Volume, pieces, MODE_DIR, MODE_APPEND, MODE_PACKED, MODE_RO, PART_TYPE, mbrParts, mbrMake, stampText, HOLE, setNow };
