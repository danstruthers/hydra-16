#!/usr/bin/env node
// hybase.js: HyBase's databases on the PC (docs/design/plans/HYBASE.md): made, filled, read with the names the Hydra's
// driver reads (/db/school/students/grade=90..:name,grade), and checked.  It's a version of the format of its own, which
// the driver's files are checked against.
//
// Usage: node hybase.js make  FILE.hdb [DUMP.txt]                 a new database: empty, or what a dump says
//        node hybase.js load  FILE.hdb TABLE ROWS.txt [COLUMNS]   records put in: a line each, a tab between columns.
//                                                                 COLUMNS (name,grade) says which they are, the key among
//                                                                 them (all, in the table's order)
//        node hybase.js dump  FILE.hdb                            all of it as text: what make takes
//        node hybase.js ls    FILE.hdb [NAME]                     what a name says: its tables; students/ or
//                                                                 students/grade=90.. (keys); students/ann (a record);
//                                                                 students/:name,grade (values)
//        node hybase.js check FILE.hdb                            whether it's sound (1 if it isn't)
//
// A dump is the commands that make its tables, as the driver's ctl has them, then for each table that has records a line
// "load TABLE", its records as a : name gives them, and an empty line:
//
//     table students name:text grade:number
//     index students grade
//
//     load students
//     ann<tab>95
//
// In a value, a new line, a tab and a backslash are \n, \t and \\.  In a name, % and two hex digits stand for a character
// that means something there: / = : , % .. and a * at the end.
//
// From Node: { Database, HyError, escapeName } = require('./hybase.js')
//   db = Database.create() or Database.open(buffer); db.command('table t name:text'); db.put('t', 'ann', { grade: 95n });
//   db.get, remove, rename, records, answer(name); db.save() or undo(); db.buf, the file; Database.check(buffer)
// Text is a string of bytes (a character each, latin1), a number numfmt.js's, and nothing null.
'use strict';
const fs = require('fs');
const { encode, decode, parse, show, cmp } = require('../tests/ref/numref.js');

const PAGE = 512, HEAD = 8, ROOM = PAGE - HEAD;           // A page, a node's own part, and what its cells and their places have
const ROOTS = 16, TREES = 64, SUM = 508;                  // The header's: the roots, how many, and the checksum
const GROW = 32, PAGES = 65536;                           // Pages added at a time, and the most
const LEAF = 1, BRANCH = 2, NOTHING = 0xFF;
const RECORD_MAX = 240, KEY_MAX = 63, NAME_MAX = 15, COLUMNS_MAX = 32;
const FREE = 0, USED = 1, TAKEN = 2, LEFT = 3;            // A page: free; the saved database's; this change's; the saved
                                                          // one's that this change has let go of (free once it's saved)
const TEXT = 0, NUMBER = 1, KINDS = ['text', 'number'];
const DESIGN = { name: '', tree: 0, columns: [{ name: 'key', kind: TEXT }, { name: 'name', kind: TEXT }, { name: 'kind', kind: NUMBER }, { name: 'tree', kind: NUMBER }] };
const EPOCH = Date.UTC(2000, 0, 1) / 1000;
const hydraNow = () => Math.max(0, Math.floor(Date.now() / 1000 - new Date().getTimezoneOffset() * 60 - EPOCH));   // (The Hydra's clock: local)

class HyError extends Error { constructor(code, text) { super(text); this.code = code; } }
const fail = (code, text) => { throw new HyError(code, text); };

const CRC = new Uint32Array(256).map((_, i) => { for (let k = 0; k < 8; k++) i = i & 1 ? 0xEDB88320 ^ (i >>> 1) : i >>> 1; return i; });
function crc32(b) { let c = ~0; for (const v of b) c = CRC[(c ^ v) & 255] ^ (c >>> 8); return ~c >>> 0; }

// ---- Values, and the cells they make

// The order in a tree: nothing first, then text by its bytes and numbers by value
const compare = (a, b) => a === null || b === null ? (a !== null) - (b !== null) : typeof a === 'string' ? (a < b ? -1 : a > b ? 1 : 0) : cmp(a, b);
function compareKeys(a, b) { for (let i = 0; i < a.length; i++) { const c = compare(a[i], b[i]); if (c) return c; } return 0; }

function valueBytes(v) {
  if (v === null) return Buffer.from([NOTHING]);
  if (typeof v !== 'string') return Buffer.from(encode(v));
  if (v.length > RECORD_MAX) fail('E_TOOBIG', 'A record is ' + RECORD_MAX + ' bytes at most');
  return Buffer.concat([Buffer.from([v.length]), Buffer.from(v, 'latin1')]);
}
const keyLength = v => valueBytes(v).length - (typeof v === 'string' ? 1 : 0);
const same = (a, b) => valueBytes(a).equals(valueBytes(b));     // (1/2 and 0.5 are equal, but not the same)

// How many bytes the stored number at b[at] has
function numberSize(b, at) {
  const t = b[at];
  if (t < 0x80) return 1;
  if (t < 0xA0) return 2 + (t & 15);
  if (t < 0xA2) return 2 + b[at + 1];
  if (t >= 0xB0 && t < 0xC0) return 1 + numberSize(b, at + 1);
  if (t === 0xC0) return 3 + numberSize(b, at + 3);
  if (t === 0xC1 || t === 0xC2) { const n = 1 + numberSize(b, at + 1); return n + numberSize(b, at + n); }
  throw new Error('a number has the tag ' + t);
}

// The value at at.i, which goes past it
function readValue(b, at, kind) {
  if (at.i >= b.length) throw new Error('a value goes past its cell');
  const from = at.i;
  if (b[from] === NOTHING) { at.i++; return null; }
  at.i += kind === TEXT ? 1 + b[from] : numberSize(b, from);
  if (!(at.i <= b.length)) throw new Error('a value goes past its cell');
  if (kind === NUMBER) return decode(b.subarray(from, at.i));
  if (b[from] === 0) throw new Error('a text is empty');
  return b.toString('latin1', from + 1, at.i);
}

