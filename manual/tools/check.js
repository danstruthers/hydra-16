#!/usr/bin/env node
// check.js - the book's examples held against the Hydra: each ```session block run again in the emulator
// (capture.js, on the books' standard Hydra) and compared with what the book says; --fix puts what the Hydra printed in the book's place.
//
// Usage: node manual/tools/check.js [--fix] [--list] [-j N] [FILE.md[:LINE] ...]   (no files: book.txt's chapters)
//   -j N: N blocks at a time, each process a machine of its own (default: the PC's threads but two; 1: here)
//   A block's lines after a prompt are typed, one by one; the rest is what the Hydra printed.  An HTML comment just
//   before the block (no blank line in it) can say more:
//     <!-- session OPTIONS            capture.js's options for it (--board 1.8D --boot --modules 1 --no-vera ...); and its lines
//     setup line ...                  typed first, unseen: their part of the transcript isn't the block's
//     -->
//     <!-- session-script OPTIONS     the whole of what's typed (capture.js's script: !raw, !wait ...), the block
//     line ...                        being the transcript from its start (or, with --boot, the boot's)
//     -->
//     <!-- session-shown OPTIONS      a ```text block, for a program whose output has lines like prompts (textsurf's):
//     setup line ...                  typed first, unseen
//     ---
//     line ...                        and what's typed that the block shows, from its first line on
//     -->
//   A book whose book.txt has a line "# class: E" is a class's: its blocks run with the class's SD card, so their shell is
//   the class's language (the Companion's and the Course Guide's: hybasic).  A block with --class none runs without it.
//   An edition of a book (companion-hylang) has the book's files but those it has its own of (tools/book.js), and its
//   blocks are the ones its class reads: companion-hylang checks all its files, and companion-hylang/lab05.md that one,
//   though the file is companion/lab05.md.  --fix mends a shared file in its one place.
//   A line "!end TEXT" in the comment ends the block at the line with TEXT in it (the rest isn't the book's).
//   A block must get back to a prompt, though the book leaves its last one out: a program that never ends, or waits for
//   something, prints all it should and looks right otherwise.  One that doesn't is "NO PROMPT" (--fix can't mend it);
//   one that's meant to be left so has an "!end".
//   A block's fence can name more prompts (```session * for ed's), and "indented" (```session indented) makes its
//   lines that start with 8 spaces output, not HyForth's second prompt; a «...» line is a note, not output; a line
//   "» text" is typed with no prompt before it (the lines ed is given to add, a program's input).
//   A code block just after "<!-- listing PATH -->" must be the book's file PATH (manual/PATH), line for line: a
//   sample's source, which a session's setup types into the Hydra ("!file PATH").
//   --list shows each block's script, without running it.
'use strict';
const fs = require('fs');
const path = require('path');
const { capture } = require('./capture.js');
const books = require('./book.js');

const BOOK = path.join(__dirname, '..');
const PROMPTS = [/^((?:[0-9a-z]:)?\/[^ ]*> )/, /^(% )/, /^(> )/, /^(hylang> )/, /^(\]\s?)/, /^(\* )/, /^(db> )/, /^( {8})(?=\S)/];   // (0:/work> : HyForth's on an SD card; 8 spaces: the tab, HyForth's and rc's second prompt)
const BARE = /^((?:[0-9a-z]:)?\/[^ ]*>|%|>|hylang>|\]|\*|db>)\s*$/;           // A prompt alone: the session's end
const BACK = /(^(%|>|\]|\*|db>)|\/[^ ]*>|hylang>)\s*$/;                       // (or straight after output with no newline: two/>)

// The first line of the comment before the block at i (straight before, or a blank line between), or ''
function commentOf(L, i) {
  let k = i - 1;
  if (k >= 0 && !L[k].trim()) k--;
  if (k < 0 || L[k].trim() !== '-->') return '';
  while (k >= 0 && !L[k].startsWith('<!--')) k--;
  return L[k] || '';
}

