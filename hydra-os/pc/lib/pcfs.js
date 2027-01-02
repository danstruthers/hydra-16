// pcfs.js - /pc's file server: a folder on the PC, or a HydraFS image file (a card's image: hydrafs.js), served to
// the Hydra, a request at a time, as its frames carry them (docs/design/plans/PC.md; the frames: pcproto.js).
// The emulators (hydrasim.js --pc-dir, hydra-os/sim/run.js --pc-dir) and the PC tool (hydrapc.js) all use it.  It
// speaks both versions of what the frames carry, the attach naming the Hydra's:
//   1  the old system's H9 requests, answered the way its HydraFS does (old/docs/programming/io.md, "The files on a
//      card"): a directory reads as "name size" lines (or "name/"), or as 48-byte stat records when opened with
//      IO_MODE_STAT; IO_CREATE of a file that's there empties it; IO_REMOVE takes a file or an empty directory;
//      IO_WSTAT renames in the directory and sets the read-only bit.
//   2  HydraOS's requests (its request block, appendix B of docs/design/reimplementation-from-scratch.md), answered the way
//      HydraOS's HydraFS (#f) does: a directory reads as 64-byte stat records (SR_*), whole ones from a record's
//      start; R_CREATE of a file that's there empties it, and with DM_DIR makes a directory; R_REMOVE takes a file
//      or an empty directory; R_WSTAT renames in the directory (a name whose first byte isn't 0; a file that has it is
//      replaced if the record's SR_QTYPE is WSTAT_REPLACE), sets a file's
//      length ($FFFFFFFF keeps it) and the mode (no w bits: read-only; $FFFF keeps it); R_DUP is the same fid again; the errors are HydraOS's
//      (base/spec/errors.def).
//      A Hydra whose attach says its kernel packs (PACKS) reads and writes some files in pieces (docs/design/plans/COMPRESS.md):
//      4,096 of a file's bytes at a time, packed here for the line and unpacked there, or the other way (piece, putPiece).  The
//      file on the PC is an ordinary one.  Which: inPieces.
// What's served is a store (below): the requests are done the same way on either kind.
//   A folder: nothing outside it is reached (a name's elements may not be "." or "..", or hold a '\' or a ':').  A
//     file's id is its inode number, its stamp the PC's time for it, read-only its having no write permission.  A
//     name over 31 bytes (NAME_MAX, the Hydra's most) is shown by a short name of its own that opens it (shorten,
//     shortNames: its start, ~, six hex digits of a hash, its extension).
//   The PC's drives (drives): a folder for each, by its letter, in a root of their own (nothing made in it, no drive
//     removed or renamed); a folder's rules for each.
//   An image: the HydraFS in the file (or in its partition, as a card's has it), its root /pc.  The names, ids,
//     stamps and read-only bits are the card's own, and a directory lists in the card's order, as the Hydra would
//     show the card itself.  The image is whole on the PC after every request that changed it (its free map and
//     superblock written then), so it can be copied, or put on a card, whenever the Hydra isn't writing.  Don't give
//     the same image to an emulator as a card (--sd) while it's served: each would write over the other's work.
//
// createPcFs({ root, drives, readOnly, log, now }) gives { request(tag, payload) -> reply payload, attach(payload) -> reply
// payload, forget() (requests of another server's came between: the next isn't a repeat), close(), stats: { requests, repeats, attaches }, open (the files open), kind: 'folder' or 'image', what: a line about it, readOnly }.  root: the
// folder, or the image file.  drives, in root's place: true, the PC's drives (Windows': each X:\ there as it's looked
// for; elsewhere, root /), or a test's ({ letter: folder }).  now: an image's stamps for what's written (seconds
// since 2000: a test's; else the PC's time).  A request repeated with the tag just answered (its reply was lost: the
// Hydra asks again) gets the same reply, not done twice.
'use strict';
const fs = require('fs');
const path = require('path');
const { REQ_HDR, REQ_HDR2, PACKS } = require('./pcproto.js');
const { packPiece, unpackPiece } = require('../../../base/tools/pack.js');
const { Volume, MODE_DIR, MODE_RO } = require('../../../base/tools/hydrafs.js');

const H9_OPEN = 1, H9_READ = 2, H9_WRITE = 3, H9_CLUNK = 4, H9_STAT = 5, H9_CTL = 6, H9_DUP = 7;
const H9_CREATE = 8, H9_REMOVE = 9, H9_WSTAT = 10;
const MODE_WRITE = 0x02, MODE_STAT = 0x04, MODE_TRUNC = 0x08;
const M_DIR = 0x80, M_RO = 0x01;
// The errors, by name: version 1's codes (the old system's), and version 2's (HydraOS's)
const ERR = { NOT_FOUND: 0x70, BAD_FD: 0x71, MODE: 0x72, NO_FDS: 0x75, NAME: 0x77, BAD_REQ: 0x78, DEVICE: 0x79,
  FULL: 0x81, EXISTS: 0x82, NOT_EMPTY: 0x83, BUSY: 0x84, NOT_DIR: 0x85, IS_DIR: 0x86, PERM: 0x88, READ_ONLY: 0x88 };