// A record: { version, time, values }, its key the first of them
function recordCell(r) {
  let n = r.values.length;
  while (n > 1 && r.values[n - 1] === null) n--;
  const body = Buffer.concat(r.values.slice(0, n).map(valueBytes)), out = Buffer.alloc(7 + body.length);
  if (out.length > RECORD_MAX) fail('E_TOOBIG', 'A record is ' + RECORD_MAX + ' bytes at most');
  out[0] = out.length; out.writeUInt16LE(r.version, 1); out.writeUInt32LE(r.time, 3);
  body.copy(out, 7);
  return out;
}
function readRecord(b, table) {
  const at = { i: 7 }, values = table.columns.map(c => at.i < b.length ? readValue(b, at, c.kind) : null);
  if (at.i !== b.length) throw new Error('a record has more than its table\'s columns');
  return { version: b.readUInt16LE(1), time: b.readUInt32LE(3), values };
}

// The least that comes after the key a and not after b: text cut short, a number whole
function between(a, b) {
  const i = b.findIndex((v, k) => compare(a[k], v) !== 0), out = b.map((v, k) => k <= i ? v : null);
  if (typeof b[i] === 'string') { let n = 1; while (compare(b[i].slice(0, n), a[i]) <= 0) n++; out[i] = b[i].slice(0, n); }
  return out;
}

// ---- Names

const plainName = s => /^[A-Za-z][A-Za-z0-9_-]*$/.test(s) && s.length <= NAME_MAX;
const escapeName = s => s.replace(/^\.$|\.\.+|[%\/=:,\x00-\x1F\x7F]|\*$/g, m => [...m].map(c => '%' + c.charCodeAt(0).toString(16).toUpperCase().padStart(2, '0')).join(''));
function unescapeName(s) {
  if (/%(?![0-9A-Fa-f]{2})|%00/.test(s)) fail('E_INVAL', 'In a name, % has two hex digits after it (and not 00): ' + s);
  return s.replace(/%(..)/g, (_, h) => String.fromCharCode(parseInt(h, 16)));
}
const showValue = v => v === null ? '' : typeof v === 'string' ? v : show(v);
const escapeText = s => s.replace(/[\\\n\t]/g, c => ({ '\\': '\\\\', '\n': '\\n', '\t': '\\t' })[c]);
function unescapeText(s) {
  return s.replace(/\\(.?)/g, (_, c) => ({ '\\': '\\', n: '\n', t: '\t' })[c] || fail('E_INVAL', 'In a value, \\ has n, t or \\ after it: ' + s));
}

// A value from its text, for a column; no text is nothing
function valueOf(s, column) {
  if (s === '') return null;
  if (column.kind === NUMBER) { const v = parse(s); return v === null ? fail('E_INVAL', column.name + ' is a number: ' + s) : v; }
  return s.includes('\0') ? fail('E_INVAL', 'A text can\'t have a 0 byte') : s;
}

// ---- The database

class Database {
  // A new one: generation 0 in page 0 and 1 in page 1, both with nothing in them
  static create(opt = {}) {
    const db = new Database(opt);
    db.buf = Buffer.alloc(GROW * PAGE); db.pages = GROW; db.roots = new Array(TREES).fill(0);
    db.generation = -1;
    db.state = new Uint8Array(PAGES); db.state.fill(USED, 0, 2);
    db.changed = true; db.save(); db.changed = true; db.save();
    return db;
  }

  static open(buf, opt = {}) {
    const db = new Database(opt), h = headers(buf).good;
    if (!h) fail('E_INVAL', 'It isn\'t a HyBase database: neither header is good');
    Object.assign(db, { buf: Buffer.from(buf), pages: h.pages, roots: h.roots, generation: h.generation, state: new Uint8Array(PAGES) });
    db.state.fill(USED, 0, 2);
    // The pages in use: the branches name them all
    const mark = page => { db.state[page] = USED; if (db.buf[page * PAGE] === BRANCH) { const n = db.node(page); mark(n.left); n.cells.forEach(c => mark(c.to)); } };
    db.loadDesign(true);
    db.roots.forEach(r => { if (r) mark(r); });
    db.keep();
    return db;
  }

  static check(buf) { return check(buf); }

  constructor(opt) { this.limit = opt.limit || PAGES; this.now = opt.now || hydraNow; this.nodes = new Map(); this.tables = new Map(); this.shapes = new Map(); this.changed = false; this.next = 2; this.before = null; }

  // What the saved database is, to go back to
  keep() { this.saved = { roots: this.roots.slice(), pages: this.pages }; this.changed = false; }

  save() {
    if (!this.changed) return;
    this.generation++;
    const h = Buffer.alloc(PAGE);
    h.write('HYBASE', 0, 'latin1'); h[6] = 1;
    h.writeUInt32LE(this.generation, 8); h.writeUInt16LE(this.pages & 0xFFFF, 12);
    this.roots.forEach((r, i) => h.writeUInt16LE(r, ROOTS + 2 * i));
    h.writeUInt32LE(crc32(h.subarray(0, SUM)), SUM);
    h.copy(this.buf, (this.generation & 1) * PAGE);
    this.settle(USED, FREE);
    this.keep();
  }

  undo() {
    this.settle(FREE, USED);
    this.roots = this.saved.roots.slice(); this.pages = this.saved.pages;
    this.nodes.clear(); this.loadDesign(); this.changed = false;
  }
  settle(taken, left) { for (let i = 2; i < this.pages; i++) if (this.state[i] === TAKEN) this.state[i] = taken; else if (this.state[i] === LEFT) this.state[i] = left; this.next = 2; }

  // ---- Pages

