// hybase.js: the checks of pc/hybase.js, HyBase's databases on the PC (docs/design/plans/HYBASE.md, step 1): random changes and
// questions against a plain list, the saved database whole at every moment, each kind of damage found, what's refused, and its
// command line.  hybaseChanges() and hybaseRest() return what's wrong, as a test's check does.
//
// Usage: node hybase.js [SEED [CHANGES]]
'use strict';
const fs = require('fs');
const path = require('path');
const { spawnSync } = require('child_process');
const { Database, escapeName, headers, crc32, main } = require('../pc/hybase.js');
const { parse, show, cmp } = require('./ref/numref.js');

const PAGE = 512, TOOL = path.join(__dirname, '..', 'pc', 'hybase.js');
const text = v => v === null ? '' : typeof v === 'string' ? v : show(v);
const order = (a, b) => typeof a === 'string' ? Buffer.compare(Buffer.from(a, 'latin1'), Buffer.from(b, 'latin1')) : cmp(a, b);
const slashed = s => s.split('\\').join('\\\\').split('\n').join('\\n').split('\t').join('\\t');

// Random things from a seed (mulberry32)
function dice(seed) {
  const next = () => { seed = seed + 0x6D2B79F5 | 0; let t = Math.imul(seed ^ seed >>> 15, 1 | seed); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };
  const upTo = n => Math.floor(next() * n), one = a => a[upTo(a.length)];
  const word = (most) => { let s = ''; for (let n = 1 + upTo(most); n > 0; n--) s += next() < 0.04 ? one(['/', '=', ':', ',', '%', '..', '*', '\n', '\t', '\\', ' ', '\xE9', '~', '.']) : 'abcdefghij'[upTo(10)]; return s; };
  const number = () => parse(one([() => upTo(40) - 10, () => upTo(200000) - 100000, () => (upTo(2000) - 500) / 8, () => (upTo(40) - 20) + '/' + (1 + upTo(12)), () => '9'.repeat(1 + upTo(40)), () => one(['0.5', '1/2', '0.0', '0', '1.0'])])() + '');
  return { next, upTo, one, word, number };
}

// ---- Changes and questions, against a list that's only ever looked through

