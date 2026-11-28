#!/usr/bin/env node
// labtable.js - the course guide's table of labs, from the lab sheets themselves.  Each sheet's box ("> **THIS
// LAB:** Two lessons, after Lab 5. Manual: Chapter 8, sections 8.11 to 8.14. You need a Hydra. ...") gives its
// lessons, the labs before it, its reading and what it needs; a two-lesson sheet's "> **END OF LESSON ONE:**" box
// gives where the first lesson ends.  From them:
//   - Topic 2's table of labs (educator/t02-shapes.md, between its markers), with the labs' total;
//   - each lab's "**Lessons:**" line in Topic 5 (educator/t05-lessons.md), just after the lab's heading.
// So the guide and the sheets can't disagree about how long a lab takes.  build.js runs it for the guide.
//
// Usage: node manual/tools/labtable.js [--check]     (--check: change nothing; exit 1 if a file would change)
'use strict';
const fs = require('fs');
const path = require('path');

const BOOK = path.join(__dirname, '..');
const SHEETS = path.join(BOOK, 'companion');
const T02 = path.join(BOOK, 'educator', 't02-shapes.md');
const T05 = path.join(BOOK, 'educator', 't05-lessons.md');
const TAG = 'tools/labtable.js';
const COUNT = { one: 1, two: 2, three: 3 };
const WORD = ['', 'one', 'two', 'three'];

// A sheet: { num, title, lessons, after, reads, needs, breakAfter }
function sheet(file) {
  const text = fs.readFileSync(file, 'utf8').replace(/\r\n?/g, '\n');
  const fail = why => { throw new Error(path.basename(file) + ': ' + why); };
  const h = /^# Lab (\d+)\. (.+)$/m.exec(text) || fail('no "# Lab N. Title" heading');
  const box = /^> \*\*THIS LAB:\*\*([\s\S]*?)\n(?!>)/m.exec(text) || fail('no THIS LAB box');
  const facts = box[1].replace(/\n> ?/g, ' ').replace(/\s+/g, ' ').trim();
  const m = /^(One|Two|Three) lessons?(?:, after (.+?))?\. Manual: (.+?)\.(?= [A-Z]) /.exec(facts) ||
    fail('its box must start "One lesson[, after Lab N]. Manual: ...": ' + facts.slice(0, 80));
  const need = /\bYou need (.+?)\.(?= |$)/.exec(facts) || (/\bPart A needs (.+?)\.(?= |$)/.exec(facts));
  if (!need) fail('no "You need ..." in its box');
  const lessons = COUNT[m[1].toLowerCase()];
  // The break: the step after the END OF LESSON ONE box
  const L = text.split('\n');
  const at = L.findIndex(l => /^> \*\*END OF LESSON ONE:\*\*/.test(l));
  let breakAfter = 0;
  if (at >= 0) {
    const next = L.slice(at).map(l => /^(\d+)\. /.exec(l)).find(Boolean) || fail('no step after END OF LESSON ONE');
    breakAfter = +next[1] - 1;
    const said = /start at step (\d+)/.exec(L.slice(at, at + 6).map(l => l.replace(/^> ?/, '')).join(' '));
    if (!said || +said[1] !== +next[1]) fail('END OF LESSON ONE should say "start at step ' + next[1] + '"');
  }
  if (lessons > 1 && !breakAfter) fail('a lab of ' + lessons + ' lessons needs an END OF LESSON ONE box');
  if (lessons === 1 && breakAfter) fail('a one-lesson lab has an END OF LESSON ONE box');
  return { num: +h[1], title: h[2].trim(), lessons, after: m[2] ? m[2].replace(/\bLabs? /g, '') : '', reads: compact(m[3]),
    needs: cap(need[1].split(/: /)[0]), breakAfter };
}

const cap = s => s[0].toUpperCase() + s.slice(1);

