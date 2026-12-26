// bmx.js - the pictures of the tests of surf's (docs/design/plans/GRID.md, step 7), and the check of the PC tool that makes them,
// sim/tools/png2bmx.js.  bmxOf(w, h, bpp, colours, at, wrong): a BMX file, whose pixel at x, y is the at(x, y)th of its colours
// (12 bits, $RGB), its palette from entry 16 on; wrong's fields are put in its header in place of the right ones (start too, and
// cut: the file's bytes at most).  pngOf(w, h, at, how): a PNG file of at(x, y) -> [r, g, b, a], how it's to be written: type (0 2 3
// 4 6, the PNG's own numbers), bits, laced.  toolChecks(): what's wrong with the tool.
'use strict';
const zlib = require('zlib');
const LOG = { 1: 0, 2: 1, 4: 2, 8: 3 };

function bmxOf(w, h, bpp, colours, at, wrong = {}) {
  const o = Object.assign({ magic: 'BMX', version: 1, bpp, depth: LOG[bpp], w, h, count: colours.length, start: 16, compressed: 0 }, wrong);
  const off = 'offset' in o ? o.offset : 32 + 2 * colours.length, head = Buffer.alloc(32 + 2 * colours.length), row = Math.ceil(w * bpp / 8), data = Buffer.alloc(row * h);
  head.write(o.magic, 0, 'latin1');
  head[3] = o.version; head[4] = o.bpp; head[5] = o.depth;
  head.writeUInt16LE(o.w, 6); head.writeUInt16LE(o.h, 8);
  head[10] = o.count & 0xFF; head[11] = o.start; head.writeUInt16LE(off, 12); head[14] = o.compressed;
  colours.forEach((c, i) => { head[32 + 2 * i] = c & 0xFF; head[33 + 2 * i] = c >> 8; });
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    const v = bpp === 8 ? at(x, y) + (wrong.start === undefined ? 16 : wrong.start) : at(x, y), bit = x * bpp;
    data[y * row + (bit >> 3)] |= v << (8 - bpp - (bit & 7));
  }
  const all = Buffer.concat([head, data]);
  return o.cut === undefined ? all : all.subarray(0, o.cut);
}