const ERR2 = { NOT_FOUND: 0x20, BAD_FD: 0x25, MODE: 0x23, NO_FDS: 0x27, NAME: 0x02, BAD_REQ: 0x03, DEVICE: 0x2A,
  FULL: 0x28, EXISTS: 0x21, NOT_EMPTY: 0x24, BUSY: 0x07, NOT_DIR: 0x22, IS_DIR: 0x23, PERM: 0x01, READ_ONLY: 0x29,
  TOO_LONG: 0x0A };
const STAT_SIZE = 48, NAME_MAX = 31, DISK_PC = 11;           // (The stat record's disk byte: /pc's)
const EPOCH_2000 = 946684800;
// Version 2's requests and their fields (base/spec/api.def)
const R_OPEN = 1, R_CREATE = 2, R_READ = 3, R_WRITE = 4, R_CLUNK = 5, R_STAT = 6, R_WSTAT = 7, R_REMOVE = 8, R_DUP = 10;
const O_RW_MASK = 3, O_READ = 0, O_WRITE = 1, O_TRUNC = 0x10;
const WSTAT_REPLACE = 0x01;                                    // (In a WSTAT's SR_QTYPE: the file that has the new name, and the record's id, is replaced)
const QT_COMPRESS = 0x20, QT_EITHER = 0x10, RF_COMPRESS = 0x02, RF_PACKED = 0x04, PF_PACKED = 0x80, PF_BLOCKS = 0x0F;
const PIECE = 4096, BLOCK = 512, PART = 128, FEW = 256;      // (A piece, its blocks, a frame's bytes of it; a file too small to be packed)
const SR_SIZE = 64, QT_DIR = 0x80, DM_DIR = 0x80, DEV_PC = 0x50;  // (The stat record's device letter: P)

// A Node.js error as the Hydra's (by name); version 1 has no "not a directory" for a name that walks through a file
function errName(e, version) {
  if (typeof e === 'string') return e;
  switch (e && e.code) {
    case 'ENOENT': return 'NOT_FOUND';
    case 'ENOTDIR': return version === 2 ? 'NOT_DIR' : 'NOT_FOUND';
    case 'EEXIST': return 'EXISTS';
    case 'ENOTEMPTY': return 'NOT_EMPTY';
    case 'EBUSY': return 'BUSY';
    case 'EISDIR': return 'IS_DIR';
    case 'EACCES': case 'EPERM': return 'PERM';
    case 'ENOSPC': return 'FULL';
    case 'ENAMETOOLONG': return version === 2 ? 'TOO_LONG' : 'NAME';
    case 'EINVAL': return 'NAME';
  }
  return 'DEVICE';
}

// ---- The stores.  A store names each file by a key of its own (the root's is store.root), and gives:
//   where(parts) -> key    the Hydra's name's elements, from the root (it throws 'NAME' for one it won't have)
//   rel(key), base(key), sibling(key, name) -> its name from the root, its last element, a key beside it
//   stat(key) -> { dir, size, ro, id, ver, stamp }   (or it throws: a Node.js error, or one with its code)
//   list(key) -> [{ name, file: key, st }]   a directory's files, in the order they're shown
//   exists(key); mkdir(key); mkfile(key) (a file made, or emptied); remove(key, dir); rename(key, toKey);
//   truncate(key, length); setReadOnly(key, ro)
//   open(key, write, trunc) -> handle; read(key, handle, count, offset) -> Buffer; write(key, handle, data, offset)
//   -> the bytes written; close(handle)
//   sync()   after each request: what it changed is on the PC's disk as a whole;  done()   the store closed
//   enc      its names' bytes, as the Hydra sends and shows them: 'utf8' (the PC's names), 'latin1' (a card's)

// A name too long for the Hydra (over NAME_MAX bytes) shown by a short name of its own, as Windows' "~1" names: its
// start, ~, six hex digits of a hash of the whole name (FNV-1a's low 24 bits; salt: 1, 2 ... for another), its
// extension if it's short (8 bytes or fewer with its dot, no spaces), NAME_MAX bytes at most in all.  The same name
// always gets the same short name, but for a clash in its directory (shortNames)
const fnv = bytes => { let h = 0x811C9DC5; for (const c of bytes) h = Math.imul(h ^ c, 0x01000193) >>> 0; return h; };
function shorten(name, salt = 0, enc = 'utf8') {
  const i = name.lastIndexOf('.'), x = i > 0 ? name.slice(i) : '';
  const ext = x.length >= 2 && Buffer.byteLength(x, enc) <= 8 && !/\s/.test(x) ? x : '';
  const h = fnv(Buffer.from(name + (salt ? '~' + salt : ''), enc)) & 0xFFFFFF;
  const tail = '~' + h.toString(16).toUpperCase().padStart(6, '0') + ext;
  let stem = Array.from(name.slice(0, name.length - ext.length));   // (Cut a character at a time: a UTF-8 one whole)
  while (stem.length && Buffer.byteLength(stem.join('') + tail, enc) > NAME_MAX) stem.pop();
  return stem.join('') + tail;
}
// A directory's names (in its order) and what each is shown as: its own if it fits, else its short name, one no
// other file there has (its own or short, the case ignored, as Windows does): the next salt if it's taken
function shortNames(names, enc = 'utf8') {
  const fits = n => Buffer.byteLength(n, enc) <= NAME_MAX, key = n => n.toLowerCase();
  const taken = new Set(names.filter(fits).map(key)), shown = new Map();
  for (const n of names) {
    if (fits(n)) { shown.set(n, n); continue; }
    let s, salt = 0;
    do s = shorten(n, salt++, enc); while (taken.has(key(s)));
    taken.add(key(s));
    shown.set(n, s);
  }
  return shown;
}
const SHORT = /~[0-9A-F]{6}(\.[^.]*)?$/i;                     // (A name that may be a short one)

