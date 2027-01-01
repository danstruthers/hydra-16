// ****************************************************************************
// replace.js - the tests of a file that takes another's name, and its place (WSTAT's WSTAT_REPLACE: base/modules/storage/hfs/onto.s): sed -i,
// mv and compress, the power cut after each block they write; what it does with files that are open, folders, and on /pc.
// (../tests.js: the index)
'use strict';
const fs = require('fs');
const path = require('path');
const { CARD_DIR, imageCard } = require('../lib/common.js');
const hydrafs = require('../../../base/tools/hydrafs.js');

const BLOCK = 512, JS = 'it reads the emulated card\'s blocks as they\'re written';
// Lines typed at rc: [the line, what it prints (null: anything)]
const input = lines => lines.map(l => {
  if (l[0].length > 127) throw new Error('a line longer than the console takes: ' + l[0]);
  return '\u0101' + l[0] + '\r';
}).join('');
const printed = lines => lines.filter(l => l[1] !== null).map(l => '% ' + l[0] + '\n' + (l[1] ? l[1] + '\n' : '') + '%');
const text = (n, f) => Array.from({ length: n }, (_, i) => f(i) + '\n').join('');

// A card with files on it: text (a path ending in z, a compressed file); made(v): what else is done to it
function cardWith(name, files, made) {
  const f = path.join(CARD_DIR, name + '0.img');
  fs.mkdirSync(CARD_DIR, { recursive: true });
  hydrafs.setNow(0x1000);
  hydrafs.mkfs(f, 8, 'REPLACE', undefined, true);
  const v = new hydrafs.Volume(f);
  for (const n in files) { if (n.includes('/')) v.mkdir(path.posix.dirname(n)); v.put(n, Buffer.from(files[n], 'latin1'), undefined, n.endsWith('z')); }
  if (made) made(v);
  v.close();
  return imageCard(0, f, 16384);
}
const look = card => new hydrafs.Volume(card, { readOnly: true });
const entriesOf = (v, name) => { const d = path.posix.dirname(name); return v.entries(d === '.' ? v.root : v.tryWalk(d)).filter(e => !e.free && e.name === path.posix.basename(name)); };

// ---- The power cut: after each block the run writes, each file is whole, the old text or the new, by its own name (and by no other way to
// find it: two of a name, each is one of the two), nothing else is harmed, and no cluster is used twice or by a file it isn't marked for
const MANY = 44;                                       // (A folder of an index (32 entries on), six blocks of entries)
const many = i => 'many/f' + String(i).padStart(2, '0');
const CUT_FILES = Object.assign({ small: 'one two\nthree\n', none: 'nothing of it here\n', big: text(1200, i => 'line ' + i + ' has one in it'), 'box/packz': text(1500, i => 'row ' + i % 40 + ', one of many') },
  Object.fromEntries(Array.from({ length: MANY }, (_, i) => [many(i), 'file ' + i + ', one\n'])),
  { new: text(700, i => 'the new one, ' + i), old: text(900, i => 'the old one, ' + i), 'many/a new one': 'new in many\n', alone: '', plain: text(500, i => 'plain ' + i % 25), 'loose/thinz': text(400, i => 'thin ' + i % 30) });
