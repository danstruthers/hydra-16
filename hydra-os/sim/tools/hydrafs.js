#!/usr/bin/env node
// hydrafs.js - HydraFS card images on the PC: it's base/tools/hydrafs.js since December 2026, and this runs it, for the
// scripts that have it here (and the tools that open another tree, new or old: nprof.js --tree ...).  Name the base's
// in anything new.
'use strict';
const tool = module.exports = require('../../../base/tools/hydrafs.js');
if (require.main === module) tool.cli(process.argv.slice(2));
