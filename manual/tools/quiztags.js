// quiztags.js [--fix] - Topic 16's tag table held against the quiz papers (Topic 2's for the year, Topic 18's for the
// other courses), and each paper's marks against the totals that Topics 2 and 18 and Topic 17's markbook give.  --fix
// rewrites the table's Papers column from the lists.  Shape C's second paper counts a "by language" question once for
// each of two languages: one pair from Set 4 and one question from Set 7 for each.
const fs = require('fs'), path = require('path');
const root = path.join(__dirname, '..', '..'), fix = process.argv.includes('--fix');
const ed = f => path.join(root, 'manual', 'educator', f);
const year = fs.readFileSync(ed('t02-year.md'), 'utf8').replace(/\r\n/g, '\n');
const t02 = fs.readFileSync(ed('t18-other-courses.md'), 'utf8').replace(/\r\n/g, '\n');   // the other courses
const t16raw = fs.readFileSync(ed('t16-quiz.md'), 'utf8'), crlf = t16raw.includes('\r\n');
const t16 = t16raw.replace(/\r\n/g, '\n');
const t18 = fs.readFileSync(ed('t17-kit.md'), 'utf8').replace(/\r\n/g, '\n');
let bad = 0; const say = s => { console.log(s); bad++; };

// Every question's marks, from the sets' tables, and from Set 7's "*(N marks)*"
const marks = {};
let set = 0;
for (const l of t16.split('\n')) {
  let m;
  if ((m = /^## Set (\d+)/.exec(l))) set = +m[1];
  else if (set && set < 7 && (m = /^\| (\d+) \| .*? \| (\d+) \| /.exec(l))) marks[set + '.' + m[1]] = +m[2];
  else if (set === 7 && (m = /^\*\*(\d+)\.\*\* .*\*\((\d+) marks?\)\*/.exec(l))) marks['7.' + m[1]] = +m[2];
  else if (set === 7 && (m = /^\*\*(\d+)\.\*\* /.exec(l))) marks['7.' + m[1]] = null;
}
// Set 7's marks can sit on the question's second line
{
  const re = /^\*\*(\d+)\.\*\* ([\s\S]*?)\n\n/gm; const s7 = t16.slice(t16.indexOf('## Set 7'));
  let m; while ((m = re.exec(s7))) { const k = /\*\((\d+) marks?\)\*/.exec(m[2]); if (k) marks['7.' + m[1]] = +k[1]; }
}
for (const [q, v] of Object.entries(marks)) if (v == null) say(q + ': no marks found');
const setTotals = {};
for (const [q, v] of Object.entries(marks)) setTotals[q.split('.')[0]] = (setTotals[q.split('.')[0]] || 0) + v;
let s = 0;
for (const l of t16.split('\n')) {
  let m;
  if ((m = /^## Set (\d+)/.exec(l))) s = +m[1];
  if (s && (m = /^The set has (\d+) marks/.exec(l)) && +m[1] !== setTotals[s]) say('Set ' + s + ': says ' + m[1] + ', adds to ' + setTotals[s]);
  if (s === 7 && (m = /The set has (\d+) marks/.exec(l)) && +m[1] !== setTotals[7]) say('Set 7: says ' + m[1] + ', adds to ' + setTotals[7]);
}

// A list like "1.1 to 1.5, 1.7; 2.1 to 2.3, 2.5 and 2.8" -> question numbers
function expand(text) {
  const out = [];
  const t = text.replace(/\band\b/g, ',').replace(/;/g, ',');
  for (const part of t.split(',').map(x => x.trim()).filter(Boolean)) {
    let m;
    if ((m = /^(\d+)\.(\d+) to (\d+)\.(\d+)$/.exec(part))) { for (let i = +m[2]; i <= +m[4]; i++) out.push(m[1] + '.' + i); }
    else if ((m = /^(\d+)\.(\d+)$/.exec(part))) out.push(part);
    else if (part) throw new Error('cannot read "' + part + '" in: ' + text);
  }
  return out;
}
const LANG = { HyForth: ['4.3', '4.4', '7.7'], hylang: ['4.5', '4.6', '7.8'], HyBASIC: ['4.7', '4.8', '7.9'] };
const papers = {};   // name -> { qs, lang (true if it takes the student's two languages) }
const grab = (re, what, from = t02) => { const m = re.exec(from); if (!m) { say('not found: ' + what); return ''; } return m[1].replace(/\n/g, ' '); };
const strip = s => s.replace(/\([^)]*\)/g, '');
papers.A = { qs: expand(grab(/\*\*The quiz paper:\*\* ([\s\S]*?)\. That's 15/, 'A')) };
papers.B = { qs: expand(grab(/## Shape B[\s\S]*?\*\*The quiz paper:\*\* ([\s\S]*?)\. That's/, 'B')) };
papers.C0 = { qs: expand(grab(/questions ([\d., and]+?), before anything is/, 'C0')) };
{
  const c = grab(/## Shape C[\s\S]*?\*\*The quiz papers\.\*\* The first, after Lab 15: ([\s\S]*?)\. For Set 1/, 'C');
  const [first, second] = c.split(/\. The second: /);
  papers.C1 = { qs: expand(first) };
  const sec = strip(second).replace(/three questions for each of\s+the student's languages\s*/, '');
  papers.C2 = { qs: expand(sec), lang: true };
}
['first', 'second', 'third'].forEach((n, i) => { papers['Y' + (i + 1)] = { qs: expand(grab(new RegExp('\\*\\*The ' + n + ', week \\d+:\\*\\* ([\\s\\S]*?)\\.\\s+It\\s+has'), 'Y' + (i + 1), year)) }; });
papers.D = { qs: expand(grab(/\*\*The quiz night's paper:\*\* ([\s\S]*?)\. That's/, 'D')) };
papers.E = { qs: expand(grab(/A pre-lab check, 15 minutes \| Topic 16's ([^|]*?), to see/, 'E').replace(/, and 7/, ', 7')) };
for (const p of ['C2']) for (const l of Object.values(LANG)) papers[p].qs.push(...l);

// Totals
const total = p => {
  const P = papers[p]; let n = 0;
  const langQs = new Set(Object.values(LANG).flat());
  for (const q of P.qs) if (!(P.lang && langQs.has(q))) n += marks[q];
  if (P.lang) n += 2 * (marks['4.3'] + marks['4.4'] + marks['7.7']);
  for (const l of Object.values(LANG)) if (P.lang && l.reduce((s, q) => s + marks[q], 0) !== marks['4.3'] + marks['4.4'] + marks['7.7']) say(p + ': the languages differ in marks');
  return n;
};
const T = {}; for (const p of Object.keys(papers)) { T[p] = total(p); console.log(p.padEnd(3) + T[p] + ' marks, ' + papers[p].qs.length + ' questions: ' + papers[p].qs.join(' ')); }
const want = (p, n, where) => { if (T[p] !== n) say(p + ': ' + where + ' says ' + n + ', the paper adds to ' + T[p]); };
let m;
if ((m = /That's 15\s+questions and (\d+) marks/.exec(t02))) want('A', +m[1], 'Topic 18');
if ((m = /## Shape B[\s\S]*?That's (\d+) questions and (\d+) marks/.exec(t02))) { want('B', +m[2], 'Topic 18'); if (+m[1] !== papers.B.qs.length) say('B: says ' + m[1] + ' questions, has ' + papers.B.qs.length); }
if ((m = /It has (\d+) marks\. Ask the same five/.exec(t02))) want('C0', +m[1], 'Topic 18');
if ((m = /The quiz papers, of (\d+) and (\d+) marks/.exec(t02))) { want('C1', +m[1], 'Topic 18'); want('C2', +m[2], 'Topic 18'); }
['first', 'second', 'third'].forEach((n, i) => { const k = new RegExp('\\*\\*The ' + n + ', week[\\s\\S]*?It\\s+has\\s+(\\d+)\\s+marks').exec(year); if (!k) say('Topic 2: no marks for its ' + n + ' paper'); else want('Y' + (i + 1), +k[1], 'Topic 2'); });
if ((m = /That's (\d+) marks\. Every/.exec(t02))) want('D', +m[1], 'Topic 18');
const head = (re, p, g = 1) => { const k = re.exec(t18); if (!k) say('Topic 17: no heading for ' + p); else want(p, +k[g], 'Topic 17'); };
head(/Paper 1 \((\d+)\)/, 'Y1'); head(/Paper 2 \((\d+)\)/, 'Y2'); head(/Paper 3 \((\d+)\)/, 'Y3');
head(/the team quiz \((\d+)\)/, 'A'); head(/and the quiz \((\d+)\)/, 'B'); head(/the first check \((\d+)\)/, 'C0');
head(/two quiz papers \((\d+), (\d+)\)/, 'C1'); head(/two quiz papers \((\d+), (\d+)\)/, 'C2', 2); head(/pre-lab check \((\d+)\)/, 'E');

// The tag table's Papers column
const uses = {};
for (const [p, P] of Object.entries(papers)) for (const q of P.qs) (uses[q] = uses[q] || []).push(p);
const ORDER = ['Y1', 'Y2', 'Y3', 'A', 'B', 'C0', 'C1', 'C2', 'D', 'E'];
const lines = t16.split('\n'); let seen = 0;
for (let i = 0; i < lines.length; i++) {
  const r = /^\| (\d+\.\d+) \| (.*) \|([^|]*)\|$/.exec(lines[i]);
  if (!r) continue;
  const q = r[1]; seen++;
  const cells = lines[i].split('|').map(x => x.trim());
  const kMarks = +cells[5];
  if (marks[q] !== kMarks) say(q + ': the table gives ' + kMarks + ' marks, the set ' + marks[q]);
  const want = (uses[q] || []).sort((a, b) => ORDER.indexOf(a) - ORDER.indexOf(b)).join(' ');
  if (r[3].trim() !== want) {
    if (fix) { lines[i] = lines[i].replace(/\|[^|]*\|$/, want ? '| ' + want + ' |' : '| |'); console.log('fixed ' + q + ': ' + r[3].trim() + ' -> ' + want); }
    else say(q + ': the table says "' + r[3].trim() + '", the papers say "' + want + '"');
  }
}
if (seen !== Object.keys(marks).length) say('the table has ' + seen + ' rows, the sets ' + Object.keys(marks).length + ' questions');
for (const q of Object.keys(uses)) if (!(q in marks)) say('a paper uses ' + q + ', which is not in the bank');
if (fix) fs.writeFileSync(ed('t16-quiz.md'), crlf ? lines.join('\n').replace(/\n/g, '\r\n') : lines.join('\n'));
console.log(bad ? bad + ' to look at' : 'quiztags: the tags, the papers and their marks agree');
process.exit(bad ? 1 : 0);
