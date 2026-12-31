// ****************************************************************************
// folders.js - the tests of HydraFS's folders of many files (base/modules/storage/hfs/names.s): random changes in several of them at once,
// against a list that's only ever looked through: every answer, every listing, and each entry's place in its folder; and one of more
// files than an index has room for.  (../tests.js: the index)
'use strict';
const { cardOf } = require('./hybase.js');
const { dice } = require('../hybase.js');
const hydrafs = require('../../../base/tools/hydrafs.js');
const { typed, expected } = require('../lib/common.js');

const JS = 'it reads the emulated card\'s blocks as they\'re written';
const AT_ONCE = 8;                                             // A read's stat records (512 bytes)

// The index's hash of a name (names.s: HFS_IX_HASH), to have names whose hashes are alike
function hash(name) {
  let lo = 0, hi = 0;
  for (const c of Buffer.from(name)) { const t = ((lo ^ c) * 5) & 255; hi = (((hi << 1 | hi >> 7) & 255) + t) & 255; lo = hi ^ t; }
  return lo | (hi | 0x80) << 8;
}
const ALIKE = (() => {
  const by = new Map();
  for (let i = 0; i < 3000; i++) { const n = 'pic' + i + '.zsm', h = hash(n); by.set(h, [...(by.get(h) || []), n]); }
  return [].concat(...[...by.values()].filter(l => l.length > 1));
})();
const nameAt = i => i % 3 === 0 ? ALIKE[(i / 3 | 0) % ALIKE.length] : i % 3 === 1 ? 'f' + i : ('a.name.as.long.as.a.name.can.be' + i).slice(-31);

// The folders, each a list of its entries, null a free one: a new one takes the first free, or goes at the end
class Folders {
  constructor() { this.all = {}; this.fd = {}; }
  used(f) { return this.all[f].filter(n => n !== null); }
  make(f, n) { const l = this.all[f]; if (l.includes(n)) return true; const i = l.indexOf(null); if (i < 0) l.push(n); else l[i] = n; return true; }
  see(f, n) { return this.all[f].includes(n); }
  drop(f, n) { const i = this.all[f].indexOf(n); if (i < 0) return false; this.all[f][i] = null; return true; }
  name(f, n, to) { const i = this.all[f].indexOf(n); if (i < 0 || this.all[f].includes(to)) return false; this.all[f][i] = to; return true; }
  // The next names of a listing: from its first again after its last
  list(f) { const at = this.fd[f] || 0, l = this.used(f).slice(at, at + AT_ONCE); this.fd[f] = l.length ? at + l.length : 0; return l; }
}

const WORDS = [
  'create one 128 allot  variable one#  create two 128 allot  create recs 512 allot  variable fids 32 cells allot',
  ': root ( c-addr u a -- c-addr u ) >r s" /sd/1/" r@ swap move  dup 6 + >r  r> r@ swap >r 6 + swap move  r> r> swap ;',
  ': say ( ior -- ) if ." n " else ." y " then ;',
  ': see one root r/o open-file dup say if drop else close-file throw then ;',
  ': mk one root w/o create-file dup say if drop else close-file throw then ;',
  ': rm one root delete-file say ;',
  ': mv ( old new -- ) two root 2swap one root 2swap rename-file say ;',
  ': fd ( n -- a ) cells fids + ;',
  ': dir ( n c-addr u -- ) one root r/o open-file throw swap fd ! ;',
  ': .name ( a -- ) begin dup c@ ?dup while emit 1+ repeat drop space ;',
  ': more ( n -- ) fd @ dup >r recs 512 rot read-file throw  dup 0= if 0. r@ reposition-file throw then r> drop',
  '  ." <" 0 ?do recs i + .name 64 +loop ." > " ;',
];
const script = lines => Buffer.from(lines.map(l => { if (l.length > 127) throw new Error('a line too long: ' + l); return l + '\n'; }).join(''));