function randomChanges(f, seed, changes) {
  const { next, upTo, one, word, number } = dice(seed), db = Database.create({ now: () => 5 }), was = f.length;
  // Tables of both kinds of key: a short record and a long one.  The list: { columns: [[name, kind]], records: [values] }
  const list = {
    people: { columns: [['name', 'text'], ['grade', 'number'], ['town', 'text'], ['note', 'text']], records: [] },
    readings: { columns: [['at', 'number'], ['value', 'number'], ['what', 'text']], records: [] },
  };
  const some = (kind, most) => kind === 'number' ? number() : word(most);
  for (const [t, { columns }] of Object.entries(list)) db.command('table ' + t + ' ' + columns.map(c => c.join(':')).join(' '));
  const indexes = new Set(), index = (t, c) => { const k = t + ' ' + c; db.command((indexes.has(k) ? 'drop ' : 'index ') + k); if (!indexes.delete(k)) indexes.add(k); };
  index('people', 'grade'); index('people', 'town'); index('readings', 'value');

  const row = (r, is) => is.map(i => slashed(text(r[i]))).join('\t') + '\n';
  const sorted = t => t.records.slice().sort((a, b) => order(a[0], b[0]));
  const plainDump = () => Object.keys(list).map(n => {
    const t = list[n], all = t.columns.map((_, i) => i);
    return t.records.length ? '\nload ' + n + '\n' + sorted(t).map(r => row(r, all)).join('') : '';
  }).join('');
  const dump = d => d.dump().replace(/^(table|index) .*\n/gm, '');
  const copy = () => JSON.stringify(plainDump());

  // A question of one or two conditions, and its answer from the list
  const ask = () => {
    const n = one(Object.keys(list)), t = list[n], conds = [];
    for (let k = 1 + upTo(2); k > 0; k--) {
      const i = upTo(t.columns.length), kind = t.columns[i][1], has = t.records.filter(r => r[i] !== null), pick = () => has.length && next() < 0.7 ? one(has)[i] : some(kind, 3), say = v => escapeName(text(v));
      let a = pick(), b = pick(); if (order(a, b) > 0) [a, b] = [b, a];
      const start = kind === 'text' ? a.slice(0, 1 + upTo(2)) : '';
      conds.push({ i, ...one([
        () => ({ s: say(a), ok: v => order(v, a) === 0 }), () => ({ s: say(a) + '..', ok: v => order(v, a) >= 0 }), () => ({ s: '..' + say(b), ok: v => order(v, b) <= 0 }),
        () => ({ s: say(a) + '..' + say(b), ok: v => order(v, a) >= 0 && order(v, b) <= 0 }), () => ({ s: '', ok: () => true }),
        kind === 'text' ? () => ({ s: say(start) + '*', ok: v => v.startsWith(start) }) : () => ({ s: say(a), ok: v => order(v, a) === 0 })])() });
    }
    const first = conds[0].i, by = first === 0 || indexes.has(n + ' ' + t.columns[first][0]) ? first : 0, cols = one([null, [0], [first, 0], t.columns.map((_, i) => i)]);
    const found = sorted(t).filter(r => conds.every(c => r[c.i] !== null && c.ok(r[c.i])));
    const place = new Map(found.map((r, i) => [r, i]));
    found.sort((a, b) => order(a[by], b[by]) || place.get(a) - place.get(b));
    const name = n + '/' + conds.map(c => t.columns[c.i][0] + '=' + c.s).join(one([',', '/'])) + (cols ? ':' + cols.map(i => t.columns[i][0]).join(',') : '');
    const want = found.map(r => cols ? row(r, cols) : escapeName(text(r[0])) + '\n').join('');
    let got; try { got = db.answer(name); } catch (e) { got = e.stack; }
    if (got !== want) f.push('seed ' + seed + ': ' + JSON.stringify(name) + ' gives ' + JSON.stringify(got.slice(0, 300)) + ', not ' + JSON.stringify(want.slice(0, 300)));
  };

  let saved = copy(), most = 0;
  for (let k = 1; k <= changes && f.length < was + 5; k++) {
    // More put in than taken out, then the other way about, so that pages are split and joined
    const n = one(Object.keys(list)), t = list[n], growing = k % 5000 < 3500, what = next(), key = t.records.length && next() < (growing ? 0.3 : 0.9) ? one(t.records)[0] : some(t.columns[0][1], 8);
    const old = t.records.find(r => order(r[0], key) === 0), named = r => Object.fromEntries(t.columns.map((c, i) => [c[0], r[i]]));
    const value = i => next() < 0.15 ? null : some(t.columns[i][1], i === 3 && next() < 0.3 ? 100 : 10);
    if (what < (growing ? 0.85 : 0.2)) {
      const r = t.columns.map((_, i) => i ? value(i) : key), keep = next() < 0.4;
      if (keep) for (let i = 1; i < r.length; i++) if (next() < 0.5) r[i] = undefined;
      const given = named(r); for (const c in given) if (given[c] === undefined) delete given[c];
      db.put(n, key, given, keep);
      const to = r.map((v, i) => v === undefined ? old ? old[i] : null : v);
      if (old) { to[0] = old[0]; t.records.splice(t.records.indexOf(old), 1, to); } else t.records.push(to);
    } else if (what < 0.9) {
      if (old) { db.remove(n, key); t.records.splice(t.records.indexOf(old), 1); }
    } else if (what < 0.985) {
      const to = some(t.columns[0][1], 8), there = t.records.find(r => order(r[0], to) === 0);
      let said = ''; try { db.rename(n, key, to); } catch (e) { said = e.code; }
      const want = !old ? 'E_NOENT' : there && there !== old ? 'E_EXIST' : '';
      if (said !== want) f.push('seed ' + seed + ', change ' + k + ': a rename says ' + (said || 'nothing') + ', not ' + (want || 'nothing'));
      if (!want) old[0] = to;
    } else if (what < 0.995) index(n, one(t.columns.slice(1, 3))[0]);
    else if (t.columns.length < 9) { const c = ['more' + t.columns.length, one(['text', 'number'])]; db.command('column ' + n + ' ' + c.join(':')); t.columns.push(c); t.records.forEach(r => r.push(null)); }
    most = Math.max(most, t.records.length);
    if (k % 20 === 0) ask();
    // Saves of a few changes, then fifty of them not saved
    if (k % 100 && k % 100 < 50 && next() < 0.2) db.save();
    if (k % 100 === 50) { db.save(); saved = copy(); }
    if (k % 100) continue;
    // The file as it is, not saved yet, is the last one saved: nothing of that is written over
    if (JSON.stringify(dump(Database.open(db.file()))) !== saved) f.push('seed ' + seed + ', change ' + k + ': a change not saved shows in the file');
    db.save(); saved = copy();
    const c = Database.check(db.file()), d = JSON.stringify(dump(db));
    if (c.problems.length || c.notes.length) f.push('seed ' + seed + ', change ' + k + ': ' + [...c.problems, ...c.notes].slice(0, 3).join('; '));
    if (d !== saved) f.push('seed ' + seed + ', change ' + k + ': it isn\'t the list: ' + firstDifference(d, saved));
    if (k % 1000 === 0) {
      const again = Database.open(db.file());
      if (JSON.stringify(dump(again)) !== saved) f.push('seed ' + seed + ', change ' + k + ': opened again it isn\'t the list');
      // Changes given up, and the same made afresh from its dump
      const all = db.dump(); db.remove('people', list.people.records[0][0]); db.command('drop readings'); db.undo();
      if (db.dump() !== all || Database.check(db.file()).problems.length) f.push('seed ' + seed + ', change ' + k + ': undo doesn\'t give it back');
      const fresh = Database.create(); fresh.restore(all); fresh.save();
      if (fresh.dump() !== all || Database.check(fresh.file()).problems.length) f.push('seed ' + seed + ', change ' + k + ': its dump makes another');
    }
  }
  return { db, most };
}
function firstDifference(a, b) { let i = 0; while (a[i] === b[i]) i++; return i + ': ' + a.slice(Math.max(0, i - 40), i + 40) + ' | ' + b.slice(Math.max(0, i - 40), i + 40); }

