#!/usr/bin/env node
// labtable.js - the course guide's table of labs, from the lab sheets themselves.  Each lab's core fits one lesson,
// except where a sheet says it takes two.  A sheet's box gives that, the labs before it, its reading and what it
// needs: "> **THIS LAB:** One lesson, after Lab 4. Manual: Chapter 9. You need a Hydra. ...", or, for a lab with
// extra steps for a second lesson, "One lesson, and a second for the extra steps, after Lab 5. Manual: ...".  Such
// a sheet's "> **EXTRA STEPS:**" box comes after its last core step, and says "start at step N".  A core of two
// lessons (Lab 3's) has a box that starts "Two lessons, after ...", and an "> **END OF LESSON ONE:**" box after the
// first lesson's last step, which says "start at step N".  It has no extra steps.  An extra lab, which a course can leave
// out (another language's), starts its box with a sentence of its own: "An extra, for ... . One lesson, ...".  From them:
//   - Topic 2's table of labs (educator/t02-year.md, between its markers): each lab's core lessons, its lessons
//     with the extra steps, and the totals;
//   - each lab's "**Lessons:**" line in Topic 5 (educator/t05-lessons.md), just after the lab's heading, which says
//     which steps are core.
// It also checks Topic 2's table of projects, which is written by hand, against the project sheets' boxes.
// So the guide and the sheets can't disagree about how long a lab takes.  build.js runs it for the guide.  It fails
// on a box that isn't in that form, on an EXTRA STEPS box that's missing, unasked for, or in the wrong place, and on
// an END OF LESSON ONE box in a sheet whose box doesn't say "Two lessons", or missing from one that does.
//
// Usage: node manual/tools/labtable.js [--check] [GUIDE]   (--check: change nothing; exit 1 if a file would change)
//   GUIDE: educator, or an edition of it (educator-hylang); none: each of them.  An edition's table and lines come from
//   the sheets as its class has them (book.js), and go in its part of a file that editions share.
'use strict';
const fs = require('fs');
const path = require('path');

const books = require('./book.js');
const TAG = 'tools/labtable.js';

// A sheet: { num, title, core, extra, after, reads, needs, steps, coreEnd, firstEnd }
//   core: the lessons its core takes (1, or 2 where the sheet says so); extra: the lab has extra steps, for a second
//   lesson; steps: its last step; coreEnd: its last core step; firstEnd: a two-lesson core's last step in lesson one
function sheet(file, E) {
  const text = books.read(file, E || 'hybasic').replace(/\r\n?/g, '\n');
  const fail = why => { throw new Error(path.basename(file) + ': ' + why); };
  const h = /^# Lab (\d+)\. (.+)$/m.exec(text) || fail('no "# Lab N. Title" heading');
  const box = /^> \*\*THIS LAB:\*\*([\s\S]*?)\n(?!>)/m.exec(text) || fail('no THIS LAB box');
  let facts = box[1].replace(/\n> ?/g, ' ').replace(/\s+/g, ' ').trim();
  const spare = /^An extra, for [^.]*\. /.exec(facts);
  if (spare) facts = facts.slice(spare[0].length);
  const m = /^(One lesson|Two lessons)(, and a second for the extra steps)?(?:, after (.+?))?\. Manual: (.+?)\.(?= [A-Z]) /.exec(facts) ||
    fail('its box must start "One lesson[, and a second for the extra steps][, after Lab N]. Manual: ...", or "Two lessons[, after Lab N]. Manual: ...": ' + facts.slice(0, 80));
  const core = m[1] === 'Two lessons' ? 2 : 1;
  if (core === 2 && m[2]) fail('its box says "Two lessons, and a second for the extra steps": a core of two lessons has no extra steps');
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
  // A box that ends a part of the steps ("EXTRA STEPS", "END OF LESSON ONE"): the step it says to start at, checked
  // against the step after it
  const line = (label) => {
    const at = L.findIndex(l => new RegExp('^> \\*\\*' + label + ':\\*\\*').test(l));
    if (at < 0) return 0;
    if (at > q) fail('its ' + label + ' box is after the Questions');
    const next = L.slice(at, q).map(l => /^(\d+)\. /.exec(l)).find(Boolean);
    if (!next) fail('no step after ' + label);
    let e = at;
    while (e < L.length && /^>/.test(L[e])) e++;
    const said = /start at step (\d+)/.exec(L.slice(at, e).map(l => l.replace(/^> ?/, '')).join(' '));
    if (!said || +said[1] !== +next[1]) fail(label + ' should say "start at step ' + next[1] + '"');
    return +next[1];
  };
  // The line between the core and the extra steps
  const ex = line('EXTRA STEPS');
  const coreEnd = ex ? ex - 1 : steps;
  if (m[2] && !ex) fail('its box promises extra steps, and it has no EXTRA STEPS box');
  if (!m[2] && ex) fail('it has an EXTRA STEPS box, and its box says "' + m[1] + '" without "and a second for the extra steps"');
  // The line between a two-lesson core's lessons
  const two = line('END OF LESSON ONE');
  if (core === 1 && two) fail('an END OF LESSON ONE box, and its box says "One lesson": the line before extra steps is EXTRA STEPS, and only a core of "Two lessons" is split');
  if (core === 2 && !two) fail('its box says "Two lessons", and it has no END OF LESSON ONE box to say where the first ends');
  return { num: +h[1], title: h[2].trim(), core, extra: !!m[2], spare: !!spare, after: m[3] ? m[3].replace(/\bLabs? /g, '') : '',
    reads: compact(m[4]), needs: cap(need[1].split(/: /)[0]), steps, coreEnd, firstEnd: two ? two - 1 : 0 };
}