// The blocks in a chapter: { start, end (the fence lines), lines, prompts, opts, setup, script }
function blocks(text) {
  const L = text.replace(/\r\n?/g, '\n').split('\n'), out = [];
  for (let i = 0; i < L.length; i++) {
    const m = /^```session(?:\s+(.*))?$/.exec(L[i]) || (L[i] === '```text' && /^<!--\s*session-shown\b/.test(commentOf(L, i)) && [L[i]]);
    if (!m) continue;
    let j = i + 1;
    while (j < L.length && L[j] !== '```') j++;
    const b = { start: i, end: j, lines: L.slice(i + 1, j), opts: '', setup: [], script: null };
    const words = m[1] ? m[1].split(/\s+/).filter(Boolean) : [];
    b.prompts = words.filter(p => p !== 'indented').map(p => new RegExp('^(' + p.replace(/[.*+?^${}()|[\]\\]/g, '\\$&').replace(/_/g, ' ') + ')'))
      .concat(words.includes('indented') ? PROMPTS.slice(0, -1) : PROMPTS);   // ("indented": 8 spaces is output)
    // The comment before it (straight before, or a blank line between)
    let k = i - 1;
    if (k >= 0 && !L[k].trim()) k--;
    if (k >= 0 && L[k].trim() === '-->') {
      let s = k;
      while (s >= 0 && !L[s].startsWith('<!--')) s--;
      const head = /^<!--\s*(session-script|session-shown|session)\b(.*)$/.exec(L[s] || '');
      if (head) {
        b.opts = head[2].trim();
        let body = L.slice(s + 1, k);
        const end = body.find(l => l.startsWith('!end '));
        if (end) { b.endText = end.slice(5); body = body.filter(l => l !== end); }
        const cut = body.indexOf('---');
        if (head[1] === 'session-shown') { b.setup = body.slice(0, cut); b.shown = body.slice(cut + 1); }
        else if (head[1] === 'session-script') b.script = body; else b.setup = body;
      }
    }
    out.push(b);
    i = j;
  }
  return out;
}

