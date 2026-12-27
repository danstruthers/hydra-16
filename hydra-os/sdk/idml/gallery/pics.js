#!/usr/bin/env node
// pics.js - makes the gallery's pictures (*.bmx, in Git beside it): node hydra-os/sdk/idml/gallery/pics.js [NAME ...]
// (some half a minute; with names, those alone).  They're scenes.js's sums, so none is anybody's.  Of each scene:
//   NAME.bmx        320 by 240, 8 bits a dot: what 40 columns show, and what's shown alone
//   NAME-4.bmx      320 by 240, 2 bits: 80 columns' (black and three colours of its own)
//   NAME-s.bmx      144 by 104, 2 bits: the small one on the index.  Those all have the same three colours, for a page's pictures
//                   share them
// and depth-1 to depth-8, one scene in each of the four depths; pat-*, eight patterns that share three colours; and big-*, as big
// as the screen.  Where a picture hasn't the colours for a scene, they're dithered (Floyd and Steinberg's way).
'use strict';
const fs = require('fs'), path = require('path');
const { bmxOf, pngOf } = require('../../../tests/bmx.js'), { png2bmx } = require('../../../sim/tools/png2bmx.js');
const S = require('./scenes.js'), only = process.argv.slice(2), { floor, min, max, sin, cos, hypot, atan2, PI } = Math;
let all = 0;
const put = (name, make) => { if (only.length && !only.includes(name)) return; const b = make(); all += b.length; fs.writeFileSync(path.join(__dirname, name + '.bmx'), b); console.log(name + '.bmx: ' + b.length + ' bytes'); };

// A scene as w by h dots, 3 numbers from 0 to 255 each, every one the mean of some places in it (its middle, if it's cut)
const seen = new Map();
function dots(name, w, h) {
  const key = name + w; if (seen.has(key)) return seen.get(key);
  const out = new Float64Array(w * h * 3), k = 4 / w, y0 = (3 - h * k) / 2, at = w > 320 ? [[0.25, 0.25], [0.75, 0.75]] : [[0.2, 0.3], [0.7, 0.2], [0.3, 0.8], [0.8, 0.7]];
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) for (const [dx, dy] of at) S[name]((x + dx) * k, y0 + (y + dy) * k).forEach((v, i) => { out[(y * w + x) * 3 + i] += 255 * min(1, max(0, v)) / at.length; });
  seen.set(key, out); return out;
}
// ... of these colours alone (12 bits each, $RGB; the first of them black); or of as many as the bits have, the scene's own
// How: how much brighter; or light, the colours by how light each place is, from the dark'th of the light there is to its light'th
function few(name, w, h, bpp, colours, how = {}) {
  const rgb = colours.map(c => [(c >> 8) * 17, (c >> 4 & 15) * 17, (c & 15) * 17]), px = dots(name, w, h).map(v => v * (how.bright || 1)), which = new Uint8Array(w * h);
  if (how.light) for (let i = 0; i < px.length; i += 3) {
    const l = ((px[i] * 0.3 + px[i + 1] * 0.59 + px[i + 2] * 0.11) / 255 - how.dark) / (how.light - how.dark), v = min(2.999, max(0, l * 3)), n = floor(v);
    for (let k = 0; k < 3; k++) px[i + k] = rgb[n][k] + (rgb[n + 1][k] - rgb[n][k]) * (v - n);
  }
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    const o = (y * w + x) * 3, v = [0, 1, 2].map(i => min(255, max(0, px[o + i])));
    let best = 1e9, n = 0; rgb.forEach((c, i) => { const d = 3 * (c[0] - v[0]) ** 2 + 4 * (c[1] - v[1]) ** 2 + 2 * (c[2] - v[2]) ** 2; if (d < best) { best = d; n = i; } });
    which[y * w + x] = n;
    for (const [dx, dy, part] of [[1, 0, 7], [-1, 1, 3], [0, 1, 5], [1, 1, 1]]) if (x + dx >= 0 && x + dx < w && y + dy < h) for (let i = 0; i < 3; i++) px[o + (dy * w + dx) * 3 + i] += (v[i] - rgb[n][i]) * part / 16;
  }
  return bmxOf(w, h, bpp, colours, (x, y) => which[y * w + x]);
}
const own = (name, w, h, bpp, start = 16) => { const px = dots(name, w, h); return png2bmx(pngOf(w, h, (x, y) => [0, 1, 2].map(i => Math.round(px[(y * w + x) * 3 + i])), { type: 2 }), { bpp, start, dither: true }); };

