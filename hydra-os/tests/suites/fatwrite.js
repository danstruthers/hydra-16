// The tests of what fat writes (programs/fat, docs/design/plans/FATWRITE.md): PCs' cards (../fatimg.js) written by the
// Hydra, then looked at by ../fatcheck.js, which knows nothing of either
'use strict';
const fs = require('fs'), path = require('path');
const { CARD_DIR, imageCard } = require('../lib/common.js');
const { dice } = require('../hybase.js');
const hydrafs = require('../../../base/tools/hydrafs.js');
const { make } = require('../fatimg.js'), { read } = require('../fatcheck.js');

const FAT_USAGE = 'usage: fat [-l] disk [path ...]\n       fat -c disk path ... to\n       fat -w[v] disk path ... [:folder]\n       fat -m disk folder ...\n       fat -d[r] disk path ...';
const input = lines => lines.map(l => {
  if (l[0].length > 127) throw new Error('a line longer than the console takes: ' + l[0]);
  return '\u0101' + l[0] + '\r';
}).join('');
const printed = lines => lines.filter(l => l[1] !== null).map(l => '% ' + l[0] + '\n' + (l[1] ? l[1] + '\n' : '') + '%');

const d = dice(7), bytes = n => Buffer.from(Array.from({ length: n }, () => d.upTo(256)));
// What a PC left on each card ...
const PC = [['README.TXT', Buffer.from('Hello from a PC\r\n')], ['My Letter to Hydra.txt', Buffer.from('Dear Hydra,\n')], ['Photos', null], ['Photos/Holiday 2026', null],
  ['Photos/Holiday 2026/beach.bmp', bytes(9000)], ['Photos/tides.txt', bytes(700)], ['Photos/a very long name that no Hydra file could have.dat', bytes(2048)], ['empty', Buffer.alloc(0)], ['big.bin', bytes(20001)]];
// ... and what the Hydra has to put there (DATE: when they were made)
const DATE = [2024, 2, 29, 23, 59, 58], since2000 = d => (Date.UTC(d[0], d[1] - 1, ...d.slice(2)) - Date.UTC(2000, 0, 1)) / 1000;
const MANY = Array.from({ length: 40 }, (_, i) => ['many/picture number ' + i + '.jpeg', Buffer.from('picture ' + i)]);
const SRC = [['readme.txt', bytes(5000)], ['LETTER.TXT', Buffer.from('x')], ['mixed.Txt', bytes(512)], ['.profile', bytes(513)], ['two.dots.gz', bytes(2047)], ['a+b [1].c', bytes(2048)],
  ['nothing', Buffer.alloc(0)], ['large', bytes(50000)], ['thirty-one characters long.text', bytes(2049)], ['photos', null], ['photos/new.txt', bytes(33)], ['photos/holiday 2026', null],
  ['photos/holiday 2026/Beach.bmp', bytes(12000)], ['many', null], ...MANY, ['deep', null], ['deep/er', null], ['deep/er/yet', null], ['deep/er/yet/file', Buffer.from('down here')], ['hollow', null]];
const NOTE = 2049 * 512 + 488;                        // Where a FAT32 card (its partition at block 2048) notes how many clusters are free
const image = o => make(Object.assign({ files: PC, mbr: true, scatter: true }, o));

// The Hydra's own card, with files on it ([path, bytes or null])
function home(name, files) {
  const f = path.join(CARD_DIR, name + '0.img');
  fs.mkdirSync(CARD_DIR, { recursive: true });
  hydrafs.setNow(since2000(DATE));
  hydrafs.mkfs(f, 16, 'HOME', undefined, true);
  const v = new hydrafs.Volume(f);
  for (const [n, b] of files) if (b) v.put(n, b); else v.mkdir(n);
  v.close();
  hydrafs.setNow(0);
  return imageCard(0, f, 32768);
}
function pcCard(name, dev, bits, img = image({ bits })) {
  const f = path.join(CARD_DIR, name + dev + '.img');
  fs.writeFileSync(f, img);
  return Object.assign(imageCard(dev, f, img.length / 512), { was: img });
}
const after = c => { c.save(); return fs.readFileSync(c.file); };
// The faults of the image img, which should have want's files (a Map) and no more clusters lost than was had
function wrong(what, img, want, was) {
  const x = read(img), out = x.faults.map(f => what + ': ' + f);
  const key = n => n.toLowerCase(), has = new Map([...x.files].map(([n, b]) => [key(n), b]));
  for (const [n, b] of want) {
    if (!has.has(key(n))) out.push(what + ': no ' + n);
    else if (b === null ? has.get(key(n)) !== null : !has.get(key(n)) || !has.get(key(n)).equals(b)) out.push(what + ': ' + n + ' isn\'t what it should be');
    has.delete(key(n));
  }
  for (const n of has.keys()) out.push(what + ': there too: ' + n);
  if (was && x.lost !== read(was).lost) out.push(what + ': ' + (x.lost - read(was).lost) + ' clusters lost');
  return out.slice(0, 12);
}
// The lists' files, a later one instead of an earlier of the same name (in any case; the first's case kept)
const merged = (...lists) => {
  const m = new Map(), as = new Map();
  for (const [n, b] of lists.flatMap(l => [...l])) {
    if (!as.has(n.toLowerCase())) as.set(n.toLowerCase(), n);
    m.set(as.get(n.toLowerCase()), b);
  }
  return m;
};

