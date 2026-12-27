#!/usr/bin/env node
// png2bmx.js: a PNG as a BMX file, the Commander X16's picture format, for the grid's pages (~img, which surf shows on the Vera X:
// docs/design/idml.md) and for whatever else reads one.
//
// Usage: node png2bmx.js IN.png OUT.bmx [--bpp 1|2|4|8] [--width N] [--start N] [--dither]
//
//   --bpp N       bits a pixel (8): 2, 4, 16 or 256 colours at most.  surf's 80 columns by 60 lines show pictures of 1 and 2 bits
//                 on the page, its 40 by 30 all of them
//   --width N     its width (its own, but no more than the screen's: 640 by 480 for 1 and 2 bits, 320 by 240 for 4 and 8).  Its
//                 height goes with it.  It's cut to whole bytes: 8 pixels at 1 bit, 4 at 2, 2 at 4
//   --start N     the first palette entry its colours are for (16: the console's text has 0-15).  At 1, 2 and 4 bits a pixel says
//                 0-15 and the entries are the start's 16 (the VERA's palette offset), so it's 0, 16, 32 ... 240.  At 8 it says
//                 the entry itself, so there are 256 colours less the start's
//   --dither      what a pixel's colour is off by goes to those round it (Floyd and Steinberg's way): for photographs
//
// A colour has 4 bits of red, green and blue, as the VERA's palette has.  If there are more than the picture may have, they're
// chosen by median cut.  The darkest is the first: the VERA shows its entry 0, black, for a pixel that's 0.
//
// BMX: "BMX", version 1, bits a pixel, those as the VERA has them (0-3), width and height (2 bytes each, the low one first), how
// many colours (0: 256), the first one's entry, where the pixels are (2 bytes), how they're compressed (0: not), the border's
// colour, 16 zeros; the colours, $GB $0R each; and the pixels, a row after another, the first in a byte's high bits.
'use strict';
const fs = require('fs');
const zlib = require('zlib');

// A PNG's pixels: { w, h, rgb: 3 bytes each, what can be seen through on black }
function readPng(b) {
  if (b.length < 8 || b.readUInt32BE(0) !== 0x89504E47 || b.readUInt32BE(4) !== 0x0D0A1A0A) throw new Error('It isn\'t a PNG');
  let head = null, colours = null, clear = null, end = false;
  const data = [];
  for (let at = 8; !end;) {
    if (at + 12 > b.length) throw new Error('The PNG is cut short');
    const n = b.readUInt32BE(at), type = b.toString('latin1', at + 4, at + 8), d = b.subarray(at + 8, at + 8 + n);
    if (at + 12 + n > b.length) throw new Error('The PNG is cut short');
    if (type === 'IHDR') head = d; else if (type === 'PLTE') colours = d; else if (type === 'tRNS') clear = d; else if (type === 'IDAT') data.push(d); else if (type === 'IEND') end = true;
    at += 12 + n;
  }
  const w = head && head.readUInt32BE(0), h = head && head.readUInt32BE(4), bits = head && head[8], type = head && head[9], channels = { 0: 1, 2: 3, 3: 1, 4: 2, 6: 4 }[type];
  if (!w || !h || !channels || w * h > 1e8 || (type === 3 && !colours) || ![1, 2, 4, 8, 16].includes(bits)) throw new Error('The PNG can\'t be read');
  const raw = zlib.inflateSync(Buffer.concat(data)), rgb = new Uint8Array(w * h * 3), step = Math.max(1, channels * bits >> 3), top = 2 ** bits - 1;
  const sample = (line, i) => bits === 16 ? line[2 * i] << 8 | line[2 * i + 1] : (line[i * bits >> 3] >> (8 - bits - (i * bits & 7))) & top;
  let at = 0;
  for (const [x0, y0, dx, dy] of head[12] ? [[0, 0, 8, 8], [4, 0, 8, 8], [0, 4, 4, 8], [2, 0, 4, 4], [0, 2, 2, 4], [1, 0, 2, 2], [0, 1, 1, 2]] : [[0, 0, 1, 1]]) {
    const cols = Math.ceil((w - x0) / dx), rows = Math.ceil((h - y0) / dy), bytes = Math.ceil(cols * channels * bits / 8);
    if (cols <= 0 || rows <= 0) continue;
    let before = new Uint8Array(bytes);
    for (let r = 0; r < rows; r++) {
      const how = raw[at], line = Uint8Array.from(raw.subarray(at + 1, at + 1 + bytes));
      if (line.length < bytes) throw new Error('The PNG is cut short');
      at += 1 + bytes;
      for (let i = 0; i < bytes; i++) {
        const a = i >= step ? line[i - step] : 0, u = before[i], c = i >= step ? before[i - step] : 0, p = a + u - c, pa = Math.abs(p - a), pb = Math.abs(p - u), pc = Math.abs(p - c);
        line[i] += how === 1 ? a : how === 2 ? u : how === 3 ? (a + u) >> 1 : how === 4 ? (pa <= pb && pa <= pc ? a : pb <= pc ? u : c) : 0;
      }
      for (let c = 0; c < cols; c++) {
        const s = Array.from({ length: channels }, (_, k) => sample(line, c * channels + k)), o = ((y0 + r * dy) * w + x0 + c * dx) * 3;
        const v = type === 3 ? [colours[3 * s[0]], colours[3 * s[0] + 1], colours[3 * s[0] + 2]] : (type & 2 ? s.slice(0, 3) : [s[0], s[0], s[0]]).map(x => x * 255 / top);
        const seen = type === 3 ? (clear && s[0] < clear.length ? clear[s[0]] / 255 : 1) : type & 4 ? s[channels - 1] / top
          : clear && s.every((x, k) => x === clear.readUInt16BE(2 * k)) ? 0 : 1;
        for (let k = 0; k < 3; k++) rgb[o + k] = Math.round((v[k] || 0) * seen);
      }
      before = line;
    }
  }
  return { w, h, rgb };
}

