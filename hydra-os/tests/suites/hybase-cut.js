// ****************************************************************************
// hybase-cut.js - the tests of HyBase and the power cut (modules/hybase/write.s; docs/design/plans/HYBASE.md, step 5): the card notes
// each block written to it, and the database is looked at as it was after each of them; and the Hydra goes on from cards cut short
// (../tests.js: the index)
'use strict';
const fs = require('fs');
const { Database, headers } = require('../../pc/hybase.js');
const { cardOf } = require('./hybase.js');
const { randomly, iors, CHANGE_FS, REFUSED_FS } = require('./hybase-write.js');
const { dice } = require('../hybase.js');
const hydrafs = require('../../../base/tools/hydrafs.js');
const { typed, expected } = require('../lib/common.js');

const FILE = 'w.hdb', ACK = '~', BLOCK = 512;
// All that a database says, but for its records' times
const said = db => JSON.stringify([db.design(), ...[...db.tables.keys()].map(t => [t, db.answer(t + '/:'), [...db.records(t)].map(r => r.version)])]);
// A database in a file's bytes: { says }, or { wrong }.  It's its headers and its trees' pages, so one that has those as the
// last that was looked at has is that one
let last = null;
const page = (bytes, p) => bytes.subarray(p * BLOCK, (p + 1) * BLOCK);
function look(bytes) {
  if (last && last.pages.every(p => page(bytes, p).equals(page(last.bytes, p)))) return last.is;
  const c = Database.check(bytes), is = read(bytes, c);
  last = is.wrong ? null : { bytes: Buffer.from(bytes), pages: [0, 1, ...c.nodes], is };
  return is;
}
function read(bytes, c) {
  if (c.problems.length) return { wrong: c.problems.slice(0, 3).join('; ') };
  try { return { says: said(Database.open(bytes)) }; } catch (e) { return { wrong: e.message }; }
}
// The file on a card ({ read(n) }) and what's wrong with the card's own file system, but for clusters lost, which are harmless
function fileOn(read, file = FILE) {
  const v = new hydrafs.Volume({ read, write() { throw new Error('it\'s only looked at'); } }, { readOnly: true }), e = v.tryWalk(file);
  return { v, e, get bytes() { return e && v.read(e); }, bad: () => v.check().filter(p => !/\(lost\)|the superblock says/.test(p)) };
}
// The file's page that's a card's block n, or -1.  In a compressed file a save is done as its map's block is written (blocks 0, 128 ...:
// here 0, a header's), and any other block is no header's (2)
function pageOf(read, n, file) {
  const { v, e } = fileOn(read, file), blocks = e ? v.extents(e) : [];
  if (e && e.packed) {
    const end = blocks.reduce((sum, x) => sum + x.len, 0) * v.cblocks;
    for (let p = 0; p < end; p++) if (v.fileBlock(e, p * BLOCK, blocks) === n) return p % 128 ? 2 : 0;
    return -1;
  }
  for (let p = 0; e && p < e.size; p += BLOCK) if (v.fileBlock(e, p, blocks) === n) return p / BLOCK;
  return -1;
}
// A block whose writing was cut short: half of it new, either half; or neither the old one nor the new
const HALF = BLOCK / 2;
const torn = (was, is) => [Buffer.concat([is.subarray(0, HALF), was.subarray(HALF)]), Buffer.concat([was.subarray(0, HALF), is.subarray(HALF)]), Buffer.from(is.map((b, i) => b ^ (i * 37 + 91)))];

