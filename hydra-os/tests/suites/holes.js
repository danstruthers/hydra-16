// ****************************************************************************
// holes.js - the tests of HydraFS's holes and the power cut (base/modules/storage/hfs/sparse.s): files with holes at every place in
// their extent lists, written into by the Hydra; the card notes each block written to it, and the files are looked at as they were after
// each of them; and a card with no room for it.  (../tests.js: the index)
'use strict';
const { cardOf } = require('./hybase.js');
const { dice } = require('../hybase.js');
const hydrafs = require('../../../base/tools/hydrafs.js');
const { typed, expected } = require('../lib/common.js');

const BLOCK = 512, H = hydrafs.HOLE, MARK = 10000;
const JS = 'it reads the emulated card\'s blocks as they\'re written';
// A file: its extents, [hole?, clusters] each; what a cluster of its data starts with is the cluster's number + 1, and what's written
// into a hole's, MARK + its number
const hole = n => [true, n], data = n => [false, n], times = (n, ...l) => [].concat(...Array.from({ length: n }, () => l));
function make(v, name, list) {
  v.put(name, Buffer.alloc(0));
  const e = v.lookup(v.root, name), out = [];
  let c = 0;
  for (const [is, n] of list) {
    if (is) { out.push({ start: H, len: n }); c += n; continue; }
    const got = v.alloc(n);
    if (got.len !== n) throw new Error('the card is in pieces');
    for (let k = 0; k < n; k++, c++) {
      const b = Buffer.alloc(BLOCK); b.writeUInt16LE(c + 1);
      for (let j = 0; j < v.cblocks; j++) v.writeBlock(v.clusterBlock(got.start + k) + j, j ? Buffer.alloc(BLOCK) : b);
    }
    out.push(got);
  }
  v.setExtents(e, out); e.size = c * v.cluster; v.writeEntry(e);
}
const lengthOf = list => list.reduce((s, x) => s + x[1], 0);
const holesOf = list => { const all = []; let c = 0; for (const [is, n] of list) { if (is) for (let k = 0; k < n; k++) all.push(c + k); c += n; } return all; };
// Each cluster's place in a file: the card's cluster, or -1 in a hole
function placesOf(v, e) {
  const l = [];
  for (const x of v.extents(e)) for (let k = 0; k < x.len; k++) l.push(x.start === H ? -1 : x.start + k);
  return l;
}
const onCard = read => new hydrafs.Volume({ read, write() { throw new Error('it\'s only looked at'); } }, { readOnly: true });
const word = (v, cluster) => v.readBlock(v.clusterBlock(cluster)).readUInt16LE(0);

// ---- The files (84 extents fill an extent block; two are in the entry), and which of their clusters are written, in what order
const some = (d, l, n) => { l = l.slice(); const out = []; while (out.length < n && l.length) out.push(l.splice(d.upTo(l.length), 1)[0]); return out; };
const FILES = {
  one: { list: [hole(150)], pick: (d, l) => some(d, l, 45) },                        // One hole, at random
  up: { list: [hole(120)], pick: (d, l) => l.slice(3, 48) },                         // From its start on
  down: { list: [hole(120)], pick: (d, l) => l.slice(-45).reverse() },               // From its end back
  many: { list: [data(1), hole(9), ...times(86, hole(2), data(1))], pick: (d, l) => some(d, l, 90) },   // Three extent blocks
  full: { list: [hole(60), data(1), ...times(42, hole(2), data(1))], pick: (d, l) => some(d, l.slice(0, 60), 30) },   // The block after the entry is full
  near: { list: [data(1), hole(5), ...times(41, hole(3), data(1))], pick: (d, l) => some(d, l, 12) },   // ... or has room for two
};
const NAMES = Object.keys(FILES);
const PROGRAM = (d, writes) => [
  'create fids 40 allot  variable buf  variable fid',
  ': fd ( n -- a ) cells fids + ;',
  ': at ( cluster -- ) 4096 um* fid @ reposition-file throw ;',
  ': put ( cluster n -- ) fd @ fid !  dup at  ' + MARK + ' + buf !  buf 2 fid @ write-file throw ;',
  ': see ( clusters n -- ) fd @ fid !  0 do i at  buf 2 fid @ read-file throw drop  buf @ .  loop ;',
  ...NAMES.map((n, i) => 's" /sd/1/' + n + '" r/w open-file throw ' + i + ' fd !  s" /sd/1/' + n + '" r/o open-file throw ' + (i + NAMES.length) + ' fd !'),
  ...writes.map(([i, c]) => c + ' ' + i + ' put'),
  ...NAMES.map((n, i) => lengthOf(FILES[n].list) + ' ' + (i + NAMES.length) + ' see'),   // (By the other fid: its entry's copy is as new)
  ...NAMES.map((n, i) => i + ' fd @ close-file throw'),
].map(l => l + '\n').join('');
const LINES = [['forth /sd/0/fill.fs >/sd/0/out', null], ['echo filled $status', 'filled']];

