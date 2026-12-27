// ****************************************************************************
// hubfacts.js - what the emulator's guards (hydra-os/sim/lib/guards.js) need of the game's hub, to know a store or a load that
// names its header made with another bank in the window.  (hydra-os/tools/addon.js: guards)
//   its(name)     is the program one whose code is looked through for them: a dq0 task, the hub's numbers made
//   header()      { size: the header's bytes, magic, banks, fields: name -> [from, to), fieldAt(offset): the names there,
//                 asm: assembly's names of the offsets (obj/gen/dq0hub_*.inc) -> their fields, texts: the games' .h files' }
//   partOf(dir)   segment -> its swapped part's number (parts.js's names), of the program built in dir
'use strict';
const fs = require('fs');
const path = require('path');
const { OS, GAMES } = require('../../../where.js');

const GEN = path.join(OS, 'obj', 'gen');

function header() {
  const H = require('../../hubgen.js').load();
  const asm = new Map();                                      // (Assembly's names of the header's offsets: name -> field)
  for (const f of fs.existsSync(GEN) ? fs.readdirSync(GEN).filter(n => /^dq0hub_.*\.inc$/.test(n)) : [])
    for (const [, n, p] of fs.readFileSync(path.join(GEN, f), 'latin1').matchAll(/^(\w+)\s*=.*;\s*\(hub\.(\w+)/gm)) asm.set(n, p);
  // The header's fields (struct hub's own, its anonymous members' too): name -> [from, to)
  const fields = new Map();
  for (const [n, f] of Object.entries(H.S.hub.f)) if (!n.includes('.')) fields.set(n, [f[0], f[0] + f[1]]);
  const texts = [];                                           // (Every program's .h)
  for (const d of fs.readdirSync(GAMES, { withFileTypes: true }).filter(d => d.isDirectory()))
    for (const f of fs.readdirSync(path.join(GAMES, d.name)).filter(n => n.endsWith('.h'))) texts.push(fs.readFileSync(path.join(GAMES, d.name, f), 'latin1'));
  const fieldAt = off => [...fields].filter(([n, [s, e]]) => off >= s && off < e && !/^_/.test(n)).map(([n]) => n).join(', ') || 'no field';
  return { size: H.size('hub'), magic: H.C.HUB_MAGIC, banks: H.C.HUB_BANKS, asm, fields, fieldAt, texts };
}

module.exports = {
  its: name => /^dq0/.test(name) && fs.existsSync(path.join(GEN, 'dq0hub.json')),
  header,
  partOf: dir => require('../../parts.js').names(dir).of,
};
