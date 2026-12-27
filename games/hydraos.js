// ****************************************************************************
// hydraos.js - what HydraOS builds and tests of this folder's: the one file of it HydraOS looks for (hydra-os/tools/
// addon.js, whose header says each of these).  Without this folder HydraOS is built and tested alone.
//
//   dq0 ... dq0w, themec, themegen, hmchar   the programs (each a folder with its .c and .s files: Dingus Quest Zero's
//                 tasks and its makers, dq0/; hmchar, the HarnMaster character generator)
//   dq0/bank      its bank programs; dq0/modules its library in the paged ROM; dq0/tools the build's steps, the checks
//                 and the soaks; dq0/tests its tests, and what the emulator watches in them
//   lib           HarnMaster's rules, for C, HyForth and hylang (harn)
//   rom.txt, romfs.txt, sdcard.txt   its lines of the paged ROM's, the ROM disk's and the SD card's lists
//   where.js      where this folder and HydraOS's are, for the tools here
'use strict';
const path = require('path');

const at = (...p) => path.join(__dirname, ...p);

module.exports = {
  programs: __dirname,
  banks: [at('dq0', 'bank')],
  modules: [at('dq0', 'modules')],
  clib: { lib: at('lib', 'c', 'lib'), include: at('lib', 'c', 'include'), samples: at('lib', 'c', 'samples') },
  ram: [at('dq0', 'tests', 'ram')],
  rom: at('rom.txt'), romfs: at('romfs.txt'), card: at('sdcard.txt'),
  // (Each read as it's asked for: the build needs none of the tests', and the tests' modules need HydraOS's)
  get build() { return require('./dq0/tools/task.js'); },
  get tests() { return require('./dq0/tests/tests.js'); },
  get runner() { return require('./dq0/tests/runner.js').runner; },
  get guards() { return require('./dq0/tests/lib/hubfacts.js'); },
  get tiers() { return require('./dq0/tests/tiers.js'); },
};
