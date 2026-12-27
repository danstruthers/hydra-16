#!/usr/bin/env node
// mantext.js - what man shows (/rom/lib/man/commands): the commands' entries of the Technical Reference's chapter 2
// (manual/reference/r2-commands*.md), as plain text, so the Hydra's own help is the book's.  The build runs it.
//
// The file: the pairs (256 bytes), then a line for each entry, by name, "NAME OFFSET SUMMARY" (OFFSET where its text
// starts in the file, 6 digits), then an empty line, then the texts, a 0 after each.  A text's lines are whole paragraphs,
// for man to fold to the window's width: a line folded goes on under its first character that isn't a space, or under a
// tab, which isn't shown.  The texts are packed (half the ROM's room): a byte from $80 on is two others, either of which may
// be such a one too: those at 2 * (it - $80) in the pairs; or itself, if the first of the two there is 0.
//
// Usage: node tools/mantext.js [FILE]        (default obj/gen/commands)

'use strict';
const fs = require('fs');
const path = require('path');

const BOOK = path.resolve(__dirname, '..', '..', 'manual', 'reference');
const FILES = ['r2-commands.md', 'r2-commands-e.md', 'r2-commands-n.md'];
const SHELL = 'The shell\'s own commands';                    // The section of rc's built-ins: an entry each, one level down
const DEPTH = 32;                                             // Pairs of pairs of ... at most: man's stack (STACK)
const LABEL_MAX = 14;                                         // A list's labels: longer ones have a line of their own
const LATIN = { '\u2013': '-', '\u2014': '-', '\u2018': '\'', '\u2019': '\'', '\u201c': '"', '\u201d': '"', '\u2026': '...', '\u00a0': ' ', '\u2192': '->' };

// A paragraph's text without its marks: `code`, *italic*, **bold**, [a link](to), \| and the like; code of several words
// in quotes, so it's seen where it starts and ends (label: a list's label, or a table's first cell: as it is)
function plain(s, label = false) {
  const codes = [];
  const t = s.replace(/(`+) ?([^]*?[^`]) ?\1(?!`)/g, (m, q, c) => { codes.push(c.replace(/\s*\n\s*/g, ' ')); return '\0' + (codes.length - 1) + '\0'; })
    .replace(/\[([^\]]*)\]\([^)]*\)/g, '$1').replace(/\*\*([^*]+)\*\*/g, '$1').replace(/\*([^*\s][^*]*)\*/g, '$1')
    .replace(/\\([\\|*_`<>[\]])/g, '$1').replace(/\s*\n\s*/g, ' ').replace(/\0(\d+)\0/g, (m, n) => quoted(codes[n].replace(/\\\|/g, '|'), label)).trim();
  return t.replace(/[^\x20-\x7e]/g, c => {
    if (LATIN[c]) return LATIN[c];
    if (c.charCodeAt(0) >= 0xa0 && c.charCodeAt(0) <= 0xff) return c;   // (Latin-1's: the console's font has them)
    throw new Error('mantext: a character the console hasn\'t: ' + c + ' in: ' + s);
  });
}

const quoted = (c, label) => label || !c.includes(' ') ? c : c.includes('"') ? '\'' + c + '\'' : '"' + c + '"';

// Labels and their texts, as lines: the texts under one another
function list(items) {
  const w = Math.max(...items.map(([l]) => l.length).filter(n => n <= LABEL_MAX), 1) + 4;
  return items.map(([l, t]) => l.length + 4 > w ? '  ' + l + '\n' + ' '.repeat(w) + '\t' + t : ('  ' + l).padEnd(w) + '\t' + t).join('\n');
}

