#!/usr/bin/env node
// ****************************************************************************
// build.js - builds tinyos, a whole small system on the Hydra-16's base (docs/09-programming/your-own-os.md walks
// through it): the base first, then this system's modules, its programs and its paged ROM, bin/prom0.bin, for the board's
// first paged ROM socket (U31).  The BIOS ROM is the base's own (base/bin's bios_*.bin).
//
// Usage: node build.js
// From Node: build(made) makes tinyos on a base built already (made: what base/build.js's build() gives), as the
// base's own build does.
'use strict';
const fs = require('fs');
const path = require('path');

const BASE = path.join(__dirname, '..', '..');                 // Where the base is: the one line a copy elsewhere changes
const base = require(path.join(BASE, 'build.js'));
const romimg = require(path.join(BASE, 'tools', 'romimg.js'));
const at = (...p) => path.join(__dirname, ...p);

// Its modules' folders (rom.txt's others are the base's), and its programs (programs/NAME: wc in C), in the ROM disk's
// /bin
const OWN = { init: at('init'), counter: path.join(BASE, 'samples', 'counter') };
const PROGRAMS = ['ls', 'cat', 'put', 'wc'];
const README = 'tinyos: init, a driver of its own and four programs, on the Hydra-16\'s base.\n';

function build(made) {
  // Its modules, with the base's: put together in as few of the ROM's banks as they need
  const { init, modules: names } = base.readManifest(at('rom.txt')), modules = Object.assign({}, made.modules);
  for (const n of Object.keys(OWN)) modules[n] = base.buildModule(OWN[n], at('obj'), []);
  base.pack(modules, names, n => OWN[n] ? { dir: OWN[n], objdir: at('obj') } :
    { dir: path.join(BASE, 'modules', n), objdir: path.join(BASE, 'obj', 'modules') }, at('obj'));

  // The ROM disk's files: the programs, and a text
  const files = PROGRAMS.map(n => (
    { path: '/bin/' + n, src: 'programs/' + n, data: base.program(at('programs', n), at('obj')) }));
  files.push({ path: '/readme', src: 'build.js', data: Buffer.from(README) });

  // The paged ROM: the modules, the hardware test, the ROM disk
  const rom = romimg.build({
    modules: names.map(n => ({ file: n, data: modules[n] })), init, hwtest: base.hwtest(), romfs: files,
  });
  if (rom.chips > 1) throw new Error('tinyos: ' + rom.chips + ' chips of paged ROM: write a file for each');
  fs.mkdirSync(at('bin'), { recursive: true });
  fs.writeFileSync(at('bin', 'prom0.bin'), rom.image);
  return rom;
}

module.exports = { build, BASE };                             // (First: the base's build may ask for it as it runs)
if (require.main === module) {
  try {
    const c = base.useCache(path.join(BASE, 'obj', 'cache'));
    const rom = build(base.buildBoth({ quiet: true }));
    base.cacheDone(c);
    console.log('tinyos: ' + rom.banks + ' banks of 16K in ' + path.relative(process.cwd(), at('bin', 'prom0.bin')) +
      ' (U31); the BIOS ROM is the base\'s');
  } catch (e) { console.error('build: ' + e.message); process.exit(1); }
}
