// ****************************************************************************
// where.js - where the games' folder and HydraOS's are, for the games' own tools, make.js files and tests: OS, HydraOS's
// folder (hydra-os/: its tools, its SDK, its emulator's runner; what's built, the games' too, is in its obj/ and its
// images in its bin/); GAMES, this one; BASE, the base's (base/); TOP, the repository's.  Nothing else in games/ says
// where they are but a require.
'use strict';
const path = require('path');

const TOP = path.join(__dirname, '..');

module.exports = { TOP, GAMES: __dirname, OS: path.join(TOP, 'hydra-os'), BASE: path.join(TOP, 'base') };