// ... in another size: each pixel the mean of what it covers.  Its colours go on as numbers with a fraction, for the dither
function sized(p, w, h) {
  const out = new Float64Array(w * h * 3), sx = p.w / w, sy = p.h / h;
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    let area = 0;
    const sum = [0, 0, 0];
    for (let v = Math.floor(y * sy); v < Math.min(p.h, Math.ceil((y + 1) * sy - 1e-9)); v++) for (let u = Math.floor(x * sx); u < Math.min(p.w, Math.ceil((x + 1) * sx - 1e-9)); u++) {
      const part = (Math.min(u + 1, (x + 1) * sx) - Math.max(u, x * sx)) * (Math.min(v + 1, (y + 1) * sy) - Math.max(v, y * sy));
      area += part;
      for (let k = 0; k < 3; k++) sum[k] += part * p.rgb[(v * p.w + u) * 3 + k];
    }
    for (let k = 0; k < 3; k++) out[(y * w + x) * 3 + k] = sum[k] / area;
  }
  return out;
}

const level = v => Math.max(0, Math.min(15, Math.round(v / 17)));
const light = c => (c >> 8) * 299 + (c >> 4 & 15) * 587 + (c & 15) * 114;
// most colours, at most, of those there are (counts: a colour, $RGB -> its pixels), the darkest first
function chosen(counts, most) {
  const parts = [[...counts.keys()]], of = (c, k) => c >> (8 - 4 * k) & 15;
  while (parts.length < most) {                               // (The part with the widest spread, by how much is in it, in two)
    let best = -1, at = 0, by = 0;
    parts.forEach((p, i) => { if (p.length > 1) for (let k = 0; k < 3; k++) {
      const vs = p.map(c => of(c, k)), wide = (Math.max(...vs) - Math.min(...vs)) * [3, 4, 2][k] * Math.sqrt(p.reduce((n, c) => n + counts.get(c), 0));
      if (wide > best) { best = wide; at = i; by = k; }
    } });
    if (best < 0) break;
    const p = parts[at].sort((a, b) => of(a, by) - of(b, by) || a - b), all = p.reduce((n, c) => n + counts.get(c), 0);
    let cut = 1;
    for (let n = counts.get(p[0]); cut < p.length - 1 && n * 2 < all; cut++) n += counts.get(p[cut]);
    parts.splice(at, 1, p.slice(0, cut), p.slice(cut));
  }
  const mean = p => { const n = p.reduce((s, c) => s + counts.get(c), 0); return [0, 1, 2].reduce((v, k) => v << 4 | Math.round(p.reduce((s, c) => s + of(c, k) * counts.get(c), 0) / n), 0); };
  return [...new Set(parts.map(mean))].sort((a, b) => light(a) - light(b) || a - b);
}