const cap = s => s[0].toUpperCase() + s.slice(1);

// A sheet's reading, the table's short way: "Chapter 10, sections 10.11 to 10.14, and section 11.7" is "8.11-8.14, 9.7"
function compact(r) {
  // (A choice, "the second chapter of your language: Chapter 22 (HyForth), ...": the chapters alone)
  let s = r.includes(': ') ? r.slice(r.indexOf(': ') + 2).replace(/ \([^)]*\)/g, '') : r;
  return s.replace(/\bsections? ([\d.]+) to ([\d.]+)/g, '$1-$2').replace(/\bsections? /g, '')
    .replace(/\bChapter (\d+), (?=\1\.)/g, '')                  // (Its sections name the chapter)
    .replace(/\bChapter (\d+)/g, 'Ch $1')
    .replace(/; and /g, '; ').replace(/,? and /g, ', ')
    .replace(/\bCh (\d+), (?=\d)/g, 'Ch $1; ')                  // (A chapter, then another's sections)
    .replace(/(, | or )Ch (\d+)/g, '$1$2');
}

// The sheets of a book, by their names' pattern: [{ name, path }]
const named = (b, re) => b.files.flat().filter(f => re.test(f.name));
function sheets(b) {
  b = b || books.book('companion');
  return named(b, /^lab\d+\.md$/).map(f => sheet(f.path, b.class));
}

const and = a => a.length < 2 ? a.join('') : a.slice(0, -1).join(', ') + ' and ' + a[a.length - 1];

