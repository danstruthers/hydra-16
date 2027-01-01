// ****************************************************************************
// image.js - Gold Digger's quick starts made by the build: gd.img, the game as HyForth keeps it once it's loaded (lib
// image's save-image; HyForth reads it back in a second or two, where the source takes ten or more).  The game's own
// start makes it when there's none that's good (golddigger, gdstart.fs); here that start is run in the emulator, on the
// system and the card as built, and the file it leaves is taken for the card: hydra-os/obj/games/golddigger/gd.img,
// which games/sdcard.txt names (dq0/tools/task.js's card calls make).  IMAGES has each script with an image of its own.
//   The stream in it is packed again by base/tools/pack.js, which packs tighter than the Hydra does (less to read).
//   The same each time, byte for byte: the files' stamps on the card are the build's (hydra-os/tools/sdcard.js), and
// nothing of the machine's time goes in it.  It's only made when what it's made of has changed: HyForth and its
// libraries, the game's files as packed, the tools here (obj/games/golddigger.key: their hash).  Till then, and while the
// system's being built, an empty file is there (start), which the game refuses: never an old one.
'use strict';
const fs = require('fs');
const path = require('path');
const crypto = require('crypto');

const hylang = require('./hylang/nat.js');                 // (The same game in hylang: its compiled code, made after these)
const IMAGES = [{ script: 'golddigger', image: 'gd.img' }, { script: 'gdedit', image: 'gdedit.img' }];   // (A script in games/ on the card; its gd-image: gdstart.fs)
const CYCLES = 400e6;                                      // (Loaded and saved: some 90M)
const at = (kit, ...p) => kit.at('obj', 'games', ...p);
const repo = (...p) => path.join(__dirname, '..', '..', ...p);

// No images yet: before the card's first made
const start = kit => { for (const i of IMAGES) fs.writeFileSync(at(kit, 'golddigger', i.image), ''); hylang.start(kit); };

// An image's text (its first two lines), and its stream packed again
function repacked(img) {
  const { pack, unpack } = require('../../base/tools/pack.js');
  const text = img.indexOf(10, img.indexOf(10) + 1) + 1;
  return Buffer.concat([img.subarray(0, text), pack(unpack(img.subarray(text)))]);
}

// A script started (machine: boot's bios, prom, acia) with the card's image as its card, kept in memory: what it saved
function run({ script, image: name }, machine, image) {
  const { boot } = require('../../hydra-os/sim/run.js'), { Volume, setNow } = require('../../base/tools/hydrafs.js');
  const { imageCard } = require('../../base/tests/lib/cards.js');
  const sd = imageCard(0, image, fs.statSync(image).size / 512);
  const m = boot(Object.assign({ board: '1.8D', seed: 1, marks: [], log() {}, sd: [sd],
    input: '\u0100'.repeat(8) + '\r\u0101' + '/sd/0/games/' + script + '\r\u0101echo made\r' }, machine));
  while (!/\nmade\r?\n/.test(m.out) && !m.cpu.halted && m.cpu.cyc < CYCLES) m.run(m.cpu.cyc + 1e6);
  const v = new Volume(sd, { readOnly: true }), e = v.tryWalk('games/lib/golddigger/' + name), img = e && v.read(e);
  if (!img || img.toString('latin1', 0, 2) !== '#!')
    throw new Error(script + ': no quick start made (games/golddigger/image.js); its output: ' + JSON.stringify(m.out.slice(-400)));
  return Buffer.from(img);
}

// The quick starts made (or kept, if they're of the same things).  image: the card's image, with no gd.img of any use
function make(kit, machine, image, say = () => {}) {
  const dir = at(kit, 'golddigger'), keep = i => at(kit, i.script + '.img'), keyFile = at(kit, 'golddigger.key');
  const files = [kit.at('obj', 'modules', 'forth.bin'), kit.at('romfs', 'lib', 'forth', 'startup.fs'),
    ...fs.readdirSync(dir).filter(f => !IMAGES.some(i => i.image === f) && !/\.(hl|nat)$|-hl$/.test(f)).sort().map(f => path.join(dir, f)), __filename, repo('base', 'tools', 'pack.js')];
  const h = crypto.createHash('sha256');
  for (const f of files) { const b = fs.readFileSync(f); h.update(path.basename(f) + ' ' + b.length + '\n').update(b); }
  const key = h.digest('hex');
  if (!IMAGES.every(i => fs.existsSync(keep(i))) || !fs.existsSync(keyFile) || fs.readFileSync(keyFile, 'latin1') !== key) {
    for (const i of IMAGES) fs.writeFileSync(keep(i), repacked(run(i, machine, image)));
    fs.writeFileSync(keyFile, key);
  }
  for (const i of IMAGES) {
    fs.copyFileSync(keep(i), path.join(dir, i.image));
    say('Gold Digger\'s quick start (' + i.image + '): ' + fs.statSync(keep(i)).size + ' bytes');
  }
  hylang.make(kit, machine, image, say);
}

module.exports = { start, make, IMAGES };