const CRC = Array.from({ length: 256 }, (_, n) => { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320 ^ (c >>> 1) : c >>> 1; return c >>> 0; });
const crc = b => { let c = 0xFFFFFFFF; for (const x of b) c = CRC[(c ^ x) & 0xFF] ^ (c >>> 8); return (c ^ 0xFFFFFFFF) >>> 0; };
const chunk = (type, data) => { const b = Buffer.alloc(12 + data.length); b.writeUInt32BE(data.length, 0); b.write(type, 4, 'latin1'); data.copy(b, 8); b.writeUInt32BE(crc(b.subarray(4, 8 + data.length)), 8 + data.length); return b; };
const PASSES = [[0, 0, 8, 8], [4, 0, 8, 8], [0, 4, 4, 8], [2, 0, 4, 4], [0, 2, 2, 4], [1, 0, 2, 2], [0, 1, 1, 2]];
function pngOf(w, h, at, how = {}) {
  const type = how.type === undefined ? 6 : how.type, bits = how.bits || 8, channels = { 0: 1, 2: 3, 3: 1, 4: 2, 6: 4 }[type], top = 2 ** bits - 1;
  const colours = [], samples = (x, y) => {
    const [r, g, b, a = 255] = at(x, y), of = v => Math.round(v * top / 255);
    if (type === 3) { const k = [r, g, b, a].join(); let i = colours.indexOf(k); if (i < 0) i = colours.push(k) - 1; return [i]; }
    return type === 0 ? [of(r)] : type === 4 ? [of(r), of(a)] : type === 2 ? [of(r), of(g), of(b)] : [of(r), of(g), of(b), of(a)];
  };
  const out = [], bpp = Math.max(1, channels * bits >> 3);
  for (const [x0, y0, dx, dy] of how.laced ? PASSES : [[0, 0, 1, 1]]) {
    const cols = Math.ceil((w - x0) / dx), rows = Math.ceil((h - y0) / dy), bytes = Math.ceil(cols * channels * bits / 8);
    if (cols <= 0 || rows <= 0) continue;
    let before = Buffer.alloc(bytes);
    for (let r = 0; r < rows; r++) {
      const line = Buffer.alloc(bytes), f = how.filter === undefined ? r % 5 : how.filter, put = Buffer.alloc(bytes);
      for (let c = 0; c < cols; c++) samples(x0 + c * dx, y0 + r * dy).forEach((v, k) => {
        const bit = (c * channels + k) * bits;
        if (bits === 16) line.writeUInt16BE(v, bit >> 3); else line[bit >> 3] |= v << (8 - bits - (bit & 7));
      });
      for (let i = 0; i < bytes; i++) {                       // (Each of the five filters in turn)
        const a = i >= bpp ? line[i - bpp] : 0, b = before[i], c = i >= bpp ? before[i - bpp] : 0, p = a + b - c;
        const near = Math.abs(p - a) <= Math.abs(p - b) && Math.abs(p - a) <= Math.abs(p - c) ? a : Math.abs(p - b) <= Math.abs(p - c) ? b : c;
        put[i] = line[i] - [0, a, b, (a + b) >> 1, near][f];
      }
      out.push(Buffer.from([f]), put); before = line;
    }
  }
  const head = Buffer.alloc(13); head.writeUInt32BE(w, 0); head.writeUInt32BE(h, 4); head[8] = bits; head[9] = type; head[12] = how.laced ? 1 : 0;
  const data = zlib.deflateSync(Buffer.concat(out)), half = data.length >> 1, pal = colours.map(c => c.split(',').map(Number));
  return Buffer.concat([Buffer.from([0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A]), chunk('IHDR', head),
    ...(type === 3 ? [chunk('PLTE', Buffer.from(pal.flatMap(c => c.slice(0, 3)))), chunk('tRNS', Buffer.from(pal.map(c => c[3])))] : []),
    chunk('IDAT', data.subarray(0, half)), chunk('IDAT', data.subarray(half)), chunk('IEND', Buffer.alloc(0))]);
}

// A BMX file's picture: { w, h, bpp, start, count, at(x, y) -> its colour, $RGB }
function read(b) {
  const w = b.readUInt16LE(6), h = b.readUInt16LE(8), bpp = b[4], count = b[10] || 256, start = b[11], off = b.readUInt16LE(12), row = w * bpp / 8;
  const at = (x, y) => { const bit = x * bpp, v = (b[off + y * row + (bit >> 3)] >> (8 - bpp - (bit & 7))) & (2 ** bpp - 1), i = bpp === 8 ? v - start : v - (start & 15); return i < 0 || i >= count ? -1 : b.readUInt16LE(32 + 2 * i); };
  return { w, h, bpp, start, count, off, at, right: b.toString('latin1', 0, 3) === 'BMX' && b[3] === 1 && b[5] === LOG[bpp] && b[14] === 0 && off === 32 + 2 * count && b.length === off + row * h && b.subarray(16, 32).every(v => !v) };
}