  take() {
    for (let i = this.next; i < this.pages; i++) if (this.state[i] === FREE) { this.touch(i); this.state[i] = TAKEN; this.next = i + 1; return i; }
    if (this.pages + GROW > this.limit) fail('E_NOSPC', 'The database is full');
    if ((this.pages + GROW) * PAGE > this.buf.length) this.buf = Buffer.concat([this.buf, Buffer.alloc(Math.max(GROW * PAGE, Math.min(this.buf.length, (PAGES - this.pages) * PAGE)))]);
    this.next = this.pages; this.pages += GROW;
    return this.take();
  }
  release(page) { this.touch(page); this.nodes.delete(page); if (this.state[page] === TAKEN) { this.state[page] = FREE; this.next = Math.min(this.next, page); } else this.state[page] = LEFT; }
  file() { return this.buf.subarray(0, this.pages * PAGE); }        // (buf has more, so that growing is quick)

  node(page) {
    let n = this.nodes.get(page);
    if (!n) this.nodes.set(page, n = readNode(this.buf.subarray(page * PAGE, (page + 1) * PAGE), t => this.shape(t)));
    return n;
  }
  // A node written: over itself if this change made its page, else in a new one
  write(page, n) {
    if (page && this.state[page] !== TAKEN) { this.release(page); page = 0; }
    if (page) this.touch(page); else page = this.take();
    const b = this.buf.subarray(page * PAGE, (page + 1) * PAGE);
    let end = PAGE;
    b.fill(0);
    b[0] = n.type; b[1] = n.tree; b[2] = n.cells.length; b.writeUInt16LE(n.left || 0, 6);
    n.cells.forEach((c, i) => { const raw = cellBytes(n, c); end -= raw.length; raw.copy(b, end); b.writeUInt16LE(end, HEAD + 2 * i); });
    b.writeUInt16LE(end, 4);
    this.nodes.set(page, n);
    return page;
  }

  // ---- Trees.  A tree with nothing in it has no root (0), so there's never an empty leaf

  // What a tree's keys are: its table's, or an index's value and the record's key
  shape(tree) {
    if (tree === 0) return { table: DESIGN, kinds: [TEXT] };
    if (this.shapes.has(tree)) return this.shapes.get(tree);
    throw new Error('tree ' + tree + ' isn\'t in the design');
  }

  insert(tree, k, raw) {
    if (!this.roots[tree]) { this.roots[tree] = this.write(0, { type: LEAF, tree, cells: [{ k, raw }] }); return; }
    const { page, split } = this.insertAt(this.roots[tree], k, raw);
    this.roots[tree] = split ? this.write(0, { type: BRANCH, tree, left: page, cells: [split] }) : page;
  }
  insertAt(page, k, raw) {
    const n = this.node(page), cells = n.cells.slice();
    let i;
    if (n.type === LEAF) {
      i = place(cells, k);
      cells.splice(i, i < cells.length && compareKeys(cells[i].k, k) === 0 ? 1 : 0, { k, raw });
      return this.fit(page, { ...n, cells }, i === cells.length - 1);
    }
    i = childOf(cells, k);
    const r = this.insertAt(i < 0 ? n.left : cells[i].to, k, raw), m = { ...n, cells };
    if (i < 0) m.left = r.page; else cells[i] = { k: cells[i].k, to: r.page };
    if (r.split) cells.splice(i + 1, 0, r.split);
    return this.fit(page, m, i + 1 >= cells.length - 1);
  }
  // A node written, as two if it's more than a page: in halves, or, when what was put in is its last, that alone in the
  // second, so that records put in in order fill their pages
  fit(page, n, last) {
    const sizes = n.cells.map(c => cellBytes(n, c).length + 2), all = sizes.reduce((a, b) => a + b, 0);
    if (all <= ROOM) return { page: this.write(page, n) };
    let at = n.cells.length - 1;
    if (!last) {
      let sum = 0, best = Infinity;
      for (let i = 1, s = sizes[0]; i < n.cells.length; s += sizes[i++]) if (Math.abs(all - 2 * s) < best) { best = Math.abs(all - 2 * s); at = i; sum = s; }
      if (sum > ROOM || all - sum > ROOM) throw new Error('a page can\'t be halved');
    }
    const low = n.cells.slice(0, at), high = n.cells.slice(at);
    if (n.type === LEAF) {
      const p = this.write(page, { ...n, cells: low });
      return { page: p, split: { k: between(low[at - 1].k, high[0].k), to: this.write(0, { ...n, cells: high }) } };
    }
    const mid = high.shift(), p = this.write(page, { ...n, cells: low });
    return { page: p, split: { k: mid.k, to: this.write(0, { ...n, left: mid.to, cells: high }) } };
  }

  delete(tree, k) {
    let root = this.deleteAt(this.roots[tree], k), n;
    while (root && (n = this.node(root)).type === BRANCH && !n.cells.length) { this.release(root); root = n.left; }
    this.roots[tree] = root;
  }
  // The page a node is in then, 0 if nothing is left of it
  deleteAt(page, k) {
    const n = this.node(page), cells = n.cells.slice(), m = { ...n, cells };
    if (n.type === LEAF) {
      const i = place(cells, k);
      if (i === cells.length || compareKeys(cells[i].k, k)) throw new Error('what\'s to be deleted isn\'t there');
      cells.splice(i, 1);
    } else {
      const i = childOf(cells, k), p = this.deleteAt(i < 0 ? n.left : cells[i].to, k);
      if (p) {
        if (i < 0) m.left = p; else cells[i] = { k: cells[i].k, to: p };
        if (sizeOf(this.node(p)) < ROOM / 2 && !this.join(m, i)) this.join(m, i - 1);
      }
      else if (i >= 0) cells.splice(i, 1);
      else if (cells.length) m.left = cells.shift().to;
      else m.left = 0;
    }
    if (!cells.length && !m.left) { this.release(page); return 0; }
    return this.write(page, m);
  }
  // A branch's i'th page (-1 its left) and the next made one, if they fit in one
  join(m, i) {
    if (i < -1 || i + 1 >= m.cells.length) return false;
    const p = i < 0 ? m.left : m.cells[i].to, next = m.cells[i + 1], a = this.node(p), b = this.node(next.to);
    const n = { ...a, cells: [...a.cells, ...(a.type === BRANCH ? [{ k: next.k, to: b.left }] : []), ...b.cells] };
    if (sizeOf(n) > ROOM) return false;
    this.release(next.to);
    const to = this.write(p, n);
    if (i < 0) m.left = to; else m.cells[i] = { k: m.cells[i].k, to };
    m.cells.splice(i + 1, 1);
    return true;
  }