const SED = ['small', 'none', 'big', 'box/packz', many(3), many(21), many(MANY - 1)];
const MV = [['new', 'old'], [many(5), many(30)], [many(40), many(7)], ['many/a new one', many(12)], ['alone', 'small']];
const CUT = [
  ['cd /sd/0; sed -i s/one/ONE/ small none big box/packz; echo sed $status', 'sed'],
  ['cd many; sed -i s/one/ONE/ f03 f21 f' + (MANY - 1) + '; echo sed $status; cd ..', 'sed'],
  ['mv new old && mv ' + many(5) + ' ' + many(30) + ' && mv ' + many(40) + ' ' + many(7) + " && mv 'many/a new one' " + many(12) + ' && echo moved', 'moved'],
  ['mv alone small && echo moved', 'moved'],
  ['compress plain; compress -d loose/thinz; echo packed $status', 'packed'],
  ['echo all done', 'all done'],
];
function cuts(card, notes) {
  const disk = Buffer.concat([card.first], card.blocks * BLOCK), f = [], now = { read: n => disk.subarray(n * BLOCK, (n + 1) * BLOCK), write() { throw new Error('it\'s only looked at'); } };
  // What each name may hold, and at the end does (undefined: not there)
  const may = {}, last = {};
  for (const [n, t] of Object.entries(CUT_FILES)) { may[n] = [t]; last[n] = t; }
  for (const n of SED) { last[n] = last[n].split('\n').map(l => l.replace('one', 'ONE')).join('\n'); may[n].push(last[n]); }
  for (const [a, b] of MV) { last[b] = last[a]; may[b].push(last[b]); last[a] = undefined; may[a].push(undefined); }
  let two = 0, lost = 0, looks = 0;
  for (let k = 0; k < card.log.length && f.length < 8; k++) {
    const { n, b } = card.log[k], wrong = what => { if (f.length < 8) f.push('cut after block ' + (k + 1) + ' of ' + card.log.length + ' (' + n + '): ' + what); };
    if (now.read(n).equals(b)) continue;
    b.copy(disk, n * BLOCK);
    const v = look(now), read = e => v.read(e).toString('latin1'), has = {};
    looks++;
    for (const name in may) {
      const all = entriesOf(v, name), first = v.tryWalk(name);
      if (all.length > 1) two++;
      if (all.length > 2) wrong(all.length + ' of the name ' + name);
      has[name] = first ? read(first) : undefined;
      for (const t of all.length ? all.map(read) : [undefined])
        if (!may[name].includes(t)) wrong(name + (t === undefined ? ' isn\'t there' : ' is neither the old one nor the new: ' + t.length + ' bytes, ' + JSON.stringify(t.slice(0, 30))));
    }
    for (const [a, b] of MV) if (has[a] === undefined && has[b] !== may[b][may[b].length - 1] && !(entriesOf(v, b).some(e => read(e) === may[a][0]))) wrong(a + ' is gone, and isn\'t ' + b);
    const all = v.check(), bad = all.filter(p => !/\(lost\)|the superblock says/.test(p));
    if (all.some(p => /\(lost\)/.test(p))) lost++;
    if (bad.length) wrong(bad.slice(0, 2).join('; '));
  }
  if (!f.length) {
    const v = look(now), left = v.check();
    if (left.length) f.push('the card at the end: ' + left.slice(0, 3).join('; '));
    for (const n in last) {
      const all = entriesOf(v, n), t = all.length ? v.read(all[0]).toString('latin1') : undefined;
      if (all.length > 1 || t !== last[n]) f.push('at the end ' + n + ' is ' + (t === undefined ? 'not there' : all.length + ' of ' + t.length + ' bytes'));
    }
    if (entriesOf(v, 'sed.tmp').length || entriesOf(v, 'many/sed.tmp').length || entriesOf(v, 'box/sed.tmp').length) f.push('a sed.tmp is left');
    for (const [n, z] of [['box/packz', true], ['plain', true], ['loose/thinz', false]]) if (v.tryWalk(n).packed !== z) f.push(n + ' is' + (z ? 'n\'t' : '') + ' compressed');
    if (entriesOf(v, 'compress.tmp').length || entriesOf(v, 'loose/compress.tmp').length) f.push('a compress.tmp is left');
  }
  notes.push(card.log.length + ' blocks written, ' + looks + ' looks; two of a name after ' + two + ', clusters lost after ' + lost);
  return f;
}
// The card's directory entries: box a compressed folder; an entry free at the start of many, and the card's space in pieces
function cutCard() {
  const card = cardWith('replacecut', {}, v => {
    for (let i = 0; i < 60; i++) v.put('hole' + i, Buffer.alloc(4096, 1));
    for (let i = 0; i < 60; i += 2) v.remove('hole' + i);
    for (const n in CUT_FILES) { if (n.includes('/')) v.mkdir(path.posix.dirname(n)); if (n === many(1)) v.put('many/gone', Buffer.from('x')); v.put(n, Buffer.from(CUT_FILES[n]), undefined, n.endsWith('z')); }
    const box = v.tryWalk('box'); box.mode |= hydrafs.MODE_PACKED; v.writeEntry(box);
    v.remove('many/gone');
  }), write = card.write;
  card.first = fs.readFileSync(card.file); card.log = [];
  card.write = (n, b) => { b = Buffer.from(b); card.log.push({ n, b }); write(n, b); };
  return card;
}