// count random changes and questions: each a line of Forth, and what it should say
function changes(d, model, folders, count) {
  const lines = [], says = [];
  for (let i = 0; i < count;) {
    const f = d.one(folders), pool = Math.max(50, Math.ceil(model.all[f].length * 1.3)), any = () => nameAt(d.upTo(pool));
    for (let k = 1 + d.upTo(12); k > 0; k--, i++) {                                        // (Some in a row in the same one)
      const n = d.next() < 0.3 || !model.used(f).length ? any() : d.one(model.used(f)), q = 's" ' + f + '/' + n + '" ', yes = b => says.push(b ? 'y' : 'n');
      const what = d.upTo(12);
      if (what < 3) { lines.push(q + 'see'); yes(model.see(f, n)); }
      else if (what < 7) { const m = any(); lines.push('s" ' + f + '/' + m + '" mk'); yes(model.make(f, m)); }
      else if (what < 9) { lines.push(q + 'rm'); yes(model.drop(f, n)); }
      else if (what < 11) { const m = any(); if (m === n) continue; lines.push(q + 's" ' + f + '/' + m + '" mv'); yes(model.name(f, n, m)); }
      else { lines.push(folders.indexOf(f) + ' more'); says.push('<' + model.list(f).map(x => x + ' ').join('') + '>'); }
    }
  }
  return { lines, says };
}
const opened = folders => folders.map((f, i) => i + ' s" ' + f + '" dir'), closed = folders => folders.map((f, i) => i + ' fd @ close-file throw');

const SIZES = { a: 300, b: 200, c: 100, d: 60, e: 45, f: 33, g: 20 };
const LINES = [
  ['forth /sd/0/one.fs >/sd/0/one', null],
  ['rm -r /sd/1/c; mkdir /sd/1/x; echo -n >/sd/1/x/first', null],                       // (In c's place, whose index was in use)
  ['forth /sd/0/two.fs >/sd/0/two', null],
  ['echo stop >/dev/sd/r/ctl; echo start 384K >/dev/sd/r/ctl; cat /dev/sd/r/ctl | grep banks', 'banks $00-$2f'],
  ['forth /sd/0/three.fs >/sd/0/three', null],
  ['echo done $status', 'done'],
];

const BIG = 4200;
const BIG_FS = [
  ...WORDS,
  's" big/z4199" see  s" big/none" see  s" big/z0" see  s" big/z4095" see  s" big/z4096" see',
  's" big/new1" mk  s" big/new1" see  s" big/z4150" rm  s" big/new2" mk  s" big/new2" see  s" big/z4150" see',
  's" big/z10" rm  s" big/z4100" rm  s" big/new3" mk  s" big/new4" mk  s" big/new5" mk',
  's" big/z4095" s" big/ren1" mv  s" big/z4096" s" big/ren2" mv  s" big/ren1" see  s" big/ren2" see  s" big/z4096" see',
  's" big/ren1" rm  s" big/ren2" rm  s" big/new6" mk  s" big/new7" mk  s" big/z4199" see cr',
];
const BIG_SAYS = 'y n y y y y y y y y n y y y y y y y y y n y y y y y ';
const BIG_LINES = [['forth /sd/0/big.fs', BIG_SAYS], ['echo done $status', 'done']];

// Changes with a card that won't take a block now and then: whatever each one left, the Hydra then finds what's on the card, no more
const REFUSED = { a: 300, b: 100 }, POOL = f => Array.from({ length: Math.ceil(REFUSED[f] * 1.3) }, (_, i) => nameAt(i)).filter((n, i, l) => l.indexOf(n) === i);
const REFUSED_LINES = [['forth /sd/0/some.fs >/sd/0/some', null], ['forth /sd/0/all.fs >/sd/0/all', null], ['echo done $status', 'done']];

const fileOf = (card, name) => { const v = seen(card), e = v.tryWalk(name); return e ? v.read(e).toString('latin1') : ''; };
const seen = card => new hydrafs.Volume({ read: card.read, write() { throw new Error('it\'s only looked at'); } }, { readOnly: true });
// Each entry of a folder in its place, as the list has them; and the card sound
function wrong(card, all) {
  const v = seen(card), f = v.check().slice(0, 3);
  for (const [name, want] of Object.entries(all)) {
    const is = v.entries(v.walk(name)).map(e => e.free ? null : e.name), i = Array.from({ length: Math.max(is.length, want.length) }, (_, k) => k).find(k => is[k] !== want[k]);
    if (i !== undefined) f.push(name + '\'s entry ' + i + ' (of ' + is.length + ') is ' + is[i] + ', not ' + want[i] + ' (of ' + want.length + ')');
  }
  return f;
}