// The PC's drives (Windows': each X:\ there now), or a test's ({ letter: folder }): get(letter) -> its folder, or
// null; all() -> [[letter, folder], ...]; split(file) -> [letter, folder] of the drive it's on, or null
const pcDrives = {
  get: l => /^[a-z]$/i.test(l) && fs.existsSync(l.toUpperCase() + ':\\') ? l.toUpperCase() + ':\\' : null,
  all: () => [...'abcdefghijklmnopqrstuvwxyz'].map(l => [l, pcDrives.get(l)]).filter(x => x[1]),
  split: file => { const m = /^([a-z]):\\/i.exec(file); return m ? [m[1].toLowerCase(), m[1].toUpperCase() + ':\\'] : null; },
};
function mapDrives(m) {
  const all = () => Object.keys(m).sort().map(l => [l, path.resolve(m[l])]);
  return { all, get: l => /^[a-z]$/i.test(l) && m[l.toLowerCase()] ? path.resolve(m[l.toLowerCase()]) : null,
    split: file => all().find(([, p]) => file === p || file.startsWith(p + path.sep)) || null };
}

// A folder on the PC (root), or the PC's drives (drives: pcDrives or mapDrives': the root a directory of its own,
// each drive in it by its letter, nothing made in it, and no drive removed or renamed).  A key is a file's path on
// the PC (the drives' root's "").  Names too long for the Hydra are shown by their short names (shortNames), which
// where() turns back into the PC's
function folderStore(root, drives) {
  const top = drives ? '' : root;
  const driveRoot = file => { const d = drives && drives.split(file); return d && d[1] === file ? d[0] : null; };   // (A drive's letter, if it's one's root)
  const rel = file => {
    if (!drives) return path.relative(root, file).split(path.sep).join('/');
    const d = drives.split(file);
    return d ? [d[0], ...path.relative(d[1], file).split(path.sep)].filter(x => x).join('/') : file;
  };
  // A file's id (its inode number, or a hash of its name), and its stamp (seconds since 2000, local time: the
  // Hydra's clock keeps local time)
  // (Two files never have one id: the Hydra's kernel knows an open file by it.  An inode number's low 32 bits, unless another
  // file, or one on another drive, had them first)
  const ids = new Map(), taken = new Set();
  function fileId(file, st) {
    const ino = Number.isSafeInteger(st.ino) ? BigInt(st.ino) : fs.statSync(file, { bigint: true }).ino;
    const key = ino ? st.dev + ':' + ino : rel(file);
    let id = ids.get(key);
    if (id !== undefined) return id;
    id = Number(BigInt.asUintN(32, ino));
    if (!id) for (const c of Buffer.from(rel(file))) id = (Math.imul(id, 31) + c) >>> 0;   // (No inode numbers here)
    while (taken.has(id)) id = (id + 0x9E3779B1) >>> 0;
    ids.set(key, id);
    taken.add(id);
    return id;
  }
  function stamp(st) {
    const d = new Date(st.mtimeMs);
    const s = Date.UTC(d.getFullYear(), d.getMonth(), d.getDate(), d.getHours(), d.getMinutes(), d.getSeconds()) / 1000 - EPOCH_2000;
    return Math.max(0, Math.min(s, 0xFFFFFFFF));
  }
  const info = (file, st) => { const s = stamp(st); return { dir: st.isDirectory(), size: st.size, ro: !(st.mode & 0o200), id: fileId(file, st), ver: s & 0xFF, stamp: s }; };
  const names = dir => fs.readdirSync(dir).sort();
  // A name in a directory as the PC's: the file of that name if there is one, else the one it's the short name of
  function lookup(dir, name) {
    const file = path.join(dir, name);
    // (Windows's own short name for a file, SECRET~1, isn't one its folder lists: exportfs -n couldn't tell whose it is)
    if (/~\d/.test(name) && !SHORT.test(name) && fs.existsSync(file) && !fs.readdirSync(dir).some(n => n.toLowerCase() === name.toLowerCase())) throw 'NOT_FOUND';
    if (!SHORT.test(name) || fs.existsSync(file)) return file;
    try { for (const [n, s] of shortNames(names(dir))) if (s !== n && s.toLowerCase() === name.toLowerCase()) return path.join(dir, n); } catch (e) {}
    return file;
  }
  const none = '\0';                                           // (A name in the drives' root that isn't a drive)
  return {
    kind: 'folder', root: top, what: drives ? 'the PC\'s drives' : root, enc: 'utf8',
    where(parts) {
      let file = top;
      for (const p of parts) {
        if (p === '.' || p === '..' || /[\\:]/.test(p)) throw 'NAME';
        if (file === none) throw 'NOT_FOUND';
        file = file === '' ? drives.get(p) || none : lookup(file, p);
      }
      return file;
    },
    rel,
    fixed: file => file === top || !!driveRoot(file),
    base(file) {                                               // (Its name as the Hydra sees it: a drive's letter, a short name)
      if (driveRoot(file)) return driveRoot(file);
      const n = path.basename(file);
      if (Buffer.byteLength(n) <= NAME_MAX) return n;
      try { return shortNames(names(path.dirname(file))).get(n) || shorten(n); } catch (e) { return shorten(n); }
    },
    sibling: (file, name) => lookup(path.dirname(file), name),
    stat(file) {
      if (file === '') return { dir: true, size: 0, ro: true, id: 0, ver: 0, stamp: 0 };
      if (file === none) throw 'NOT_FOUND';
      const st = fs.statSync(file);
      if (!st.isDirectory() && !st.isFile()) throw 'NOT_FOUND';
      return info(file, st);
    },
    list(dir) {
      const out = [];
      if (dir === '') {
        for (const [name, file] of drives.all()) { try { out.push({ name, file, st: info(file, fs.statSync(file)) }); } catch (e) {} }
        return out;
      }
      for (const [name, shown] of shortNames(names(dir))) {
        const file = path.join(dir, name);
        let st;
        try { st = fs.statSync(file); } catch (e) { continue; }   // (A link to nowhere, a file Windows holds, ...)
        if (st.isDirectory() || st.isFile()) out.push({ name: shown, file, st: info(file, st) });
      }
      return out;
    },
    exists: file => file !== none && (file === '' || fs.existsSync(file)),
    mkdir(file) { if (file === none) throw 'PERM'; fs.mkdirSync(file); },
    mkfile(file) { if (file === none) throw 'PERM'; fs.closeSync(fs.openSync(file, 'w')); },
    remove(file, dir) { if (dir) fs.rmdirSync(file); else fs.unlinkSync(file); },
    rename(file, to, replace) {
      if (replace && fs.existsSync(to) && info(to, fs.statSync(to)).ro) this.setReadOnly(to, false);   // (As it's removed, read-only or not)
      fs.renameSync(file, to);
    },
    truncate(file, len) { fs.truncateSync(file, len); },
    setReadOnly(file, ro) { const st = fs.statSync(file); fs.chmodSync(file, ro ? st.mode & ~0o222 : st.mode | 0o200); },
    open(file, write, trunc) {
      const fd = fs.openSync(file, write ? 'r+' : 'r');
      if (write && trunc) fs.ftruncateSync(fd, 0);
      return fd;
    },
    read(file, fd, count, ofs) { const out = Buffer.alloc(count); return out.subarray(0, fs.readSync(fd, out, 0, count, ofs)); },
    write(file, fd, data, ofs) { return fs.writeSync(fd, data, 0, data.length, ofs); },
    close(fd) { try { fs.closeSync(fd); } catch (e) {} },
    sync() {},
    done() {},
  };
}