// A sheet's reading, the table's short way: "Chapter 8, sections 8.11 to 8.14, and section 9.7" is "8.11-8.14, 9.7"
function compact(r) {
  // (A choice, "the second chapter of your language: Chapter 20 (HyForth), ...": the chapters alone)
  let s = r.includes(': ') ? r.slice(r.indexOf(': ') + 2).replace(/ \([^)]*\)/g, '') : r;
  return s.replace(/\bsections? ([\d.]+) to ([\d.]+)/g, '$1-$2').replace(/\bsections? /g, '')
    .replace(/\bChapter (\d+), (?=\1\.)/g, '')                  // (Its sections name the chapter)
    .replace(/\bChapter (\d+)/g, 'Ch $1')
    .replace(/; and /g, '; ').replace(/,? and /g, ', ')
    .replace(/\bCh (\d+), (?=\d)/g, 'Ch $1; ')                  // (A chapter, then another's sections)
    .replace(/(, | or )Ch (\d+)/g, '$1$2');
}

function sheets() {
  return fs.readdirSync(SHEETS).filter(f => /^lab\d+\.md$/.test(f)).sort().map(f => sheet(path.join(SHEETS, f)));
}

function table(labs) {
  const rows = labs.map(l => '| ' + l.num + ' ' + l.title + ' | ' + l.lessons + ' | ' + l.reads + ' | ' + l.needs + ' | ' + l.after + ' |');
  const total = labs.reduce((a, l) => a + l.lessons, 0);
  const by = n => labs.filter(l => l.lessons === n).length;
  return '| Lab | Lessons | Reads | Needs | After labs |\n|---|---|---|---|---|\n' + rows.join('\n') + '\n\n' +
    'The labs come to ' + total + ' lessons: ' + by(1) + ' labs of one lesson, and ' + by(2) + ' of two.' +
    (by(3) ? ' ' + by(3) + ' take three.' : '') + '\n';
}

// A file's text with its line ends kept (CRLF or LF)
function write(file, text, check) {
  const old = fs.readFileSync(file, 'utf8');
  const out = old.includes('\r\n') ? text.replace(/\r?\n/g, '\r\n') : text;
  if (out === old) return false;
  if (!check) fs.writeFileSync(file, out);
  return true;
}

function update(check) {
  const labs = sheets();
  let changed = [];
  // Topic 2: between the markers
  let t = fs.readFileSync(T02, 'utf8').replace(/\r\n/g, '\n');
  const a = '<!-- generated: ' + TAG + ' -->\n\n', b = '\n<!-- end generated: ' + TAG + ' -->';
  const p = t.indexOf(a), q = t.indexOf(b, p);
  if (p < 0 || q < 0) throw new Error('t02-shapes.md: no markers for ' + TAG);
  t = t.slice(0, p + a.length) + table(labs) + t.slice(q);
  if (write(T02, t, check)) changed.push('t02-shapes.md');
  // Topic 5: a "**Lessons:**" paragraph after each lab's heading
  let u = fs.readFileSync(T05, 'utf8').replace(/\r\n/g, '\n');
  for (const l of labs) {
    const re = new RegExp('^### Lab ' + l.num + '\\. (.*)\\n\\n(\\*\\*Lessons:\\*\\* .*\\n\\n)?', 'm');
    const m = re.exec(u);
    if (!m) throw new Error('t05-lessons.md: no "### Lab ' + l.num + '." heading');
    if (m[1].trim() !== l.title) throw new Error('t05-lessons.md: Lab ' + l.num + ' is "' + m[1].trim() + '", and its sheet says "' + l.title + '"');
    const line = '**Lessons:** ' + WORD[l.lessons] + (l.breakAfter ? '. The first ends after step ' + l.breakAfter + ', where the sheet says so' : '') + '.\n\n';
    u = u.slice(0, m.index) + '### Lab ' + l.num + '. ' + m[1] + '\n\n' + line + u.slice(m.index + m[0].length);
  }
  if (write(T05, u, check)) changed.push('t05-lessons.md');
  return changed;
}

if (require.main === module) {
  const check = process.argv.includes('--check');
  const changed = update(check);
  if (check && changed.length) { console.log('labtable: out of date: ' + changed.join(', ') + ' (run node manual/tools/labtable.js)'); process.exit(1); }
  console.log('labtable: ' + (changed.length ? (check ? '' : 'wrote ') + changed.join(', ') : 'the guide matches the lab sheets'));
}
module.exports = { update, sheets };
