#!/usr/bin/env node
// build.js - the Hydra-16's books: a book's chapters (its book.txt lists them, in order) into one HTML file and one
// PDF.  The PDF is printed by Edge or Chrome (headless): set $BROWSER to its path if it isn't found.  Its contents
// pages get their page numbers from a first printing (read back with pdftotext, from poppler; without it, the
// contents have no page numbers).
//
// Usage: node manual/build.js [BOOK] [--html | --split]
//   --html   only the HTML, no PDF
//   --split  a PDF of each piece that book.txt's "#! split:" names, in the book's folder split/, instead of the book.
//            Names after it choose some of them: node manual/build.js companion --split lab05 card*
//   BOOK   none: the User's and Builder's Manual (manual/, hydra-16-manual.pdf); or a folder of manual/ with a
//          book.txt of its own: companion (the Student Companion), buildlog (the Team Build Log), educator
//          (the Educator's Course Guide), reference (the Technical Reference)
// A book has its own book.txt, title.html and (if it likes) index.txt and book.css (added to manual/book.css); the
// figures, the samples and the tools are the manual's.  Lines of book.txt that start "#!" set the book up:
//   #! title: The Hydra-16 Student Companion     (the HTML's title)
//   #! running: STUDENT COMPANION                (the words at the top right of each page)
//   #! out: hydra-16-companion                   (the files' name: .html and .pdf, in the book's folder)
//   #! index: no                                 (no index at the back)
//   #! recto: yes                                (from the first part or chapter on, each file starts on a right-hand,
//                                                 odd page: a page of notes, or a blank one after a part page, goes
//                                                 before it where it would start on an even page)
//   #! split: lab* card* z*                      (--split: the files, by name, that get a PDF of their own)
//   #! one-page: print*                          (--split: the files whose PDF must be one page: more is an error)
'use strict';
const fs = require('fs');
const os = require('os');
const path = require('path');
const { execFileSync } = require('child_process');
const md = require('./tools/md.js');

