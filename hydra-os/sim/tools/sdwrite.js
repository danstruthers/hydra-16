#!/usr/bin/env node
// sdwrite.js - an SD card image onto a card in the PC's reader: it's base/tools/sdwrite.js since December 2026, and
// this runs it, for the scripts that have it here.  Name the base's in anything new.
'use strict';
const tool = module.exports = require('../../../base/tools/sdwrite.js');
if (require.main === module) tool.cli(process.argv.slice(2));