// ---- What it does: with either file open, with folders, with its own temporary's name; and two of a name, as the power cut can leave them
// (a and its later one, entries of other blocks; the new one's entry after both, and between them)
const ONTO = [
  ['cd /sd/0; fn e {echo status $status}; mkdir d d/in; {echo one; echo two} >a; echo b >b; echo c >d/in/c', ''],
  ['{sleep 2} <b &', null], ['sleep .5; mv a b; e; cat a b', 'mv: b: busy\nstatus 1\none\ntwo\nb'],               // (The old one open: both as they were)
  ['sed -i s/b/B/ b; e; cat b; ls a b sed.tmp', null], ['wait', null],
  ['{echo x; sleep 2; echo y} >a &', null], ['sleep .5; mv a b; e; cat b; wait; cat b; ls a', 'status\nx\nx\ny\nls: a: not found'],   // (The new one open: what's written after goes to it)
  ['mv b d; e; mv d/b b; mv d b; e; cat b/in/c', 'status\nstatus\nc'],                                              // (A folder by a file's name: the file goes first, as it did)
  ['echo f >f; sed -i s/f/g/ b; e; mkdir f2; mv f f2; ls f2; mv f2/f .; ls f2', 'sed: b: a directory\nstatus 1\nf'],
  ['sed -i s/f/g/ f; cat f; echo mine >sed.tmp; sed -i s/mine/yours/ sed.tmp; e; cat sed.tmp', 'g\nstatus\nyours'],
  ['ls -1 two; cat two/a; cd two; sed -i s/old/fixed/ a; e; cat a; ls; cd ..', 'a\na\nold\nstatus\nfixed\na'],
  ['ls -1 gap; mv new gap/n; mv gap/n gap/a; cat gap/a; rm gap/a; cat gap/a; ls gap', 'a\na\nfirst\nnew\ncat: gap/a: not found\nfirst'],
  ['echo all done', 'all done'],
];
function ontoCard() {
  const twice = (v, n) => { const e = v.tryWalk(n); e.name = 'a'; v.writeEntry(e); };
  return cardWith('replace', { 'two/a': 'old\n', 'two/b': 'new\n', 'gap/first': '', 'gap/a': 'old\n', 'gap/c': 'later\n', new: 'new\n' }, v => { twice(v, 'two/b'); twice(v, 'gap/c'); v.remove('gap/first'); v.put('gap/first', Buffer.alloc(0)); });
}

// ---- On /pc, a folder and a HydraFS image: the PC tool does the same
const PC = [
  ['cd /pc; fn e {echo status $status}; sed -i s/one/ONE/ a; e; cat a; mv b a; e; cat a; ls -1', 'status\nONE\nstatus\ntwo\na\nc\nd/\nro'],
  ['{sleep 9} <c &', null], ['sleep 1; mv a c; e; cat a c', 'mv: c: busy\nstatus 1\ntwo\nthree'], ['wait', null],
  ['mv a ro; e; cat ro; mv ro d; e; mv d/ro d/x; mv c d/x; cat d/x; ls . d', null],
  ['echo all done', 'all done'],
];
const PC_FILES = { a: 'one\n', b: 'two\n', c: 'three\n', ro: 'read only\n', 'd/y': 'y\n' };
const PC_LEFT = { ro: undefined, a: undefined, b: undefined, c: undefined, 'd/x': 'three\n', 'd/y': 'y\n' };
const left = has => Object.entries(PC_LEFT).filter(([n, t]) => has(n) !== t).map(([n, t]) => n + ' on the PC: ' + JSON.stringify(has(n)) + ', not ' + JSON.stringify(t));

module.exports = {
  tests: [
    {
      name: 'replacecut', jsOnly: JS,
      what: 'the power cut after each block that sed -i, mv onto a file and compress write (small, big, in pieces, compressed, empty ones; in a folder of an index, their entries in one block and in two): the old file or the new, whole, by its name, every time, and nothing else harmed',
      init: 't_rc', cycles: 3000e6,
      get machine() { return { sd: [this.card = cutCard()], input: input(CUT) }; },
      expect: printed(CUT),
      check() { this.notes = []; return cuts(this.card, this.notes); },
    },
    {
      name: 'replace', what: 'sed -i and mv onto a file: one open (busy, both as they were), the new one open (written on, to its new name), a folder; sed.tmp itself; two of a name left by the power cut, the next to take it the one found',
      init: 't_rc', cycles: 900e6,
      get machine() { return { sd: [this.card = ontoCard()], input: input(ONTO) }; },
      expect: printed(ONTO),
      check() {
        this.card.save();
        const v = new hydrafs.Volume(this.card.file, { readOnly: true }), f = v.check();
        if (!v.tryWalk('sed.tmp') || v.tryWalk('sed.tm2')) f.push('the temporary files: not as they should be');
        v.close();
        return f;
      },
    },
    {
      name: 'replacepc', what: 'sed -i and mv onto a file on /pc, a PC\'s folder: in one step, one open, one read-only',
      init: 't_rc', cycles: 3000e6,
      pc: { files: PC_FILES },
      start(m) { fs.chmodSync(path.join(m.pc.dir, 'ro'), 0o444); },
      machine: { input: input(PC) },
      expect: printed(PC),
      check(m) { return left(n => { try { return fs.readFileSync(path.join(m.pc.dir, n), 'latin1'); } catch (e) { return undefined; } }); },
    },
    {
      name: 'replaceimg', what: 'the same on /pc, a HydraFS image on the PC: its files and its free map after',
      init: 't_rc', cycles: 3000e6,
      pc: { image: { mb: 1, label: 'ONTO' }, files: PC_FILES },
      machine: { input: input(PC) },
      expect: printed(PC),
      check(m) {
        m.pc.host.stop && m.pc.host.stop();
        const v = new hydrafs.Volume(m.pc.image, { readOnly: true });
        try { return [...left(n => { const e = v.tryWalk(n); return e ? v.read(e).toString('latin1') : undefined; }), ...v.check()]; } finally { v.close(); }
      },
    },
  ],
};