// ---- Every block of a run: the database is made, and changed; after each block that was written, and with that block half written, it's
// what it was before the save that was going on, or what it was after it, and each change that's been said to be done is in it
// (Said before its ior is written: that's to the other card, and would send on a block kept back)
const cutFs = fs => fs.replace(': done ( -- )', ': done ( -- ) [char] ' + ACK + ' emit');
const CUT_LINES = (banks, file = FILE) => [
  ['start hybase' + banks + '; mount \'#h\' /db; echo make w /sd/1/' + file + ' >/db/ctl; forth </sd/0/change.fs', null],
  ['echo changed $status', 'changed'],
];
const DESIGN = ['table people name:text grade:number town:text note:text', 'index people grade', 'index people town', 'table readings at:number value:number what:text', 'index readings value'];
function everyBlock(card, m, r, notes, design, file) {
  const f = [], disk = Buffer.concat([fs.readFileSync(card.file)], card.blocks * BLOCK), at = n => disk.subarray(n * BLOCK, (n + 1) * BLOCK);
  // What it says after each change: states, and the last state of the first n changes
  const states = [said(Database.create())], after = [0], db = Database.create({ now: () => 0x5000 });
  [...design.map(l => d => d.command(l)), ...r.acts].forEach((act, i) => {
    if (!r.does(() => act(db)) && !act.within && said(db) !== states[states.length - 1]) states.push(said(db));   // (within: not saved yet)
    after.push(states.length - 1);
  });
  let is = -1, saves = 0, points = 0, acks = 0, out = 0, late = 0, meta = 0;
  const wrong = (k, what) => { if (f.length < 8) f.push('block ' + k + ' of ' + card.log.length + ' (' + (is < 0 ? 'as it\'s made' : 'save ' + is) + '): ' + what); };
  for (let k = 0; k < card.log.length && f.length < 8; k++) {
    const { n, b, shown } = card.log[k], was = Buffer.from(at(n));
    for (; out < shown; out++) if (m.out[out] === ACK) acks++;
    if (is >= 0 && is < after[acks]) wrong(k, acks + ' changes were done, and it has those to save ' + is + ' of ' + after[acks]);
    if (is >= 0) late = Math.max(late, is - after[acks]);
    let place; try { place = pageOf(at, n, file); } catch (e) { wrong(k, 'the card before it: ' + e.message); break; }   // (The file's page it is, or -1)
    if (place < 0) meta++;
    // As it is with block n as b.  whole: it was all written; else what the cut left of it
    const see = (b, whole, how) => {
      points++;
      at(n).set(b);
      let on, bytes; try { on = fileOn(at, file); bytes = on.bytes; } catch (e) { return wrong(k, how + 'the card: ' + e.message); }
      if (place < 0) for (const p of on.bad()) wrong(k, how + 'the card: ' + p);
      if (is < 0) {                                           // Being made: not there, or nothing yet, or whole
        const x = bytes ? look(bytes) : {};
        if (whole && x.says === states[0]) is = 0;
        else if (acks) wrong(k, how + 'it was made, and it\'s ' + (bytes ? x.wrong : 'not there'));
        return;
      }
      if (!bytes) return wrong(k, how + 'the file isn\'t there');
      const x = look(bytes);
      if (x.wrong) return wrong(k, how + x.wrong);
      if (!whole && x.says !== states[is] && place < 2) { if (x.says !== states[is + 1]) wrong(k, how + 'neither what it was nor what it will be'); return; }
      if (x.says === states[is]) return;
      if (x.says !== states[is + 1]) return wrong(k, how + 'neither what it was nor what it will be');
      if (place !== 0 && place !== 1) return wrong(k, how + 'the change is in it, and it wasn\'t a header that was written');
      is++; saves++;
    };
    // (Half of the file system's own blocks, and of a compressed file's map: not its superblock whole of something else, which no file
    // could be read through)
    if (is >= 0) torn(was, b).slice(0, place < 0 || file && !place ? 2 : 3).forEach((t, i) => see(t, false, ['its first half written: ', 'its second half written: ', 'nonsense in it: '][i]));
    see(b, true, '');
  }
  if (is !== states.length - 1 && !f.length) f.push('the last save is ' + is + ', not ' + (states.length - 1));
  const end = fileOn(at, file), left = end.v.check(); if (left.length) f.push('the card: ' + left.slice(0, 3).join('; '));
  notes.push(saves + ' saves, ' + card.log.length + ' blocks (' + meta + ' the file system\'s), ' + points + ' cuts; ' + end.bytes.length / BLOCK + ' pages; the most saves not yet said to be done: ' + late);
  return f;
}
// (also: another suite's name, random changes, what makes the tables they're of, and program that does them; file: a compressed one, in a
// marked directory)
const cutTest = (n, seed, changes, banks, { design = DESIGN, file, ...also } = {}) => ({
  name: also.name || 'hybase-cut' + n, jsOnly: 'it reads the emulated card\'s blocks as they\'re written',
  what: 'HyBase and the power cut: a database made and ' + (also.what || 'changed ' + changes + ' times') + ', looked at after every block written, and with that block half written: it\'s what it was before that save, or after it' + banks.replace(/ (.*)/, ' (a cache of $1 bank)'),
  init: 't_rc', cycles: 3000e6,
  get machine() {
    const r = this.r = (also.random || randomly)(seed, changes), lines = [...design.map(l => 'c ' + l), ...r.lines];
    this.data = cardOf(0, 'hybasec' + n, { changes: Buffer.from(lines.map(l => l + '\n').join(''), 'latin1'), 'change.fs': Buffer.from(cutFs(also.fs || CHANGE_FS)) });
    const card = this.card = cardOf(1, 'hybased' + n, file ? { z: null } : {}), write = card.write;
    card.log = [];
    card.write = (at, b) => { card.log.push({ n: at, b: Buffer.from(b), shown: this.m ? this.m.out.length : 0 }); write(at, b); };
    return { sd: [this.data, card], input: typed(CUT_LINES(banks, file)) };
  },
  start(m) { this.m = m; },
  get expect() { return expected(CUT_LINES(banks, file)).slice(1); },
  check(m) {
    const f = [], got = iors(this.data), i = this.r.want.findIndex((w, i) => w !== got[i + design.length] && !(also.random && w && got[i + design.length]));
    if (i >= 0 || got.slice(0, design.length).some(e => e)) f.push('change ' + i + ' of ' + got.length + ' gives ' + got[i + design.length] + ', not ' + this.r.want[i]);
    this.notes = [];
    return f.length ? f : everyBlock(this.card, m, this.r, this.notes, design, file);
  },
});