// A section's Markdown as text: [block], each a paragraph, a list or some code
function blocks(md) {
  const out = [], lines = md.split('\n');
  for (let i = 0; i < lines.length;) {
    const l = lines[i];
    if (!l.trim()) { i++; continue; }
    if (l.startsWith('<!--')) { while (!lines[i++].includes('-->')); continue; }
    if (l.startsWith('```')) {                                // Code: as it is
      const code = [];
      for (i++; !lines[i].startsWith('```'); i++) code.push(('  ' + lines[i]).trimEnd());
      i++;
      out.push(code.join('\n'));
      continue;
    }
    if (l.startsWith('|')) {                                  // A table: its first cells the labels, the rest their texts
      const rows = [];
      for (; i < lines.length && lines[i].startsWith('|'); i++) rows.push(lines[i].trim().replace(/`[^`]*`/g, c => c.replace(/\\?\|/g, '\\|')).replace(/^\||\|$/g, '').split(/(?<!\\)\|/).map((c, n) => plain(c, n === 0)));
      out.push(list(rows.filter((r, n) => n > 1 && r[0]).map(r => [r[0], r.slice(1).filter(c => c).join('; ')])));
      continue;
    }
    const para = [];
    for (; i < lines.length && lines[i].trim() && !/^(```|\||<!--)/.test(lines[i]); i++) para.push(lines[i]);
    const text = para.join('\n'), def = /^([^\n]*)\n: +([^]*)$/.exec(text);
    if (def) {                                                // A term and what it is: with those next to it, one list
      const item = [plain(def[1], true), plain(def[2])];
      if (out[out.length - 1] instanceof Array) out[out.length - 1].push(item);
      else out.push([item]);
    } else if (/^([-*]|\d+\.) /.test(text)) {
      out.push(list(text.split(/\n(?=(?:[-*]|\d+\.) )/).map(t => { const m = /^([-*]|\d+\.) +([^]*)$/.exec(t); return [m[1] === '-' ? '*' : m[1], plain(m[2])]; })));
    } else out.push(plain(text));
  }
  return out.map(b => b instanceof Array ? list(b) : b);
}

