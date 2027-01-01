// ****************************************************************************
// addon.js - what's built with HydraOS from a folder beside it that isn't its own: the games (../games), if they're
// there.  This is the one place HydraOS looks for them: ../games/hydraos.js says what the folder has (its programs, the
// lists of its files, its modules, its tests ...), and everything here, in the build, the tests and the emulator's
// tools asks this for it.  With no such folder (a copy of base/ and hydra-os/ alone) each list is empty and each step
// none, and HydraOS is built and tested without them.  HydraOS never depends on what's there: nothing of its own
// names a file, a program or a test of an add-on's.
//
// What an add-on's hydraos.js exports (each may be left out):
//   programs          a folder whose folders with a .c or a .s in them are RAM programs, built into obj/games/NAME.hyx
//                     (build.js's gamesMade: their make.js files too)
//   banks             [folders] of bank programs' folders, into obj/bank/NAME.bp
//   modules           [folders] of library modules' folders, into obj/modules/NAME.bin
//   clib              { lib, include, samples }: folders of more of the C library's sources (in hydra.lib, with
//                     sdk/c/lib's), its headers, and the C samples'
//   ram               [folders] of test RAM programs' folders, into obj/tests/NAME.hyx
//   rom, romfs, card  its list files, each as HydraOS's own is (modules/rom.txt, romfs/romfs.txt, sdcard/sdcard.txt):
//                     its modules in the paged ROM ("game NAME" lines: in the game ROM chip, U36), its files on the
//                     ROM disk and on the SD card's image; put after HydraOS's
//   build             the build's steps of its own (kit: build.js's functions they use):
//                       generate(kit, say)            what's made before anything is compiled
//                       task(kit, dir, objdir, args)  a program of its with a link of its own (dir/NAME.cfg): OUT: {
//                                                     objs, cfg: the link's config, again(out): ld65's more arguments
//                                                     to link it once more with, or null }
//                       modules(kit)                  what its programs' links made for the paged ROM: { NAME: image }
//                       card(kit, machine, image, say)  what its card's list names that only the built system can make,
//                                                     run on it in the emulator (machine: boot's bios, prom, acia;
//                                                     image: the card's image, without it): the card's image is made
//                                                     again after
//                       room(kit, names)              its programs' room: { text: said, faults: [each fails the build] }
//   tests             { files: { path from the repository's top: its tests }, helpers: [paths], areas: tests/areas.js's:
//                     { rules, areas: [every one of its own], near, areasOf(t), cases, lines, check(tests, of) } }
//   runner            (o) => what sim/test.js does with its tests, or null for each: { instruments(t), judged(t, m),
//                     summary(list), restrict(list, opt), trend(t, what, value), scenes(...) }; o: { tests, image,
//                     bios(), built() }
//   guards            the emulator's guards' facts of its programs (sim/lib/guards.js: { its(name), header(), partOf(dir) })
//   tiers             sim/tiers.js's: { env, steps(tier, { suite, node, soak, ref }) }
//
// Here: addon (its exports, or {}); folder (it, or null); programs() [{ name, dir }]; manifest() rom.txt's list with
// its (base/build.js's readManifest's form); romDisk() and card() the files' lists with its (../base/tools/romfs.js's
// manifest's form); romBin() the ROM disk's bin's names.
'use strict';
const fs = require('fs');
const path = require('path');

const ROOT = path.join(__dirname, '..'), FOLDER = path.join(ROOT, '..', 'games'), FILE = path.join(FOLDER, 'hydraos.js');
const addon = fs.existsSync(FILE) ? require(FILE) : {};

const programs = () => (addon.programs ? fs.readdirSync(addon.programs, { withFileTypes: true }) : []).filter(d => d.isDirectory())
  .map(d => ({ name: d.name, dir: path.join(addon.programs, d.name) })).filter(p => fs.readdirSync(p.dir).some(f => /\.[cs]$/.test(f)));

function manifest() {
  const { readManifest } = require('../../base/build.js');
  const m = readManifest(path.join(ROOT, 'modules', 'rom.txt')), more = addon.rom ? readManifest(addon.rom) : { modules: [], game: [] };
  return { init: m.init, modules: [...m.modules, ...more.modules], game: [...m.game, ...more.game] };
}

// Two lists of files (romfs.js's manifests), a path in both a fault
function files(own, more) {
  const { manifest } = require('../../base/tools/romfs.js'), list = manifest(own), has = new Set(list.map(f => f.path));
  for (const f of more ? manifest(more) : []) {
    if (has.has(f.path)) throw new Error(more + ': ' + f.path + ' is in ' + own + ' too');
    list.push(f);
  }
  return list;
}
const ROMFS = path.join(ROOT, 'romfs', 'romfs.txt');
const romDisk = () => files(ROMFS, addon.romfs);
const card = (root = ROOT) => files(path.join(root, 'sdcard', 'sdcard.txt'), addon.card);
const ownCard = (root = ROOT) => files(path.join(root, 'sdcard', 'sdcard.txt'));   // (HydraOS's alone: a class's card, tools/sdcard.js)

const romBin = () => [ROMFS, addon.romfs].filter(Boolean).flatMap(f => fs.readFileSync(f, 'latin1').split(/\r?\n/))
  .filter(l => /^bin\//.test(l)).map(l => l.split(/\s+/)[0].slice(4)).sort();

module.exports = { addon, folder: addon.programs ? FOLDER : null, programs, manifest, romDisk, card, ownCard, romBin };
