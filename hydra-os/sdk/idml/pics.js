#!/usr/bin/env node
// pics.js - makes the tour's pictures (*.bmx, in Git beside it): node hydra-os/sdk/idml/pics.js
// Each is drawn by a sum, so that none is anybody's.  (To make one from a PNG: sim/tools/png2bmx.js)
'use strict';
const fs = require('fs'), path = require('path');
const { bmxOf } = require('../../tests/bmx.js');
const put = (name, ...a) => { const b = bmxOf(...a); fs.writeFileSync(path.join(__dirname, name + '.bmx'), b); console.log(name + '.bmx: ' + b.length + ' bytes'); };
const BAYER = [0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5], dot = (v, x, y) => v * 16 > BAYER[(y & 3) * 4 + (x & 3)] + 0.5;
const clamp = v => Math.max(0, Math.min(1, v)), rgb = (r, g, b) => Math.round(clamp(r) * 15) << 8 | Math.round(clamp(g) * 15) << 4 | Math.round(clamp(b) * 15);

// 1 bit: a ball, its light from the top left
put('one', 160, 96, 1, [0x000, 0xFD4], (x, y) => {
  const u = (x - 80) / 40, v = (y - 46) / 40, d = u * u + v * v;
  if (d < 1) return dot(0.12 + 1.05 * Math.max(0, (-u - v + Math.sqrt(1 - d)) / 1.75), x, y) ? 1 : 0;
  return y > 78 && ((x - 92) / 58) ** 2 + ((y - 87) / 7) ** 2 >= 1 && dot(0.35, x, y) ? 1 : 0;
});
// 2 bits: the sun over the sea, behind two hills.  Black, orange, yellow, blue
const hill = x => 62 - Math.max(0, 34 - Math.abs(x - 38) * 0.9, 24 - Math.abs(x - 78) * 0.8) + (x * 7 & 3);
put('two', 160, 96, 2, [0x000, 0xF72, 0xFD4, 0x24A], (x, y) => {
  if (y > 66) return dot(1 - Math.abs(x - 112) / (10 + (y - 66) * 0.7), x, y) && y & 2 ? 2 : (y * 5 + (x >> 3)) % 9 < 1 ? 1 : 3;
  if (y > hill(x) && x < 112) return 0;
  if ((x - 112) ** 2 + (y - 44) ** 2 < 300) return 2;
  return dot(y / 64, x, y) ? (dot((y - 40) / 60, x, y) ? 2 : 1) : 3;
});
// 2 bits, of colours that go with none of two's: rings
put('cool', 96, 96, 2, [0x000, 0x0C6, 0x0CF, 0xFFF], (x, y) => { const d = Math.hypot(x - 47.5, y - 47.5); return d > 47 ? 0 : 1 + (Math.floor(d / 6) % 3); });
// 4 bits: sixteen colours, a bar each, and what they are as greys under them
put('four', 160, 96, 4, Array.from({ length: 16 }, (_, i) => { const h = i / 2.5; return i === 0 ? 0 : i === 15 ? 0xFFF : rgb(Math.abs((h % 6) - 3) - 1, 2 - Math.abs((h % 6) - 2), 2 - Math.abs((h % 6) - 4)); }),
  (x, y) => (y < 72 ? Math.floor(x / 10) : y < 76 ? 0 : (Math.floor(x / 10) + (y >> 2)) & 15));
// 8 bits: the Mandelbrot set, in 240 colours
const BLUES = Array.from({ length: 240 }, (_, i) => { const t = i / 239; return i === 0 ? 0 : rgb(Math.sin(t * 9) * 0.5 + t * 0.6, t * t * 1.1, 0.35 + Math.sin(t * 5) * 0.65); });
const mandel = (w, h, cx, cy, size) => (x, y) => {
  const a = cx + (x - w / 2) / h * size, b = cy + (y - h / 2) / h * size;
  let u = 0, v = 0, n = 0;
  while (n < 120 && u * u + v * v < 16) { [u, v] = [u * u - v * v + a, 2 * u * v + b]; n++; }
  if (n === 120) return 0;
  return 1 + Math.floor(clamp((n + 1 - Math.log2(Math.log(Math.hypot(u, v)))) / 34) * 238);
};
put('eight', 160, 120, 8, BLUES, mandel(160, 120, -0.6, 0, 2.6));
put('full', 320, 240, 8, BLUES, mandel(320, 240, -0.743, 0.12, 0.09));
// 1 bit, as wide as the screen: too wide for 40 columns
put('wide', 640, 72, 1, [0x000, 0xFD4], (x, y) => [0, 1, 2, 3, 4].some(k => Math.abs(y - 36 - 30 * Math.sin(x / (22 + 9 * k) + k)) < 1.5 + k * 0.4) ? 1 : 0);
// What can't be shown: one cut short, one compressed, one bigger than the screen, one that's no picture
put('cut', 160, 96, 2, [0x000, 0xF00, 0x0F0, 0x00F], (x, y) => (x + y) >> 3 & 3, { cut: 1000 });
put('packed', 16, 16, 2, [0x000, 0xF00, 0x0F0, 0x00F], () => 1, { compressed: 1 });
put('huge', 16, 16, 1, [0x000, 0xFFF], () => 1, { w: 800, h: 600 });
fs.writeFileSync(path.join(__dirname, 'fake.bmx'), 'This is a text whose name ends in .bmx.\n');
