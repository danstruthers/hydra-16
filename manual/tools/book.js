// book.js - the books' files, for every tool that reads them: a book's folder, its files in order, and a class's editions.
//
// A book is a folder with a book.txt (manual/ itself, or a folder of it): a file a line, "+ file" for more of the chapter
// before, and "#" comments.  Lines that start "#!" set it up ("#! title: ..."; build.js has the list).  A line
// "# class: E" says that it's a class's book, for the class E (hybasic, hylang, hyforth: hydra-os/tools/sdcard.js's EDITIONS), whose
// Hydras have E's SD card.
//
// AN EDITION.  The Companion and the Course Guide teach with one language, and there's an edition of each for each
// language.  They're one set of sources.  The book companion/ is HyBASIC's edition.  Another's folder (companion-hylang/)
// has a book.txt with "#! edition-of: companion" and no list: its files are companion/'s, in companion/'s order, except
// that a file of the same name in its own folder is used instead.  (So are title.html and book.css, and the "#!" lines
// that it doesn't give.)  A page that's mostly code has a file of its own in each folder.  A page that differs in
// places is one file, with the places marked:
//
//   <!-- if hybasic -->         lines for an edition, each mark alone on its line (several: "if hybasic hyforth")
//   ...
//   <!-- if hylang -->          (the next "if" ends the one before: they don't nest)
//   ...
//   <!-- end if -->
//   {{hybasic: RUN ~ hylang: load}}       a few words, inside a line
//   {{language}}                          the language's name: HyBASIC, hylang, HyForth
//
// edition(text, E) gives E's text, with the marks gone.  With { keep: true } it keeps every line's place: another
// edition's lines are left empty, and so are the marks (for a tool that reports or mends a line by its number).
'use strict';
const fs = require('fs');
const path = require('path');
const MANUAL = path.join(__dirname, '..');
const NAMES = { hybasic: 'HyBASIC', hylang: 'hylang', hyforth: 'HyForth' };

const IF = /^<!--\s*if\s+([\w ]+?)\s*-->\s*$/, END = /^<!--\s*end if\s*-->\s*$/;

function edition(text, E, opts = {}) {
  if (!/<!--\s*(if\s|end if)|\{\{/.test(text)) return text;
  const out = [];
  let on = true, open = 0;
  text.split('\n').forEach((raw, i) => {
    const cr = raw.endsWith('\r') ? '\r' : '', l = cr ? raw.slice(0, -1) : raw;
    const m = IF.exec(l), skip = () => { if (opts.keep) out.push(cr); };
    if (m) {
      const es = m[1].split(/\s+/);
      for (const e of es) if (!NAMES[e]) throw new Error('line ' + (i + 1) + ': no edition "' + e + '"');
      on = es.includes(E); open = i + 1; return skip();
    }
    if (END.test(l)) { if (!open) throw new Error('line ' + (i + 1) + ': "end if" with no "if"'); on = true; open = 0; return skip(); }
    if (!on) return skip();
    out.push(l.replace(/\{\{(.*?)\}\}/g, (m0, s) => {
      if (s.trim() === 'language') return NAMES[E];
      const parts = s.split(/\s~\s/).map(p => /^\s*(\w+):\s?(.*?)\s*$/.exec(p));
      if (parts.some(p => !p || !NAMES[p[1]])) return m0;
      const mine = parts.find(p => p[1] === E);
      return mine ? mine[2] : '';
    }) + cr);
  });
  if (open) throw new Error('line ' + open + ': an "if" with no "end if"');
  return out.join('\n');
}

// A book: { dir (its name in manual/, '' for the manual), folder, base (the book it's an edition of, or ''), class, set (its
// "#!" lines), files: [[{ name, path }, ...] ...] (a chapter's files together) }; null if the folder has no book.txt
function book(dir) {
  dir = dir === '.' ? '' : dir || '';
  const folder = path.join(MANUAL, dir), list = path.join(folder, 'book.txt');
  if (!fs.existsSync(list)) return null;
  const text = fs.readFileSync(list, 'utf8');
  const set = {};
  for (const m of text.matchAll(/^#!\s*([\w-]+):\s*(.*?)\s*$/gm)) set[m[1]] = m[2];
  const c = /^#\s*class:\s*(\w+)/m.exec(text), base = set['edition-of'] || '';
  const from = base ? book(base) : null;
  if (base && !from) throw new Error(dir + "/book.txt: no book '" + base + "'");
  const b = { dir, folder, base, class: c ? c[1] : '', set: Object.assign({}, from && from.set, set) };
  b.find = name => {                                            // A file of the book's: its own, or the one it's an edition of's
    const own = path.join(folder, name);
    return !fs.existsSync(own) && from ? from.find(name) : own;
  };
  if (from) b.files = from.files.map(ch => ch.map(f => ({ name: f.name, path: b.find(f.name) })));
  else {
    b.files = [];
    for (const l of text.split(/\r?\n/).map(l => l.replace(/#.*/, '').trim()).filter(Boolean)) {
      const more = l.startsWith('+ ') && b.files.length, name = more ? l.slice(2).trim() : l;
      if (more) b.files[b.files.length - 1].push({ name, path: b.find(name) }); else b.files.push([{ name, path: b.find(name) }]);
    }
  }
  return b;
}

// Every book in manual/, the manual first
function books() {
  return [''].concat(fs.readdirSync(MANUAL, { withFileTypes: true }).filter(d => d.isDirectory()).map(d => d.name)).map(book).filter(Boolean);
}

// The books of a class's pair: the guide that goes with a companion, and the other way ("companion-hylang", "educator")
const pair = (dir, word) => dir.replace(/^(companion|educator)/, word);

// A file as an edition has it
const read = (file, E, opts) => {
  try { return edition(fs.readFileSync(file, 'utf8'), E, opts); }
  catch (e) { throw new Error(path.relative(MANUAL, file).replace(/\\/g, '/') + ': ' + e.message); }
};

module.exports = { MANUAL, NAMES, edition, book, books, pair, read };
