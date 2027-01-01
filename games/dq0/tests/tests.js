// ****************************************************************************
// tests.js - the games' tests, in order: the index of the suites (suites/: hmchar's, then Dingus Quest Zero's by
// subject; then Gold Digger's, ../../golddigger/tests), their helpers in lib/ (dq0.js; and HydraOS's, hydra-os/tests/lib/common.js).  They run with HydraOS's, after its
// own (hydra-os/tools/addon.js: tests; hydra-os/tests/tests.js says what an entry has): node sim/test.js dq0cmd, from hydra-os/.
//   files     each suite's path from the repository's top -> the tests it makes
//   helpers   the modules whose helpers they use (the selector's, base/sim/select.js)
//   areas     areas.js: the tests a change can affect
'use strict';

const SUITES = ['hmchar', 'map', 'parser', 'gear', 'fight', 'denizens', 'senses', 'body', 'time', 'save', 'theme', 'screen', 'guards', 'rom',
  'scene', 'parity'];
const files = {};
for (const n of SUITES) files['games/dq0/tests/suites/' + n + '.js'] = require('./suites/' + n + '.js').tests;
files['games/golddigger/tests/golddigger.js'] = require('../../golddigger/tests/golddigger.js').tests;   // (Gold Digger's, in HyForth)
files['games/golddigger/tests/hylang.js'] = require('../../golddigger/tests/hylang.js').tests;   // (... and in hylang)

module.exports = { files, helpers: ['games/dq0/tests/lib/dq0.js', 'games/golddigger/tests/beside.js'], tests: Object.values(files).flat(), areas: require('./areas.js') };
