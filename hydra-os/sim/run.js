#!/usr/bin/env node
// ****************************************************************************
// run.js - HydraOS in the emulator: the base's run.js (../../base/sim/run.js: the board, its options, the monitor;
// the top of it lists them all) with this folder's images (bin/: node build.js), its modules' labels (obj/), /pc
// (--pc-dir: the PC tool's part, sim/lib/pchost.js), and its SD card (bin/sdcard.img: the samples, songs and benchmarks, in SD
// device 0 unless --sd or --no-sd says otherwise; its writes kept in memory).
//
// Usage: node sim/run.js [options]      (as the base's: -i, --vera, --sound, --pc-dir DIR, --trace-calls, --break ...)
// From Node: boot(opt) gives the machine, HydraOS's images booted; labels() the kernel's labels; state(m), report(m).
'use strict';
const path = require('path');
const run = require('../../base/sim/run.js');
const { createPcHost } = require('./lib/pchost.js');
const prompts = require('./lib/prompts.js');

const ROOT = path.join(__dirname, '..');

module.exports = Object.assign({}, run, { boot: (opt = {}) => run.boot(Object.assign({ root: ROOT, prompts }, opt)), ROOT });

if (require.main === module) run.main(process.argv.slice(2), { root: ROOT, createPcHost, prompts, card: path.join(ROOT, 'bin', 'sdcard.img') });