const WRITE = [
  ['cd /sd/0/src; fn e {echo status $status}; for(d in 1 2 ../f12.img) {fat -w $d *; e}', 'status\nstatus\nstatus'],
  ["for(d in 1 2 ../f12.img) {fat -m $d New 'New/Inner one' /deep/new.dir; fat -wv $d readme.txt large ':new/inner one'; e}", 'readme.txt\nlarge\nstatus\n'.repeat(3).trimEnd()],
  ['cp two.dots.gz large; echo -n >LETTER.TXT; cp readme.txt nothing', ''],
  ['for(d in 1 2 ../f12.img) {fat -w $d large LETTER.TXT nothing; e}', 'status\nstatus\nstatus'],
  ['mkdir /ram/b; fat -c 1 /many /ram/b; diff -r many /ram/b/many && echo same; fat 2 .profile | cmp .profile && echo same', null],
  ['echo all done', 'all done'],
];
const S = Object.fromEntries(SRC);
const WRITTEN = () => {
  const x = merged(PC, SRC, [['New', null], ['New/Inner one', null], ['deep/new.dir', null], ['New/Inner one/readme.txt', S['readme.txt']], ['New/Inner one/large', S.large],
    ['large', S['two.dots.gz']], ['LETTER.TXT', Buffer.alloc(0)], ['nothing', S['readme.txt']]]);
  return x;
};
// The names FAT has for some (as Windows would give them), and the date
const SHORTS = { 'mixed.Txt': 'MIXED~1 TXT', '.profile': 'PROFIL~1   ', 'two.dots.gz': 'TWODOT~1GZ ', 'a+b [1].c': 'A_B_1_~1C  ', 'thirty-one characters long.text': 'THIRTY~1TEX', many: 'MANY       ', 'many/picture number 0.jpeg': 'PICTUR~1JPE' };

const REMOVE = [
  ['cd /sd/0; fn e {echo status $status}; for(d in 1 2) {fat -d $d empty photos/tides.txt BIG.BIN; e}', 'status\nstatus'],
  ["for(d in 1 2) {fat -d $d photos; e; fat -dr $d photos; e; fat $d}", ('fat: photos: not empty (-dr: all that\'s in it too)\nstatus 1\nstatus\nREADME.TXT\nMy Letter to Hydra.txt\n').repeat(2).trimEnd()],
  ["for(d in 1 2) {fat -m $d a; fat -d $d a 'my letter to hydra.txt'; e; fat -w $d x; fat -d $d x; e}", 'status\nstatus\nstatus\nstatus'],
  ['echo all done', 'all done'],
];
const REFUSE = [
  ['cd /sd/0; fn e {echo status $status}; fat -w 1 x; e; fat -w 2 x; e; fat -m bad1 y; e; fat -dr bad2 photos; e',
    'fat: /dev/sd/1/data: not taken out cleanly: check it on a PC first\nstatus not written\nfat: /dev/sd/2/data: not taken out cleanly: check it on a PC first\nstatus not written\n' +
    'fat: bad1: its two tables differ: check it on a PC first\nstatus not written\nfat: photos: damaged\nstatus 1'],
  ['fat -dr ok /; e; fat -d ok none readme.txt/x; e; fat -w ok none . x :none; e; fat -w ok x :readme.txt; e',
    'fat: /: the disk\'s root\nstatus 1\nfat: none: not found\nfat: readme.txt/x: not a directory\nstatus 1\nfat: :none: not found\nstatus 1\nfat: :readme.txt: not a folder\nstatus 1'],
  ["fat -m ok photos 'a?b' 'c.' none/a; e; fat -w ok readme.txt photos big; e; fat -d ok ro.txt; e; fat -w ok ro.txt; e",
    'fat: photos: already there\nfat: a?b: not a name a FAT disk can have\nfat: c.: not a name a FAT disk can have\nfat: none: not found\nstatus 1\nfat: readme.txt: a file there has its name\nfat: photos: a folder there has its name\nfat: big: no room on the disk\nstatus 1\nfat: ro.txt: read-only\nstatus 1\nfat: ro.txt: the one there is read-only\nstatus 1'],
  ['fat -w ok; e; fat -w ok :a; e; fat -rw ok x; e; fat -wd ok x; e; fat -w x x; e',
    FAT_USAGE + '\nstatus usage\nfat: :a: not found\nstatus 1\n' + FAT_USAGE + '\nstatus usage\n' + FAT_USAGE + '\nstatus usage\nfat: /dev/sd/x/data: not a FAT disk\nstatus not a FAT disk'],
  ['echo all done', 'all done'],
];