// Topic 2's table: a core is one lesson, or two where its sheet says so; a lab with extra steps has one more, with them
function table(labs) {
  const rows = labs.map(l => '| ' + l.num + ' ' + l.title + (l.spare ? ' (an extra)' : '') + ' | ' + l.core + ' | ' + (l.core + (l.extra ? 1 : 0)) + ' | ' +
    l.reads + ' | ' + l.needs + ' | ' + l.after + ' |');
  const spares = labs.filter(l => l.spare), course = labs.filter(l => !l.spare);
  const ex = course.filter(l => l.extra).length;
  const cores = course.reduce((s, l) => s + l.core, 0);
  const more = spares.reduce((s, l) => s + l.core + (l.extra ? 1 : 0), 0);
  const twos = labs.filter(l => l.core === 2).map(l => l.num);
  const cored = twos.length ? 'Every lab\'s core is one lesson, except ' + (twos.length === 1 ? 'Lab ' + twos[0] + '\'s, which is two'
    : 'those of Labs ' + and(twos) + ', which are two each') + ', so the cores come to ' + cores + ' lessons.'
    : 'Every lab\'s core is one lesson, so the cores come to ' + cores + ' lessons.';
  return '| Lab | Core | With extras | Reads | Needs | After labs |\n|---|---|---|---|---|---|\n' + rows.join('\n') +
    '\n| **Total' + (spares.length ? ', without the extras' : '') + '** | **' + cores + '** | **' + (cores + ex) + '** | | | |\n\n' +
    (spares.length ? 'Labs ' + and(spares.map(l => l.num)) + ' are extras, which a course can leave out. They come to ' + more + ' lessons, and the totals ' +
    'leave them out. For the other ' + course.length + ' labs, every' : 'Every') + cored.slice(5) + ' Of the ' + course.length + ' labs, ' + ex + ' have extra steps, for a second lesson where a course has time. ' +
    'With all of them, the labs come to ' + (cores + ex) + ' lessons.\n';
}

// Topic 5's line for a lab: its lessons, and which steps are core
function lessons(l) {
  if (l.core === 2) return '**Lessons:** two, for the core. The first ends after step ' + l.firstEnd + ', where the sheet says so. Every step is core.\n\n';
  if (!l.extra) return '**Lessons:** one. Every step is core.\n\n';
  const a = l.coreEnd + 1, rest = a === l.steps ? 'Step ' + a + ' is' : 'Steps ' + a + (a + 1 === l.steps ? ' and ' : ' to ') + l.steps + ' are';
  return '**Lessons:** ' + (l.spare ? 'an extra lab. One' : 'one') + ', for the core, steps 1 to ' + l.coreEnd + '. ' + rest + ' extra, for a second lesson.\n\n';
}

// A file's text with its line ends kept (CRLF or LF)
function write(file, text, check) {
  const old = fs.readFileSync(file, 'utf8');
  const out = old.includes('\r\n') ? text.replace(/\r?\n/g, '\r\n') : text;
  if (out === old) return false;
  if (!check) fs.writeFileSync(file, out);
  return true;
}