// A HydraFS image: a key is the file's name from the root ("" the root, "a/b"), walked anew for each thing done
// (so nothing kept here goes stale when another fid changes the file, or its directory grows)
function imageStore(file, readOnly, now) {
  const vol = new Volume(file, { readOnly, now });
  const fail = code => Object.assign(new Error(code), { code });
  const parts = key => key ? key.split('/') : [];
  let dirty = false;
  function walk(key) {
    let e = vol.root;
    for (const name of parts(key)) {
      if (!e.isDir) throw fail('ENOTDIR');
      e = vol.lookup(e, name);
      if (!e) throw fail('ENOENT');
    }
    return e;
  }
  const dirOf = key => { const d = walk(parts(key).slice(0, -1).join('/')); if (!d.isDir) throw fail('ENOTDIR'); return d; };
  const base = key => parts(key).pop() || '';
  const info = e => ({ dir: e.isDir, size: e.isDir ? 0 : e.size, ro: !!(e.mode & MODE_RO), id: e.qid, ver: e.qver & 0xFF, stamp: e.stamp });
  const changed = () => { dirty = true; };
  return {
    kind: 'image', root: '', enc: 'latin1',
    what: file + ' (a HydraFS image' + (vol.label ? ', "' + vol.label + '"' : '') + ': ' + (vol.clusters * vol.cluster / 1048576).toFixed(1) + ' MB, ' +
      (vol.freeCount * vol.cluster / 1048576).toFixed(1) + ' free)',
    where(ps) {
      for (const p of ps) if (p === '.' || p === '..') throw 'NAME';
      return ps.join('/');
    },
    rel: key => key,
    fixed: key => key === '',
    base,
    sibling: (key, name) => [...parts(key).slice(0, -1), name].join('/'),
    stat: key => info(walk(key)),
    list(key) {
      const d = walk(key);
      if (!d.isDir) throw fail('ENOTDIR');
      return vol.entries(d).filter(x => !x.free).map(x => ({ name: x.name, file: key ? key + '/' + x.name : x.name, st: info(x) }));
    },
    exists(key) { try { walk(key); return true; } catch (e) { return false; } },
    mkdir(key) { vol.create(dirOf(key), base(key), MODE_DIR); changed(); },
    mkfile(key) {
      const d = dirOf(key), e = vol.lookup(d, base(key));
      if (e) vol.truncate(e); else vol.create(d, base(key), 0);
      changed();
    },
    remove(key) { vol.remove(key); changed(); },
    rename(key, to, replace) { vol.rename(dirOf(key), walk(key), base(to), replace); changed(); },
    truncate(key, len) { vol.resize(walk(key), len); changed(); },
    setReadOnly(key, ro) { vol.setReadOnly(walk(key), ro); changed(); },
    open(key, write, trunc) {
      const e = walk(key);
      if (write && (e.mode & MODE_RO)) throw fail('EACCES');
      if (write && trunc) { vol.truncate(e); changed(); }
      return null;
    },
    read: (key, h, count, ofs) => vol.read(walk(key), ofs, count),
    write(key, h, data, ofs) { vol.write(walk(key), ofs, data); changed(); return data.length; },
    close() {},
    sync() { if (dirty) { vol.flush(); dirty = false; } },
    done() { this.sync(); vol.close(); },
  };
}

