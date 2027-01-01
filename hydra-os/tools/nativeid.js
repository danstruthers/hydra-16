#!/usr/bin/env node
// ****************************************************************************
// nativeid.js - the number of hylang's compiler of native functions (modules/native) patched into its image: a CRC of
// it, which it writes in each file it saves and looks for in one it's given.  So a file that another compiler made
// (one before this, or one after) is never loaded: it's compiled again.
//
//   Use:   const nativeid = require('./tools/nativeid.js');
//          const id = nativeid.build({ root, modules });      // (build.js: before the paged ROM is made)
// ****************************************************************************
const fs = require('fs');
const path = require('path');
const { crc16, readLabels } = require('./hysnap.js');

const WINDOW = 0xA000, BANK = 0x4000;

// Patched in (modules.native and obj/modules/native.bin).  opt: { root, modules }.  OUT: the number
function build({ root, modules }) {
  const at = (...p) => path.join(root, 'obj', 'modules', ...p);
  const bin = modules.native, place = readLabels(at('native', 'native.lbl')).native_id - WINDOW;
  if (!(place >= 0 && place + 2 <= BANK)) throw new Error('native: native_id isn\'t in its first bank');
  bin.writeUInt16LE(0, place);
  const id = crc16(bin) || 1;
  bin.writeUInt16LE(id, place);
  fs.writeFileSync(at('native.bin'), bin);
  return id;
}

module.exports = { build };