// GUIDE's tables made again (none: every edition's).  Gives the files that changed (or would)
function update(check, guide) {
  if (guide === undefined) return [].concat(...books.books().filter(b => (b.base || b.dir) === 'educator').map(b => update(check, b.dir)));
  const g = books.book(guide), c = books.book(books.pair(guide, 'companion')), E = g.class, labs = sheets(c);
  const T02 = g.find('t02-year.md'), T05 = g.find('t05-lessons.md'), changed = [];
  // (Each file's lines as they are, and as this edition has them, one for one)
  const lines = file => [fs.readFileSync(file, 'utf8'), books.read(file, E, { keep: true })].map(s => s.replace(/\r\n/g, '\n').split('\n'));
  // Topic 2: between the markers
  let [raw, mine] = lines(T02);
  const p = mine.indexOf('<!-- generated: ' + TAG + ' -->'), q = mine.indexOf('<!-- end generated: ' + TAG + ' -->');
  if (p < 0 || q < p) throw new Error('t02-year.md: no markers for ' + TAG + ' in the edition ' + E);
  raw.splice(p + 1, q - p - 1, '', ...table(labs).split('\n').slice(0, -1), '');
  if (write(T02, raw.join('\n'), check)) changed.push(g.dir + '/t02-year.md');
  // Topic 5: a "**Lessons:**" paragraph after each lab's heading, the last lab first, so that the lines before stay put
  [raw, mine] = lines(T05);
  for (const l of [...labs].reverse()) {
    const at = mine.findIndex(s => s.startsWith('### Lab ' + l.num + '. '));
    if (at < 0) throw new Error('t05-lessons.md: no "### Lab ' + l.num + '." heading');
    const title = mine[at].replace(/^### Lab \d+\. /, '').trim();
    if (title !== l.title) throw new Error('t05-lessons.md: Lab ' + l.num + ' is "' + title + '", and its sheet says "' + l.title + '"');
    let k = at + 1;
    while (k < mine.length && !mine[k].trim() ) k++;
    const has = k < mine.length && mine[k].startsWith('**Lessons:**');
    if (has) raw[k] = lessons(l).trim(); else raw.splice(at + 1, 0, '', lessons(l).trim());
  }
  if (write(T05, raw.join('\n'), check)) changed.push(g.dir + '/t05-lessons.md');
  checkProjects(books.read(T02, E).replace(/\r\n/g, '\n'), c);
  return changed;
}

// Topic 2's table of projects is written by hand: its "Written in" and Needs columns aren't in the project sheets' boxes
// in a form a tool can read.  But each row's title, lessons and labs must agree with the project's own box
// ("> **THIS PROJECT:** Three lessons, after Labs 20 and 21, and one more for the challenge. Manual: ..."), and so
// must the total under the table.  A disagreement is an error.
const NUM = { one: 1, two: 2, three: 3, four: 4, five: 5, six: 6 };
function checkProjects(t02, c) {
  const files = named(c, /^proj\d+\.md$/).filter(f => f.name !== 'proj0-how.md');
  const fail = why => { throw new Error(why); };
  const nums = s => (s.match(/\d+/g) || []).map(Number).sort((a, b) => a - b).join(',');
  let base = 0, all = 0;
  for (const { name: f, path: file } of files) {
    const text = books.read(file, c.class).replace(/\r\n?/g, '\n');
    const h = /^# Project (\d+)\. (.+)$/m.exec(text) || fail(f + ': no "# Project N. Title" heading');
    const box = /^> \*\*THIS PROJECT:\*\*([\s\S]*?)\n(?!>)/m.exec(text) || fail(f + ': no THIS PROJECT box');
    const facts = box[1].replace(/\n> ?/g, ' ').replace(/\s+/g, ' ').trim();
    const m = /^(\w+) lessons?, after (.+?)(, and one more for the challenge)?\. Manual:/.exec(facts) ||
      fail(f + ': its box must start "N lessons, after ...[, and one more for the challenge]. Manual:": ' + facts.slice(0, 80));
    const n = NUM[m[1].toLowerCase()] || fail(f + ': "' + m[1] + '" lessons');
    base += n; all += n + (m[3] ? 1 : 0);
    const row = new RegExp('^\\| ' + h[1] + ' ([^|]+?) \\| ([^|]+?) \\| [^|]+? \\| [^|]+? \\| ([^|]+?) \\|$', 'm').exec(t02) ||
      fail('t02-year.md: no row for Project ' + h[1] + ' in the table of projects');
    if (row[1] !== h[2].trim()) fail('t02-year.md: Project ' + h[1] + ' is "' + row[1] + '", and its sheet says "' + h[2].trim() + '"');
    const want = n + (m[3] ? ', and 1 for the challenge' : '');
    if (row[2] !== want) fail('t02-year.md: Project ' + h[1] + ' has "' + row[2] + '" lessons, and its box says "' + want + '"');
    if (nums(row[3]) !== nums(m[2])) fail('t02-year.md: Project ' + h[1] + ' comes after "' + row[3] + '", and its box says "' + m[2] + '"');
  }
  const sum = /The projects come to (\d+) lessons, or (\d+) with every challenge/.exec(t02) || fail('t02-year.md: no "The projects come to N lessons, or M with every challenge"');
  if (+sum[1] !== base || +sum[2] !== all) fail('t02-year.md: the projects come to ' + base + ' lessons, or ' + all + ' with every challenge, not ' + sum[1] + ' and ' + sum[2]);
}

if (require.main === module) {
  const check = process.argv.includes('--check');
  let changed;
  try { changed = update(check, process.argv.slice(2).find(a => !a.startsWith('--'))); } catch (e) { console.log('labtable: ' + e.message); process.exit(1); }
  if (check && changed.length) { console.log('labtable: out of date: ' + changed.join(', ') + ' (run node manual/tools/labtable.js)'); process.exit(1); }
  console.log('labtable: ' + (changed.length ? (check ? '' : 'wrote ') + changed.join(', ') : 'the guide matches the lab sheets'));
}
module.exports = { update, sheets, sheet };