// The listings in a chapter: a code block just after "<!-- listing PATH -->" (a blank line between, or not) is the
// book's file PATH (manual/PATH: samples/stars.s, which a block's setup types in with !file): { start, end, file }
function listings(text) {
  const L = text.replace(/\r\n?/g, '\n').split('\n'), out = [];
  for (let i = 0; i < L.length; i++) {
    const m = /^<!--\s*listing\s+(\S+)\s*-->$/.exec(L[i].trim());
    if (!m) continue;
    let s = i + 1;
    if (s < L.length && !L[s].trim()) s++;
    if (!/^```/.test(L[s] || '')) continue;
    let e = s + 1;
    while (e < L.length && L[e] !== '```') e++;
    out.push({ start: s, end: e, file: m[1] });
    i = e;
  }
  return out;
}

// What a block types: its lines after a prompt, and its \u00bb lines (typed with no prompt: !line)
function typed(b) {
  if (b.shown) return b.shown;
  const t = [];
  for (const l of b.lines) {
    if (l.startsWith('\u00ab')) continue;
    if (l.startsWith('\u00bb ')) { t.push('!line ' + l.slice(2)); continue; }
    for (const p of b.prompts) { const m = p.exec(l); if (m) { t.push(l.slice(m[1].length)); break; } }
  }
  return t;
}

// The transcript's parts, a part a prompt's line and what follows it
function parts(lines, prompts) {
  const out = [];
  for (const l of lines) {
    if (prompts.some(p => p.test(l)) || BARE.test(l)) out.push([l]);
    else if (out.length) out[out.length - 1].push(l);
    else out.push([l]);
  }
  return out;
}

// A file named on the command line, or by a book's name: { file, edition } (edition: its book's class, or '')
function fileOf(f) {
  const m = /^(?:.*[\\/])?([\w-]+)[\\/]([^\\/]+)$/.exec(f), b = m && m[1] !== 'manual' && books.book(m[1]);
  if (b && b.class) return { file: b.find(m[2]), edition: b.class };
  return { file: path.isAbsolute(f) ? f : fs.existsSync(f) ? f : path.join(BOOK, f), edition: '' };
}

// A file's text, as an edition reads it (its lines in the same places)
const textOf = (file, edition) => edition ? books.read(file, edition, { keep: true }) : fs.readFileSync(file, 'utf8');

// Run a block.  OUT: { got: its lines, stuck: undefined, or the last line of one that didn't get back to a prompt }
function run(b) {
  const o = { boot: false, vera: true, smc: true, rtc: true, modules: 3, sd: true, edition: b.edition, cycles: 4000, raw: false, file: '-' };
  // A block typed at rc's prompt starts rc first (unless its setup does)
  if (!b.script && b.lines.length && b.lines[0].startsWith('% ') && !b.setup.some(l => /^rc\b/.test(l))) b.setup = ['rc'].concat(b.setup);
  // (and one typed at hylang's, hylang)
  if (!b.script && b.lines.length && b.lines[0].startsWith('hylang> ') && !b.setup.some(l => /^hylang\b/.test(l))) b.setup = ['hylang'].concat(b.setup);
  // (and one typed at BASIC's, basic)
  if (!b.script && b.lines.length && b.lines[0].startsWith('> ') && !b.setup.some(l => /^basic\b/.test(l))) b.setup = ['basic'].concat(b.setup);
  const script = ['#! ' + b.opts].concat(b.script || b.setup.concat(typed(b))).join('\n');
  let lines = capture(script, Object.assign({}, o)).split('\n');
  while (lines.length && !lines[0].trim()) lines.shift();
  if (b.shown) {                                                // From the shell's line with its first command on
    const at = lines.findIndex(l => l.endsWith(b.shown[0]) && PROMPTS.slice(0, 2).some(p => p.test(l)));
    lines = at < 0 ? lines : lines.slice(at);
  } else if (!b.script && b.setup.length) {
    // Drop the setup's parts: one a line typed, from the first prompt's
    const ps = parts(lines, b.prompts);
    const first = typed(b)[0];
    let k = 0, n = 0;
    while (k < ps.length && n < b.setup.length) { if (b.prompts.some(p => p.test(ps[k][0]))) n++; k++; }
    while (k < ps.length && first !== undefined && !ps[k][0].endsWith(first)) k++;
    lines = [].concat(...ps.slice(k));
  }
  // The block's end: at !end's text, if it has one; a bare prompt last only if the book's has one
  if (b.endText) { const e = lines.findIndex(l => l.includes(b.endText)); if (e >= 0) lines = lines.slice(0, e + 1); }
  const hasBare = b.lines.length && BARE.test(b.lines[b.lines.length - 1]);
  while (lines.length && !lines[lines.length - 1].trim()) lines.pop();
  const last = lines.length ? lines[lines.length - 1] : '';
  const stuck = b.endText || BACK.test(last) ? undefined : last.trim();
  if (!hasBare && lines.length && BARE.test(last)) lines.pop();
  while (b.shown && lines.length && !lines[lines.length - 1].trim()) lines.pop();
  return { got: lines.map(l => l.replace(/\s+$/, '')), stuck };
}

// What each block did (run's), J at a time in processes of their own: a map, FILE:START -> it
function runAll(jobs, J) {
  const { fork } = require('child_process');
  const out = new Map();
  let next = 0;
  return Promise.all(Array.from({ length: Math.min(J, jobs.length) }, () => new Promise((done, fail) => {
    const p = fork(__filename, ['--worker']);
    const give = () => { if (next < jobs.length) p.send(jobs[next++]); else p.disconnect(); };
    p.on('message', r => { out.set(r.key, r.res); give(); });
    p.on('error', fail);
    p.on('exit', code => code ? fail(new Error('a worker ended: ' + code)) : done());
    give();
  }))).then(() => out);
}

async function main() {
  const argv = process.argv.slice(2);
  if (argv[0] === '--worker') {
    process.on('message', b => process.send({ key: b.key, res: run(Object.assign(b, { prompts: b.prompts.map(s => new RegExp(s)) })) }));
    return;
  }
  let J = Math.max(1, require('os').cpus().length - 2);
  const j = argv.indexOf('-j');
  if (j >= 0) J = +argv.splice(j, 2)[1] || 1;
  const fix = argv.includes('--fix'), list = argv.includes('--list');
  let files = argv.filter(a => !a.startsWith('--'));
  // A book's files: the manual's ("."), or another book's folder ("companion", "buildlog", "educator", "companion-hylang")
  const bookOf = b => b.files.flat().filter(f => f.name.endsWith('.md')).map(f => (b.dir ? b.dir + '/' : '') + f.name);
  if (!files.length) files = ['.'];
  files = [].concat(...files.map(f => { const b = (f === '.' || /^[\w-]+[\\/]?$/.test(f)) && books.book(f.replace(/[\\/]$/, '')); return b ? bookOf(b) : [f]; }));
  let bad = 0, n = 0, never = 0;
  const split = spec => { const m = /^(.*?)(?::(\d+))?$/.exec(spec); return [m[1], m[2]]; };
  let ran = new Map();
  if (!list && J > 1) {
    const jobs = [];
    for (const spec of files) {
      const [f, at] = split(spec), { file, edition } = fileOf(f);
      blocks(textOf(file, edition)).forEach((b, k) => {
        if (!at || b.start + 1 <= +at && +at <= b.end + 1) jobs.push(Object.assign({}, b, { key: edition + file + ':' + k, edition, prompts: b.prompts.map(r => r.source) }));
      });
    }
    ran = await runAll(jobs, J);
  }
  for (const spec of files) {
    const [f, at] = split(spec);
    const { file, edition } = fileOf(f);
    let text = fs.readFileSync(file, 'utf8');                  // (As it is, for --fix; the blocks are the edition's, in the same lines)
    const mine = () => textOf(file, edition);
    const all = text => blocks(text).map((b, k) => Object.assign(b, { key: edition + file + ':' + k, edition }));
    const bs = all(mine()).filter(b => !at || b.start + 1 <= +at && +at <= b.end + 1);
    const fixes = [];
    // Each listing held against its file (--fix: made it), the last first (so a fix leaves the others' lines where
    // they were)
    for (const g of at ? [] : listings(mine()).reverse()) {
      n++;
      const where = path.basename(file) + ':' + (g.start + 1);
      if (list) { console.log(where + '  listing ' + g.file); continue; }
      const L = text.replace(/\r\n?/g, '\n').split('\n');
      const want = fs.readFileSync(path.join(BOOK, g.file), 'utf8').replace(/\r\n?/g, '\n').replace(/\n$/, '').split('\n');
      if (L.slice(g.start + 1, g.end).join('\n') === want.join('\n')) { console.log(where + '  ok (' + g.file + ')'); continue; }
      bad++;
      console.log(where + '  DIFFERS from ' + g.file);
      if (fix) { L.splice(g.start + 1, g.end - g.start - 1, ...want); text = L.join('\n'); fs.writeFileSync(file, text); console.log('fixed the listing'); }
    }
    for (const b of (at ? bs : all(mine()))) {
      n++;
      const where = path.basename(file) + ':' + (b.start + 1);
      if (list) { console.log(where + '  ' + (b.opts || '') + '\n  ' + (b.script || b.setup.concat(typed(b))).join('\n  ')); continue; }
      const want = b.lines.filter(l => !l.startsWith('\u00ab')).map(l => l.replace(/^\u00bb /, '').replace(/\s+$/, ''));
      const { got, stuck } = ran.get(b.key) || run(b);
      if (stuck !== undefined) { never++; console.log(where + '  NO PROMPT at its end: a program still runs, or waits; the last line is "' + stuck + '"'); }
      if (want.join('\n') === got.join('\n')) { if (stuck === undefined) console.log(where + '  ok'); continue; }
      bad++;
      console.log(where + '  DIFFERS');
      const max = Math.max(want.length, got.length);
      for (let i = 0; i < max; i++) if (want[i] !== got[i]) console.log('    book:  ' + (want[i] ?? '(none)') + '\n    hydra: ' + (got[i] ?? '(none)'));
      // (The » lines marked again, in order)
      const raws = b.lines.filter(l => l.startsWith('» ')).map(l => l.slice(2).replace(/\s+$/, ''));
      fixes.push({ b, got: got.map(l => raws.length && l === raws[0] ? '» ' + raws.shift() : l) });
    }
    if (fix && fixes.length) {
      const L = text.replace(/\r\n?/g, '\n').split('\n');
      // (A line that's right stays as it's written: it can have an edition's marks in it)
      for (const { b, got } of fixes.reverse()) L.splice(b.start + 1, b.end - b.start - 1, ...got.map((l, i) => b.lines[i] === l ? L[b.start + 1 + i] : l));
      fs.writeFileSync(file, L.join('\n'));
      console.log('fixed ' + fixes.length + ' in ' + path.basename(file));
    }
  }
  if (!list) console.log(n + ' blocks, ' + bad + ' differ' + (fix && bad ? ' (fixed)' : '') + (never ? ', ' + never + " don't get back to a prompt" : ''));
  process.exitCode = never || bad && !fix ? 1 : 0;
}

if (require.main === module) main();
module.exports = { blocks, typed };