function png2bmx(png, opt = {}) {
  const bpp = opt.bpp === undefined ? 8 : opt.bpp, start = opt.start === undefined ? 16 : opt.start, depth = [1, 2, 4, 8].indexOf(bpp);
  if (depth < 0) throw new Error('A picture has 1, 2, 4 or 8 bits a pixel');
  if (!(start >= 0 && start < 256 && Number.isInteger(start))) throw new Error('A palette starts at an entry from 0 to 255');
  if (bpp < 8 && start & 15) throw new Error('At ' + bpp + ' bits a pixel a palette starts at 0, 16, 32 ... or 240');
  const [W, H] = bpp <= 2 ? [640, 480] : [320, 240], per = 8 / bpp;
  if (opt.width !== undefined && !(opt.width >= 1 && opt.width <= W)) throw new Error('A picture of ' + bpp + ' bits a pixel is 1 to ' + W + ' wide');
  const p = readPng(png);
  let w = Math.min(opt.width || p.w, W);
  if (w * p.h / p.w > H) w = Math.floor(H * p.w / p.h);
  w = Math.max(per, Math.floor(w / per) * per);
  const h = Math.max(1, Math.min(H, w * p.h % p.w === 0 ? w * p.h / p.w : Math.round(w * p.h / p.w))), px = w === p.w && h === p.h ? Float64Array.from(p.rgb) : sized(p, w, h);
  const counts = new Map(), near = new Map();
  for (let i = 0; i < w * h; i++) { const c = level(px[3 * i]) << 8 | level(px[3 * i + 1]) << 4 | level(px[3 * i + 2]); counts.set(c, (counts.get(c) || 0) + 1); }
  const colours = chosen(counts, bpp === 8 ? 256 - start : 2 ** bpp), parts = colours.map(c => [(c >> 8) * 17, (c >> 4 & 15) * 17, (c & 15) * 17]);
  const nearest = (r, g, b) => {
    const key = r << 16 | g << 8 | b;
    if (!near.has(key)) { let best = Infinity, at = 0; parts.forEach((c, i) => { const d = 3 * (c[0] - r) ** 2 + 4 * (c[1] - g) ** 2 + 2 * (c[2] - b) ** 2; if (d < best) { best = d; at = i; } }); near.set(key, at); }
    return near.get(key);
  };
  const row = w * bpp / 8, off = 32 + 2 * colours.length, out = Buffer.alloc(off + row * h), whole = v => Math.max(0, Math.min(255, Math.round(v)));
  out.write('BMX', 0, 'latin1');
  out[3] = 1; out[4] = bpp; out[5] = depth;
  out.writeUInt16LE(w, 6); out.writeUInt16LE(h, 8);
  out[10] = colours.length & 0xFF; out[11] = start; out.writeUInt16LE(off, 12);
  colours.forEach((c, i) => out.writeUInt16LE(c, 32 + 2 * i));
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    const o = (y * w + x) * 3, v = [whole(px[o]), whole(px[o + 1]), whole(px[o + 2])], i = nearest(...v);
    if (opt.dither) for (const [dx, dy, part] of [[1, 0, 7], [-1, 1, 3], [0, 1, 5], [1, 1, 1]]) if (x + dx >= 0 && x + dx < w && y + dy < h)
      for (let k = 0; k < 3; k++) px[((y + dy) * w + x + dx) * 3 + k] += (v[k] - parts[i][k]) * part / 16;
    out[off + y * row + (x * bpp >> 3)] |= (bpp === 8 ? i + start : i) << (8 - bpp - (x * bpp & 7));
  }
  return out;
}

function main(args) {
  const files = [], opt = {};
  for (let i = 0; i < args.length; i++) {
    const m = args[i].match(/^--(bpp|width|start)$/);
    if (m && /^\d+$/.test(args[i + 1] || '')) opt[m[1]] = Number(args[++i]); else if (args[i] === '--dither') opt.dither = true; else if (args[i].startsWith('-')) files.length = 9; else files.push(args[i]);
  }
  if (files.length !== 2) { console.error('Usage: node png2bmx.js IN.png OUT.bmx [--bpp 1|2|4|8] [--width N] [--start N] [--dither]'); return 2; }
  try {
    const out = png2bmx(fs.readFileSync(files[0]), opt);
    fs.writeFileSync(files[1], out);
    console.log(files[1] + ': ' + out.readUInt16LE(6) + ' by ' + out.readUInt16LE(8) + ', ' + out[4] + ' bits a pixel, ' + (out[10] || 256) + ' colours from entry ' + out[11] + ', ' + out.length + ' bytes');
    return 0;
  } catch (e) { console.error('png2bmx: ' + files[0] + ': ' + e.message); return 1; }
}
if (require.main === module) process.exitCode = main(process.argv.slice(2));

module.exports = { png2bmx, readPng };