// ---- Damage

// A database of a few hundred records and an index, and where its pages are
function sample() {
  const db = Database.create({ now: () => 5 });
  db.command('table t name:text grade:number'); db.command('index t grade');
  for (let i = 0; i < 400; i++) db.put('t', 'k' + String(i * 7 % 400).padStart(3, '0'), { grade: BigInt(i % 90) });
  db.save();
  return db;
}

function damage(f) {
  const db = sample(), good = db.file(), pageOf = (type, tree) => { const h = headers(good).good; let p = h.roots[tree]; while (good[p * PAGE] !== type) p = good.readUInt16LE(p * PAGE + 6); return p * PAGE; };
  const leaf = pageOf(1, 1), branch = pageOf(2, 1), entry = pageOf(1, 2), slot = (b, at, i) => b.readUInt16LE(at + 8 + 2 * i), head = (db.generation & 1) * PAGE;
  const seal = b => b.writeUInt32LE(crc32(b.subarray(head, head + 508)), head + 508);
  if (Database.check(good).problems.length) { f.push('the sample isn\'t sound: ' + Database.check(good).problems[0]); return; }
  const kinds = [
    ['a page used twice', /used twice/, b => { const c = branch + slot(b, branch, 1); b.writeUInt16LE(b.readUInt16LE(branch + 6), c + 1 + b[c]); }],
    ['keys out of order', /out of order/, b => { const a = slot(b, leaf, 0); b.writeUInt16LE(slot(b, leaf, 1), leaf + 8); b.writeUInt16LE(a, leaf + 10); }],
    ['a key its branch puts elsewhere', /isn't between/, b => { b[leaf + slot(b, leaf, b[leaf + 2] - 1) + 8] = 0x7A; }],
    ['both headers', /checksum/, b => { b[20] ^= 1; b[PAGE + 20] ^= 1; }],
    ['no headers', /HYBASE/, b => b.fill(0, 0, 2 * PAGE)],
    ['a header in the other\'s place', /belongs in the other/, b => b.copy(b, PAGE - head, head, head + PAGE)],
    ['another format', /format is 2/, b => { b[6] = b[PAGE + 6] = 2; for (const h of [0, PAGE]) b.writeUInt32LE(crc32(b.subarray(h, h + 508)), h + 508); }],
    ['a page past the end', /isn't one of the file's/, b => b.writeUInt16LE(60000, branch + 6)],
    ['a page that\'s a header', /isn't one of the file's/, b => b.writeUInt16LE(1, branch + 6)],
    ['a file cut short', /bytes, not the/, null],
    ['a page of another kind', /neither a leaf nor a branch/, b => { b[leaf] = 7; }],
    ['a page of another tree', /it says it's tree/, b => { b[leaf + 1] = 2; }],
    ['two cells in one place', /overlap/, b => b.writeUInt16LE(slot(b, leaf, 1), leaf + 8)],
    ['a cell past the page', /cell 0 is at|goes past|length/, b => b.writeUInt16LE(600, leaf + 8)],
    ['a record\'s length', /length/, b => { b[leaf + slot(b, leaf, 0)] = 250; }],
    ['a value that isn\'t one', /tag|number|more than/, b => { const c = leaf + slot(b, leaf, 0); b[c + 12] = 0xD0; }],
    ['an index with one too few', /is without/, b => { b[entry + 2]--; }],
    ['an index with another value', /the table hasn't/, b => { const c = entry + slot(b, entry, 0); b[c] = 0x7F; }],
    ['a leaf with nothing in it', /nothing in it/, b => { b[leaf + 2] = 0; }],
    ['a tree nobody has', /isn't in the design/, b => { b.writeUInt16LE(5, head + 16 + 2 * 40); seal(b); }],
    ['a table without its tree', /is without/, b => { b.writeUInt16LE(0, head + 16 + 2 * 2); seal(b); }],
  ];
  for (const [name, want, spoil] of kinds) {
    const b = Buffer.from(good), r = Database.check(name === 'a file cut short' ? b.subarray(0, b.length - 3 * PAGE) : (spoil(b), b));
    if (!r.problems.some(p => want.test(p))) f.push('damage, ' + name + ': check says ' + (r.problems.slice(0, 2).join('; ') || 'it\'s sound'));
  }
  // A header cut short by a save is no damage: the other one is the database as it was
  const old = db.dump(); db.put('t', 'zz', {}); db.save();
  const torn = Buffer.from(db.file()), at = (db.generation & 1) * PAGE; torn.fill(0xA5, at + 200, at + PAGE);
  const r = Database.check(torn);
  if (r.problems.length || r.notes.length !== 1) f.push('a header cut short: ' + JSON.stringify(r));
  if (Database.open(torn).dump() !== old) f.push('a header cut short: it isn\'t the database as it was');
  // Whatever is wrong with a file, check answers
  const { upTo, one } = dice(3), names = new Set();
  for (let k = 0; k < 1500; k++) {
    const b = Buffer.from(good.subarray(0, k % 9 ? good.length : upTo(good.length)));
    for (let i = 1 + upTo(4); i > 0; i--) b[one([leaf, branch, entry, head, upTo(b.length)]) + upTo(PAGE)] = one([0, 255, upTo(256)]);
    if (k & 1 && b.length > head + PAGE) seal(b);
    try { if (Database.check(b).problems.length) names.add(k); } catch (e) { f.push('damage ' + k + ': check itself fails: ' + e.stack.split('\n').slice(0, 3).join(' ')); return; }
  }
  if (names.size < 500) f.push('of 1500 files with damage only ' + names.size + ' aren\'t sound');
}

// ---- Names, what's refused, and a full database

function small(f) {
  const same = (name, got, want) => { if (got !== want) f.push(name + ': ' + JSON.stringify(got) + ', not ' + JSON.stringify(want)); };
  const wrong = (name, code, work) => { let said = 'taken'; const was = db.dump(); try { work(); } catch (e) { said = e.code || e.stack; } same(name, said, code); same(name + ' (after it)', db.dump(), was); };
  const db = Database.create({ now: () => 9 });
  db.restore('table students name:text grade:number year:number\nindex students grade\ntable half at:number what:text\n\nload students\nann\t95\t2\nbob\t72.5\t1\r\nhalf/day\t1/3\ncy\t95\t1\ndi\n\nload half\n0.5\ta\\tb\\\\c\\n\n-3\tx\n');
  for (const [name, want] of [
    ['students', 'ann\nbob\ncy\ndi\nhalf%2Fday\n'], ['students/', 'ann\nbob\ncy\ndi\nhalf%2Fday\n'], ['students/ann', 'name=ann\ngrade=95\nyear=2\n'], ['students/ann:grade,year', '95\t2\n'],
    ['students/ann:', 'ann\t95\t2\n'], ['students/di:grade', '\n'], ['students/grade=90..', 'ann\ncy\n'], ['students/grade=90../ann', 'name=ann\ngrade=95\nyear=2\n'],
    ['students/grade=90..,year=1:name', 'cy\n'], ['students/grade=90../year=1/:name', 'cy\n'], ['students/grade=..90:name,grade', 'half/day\t1/3\nbob\t72.5\n'], ['students/grade=:name', 'half/day\nbob\nann\ncy\n'],
    ['students/year=1..2:name', 'ann\nbob\ncy\n'], ['students/name=b*', 'bob\n'], ['students/name=b..cy', 'bob\ncy\n'], ['students/grade=100..', ''], ['students/half%2Fday:name', 'half/day\n'],
    ['half/1%2F2', 'at=0.5\nwhat=a\\tb\\\\c\\n\n'], ['half/:', '-3\tx\n0.5\ta\\tb\\\\c\\n\n'],
  ]) { let got; try { got = db.answer(name); } catch (e) { got = e.message; } same(name, got, want); }
  for (const s of ['.', '..', 'a..b', '%2E', 'x*', '*x', 'a/b=c:d,e%', 'n\nl', '~', 'a.b']) { db.put('students', s, {}); same('the name ' + escapeName(s), db.answer('students/' + escapeName(s) + ':name').slice(0, -1), slashed(s)); same('its = ' + escapeName(s), db.answer('students/name=' + escapeName(s)), escapeName(s) + '\n'); db.remove('students', s); }
  same('.', escapeName('.') + ' ' + escapeName('..') + ' ' + escapeName('a*') + ' ' + escapeName('*a'), '%2E %2E%2E a%2A *a');
  // An answer to what isn't there, or isn't a question
  for (const [name, code] of [['nobody', 'E_NOENT'], ['students/zed', 'E_NOENT'], ['students/grade=..90/ann', 'E_NOENT'], ['students/ann/x', 'E_NOENT'], ['half/x', 'E_NOENT'], ['students/ann:age', 'E_INVAL'],
    ['students/age=3', 'E_INVAL'], ['students/grade=x', 'E_INVAL'], ['students/grade=9*', 'E_INVAL'], ['students/%4', 'E_INVAL'], ['students/%00', 'E_INVAL'], ['students/name=a=b', 'E_INVAL']]) wrong(name, code, () => db.answer(name));
  const long = 'x'.repeat(64);
  for (const [line, code] of [['table log a:text', 'E_INVAL'], ['table 3 a:text', 'E_INVAL'], ['table half a:text', 'E_EXIST'], ['table u a:text a:number', 'E_EXIST'], ['table u a', 'E_INVAL'], ['table u', 'E_INVAL'], ['table u a:real', 'E_INVAL'],
    ['table u ' + Array.from({ length: 33 }, (_, i) => 'c' + i + ':text').join(' '), 'E_TOOBIG'], ['table abcdefghijklmnop a:text', 'E_INVAL'], ['column half what:text', 'E_EXIST'], ['column u a:text', 'E_NOENT'],
    ['index students name', 'E_EXIST'], ['index students grade', 'E_EXIST'], ['index students age', 'E_INVAL'], ['drop u', 'E_NOENT'], ['drop students year', 'E_NOENT'], ['drop', 'E_INVAL'], ['fly', 'E_INVAL']]) wrong(line.slice(0, 40), code, () => db.command(line));
  wrong('a key of 64', 'E_TOOBIG', () => db.put('students', long, {})); wrong('a record of 241', 'E_TOOBIG', () => db.put('half', 1n, { what: 'x'.repeat(232) })); wrong('another key', 'E_INVAL', () => db.put('half', 1n, { at: 2n }));
  wrong('no such column', 'E_INVAL', () => db.put('half', 1n, { age: 2n })); wrong('remove', 'E_NOENT', () => db.remove('half', 7n)); wrong('load: no key', 'E_INVAL', () => db.load('students', '3\n', ['grade']));
  wrong('load: three of two', 'E_INVAL', () => db.load('half', '1\ta\tb\n')); wrong('load: a \\q', 'E_INVAL', () => db.load('half', '1\t\\q\n'));
  db.put('half', 1n, { what: 'x'.repeat(231) }); same('a record of 240', db.get('half', 1n).values[1].length, 231);
  wrong('an index of a long value', 'E_TOOBIG', () => db.command('index half what'));
  // Half of it by its columns; what isn't said stays; a record's version and time; equal numbers are one key, as first written
  db.load('students', '99\tann\n', ['grade', 'name']); same('load of two columns', db.answer('students/ann:'), 'ann\t99\t2\n');
  const r = db.get('students', 'ann'); same('version and time', r.version + ' ' + r.time, '2 9');
  db.put('half', parse('1/2'), { what: 'y' }); same('1/2 is 0.5', db.answer('half/0.5:'), '0.5\ty\n');
  // Two of the biggest records in a page, and trees again after a drop
  for (let i = 0; i < 40; i++) db.put('half', BigInt(i * 17 % 40 + 100), { what: 'z'.repeat(230) });
  db.command('drop half'); db.command('table again a:text'); db.save(); same('after a drop', Database.check(db.file()).problems.join('; '), ''); same('its design', db.design().join('; '), 'table again a:text; table students name:text grade:number year:number; index students grade');
  // 63 trees and no more
  const many = Database.create(); for (let i = 0; i < 63; i++) many.command('table t' + i + ' a:text'); let said = ''; try { many.command('table u a:text'); } catch (e) { said = e.code; } same('a 64th tree', said, 'E_NOSPC');
  // Full: the change that doesn't fit isn't made, the ones before it stand, and one that makes room is
  const full = Database.create({ limit: 64 }); full.command('table t k:number v:text'); full.save(); said = ''; let n = 0;
  try { for (;; n++) { full.put('t', BigInt(n), { v: 'v'.repeat(200) }); if (n % 5 === 4) full.save(); } } catch (e) { said = e.code; }
  same('full', said, 'E_NOSPC'); same('full: its records', full.answer('t').split('\n').length - 1, n); full.undo(); same('full, undone', full.answer('t').split('\n').length - 1, n - n % 5);
  same('full: sound', Database.check(full.file()).problems.join('; '), ''); if (n < 60) f.push('full at ' + n + ' records');
  // Records put in in order fill their pages
  const inOrder = Database.create(); inOrder.command('table t k:number a:text b:number'); for (let i = 0; i < 2000; i++) inOrder.put('t', BigInt(i), { a: 'a'.repeat(34), b: BigInt(i) }); inOrder.save();
  const c = Database.check(inOrder.file()); if (c.problems.length || c.records !== 2000 || c.used > 250) f.push('2000 records in order take ' + c.used + ' pages: ' + c.problems.slice(0, 2).join('; '));
}

// ---- Its command line

function commandLine(f) {
  const at = path.join(__dirname, '..', 'obj', 'hybase-' + process.pid); fs.mkdirSync(at, { recursive: true });
  const run = (...args) => { const said = [], say = b => said.push(Buffer.from(b)); if (args[1]) args[1] = path.join(at, args[1]); if (args[2] === 'd.txt') args[2] = path.join(at, args[2]); if (args[3]) args[3] = path.join(at, args[3]); const n = main(args, say, say); return (n + '\n' + Buffer.concat(said).toString('latin1')).split(at + path.sep).join(''); };
  const same = (name, got, want) => { if (got !== want) f.push('hybase.js ' + name + ': ' + JSON.stringify(got) + ', not ' + JSON.stringify(want)); };
  const dump = 'table t name:text n:number\nindex t n\n\nload t\nann\t2\ncaf\xE9\t1\n';
  try {
    fs.writeFileSync(path.join(at, 'd.txt'), dump, 'latin1'); fs.writeFileSync(path.join(at, 'r.txt'), 'x\t5\nann\t7\n');
    same('make', run('make', 'a.hdb', 'd.txt'), '0\n'); same('make again', run('make', 'a.hdb'), '1\nhybase: a.hdb: It\'s there already\n'); same('dump', run('dump', 'a.hdb'), '0\n' + dump);
    same('load', run('load', 'a.hdb', 't', 'r.txt'), '0\n'); same('ls', run('ls', 'a.hdb'), '0\nt\n'); same('ls t/n=2..:name', run('ls', 'a.hdb', 't/n=2..:name,n'), '0\nx\t5\nann\t7\n');
    same('ls of caf\xE9', run('ls', 'a.hdb', 't/caf\xE9:n'), '1\nhybase: a.hdb: There\'s no t/caf\xC3\xA9:n\n');    // (A name typed is UTF-8, and this file's isn't)
    same('check', run('check', 'a.hdb'), '0\na.hdb: ok: 1 tables, 3 records, 5 of its 32 pages used\n'); const r = spawnSync(process.execPath, [TOOL, 'dump', 'a.hdb'], { cwd: at, encoding: 'latin1' }); same('dump, as a program', r.status + r.stdout + r.stderr, '0' + dump.replace('ann\t2', 'ann\t7') + 'x\t5\n');
    same('no command', run('fly', 'a.hdb').split(':')[0], '2\nUsage');
    fs.writeFileSync(path.join(at, 'b.hdb'), 'nothing'); same('check of another file', run('check', 'b.hdb'), '1\nheader 0: it isn\'t there\nheader 1: it isn\'t there\n');
    same('what\'s left', fs.readdirSync(at).sort().join(' '), 'a.hdb b.hdb d.txt r.txt');
  } finally { fs.rmSync(at, { recursive: true, force: true }); }
}

// The two tests' (suites/pc.js): apart, so that they run at the same time
const caught = (f, what, work) => { try { work(); } catch (e) { f.push(what + ': ' + e.stack.split('\n').slice(0, 6).join(' ')); } return f; };
function hybaseChanges(seed = 1, changes = 10000) {
  const f = [];
  return caught(f, 'seed ' + seed, () => { const { most } = randomChanges(f, seed, changes); if (!f.length && changes >= 10000 && most < 500) f.push('the list never had more than ' + most + ' records'); });
}
function hybaseRest() { const f = []; for (const part of [small, damage, commandLine]) caught(f, part.name, () => part(f)); return f; }

if (require.main === module) {
  const f = [...hybaseRest(), ...hybaseChanges(Number(process.argv[2]) || 1, Number(process.argv[3]) || 10000)];
  f.forEach(x => console.log(x)); console.log(f.length ? f.length + ' wrong' : 'ok'); process.exitCode = f.length ? 1 : 0;
}

// A database with something of all there is: words (text keys, those a name has to escape among them), sums (numbers of
// every kind) and deep (long keys alike for most of their length: a tree of three levels).  OUT: it, saved
function mixed(seed, n) {
  const { next, upTo, word, number } = dice(seed), db = Database.create({ now: () => 0x1000 + upTo(100000000) });
  const maybe = v => next() < 0.2 ? null : v();
  for (const l of ['table words word:text what:text size:number', 'table sums n:number why:text', 'table deep key:text n:number text:text', 'index words size', 'index deep n']) db.command(l);
  for (let i = 0; i < n; i++) {
    db.put('words', word(next() < 0.3 ? 40 : 8), { what: maybe(() => word(60)), size: maybe(number) });
    db.put('sums', number(), { why: maybe(() => word(20)) });
    db.put('deep', 'the same start of a key, forty or so: ' + String(upTo(1000000)).padStart(6, '0'), { n: parse(upTo(50) + ''), text: maybe(() => word(90)) });
  }
  db.save();
  return db;
}

module.exports = { hybaseChanges, hybaseRest, mixed, dice };