// The card pulled out: what's done to it, and each file and folder that changes (path -> [as it was, as it is after]; no
// value: not there)
const CUT = [
  ["cd /sd/0; fn e {echo status $status}; fat -w 1 big.bin 'My Letter to Hydra.txt' new; e; fat -m 1 made; e", 'status\nstatus'],
  ['fat -w 1 photos; e; fat -d 1 empty; e; fat -dr 1 gone; e; echo all done', 'status\nstatus\nstatus\nall done'],
];
const CUT_PC = [...PC, ['gone', null], ['gone/one', bytes(3000)], ['gone/two', null], ['gone/two/three', bytes(5000)]];
const CUT_NEW = [['big.bin', bytes(15000)], ['My Letter to Hydra.txt', bytes(600)], ['new', bytes(7000)], ['photos', null], ['photos/tides.txt', bytes(3000)],
  ...Array.from({ length: 9 }, (_, i) => ['photos/a longer name than most ' + i, bytes(100 * i)])];
const CUT_GONE = ['empty', 'gone', 'gone/one', 'gone/two', 'gone/two/three'];
// The faults after each block that was written (log: [block, bytes] in the order they reached the card): but for the
// two tables' not being the same yet, none, each file the old one or the new, and none that doesn't change harmed
function cuts(was, log) {
  const img = Buffer.from(was), key = n => n.toLowerCase(), f = [], left = v => v === undefined ? 'missing' : 'neither the old one nor the new';
  const now = new Map(CUT_PC.map(([n, b]) => [key(n), [b]]));
  for (const [n, b] of [...CUT_NEW, ['made', null]]) { if (!now.has(key(n))) now.set(key(n), [undefined]); now.get(key(n)).push(b); }
  for (const n of CUT_GONE) now.get(n).push(undefined);
  const same = (a, b) => a === b || a && b && a.equals(b);
  let most = 0;
  const lost = read(img).lost;
  for (let i = 0; i < log.length && f.length < 8; i++) {
    log[i][1].copy(img, log[i][0] * 512);
    const x = read(img), has = new Map([...x.files].map(([n, b]) => [key(n), b])), at = 'cut after block ' + (i + 1) + ' of ' + log.length + ' (' + log[i][0] + '): ';
    f.push(...x.faults.filter(t => i === log.length - 1 || !/^FAT \d isn't as the first$/.test(t)).map(t => at + t));
    for (const [n, may] of now) if (!may.some(b => same(b, has.get(n)))) f.push(at + n + ': ' + left(has.get(n)));
    for (const n of has.keys()) if (!now.has(n)) f.push(at + 'there too: ' + n);
    most = Math.max(most, x.lost - lost);
    if (i === log.length - 1) {
      for (const [n, may] of now) if (!same(may[may.length - 1], has.get(n))) f.push('at the end ' + n + ' isn\'t as it should be');
      if (x.lost !== lost) f.push('at the end ' + (x.lost - lost) + ' clusters lost');
    }
  }
  if (log.length < 100 || !most) f.push('only ' + log.length + ' blocks written, ' + most + ' clusters lost on the way: the test tries nothing');
  return f;
}
const cutTest = bits => ({
  name: 'fatcut' + bits, what: 'a FAT' + bits + ' card pulled out after each block that fat writes (files new and replaced, folders made, joined and removed): each file the old one or the new, nothing else harmed',
  init: 't_rc', cycles: 1500e6,
  get machine() {
    const card = pcCard('fatcut' + bits, 1, bits, image({ bits, files: CUT_PC })), write = card.write, log = [];
    card.write = (n, b) => { log.push([n, Buffer.from(b)]); write(n, b); };
    this.card = card; this.log = log;
    return { sd: [home('fatcut' + bits, CUT_NEW), card], input: input(CUT) };
  },
  expect: printed(CUT),
  check() { return cuts(this.card.was, this.log); },
});

module.exports = {
  tests: [
    {
      name: 'fatwrite', what: 'fat -w and -m: files and folders to PCs\' cards (FAT16, FAT32: SD devices 1 and 2; FAT12: an image in a file), scattered ones, clusters of 512 bytes to 4K: replaced, joined, long names and short, a folder grown; each card then checked as a PC would',
      init: 't_rc', cycles: 4000e6,
      get machine() {
        const noted = image({ bits: 32 });
        noted.writeUInt32LE(12345, NOTE);
        const files = [['f12.img', image({ bits: 12, mbr: false })], ['src', null], ...SRC.map(([n, b]) => ['src/' + n, b])];
        this.cards = [home('fatwrite', files), pcCard('fatwrite', 1, 16, image({ bits: 16, per: 8 })), pcCard('fatwrite', 2, 32, noted)];
        return { sd: this.cards, input: input(WRITE) };
      },
      expect: printed(WRITE),
      check() {
        const [h, a, b] = this.cards, want = WRITTEN(), f = [];
        h.save();
        const v = new hydrafs.Volume(h.file), f12 = v.read(v.walk('f12.img'));
        v.close();
        const note = after(b).readUInt32LE(NOTE);                      // (FAT32's count of what's free: not known any more)
        if (note !== 0xFFFFFFFF) f.push('FAT32: its free clusters: ' + note);
        for (const [what, img, was] of [['FAT16', after(a), a.was], ['FAT32', after(b), b.was], ['FAT12', f12, image({ bits: 12, mbr: false })]]) {
          f.push(...wrong(what, img, want, was));
          const x = read(img).entries;
          for (const n in SHORTS) if (!x.has(n) || x.get(n).short !== SHORTS[n]) f.push(what + ': ' + n + ' is ' + (x.get(n) || {}).short);
          const d = x.get('two.dots.gz') || {};
          if (d.date !== ((DATE[0] - 1980) << 9 | DATE[1] << 5 | DATE[2]) || d.time !== (DATE[3] << 11 | DATE[4] << 5 | DATE[5] >> 1)) f.push(what + ': its date ' + d.date + ' ' + d.time);
        }
        return f;
      },
    },
    {
      name: 'fatremove', what: 'fat -d and -dr: files, empty folders, folders and all in them, off FAT16 and FAT32 cards; the clusters free again',
      init: 't_rc', cycles: 1500e6,
      get machine() {
        this.cards = [home('fatremove', [['x', Buffer.from('x')]]), pcCard('fatremove', 1, 16), pcCard('fatremove', 2, 32)];
        return { sd: this.cards, input: input(REMOVE) };
      },
      expect: printed(REMOVE),
      check() { return this.cards.slice(1).flatMap((c, i) => wrong('card ' + (i + 1), after(c), new Map([PC[0]]), c.was)); },
    },
    {
      name: 'fatrefuse', what: 'what fat won\'t write: a card not taken out cleanly, two FATs that differ, a folder with no clusters, the root, names, a file for a folder, one read-only, no room; the card as it was',
      init: 't_rc', cycles: 1500e6,
      get machine() {
        const d16 = image({ bits: 16 }), d32 = image({ bits: 32 }), at = 2048 * 512;
        for (let i = 0; i < 2; i++) d16.writeUInt16LE(0x7FFF, at + (d16.readUInt16LE(at + 14) + i * d16.readUInt16LE(at + 22)) * 512 + 2); d32[at + 65] |= 1;
        const small = () => image({ bits: 12, mbr: false, scatter: false }), bad1 = small(), bad2 = small(), ok = small();
        const len = bad1.readUInt16LE(22), root = (1 + 2 * len) * 512;
        bad1[(1 + len) * 512 + 100] ^= 1;
        const entry = (img, s) => { for (let o = root; o < root + 7168; o += 32) if (img.toString('latin1', o, o + 11) === s) return o; throw new Error('no ' + s); };
        bad2.writeUInt16LE(0, entry(bad2, 'PHOTOS~1   ') + 26);
        const e = entry(ok, 'EMPTY      ');
        ok.write('RO      TXT', e, 'latin1'); ok[e + 11] = 0x21;
        this.ok = ok; this.bad2 = bad2;
        this.cards = [home('fatrefuse', [['x', Buffer.from('x')], ['readme.txt', null], ['photos', Buffer.from('p')], ['ro.txt', Buffer.from('r')], ['big', Buffer.alloc(1500000, 5)], ['ok', ok], ['bad1', bad1], ['bad2', bad2]]),
          pcCard('fatrefuse', 1, 16, d16), pcCard('fatrefuse', 2, 32, d32)];
        return { sd: this.cards, input: input(REFUSE) };
      },
      expect: printed(REFUSE),
      check() {
        const f = [], [h, a, b] = this.cards;
        for (const c of [a, b]) if (!after(c).equals(c.was)) f.push('card ' + c.dev + ' changed');
        h.save();
        const v = new hydrafs.Volume(h.file);
        if (!v.read(v.walk('bad2')).equals(this.bad2)) f.push('bad2 changed');
        f.push(...wrong('ok', v.read(v.walk('ok')), merged(PC.filter(x => x[0] !== 'empty'), [['ro.txt', Buffer.alloc(0)]]), this.ok));
        v.close();
        return f;
      },
    },
    cutTest(16),
    cutTest(32),
  ],
};
