// fatcheck.js - a FAT disk's image looked at as a PC's own check does (nothing of fat's or fatimg.js's in it): read(image) gives
//   files     a Map: each file's path and its bytes (a directory's: null), as the long names have them
//   entries   a Map: each path's { short, attr, date, time, flags }
//   faults    what's wrong, a line each: the FATs different, a cluster in two chains or out of range, a chain too long or too
//             short, a name twice, a long name that isn't its short one's, . and .. wrong
//   lost      clusters in use that nothing points to (space lost: no harm to what's there)
'use strict';

const PLACES = [1, 3, 5, 7, 9, 14, 16, 18, 20, 22, 24, 28, 30];

function read(img) {
  const faults = [], files = new Map(), entries = new Map();
  const start = img[0] === 0xEB || img[0] === 0xE9 ? 0 : img.readUInt32LE(454), b = img.subarray(start * 512);
  const per = b[13], reserved = b.readUInt16LE(14), copies = b[16], rootents = b.readUInt16LE(17);
  const total = b.readUInt16LE(19) || b.readUInt32LE(32), len = b.readUInt16LE(22) || b.readUInt32LE(36);
  const root = reserved + copies * len, data = root + Math.ceil(rootents / 16), clusters = Math.floor((total - data) / per);
  const bits = clusters < 4085 ? 12 : clusters < 65525 ? 16 : 32, end = clusters + 2;
  const fat = b.subarray(reserved * 512, (reserved + len) * 512);
  for (let i = 1; i < copies; i++) if (!fat.equals(b.subarray((reserved + i * len) * 512, (reserved + (i + 1) * len) * 512))) faults.push('FAT ' + (i + 1) + ' isn\'t as the first');
  const next = c => bits === 32 ? fat.readUInt32LE(c * 4) & 0x0FFFFFFF : bits === 16 ? fat.readUInt16LE(c * 2)
    : c & 1 ? fat.readUInt16LE(c + (c >> 1)) >> 4 : fat.readUInt16LE(c + (c >> 1)) & 0xFFF;
  const eoc = bits === 32 ? 0x0FFFFFF8 : bits === 16 ? 0xFFF8 : 0xFF8, owner = new Map();
  const chain = (c, who) => {                            // Its clusters
    const out = [];
    if (!c) return out;
    for (; ;) {
      if (c < 2 || c >= end) { faults.push(who + ': cluster ' + c); return out; }
      if (owner.has(c)) { faults.push(who + ': cluster ' + c + ' is ' + owner.get(c) + '\'s too'); return out; }
      owner.set(c, who); out.push(c);
      const n = next(c);
      if (n >= eoc) return out;
      c = n;
    }
  };
  const bytes = list => Buffer.concat(list.map(c => b.subarray((data + (c - 2) * per) * 512, (data + (c - 1) * per) * 512)));
  const dir = (buf, at, own, parent) => {
    const names = new Set(), shorts = new Set();
    let long = null, dots = 0;
    for (let o = 0; o + 32 <= buf.length && buf[o]; o += 32) {
      const e = buf.subarray(o, o + 32);
      if (e[0] === 0xE5) { long = null; continue; }
      if ((e[11] & 0x3F) === 0x0F) {
        const n = e[0] & 0x1F;
        if (e[0] & 0x40) long = { left: n, sum: e[13], text: '' };
        else if (!long || n !== long.left || e[13] !== long.sum) { long = null; continue; }
        long.left--;
        let t = '';
        for (const p of PLACES) { const c = e.readUInt16LE(p); if (!c) break; t += String.fromCharCode(c); }
        long.text = t + long.text;
        continue;
      }
      if (e[11] & 0x08) { long = null; continue; }
      const raw = e.toString('latin1', 0, 11), first = e.readUInt16LE(26) + (bits === 32 ? e.readUInt16LE(20) * 65536 : 0);
      if (e[0] === 0x2E) {                               // . and ..
        const want = raw === '.          ' ? own : raw === '..         ' ? parent : -1;
        if (first !== want || !(e[11] & 0x10)) faults.push(at + '/' + raw.trim() + ': ' + first + ', not ' + want);
        dots++;
        continue;
      }
      let sum = 0;
      for (let i = 0; i < 11; i++) sum = ((sum & 1) << 7 | sum >> 1) + e[i] & 255;
      let name = raw.slice(0, 8).trimEnd(), ext = raw.slice(8).trimEnd();
      if (/[^A-Z0-9!#$%&'()@^_`{}~ -]/.test(raw) || / \S/.test(raw.slice(0, 8)) || / \S/.test(raw.slice(8)) || !name) faults.push(at + ': a short name, "' + raw + '"');
      if (e[12] & 8) name = name.toLowerCase();
      if (e[12] & 16) ext = ext.toLowerCase();
      name += ext ? '.' + ext : '';
      if (long && long.left === 0) { if (long.sum === sum) name = long.text; else faults.push(at + '/' + name + ': another\'s long name before it'); }
      long = null;
      if (shorts.has(raw)) faults.push(at + ': two called ' + raw);
      shorts.add(raw);
      if (names.has(name.toLowerCase())) faults.push(at + ': two called ' + name);
      names.add(name.toLowerCase());
      const path = at + '/' + name, size = e.readUInt32LE(28);
      entries.set(path.slice(1), { short: raw, attr: e[11], time: e.readUInt16LE(22), date: e.readUInt16LE(24), flags: e[12] });
      const list = chain(first, path);
      if (e[11] & 0x10) {
        files.set(path.slice(1), null);
        if (!list.length) faults.push(path + ': a directory with nothing');
        else dir(bytes(list), path, first, own);
      } else {
        if (list.length !== Math.ceil(size / (per * 512))) faults.push(path + ': ' + size + ' bytes in ' + list.length + ' clusters');
        files.set(path.slice(1), bytes(list).subarray(0, size));
      }
    }
    if (at && dots !== 2) faults.push(at + ': ' + dots + ' of . and ..');
  };
  if (bits === 32) { const r = b.readUInt32LE(44); dir(bytes(chain(r, '/')), '', 0, 0); }
  else dir(b.subarray(root * 512, data * 512), '', 0, 0);
  let lost = 0, free = 0;
  for (let c = 2; c < end; c++) { const n = next(c); if (!n) free++; else if (!owner.has(c)) lost++; }
  return { files, entries, faults, lost, free, bits, per };
}

module.exports = { read };