// ---- The Hydra goes on from a card that was cut.  The power goes at some block (cut: how many are written first), which is left half
// written; the card takes no more, though the Hydra, which would be dead, goes on with a few changes.  Then the card's started again
// (init on its ctl), and it's what it was at the cut; the database is opened, and there are more changes, on what's there
function cutCard(dev, name, files, seed, far) {
  const card = cardOf(dev, name, files), { next, upTo, one } = dice(seed), base = fs.readFileSync(card.file), read = card.read;
  const e = fileOn(read), header = [0, 1].map(p => e.v.fileBlock(e.e, p * BLOCK));
  let live = new Map(), cut = null, left, heads, lost = -1;   // (left, heads: the blocks, or the headers, written before the cut;
                                                           //   lost: the block that can't be read since; far: [a, b], the cuts from a to a + b blocks on)
  const aim = () => { left = heads = 1e9; if (far) left = far[0] + upTo(far[1]); else if (next() < 0.5) heads = upTo(3) >> 1; else left = upTo(one([3, 9, 20])); };
  aim();
  const get = n => live.get(n) || read(n);
  card.cuts = []; card.starts = 0; card.refused = 0;
  card.read = n => Buffer.from(get(n));
  card.write = (n, b) => {
    b = Buffer.from(b);
    if (!cut && (--left < 0 || header.includes(n) && --heads < 0)) {
      cut = { blocks: new Map(live), n, lost: -1, how: 'before', shown: card.m ? card.m.out.length : 0 };
      if (next() < 0.8) {
        const own = header.includes(n), i = upTo(pageOf(get, n) < 0 ? 2 : 3);
        cut.how = ['first half', 'second half', 'nonsense'][i] + (own ? ' of a header' : ''); cut.blocks.set(n, torn(Buffer.from(get(n)), b)[i]);
        if (own && next() < 0.5) { cut.lost = n; cut.how += ', not to be read'; }
      }
    }
    live.set(n, b); if (n === lost) lost = -1;
  };
  card.fault = (op, n) => { if (op !== 'r' || n !== lost) return 0; card.refused++; return 'refuse'; };
  card.reset = () => {
    card.starts++;
    if (!live.size) return;                                 // (The system coming up)
    const c = cut || { blocks: new Map(live), lost: -1, how: 'after', shown: card.m ? card.m.out.length : 0 };
    live = new Map(c.blocks); lost = c.lost; cut = null; aim();
    card.cuts.push({ how: c.how, shown: c.shown, blocks: new Map(c.blocks) });
  };
  card.at = blocks => n => blocks.get(n) || read(n);
  card.last = () => new Map(live);
  return card;
}
const AGAIN_FS = REFUSED_FS.replace('0 to e again ;', '0 to e ;').replace(': one (', [
  ': must ( a u a u -- ) w/o open-file throw >r r@ write-file throw r> close-file throw ;',
  ': restart cv @ close-file throw  s" close w" s" /db/ctl" must  s" init" s" /dev/sd/1/ctl" must', '  s" open w /sd/1/w.hdb" s" /db/ctl" must',
  '  s" /db/w/ctl" r/w open-file throw cv ! ;', ': one ('].join('\n')).replace('  >r 2drop r> endcase', '  [char] r of 2drop restart endof\n  >r 2drop r> endcase');
