// romimg.js - HydraOS's paged ROM image: the base's (../base/tools/romimg.js: the module directory, the hardware test,
// the modules), with HydraOS's ROM disk after them (tools/romfs.js), so the build, the tests and the tools call it as
// they always have: build({ modules, init, hwtest, bios, romfs: romfs.js's files }).
// HydraOS's init runs /lib/boot, which starts the console and the other drivers.  With another init (a test's), nothing
// would: the kernel starts them in that image (boot).
'use strict';
const romimg = require('../../base/tools/romimg.js');
const romfs = require('./romfs.js');

const STARTED = ['cons', 'snd', 'vid'];                       // (The drivers romfs/lib/boot starts)

module.exports = Object.assign({}, romimg, { build: opt => romimg.build(Object.assign({ romfsLib: romfs,
  boot: opt.init === 'init' ? [] : STARTED }, opt)) });
