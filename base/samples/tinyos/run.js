#!/usr/bin/env node
// ****************************************************************************
// run.js - tinyos in the emulator: the base's run.js, whose options it takes, with this system's paged ROM and prompt.
//
// Usage: node run.js -i                              its console here, live (Ctrl-A x quits)
//        node run.js --input "\pls /dev\r"           a line typed at its prompt (\p), and a report
'use strict';
const fs = require('fs');
const path = require('path');
const { BASE } = require('./build.js');

const prom = path.join(__dirname, 'bin', 'prom0.bin');
if (!fs.existsSync(prom)) { console.error('no bin/prom0.bin: node build.js first'); process.exit(1); }
require(path.join(BASE, 'sim', 'run.js')).main(['--prom', prom, ...process.argv.slice(2)], { prompts: ['$ '] });
