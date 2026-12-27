// ****************************************************************************
// rom.js - the game's modules in the paged ROM: their own chip (U36), and the system's three without them (tools/task.js's
// modules, games/rom.txt, base/tools/romimg.js).  (../tests.js, the index: the suites in their order)
'use strict';
const fs = require('fs');
const path = require('path');
const { OS, GAMES } = require('../../../where.js');

module.exports = {
  tests: [
    {
      name: 'promgamefree', what: "prom0 names no game module (the user's, 2026-12-21): the module directory in bank 0 the system's " +
        "modules alone, U36's own list (romimg.js's GD_*, at $DF00 of bank $60) the game's, as games/dq0/dq0lib.inc reads it; and " +
        "the system's chips (prom0, prom1, prom2) the same bytes with a game module more (a copy of dq0lib named dq0xtra), one grown " +
        "into another bank (dq0wrom of two) or the first grown over the list's page (dq0lib, so the game's modules start at $61)",
      init: 'init', cycles: 3e6, expect: ['POST ok'],
      check() {
        const romimg = require('../../../../hydra-os/tools/romimg.js'), { hwtest } = require('../../../../hydra-os/build.js');
        const images = require('../../../../base/tools/images.js'), addons = require('../../../../hydra-os/tools/addon.js');
        const m = addons.manifest(), game = romimg.game(), out = [];
        const bin = n => fs.readFileSync(path.join(OS, 'obj', 'modules', n + '.bin'));
        const opt = { init: m.init, hwtest: hwtest(), bios: images.bios(OS, images.built(OS)), romfs: addons.romDisk() };
        const make = (mods, g) => romimg.build(Object.assign({ modules: mods, game: g }, opt));
        const mods = m.modules.map(n => ({ file: n, data: bin(n) }));
        const grown = (data, length, banks) => {           // (A module's image of so many banks, its last so long)
          const d = Buffer.alloc((banks - 1) * 0x4000 + length, 0xEA);
          data.copy(d, 0, 0, Math.min(data.length, d.length));
          d.writeUInt16LE(length, 10); d[33] = banks;
          return d;
        };
        const was = make(mods, game), sys = was.image.subarray(0, was.sysChips * romimg.CHIP);
        const dir = [];                                   // (The directory's names: bank 0's, as the kernel reads it)
        for (let e = 0; e < romimg.read(was.image, 0, 0xA205); e++) {
          let n = '';
          for (let i = 4; i < 15 && romimg.read(was.image, 0, 0xA208 + e * 16 + i); i++) n += String.fromCharCode(romimg.read(was.image, 0, 0xA208 + e * 16 + i));
          dir.push(n);
        }
        if (dir.some(n => game.includes(n))) out.push('the module directory names a game module: ' + dir.filter(n => game.includes(n)).join(', '));
        const said = (romimg.gameList(was.image) || []).map(e => e.name + '@' + e.bank.toString(16) + '+' + e.page);
        const want = was.entries.filter(e => e.game).map(e => e.name + '@' + e.bank.toString(16) + '+' + e.page);
        if (said.join() !== want.join()) out.push('U36\'s list says ' + (said.join(', ') || 'nothing') + ', its modules are ' + want.join(', '));
        const inc = fs.readFileSync(path.join(GAMES, 'dq0', 'dq0lib.inc'), 'latin1');
        const k = n => { const x = new RegExp('^' + n + '\\s*=\\s*\\$([0-9A-F]+)', 'm').exec(inc); return x ? parseInt(x[1], 16) : -1; };
        if (k('GD_BANK') !== romimg.GD_BANK || k('GD_BASE') !== romimg.GD_BASE) out.push('dq0lib.inc\'s GD_BANK and GD_BASE aren\'t romimg.js\'s');
        const xtra = Buffer.from(bin(game[0])); xtra.fill(0, 36, 48); xtra.write('dq0xtra', 36, 'latin1');
        const cases = [['a game module more (dq0xtra)', [...mods, { file: 'dq0xtra', data: xtra }], [...game, 'dq0xtra']],
          ['dq0wrom grown into another bank', mods.map(x => x.file === 'dq0wrom' ? { file: x.file, data: grown(x.data, 256, 2) } : x), game],
          ['the first game module grown over the list\'s page', mods.map(x => x.file === game[0] ? { file: x.file, data: grown(x.data, 0x3F00, 1) } : x), game]];
        for (const [how, ms, g] of cases) {
          const r = make(ms, g);
          if (r.sysChips !== was.sysChips || !r.image.subarray(0, r.sysChips * romimg.CHIP).equals(sys))
            out.push(how + ': the system\'s chips changed' + [...Array(was.sysChips)].map((_, c) => r.image.subarray(c * romimg.CHIP, (c + 1) * romimg.CHIP).equals(sys.subarray(c * romimg.CHIP, (c + 1) * romimg.CHIP)) ? '' : ' (prom' + c + ')').join(''));
          const l = (romimg.gameList(r.image) || []).map(e => e.name);
          if (l.join() !== g.join()) out.push(how + ': U36\'s list says ' + l.join(', '));
        }
        this.notes = ['the game\'s modules: ' + said.join(', ') + '; the directory\'s ' + dir.length + ' modules, none the game\'s'];
        return out;
      },
    },
  ]
};