  // A tree's cells in order, from a key on (null: all)
  *walk(tree, from = null) { if (this.roots[tree]) yield* this.walkAt(this.roots[tree], from); }
  *walkAt(page, from) {
    const n = this.node(page);
    if (n.type === LEAF) { for (let i = from ? place(n.cells, from) : 0; i < n.cells.length; i++) yield n.cells[i]; return; }
    let i = from ? childOf(n.cells, from) : -1;
    yield* this.walkAt(i < 0 ? n.left : n.cells[i].to, from);
    while (++i < n.cells.length) yield* this.walkAt(n.cells[i].to, null);
  }
  find(tree, k) { for (const c of this.walk(tree, k)) return compareKeys(c.k, k) ? null : c; return null; }

  // ---- The design: a table of its own, tree 0, with a record for each column: "students/00", its name, its kind, and its
  // tree (the first one's the table's, another's its index's)

  loadDesign(marking) {
    this.tables = new Map(); this.shapes = new Map();
    if (marking) this.nodes.clear();
    for (const c of this.walk(0)) {
      const [key, name, kind, tree] = readRecord(c.raw, DESIGN).values, t = key.slice(0, -3), n = Number(key.slice(-2));
      if (!this.tables.has(t)) this.tables.set(t, { name: t, tree: Number(tree), columns: [] });
      const table = this.tables.get(t);
      if (n !== table.columns.length) throw new Error('the design\'s ' + key + ' is out of place');
      table.columns.push({ name, kind: Number(kind), index: n && tree !== null ? Number(tree) : 0 });
    }
    for (const t of this.tables.values()) {
      this.shapes.set(t.tree, { table: t, kinds: [t.columns[0].kind] });
      for (const c of t.columns) if (c.index) this.shapes.set(c.index, { table: null, kinds: [c.kind, t.columns[0].kind] });
    }
  }
  designPut(t, i) {
    const c = t.columns[i], tree = i ? c.index || null : t.tree, key = t.name + '/' + String(i).padStart(2, '0');
    this.insert(0, [key], recordCell({ version: 1, time: 0, values: [key, c.name, BigInt(c.kind), tree === null ? null : BigInt(tree)] }));
  }
  freeTree() { for (let i = 1; i < TREES; i++) if (!this.shapes.has(i)) return i; return fail('E_NOSPC', 'A database has ' + (TREES - 1) + ' tables and indexes at most'); }
  table(name) { return this.tables.get(name) || fail('E_NOENT', 'There\'s no table ' + name); }
  column(t, name) { const i = t.columns.findIndex(c => c.name === name); return i < 0 ? fail('E_INVAL', t.name + ' has no column ' + name) : i; }

  // A command, as the driver's ctl takes it
  command(line) {
    const [what, name, ...rest] = line.trim().split(/\s+/);
    const column = s => { const m = /^([^:]*):(text|number)$/.exec(s); return m && plainName(m[1]) ? { name: m[1], kind: KINDS.indexOf(m[2]), index: 0 } : fail('E_INVAL', 'A column is NAME:text or NAME:number, its name a letter, then letters, digits, _ and -, ' + NAME_MAX + ' at most: ' + s); };
    const wants = (ok) => { if (!ok) fail('E_INVAL', 'It isn\'t a command: ' + line); };
    this.changing(() => {
      if (what === 'table') {
        wants(rest.length);
        if (!plainName(name) || ['ctl', 'log', 'new', 'ask'].includes(name)) fail('E_INVAL', 'A table can\'t be called ' + name);
        if (this.tables.has(name)) fail('E_EXIST', 'There\'s a table ' + name + ' already');
        const t = { name, tree: this.freeTree(), columns: rest.map(column) };
        if (t.columns.length > COLUMNS_MAX) fail('E_TOOBIG', 'A table has ' + COLUMNS_MAX + ' columns at most');
        if (new Set(t.columns.map(c => c.name)).size !== t.columns.length) fail('E_EXIST', 'Two columns have one name: ' + line);
        t.columns.forEach((c, i) => this.designPut(t, i));
      } else if (what === 'column') {
        wants(rest.length === 1);
        const t = this.table(name), c = column(rest[0]);
        if (t.columns.some(d => d.name === c.name)) fail('E_EXIST', name + ' has a column ' + c.name + ' already');
        if (t.columns.length === COLUMNS_MAX) fail('E_TOOBIG', 'A table has ' + COLUMNS_MAX + ' columns at most');
        this.designPut({ ...t, columns: [...t.columns, c] }, t.columns.length);
      } else if (what === 'index') {
        wants(rest.length === 1);
        const t = this.table(name), i = this.column(t, rest[0]), c = t.columns[i];
        if (!i || c.index) fail('E_EXIST', name + ' has its records by ' + c.name + ' already');
        c.index = this.freeTree();
        this.designPut(t, i); this.loadDesign();
        for (const { values } of this.records(name)) if (values[i] !== null) this.indexPut(c, values[i], values[0]);
      } else if (what === 'drop') {
        wants(name && rest.length < 2);
        const t = this.table(name), empty = tree => { const all = p => { const n = this.node(p); if (n.type === BRANCH) [n.left, ...n.cells.map(c => c.to)].forEach(all); this.release(p); }; if (this.roots[tree]) all(this.roots[tree]); this.roots[tree] = 0; };
        if (rest.length) {
          const i = this.column(t, rest[0]);
          if (!t.columns[i].index) fail('E_NOENT', name + ' has no index of ' + rest[0]);
          empty(t.columns[i].index); t.columns[i].index = 0; this.designPut(t, i);
        } else {
          empty(t.tree);
          t.columns.forEach((c, i) => { if (c.index) empty(c.index); this.delete(0, [name + '/' + String(i).padStart(2, '0')]); });
        }
      } else wants(false);
      this.loadDesign();
    });
  }
  // The commands that would make its tables
  design() {
    const out = [];
    for (const t of this.tables.values()) {
      out.push('table ' + t.name + ' ' + t.columns.map(c => c.name + ':' + KINDS[c.kind]).join(' '));
      for (const c of t.columns) if (c.index) out.push('index ' + t.name + ' ' + c.name);
    }
    return out;
  }

