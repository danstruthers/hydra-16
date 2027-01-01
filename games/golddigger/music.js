// ****************************************************************************
// music.js - Gold Digger's scores (music/*.mml, text: hydra-os/pc/hysong.js's language, which the Hydra's play plays as
// they are) made the game's music.dat, for pack.js.  The game's player (gdmusic.fs: mus-step) does as little as can be
// each frame, so everything is worked out here: a tune is a run of steps, each the register pairs of a frame.
//   The file: a word for each tune (where its first step is, from the file's start): first the instruments (the
// registers every tune gives the same one value: sent once, as the game starts), then TUNES in their order; then the
// tunes.  A step is a byte W (1-255: so many frames after the step before), a byte N, and N register/value pairs for the
// YM2151 (/dev/snd).  W = 0 ends a tune: a word follows, where to go on (a step; 0: nowhere, the tune's over).
//   A tune begins with the rest of the registers it only ever gives one value (its levels), sent once, CHUNK pairs a
// frame; then its notes, and a loop goes back to those.  Only channels 0-3 (A-D): the others are the effects'.
'use strict';
const fs = require('fs');
const os = require('os');
const path = require('path');
const { execFileSync } = require('child_process');

const TUNES = [   // (in the order gdmusic.fs numbers them, from 1; loop: round and round)
  ['title', true], ['start', false], ['loop1', true], ['loop2', true], ['loop3', true], ['end', false], ['won', false],
];
const CHUNK = 16;                                            // The instruments' pairs a frame
const SIZE = 6880;                                           // The most the game has room for (gdmusic.fs: mus-size)
const HYSONG = path.join(__dirname, '../../hydra-os/pc/hysong.js');

// A score as its YM2151 writes: [frame, register, value] and its length in frames (hysong's ZSM read)
function writes(file) {
  const tmp = path.join(os.tmpdir(), 'gdmus' + process.pid + '.zsm');
  execFileSync(process.execPath, [HYSONG, file, tmp, '--quiet']);
  const b = fs.readFileSync(tmp), out = [];
  fs.unlinkSync(tmp);
  const bad = why => { throw new Error(path.basename(file) + ': ' + why); };
  if (b.readUInt16LE(12) !== 60) bad('#rate 60 wanted: a tick is a frame');
  if (b[9] & 0xF0 || b[10] || b[11]) bad('channels A to D only: the rest are the effects\'');
  let t = 0;
  for (let i = 16; i < b.length;) {
    const c = b[i++];
    if (c === 0x80) break;
    if (c > 0x80) t += c & 127;
    else for (let k = c & 63; k > 0; k--, i += 2) out.push([t, b[i], b[i + 1]]);
  }
  return { out: out.filter(([t1, r, v]) => !(r === 8 && v > 3 && v < 8)), len: t };   // (not its end's key off of 4-7)
}

// A tune's registers, each with its values
function values(out) {
  const vals = new Map();
  for (const [, r, v] of out) if (r !== 8) vals.set(r, (vals.get(r) || new Set()).add(v));
  return vals;
}
// The registers with one value, the same in every tune that has them: [register, value]
function common(tunes) {
  const all = new Map();
  for (const t of tunes) for (const [r, s] of values(t.out)) for (const v of s) all.set(r, (all.get(r) || new Set()).add(v));
  return [...all].filter(([, s]) => s.size === 1).map(([r, s]) => [r, [...s][0]]);
}

// A tune's bytes, for its place in the file (said: the registers the instruments have set)
function tune({ out, len }, loop, at, said) {
  const vals = values(out);
  const once = [...vals].filter(([r, s]) => s.size === 1 && !said.has(r)).map(([r, s]) => [r, [...s][0]]);
  // The notes: what's already so left out (from a start where nothing's known: a loop comes back to it)
  const now = new Map(), on = new Set([0, 1, 2, 3]), steps = new Map();
  for (const [t, r, v] of out) {
    if (r === 8) { const ch = v & 7; if (v > 7) on.add(ch); else if (!on.delete(ch)) continue; } else {
      if (vals.get(r).size === 1 || now.get(r) === v) continue;
      now.set(r, v);
    }
    if (loop && t === len) continue;                          // (a loop's end is its start: no key off of its own)
    if (!steps.has(t)) steps.set(t, []);
    steps.get(t).push(r, v);
  }
  const bytes = [], step = (w, p) => {
    for (; w > 255; w -= 255) bytes.push(255, 0);
    bytes.push(w, p.length / 2, ...p);
  };
  for (let i = 0; i < once.length; i += CHUNK) step(1, once.slice(i, i + CHUNK).flat());
  const back = at + bytes.length;
  let last = -1;
  for (const [t, p] of [...steps].sort((a, b) => a[0] - b[0])) { step(t - last, p); last = t; }
  if (loop) { if (len - 1 > last) step(len - 1 - last, []); bytes.push(0, back & 255, back >> 8); } else bytes.push(0, 0, 0);
  return { bytes, len };
}

// music.dat's bytes, from the folder of scores
function music(dir = path.join(__dirname, 'music')) {
  const head = [], body = [], sizes = [];
  const add = bytes => { const at = 2 * TUNES.length + 2 + body.length, b = bytes(at); head.push(at & 255, at >> 8); body.push(...b); sizes.push(b.length); };
  const tunes = TUNES.map(([name]) => writes(path.join(dir, name + '.mml'))), inst = common(tunes);
  add(() => { const b = []; for (let i = 0; i < inst.length; i += CHUNK) { const p = inst.slice(i, i + CHUNK); b.push(1, p.length, ...p.flat()); } return [...b, 0, 0, 0]; });
  tunes.forEach((t, i) => add(at => tune(t, TUNES[i][1], at, new Map(inst)).bytes));
  const b = Buffer.from([...head, ...body]);
  if (b.length > SIZE) throw new Error('music.dat: ' + b.length + ' bytes, and there\'s room for ' + SIZE);
  b.sizes = sizes; b.lens = tunes.map(t => t.len);
  return b;
}

module.exports = { music, tune, writes, TUNES };
if (require.main === module) {
  const b = music();
  console.log('the instruments', b.sizes[0], 'bytes');
  TUNES.forEach(([name, loop], i) => console.log(name.padEnd(8), String(b.sizes[i + 1]).padStart(5) + ' bytes', (b.lens[i] / 60).toFixed(1) + ' s' + (loop ? ', round and round' : '')));
  console.log('music.dat', b.length, 'bytes');
}
