// ****************************************************************************
// nat.js - Gold Digger in hylang's compiled code, made by the build: game.nat, its native functions as the Hydra's compiler makes them (hylang's
// native-load takes them while the .hl files are as they were; without them, the game's first start compiles for most of a minute).  The command
// native is run here in the emulator, on the system and the card as built, as game.hl's native-load would run it; what it saves is taken for
// the card: hydra-os/obj/games/golddigger/game.nat, which games/sdcard.txt names (../image.js's make calls make).
//   What's saved is then said in less (repacked), as the card's driver reads a byte in 200 cycles and hylang reads a letter in 1200: a bank's
// bytes in a few long pieces, and names only for the buffers that the game's ordinary hylang uses.
//   The same each time, byte for byte; and made only when what it's made of has changed (obj/games/golddigger-hl.key: their hash).  Till then, and
// while the system's being built, an empty file is there (start), which hylang takes for no code at all.
'use strict';
const fs = require('fs'), path = require('path'), crypto = require('crypto');

const PLAIN = ['game.hl', 'title.hl', 'mine.hl', 'scores.hl'];        // (Ordinary hylang; the rest are native functions)
const HOME = 'games/lib/golddigger/';                      // (On the card; the .hl and .nat files in hl there)
const CYCLES = 400e6;                                      // (Compiled: some 170M)
const at = (kit, ...p) => kit.at('obj', 'games', ...p);

// What game.hl loads: { files: ['hl/rules.hl', ...], saved: 'hl/game.nat' }
function load(text = fs.readFileSync(path.join(__dirname, 'game.hl'), 'latin1')) {
  const m = /^ *\(native-load \{([^}]*)\}\s*"([^"]+)"/m.exec(text);
  if (!m) throw new Error('games/golddigger/hylang/game.hl: no (native-load {files} saved) in it');
  return { files: [...m[1].matchAll(/"([^"]+)"/g)].map(x => x[1]), saved: m[2] };
}
const SAVED = path.basename(load().saved);

// ---- A saved file (docs/design/plans/NATIVE.md, "The saved file"): a head of 12 bytes, the sources, then the texts of hylang, each after its length,
// with the bytes that one reads after it; a length of 0 ends them
const HEAD = 12;
function crc16(b) {
  let c = 0xFFFF;
  for (const x of b) { c ^= x << 8; for (let k = 0; k < 8; k++) c = (c & 0x8000 ? c << 1 ^ 0x1021 : c << 1) & 0xFFFF; }
  return c;
}
// OUT: { from: where its texts begin, lines: [[a line of hylang, the bytes it reads or undefined] ...] }
function parts(b) {
  let i = HEAD + 1;
  for (let n = b[i++]; n; n--) i = b.indexOf(0, i + 8) + 1;      // (A source: its time, its length, its name)
  const from = i, lines = [];
  for (let n; (n = b.readUInt16LE(i)); ) {
    const text = b.toString('latin1', i + 2, i + 2 + n).split('\n').filter(l => l);
    i += 2 + n;
    const reads = /^\(native\.(?:piece \d+ \d+|state) (\d+)\)$/.exec(text[text.length - 1]);
    for (const l of text) lines.push([l, reads && l === text[text.length - 1] ? b.subarray(i, i += +reads[1]) : undefined]);
  }
  return { from, lines };
}
// The same functions in fewer and longer pieces.  named: the buffers ordinary hylang uses.  What's left out: the other buffers' names,
// and what the compiler would want to add more functions to these at the prompt (native.state).  What's put in: DOT, before each bank
const DOT = '(part-done)';                                 // (game.hl's: how far the loading is)
const BANK = 8192, GAP = 40, LONG = 1000;                  // (GAP: as many bytes not set are written as 0, to go on with a piece; LONG: a text's letters)
function repacked(b, named) {
  const { from, lines } = parts(b), banks = [], rest = [], out = [];
  const bank = k => banks[k] || (banks[k] = { bytes: Buffer.alloc(BANK), set: new Uint8Array(BANK) });   // (set: 1 a byte of a piece, 2 of a long fill)
  let begin = '';
  for (const [l, data] of lines) {
    const word = l.slice(1).split(/[ ()]/)[0], n = (l.match(/ (-?\d+)/g) || []).map(Number);
    if (word === 'native.piece') { bank(n[0]).bytes.set(data, n[1]); bank(n[0]).set.fill(1, n[1], n[1] + n[2]); }
    else if (word === 'native.fill') { bank(n[0]).bytes.fill(n[3], n[1], n[1] + n[2]); bank(n[0]).set.fill(n[2] > 99 ? 2 : 1, n[1], n[1] + n[2]); }
    else if (word === 'native.begin') begin = l;
    else if (word === 'native.state') continue;
    else if (word !== 'native.buf' || named.includes(/\{(\S+)\}/.exec(l)[1])) rest.push(l);
  }
  const say = (text, data) => {
    const t = Buffer.from(text + '\n', 'latin1'), n = Buffer.alloc(2);
    n.writeUInt16LE(t.length);
    out.push(n, t, data || Buffer.alloc(0));
  };
  let text = begin;
  banks.forEach(({ bytes, set }, k) => {
    text += (text ? '\n' : '') + DOT;
    for (let i = 0, end; i < BANK; i = end) {
      end = i + 1;
      if (!set[i]) continue;
      if (set[i] === 2) {
        while (set[end] === 2 && bytes[end] === bytes[i]) end++;
        text += `\n(native.fill ${k} ${i} ${end - i} ${bytes[i]})`;
        continue;
      }
      for (let j = end; j < BANK && j - end <= GAP && set[j] !== 2; j++) if (set[j]) end = j + 1;
      say(text + `\n(native.piece ${k} ${i} ${end - i})`, bytes.subarray(i, end));
      text = '';
    }
  });
  for (const l of rest) { if (text.length + l.length > LONG) { say(text); text = ''; } text += (text ? '\n' : '') + l; }
  if (text) say(text);
  const body = Buffer.concat([b.subarray(HEAD, from), ...out, Buffer.alloc(2)]), head = Buffer.from(b.subarray(0, HEAD));
  head.writeUInt32LE(body.length, 6);                      // (The head's length and sum are of what's after it)
  head.writeUInt16LE(crc16(body), 10);
  return Buffer.concat([head, body]);
}