function toolChecks() {
  const f = [], { png2bmx } = require('../sim/tools/png2bmx.js');
  const same = (name, got, want) => { if (JSON.stringify(got) !== JSON.stringify(want)) f.push(name + ': ' + JSON.stringify(got) + ', not ' + JSON.stringify(want)); };
  const head = p => [p.right, p.w, p.h, p.bpp, p.start, p.count];
  const rgb = c => [(c >> 8) * 17, (c >> 4 & 15) * 17, (c & 15) * 17];
  // Each kind of PNG, its picture the same: 24 by 10, 4 colours (greys, for those that have only those)
  const four = [0x000, 0xF80, 0x08F, 0xFFF], greys = [0x000, 0x555, 0xAAA, 0xFFF], pick = (x, y) => ((x >> 2) + y) & 3;
  for (const [type, bits] of [[0, 1], [0, 2], [0, 4], [0, 8], [0, 16], [2, 8], [2, 16], [3, 2], [3, 4], [3, 8], [4, 8], [4, 16], [6, 8], [6, 16]]) for (const laced of [false, true]) {
    const cs = type === 0 || type === 4 ? greys : four, n = bits === 1 ? 2 : 4, c = (x, y) => cs[bits === 1 ? (pick(x, y) & 1) * 3 : pick(x, y)];
    const name = 'PNG ' + type + ' of ' + bits + ' bits' + (laced ? ', interlaced' : ''), p = read(png2bmx(pngOf(24, 10, (x, y) => rgb(c(x, y)), { type, bits, laced }), { bpp: n === 2 ? 1 : 2 }));
    same(name, head(p), [true, 24, 10, n === 2 ? 1 : 2, 16, n]);
    let bad = 0; for (let y = 0; y < 10; y++) for (let x = 0; x < 24; x++) if (p.at(x, y) !== c(x, y)) bad++;
    if (bad) f.push(name + ': ' + bad + ' pixels wrong');
  }
  // 8 bits unless it's said; the entries from 16 on, so 240 colours of these 600; near enough to what they were
  const many = (x, y) => [x * 255 / 29, y * 255 / 19, 128], big = read(png2bmx(pngOf(30, 20, many), {}));
  same('600 colours', head(big), [true, 30, 20, 8, 16, big.count]);
  if (big.count > 240 || big.count < 100) f.push('600 colours as ' + big.count);
  let off = 0; for (let y = 0; y < 20; y++) for (let x = 0; x < 30; x++) rgb(big.at(x, y)).forEach((v, i) => { off = Math.max(off, Math.abs(v - many(x, y)[i])); });
  if (off > 34) f.push('600 colours: one is off by ' + off + ' of 255');
  // Its size: as asked, in its own shape, and whole bytes; as much as the screen has otherwise
  const plain = (w, h) => pngOf(w, h, () => [255, 0, 0], { type: 2, filter: 0 });
  same('--width 50', head(read(png2bmx(plain(100, 60), { bpp: 1, width: 50 }))), [true, 48, 29, 1, 16, 1]);
  same('one of 700 by 300', head(read(png2bmx(plain(700, 300), { bpp: 8 }))), [true, 320, 137, 8, 16, 1]);
  same('... of 2 bits', head(read(png2bmx(plain(700, 300), { bpp: 2 }))), [true, 640, 274, 2, 16, 1]);
  same('one of 100 by 700', head(read(png2bmx(plain(100, 700), { bpp: 4 }))), [true, 34, 238, 4, 16, 1]);
  same('--start 32', read(png2bmx(plain(8, 8), { bpp: 4, start: 32 })).start, 32);
  // Half as wide: each pixel four's mean; what can be seen through is on black; and the darkest is the first colour
  const half = read(png2bmx(pngOf(16, 8, (x, y) => [(x + y) & 1 ? 255 : 0, 0, 0]), { width: 8 }));
  same('half the size', [half.w, half.h, half.at(3, 3)], [8, 4, 0x800]);
  same('see-through', read(png2bmx(pngOf(8, 2, () => [255, 255, 255, 51]), {})).at(0, 0), 0x333);
  const dark = png2bmx(pngOf(8, 2, x => x < 4 ? [255, 255, 0] : [0, 0, 0]), { bpp: 1 });
  same('its first colour', dark.readUInt16LE(32), 0);
  const wrong = (name, b, o, want) => { try { png2bmx(b, o); f.push(name + ': taken'); } catch (e) { same(name, e.message, want); } };
  wrong('not a PNG', Buffer.from('GIF89a, say'), {}, 'It isn\'t a PNG');
  wrong('a PNG cut short', plain(20, 20).subarray(0, 60), {}, 'The PNG is cut short');
  wrong('--bpp 3', plain(8, 8), { bpp: 3 }, 'A picture has 1, 2, 4 or 8 bits a pixel');
  wrong('--width 900', plain(8, 8), { width: 900 }, 'A picture of 8 bits a pixel is 1 to 320 wide');
  wrong('--start 256', plain(8, 8), { start: 256 }, 'A palette starts at an entry from 0 to 255');
  wrong('--start 20', plain(8, 8), { start: 20, bpp: 4 }, 'At 4 bits a pixel a palette starts at 0, 16, 32 ... or 240');
  return f;
}

module.exports = { bmxOf, pngOf, read, toolChecks };