// A command's entry (its name's heading taken off): { summary, text }
function entry(name, md) {
  const [head, ...parts] = md.split(/^#### /m), first = blocks(head), out = [];
  const summary = first[0].replace(/^(A program|A script|A module|A program and a module): /, '').replace(/\.$/, '');
  if (first.length > 1) out.push(...first.slice(1));
  for (const p of parts) {
    const nl = p.indexOf('\n'), title = p.slice(0, nl).trim(), b = blocks(p.slice(nl + 1));
    if (/^Examples?$/.test(title)) continue;                  // (What some show changes with the ROM they'd be in: the book has them)
    if (/^(Syntax|Arguments|Description)$/.test(title)) out.push(...b);
    else out.push(title + ': ' + b[0], ...b.slice(1));
  }
  return { name, summary, text: [name + ' - ' + summary, ...out].join('\n\n') + '\n' };
}

// One of rc's own (its name's heading taken off): its syntax, then what it does; its summary the start of that
function builtin(name, md) {
  const b = blocks(md), said = b.find(x => !x.startsWith('  ')), s = /^[^]*?[\w)]\.(?= |$)/.exec(said)[0].replace(/\.$/, '');
  const short = s.length <= 60 ? s : /^.{20,}?(?=[,:;(]| and )/.exec(s)[0].trim();
  const summary = 'rc: ' + short[0].toLowerCase() + short.slice(1);
  return { name, summary, text: [name + ' - one of rc\'s own commands', ...b].join('\n\n') + '\n' };
}

// Bytes packed: { pairs, bytes }.  The two that are next to each other most often made one byte, over and over, while there's
// a byte that means nothing yet
function pack(bytes) {
  const pairs = Buffer.alloc(256), depth = new Array(256).fill(0), own = new Set(bytes);
  let a = Array.from(bytes);
  for (let code = 0x80; code < 0x100; code++) {
    pairs[2 * (code - 0x80) + 1] = code;
    if (own.has(code)) continue;
    const count = new Map();
    for (let i = 0; i + 1 < a.length; i++) {
      if (!a[i] || !a[i + 1]) continue;                       // (Not an entry's end)
      const k = a[i] << 8 | a[i + 1];
      count.set(k, (count.get(k) || 0) + 1);
      if (a[i] === a[i + 1] && a[i + 2] === a[i]) i++;        // (Three the same: one pair)
    }
    let best = 0, n = 3;
    for (const [k, c] of count) if (c > n && Math.max(depth[k >> 8], depth[k & 255]) < DEPTH - 1) { best = k; n = c; }
    if (!best) continue;
    const x = best >> 8, y = best & 255, out = [];
    for (let i = 0; i < a.length; i++) if (a[i] === x && a[i + 1] === y) { out.push(code); i++; } else out.push(a[i]);
    a = out;
    pairs[2 * (code - 0x80)] = x;
    pairs[2 * (code - 0x80) + 1] = y;
    depth[code] = 1 + Math.max(depth[x], depth[y]);
  }
  return { pairs, bytes: Buffer.from(a) };
}

// Packed bytes as they were
function unpack(pairs, bytes) {
  const out = [], one = c => { if (c < 0x80 || !pairs[2 * (c - 0x80)]) out.push(c); else { one(pairs[2 * (c - 0x80)]); one(pairs[2 * (c - 0x80) + 1]); } };
  for (const c of bytes) one(c);
  return Buffer.from(out);
}

// The entries, by name: [{ name, summary, text }] (none, if the books aren't there: hydra-os/ copied out on its own)
function entries() {
  const found = [];
  if (!fs.existsSync(BOOK)) return found;
  for (const f of FILES) {
    const t = fs.readFileSync(path.join(BOOK, f), 'utf8').replace(/\r/g, '');
    for (const part of t.split(/^## /m).slice(1)) {
      const nl = part.indexOf('\n'), name = part.slice(0, nl).trim(), body = part.slice(nl + 1);
      if (name === SHELL) {
        for (const p of body.split(/^### /m).slice(1)) {
          const n = p.indexOf('\n'), own = p.slice(0, n).trim().split(' ')[0];
          if (!found.some(e => e.name === own)) found.push(builtin(own, p.slice(n + 1)));   // (bind and its like: here alone)
        }
      } else if (/^[\w.-]+$/.test(name)) found.push(entry(name, body));
    }
  }
  for (const e of found) { const m = /[^\n\t -~\u00a1-\u00ff]/.exec(e.name + e.summary + e.text); if (m) throw new Error('mantext: ' + e.name + ': a character that isn\'t Latin-1: ' + m[0]); }
  return found.sort((a, b) => a.name < b.name ? -1 : 1);
}

// The file (a Buffer; its texts Latin-1), as above
function make() {
  const found = entries();
  const texts = Buffer.from(found.map(e => e.text + '\0').join(''), 'latin1'), { pairs, bytes } = pack(texts);
  if (!unpack(pairs, bytes).equals(texts)) throw new Error('mantext: the texts packed aren\'t what they were');
  const start = pairs.length + found.reduce((n, e) => n + e.name.length + e.summary.length + 9, 0) + 1;
  let at = 0;
  const index = found.map(e => {
    const l = e.name + ' ' + String(start + at).padStart(6, '0') + ' ' + e.summary;
    at = bytes.indexOf(0, at) + 1;
    return l;
  });
  return Buffer.concat([pairs, Buffer.from(index.join('\n') + '\n\n', 'latin1'), bytes]);
}

// The build's (../build.js): it into obj/gen of the tree at root
function generate(root) {
  const out = path.join(root, 'obj', 'gen', 'commands');
  fs.mkdirSync(path.dirname(out), { recursive: true });
  fs.writeFileSync(out, make());
  return out;
}

module.exports = { entries, make, generate };
if (require.main === module) {
  const out = generate(path.resolve(__dirname, '..'));
  console.log(out + ': ' + fs.statSync(out).size + ' bytes');
}
