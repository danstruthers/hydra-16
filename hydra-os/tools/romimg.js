// romimg.js - HydraOS's paged ROM image: the base's (../base/tools/romimg.js: the module directory, the hardware test,
// the modules), with HydraOS's ROM disk after them (tools/romfs.js), so the build, the tests and the tools call it as
// they always have: build({ modules, init, hwtest, romfs: romfs.js's files }).
// HydraOS's init runs /lib/boot, which starts the console and the other drivers.  With another init (a test's), nothing
// would: the kernel starts them in that image (boot).
// The game's modules, modules/rom.txt's "game" lines, go in the game ROM chip (U36) in every image made here: game().
'use strict';
const path = require('path');
const romimg = require('../../base/tools/romimg.js');
const romfs = require('./romfs.js');

// The game's modules' names: rom.txt's "game" lines (the one place that says them)
function game() {
  const { readManifest } = require('../../base/build.js');
  return readManifest(path.join(__dirname, '..', 'modules', 'rom.txt')).game;
}

const STARTED = ['cons', 'snd', 'vid'];                       // (The drivers romfs/lib/boot starts)

module.exports = Object.assign({}, romimg, {
  build: opt => romimg.build(Object.assign({ romfsLib: romfs, game: game(), boot: opt.init === 'init' ? [] : STARTED }, opt)),
  plan: modules => romimg.plan(modules, game()),
  game,
});
