// ****************************************************************************
// hybase-packed.js - the tests of HyBase's databases in compressed files (docs/design/plans/COMPRESS.md, section 8): what the kernel
// keeps back of one is written before each sync, and an error of it is done with once it's said (modules/hybase/write.s, db_flush)
// (../tests.js: the index)
'use strict';
const { Database } = require('../../pc/hybase.js');
const { manyTest, cardOf, many, TICK } = require('./hybase.js');
const { cutTest } = require('./hybase-cut.js');
const { randomly, randomTest, iors, iorsWrong, after, sameAs, CHANGE_FS, REFUSED_FS, REFUSED, FULL_LINES, FAST, FAST_KEYS, FAST_FS } = require('./hybase-write.js');
const hydrafs = require('../../../base/tools/hydrafs.js');
const { dice } = require('../hybase.js');
const { typed, expected, clockOf } = require('../lib/common.js');

const FILE = 'z/w.hdb';                                     // (z: a directory whose files are compressed: cardOf)
const inZ = lines => lines.map(([l, e]) => [l.replace('/w.hdb', '/' + FILE), e]);
const FULL_Z = inZ(FULL_LINES), REFUSED_Z = REFUSED_FS.replace(/\/w\.hdb/g, '/' + FILE);
const changes = r => Buffer.from(r.lines.map(l => l + '\n').join(''), 'latin1');
const packed = (card, name, f) => { const v = new hydrafs.Volume(card.file), e = v.walk(name); if (!e.packed) f.push(name + ' isn\'t compressed'); return [v, e]; };

// A database marked while it's closed, and made plain again; one made in a marked directory
const TOOL_LINES = [
  ['fn z { ls -l1 $1 | sed \'s/ .* / /\' }; start hybase; mount \'#h\' /db; cd /sd/0; echo open m /sd/0/m >/db/ctl', null],
  ['echo make n /sd/0/z/n.hdb >/db/ctl; z z; compress m; echo $status', '-zrw-rw-rw- n.hdb\ncompress: m: busy\n1'],
  ['echo close m >/db/ctl; compress m; echo $status; z m; echo open m /sd/0/m >/db/ctl; cat /db/m/people/40:name', '\n-zrw-rw-rw- m\nperson-1760'],
  ['echo new >/db/m/people/40:name; cat /db/m/people/40:name; echo table t k:text n:number >/db/n/ctl', 'new'],
  ['echo n=1/3 >/db/n/t/k; cat /db/n/t/:; for(d in m n) echo close $d >/db/ctl; compress -d m; z m', 'k\t1/3\n--rw-rw-rw- m'],
  ['echo open m /sd/0/m >/db/ctl; cat /db/m/people/40:name', 'new'],
];

// A disk with no room for a change (150 records of random letters): it isn't done, and once there's room the next is, with nothing
// opened again
const roomRows = () => { const { word } = dice(81); return Buffer.from(Array.from({ length: 150 }, (_, i) => 'k' + i + '\t' + Array.from({ length: 12 }, () => word(6).replace(/[^a-z]/g, 'q')).join('') + 'z\n').join(''), 'latin1'); };
const ONCE_LINES = [
  ['start hybase; mount \'#h\' /db; echo open w /sd/1/z/w.hdb >/db/ctl; cd /db/w; cat /sd/0/rows >people/:name,note; ls -1 people', 'rc: write error: disk full'],
  ['rm /sd/1/fill; echo town=a >people/x; cat people/x:town; echo town=b >people/x; cat people/:town', 'a\nb'],
];

// How long changes and answers take in a compressed file: hybase-saves' and the same limits, eight times over
const SLOWER = 8;
const FAST_Z = [
  ['start hybase; mount \'#h\' /db; echo open m /sd/0/z/m >/db/ctl; echo id=5000 >/db/m/people/5000; forth </sd/0/fast.fs', null],
  ['echo done $status', null],
];