// The listing at an offset (records of 64 bytes): the names there, across 64K and at the end
const LISTED_FS = [
  'create recs 128 allot  variable fd',
  ': .name ( a -- ) begin dup c@ ?dup while emit 1+ repeat drop space ;',
  ': at ( record -- ) 64 um* fd @ reposition-file throw  recs 128 fd @ read-file throw',
  '  ." <" 0 ?do recs i + .name 64 +loop ." > " ;',
  's" /sd/1/big" r/o open-file throw fd !  1022 at 1024 at 3 at 1023 at 1098 at 1099 at 1100 at 9000 at',
];
const LISTED = [
  ['ls -U /sd/1/big | wc -l', '   1100'],
  ['echo /sd/1/big/n10* | wc -w', '    111'],
  ['forth /sd/0/at.fs', '<n1022 n1023 > <n1024 n1025 > <n3 n4 > <n1023 n1024 > <n1098 n1099 > <n1099 > <> <> ', true],
  ['mv /sd/1/big /sd/0; echo moved $status; ls /sd/1', 'moved'],
  ['echo all done', 'all done'],
];

module.exports = {
  tests: [
    {
      name: 'folders', jsOnly: JS,
      what: 'HydraFS\'s folders of many files: 1,500 files made, found, renamed, removed and listed in eight folders of 20 to 300 at once, some with names whose hashes are alike; a folder made where one was removed; the same with no RAM bank left for an index: every answer, and each entry\'s place',
      init: 't_rc', cycles: 3000e6,
      get machine() {
        const d = dice(47), model = this.model = new Folders(), card = cardOf(1, 'folders1', {}), v = new hydrafs.Volume(card.file);
        for (const f in SIZES) { v.mkdir(f); model.all[f] = []; }
        for (let i = 0; i < 300; i++) for (const f in SIZES) if (i < SIZES[f]) { v.put(f + '/' + nameAt(i), Buffer.alloc(0)); model.make(f, nameAt(i)); if (!(i % 60)) v.put('between' + f + i, Buffer.alloc(9)); }
        v.close();
        const run = (folders, count) => { model.fd = {}; const { lines, says } = changes(d, model, folders, count); (this.says ||= []).push(says); return script([...WORDS, ...opened(folders), ...lines, ...closed(folders)]); };
        this.says = [];
        const files = { 'one.fs': run(Object.keys(SIZES), 700) };
        delete model.all.c; model.all.x = ['first'];
        files['two.fs'] = run(['x', 'a', 'x', 'b', 'x'].filter((x, i, l) => l.indexOf(x) === i), 400);
        files['three.fs'] = run(['a', 'b', 'x', 'g'], 300);
        this.data = cardOf(0, 'folders0', files);
        this.card = again(card);
        return { sd: [this.data, this.card], input: typed(LINES) };
      },
      get expect() { return expected(LINES).slice(2); },
      check() {
        const f = [];
        ['one', 'two', 'three'].forEach((n, k) => {
          const is = fileOf(this.data, n).match(/<[^>]*>|\S+/g) || [], want = this.says[k], i = want.findIndex((w, j) => w !== is[j]);
          if (i >= 0) f.push(n + ': answer ' + i + ' of ' + want.length + ' is ' + is[i] + ', not ' + want[i]);
          else if (is.length !== want.length) f.push(n + ': ' + is.length + ' answers, not ' + want.length + ': ' + is.slice(want.length).join(' ').slice(0, 200));
        });
        return [...f, ...wrong(this.card, this.model.all)];
      },
    },
    {
      name: 'folders-big', jsOnly: JS,
      what: 'HydraFS\'s folder of 4,200 files, more than an index has room for: those past it found, made, renamed and removed too, a new one always in the first free entry',
      init: 't_rc', cycles: 1500e6,
      get machine() {
        const card = cardOf(1, 'folders3', {}), v = new hydrafs.Volume(card.file);
        v.mkdir('big');
        const first = v.create(v.walk('big'), 'z0', 0), all = Buffer.alloc(BIG * 64), names = this.names = [];
        for (let i = 0; i < BIG; i++) { first.buf.copy(all, i * 64); all.fill(0, i * 64, i * 64 + 32); all.write('z' + i, i * 64, 'latin1'); if (i) all.writeUInt32LE(v.nextQid(), i * 64 + 36); names.push('z' + i); }
        v.write(v.walk('big'), 0, all); v.close();
        // What the program does to them
        const put = n => { const i = names.indexOf(null); if (i < 0) names.push(n); else names[i] = n; }, drop = n => { names[names.indexOf(n)] = null; };
        put('new1'); drop('z4150'); put('new2'); drop('z10'); drop('z4100'); put('new3'); put('new4'); put('new5');
        names[names.indexOf('z4095')] = 'ren1'; names[names.indexOf('z4096')] = 'ren2'; drop('ren1'); drop('ren2'); put('new6'); put('new7');
        this.card = again(card);
        return { sd: [cardOf(0, 'folders2', { 'big.fs': script(BIG_FS) }), this.card], input: typed(BIG_LINES) };
      },
      get expect() { return expected(BIG_LINES); },
      check() { return wrong(this.card, { big: this.names }); },
    },
    {
      name: 'folders-listed',
      what: 'a folder of 1,100 files (its listing longer than 64K): each listed, by ls, by a pattern, and by HyForth from any offset; moved to another card, every one of them there and none left behind',
      init: 't_rc', cycles: 4000e6,
      get machine() {
        const card = cardOf(1, 'listed1', {}), v = new hydrafs.Volume(card.file);
        this.files = Array.from({ length: 1100 }, (_, i) => ['n' + i, Buffer.from('file ' + i)]);
        v.mkdir('big');
        for (const [n, b] of this.files) v.put('big/' + n, b);
        v.close();
        this.home = cardOf(0, 'listed0', { 'at.fs': script(LISTED_FS) }); this.card = again(card);
        return { sd: [this.home, this.card], input: typed(LISTED) };
      },
      get expect() { return expected(LISTED); },
      check() {
        const names = card => { const v = seen(card), e = v.tryWalk('big'), l = e ? v.entries(e).filter(x => !x.free).map(x => [x.name, v.read(x).toString()]) : null; return l && new Map(l); };
        const here = names(this.home), left = names(this.card), f = [];
        if (!here || here.size !== 1100) f.push('moved: ' + (here && here.size) + ' files, not 1100');
        else for (const [n, b] of this.files) if (here.get(n) !== b.toString()) { f.push('moved: ' + n + ' is ' + here.get(n)); break; }
        if (left) f.push('left behind: ' + left.size + ' files');
        return f;
      },
    },
    {
      name: 'folders-refused', jsOnly: JS,
      what: 'HydraFS\'s folders of many files on a card that refuses a write now and then: files made, renamed and removed, some of it not done, or half done; then every name is found, or not, as it is on the card, and none is there twice',
      init: 't_rc', cycles: 3000e6,
      get machine() {
        const d = dice(53), model = new Folders(), card = cardOf(1, 'folders5', {}), v = new hydrafs.Volume(card.file), folders = Object.keys(REFUSED);
        for (const f of folders) { v.mkdir(f); model.all[f] = []; for (let i = 0; i < REFUSED[f]; i++) { v.put(f + '/' + nameAt(i), Buffer.alloc(0)); model.make(f, nameAt(i)); } }
        v.close();
        const { lines } = changes(d, model, folders, 400);
        this.data = cardOf(0, 'folders4', { 'some.fs': script([...WORDS, ...lines.filter(l => !/more$/.test(l))]),
          'all.fs': script([...WORDS, ...folders.flatMap(f => POOL(f).map(n => 's" ' + f + '/' + n + '" see'))]) });
        this.card = again(card); this.refused = 0;
        let left = 0;
        this.card.fault = op => { if (op !== 'w') return 0; if (!left && d.next() < 0.03) left = 1 + d.upTo(5); if (!left) return 0; left--; this.refused++; return 'refuse'; };
        return { sd: [this.data, this.card], input: typed(REFUSED_LINES) };
      },
      get expect() { return expected(REFUSED_LINES).slice(2); },
      check() {
        const f = [], v = seen(this.card), is = fileOf(this.data, 'all').trim().split(/\s+/), not = (fileOf(this.data, 'some').match(/n/g) || []).length;
        for (const d of Object.keys(REFUSED)) {
          const names = v.entries(v.walk(d)).filter(e => !e.free).map(e => e.name), twice = names.filter((n, i) => names.indexOf(n) !== i);
          if (twice.length) f.push(d + ' has twice: ' + twice.slice(0, 5).join(' '));
          for (const n of POOL(d)) { const a = is.shift(); if (a !== (names.includes(n) ? 'y' : 'n') && f.length < 8) f.push(d + '/' + n + ' is ' + (names.includes(n) ? '' : 'not ') + 'on the card, and the Hydra says ' + a); }
        }
        if (this.refused < 20) f.push('only ' + this.refused + ' writes refused');
        this.notes = [this.refused + ' writes refused, ' + not + ' answers n'];
        return f;
      },
    },
  ],
};
// The card once more, its file changed since cardOf took it
function again(card) {
  const base = require('fs').readFileSync(card.file), live = new Map();
  card.read = n => Buffer.from(live.get(n) || base.subarray(n * 512, (n + 1) * 512));
  card.write = (n, b) => { live.set(n, Buffer.from(b)); };
  return card;
}