// The names of the buffers that the ordinary files use
function used(raw) {
  const words = new Set(PLAIN.flatMap(f => fs.readFileSync(path.join(__dirname, f), 'latin1').replace(/;.*$|"[^"]*"/gm, '').split(/[\s(){}"]+/)));
  return parts(raw).lines.flatMap(([l]) => { const m = /^\(native\.buf \{(\S+)\}/.exec(l); return m && words.has(m[1]) ? [m[1]] : []; });
}

// Compiled: the saved file as the Hydra writes it.  machine: boot's bios, prom, acia; sd: a card (or its image's path) with the files on it
function compile(machine, sd) {
  const { boot } = require('../../../hydra-os/sim/run.js'), { Volume } = require('../../../base/tools/hydrafs.js');
  const { imageCard } = require('../../../base/tests/lib/cards.js');
  const card = typeof sd === 'string' ? imageCard(0, sd, fs.statSync(sd).size / 512) : sd, { files, saved } = load();
  const lines = ['rc', 'cd /sd/0/' + HOME, 'a=(' + files.slice(0, 5).join(' ') + ')', 'b=(' + files.slice(5).join(' ') + ')',   // (A line typed is 127 letters at most)
    `native -o ${saved} $a $b`, 'echo made'];
  const m = boot(Object.assign({ board: '1.8D', seed: 1, marks: [], log() {}, sd: [card],
    input: '\u0100'.repeat(8) + '\r' + lines.map(l => '\u0101' + l + '\r').join('') }, machine));
  while (!/\nmade\r?\n/.test(m.out) && !m.cpu.halted && m.cpu.cyc < CYCLES) m.run(m.cpu.cyc + 1e6);
  const v = new Volume(card, { readOnly: true }), e = v.tryWalk(HOME + saved), b = e && Buffer.from(v.read(e));
  if (!b || b.toString('latin1', 0, 3) !== 'NVF')
    throw new Error(saved + ': not made (games/golddigger/hylang/nat.js); the output: ' + JSON.stringify(m.out.slice(-500)));
  return b;
}
const packed = (b, more = []) => repacked(b, [...used(b), ...more]);   // (more: names the tests want too)

// ---- The build's: none yet, before the card's first made; then made, or kept, if they're of the same things.  image: the card's image
const start = kit => fs.writeFileSync(at(kit, 'golddigger', SAVED), '');
function make(kit, machine, image, say = () => {}) {
  const dir = at(kit, 'golddigger'), keep = at(kit, 'golddigger-' + SAVED), whole = at(kit, 'golddigger-hl.whole'), keyFile = at(kit, 'golddigger-hl.key');
  const files = [kit.at('obj', 'modules', 'native.bin'), ...fs.readdirSync(dir).filter(f => f.endsWith('.hl')).sort().map(f => path.join(dir, f)), __filename];
  const h = crypto.createHash('sha256');
  for (const f of files) { const b = fs.readFileSync(f); h.update(path.basename(f) + ' ' + b.length + '\n').update(b); }
  const key = h.digest('hex');
  if (!fs.existsSync(keep) || !fs.existsSync(whole) || !fs.existsSync(keyFile) || fs.readFileSync(keyFile, 'latin1') !== key) {
    fs.writeFileSync(whole, compile(machine, image));       // (As the Hydra saved it: for the tests)
    fs.writeFileSync(keep, packed(fs.readFileSync(whole)));
    fs.writeFileSync(keyFile, key);
  }
  fs.copyFileSync(keep, path.join(dir, SAVED));
  say('Gold Digger in hylang, compiled (' + SAVED + '): ' + fs.statSync(keep).size + ' bytes');
}

module.exports = { PLAIN, HOME, SAVED, load, parts, repacked, used, compile, packed, start, make };