const SMALL = [0x000, 0x537, 0xD75, 0xFED];
const FOUR = { planet: [0x000, 0x643, 0xC85, 0xFEC], sunset: [0x000, 0x737, 0xE64, 0xFD9], city: [0x000, 0x348, 0xD84, 0xFEB], balls: [0x000, 0x45A, 0xC75, 0xFEC], nebula: [0x000, 0x528, 0xD46, 0xFCA], hydra: [0x000, 0x164, 0x5B5, 0xFE9] };
for (const [n, colours] of Object.entries(FOUR)) {
  put(n, () => own(n, 320, 240, 8));
  put(n + '-4', () => few(n, 320, 240, 2, colours));
  put(n + '-s', () => few(n, 144, 104, 2, SMALL, n === 'hydra' ? { dark: 0.16, light: 0.62 } : { bright: 1.1 }));
}
// One scene in the four depths (the first's colour is one of the second's)
put('depth-1', () => few('balls', 144, 104, 1, [0x000, 0xFEC]));
put('depth-2', () => few('balls', 144, 104, 2, FOUR.balls));
put('depth-4', () => own('balls', 144, 104, 4));
put('depth-8', () => own('balls', 144, 104, 8, 32));        // (224 colours: room for the others' on the same page)

// Patterns: each v from 0 to 1 at a dot, in black and three colours
const PATTERN = [0x000, 0x268, 0x3CB, 0xFFC], W = 128, H = 96, BAYER = [0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5];
const pattern = (name, f, dither = true) => put('pat-' + name, () => bmxOf(W, H, 2, PATTERN, (x, y) => { const v = min(0.9999, max(0, f(x, y))) * 3; return min(3, floor(v) + (dither && (v - floor(v)) * 16 > BAYER[(y & 3) * 4 + (x & 3)] + 0.5 ? 1 : dither ? 0 : Math.round(v - floor(v)))); }));
const steps = (a, b, u, v, most) => { let n = 0; while (n < most && u * u + v * v < 16) { [u, v] = [u * u - v * v + a, 2 * u * v + b]; n++; } return n === most ? 0 : (n + 1 - Math.log2(Math.log(hypot(u, v)))); };
pattern('mandel', (x, y) => (steps((x - 82) / 42, (y - 47.5) / 42, 0, 0, 60) % 9) / 9);
pattern('julia', (x, y) => (steps(-0.8, 0.156, (x - 63.5) / 42, (y - 47.5) / 42, 90) / 26));
pattern('plasma', (x, y) => 0.5 + (sin(x / 11) + sin(y / 8 + 1) + sin((x + y) / 13) + sin(hypot(x - 90, y - 20) / 7)) / 8 * 1.15);
pattern('rings', (x, y) => (floor(hypot(x - 44, y - 48) / 5) + floor(hypot(x - 84, y - 48) / 5)) % 4 / 3, false);
pattern('spiral', (x, y) => { const d = hypot(x - 63.5, y - 47.5); return 0.5 + 0.5 * sin(atan2(y - 47.5, x - 63.5) * 5 + d * d / 260); });
pattern('weave', (x, y) => { const a = (x >> 4) + (y >> 4) & 1, u = a ? x & 15 : y & 15, v = a ? y & 15 : x & 15; return u < 2 || u > 13 ? 0 : (a ? 0.62 : 0.34) + 0.36 * sin((v + 0.5) / 16 * PI) - (u < 4 || u > 11 ? 0.15 : 0); });
const PASCAL = Array.from({ length: H }, () => []); PASCAL.forEach((r, v) => { for (let u = 0; u <= v; u++) r[u] = u && u < v ? (PASCAL[v - 1][u - 1] + PASCAL[v - 1][u]) % 4 : 1; });
pattern('pascal', (x, y) => [0, 0.67, 0.34, 1][PASCAL[y][x - 16 - ((95 - y) >> 1)] || 0], false);
pattern('hills', (x, y) => { let c = 0; for (let k = 0; k < 24; k++) { const top = 14 + k * 4 - 19 * S.noise(x / 15 + k * 0.32, k * 0.45, 7) * (0.35 + 0.65 * sin(x / W * PI)); if (y >= top) c = y < top + 1.3 ? (k < 9 ? 0.34 : k < 17 ? 0.67 : 1) : 0; } return c; }, false);

// As big as the screen
put('big-planet', () => few('planet', 640, 480, 2, FOUR.planet));
put('big-hydra', () => few('hydra', 640, 480, 2, FOUR.hydra));
put('big-city', () => few('city', 640, 480, 1, [0x000, 0xFC6], { bright: 1.6 }));
console.log(all + ' bytes in all');