function createPcFs({ root, drives, readOnly = false, log = () => {}, now }) {
  let store, rst;
  if (drives === true && process.platform !== 'win32') { drives = null; root = '/'; }   // (One tree there: its root)
  if (drives) store = folderStore(null, drives === true ? pcDrives : mapDrives(drives));
  else if ((rst = fs.statSync(root = path.resolve(root))).isDirectory()) store = folderStore(root);
  else if (rst.isFile()) {
    if (!readOnly) try { fs.closeSync(fs.openSync(root, 'r+')); } catch (e) { readOnly = true; }   // (A file that can't be written: served read-only)
    store = imageStore(root, readOnly, now);
  } else throw new Error(root + ' is neither a folder nor an image file');
  const fids = new Map();                                      // fid -> { file, fd, dir, stat, refs } (version 2's: below 128, /grid's from there, lib/gridfs.js)
  let lastTag = -1, lastReply = null, version = 1, packs = false;
  const stats = { requests: 0, repeats: 0, attaches: 0 };     // (Requests served; asked again, answered from lastReply; attaches)

  // The Hydra's name (the rest after /pc: "" or "/a/b") as the store's key
  const where = name => store.where(name.split('/').filter(p => p.length));
  const rel = file => store.rel(file);

  // A file's 48-byte stat record (version 1: io.md, "Stat")
  function statRecord(file, st, shown) {
    const b = Buffer.alloc(STAT_SIZE);
    const name = shown !== undefined ? shown : file === store.root ? '' : store.base(file);
    Buffer.from(name, store.enc).copy(b, 0, 0, NAME_MAX);
    b[32] = (st.dir ? M_DIR : 0) | (st.ro ? M_RO : 0);
    b[33] = DISK_PC;
    b.writeUInt32LE(st.id, 36);
    b.writeUInt32LE(Math.min(st.dir ? 0 : st.size, 0xFFFFFFFF), 40);
    b.writeUInt32LE(st.stamp, 44);
    return b;
  }

  // A file's 64-byte stat record (version 2: SR_*): its name ("/" for the root), its qid (its type, its version:
  // the stamp's low byte, or the card's own; its id), its mode (rw-rw-rw-, or r--r--r-- read-only or served so;
  // DM_DIR), its length, its stamp, the device (P)
  function statRecord2(file, st, shown) {
    const b = Buffer.alloc(SR_SIZE);
    Buffer.from(shown !== undefined ? shown : file === store.root ? '/' : store.base(file), store.enc).copy(b, 0, 0, NAME_MAX);
    b[32] = st.dir ? QT_DIR : 0;
    b[33] = st.ver;
    b.writeUInt32LE(st.id, 34);
    b.writeUInt16LE((!st.ro && !readOnly ? 0o666 : 0o444) | (st.dir ? DM_DIR << 8 : 0), 38);
    b.writeUInt32LE(st.dir ? 0 : Math.min(st.size, 0xFFFFFFFF), 40);
    b.writeUInt32LE(st.stamp, 44);
    b[48] = DEV_PC;
    return b;
  }

  // A directory as a read sees it: its lines, or its stat records (version 1's, or version 2's)
  function listing(f) {
    const out = [];
    for (const { name, file, st } of store.list(f.file))
      out.push(version === 2 ? statRecord2(file, st, name) : f.stat ? statRecord(file, st, name) : Buffer.from(name + (st.dir ? '/' : ' ' + st.size) + '\r\n', store.enc));
    return Buffer.concat(out);
  }

  function newFid(f) {
    for (let i = 0; i < (version === 2 ? 128 : 256); i++) if (!fids.has(i)) { fids.set(i, Object.assign({ refs: 1 }, f)); return i; }
    throw 'NO_FDS';
  }
  // A file opened: for writing (or not), emptied (or not)
  function openAs(file, write, trunc, created, statMode) {
    const st = store.stat(file);
    if (st.dir) {
      if (write && !created) throw version === 2 ? 'IS_DIR' : 'MODE';
      return newFid({ file, fd: null, dir: true, stat: statMode });
    }
    if (write && readOnly) throw version === 2 ? 'READ_ONLY' : 'PERM';
    const fd = store.open(file, write, trunc);
    return newFid({ file, fd, dir: false, write });
  }
  const openFile = (file, mode, created) => openAs(file, !!(mode & MODE_WRITE), !!(mode & MODE_TRUNC), created, !!(mode & MODE_STAT));
  function openFile2(file, mode, created, asked) {
    const st = store.stat(file), write = (mode & O_RW_MASK) !== O_READ || (created && !st.dir);
    const packed = !st.dir && inPieces(st, mode, write, created, asked);
    const fid = openAs(file, write, !!(mode & O_TRUNC), created, true);
    Object.assign(fids.get(fid), { packed, id: st.id });
    return fid;
  }
  // Is a file to go in pieces?  One read, unless it's small, or one written anew: what's read or written from its start to its
  // end, that the line's the slow part of.  Not one written here and there or added to: a few bytes would send 4K again, and wait
  // for it, or the close, before they're on the PC.  But a file open for writing goes one way for all who open it, so that each sees what
  // the others have written.  asked: O_COMPRESS
  function inPieces(st, mode, write, created, asked) {
    if (!packs) return false;
    for (const f of fids.values()) if (!f.dir && f.write && f.id === st.id) return f.packed;
    if (asked) return true;
    return write ? (mode & O_RW_MASK) === O_WRITE && !!(created || mode & O_TRUNC) : st.size > FEW;
  }
  // A piece as it goes to the Hydra: its form (its blocks, 0: all zeros; PF_PACKED), its length unpacked, its bytes.  Made as its
  // first part's asked for, and kept for the rest
  function piece(f, at, first) {
    if (!first && f.piece && f.piece.at === at) return f.piece;
    const parts = [];
    let len = 0;
    for (let b; len < PIECE && (b = store.read(f.file, f.fd, PIECE - len, at + len)).length; len += b.length) parts.push(Buffer.from(b));
    let bytes = Buffer.concat(parts), form = Math.ceil(len / BLOCK);
    if (!bytes.some(x => x)) { bytes = Buffer.alloc(0); form = 0; }
    else {
      const p = packPiece(bytes), n = Math.ceil(p.length / BLOCK);
      if (p.length < len && n < PIECE / BLOCK) { bytes = p; form = PF_PACKED | n; }
    }
    return f.piece = { at, len, form, bytes };
  }
  // A part of a piece from the Hydra: PART bytes at ofs (fewer: the rest are zeros), of one of the form's blocks, len bytes unpacked.
  // Its last part puts it in the file: the one that has the last of its bytes, what's left of the block being nothing.  OUT: the bytes done
  function putPiece(f, ofs, form, len, data) {
    const at = ofs - ofs % PIECE, k = ofs % PIECE, all = (form & PF_BLOCKS) * BLOCK;
    if (len > PIECE || all > PIECE || k % PART || k > all) throw 'BAD_REQ';
    if (!k) f.put = { at, form, len, next: 0, bytes: Buffer.alloc(all) };
    const p = f.put;
    if (!p || p.at !== at || p.form !== form || p.len !== len || p.next !== k) throw 'BAD_REQ';
    if (all) { data.copy(p.bytes, k, 0, PART); p.next += PART; }
    let out = !all ? Buffer.alloc(len) : p.bytes.subarray(0, len);
    if (form & PF_PACKED) {
      out = null;
      if (p.next > all - BLOCK) try { out = unpackPiece(p.bytes.subarray(0, p.next), len); } catch (e) { out = null; }   // (Not all of it yet?)
      if (!out && p.next >= all) throw 'DEVICE';
    } else if (p.next < Math.min(len, all)) out = null;
    if (!out) return PART;
    f.put = null;
    if (out.length !== len) throw 'DEVICE';
    for (let n = 0; n < len;) {
      const w = store.write(f.file, f.fd, out.subarray(n), at + n);
      if (!w) throw 'FULL';
      n += w;
    }
    return all && all - k;
  }
  function fidOf(n) { const f = fids.get(n); if (!f) throw 'BAD_FD'; return f; }
  function closeFid(n, f) { if (!f.dir) store.close(f.fd); fids.delete(n); }
  const nameIn = data => { const z = data.indexOf(0); return Buffer.from(z < 0 ? data : data.subarray(0, z)).toString(store.enc); };
  // (A write on a fid opened for reading: the PC's own refusal for a folder's file, a device error; the same for an image's)
  const writable = f => { if (!f.write) throw 'DEVICE'; };

  // A file or directory made: a directory (dir), or a file (emptied if it's there)
  function make(file, dir) {
    if (readOnly) throw version === 2 ? 'READ_ONLY' : 'PERM';
    if (store.fixed(file)) throw 'EXISTS';
    if (dir) store.mkdir(file);
    else {
      if (store.exists(file) && store.stat(file).dir) throw 'EXISTS';
      store.mkfile(file);
    }
  }
  // A file or an empty directory removed (not one that's open)
  function remove(name) {
    if (readOnly) throw version === 2 ? 'READ_ONLY' : 'PERM';
    const file = where(name);
    if (store.fixed(file)) throw 'PERM';
    for (const f of fids.values()) if (f.file === file) throw 'BUSY';
    store.remove(file, store.stat(file).dir);
    log('remove ' + name);
  }
  // Fid f's file renamed, in its directory.  replace: a file that has the name already gives way to it
  // (replace: the id of the file there to be replaced, as a stat gave it; none: a name that's taken is refused)
  function rename(f, newName, replace) {
    if (/[\/\\:]/.test(newName) || newName === '.' || newName === '..') throw 'NAME';
    const to = store.sibling(f.file, newName);
    if (to === f.file) return;
    const there = store.exists(to);
    if (replace === undefined ? there : !there || store.stat(to).id !== replace) throw 'EXISTS';
    if (there) {
      if (f.dir || store.stat(to).dir) throw 'IS_DIR';
      for (const g of fids.values()) if (g.file === to) throw 'BUSY';
    }
    store.rename(f.file, to, there);
    log('rename ' + rel(f.file) + ' -> ' + newName);
    const from = f.file;
    for (const g of fids.values()) if (g.file === from) g.file = to;
  }

  // Version 1: a request's block's first 16 bytes, then its data.  The reply: status (0, or the error), a value (the
  // fid for an open), the count, then data
  function serve(p) {
    const type = p[0], fidN = p[1], mode = p[2], ofs = (p[4] | p[5] << 8 | p[6] << 16 | p[7] << 24) >>> 0;
    const count = (p[8] | p[9] << 8) || 256, perm = p[12], data = Buffer.from(p.subarray(REQ_HDR));
    let value = 0, n = 0, out = Buffer.alloc(0);
    switch (type) {
      case H9_OPEN: {
        const name = nameIn(data);
        value = openFile(where(name), mode, false);
        log('open ' + (name || '/') + ' -> ' + value);
        break;
      }
      case H9_CREATE: {
        const name = nameIn(data), file = where(name);
        make(file, perm & M_DIR);
        value = openFile(file, mode | (perm & M_DIR ? 0 : MODE_WRITE), true);
        log('create ' + name + ' -> ' + value);
        break;
      }
      case H9_REMOVE: remove(nameIn(data)); break;
      case H9_READ: {
        const f = fidOf(fidN);
        if (f.dir) { const l = listing(f); out = l.subarray(Math.min(ofs, l.length), Math.min(ofs + count, l.length)); }
        else out = store.read(f.file, f.fd, count, ofs);
        n = out.length;
        break;
      }
      case H9_WRITE: {
        const f = fidOf(fidN);
        if (f.dir) throw 'MODE';
        writable(f);
        n = store.write(f.file, f.fd, data.subarray(0, Math.min(count, data.length)), ofs);
        break;
      }
      case H9_STAT: { const f = fidOf(fidN); out = statRecord(f.file, store.stat(f.file)); break; }
      case H9_WSTAT: {
        if (readOnly) throw 'PERM';
        const f = fidOf(fidN);
        if (store.fixed(f.file)) throw 'PERM';
        const newName = nameIn(data.subarray(0, 32)), m = data[32];
        if (newName) rename(f, newName);
        if (m !== 0xFF && m !== undefined && !f.dir) store.setReadOnly(f.file, !!(m & M_RO));
        break;
      }
      case H9_CLUNK: { const f = fids.get(fidN); if (f && --f.refs <= 0) closeFid(fidN, f); break; }
      case H9_DUP: fidOf(fidN).refs++; break;
      case H9_CTL: throw 'BAD_REQ';
      default: throw 'BAD_REQ';
    }
    return [0, value, n & 0xFF, n >> 8, ...out];
  }

  // Version 2: a request's whole block (REQ_HDR2 bytes), then its data: a name (R_OPEN, R_CREATE, R_REMOVE), a
  // write's bytes, a stat record (R_WSTAT).  The reply: status (0, or the error), the fid (R_OPEN's, R_CREATE's,
  // R_DUP's; the request's for the rest), the count done, the qid type, then data (a read's, a stat record)
  function serve2(p) {
    const type = p[0], fidN = p[1], mode = p[2], ofs = (p[6] | p[7] << 8 | p[8] << 16 | p[9] << 24) >>> 0;
    const count = p[10] | p[11] << 8, perm = p[16], flags = p[5], data = Buffer.from(p.subarray(REQ_HDR2));
    let fid = fidN, n = 0, out = Buffer.alloc(0), kind = 0;
    switch (type) {
      case R_OPEN: {
        const name = nameIn(data);
        fid = openFile2(where(name), mode, false, flags & RF_COMPRESS);
        log('open ' + (name || '/') + ' -> ' + fid);
        break;
      }
      case R_CREATE: {
        const name = nameIn(data), file = where(name);
        make(file, perm & DM_DIR);
        fid = openFile2(file, mode, true, flags & RF_COMPRESS);
        log('create ' + name + ' -> ' + fid);
        break;
      }
      case R_REMOVE: remove(nameIn(data)); break;
      case R_READ: {
        const f = fidOf(fidN);
        if (f.dir) {                                           // (Whole records, from a record's start)
          const l = listing(f), at = Math.floor(ofs / SR_SIZE) * SR_SIZE;
          out = l.subarray(Math.min(at, l.length), Math.min(at + Math.floor(count / SR_SIZE) * SR_SIZE, l.length));
        } else if (flags & RF_PACKED) {                        // (Its form, its length, then its bytes from there on, the zeros after them left out)
          const p = piece(f, ofs - ofs % PIECE, !(ofs % PIECE)), k = ofs % PIECE, some = p.bytes.subarray(k, Math.min(k + count, k - k % BLOCK + BLOCK));
          n = k >= (p.form & PF_BLOCKS) * BLOCK ? 0 : k + some.length >= p.bytes.length ? BLOCK - k % BLOCK : some.length;
          kind = p.form;
          out = Buffer.concat([Buffer.from([p.len & 0xFF, p.len >> 8]), some]);
          break;
        } else out = store.read(f.file, f.fd, count, ofs);
        n = out.length;
        break;
      }
      case R_WRITE: {
        const f = fidOf(fidN);
        if (f.dir) throw 'IS_DIR';
        if (flags & RF_PACKED) {                               // (A piece written on one fid may come on another that only reads it)
          const w = f.write ? f : [...fids.values()].find(g => !g.dir && g.write && g.id === f.id) || f;
          writable(w);
          n = putPiece(w, ofs, perm, count, data);
          break;
        }
        writable(f);
        n = store.write(f.file, f.fd, data.subarray(0, Math.min(count, data.length)), ofs);
        break;
      }
      case R_STAT: { const f = fidOf(fidN); out = statRecord2(f.file, store.stat(f.file)); n = out.length; break; }
      case R_WSTAT: {
        if (readOnly) throw 'READ_ONLY';
        const f = fidOf(fidN);
        if (store.fixed(f.file)) throw 'PERM';
        const newName = nameIn(data.subarray(0, 32)), m = data.length >= 40 ? data[38] | data[39] << 8 : 0xFFFF;
        if (newName) rename(f, newName, data[32] === WSTAT_REPLACE ? data[48] === DEV_PC ? data.readUInt32LE(34) : null : undefined);
        const len = data.length >= 44 ? data.readUInt32LE(40) : 0xFFFFFFFF;
        if (len !== 0xFFFFFFFF) {                                               // (A file's length: longer, with zeros, or cut)
          if (f.dir) throw 'IS_DIR';
          store.truncate(f.file, len);
          log('length ' + rel(f.file) + ' ' + len);
        }
        if (m !== 0xFFFF && !f.dir) store.setReadOnly(f.file, !(m & 0o222));
        break;
      }
      case R_CLUNK: { const f = fids.get(fidN); if (f && --f.refs <= 0) closeFid(fidN, f); break; }
      case R_DUP: fidOf(fidN).refs++; fid = fidN; break;
      default: throw 'BAD_REQ';
    }
    if (type === R_OPEN || type === R_CREATE || type === R_DUP) { const f = fids.get(fid); kind = f.dir ? QT_DIR : f.packed ? QT_COMPRESS | QT_EITHER : 0; }
    return [0, fid, n & 0xFF, n >> 8, kind, ...out];
  }

  return {
    request(tag, payload) {
      if (tag === lastTag && lastReply) { stats.repeats++; log('asked again (tag ' + tag + '): my reply was lost on the way'); return lastReply; }
      stats.requests++;
      let reply;
      try { reply = version === 2 ? serve2(payload) : serve(payload); }
      catch (e) {
        const name = errName(e, version);
        reply = version === 2 ? [ERR2[name], 0, 0, 0, 0] : [ERR[name] || ERR.DEVICE, 0, 0, 0];
        if (typeof e !== 'string') log('error: ' + e.message);
      }
      try { store.sync(); } catch (e) { log('error: ' + e.message); }
      lastTag = tag; lastReply = reply;
      return reply;
    },
    // A new session: the Hydra has no fids of ours.  Its payload: the Hydra's version (none: 1).  The reply: 0, 1 if
    // the folder is served read-only, and the count 0; version 2's has the version, 2, where the qid type goes
    attach(payload) {
      for (const [n, f] of fids) closeFid(n, f);
      lastTag = -1; lastReply = null; stats.attaches++;
      version = payload && payload.length && payload[0] === 2 ? 2 : 1;
      packs = version === 2 && !!(payload[1] & PACKS);
      log('attach (protocol ' + version + ')');
      return version === 2 ? [0, readOnly ? 1 : 0, 0, 0, 2] : [0, readOnly ? 1 : 0, 0, 0];
    },
    forget() { lastTag = -1; },
    close() { for (const [n, f] of fids) closeFid(n, f); store.done(); },
    get open() { return fids.size; },
    stats, kind: store.kind, what: store.what, readOnly,
  };
}

module.exports = { createPcFs, ERR, ERR2, shorten, shortNames };
