// ****************************************************************************
// replace.js - the tests of a file that takes another's name, and its place (WSTAT's WSTAT_REPLACE: base/modules/storage/hfs/onto.s): sed -i,
// mv and compress, and edit's and ed's saves, the power cut after each block they write; what it does with files that are open, folders,
// a union's, and on /pc.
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

// A card with files on it: text (a path ending in z, a compressed file); made(v): what else is done to it; SD device dev, mb MB
function cardWith(name, files, made, dev = 0, mb = 8) {
  const f = path.join(CARD_DIR, name + dev + '.img');
  fs.mkdirSync(CARD_DIR, { recursive: true });
  hydrafs.setNow(0x1000);
  hydrafs.mkfs(f, mb, 'REPLACE', undefined, true);
  const v = new hydrafs.Volume(f);
  for (const n in files) { if (n.includes('/')) v.mkdir(path.posix.dirname(n)); v.put(n, Buffer.from(files[n], 'latin1'), undefined, n.endsWith('z')); }
  if (made) made(v);
  v.close();
  return imageCard(dev, f, mb * 2048);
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
// What each name may hold (may), and at the end does (last; undefined: not there)
function toolsDid() {
  const may = {}, last = {};
  for (const [n, t] of Object.entries(CUT_FILES)) { may[n] = [t]; last[n] = t; }
  for (const n of SED) { last[n] = last[n].split('\n').map(l => l.replace('one', 'ONE')).join('\n'); may[n].push(last[n]); }
  for (const [a, b] of MV) { last[b] = last[a]; may[b].push(last[b]); last[a] = undefined; may[a].push(undefined); }
  return { may, last, moved: MV, packed: [['box/packz', true], ['plain', true], ['loose/thinz', false]], temps: ['sed.tmp', 'many/sed.tmp', 'box/sed.tmp', 'compress.tmp', 'loose/compress.tmp'] };
}
function cuts(card, notes, { may, last, moved, packed, temps }) {
  const disk = Buffer.concat([card.first], card.blocks * BLOCK), f = [], now = { read: n => disk.subarray(n * BLOCK, (n + 1) * BLOCK), write() { throw new Error('it\'s only looked at'); } };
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
    for (const [a, b] of moved) if (has[a] === undefined && has[b] !== may[b][may[b].length - 1] && !(entriesOf(v, b).some(e => read(e) === may[a][0]))) wrong(a + ' is gone, and isn\'t ' + b);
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
    for (const n of temps) if (entriesOf(v, n).length) f.push('a ' + n + ' is left');
    for (const [n, z] of packed) if (v.tryWalk(n).packed !== z) f.push(n + ' is' + (z ? 'n\'t' : '') + ' compressed');
  }
  notes.push(card.log.length + ' blocks written, ' + looks + ' looks; two of a name after ' + two + ', clusters lost after ' + lost);
  return f;
}
// The card's directory entries: box a compressed folder; an entry free at the start of many, and the card's space in pieces.  Its writes kept (log)
function cutCard(name, files) {
  const card = cardWith(name, {}, v => {
    for (let i = 0; i < 60; i++) v.put('hole' + i, Buffer.alloc(4096, 1));
    for (let i = 0; i < 60; i += 2) v.remove('hole' + i);
    for (const n in files) { if (n.includes('/')) v.mkdir(path.posix.dirname(n)); if (n === many(1)) v.put('many/gone', Buffer.from('x')); v.put(n, Buffer.from(files[n]), undefined, n.endsWith('z')); }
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

// ---- In a union whose new files are made in another of its folders (a's found in d, and new ones made in b): the file the name finds is the one
// that's changed, and the one of that name in b, which it hides, isn't touched
const UNION = [
  ['cd /sd/0; fn e {echo status $status}; mkdir d; bind /sd/0/a d; bind -ac /sd/0/b d; cat d/f d/g d/h', 'old f\nold g\nold h'],
  ['sed -i s/old/new/ d/f d/g; e; cat d/f d/g', 'status\nnew f\nnew g'],
  ['echo moved >d/x; mv d/x d/h; e; cat d/h', 'status\nmoved'],
  ['compress d/c; cat d/c', 'compress: d/c: already exists\npacked or not'],
  ['echo all done', 'all done'],
];
const unionCard = () => cardWith('replaceunion', { 'a/f': 'old f\n', 'a/g': 'old g\n', 'a/h': 'old h\n', 'a/c': 'packed or not\n', 'b/g': 'b\'s own g\n', 'b/own': 'own\n' });

// ---- The editors' saves.  A sitting: the editor, its file, and what's put in front of its text, saved each time; then it's left (edit
// takes its keys one at a time: a wait as it starts; what's typed while it saves is kept for it).  ro, which can't be: left all the same
const C = c => String.fromCharCode(c.charCodeAt(0) & 0x1F), WAIT = '\u0100';
const sittings = list => list.map(([editor, file, ...adds]) => '\u0101' + editor + ' ' + file + '\r' + (editor === 'ed' ? adds.map(a => 'i 1\r' + a + '\r.\rw\r').join('') + (file === 'ro' ? 'q\rq\r' : 'q\r') :
  WAIT.repeat(4) + adds.map(a => a + '\r' + C('S')).join('') + (file === 'ro' ? WAIT + C('X') + 'n' : C('X')))).join('');
const ED_FILES = Object.assign({ small: 'a few words\n', big: text(1400, i => 'line ' + i + ' of a big one'), dos: 'one\r\ntwo\r\n', 'box/packz': text(900, i => 'row ' + i % 40), 'loose/thinz': text(900, i => 'thin ' + i % 30) },
  Object.fromEntries(Array.from({ length: MANY }, (_, i) => [many(i), 'file ' + i + '\n'])),
  { small2: 'some more\n', big2: text(900, i => 'row ' + i + ' for ed to write'), 'loose/line2z': text(700, i => 'line ' + i % 25) });
const ED_CUT = [['edit', 'small', 'new', 'newer'], ['edit', 'big', 'new'], ['edit', 'dos', 'new'], ['edit', 'box/packz', 'new'], ['edit', 'loose/thinz', 'new'], ['edit', many(21), 'new'],
  ['ed', 'small2', 'new', 'newer'], ['ed', 'big2', 'new'], ['ed', 'loose/line2z', 'new'], ['ed', many(MANY - 1), 'new']];
// (edit leaves the cursor after what it put in: the next goes there; ed puts it first)
function editorsDid() {
  const may = {}, last = {};
  for (const [n, t] of Object.entries(ED_FILES)) { may[n] = [t]; last[n] = t; }
  for (const [editor, n, ...adds] of ED_CUT) {
    let put = [];
    for (const a of adds) { put = editor === 'ed' ? [a, ...put] : [...put, a]; may[n].push(last[n] = put.map(l => l + (n === 'dos' ? '\r\n' : '\n')).join('') + ED_FILES[n]); }
  }
  return { may, last, moved: [], packed: [['box/packz', true], ['loose/thinz', true], ['loose/line2z', true], ['big', false]], temps: ['', 'many/', 'box/', 'loose/'].flatMap(d => [d + 'edit.tmp', d + 'ed.tmp']) };
}

// Where one can't be written beside it and take its place, the file itself is written: open elsewhere, a union's in another folder, no room for
// both; a read-only one isn't; one of the temporary's own name; one that the power left; and the temporary's name open
const SAVE = [
  ['cd /sd/0; mkdir d; bind /sd/0/a d; bind -ac /sd/0/b d; cat d/f d/g; {sleep 20} <held &', null],
  ['edit', 'held', 'new'], ['ed', 'held', 'newer'], ['cat held; wait', 'newer\nnew\nheld'],
  ['edit', 'ro', 'new'], ['cat ro', 'read only'], ['ed', 'ro', 'new'],
  ['edit', 'd/f', 'new'], ['ed', 'd/g', 'new'], ['cat d/f d/g', 'new\nold f\nnew\nold g'],
  ['edit', 'own/edit.tmp', 'new'], ['ed', 'own/ed.tmp', 'new'], ['cat own/edit.tmp own/ed.tmp', 'new\nedit\'s\nnew\ned\'s'],
  ['edit', 'left/x', 'new'], ['ed', 'left/y', 'new'], ['cat left/x left/y', 'new\nx\nnew\ny'],
  ['{sleep 20} <busy/edit.tmp &', null], ['{sleep 20} <busy/ed.tmp &', null], ['edit', 'busy/x', 'new'], ['ed', 'busy/y', 'new'], ['cat busy/x busy/y; wait', null],
  ['edit', '/sd/1/big', 'new'], ['ed', '/sd/1/big2', 'new'], ['head -2 /sd/1/big; head -2 /sd/1/big2', 'new\nline 0\nnew\nrow 0'],
  ['echo all done', 'all done'],
];
const SAVE_FILES = { held: 'held\n', ro: 'read only\n', 'a/f': 'old f\n', 'a/g': 'old g\n', 'b/f': 'b\'s own f\n', 'b/own': '', 'own/edit.tmp': 'edit\'s\n', 'own/ed.tmp': 'ed\'s\n',
  'left/x': 'x\n', 'left/y': 'y\n', 'left/edit.tmp': 'what the power left', 'left/ed.tmp': 'what the power left', 'busy/x': 'x\n', 'busy/y': 'y\n', 'busy/edit.tmp': 'busy\n', 'busy/ed.tmp': 'busy\n' };
const SAVE_LEFT = { held: 'newer\nnew\nheld\n', ro: 'read only\n', 'a/f': 'new\nold f\n', 'a/g': 'new\nold g\n', 'b/f': 'b\'s own f\n', 'b/own': '', 'own/edit.tmp': 'new\nedit\'s\n', 'own/ed.tmp': 'new\ned\'s\n',
  'left/x': 'new\nx\n', 'left/y': 'new\ny\n', 'busy/x': 'new\nx\n', 'busy/y': 'new\ny\n', 'busy/edit.tmp': 'busy\n', 'busy/ed.tmp': 'busy\n' };
const FULL = { big: text(5000, i => 'line ' + i), big2: text(2000, i => 'row ' + i) };
const fullCard = name => cardWith(name, FULL, v => v.put('fill', Buffer.alloc((v.freeCount - 4) * v.cluster, 1)), 1, 1);
const files = (v, dir = v.root, at = '') => Object.assign({}, ...v.entries(dir).filter(e => !e.free).map(e => e.isDir ? files(v, e, at + e.name + '/') : { [at + e.name]: v.read(e).toString('latin1') }));
function asLeft(card, want) {
  card.save();
  const v = new hydrafs.Volume(card.file, { readOnly: true }), has = files(v), f = v.check();
  v.close();
  for (const n of new Set([...Object.keys(has), ...Object.keys(want)])) if (has[n] !== want[n]) f.push(n + ': ' + (has[n] === undefined ? 'not there' : JSON.stringify(has[n].slice(0, 40)) + (want[n] === undefined ? ', left there' : '')));
  return f;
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
      get machine() { return { sd: [this.card = cutCard('replacecut', CUT_FILES)], input: input(CUT) }; },
      expect: printed(CUT),
      check() { this.notes = []; return cuts(this.card, this.notes, toolsDid()); },
    },
    {
      name: 'editcut', jsOnly: JS,
      what: 'the power cut after each block that edit\'s and ed\'s saves write (small, of several blocks, compressed in an ordinary folder and in a compressed one, of CR LF lines, in a folder of an index; twice in one sitting): the old text or the new, whole, every time, and nothing else harmed',
      init: 't_rc', cycles: 3000e6,
      get machine() { return { sd: [this.card = cutCard('editcut', ED_FILES)], input: '\u0101cd /sd/0; echo b115200 >/dev/serctl\r' + sittings(ED_CUT) + '\u0101echo all done\r' }; },
      expect: ['% echo all done\nall done\n%'],
      check() { this.notes = []; return cuts(this.card, this.notes, editorsDid()); },
    },
    {
      name: 'editsave', what: 'edit\'s and ed\'s saves where one beside it can\'t take the file\'s place: open elsewhere, a union\'s in another folder than new ones, no room for both; a read-only one refused; the temporaries\' own names, one the power left, one open',
      init: 't_rc', cycles: 3000e6,
      get machine() {
        this.cards = [cardWith('editsave', SAVE_FILES, v => v.setReadOnly(v.tryWalk('ro'), true)), fullCard('editsave')];
        return { sd: this.cards, input: '\u0101echo b115200 >/dev/serctl\r' + SAVE.map(l => l.length > 2 ? sittings([l]) : '\u0101' + l[0] + '\r').join('') };
      },
      expect: [...printed(SAVE.filter(l => l.length === 2)), 'not written: not allowed', '? ro: not allowed'],
      check() {
        const { big, big2 } = FULL, full = this.cards[1];
        const f = asLeft(this.cards[0], SAVE_LEFT);
        full.save();
        const v = new hydrafs.Volume(full.file, { readOnly: true }), has = files(v);
        f.push(...v.check()); v.close();
        if (Object.keys(has).sort().join() !== 'big,big2,fill') f.push('the full card has ' + Object.keys(has));
        if (has.big !== 'new\n' + big || has.big2 !== 'new\n' + big2) f.push('the full card\'s files aren\'t as they were saved');
        return f;
      },
    },
    {
      name: 'editpc', what: 'edit\'s and ed\'s saves on /pc, a PC\'s folder: another file in the old one\'s place, and none left beside it',
      init: 't_rc', cycles: 3000e6,
      pc: { files: { a: 'one\n', b: 'two\n' } },
      start(m) { this.was = ['a', 'b'].map(n => fs.statSync(path.join(m.pc.dir, n), { bigint: true }).ino); },
      machine: { input: sittings([['edit', '/pc/a', 'new'], ['ed', '/pc/b', 'new']]) + '\u0101cat /pc/a /pc/b; ls /pc\r' },
      expect: ['% cat /pc/a /pc/b; ls /pc\nnew\none\nnew\ntwo\n'],
      check(m) {
        const f = [], at = n => path.join(m.pc.dir, n), left = fs.readdirSync(m.pc.dir).sort().join();
        if (left !== 'a,b') f.push('the folder has ' + left);
        ['a', 'b'].forEach((n, i) => { if (fs.statSync(at(n), { bigint: true }).ino === this.was[i]) f.push(n + ' is the same file, written over'); });
        return f;
      },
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
      name: 'replaceunion', what: 'sed -i, mv and compress on a file of a union\'s other folder: it\'s that one that\'s changed, and one of the name that it hides isn\'t',
      init: 't_rc', cycles: 900e6,
      get machine() { return { sd: [this.card = unionCard()], input: input(UNION) }; },
      expect: printed(UNION),
      check() {
        return asLeft(this.card, { 'a/f': 'new f\n', 'a/g': 'new g\n', 'a/c': 'packed or not\n', 'b/g': 'b\'s own g\n', 'b/own': 'own\n', 'b/h': 'moved\n' });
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