// Every block of the run: after each, every cluster of each file is where it was, or a hole's has a place of its own now, of zeros but
// for what's written there; the file system is sound, but for clusters lost; and a cluster that got its place keeps it
function everyBlock(card, files, notes) {
  const f = [], disk = Buffer.concat([require('fs').readFileSync(card.file)], card.blocks * BLOCK), at = n => disk.subarray(n * BLOCK, (n + 1) * BLOCK);
  const were = {}, blank = Buffer.alloc(BLOCK);
  { const v = onCard(at); for (const n of NAMES) were[n] = placesOf(v, v.tryWalk(n)); }
  let filled = 0, lost = 0, blocks = 0;
  for (let k = 0; k < card.log.length && f.length < 8; k++) {
    const { n, b } = card.log[k], wrong = what => { if (f.length < 8) f.push('block ' + k + ' of ' + card.log.length + ' (' + n + '): ' + what); };
    if (n >= card.dataStart && b.equals(blank) && at(n).equals(blank)) continue;
    at(n).set(b);
    const v = onCard(at);
    for (const name of NAMES) {
      const e = v.tryWalk(name), was = were[name], is = placesOf(v, e);
      if (is.length !== was.length || e.size !== is.length * v.cluster) { wrong(name + ' is ' + is.length + ' clusters, not ' + was.length); continue; }
      const bad = is.findIndex((c, i) => c !== was[i] && was[i] >= 0);
      if (bad >= 0) { wrong(name + '\'s cluster ' + bad + ' was at ' + was[bad] + ', and is at ' + is[bad]); continue; }
      is.forEach((c, i) => {
        if (c === was[i]) return;
        filled++;
        if (!files[name].includes(i)) wrong(name + '\'s cluster ' + i + ' has a place, and wasn\'t written');
        const w = word(v, c); if (w && w !== MARK + i) wrong(name + '\'s cluster ' + i + ' starts with ' + w);
        for (let j = 0; j < v.cblocks; j++) if (v.readBlock(v.clusterBlock(c) + j).some((x, o) => x && (j || o > 1))) wrong(name + '\'s cluster ' + i + ' isn\'t zeros');
      });
      were[name] = is;
    }
    const all = v.check(), bad = all.filter(p => !/\(lost\)|the superblock says/.test(p));
    if (all.some(p => /\(lost\)/.test(p))) lost++;
    if (bad.length) wrong(bad.slice(0, 2).join('; '));
  }
  if (!f.length) {
    const v = onCard(at), left = v.check();
    if (left.length) f.push('the card at the end: ' + left.slice(0, 3).join('; '));
    for (const n of NAMES) {
      const e = v.tryWalk(n), b = v.extentBlocks(e).length, all = v.extents(e).length;
      blocks += b;
      for (const c of files[n]) if (were[n][c] < 0 || word(v, were[n][c]) !== MARK + c) f.push(n + '\'s cluster ' + c + ' isn\'t as it was written');
      if (b > 1 + Math.ceil((all - 2) / 42)) f.push(n + '\'s ' + all + ' extents are in ' + b + ' extent blocks');
    }
  }
  notes.push(filled + ' holes\' clusters written, ' + card.log.length + ' blocks (' + (card.log.length / filled).toFixed(1) + ' each), clusters lost after ' + lost + ' of them; ' + blocks + ' extent blocks at the end');
  return f;
}
// A card's file as the run left it
const fileOf = (card, name) => { const v = onCard(card.read), e = v.tryWalk(name); return e ? v.read(e).toString('latin1') : ''; };