  // ---- Records

  // A change, whole or not at all: an error part way (a full database) leaves this one as it was before
  changing(work) {
    const { roots, pages, changed } = this, before = this.before = new Map();
    this.roots = roots.slice(); this.changed = true;
    try { work(); } catch (e) {
      for (const [p, was] of before) { this.state[p] = was.state; was.bytes.copy(this.buf, p * PAGE); }
      Object.assign(this, { roots, pages, changed, next: 2 });
      this.nodes.clear(); this.loadDesign();
      throw e;
    } finally { this.before = null; }
  }
  touch(page) { if (this.before && !this.before.has(page)) this.before.set(page, { state: this.state[page], bytes: Buffer.from(this.buf.subarray(page * PAGE, (page + 1) * PAGE)) }); }

  fitKey(v) { if (keyLength(v) > KEY_MAX) fail('E_TOOBIG', 'A key, or a value in a column with an index, is ' + KEY_MAX + ' bytes at most'); }
  indexPut(c, v, key) { this.fitKey(v); this.insert(c.index, [v, key], Buffer.concat([valueBytes(v), valueBytes(key)])); }

  get(name, key) { const t = this.table(name), c = this.find(t.tree, [key]); return c ? readRecord(c.raw, t) : null; }
  *records(name) { const t = this.table(name); for (const c of this.walk(t.tree)) yield readRecord(c.raw, t); }

  // A record put: { column: value }.  One there already is replaced, or, with keep, has its other columns kept
  put(name, key, values, keep = false) {
    const t = this.table(name), old = key === null ? null : this.get(name, key);
    if (key === null) fail('E_INVAL', 'A record has a key');
    this.fitKey(key);
    const r = { version: old ? old.version + 1 & 0xFFFF : 1, time: this.now(), values: old && keep ? old.values.slice() : t.columns.map(() => null) };
    r.values[0] = old ? old.values[0] : key;                // (Its key as it was first written: 1/2 or 0.5)
    for (const [c, v] of Object.entries(values)) {
      const i = this.column(t, c);
      if (i) r.values[i] = v; else if (v === null || compare(v, key)) fail('E_INVAL', 'The record of ' + showValue(key) + ' has another key: ' + showValue(v));
    }
    const raw = recordCell(r);
    t.columns.forEach((c, i) => { if (c.index && r.values[i] !== null) this.fitKey(r.values[i]); });
    this.changing(() => { this.reindex(t, old, r); this.insert(t.tree, [r.values[0]], raw); });
  }
  reindex(t, old, r) {
    t.columns.forEach((c, i) => {
      if (!c.index) return;
      const a = old ? old.values[i] : null, b = r ? r.values[i] : null;
      if (old && r && same(a, b)) return;
      if (a !== null) this.delete(c.index, [a, old.values[0]]);
      if (b !== null) this.indexPut(c, b, r.values[0]);
    });
  }
  remove(name, key) {
    const t = this.table(name), old = this.get(name, key);
    if (!old) fail('E_NOENT', 'There\'s no ' + showValue(key) + ' in ' + name);
    this.changing(() => { this.reindex(t, old, null); this.delete(t.tree, [key]); });
  }
  rename(name, from, to) {
    const t = this.table(name), old = this.get(name, from);
    if (!old) fail('E_NOENT', 'There\'s no ' + showValue(from) + ' in ' + name);
    if (to === null) fail('E_INVAL', 'A record has a key');
    if (compare(from, to) && this.get(name, to)) fail('E_EXIST', 'There\'s a ' + showValue(to) + ' in ' + name + ' already');
    this.fitKey(to);
    const r = { version: old.version + 1 & 0xFFFF, time: this.now(), values: [to, ...old.values.slice(1)] }, raw = recordCell(r);
    this.changing(() => { this.reindex(t, old, null); this.delete(t.tree, [from]); this.reindex(t, null, r); this.insert(t.tree, [to], raw); });
  }

  // ---- Questions: names, from the table on

  // One condition: { i, low, high, start }, both ends in, null for no end; start, what the text starts with
  condition(t, s) {
    const at = s.indexOf('='), i = this.column(t, s.slice(0, at)), c = t.columns[i], v = s.slice(at + 1);
    if (v.includes('=')) fail('E_INVAL', 'A condition has one =: ' + s);
    const end = x => valueOf(unescapeName(x), c), dots = v.indexOf('..');
    if (dots >= 0) return { i, low: end(v.slice(0, dots)), high: end(v.slice(dots + 2)), start: null };
    if (v.endsWith('*')) return c.kind === TEXT ? { i, low: end(v.slice(0, -1)), high: null, start: unescapeName(v.slice(0, -1)) } : fail('E_INVAL', c.name + ' is a number: ' + v);
    const x = end(v);
    return { i, low: x, high: x, start: null };
  }