const AGAIN_LINES = [
  ['start hybase; mount \'#h\' /db; echo open w /sd/1/' + FILE + ' >/db/ctl; forth </sd/0/change.fs', null],
  ['echo changed $status', 'changed'],
];

// ---- The program for a real card (sdcard/bench/hycut.fs): it's run, the card cut short under it, and run again; and what it says of a
// database that isn't right.  (A wait is 2M cycles)
const HYCUT = 'forth /sd/0/hycut.fs /sd/1/' + FILE, HYCUT_RUNS = 6;
const hycutRun = '\u0101' + HYCUT + '\r' + '\u0104'.repeat(90) + 'q\u0101echo close cut >\'#h/ctl\'; echo init >/dev/sd/1/ctl\r';
const HYCUT_END = '\u0101mount \'#h\' /db; hybase /sd/1/' + FILE + ' cut; echo money=7 >>/db/cut/accounts/3; echo turn=1 >>/db/cut/rows/77; rm /db/cut/turns/2\r\u0101' + HYCUT + '\r\u0101echo end\r';

module.exports = {
  cutTest,
  tests: [
    cutTest(1, 11, 420, ''),
    cutTest(2, 12, 420, ' 1'),
    {
      name: 'hybase-cut-again', jsOnly: 'its card is cut short as it\'s written',
      what: 'HyBase and the power cut: the card cut short at any block again and again, some of the headers half written or not to be read; each time the Hydra opens what\'s there, sound, and goes on',
      init: 't_rc', cycles: 3000e6,
      get machine() {
        const r = this.r = randomly(13, 700), { next } = dice(14), lines = []; this.groups = [];
        let n = 0;
        for (const l of r.lines) { lines.push(l); if (/^[xdmc]/.test(l) && ++n && next() < 0.3) { lines.push('r now'); this.groups.push(n); } }
        this.data = cardOf(0, 'hybasee0', { changes: Buffer.from(lines.map(l => l + '\n').join(''), 'latin1'), 'change.fs': Buffer.from(AGAIN_FS) });
        this.card = cutCard(1, 'hybasee1', { [FILE]: r.start }, 15);
        return { sd: [this.data, this.card], input: typed(AGAIN_LINES) };
      },
      get expect() { return expected(AGAIN_LINES).slice(1); },
      check() {
        const f = [], got = iors(this.data), { cuts } = this.card, hows = {};
        if (got.length !== this.r.acts.length) f.push(got.length + ' changes, not ' + this.r.acts.length);
        if (cuts.length !== this.groups.length) return [...f, cuts.length + ' cuts, not ' + this.groups.length];
        let db = Database.open(this.r.start, { now: () => 0x5000 }), i = 0, undone = 0;
        // Changes i to n - 1 done to db, and what it says after each
        const doing = n => { const all = [said(db)]; for (; i < n; i++) { const e = this.r.does(() => this.r.acts[i](db)); if (e !== got[i] && !(e && got[i]) && f.length < 8) f.push('change ' + i + ' gives ' + got[i] + ', not ' + e); all.push(said(db)); } return all; };
        cuts.forEach((c, k) => {
          if (f.length >= 8) return;
          const all = doing(this.groups[k]), on = fileOn(this.card.at(c.blocks)), x = look(on.bytes), bad = on.bad(), as = 'cut ' + k + ' (' + c.how + ', after change ' + i + '): ';
          hows[c.how] = (hows[c.how] || 0) + 1;
          if (bad.length) f.push(as + 'the card: ' + bad.slice(0, 3).join('; '));
          if (x.wrong) { f.push(as + x.wrong); return; }
          if (!all.includes(x.says)) f.push(as + 'it\'s not as it was before or after any of the changes');
          if (x.says !== all[all.length - 1]) undone++;
          db = Database.open(on.bytes, { now: () => 0x5000 });
        });
        const last = doing(got.length).pop(), on = fileOn(this.card.at(this.card.last())), x = look(on.bytes);
        if (x.wrong || x.says !== last) f.push('at the end: ' + (x.wrong || 'it isn\'t what the changes make'));
        this.notes = [cuts.length + ' cuts, ' + undone + ' with changes undone, ' + this.card.refused + ' reads refused: ' + JSON.stringify(hows)];
        return f;
      },
    },
    {
      name: 'hybase-hycut', jsOnly: 'its card is cut short as it\'s written',
      what: 'HyBase and the power cut, by the program that\'s for a real card (bench/hycut.fs): run, the card cut short under it, and run again; each time it finds the last turn it had said was saved, or the next, whole; and it sees what isn\'t right',
      init: 't_rc', cycles: 4000e6,
      get machine() {
        const data = cardOf(0, 'hybasee2', { 'hycut.fs': fs.readFileSync(require('path').join(__dirname, '../../sdcard/bench/hycut.fs')) });
        this.card = cutCard(1, 'hybasee3', { [FILE]: Database.create().file() }, 16, [30, 200]);
        return { sd: [data, this.card], input: hycutRun.repeat(HYCUT_RUNS) + HYCUT_END };
      },
      start(m) { this.card.m = m; },
      expect: ['\nWRONG: the accounts\' sum\nWRONG: the accounts\' sum, by their index\nWRONG: how many turns there are\nWRONG: the rows aren\'t all the last fifth turn\'s\nit isn\'t as it should be', '\nend\n'],
      check(m, out) {
        const f = [], { cuts } = this.card, found = [...out.matchAll(/^it's as it should be, after turn (\d+)/gm)].map(x => +x[1]);
        if (cuts.length !== HYCUT_RUNS) f.push(cuts.length + ' cuts, not ' + HYCUT_RUNS);
        const saved = cuts.map(c => +([...m.out.slice(0, c.shown).toString().matchAll(/turn (\d+) saved/g)].pop() || [0, 0])[1]);
        this.notes = ['said to be saved, and found: ' + saved.map((s, i) => s + ' ' + found[i + 1]).join(', ') + ': ' + cuts.map(c => c.how).join(', ')];
        saved.forEach((s, i) => { if (i + 1 < HYCUT_RUNS && !(found[i + 1] === s || found[i + 1] === s + 1)) f.push('after cut ' + i + ' it finds turn ' + found[i + 1] + '; ' + s + ' was saved'); });
        if (cuts.filter(c => c.how !== 'after').length < HYCUT_RUNS - 1) f.push('too few of them in the middle of something');
        if ((out.match(/WRONG/g) || []).length !== 4) f.push('it isn\'t right, or it says so when it is');
        return f;
      },
    },
  ],
};