const DIR = __dirname;
// The book being built: its folder, and what its book.txt's "#!" lines say
const BOOK = process.argv.slice(2).find(a => !a.startsWith('--')) || '';
const BOOKDIR = path.join(DIR, BOOK);
if (!fs.existsSync(path.join(BOOKDIR, 'book.txt'))) { console.error('build.js: no book.txt in ' + BOOKDIR); process.exit(2); }
const SET = { title: "The Hydra-16 User's and Builder's Manual", running: 'HYDRA-16 MANUAL', out: 'hydra-16-manual', index: 'yes' };
for (const m of fs.readFileSync(path.join(BOOKDIR, 'book.txt'), 'utf8').matchAll(/^#!\s*([\w-]+):\s*(.*?)\s*$/gm)) SET[m[1]] = m[2];
const OUT_HTML = path.join(BOOKDIR, SET.out + '.html');
const OUT_PDF = path.join(BOOKDIR, SET.out + '.pdf');

function browser() {
  const tries = [process.env.BROWSER,
    'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe', 'C:/Program Files/Microsoft/Edge/Application/msedge.exe',
    'C:/Program Files/Google/Chrome/Application/chrome.exe', '/usr/bin/chromium', '/usr/bin/chromium-browser',
    '/usr/bin/google-chrome', '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome'];
  for (const b of tries) if (b && fs.existsSync(b)) return b;
  throw new Error('no browser to print with: set $BROWSER to Edge or Chrome');
}

// ---- The book's parts, from book.txt: a file a line (# comments).  A line "+ file" goes on with the chapter of the
// line before it: the two (or more) are one chapter, joined (a long chapter kept in several files)
function files() {
  const out = [];
  for (const l of fs.readFileSync(path.join(BOOKDIR, 'book.txt'), 'utf8').split(/\r?\n/).map(l => l.replace(/#.*/, '').trim()).filter(Boolean)) {
    if (l.startsWith('+ ') && out.length) out[out.length - 1].push(l.slice(2).trim()); else out.push([l]);
  }
  return out;
}

// A file's kind, from its first heading: "Part One. Title", "Chapter 3. Title", "Appendix A. Title", "Appendices" (a
// part page with no number), or front matter
function kindOf(h) {
  if (/^Appendices$/.test(h)) return { kind: 'part', num: '', title: h };
  let m = /^Part\s+(\w+)[.:]\s*(.*)$/.exec(h);
  if (m) return { kind: 'part', num: m[1], title: m[2] };
  m = /^(Chapter|Unit|Lab|Project|Card|Topic)\s+(\d+)[.:]\s*(.*)$/.exec(h);      // (The other books' chapters)
  if (m) return { kind: 'chapter', word: m[1], num: m[2], title: m[3] };
  m = /^Appendix\s+([A-Z])[.:]\s*(.*)$/.exec(h);
  if (m) return { kind: 'appendix', num: m[1], title: m[2] };
  return { kind: 'front', num: '', title: h };
}

// A place to write, <div class="write l3"></div>: a line for each answer line, with a border under it.  (Lines drawn as
// a background don't print from every program)
const answerLines = html => html.replace(/<div class="write([^"]*)"><\/div>/g, (m0, c) =>
  '<div class="write' + c + '">' + '<i></i>'.repeat(/notes-lines/.test(c) ? 25 : +(/\bl(\d+)\b/.exec(c) || [0, 1])[1]) + '</div>');

const MARK = n => '<span class="mk">QQM' + n + 'QQ</span>';

/// ---- The index: index.txt's everyday words, by section; each term a chapter or appendix defines in bold (**term**, in its text: not in a table, a heading,
// a code block or a caption; not a run-in heading, which ends with a stop), and each command of Chapter 13, with the
// pages it's on (each place a mark, as the contents' entries have)
const plain = s => s.replace(/<[^>]*>/g, '').replace(/&lt;/g, '<').replace(/&gt;/g, '>').replace(/&quot;/g, '"').replace(/&#39;/g, "'").replace(/&amp;/g, '&');
// (Words in bold that aren't terms: buttons, steps' names, run-in phrases, rc's keywords)
const NOT_TERMS = new Set(['*', 'about fifty commands', 'and', 'both', 'chapter 2', 'copy text', 'definitions and control', 'first',
  'follows instructions', 'four times', 'from assembly language', 'from the languages', 'inspect', 'logic and comparisons',
  'looking inside', 'new', 'one', 'one byte', 'part two', 'paste', 'pause', 'power cycle', 'power cycle with these', 'read it',
  'write a command to it', 'real time', 'remove', 'remove the solder', 'renamed', 'samples', 'save card', 'sound',
  'tack the opposite corner', 'text and numbers', 'three programming languages', 'wash your hands', 'shown', 'size', 'long',
  'holds', 'zooms', 'wide', 'order', 'threw', "kernel's", 'or', 'not', 'for', 'if', 'if not', 'while', 'switch', 'no', 'normal',
  'clip the leads', 'good joint', 'too little solder', 'too much solder', 'you type', 'bold', 'input', 'output', 'memory',
  'processing', 'reset', 'setup…', 'load…', 'code', 'download zip', 'end', 'step', 'next', 'continue', 'until', 'disassemble',
  'write', 'quit', 'name', 'groups', 'number', 'program', 'actions', 'message', 'entries', 'requests', 'storage', 'files',
  'windows', 'shells', 'programs', 'the appendices', 'appendices', 'the tasks', 'the pc', 'the disks', 'the clock', 'the pins',
  'the windows', 'the terminal', 'the i²c bus', 'the pin headers', 'the pin sockets', 'the ram disks', 'the rom disk', 'odd',
  'cold joint', 'bridge', 'lifted pad', 'functions', 'variables', 'teachers', 'students aged 12 and up', 'part one, meet the hydra',
  'chapter 9', 'chapter 10', 'part four', 'fifteen to twenty hours', 'if you burn yourself', 'ram disk forgets', 'the ram disk forgets']);
function indexTerm(t) {
  t = t.replace(/\s+/g, ' ');
  const p = plain(t).trim();
  if (p.length < 2 || p.length > 40 || /[.:!?,;…]$/.test(p) || /,/.test(p) || /^[$0-9(]/.test(p) || p.split(/\s+/).length > 4) return null;
  if (NOT_TERMS.has(p.toLowerCase())) return null;
  t = t.replace(/^(The|the|A|a|An|an) /, '');
  return NOT_TERMS.has(plain(t).toLowerCase()) ? null : t;
}
// The word a reference table's entry is for: "(len l)" is len, "LEFT$(s$, n)" is LEFT$, "dup" is dup; nothing for
// a piece of syntax ("{a b ...}", a closing quote, an example in a later column's style)
function languageWord(code) {
  let w = code.trim();
  if (w.startsWith('(') && w.length > 1) w = w.slice(1);       // (A call: its function)
  w = w.split(/[\s()]/)[0];
  if (!w || w.length > 24 || /^["')}\]]+$/.test(w) || /^[{[]/.test(w) || /\.\.\.$/.test(w) || w === '|') return null;
  return w;
}
// The places in html not to look in: its tables, code blocks, headings, captions and openers
function skipRanges(html) {
  const out = [];
  for (const re of [/<table[\s\S]*?<\/table>/g, /<pre[\s\S]*?<\/pre>/g, /<h[1-6][\s\S]*?<\/h[1-6]>/g, /<figcaption[\s\S]*?<\/figcaption>/g, /<header[\s\S]*?<\/header>/g]) {
    for (const m of html.matchAll(re)) out.push([m.index, m.index + m[0].length]);
  }
  return out;
}
function indexHtml(index, pages) {
  // Plurals into their singular, where both are there ("tasks" into "task")
  for (const [key, e] of [...index]) {
    const one = key.endsWith('s') && index.get(key.slice(0, -1));
    if (one) { one.marks.push(...e.marks); for (const [f, n] of e.forms) one.forms.set(f.replace(/s$/, ''), (one.forms.get(f.replace(/s$/, '')) || 0) + n); index.delete(key); }
  }
  const rows = [...index].map(([key, e]) => {
    let form = [...e.forms].sort((a, b) => b[1] - a[1])[0][0];
    // (A term set in capitals only for starting a run-in label: "Ceramic capacitors" as "ceramic capacitors")
    if (/^(Arithmetic|Card-edge|Ceramic|Complex|Conditional|Desoldering|Electrolytic|Fixed|Indexing|Indirect|Integers|Lead-free|Pin|Rationals|Page|Slot|Stack|Task)\b/.test(form)) form = form[0].toLowerCase() + form.slice(1);
    const sortKey = plain(form).toLowerCase().replace(/^[^a-z0-9]+/, '');
    // (Pass 1: room for the numbers; no numbers known (--html): the terms alone)
    const pgs = !pages ? ['000'] : Object.keys(pages).length ? [...new Set(e.marks.map(m => pages[m]).filter(Boolean))].sort((a, b) => a - b) : [''];
    return { sortKey, form, pgs };
  }).filter(r => r.pgs.length).sort((a, b) => a.sortKey < b.sortKey ? -1 : a.sortKey > b.sortKey ? 1 : 0);
  let html = '', letter = '';
  for (const r of rows) {
    const l = /^[a-z]/.test(r.sortKey) ? r.sortKey[0].toUpperCase() : '#';
    if (l !== letter) { letter = l; html += '<h3 class="ix-letter">' + l + '</h3>\n'; }
    html += '<p class="ix">' + r.form + '<span class="ix-pg">' + r.pgs.join(', ') + '</span></p>\n';
  }
  return html;
}

// The whole book's HTML.  pages: page numbers of the contents' entries (by mark number), or null (pass 1)
// opts.fill: the sections (by number) that a page of notes, or a blank page, goes before (#! recto)
function book(pages, opts = {}) {
  const ids = new Set();
  const info = book.info = [];                                // Each section: its file, kind, word, title, first mark
  const sections = [], toc = [], runCss = [];
  const index = new Map();                                    // A term's key: { forms (as written: how often), marks }
  const addIndex = (form, n) => {
    const key = plain(form).toLowerCase();
    if (!index.has(key)) index.set(key, { forms: new Map(), marks: [] });
    const e = index.get(key);
    e.forms.set(form, (e.forms.get(form) || 0) + 1);
    e.marks.push(n);
  };
  let mark = 0;
  for (const fl of files()) {
    const f = fl[0];
    const firstMark = mark;
    const src = fl.map(x => fs.readFileSync(path.join(BOOKDIR, x), 'utf8').replace(/\s+$/, '')).join('\n\n') + '\n';
    const first = /^#\s+(.*)$/m.exec(src);
    const k = kindOf(first ? first[1].replace(/\s*\{#[^}]*\}\s*$/, '') : f);
    const r = md.render(src, { ids, link: l => /^[a-z0-9-]+\.md(#.*)?$/.test(l) ? l.replace(/^[^#]*\.md/, '') || '#' : l });
    let html = answerLines(r.html);
    const name = 'p' + sections.length;
    // The contents: a part, a chapter or appendix and its sections (## headings), each with a mark
    const entry = h => { const n = mark++; html = html.replace('<h' + h.level + ' id="' + h.id + '">', '<h' + h.level + ' id="' + h.id + '">' + (pages ? '' : MARK(n))); return n; };
    if (k.kind === 'part') {
      const h = r.headings[0];
      toc.push({ kind: 'part', text: k.num ? 'Part ' + k.num + ': ' + k.title : k.title, id: h.id, mark: entry(h) });
      html = '<div class="part-page"><div class="stripes"><i></i><i></i><i></i><i></i><i></i></div><p class="part-num">' + (k.num ? 'Part ' + md.esc(k.num) : 'Reference') + '</p>' +
        html.replace(/^<h1 id="([^"]+)">(?:<span class="mk">[^<]*<\/span>)?[^<]*<\/h1>/, (m0, id) => '<h1 id="' + id + '">' + (pages ? '' : m0.match(/<span class="mk">[^<]*<\/span>/)?.[0] || '') + md.esc(k.title) + '</h1>') + '</div>';
    } else if (k.kind === 'chapter' || k.kind === 'appendix') {
      const label = k.kind === 'chapter' ? k.word + ' ' + k.num : 'Appendix ' + k.num;
      for (const h of r.headings) {
        if (h.level === 1) toc.push({ kind: k.kind, text: label + '. ' + k.title, num: k.num, title: k.title, id: h.id, mark: entry(h) });
        else if (h.level === 2) {
          const n = entry(h);
          toc.push({ kind: 'section', text: h.text, id: h.id, mark: n });
          const cm = /^([a-z][a-z0-9-]*): /.exec(h.text);       // (the commands' chapter: "ls: list files")
          if (k.kind === 'chapter' && /^Commands\b/.test(k.title) && cm) addIndex('<code>' + cm[1] + '</code> command', n);
        }
      }
      // A language's reference ("HyForth Reference"): each word its tables list, in the index, with its
      // language after it ("dup HyForth"), at the page its row is on
      const lang = k.kind === 'appendix' && /^(\S+) Reference$/.exec(k.title);
      if (lang) {
        html = html.replace(/<tr><td>([\s\S]*?)<\/td>/g, (m0, cell) => {
          const words = [];
          for (const c of cell.matchAll(/<code>([^<]+)<\/code>/g)) {
            const w = languageWord(plain(c[1]));
            if (w && !words.includes(w)) words.push(w);
          }
          if (!words.length) return m0;
          const n = mark++;
          for (const w of words) addIndex('<code>' + md.esc(w) + '</code> <i class="ix-lang">' + lang[1] + '</i>', n);
          return '<tr><td>' + (pages ? '' : MARK(n)) + cell + '</td>';
        });
      }
      // The index's terms: a mark before each
      const skip = skipRanges(html);
      html = html.replace(/<strong>([^<]{2,60}|<code>[^<]{1,40}<\/code>)<\/strong>/g, (m0, t, at) => {
        if (skip.some(([a, b]) => at >= a && at < b)) return m0;
        const term = indexTerm(t);
        if (!term) return m0;
        const n = mark++;
        addIndex(term, n);
        return (pages ? '' : MARK(n)) + m0;
      });
      // The opener: "CHAPTER 3" over the title
      html = html.replace(/^<h1 id="([^"]+)">((?:<span class="mk">[^<]*<\/span>)?)[^<]*<\/h1>/, (m0, id, mk) =>
        '<header class="opener"><div class="stripes"><i></i><i></i><i></i><i></i><i></i></div><p class="label">' + label.toUpperCase().replace(/ (\S+)$/, ' <span class="num">$1</span>') +
        '</p><h1 id="' + id + '">' + mk + md.esc(k.title) + '</h1></header>');
      runCss.push('@page ' + name + ' { @top-left { content: "' + label + ' \\00B7  ' + k.title.replace(/["\\]/g, '') + '"; } }');
    } else {
      for (const h of r.headings) if (h.level === 1) toc.push({ kind: 'front', text: h.text, id: h.id, mark: entry(h) });
    }
    info.push({ file: f, kind: k.kind, word: k.word || '', title: k.title, firstMark: mark > firstMark ? firstMark : null });
    const onePage = globs(SET['one-page'])(f) ? ' one-page' : '';
    sections.push('<section class="' + k.kind + (k.word ? ' ' + k.word.toLowerCase() : '') + onePage + '" style="page: ' + (k.kind === 'chapter' || k.kind === 'appendix' ? name : k.kind) + '">' + html + '</section>');
  }
  // The pages that put the next section on a right-hand page: notes after a sheet, a blank page after a part's page
  // (Before the first part or chapter, the page goes after the contents, which come just before it)
  let afterContents = '';
  for (const s of opts.fill || []) {
    const prev = info[s - 1];
    const filler = prev.kind === 'part' || prev.kind === 'front' ? '<div class="filler"></div>' :
      answerLines('<div class="filler notes"><h3 class="notes-title">Notes</h3><div class="write notes-lines"></div></div>');
    if (s === info.findIndex(x => x.kind === 'part' || x.kind === 'chapter')) afterContents = filler;
    else sections[s - 1] = sections[s - 1].replace(/<\/section>$/, filler + '</section>');
  }
  // The index's everyday words (index.txt: "term: 6.6, 9.2"): each at the page its section starts on
  const extra = path.join(BOOKDIR, 'index.txt');
  if (fs.existsSync(extra)) {
    for (const line of fs.readFileSync(extra, 'utf8').split(/\r?\n/)) {
      const m = /^([^#:][^:]*):\s*(.+)$/.exec(line.trim());
      if (!m) continue;
      for (const sec of m[2].split(/,\s*/)) {
        const s = sec.trim();                                 // ("3": the chapter's first page)
        const e = toc.find(t => (t.kind === 'section' && t.text.startsWith(s + ' ')) || (t.kind === 'chapter' && t.num === s));
        if (!e) throw new Error('index.txt: no section ' + s + ' (for "' + m[1] + '")');
        addIndex(md.inline(m[1].trim()), e.mark);
      }
    }
  }
  // The index, last
  if (SET.index !== 'no') {
    const n = mark++;
    toc.push({ kind: 'front', text: 'Index', id: 'index', mark: n });
    sections.push('<section class="front index-section" style="page: index"><h1 class="index-title" id="index">' + (pages ? '' : MARK(n)) + 'Index</h1>' +
      '<div class="index">' + indexHtml(index, pages) + '</div></section>');
    runCss.push('@page index { @top-left { content: "Index"; } }');
  }
  // The contents
  const pg = e => pages && pages[e.mark] ? String(pages[e.mark]) : (pages ? '' : '000');
  const contents = '<section class="front contents" style="page: front"><h1 class="contents-title">Contents</h1><div class="toc">' + toc.filter(e => e.kind !== 'front' || e.id !== 'contents').map(e => {
    if (e.kind === 'part') return '<p class="toc-part"><a href="#' + e.id + '">' + md.esc(e.text) + '</a><span class="pg">' + pg(e) + '</span></p>';
    if (e.kind === 'chapter' || e.kind === 'appendix') return '<p class="toc-ch"><a href="#' + e.id + '"><span class="tnum">' + md.esc(e.num) + '</span>' + md.esc(e.title) + '</a><span class="dots"></span><span class="pg">' + pg(e) + '</span></p>';
    if (e.kind === 'section') return '<p class="toc-sec"><a href="#' + e.id + '">' + md.inline(e.text) + '</a><span class="dots"></span><span class="pg">' + pg(e) + '</span></p>';
    return '<p class="toc-front"><a href="#' + e.id + '">' + md.esc(e.text) + '</a><span class="dots"></span><span class="pg">' + pg(e) + '</span></p>';
  }).join('\n') + '</div>' + afterContents + '</section>';
  const title = fs.readFileSync(path.join(BOOKDIR, 'title.html'), 'utf8');
  const own = BOOK && fs.existsSync(path.join(BOOKDIR, 'book.css')) ? fs.readFileSync(path.join(BOOKDIR, 'book.css'), 'utf8') : '';
  const css = fs.readFileSync(path.join(DIR, 'book.css'), 'utf8') + '\n' + own + '\n' +
    '@page { @top-right { content: "' + SET.running.replace(/["\\]/g, '') + '"; } }\n' +
    '@page :first { @top-right { content: none; } }\n@page front { @top-right { content: none; } }\n@page part { @top-right { content: none; } }\n' +
    runCss.join('\n');
  // (The contents go after the front matter's first file, the preface)
  const firstChapter = sections.findIndex(s => /^<section class="(part|chapter)[ "]/.test(s));
  const body = [title, ...sections.slice(0, firstChapter), contents, ...sections.slice(firstChapter)].join('\n');
  book.css = css; book.sections = sections;
  return '<!doctype html>\n<html lang="en"><head><meta charset="utf-8"><title>' + md.esc(SET.title) + '</title>\n<base href="' +
    'file:///' + DIR.replace(/\\/g, '/') + '/">\n<style>\n' + css + '\n</style></head><body class="book-' + (BOOK || 'manual') + '">\n' + body + '\n</body></html>\n';
}

const browserArgs = (prof, htmlFile, pdfFile) => ['--headless=new', '--disable-gpu', '--no-first-run', '--no-default-browser-check',
  '--user-data-dir=' + prof, '--no-pdf-header-footer', '--run-all-compositor-stages-before-draw', '--virtual-time-budget=20000',
  '--print-to-pdf=' + pdfFile, 'file:///' + htmlFile.replace(/\\/g, '/')];
const pageCount = pdfFile => (fs.readFileSync(pdfFile, 'latin1').match(/\/Type\s*\/Page[^s]/g) || []).length;

function printPdf(htmlFile, pdfFile) {
  const prof = fs.mkdtempSync(path.join(os.tmpdir(), 'hydra-manual-'));
  fs.rmSync(pdfFile, { force: true });                        // (So an old PDF can't pass for a new one)
  try {
    execFileSync(browser(), browserArgs(prof, htmlFile, pdfFile), { stdio: 'ignore', timeout: 600000 });
    // The browser's launcher can return before its PDF is written: wait till the file is there and has stopped
    // growing (ten minutes at most)
    const nap = ms => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
    let size = -1, same = 0;
    for (let waited = 0; waited < 600000 && same < 3; waited += 1000) {
      nap(1000);
      const now = fs.existsSync(pdfFile) ? fs.statSync(pdfFile).size : -1;
      same = now > 0 && now === size ? same + 1 : 0;
      size = now;
    }
  } finally { try { fs.rmSync(prof, { recursive: true, force: true }); } catch (e) {} }
  if (!fs.existsSync(pdfFile)) throw new Error('the browser made no PDF');
}

// The page each mark is on (pdftotext: pages separated by form feeds)
function markPages(pdfFile) {
  let text;
  try { text = execFileSync('pdftotext', ['-enc', 'UTF-8', pdfFile, '-'], { maxBuffer: 1 << 30 }).toString('utf8'); }
  catch (e) { return null; }
  const pages = {};
  text.split('\f').forEach((p, i) => { for (const m of p.matchAll(/QQM(\d+)QQ/g)) if (!(m[1] in pages)) pages[m[1]] = i + 1; });
  return pages;
}

// The same, for several at once (the pieces of --split): [htmlFile, pdfFile] pairs, four browsers at a time
async function printPdfs(jobs) {
  const { execFile } = require('child_process');
  const nap = ms => new Promise(r => setTimeout(r, ms));
  const one = async ([htmlFile, pdfFile]) => {
    const prof = fs.mkdtempSync(path.join(os.tmpdir(), 'hydra-manual-'));
    fs.rmSync(pdfFile, { force: true });
    try {
      await new Promise(r => execFile(browser(), browserArgs(prof, htmlFile, pdfFile), { timeout: 600000 }, () => r()));
      let size = -1, same = 0;
      for (let waited = 0; waited < 600000 && same < 3; waited += 500) {
        await nap(500);
        const now = fs.existsSync(pdfFile) ? fs.statSync(pdfFile).size : -1;
        same = now > 0 && now === size ? same + 1 : 0;
        size = now;
      }
    } finally { try { fs.rmSync(prof, { recursive: true, force: true }); } catch (e) {} }
    if (!fs.existsSync(pdfFile)) throw new Error('the browser made no PDF of ' + htmlFile);
  };
  const queue = jobs.slice();
  await Promise.all([1, 2, 3, 4].map(async () => { while (queue.length) await one(queue.shift()); }));
}

// A test of a file's name, from a list of patterns: "lab* card9.md" ("card9" is card9.md too)
const globs = list => {
  const res = (list || '').split(/\s+/).filter(Boolean).map(g => new RegExp('^' + g.replace(/[.+^$()|[\]\\]/g, '\\$&').replace(/\*/g, '.*').replace(/\?/g, '.') + '$'));
  return f => res.some(r => r.test(f) || r.test(f.replace(/\.md$/, '')));
};
const slugOf = t => t.toLowerCase().replace(/[^a-z0-9]+/g, '-').replace(/^-|-$/g, '');

// --split: each file book.txt's "#! split:" names, as a PDF of its own in the book's folder split/.  Its page
// numbers start again at 1; its running heads are the book's
async function split() {
  if (!SET.split) { console.error('build.js: book.txt has no "#! split:" line'); process.exit(2); }
  const only = process.argv.slice(2).filter(a => !a.startsWith('--')).slice(1);
  const want = globs(SET.split), onePage = globs(SET['one-page']), chosen = only.length ? f => globs(only.join(' '))(f) || globs(only.join(' '))(f.replace(/-.*/, '')) : () => true;
  book({});                                                    // (The sections, with no marks and no page numbers)
  const dir = path.join(BOOKDIR, 'split'), work = fs.mkdtempSync(path.join(os.tmpdir(), SET.out + '-split-'));
  fs.mkdirSync(dir, { recursive: true });
  for (const old of fs.readdirSync(dir)) if (/\.pdf$/.test(old) && chosen(old.replace(/\.pdf$/, ''))) fs.rmSync(path.join(dir, old));
  const head = '<!doctype html>\n<html lang="en"><head><meta charset="utf-8"><title>' + md.esc(SET.title) + '</title>\n<base href="' +
    'file:///' + DIR.replace(/\\/g, '/') + '/">\n<style>\n' + book.css +
    '\n@page front { @bottom-center { content: none; } }\n</style></head><body class="book-' + (BOOK || 'manual') + ' split">\n';
  const jobs = [];
  book.info.forEach((s, i) => {
    if (!want(s.file) || !chosen(s.file)) return;
    const name = s.file.replace(/\.md$/, '') + '-' + slugOf(s.title).slice(0, 40).replace(/-$/, '') + '.pdf';
    const html = path.join(work, name.replace(/\.pdf$/, '.html'));
    fs.writeFileSync(html, head + book.sections[i] + '\n</body></html>\n');
    jobs.push([html, path.join(dir, name), s.file]);
  });
  await printPdfs(jobs);
  let bytes = 0, bad = 0;
  for (const [, pdf, file] of jobs) {
    const n = pageCount(pdf), size = fs.statSync(pdf).size;
    bytes += size;
    const over = onePage(file) && n !== 1;
    if (over) bad++;
    console.log(path.basename(pdf).padEnd(54), String(n).padStart(3), n === 1 ? 'page ' : 'pages', String(Math.round(size / 1024)).padStart(6), 'KB' + (over ? '   ** more than one page' : ''));
  }
  try { fs.rmSync(work, { recursive: true, force: true }); } catch (e) {}
  console.log('wrote', jobs.length, jobs.length === 1 ? 'PDF in' : 'PDFs in', path.relative(process.cwd(), dir) + ',', Math.round(bytes / 1024), 'KB in all');
  if (bad) { console.error('build.js: ' + bad + ' one-page file' + (bad > 1 ? 's are' : ' is') + ' longer than a page'); process.exit(1); }
}

// #! recto: from pass 1's pages, the sections that a page goes before (so that each starts on an odd page), and
// each mark's page once those pages are in
function rectoPages(pages) {
  const info = book.info, fill = new Set(), moved = {};
  const first = info.findIndex(s => s.kind === 'part' || s.kind === 'chapter' || s.kind === 'appendix');
  let offset = 0;
  const shift = info.map((s, i) => {
    const p = s.firstMark != null ? pages[s.firstMark] : null;
    if (first >= 0 && i >= first && p && (p + offset) % 2 === 0) { fill.add(i); offset++; }
    return offset;
  });
  for (const [m, p] of Object.entries(pages)) {
    let k = -1;                                                // (The section the mark is in: the last to start before it)
    info.forEach((s, i) => { if (s.firstMark != null && s.firstMark <= +m) k = i; });
    moved[m] = p + (k >= 0 ? shift[k] : 0);
  }
  return { fill, pages: moved };
}

function main() {
  const htmlOnly = process.argv.includes('--html');
  if (process.argv.includes('--split')) { split().catch(e => { console.error(e.message); process.exit(1); }); return; }
  // The guide's table of labs, and its lab notes' lessons, are made from the lab sheets: made again first
  if (BOOK === 'educator') { const c = require('./tools/labtable.js').update(false); if (c.length) console.log('labtable: wrote', c.join(', ')); }
  if (htmlOnly) { fs.writeFileSync(OUT_HTML, book({})); console.log('wrote', path.relative(process.cwd(), OUT_HTML)); return; }
  // Pass 1: marks in, the contents' numbers "000"; read back where each mark landed
  const tmp = path.join(os.tmpdir(), SET.out + '-pass1.pdf');
  fs.writeFileSync(OUT_HTML, book(null));
  printPdf(OUT_HTML, tmp);
  let pages = markPages(tmp), fill = new Set();
  // (Each file on an odd page, if book.txt asks: the pages that go before some, and where everything moves to)
  if (SET.recto === 'yes' && pages) ({ fill, pages } = rectoPages(pages));
  // Pass 2: the numbers in, the marks out
  fs.writeFileSync(OUT_HTML, book(pages || {}, { fill }));
  printPdf(OUT_HTML, OUT_PDF);
  const n = pageCount(OUT_PDF);
  console.log('wrote', path.relative(process.cwd(), OUT_PDF) + ',', n, 'pages' + (pages ? '' : ' (no pdftotext: the contents have no page numbers)'));
}

if (require.main === module) main();
module.exports = { book };
