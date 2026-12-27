// ****************************************************************************
// prompts.js - what HydraOS's prompts end with, for the emulator's typist (../../../base/sim/lib/acia.js: a wait for a
// prompt, '\u0101' in a test's input, \p in run.js --input's): HyForth's and hylang's "> ", rc's "% ", each also without
// its blank (a window painted again trims it), and hylang's " <", for more lines.
'use strict';
module.exports = ['> ', '>', '% ', '%', ' <'];
