#!/usr/bin/env node
// ****************************************************************************
// test.js - tinyos's tests, run by the base's runner (base/sim/test.js; its own tests have this one with them): the
// system booted in the emulator, lines typed at its prompt, and what it should say.
//
// Usage: node test.js [-v] [--board 1.8D|2.0A|both]     (after node build.js)
'use strict';
const fs = require('fs');
const path = require('path');
const { BASE } = require('./build.js');
const hydrafs = require(path.join(BASE, 'tools', 'hydrafs.js'));
const { imageCard } = require(path.join(BASE, 'tests', 'lib', 'cards.js'));

// Each line typed at the prompt ('ā' in a test's input), and what it says
const LINES = [
  ['ls', 'bin/\ndev/\nenv/\nproc/\nram/\nrom/\nsd/\n'],
  ['ls /bin', 'cat\nls\nput\nwc\ninit\n'],
  ['cat /rom/readme', 'tinyos: init, a driver of its own and four programs, on the Hydra-16\'s base.\n'],
  ['cat /dev/counter/count', '0\n'],
  ['put /dev/counter/ctl add 40', ''],
  ['  put  /dev/counter/ctl  add  2 ', ''],
  ['/sd/0/show /dev/counter/count', '42\n'],                   // (cat, on the card, by another name)
  ['put /sd/0/note a line kept', ''],
  ['cat /sd/0/note /rom/nothing', 'a line kept\ncat: /rom/nothing: not found\n'],
  ['wc /sd/0/note /rom/readme /rom/nothing', '      1       3      12 /sd/0/note\n      1      14      77 /rom/readme\n' +
    'wc: /rom/nothing: not found\n'],                           // (In C)
  ['nosuch', 'nosuch: not found\n'],
  ['', ''],
];

// An SD card with a program on it
function card() {
  const file = path.join(__dirname, 'obj', 'card.img');
  hydrafs.mkfs(file, 8, 'TINYOS', undefined, true);
  const v = new hydrafs.Volume(file);
  v.put('show', fs.readFileSync(path.join(__dirname, 'obj', 'cat.hyx')));
  v.close();
  return imageCard(0, file, 16384);
}

const tests = [
  {
    name: 'tinyos', area: 'tinyos',
    what: 'samples/tinyos, a small system on the base: its init (the console, the namespace, a shell), its driver, its ' +
      'programs from the ROM disk and a card, Ctrl-C',
    init: 'init', cycles: 60e6,
    image: () => fs.readFileSync(path.join(__dirname, 'bin', 'prom0.bin')),
    get machine() {
      return { prompts: ['$ '], sd: [card()],                  // (Then cat, its input ended by Ctrl-D; and by Ctrl-C)
        input: LINES.map(l => 'ā' + l[0] + '\r').join('') + 'ācat\rĀa line\r\x04ācat\rĀ\x03' };
    },
    expect: [...LINES.map(l => '$ ' + l[0] + '\n' + l[1] + '$ '),
      '$ cat\na line\na line\n$ ', '$ cat\ncat: interrupt\n$ '],
  },
];

module.exports = { tests };                                   // (First: the base's runner asks for them as it runs)
if (require.main === module) {
  const runner = require(path.join(BASE, 'sim', 'test.js'));
  runner.setup({ tests, base: false });                       // (base: false: not the base's own tests too)
  runner.main(process.argv.slice(2));
}