  // A name taken apart: { table, conditions, key (null: a folder), columns (null: not values) }
  question(name) {
    const parts = name.split('/').filter(s => s !== '' && s !== '.'), t = this.table(parts.shift() || ''), q = { table: t, conditions: [], key: null, columns: null };
    parts.forEach((s, n) => {
      const colon = s.indexOf(':'), what = colon < 0 ? s : s.slice(0, colon);
      if (q.key !== null || q.columns) fail('E_NOENT', 'There\'s nothing in ' + parts.slice(0, n).join('/'));
      if (colon >= 0) {
        const c = s.slice(colon + 1);
        q.columns = c === '' ? t.columns.map((_, i) => i) : c.split(',').map(x => this.column(t, x));
      }
      if (what.includes('=')) q.conditions.push(...what.split(',').map(x => this.condition(t, x)));
      else if (what !== '') {
        const text = unescapeName(what);
        q.key = t.columns[0].kind === TEXT ? text : parse(text);
        if (q.key === null) fail('E_NOENT', 'There\'s no ' + text + ' in ' + t.name);
      }
    });
    return q;
  }

  // The records a question picks, in its first condition's order if that's the key's or an index's
  *select(q) {
    const t = q.table, past = (c, v) => c.high !== null && compare(v, c.high) > 0 || c.start !== null && !v.startsWith(c.start);
    const right = r => q.conditions.every(c => { const v = r.values[c.i]; return v !== null && (c.low === null || compare(v, c.low) >= 0) && !past(c, v); });
    if (q.key !== null) { const r = this.get(t.name, q.key); if (r && right(r)) yield r; return; }
    const c = q.conditions[0], index = c && t.columns[c.i].index;
    if (c && (index || !c.i)) {
      for (const cell of this.walk(index || t.tree, c.low === null ? null : index ? [c.low, null] : [c.low])) {
        if (past(c, cell.k[0])) return;
        const r = index ? this.get(t.name, cell.k[1]) : readRecord(cell.raw, t);
        if (right(r)) yield r;
      }
    } else for (const r of this.records(t.name)) if (right(r)) yield r;
  }

  // What a name reads as, as the driver's ask gives it: a record's lines, a folder's keys, or values
  answer(name) {
    const q = this.question(name), t = q.table, lines = [];
    for (const r of this.select(q)) {
      if (q.columns) lines.push(q.columns.map(i => escapeText(showValue(r.values[i]))).join('\t'));
      else if (q.key === null) lines.push(escapeName(showValue(r.values[0])));
      else t.columns.forEach((c, i) => { if (r.values[i] !== null) lines.push(c.name + '=' + escapeText(showValue(r.values[i]))); });
    }
    if (q.key !== null && !lines.length) fail('E_NOENT', 'There\'s no ' + name);
    return lines.map(l => l + '\n').join('');
  }

  // Lines of values, a tab between columns, put in; the columns not among them stay as they are
  load(name, text, columns = null) {
    const t = this.table(name), which = columns ? columns.map(c => this.column(t, c)) : t.columns.map((_, i) => i);
    let n = 0;
    if (!which.includes(0)) fail('E_INVAL', 'The columns must have the key, ' + t.columns[0].name + ', among them');
    for (const line of text.split('\n')) {
      n++;
      if (line.replace(/\r$/, '') === '') continue;
      const parts = line.replace(/\r$/, '').split('\t'), values = {};
      try {
        if (parts.length > which.length) fail('E_INVAL', 'It has ' + parts.length + ' values for ' + which.length + ' columns');
        which.forEach((i, k) => { values[t.columns[i].name] = valueOf(unescapeText(parts[k] || ''), t.columns[i]); });
        this.put(name, values[t.columns[0].name], values, true);
      } catch (e) { if (e instanceof HyError) e.message = 'Line ' + n + ': ' + e.message; throw e; }
    }
  }

  dump() {
    let out = this.design().map(l => l + '\n').join('');
    for (const t of this.tables.keys()) { const rows = this.answer(t + '/:'); if (rows) out += '\nload ' + t + '\n' + rows; }
    return out;
  }
  // What a dump says, done
  restore(text) {
    const lines = text.split('\n').map(l => l.replace(/\r$/, ''));
    for (let i = 0; i < lines.length; i++) {
      const m = /^load (\S+)$/.exec(lines[i]);
      try {
        if (m) { const from = i + 1; while (i + 1 < lines.length && lines[i + 1] !== '') i++; this.load(m[1], lines.slice(from, i + 1).join('\n')); }
        else if (lines[i].trim()) this.command(lines[i]);
      } catch (e) { if (e instanceof HyError) e.message = (m ? 'load ' + m[1] : 'Line ' + (i + 1)) + ': ' + e.message; throw e; }
    }
  }
}

// ---- Nodes

// Where a key goes among cells: before the first that isn't less
function place(cells, k) { let a = 0, b = cells.length; while (a < b) { const m = a + b >> 1; if (compareKeys(cells[m].k, k) < 0) a = m + 1; else b = m; } return a; }
// Which of a branch's pages a key is in: the last whose separator isn't more; -1 the page before them all
function childOf(cells, k) { const i = place(cells, k); return i < cells.length && compareKeys(cells[i].k, k) === 0 ? i : i - 1; }
function cellBytes(n, c) { return n.type === LEAF ? c.raw : c.raw || (c.raw = Buffer.concat([...c.k.map(valueBytes), Buffer.from([c.to & 255, c.to >> 8])])); }
const sizeOf = n => n.cells.reduce((a, c) => a + cellBytes(n, c).length + 2, 0);

