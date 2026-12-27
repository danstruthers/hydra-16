// ****************************************************************************
// files.js - the kernel's files, the disk's and the drivers' tests.  (../tests.js takes them in after its own; what an entry has is told there)
'use strict';

module.exports = {
  tests: [
    {
      name: 'simsize', what: 'the emulator\'s console (sim/run.js -i) tells the Hydra how big its terminal is: the report, typed as one string',
      init: 't_rc', cycles: 20e6, machine: { input: 'ā' },
      // (As run.js's tellSize types it; then a line at the prompt)
      start(m) { m.acia.type('\x1b[8;50;100t'); m.acia.type('ācat /dev/consctl\r'); },
      expect: ['\nsize 100 50\n'],
    },
  ],
};
