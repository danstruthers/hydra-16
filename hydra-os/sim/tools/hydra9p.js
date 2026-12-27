#!/usr/bin/env node
// hydra9p.js - the 9P client for the command line: it's hydra-os/pc/hydra9p.js since December 2026, and this runs it, for what names it here
// (books given out, scripts).  Name that one in anything new.
'use strict';
const tool = module.exports = require('../../pc/hydra9p.js');
if (require.main === module) tool.main(process.argv);