// A page's node: { type, tree, left, cells: [{ k, raw, to }] }.  shape(tree) is what its keys are.  An error if it can't be one
function readNode(b, shape) {
  const type = b[0], tree = b[1], count = b[2], start = b.readUInt16LE(4), cells = [];
  if (type !== LEAF && type !== BRANCH) throw new Error('it\'s neither a leaf nor a branch (' + type + ')');
  const s = shape(tree), low = HEAD + 2 * count;
  if (start < low || start > PAGE) throw new Error('its cells begin at ' + start);
  for (let i = 0; i < count; i++) {
    const at = { i: b.readUInt16LE(HEAD + 2 * i) }, from = at.i;
    if (from < start || from >= PAGE) throw new Error('cell ' + i + ' is at ' + from);
    if (type === LEAF && s.table) {
      const raw = b.subarray(from, from + b[from]);
      if (b[from] < 8 || b[from] > RECORD_MAX || from + b[from] > PAGE) throw new Error('cell ' + i + ' has the length ' + b[from]);
      cells.push({ k: [readRecord(raw, s.table).values[0]], raw: Buffer.from(raw), at: from });
    } else {
      const k = s.kinds.map(kind => readValue(b, at, kind)), to = type === BRANCH ? at.i + 2 <= PAGE ? b.readUInt16LE(at.i) : -1 : undefined;
      if (to === -1) throw new Error('cell ' + i + ' goes past the page');
      cells.push({ k, raw: Buffer.from(b.subarray(from, at.i + (type === BRANCH ? 2 : 0))), to, at: from });
    }
  }
  return { type, tree, left: b.readUInt16LE(6), cells };
}

// The two headers: the good one with the higher generation, and what's wrong with each
function headers(buf) {
  const all = [0, 1].map(i => {
    const h = buf.subarray(i * PAGE, (i + 1) * PAGE);
    if (h.length < PAGE) return { bad: 'it isn\'t there' };
    if (h.toString('latin1', 0, 6) !== 'HYBASE') return { bad: 'it doesn\'t start with HYBASE' };
    if (h.readUInt32LE(SUM) !== crc32(h.subarray(0, SUM))) return { bad: 'its checksum is wrong' };
    if (h[6] !== 1) return { bad: 'its format is ' + h[6] + ', not 1' };
    const roots = []; for (let t = 0; t < TREES; t++) roots.push(h.readUInt16LE(ROOTS + 2 * t));
    return { generation: h.readUInt32LE(8), pages: h.readUInt16LE(12) || PAGES, roots };
  });
  const good = all.filter(h => !h.bad).sort((a, b) => b.generation - a.generation)[0];
  return { all, good };
}

// ---- Whether a database is sound: { problems, notes, tables, records, used, pages, nodes (its trees' pages) }.  It reads the pages for itself, by the
// format alone, and takes anything as a file: whatever is wrong with it, the answer is a problem and not an error.
// A header that isn't good is only a note when the other one is: a save cut short leaves it so
function check(buf) {
  const problems = [], notes = [], used = new Map(), { all, good } = headers(buf), out = { problems, notes, tables: 0, records: 0, used: 0, pages: 0 };
  const say = (page, text) => { if (problems.length < 100) problems.push('page ' + page + ': ' + text); };
  all.forEach((h, i) => { if (h.bad) (good ? notes : problems).push('header ' + i + ': ' + h.bad); });
  if (!good) return out;
  all.forEach((h, i) => { if (!h.bad && (h.generation & 1) !== i) problems.push('header ' + i + ': its generation, ' + h.generation + ', belongs in the other'); });
  if (all.every(h => !h.bad) && Math.abs(all[0].generation - all[1].generation) !== 1) problems.push('the headers\' generations are ' + all[0].generation + ' and ' + all[1].generation);
  out.pages = good.pages;
  if (buf.length < good.pages * PAGE) { problems.push('the file has ' + buf.length + ' bytes, not the ' + good.pages * PAGE + ' of its ' + good.pages + ' pages'); }

  // A tree's cells in order, its nodes checked on the way: low, the least a page's keys may be; high, what they're all below
  const tree = (t, shape) => {
    const cells = []; let depth = null, last = null;
    const visit = (page, low, high, d) => {
      if (page < 2 || page >= good.pages || (page + 1) * PAGE > buf.length) { say(page, 'tree ' + t + ' has it, and it isn\'t one of the file\'s'); return; }
      if (used.has(page)) { say(page, 'it\'s used twice, by tree ' + used.get(page) + ' and tree ' + t); return; }
      used.set(page, t);
      const b = buf.subarray(page * PAGE, (page + 1) * PAGE);
      let n;
      try { if (b[1] !== t) throw new Error('it says it\'s tree ' + b[1] + '\'s, and it\'s tree ' + t + '\'s'); n = readNode(b, () => shape); } catch (e) { say(page, e.message); return; }
      const spans = n.cells.map(c => [c.at, c.at + c.raw.length]).sort((x, y) => x[0] - y[0]);
      if (spans.some((s, i) => i && s[0] < spans[i - 1][1])) say(page, 'two of its cells overlap');
      n.cells.forEach((c, i) => {
        const what = 'key ' + c.k.map(showValue).join(', ');
        if (n.type === LEAF && c.k.some(v => v === null)) say(page, 'cell ' + i + ' has no key');
        if (c.k.some(v => v !== null && keyLength(v) > KEY_MAX)) say(page, what + ' is too long');
        if (i && compareKeys(n.cells[i - 1].k, c.k) >= 0) say(page, what + ' is out of order');
        else if (low && compareKeys(c.k, low) < 0 || high && compareKeys(c.k, high) >= 0) say(page, what + ' isn\'t between those its branch gives');
      });
      if (n.type === LEAF) {
        if (!n.cells.length) say(page, 'it\'s a leaf with nothing in it');
        if (depth !== null && d !== depth) say(page, 'it\'s a leaf at depth ' + d + ', and others are at ' + depth);
        depth = depth === null ? d : depth;
        if (n.cells.length && last && compareKeys(last, n.cells[0].k) >= 0) say(page, 'its keys are out of order with the leaf before it');
        if (n.cells.length) last = n.cells[n.cells.length - 1].k;
        cells.push(...n.cells);
      } else {
        visit(n.left, low, n.cells.length ? n.cells[0].k : high, d + 1);
        n.cells.forEach((c, i) => visit(c.to, c.k, i + 1 < n.cells.length ? n.cells[i + 1].k : high, d + 1));
      }
    };
    if (good.roots[t]) visit(good.roots[t], null, null, 0);
    return cells;
  };

  // The design, then each table with its indexes
  const tables = new Map(), trees = new Set([0]);
  for (const c of tree(0, { table: DESIGN, kinds: [TEXT] })) {
    const [key, name, kind, root] = readRecord(c.raw, DESIGN).values, m = /^(.+)\/(\d\d)$/.exec(key), num = v => typeof v === 'bigint' ? Number(v) : -1;
    if (!m || !plainName(m[1]) || !plainName(name || '') || num(kind) < 0 || num(kind) > 1 || root !== null && (num(root) < 1 || num(root) >= TREES) || root === null && m[2] === '00') { problems.push('the design: ' + key + ' isn\'t a column'); continue; }
    if (!tables.has(m[1])) tables.set(m[1], { name: m[1], columns: [] });
    const t = tables.get(m[1]);
    if (Number(m[2]) !== t.columns.length || t.columns.length === COLUMNS_MAX) { problems.push('the design: ' + key + ' is out of place'); continue; }
    if (t.columns.some(d => d.name === name)) problems.push('the design: ' + t.name + ' has two columns called ' + name);
    if (root !== null && trees.has(num(root))) problems.push('the design: ' + key + ' has tree ' + root + ', another\'s');
    if (root !== null) trees.add(num(root));
    t.columns.push({ name, kind: num(kind), tree: root === null ? 0 : num(root) });
  }
  good.roots.forEach((r, i) => { if (r && !trees.has(i)) problems.push('tree ' + i + ' has a root, page ' + r + ', and isn\'t in the design'); });
  for (const t of tables.values()) {
    if (!t.columns.length) continue;
    const kind = t.columns[0].kind, records = tree(t.columns[0].tree, { table: t, kinds: [kind] }).map(c => readRecord(c.raw, t));
    out.tables++; out.records += records.length;
    t.columns.forEach((c, i) => {
      if (!i || !c.tree) return;
      const hex = (v, k) => Buffer.concat([valueBytes(v), valueBytes(k)]).toString('hex');
      const want = new Set(records.filter(r => r.values[i] !== null).map(r => hex(r.values[i], r.values[0])));
      for (const x of tree(c.tree, { table: null, kinds: [c.kind, kind] })) if (!want.delete(hex(...x.k))) problems.push(t.name + '\'s index of ' + c.name + ' has ' + showValue(x.k[0]) + ' for ' + showValue(x.k[1]) + ', and the table hasn\'t');
      if (want.size) problems.push(t.name + '\'s index of ' + c.name + ' is without ' + want.size + ' of its records');
    });
  }
  out.used = used.size + 2; out.nodes = [...used.keys()];
  return out;
}

