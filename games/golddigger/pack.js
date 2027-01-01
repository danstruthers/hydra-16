// ****************************************************************************
// pack.js - Gold Digger's HyForth files made small for the SD card (the build's: games/dq0/tools/task.js's generate
// calls pack): the comments and the indentation taken out, the short lines of Forth joined (at most 120 characters),
// so that the game loads in less time (HyForth reads and interprets a file's every character; the card's driver
// reads some 200 cycles a byte).  The code words' lines (code ... end-code) stay a line each.  The files here stay
// the source (art.txt and levels.txt lose their comments and blank lines too, which the game only skips); the packed
// ones go to hydra-os/obj/games/golddigger, which games/sdcard.txt puts on the card.
'use strict';
const fs = require('fs');
const path = require('path');
const { music } = require('./music.js');

const FILES = ['gdstart.fs', 'gd.fs', 'gdrules.fs', 'gdsearch.fs', 'gdlevel.fs', 'gdscreen.fs', 'gdsound.fs', 'gdscores.fs', 'gdplay.fs',
  'gdedit.fs'];
const DATA = ['art.txt', 'levels.txt'], COPY = ['golddigger', 'gdedit', 'golddigger-hl'];
const { PLAIN } = require('./hylang/nat.js');                // (The game in hylang: its ordinary files are packed; the native ones, read only to be compiled, are as they are)
const MUSIC = 'music.dat';                                   // (made from music/*.mml: music.js)
const WIDE = 120;

// A Forth line without its comment: a "\" after a space (not in a string) ends it; a stack comment "( ... -- ... )"
// goes; the spaces made one
function bare(line) {
  let out = '', i = 0;
  const put = s => { out += s; };
  while (i < line.length) {
    const c = line[i], sp = i === 0 || line[i - 1] === ' ' || line[i - 1] === '\t';
    if (sp && /^(s|\.|c|abort)" /.test(line.slice(i, i + 7))) {     // (a string: kept as it is)
      const q = line.indexOf('"', line.indexOf(' ', i) + 1), end = q < 0 ? line.length : q + 1;
      put(line.slice(i, end)); i = end; continue;
    }
    if (sp && c === '\\' && (i + 1 === line.length || line[i + 1] === ' ')) break;
    if (sp && line.startsWith('( ', i)) {
      const q = line.indexOf(')', i), s = line.slice(i, q + 1);
      if (q > 0 && / -- |^\( --/.test(s) && s.indexOf('"') < 0) { i = q + 1; continue; }
    }
    if (c === ' ' || c === '\t') { if (out && !out.endsWith(' ')) put(' '); i++; continue; }
    put(c); i++;
  }
  return out.trim();
}

function packText(text) {
  const out = [];
  let code = false, cur = '';
  const flush = () => { if (cur) out.push(cur); cur = ''; };
  for (const raw of text.replace(/\r/g, '').split('\n')) {
    if (code) {
      const l = raw.trim();
      if (l === 'end-code') { out.push(l); code = false; continue; }
      if (l && !l.startsWith(';')) out.push(' ' + l.replace(/^(@?\w+:)\s+/, '$1 '));
      continue;
    }
    if (/^code\s/.test(raw)) { flush(); out.push(bare(raw)); code = true; continue; }
    if (/^#!/.test(raw)) { flush(); out.push(raw); continue; }
    const l = bare(raw);
    if (!l) continue;
    if (/(^| )(included|require)( |$)/.test(l)) { flush(); out.push(l); continue; }   // (a file read: a line of its own)
    if (cur && cur.length + 1 + l.length <= WIDE) cur += ' ' + l;
    else { flush(); cur = l; }
  }
  flush();
  return out.join('\n') + '\n';
}

// hylang without its comments, its indentation and its blank lines
function packHylang(text) {
  const out = text.replace(/\r/g, '').replace(/"(?:\\[^]|[^"\\])*"|\\[^]|;[^\n]*/g, s => s[0] === ';' ? '' : s);   // (A string, or a character as \;, is kept)
  return out.split('\n').map(l => l.trim()).filter(l => l).join('\n') + '\n';
}

// The packed files into dir (made if it isn't there); the others copied
function pack(dir) {
  fs.mkdirSync(dir, { recursive: true });
  for (const f of FILES) fs.writeFileSync(path.join(dir, f), packText(fs.readFileSync(path.join(__dirname, f), 'latin1')), 'latin1');
  for (const f of DATA) fs.writeFileSync(path.join(dir, f), fs.readFileSync(path.join(__dirname, f), 'latin1').split(/\r?\n/)
    .filter(l => l && !l.startsWith(';')).join('\n') + '\n', 'latin1');
  for (const f of COPY)   // (LF line ends, whatever the checkout's: the card the same on every machine, the script's #! line clean)
    fs.writeFileSync(path.join(dir, f), fs.readFileSync(path.join(__dirname, f), 'latin1').replace(/\r\n/g, '\n'), 'latin1');
  fs.writeFileSync(path.join(dir, MUSIC), music());
  const hylang = fs.readdirSync(path.join(__dirname, 'hylang')).filter(f => f.endsWith('.hl')).sort();
  for (const f of hylang) {
    const text = fs.readFileSync(path.join(__dirname, 'hylang', f), 'latin1');
    fs.writeFileSync(path.join(dir, f), PLAIN.includes(f) ? packHylang(text) : text.replace(/\r\n/g, '\n'), 'latin1');
  }
  return FILES.concat(DATA, COPY, MUSIC, hylang);
}

module.exports = { pack, packText, packHylang, FILES, DATA, COPY };