module.exports = {
  tests: [
    cutTest('z1', 51, 260, '', { name: 'hybase-packed-cut1', file: FILE }),
    cutTest('z2', 52, 260, ' 1', { name: 'hybase-packed-cut2', file: FILE }),
    randomTest('z', 53, 700, ' 1', 3000e6, { name: 'hybase-packed', what: ' to a compressed one', file: FILE }),
    {
      name: 'hybase-packed-full', what: 'HyBase: random changes to a compressed database on a card with room for some of them: "disk full" changes nothing, and those after it that fit are done',
      init: 't_rc', cycles: 3000e6,
      get machine() {
        const r = this.r = randomly(77, 1000);
        this.card = cardOf(0, 'hybasez1', { changes: changes(r), 'change.fs': Buffer.from(CHANGE_FS) });
        this.full = cardOf(1, 'hybasez2', { z: null, [FILE]: r.start }, 8 * 1024);
        return { sd: [this.card, this.full], input: typed(FULL_Z) };
      },
      get expect() { return expected(FULL_Z).slice(1); },
      check() {
        const f = [], got = iors(this.card), db = Database.open(this.r.start), full = got.filter(e => e === 'E_NOSPC').length;
        this.notes = [full + ' of ' + got.length + ' refused'];
        if (full < 10 || full > got.length - 200) f.push(full + ' changes found the disk full');
        this.r.want = after(got, 'E_NOSPC', this.r, db);
        sameAs(this.full, FILE, db, iorsWrong(this.card, this.r, f, got));
        packed(this.full, FILE, f);
        return f;
      },
    },
    {
      name: 'hybase-packed-refused', what: 'HyBase: random changes to a compressed database on a card that refuses some of the writes, at any place in a save: a change it can\'t save isn\'t done, and the database, opened again, is as it was before it',
      init: 't_rc', cycles: 3000e6,
      get machine() {
        const r = this.r = randomly(79, 400);
        this.card = cardOf(0, 'hybasez3', { changes: changes(r), 'change.fs': Buffer.from(REFUSED_Z) });
        this.bad = cardOf(1, 'hybasez4', { z: null, [FILE]: r.start });
        this.bad.fault = REFUSED(r);
        return { sd: [this.card, this.bad], input: typed(FULL_Z) };
      },
      get expect() { return expected(FULL_Z).slice(1); },
      check() {
        const f = [], got = iors(this.card), db = Database.open(this.r.start), bad = got.filter(e => e === 'E_MEDIA').length;
        this.notes = [bad + ' of ' + got.length + ' not saved, ' + this.r.refused + ' writes refused'];
        if (bad < 10) f.push(bad + ' changes met a refused write');
        this.r.want = after(got, 'E_MEDIA', this.r, db);
        return sameAs(this.bad, FILE, db, iorsWrong(this.card, this.r, f, got));
      },
    },
    manyTest('hybase-packed-many', 'hybasez7', 'z/m', 4, ' in a compressed file: values on ask and by name, the table read through, and how long they take'),
    {
      name: 'hybase-packed-saves', what: 'HyBase: how long a change takes in a compressed database of 5,000 records, and as the PC\'s tool has it all',
      init: 't_rc', cycles: 3000e6,
      get machine() { const db = this.db = many(); this.card = cardOf(0, 'hybasez5', { z: null, 'z/m': db.file(), 'fast.fs': Buffer.from(FAST_FS) }); return { sd: [this.card], input: typed(FAST_Z) }; },
      expect: ['\ndone\n'],
      check(m, out) {
        const f = [], db = this.db, ms = [...out.matchAll(/^ticks (\d+)/gm)].map(x => +x[1] * TICK / FAST_KEYS.length);
        FAST.forEach(([what, a, b], i) => { const most = SLOWER * (clockOf(m) === 2 ? a : b); if (!(ms[i] <= most)) f.push(what + ': ' + ms[i] + ' ms, more than ' + most); });
        db.put('people', 5000n, {});
        for (const [, , , , does] of FAST) for (const k of FAST_KEYS) does(db, BigInt(k));
        db.command('index people town');
        sameAs(this.card, 'z/m', db, f);
        const [v, e] = packed(this.card, 'z/m', f), on = v.extents(e).reduce((n, x) => n + x.len, 0) * v.cluster;
        this.notes = ['in ms: ' + ms.slice(0, 4).join(', ') + '; the index in ' + ms[4] * FAST_KEYS.length / 1000 + ' s; ' + e.size + ' bytes in ' + on];
        return f;
      },
    },
    {
      name: 'hybase-packed-room', what: 'HyBase: a change to a compressed database that a full disk has no room for isn\'t done, and once there\'s room the next is: the error isn\'t said twice',
      init: 't_rc', cycles: 400e6,
      get machine() { return { sd: [cardOf(0, 'hybasez8', { rows: roomRows() }), cardOf(1, 'hybasez9', { z: null, [FILE]: randomly(80, 1).start }, 512)], input: typed(ONCE_LINES) }; },
      get expect() { return expected(ONCE_LINES); },
    },
    {
      name: 'hybase-packed-tools', what: 'HyBase and compress: a database marked while it\'s closed, changed, and made plain again; one made in a marked directory',
      init: 't_rc', cycles: 2000e6,
      get machine() { return { sd: [cardOf(0, 'hybasez6', { z: null, m: many().file() })], input: typed(TOOL_LINES) }; },
      get expect() { return expected(TOOL_LINES); },
    },
  ],
};