// ---- The command line

function main(args, out = b => process.stdout.write(b), err = b => process.stderr.write(b)) {
  const usage = 'Usage: node hybase.js make FILE.hdb [DUMP.txt] | load FILE.hdb TABLE ROWS.txt [COLUMNS] | dump FILE.hdb | ls FILE.hdb [NAME] | check FILE.hdb';
  const [what, file, ...rest] = args, least = { make: 0, load: 2, dump: 0, ls: 0, check: 0 }, most = { make: 1, load: 3, dump: 0, ls: 1, check: 0 };
  if (!file || !Object.hasOwn(least, what) || rest.length < least[what] || rest.length > most[what]) { err(usage + '\n'); return 2; }
  const text = f => fs.readFileSync(f, 'latin1'), print = s => out(Buffer.from(s, 'latin1'));
  // (Written beside it, then put in its place, so that the old one is there until the new one is whole)
  const keep = db => { db.save(); fs.writeFileSync(file + '.new', db.file()); fs.renameSync(file + '.new', file); };
  try {
    if (what === 'make') {
      if (fs.existsSync(file)) throw new Error('It\'s there already');
      const db = Database.create();
      if (rest.length) db.restore(text(rest[0]));
      keep(db);
      return 0;
    }
    const buf = fs.readFileSync(file);
    if (what === 'check') {
      const r = check(buf);
      r.notes.forEach(n => out('(' + n + ': a save was cut short, and the other is the database)\n'));
      r.problems.forEach(p => out(p + '\n'));
      if (!r.problems.length) out(file + ': ok: ' + r.tables + ' tables, ' + r.records + ' records, ' + r.used + ' of its ' + r.pages + ' pages used\n');
      return r.problems.length ? 1 : 0;
    }
    const db = Database.open(buf);
    if (what === 'load') { db.load(rest[0], text(rest[1]), rest[2] ? rest[2].split(',') : null); keep(db); }
    else if (what === 'dump') print(db.dump());
    else if (!rest.length || /^\/*$/.test(rest[0])) print([...db.tables.keys()].map(t => t + '\n').join(''));
    else print(db.answer(Buffer.from(rest[0], 'utf8').toString('latin1')));
    return 0;
  } catch (e) { err(Buffer.concat([Buffer.from('hybase: ' + file + ': '), Buffer.from(e.message, e instanceof HyError ? 'latin1' : 'utf8'), Buffer.from('\n')])); return 1; }
}
if (require.main === module) process.exitCode = main(process.argv.slice(2));

module.exports = { Database, HyError, escapeName, valueBytes, headers, crc32, main };
