#!/usr/bin/env node
// labtable.js - the course guide's table of labs, from the lab sheets themselves.  Each lab's core fits one lesson.
// A sheet's box gives that, the labs before it, its reading and what it needs: "> **THIS LAB:** One lesson, after
// Lab 4. Manual: Chapter 7. You need a Hydra. ...", or, for a lab with extra steps for a second lesson, "One lesson,
// and a second for the extra steps, after Lab 5. Manual: ...".  Such a sheet's "> **EXTRA STEPS:**" box comes after
// its last core step, and says "start at step N".  From them:
//   - Topic 2's table of labs (educator/t02-shapes.md, between its markers): each lab's core lesson, its lessons
//     with the extra steps, and the totals;
//   - each lab's "**Lessons:**" line in Topic 5 (educator/t05-lessons.md), just after the lab's heading, which says
//     which steps are core.
// So the guide and the sheets can't disagree about how long a lab takes.  build.js runs it for the guide.  It fails
// on a box that isn't in that form, and on an EXTRA STEPS box that's missing, unasked for, or in the wrong place.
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

// A sheet: { num, title, extra, after, reads, needs, steps, coreEnd }
//   extra: the lab has extra steps, for a second lesson; steps: its last step; coreEnd: its last core step
function sheet(file) {
  const text = fs.readFileSync(file, 'utf8').replace(/\r\n?/g, '\n');
  const fail = why => { throw new Error(path.basename(file) + ': ' + why); };
  const h = /^# Lab (\d+)\. (.+)$/m.exec(text) || fail('no "# Lab N. Title" heading');
  const box = /^> \*\*THIS LAB:\*\*([\s\S]*?)\n(?!>)/m.exec(text) || fail('no THIS LAB box');
  const facts = box[1].replace(/\n> ?/g, ' ').replace(/\s+/g, ' ').trim();
  const m = /^One lesson(, and a second for the extra steps)?(?:, after (.+?))?\. Manual: (.+?)\.(?= [A-Z]) /.exec(facts) ||
    fail('its box must start "One lesson[, and a second for the extra steps][, after Lab N]. Manual: ...": ' + facts.slice(0, 80));
  const need = /\bYou need (.+?)\.(?= |$)/.exec(facts) || (/\bPart A needs (.+?)\.(?= |$)/.exec(facts));
  if (!need) fail('no "You need ..." in its box');
  // The steps: the numbered lines of its Do sections, up to the Questions
  const L = text.split('\n');
  const q = L.findIndex(l => /^### Questions/.test(l));
  if (q < 0) fail('no "### Questions"');
  const nums = L.slice(0, q).map(l => /^(\d+)\. /.exec(l)).filter(Boolean).map(x => +x[1]);
  if (!nums.length) fail('no steps');
  nums.forEach((n, i) => { if (n !== i + 1) fail('its steps should be numbered 1 to ' + nums.length + ', and step ' + (i + 1) + ' is ' + n); });
  const steps = nums.length;
  // The line between the core and the extra steps
  const at = L.findIndex(l => /^> \*\*EXTRA STEPS:\*\*/.test(l));
  let coreEnd = steps;
  if (at >= 0) {
    if (at > q) fail('its EXTRA STEPS box is after the Questions');
    const next = L.slice(at, q).map(l => /^(\d+)\. /.exec(l)).find(Boolean);
    if (!next) fail('no step after EXTRA STEPS');
    coreEnd = +next[1] - 1;
    let e = at;
    while (e < L.length && /^>/.test(L[e])) e++;
    const said = /start at step (\d+)/.exec(L.slice(at, e).map(l => l.replace(/^> ?/, '')).join(' '));
    if (!said || +said[1] !== +next[1]) fail('EXTRA STEPS should say "start at step ' + next[1] + '"');
  }
  if (m[1] && at < 0) fail('its box promises extra steps, and it has no EXTRA STEPS box');
  if (!m[1] && at >= 0) fail('it has an EXTRA STEPS box, and its box says "One lesson" without "and a second for the extra steps"');
  if (L.some(l => /^> \*\*END OF LESSON ONE:\*\*/.test(l))) fail('an END OF LESSON ONE box: the line is EXTRA STEPS now');
  return { num: +h[1], title: h[2].trim(), extra: !!m[1], after: m[2] ? m[2].replace(/\bLabs? /g, '') : '', reads: compact(m[3]),
    needs: cap(need[1].split(/: /)[0]), steps, coreEnd };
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

// Topic 2's table: every core is one lesson; a lab with extra steps is two, with them
function table(labs) {
  const rows = labs.map(l => '| ' + l.num + ' ' + l.title + ' | 1 | ' + (l.extra ? 2 : 1) + ' | ' + l.reads + ' | ' +
    l.needs + ' | ' + l.after + ' |');
  const ex = labs.filter(l => l.extra).length;
  return '| Lab | Core | With extras | Reads | Needs | After labs |\n|---|---|---|---|---|---|\n' + rows.join('\n') +
    '\n| **Total** | **' + labs.length + '** | **' + (labs.length + ex) + '** | | | |\n\n' +
    'Every lab\'s core is one lesson, so the cores come to ' + labs.length + ' lessons. Of the ' + labs.length +
    ' labs, ' + ex + ' have extra steps, for a second lesson where a course has time. With all of them, the labs ' +
    'come to ' + (labs.length + ex) + ' lessons.\n';
}

// Topic 5's line for a lab: its lessons, and which steps are core
function lessons(l) {
  if (!l.extra) return '**Lessons:** one. Every step is core.\n\n';
  const a = l.coreEnd + 1, rest = a === l.steps ? 'Step ' + a + ' is' : 'Steps ' + a + (a + 1 === l.steps ? ' and ' : ' to ') + l.steps + ' are';
  return '**Lessons:** one, for the core, steps 1 to ' + l.coreEnd + '. ' + rest + ' extra, for a second lesson.\n\n';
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
    u = u.slice(0, m.index) + '### Lab ' + l.num + '. ' + m[1] + '\n\n' + lessons(l) + u.slice(m.index + m[0].length);
  }
  if (write(T05, u, check)) changed.push('t05-lessons.md');
  return changed;
}

if (require.main === module) {
  const check = process.argv.includes('--check');
  let changed;
  try { changed = update(check); } catch (e) { console.log('labtable: ' + e.message); process.exit(1); }
  if (check && changed.length) { console.log('labtable: out of date: ' + changed.join(', ') + ' (run node manual/tools/labtable.js)'); process.exit(1); }
  console.log('labtable: ' + (changed.length ? (check ? '' : 'wrote ') + changed.join(', ') : 'the guide matches the lab sheets'));
}
module.exports = { update, sheets, sheet };