// ---- A card with one cluster left: a hole's cluster that would need an extent block too, and a file's next one that would, are refused,
// and the one that was taken for it is given back; then a hole's that needs none has it
const LAST_LIST = { whole: [data(1), data(1), ...times(42, hole(2), data(1))], ends: [data(1), data(1)], apart: [data(1)], small: [hole(1)] };
const LAST_FS = [
  'variable buf  variable fid',
  ': one ( cluster c-addr u -- ) r/w open-file throw fid !  4096 um* fid @ reposition-file throw',
  '  buf 2 fid @ write-file .  fid @ close-file . ;',
  '65 buf !  6 s" /sd/1/whole" one  2 s" /sd/1/ends" one  0 s" /sd/1/small" one cr',
].map(l => l + '\n').join('');
const LAST_LINES = [['forth /sd/0/last.fs', '-552 0 -552 0 0 0 '], ['echo done $status', 'done']];

module.exports = {
  tests: [
    {
      name: 'holes-cut', jsOnly: JS,
      what: 'HydraFS and the power cut: writes into the holes of files with up to four extent blocks, looked at after every block written: all of each file is where it was, and a hole\'s cluster is a hole still or has its zeros',
      init: 't_rc', cycles: 3000e6,
      get machine() {
        const d = dice(31), writes = [];
        this.files = {};
        const left = NAMES.map((n, i) => (this.files[n] = FILES[n].pick(d, holesOf(FILES[n].list))).map(c => [i, c]));
        while (left.some(l => l.length)) { const l = left[d.upTo(left.length)]; if (l.length) writes.push(l.shift()); }
        this.data = cardOf(0, 'holes0', { 'fill.fs': Buffer.from(PROGRAM(d, writes)) });
        const card = this.card = cardOf(1, 'holes1', {}), v = new hydrafs.Volume(card.file);
        for (const n of NAMES) make(v, n, FILES[n].list);
        card.dataStart = v.dataStart; v.close();
        this.card = cardAgain(card);
        return { sd: [this.data, this.card], input: typed(LINES) };
      },
      get expect() { return expected(LINES).slice(1); },
      check() {
        const f = [], got = fileOf(this.data, 'out').trim().split(/\s+/).map(Number);
        for (const n of NAMES) {
          const holes = new Set(holesOf(FILES[n].list)), written = new Set(this.files[n]);
          got.splice(0, lengthOf(FILES[n].list)).forEach((w, c) => {
            const want = written.has(c) ? MARK + c : holes.has(c) ? 0 : c + 1;
            if (w !== want && f.length < 5) f.push('the Hydra reads ' + w + ' at ' + n + '\'s cluster ' + c + ', not ' + want);
          });
        }
        this.notes = [];
        return f.length ? f : everyBlock(this.card, this.files, this.notes);
      },
    },
    {
      name: 'holes-full', jsOnly: JS,
      what: 'HydraFS with one cluster left: a write into a hole, or at a file\'s end, that would need an extent block too is refused, its cluster given back, the file as it was; one that needs none is done',
      init: 't_rc', cycles: 400e6,
      get machine() {
        const card = cardOf(1, 'holes3', {}), v = new hydrafs.Volume(card.file);
        for (const n of Object.keys(LAST_LIST)) make(v, n, LAST_LIST[n]);
        for (let i = 0; v.freeCount > 1; i++) v.put('fill' + i, Buffer.alloc((v.freeCount - 1) * v.cluster));
        v.close();
        this.card = cardAgain(card);
        return { sd: [cardOf(0, 'holes2', { 'last.fs': Buffer.from(LAST_FS) }), this.card], input: typed(LAST_LINES) };
      },
      get expect() { return expected(LAST_LINES); },
      check() {
        const v = onCard(this.card.read), f = v.check();
        const kinds = n => v.extents(v.tryWalk(n)).map(x => (x.start === H ? 'h' : 'd') + x.len).join(' ');
        for (const n of ['whole', 'ends', 'small']) { const want = n === 'small' ? 'd1' : LAST_LIST[n].map(([is, l]) => (is ? 'h' : 'd') + l).join(' '); if (kinds(n) !== want) f.push(n + '\'s extents: ' + kinds(n)); }
        if (v.freeCount) f.push(v.freeCount + ' clusters free, not 0');
        return f;
      },
    },
  ],
};
// The card once more, its file changed since cardOf took it; the blocks written to it noted
function cardAgain(card) {
  const base = require('fs').readFileSync(card.file), live = new Map();
  card.log = [];
  card.read = n => Buffer.from(live.get(n) || base.subarray(n * BLOCK, (n + 1) * BLOCK));
  card.write = (n, b) => { b = Buffer.from(b); card.log.push({ n, b }); live.set(n, b); };
  return card;
}
