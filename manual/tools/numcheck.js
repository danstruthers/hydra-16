#!/usr/bin/env node
// numcheck.js - the answers' numbers held against their transcripts.  In each answer of the course guide (a "**3.**",
// a numbered question, a "**Challenge.**"), each number its prose gives is looked for in that answer's own
// transcripts (its ```session blocks).  A number that the prose gives and the transcripts beside it don't show is
// reported.  Most often it's a figure from an older run: "47 programs" over a transcript that shows 46.
//
// Usage: node manual/tools/numcheck.js [FILE.md ...]      (no files: the guide's answers, educator/t10 to t17, and t19,
//                                                   in each of its editions)
//   Only an answer with a transcript of its own is checked, and only its numbers of two digits or more (or with a
//   decimal point): a single digit is too often a count of words, not a result.  A place's number is left out
//   ("section 14.3", "Labs 16 and 17", "step 2", "pin 5").  So is a number listed in numcheck-ok.txt, beside this
//   file: a line "FILE ANSWER NUMBER  why" for a number that's right though no transcript shows it (a sum, or a fact
//   from the manual).  Numbers match without their leading zeros, so $0830 is the 000830 of a labels file.
//   Exit status 1 if anything is reported.
'use strict';
const fs = require('fs');
const path = require('path');

const books = require('./book.js');
const OK = path.join(__dirname, 'numcheck-ok.txt');

// A place or a name, not a result: the word and its numbers ("sections 9.1 to 9.3", "Labs 16, 17 and 18", "pin 5")
const PLACE = /\b(?:sections?|chapters?|ch|labs?|steps?|figures?|appendix|units?|projects?|topics?|questions?|cards?|pins?|sets?|weeks?|lessons?|sessions?|tables?)\s+[\d.]+(?:-\d+)?(?:(?:\s*,\s*|\s+(?:and|to|or)\s+)[\d.]+(?:-\d+)?)*/gi;
// An answer's own number at the start of its line: "**3.**", "**5 and 6.**", "**1. The parts.**", "2."
const LABEL = /^(\s*)(\*\*\d+(?: and \d+)?\.[^*]*\*\*|\d+\.)(?=\s|$)/;

// The file's answers: each { name, prose (its lines outside code and comments), shown (the numbers its sessions
// show), sessions (how many) }.  An answer runs from its label to the next label or heading
function answers(text) {
  const L = text.replace(/\r\n?/g, '\n').split('\n');
  const out = [];
  let lab = '', cur = null, inQuestions = false;
  const start = name => { cur = { name: (lab ? lab + ' ' : '') + name, prose: [], shown: new Set(), sessions: 0 }; out.push(cur); };
  for (let i = 0; i < L.length; i++) {
    const l = L[i];
    let m;
    if ((m = /^#{2,3}\s+(.*)$/.exec(l))) {
      const h = /^(Lab|Project|Unit|Set)\s+(\d+)/.exec(m[1]);
      lab = h ? h[1] + ' ' + h[2] : m[1].replace(/\s+/g, '-').slice(0, 30);
      inQuestions = false; start('intro'); continue;
    }
    if ((m = /^\*\*(\d+)(?: and \d+)?[. ]/.exec(l))) { inQuestions = false; start(m[1]); }
    else if (/^\*\*Questions\.\*\*/.test(l)) { inQuestions = true; start('Q'); }
    else if (/^\*\*Challenge\b/.test(l)) { inQuestions = false; start('Challenge'); }
    else if ((m = /^(\d+)\.\s/.exec(l)) && inQuestions) start('Q' + m[1]);
    if (!cur) start('intro');
    if (/^<!--/.test(l)) { while (i < L.length && !/-->/.test(L[i])) i++; continue; }
    if ((m = /^```(\w*)/.exec(l))) {
      let j = i + 1;
      while (j < L.length && !/^```\s*$/.test(L[j])) j++;
      if (m[1] === 'session') {
        cur.sessions++;
        for (const s of L.slice(i + 1, j)) for (const n of numbers(s)) cur.shown.add(n);
      }
      i = j; continue;
    }
    cur.prose.push({ text: l, line: i + 1 });
  }
  return out;
}

// The numbers in a line, without their commas and leading zeros.  Hex ($8000, 0845) and decimals (1.5) are
// numbers; the digits of a name (U12, PA2, x2, 65C02, hydra-16, L0834) aren't
function numbers(s) {
  const out = [];
  for (const m of s.matchAll(/(?<![\w.$-])\$?(\d{1,3}(?:,\d{3})+|\d+(?:\.\d+)?)(?![\w-]|\.\d)/g)) {
    out.push(m[1].replace(/,/g, '').replace(/^0+(?=\d)/, ''));
  }
  return out;
}

function main() {
  const args = process.argv.slice(2);
  const files = args.length ? args.map(f => ({ path: f, class: 'hybasic' })) : [].concat(...books.books().filter(b => (b.base || b.dir) === 'educator')
    .map(b => b.files.flat().filter(f => /^t(1[0-7]|19)-.*\.md$/.test(f.name)).map(f => ({ path: f.path, class: b.class }))));
  const ok = new Set();
  if (fs.existsSync(OK)) for (const l of fs.readFileSync(OK, 'utf8').split(/\r?\n/)) {
    const m = /^(\S+)\s+(.+?)\s+(\S+)(?:\s{2,}.*)?$/.exec(l.trim());
    if (m && !l.startsWith('#')) ok.add(m[1] + '|' + m[2] + '|' + m[3].replace(/,/g, '').replace(/^\$?0+(?=\d)/, '').replace(/^\$/, ''));
  }
  let bad = 0;
  const seen = new Set();
  for (const { path: f, class: E } of files) {
    const base = path.basename(f), text = books.read(f, E, { keep: true });
    if (seen.has(f + '\n' + text)) continue;                    // (Shared, and the same in both)
    seen.add(f + '\n' + text);
    for (const a of answers(text)) {
      if (!a.sessions) continue;
      for (const p of a.prose) {
        const text = p.text.replace(/\]\([^)]*\)/g, ']').replace(LABEL, (m0, sp, n) => sp + ' '.repeat(n.length))
          .replace(PLACE, m0 => ' '.repeat(m0.length));
        for (const n of numbers(text)) {
          if (a.shown.has(n) || (n.length < 2 && !n.includes('.'))) continue;
          if (ok.has(base + '|' + a.name + '|' + n)) continue;
          console.log(path.relative(books.MANUAL, f).replace(/\\/g, '/') + ' (' + E + '):' + p.line + ': ' + a.name + ': ' + n + " isn't in its transcript: " + p.text.trim().slice(0, 90));
          bad++;
        }
      }
    }
  }
  if (bad) { console.log(bad + ' number(s) to look at (a right one goes in tools/numcheck-ok.txt)'); process.exit(1); }
  console.log('numcheck: every number in the answers is in its transcript, or known');
}

main();
