#!/usr/bin/env node
// host.js - a host of the grid on the PC, for the tour's pages that need one (host.idml): this folder, served by 9P, as danlang's
// demonstration site is, with nothing to install.
//
// Usage: node hydra-os/sdk/idml/host.js [PORT] [--log]      till Ctrl-C.  PORT: 4743, the grid's.  This PC alone can reach it
// Then, at the Hydra (hydrapc.js, or run.js -i --grid): textsurf localhost      or surf localhost, on the Vera X's screen
//
// The folder is read each time, so a page that's been changed is fetched anew by r.  Nobody can write in it, but for:
//   notes/           files a page makes, changes and deletes: they're in memory, and gone when this ends
// These answer what's sent to them (a form's hash, in hylang's notation, or any text):
//   echo             what it was sent, as a text        hello.idml     a page that greets who it was sent
//   quiz.idml        a conversation: three questions, a page each.  The host keeps nothing: what's been said so far goes to and
//                    fro in a hidden input               slow.idml      a page that takes five seconds
//
// dial(host, port, on), for the emulator's /grid in a test: this host as localhost, with no network (sim/lib/gridfs.js)
'use strict';
const fs = require('fs'), path = require('path');
const N = require('../../sim/lib/ninep.js');
const ROOT = __dirname, PORT = 4743, SLOW = 5;

// What a form sent: (hash {:who "Ann"} {:big T}) as { who: 'Ann', big: 'T' }
function form(text) {
  const out = {};
  for (const m of text.matchAll(/\{:([^\s"{}]+) (?:"((?:[^"\\]|\\.)*)"|([^\s"{}]+))\}/g)) out[m[1]] = m[2] === undefined ? m[3] : m[2].replace(/\\(.)/g, '$1');
  return out;
}
const esc = s => String(s).replace(/[~{}]/g, '~$&'), attr = s => '"' + String(s).replace(/["\\]/g, '\\$&') + '"';
const page = (title, body) => `~idml{~metadata{~title{${title}}~looks(surf: tour.idml)}~document{~h1{${title}}\n${body}\n\n~link(surf: host.idml){Back to the host's page}}}`;

const QUIZ = [['How many tasks can the Hydra have?', '16'], ['How many bits has its processor?', '8'], ['What does a page start with? (one character)', '~']];
function quiz(text) {
  const f = form(text), said = f.so ? f.so.split('|') : [];
  if ('a' in f) said.push(f.a.replace(/\|/g, '/').trim());
  if (said.length < QUIZ.length) {
    return page('A quiz', `~p{Question ${said.length + 1} of ${QUIZ.length}}\n~form(surf: quiz.idml){~input(type: hidden, name: so, value: ${attr(said.join('|'))}){}` +
      `~input(name: a){${esc(QUIZ[said.length][0])}}~input(type: button, action: submit){Answer}}`);
  }
  const right = said.filter((a, i) => a === QUIZ[i][1]).length;
  return page('A quiz', `~table{~row{~head{Question}~head{You said}~head{It is}}${QUIZ.map(([q, a], i) => `~row{~cell{${esc(q)}}~cell{${esc(said[i])}}~cell{${esc(a)}}}`).join('')}}\n` +
    `~p{You had ${right} of ${QUIZ.length} right.}\nThis host has kept nothing. Your answers went to and fro in a hidden input: press ~b{b}, answer otherwise, and see.`);
}
const ANSWERS = {
  '/echo': text => text,
  '/hello.idml': text => { const f = form(text); return page('Hello', `Hello, ~b{${esc(f.who || 'whoever you are')}}${f.shout ? '!!!' : '.'}\n\nThis is what came: ~pre{${esc(text)}}`); },
  '/quiz.idml': quiz,
  '/slow.idml': () => page('Slow', `This page took ${SLOW} seconds. You could have stopped it by ~b{Ctrl-C}.`),
};

// ---- The files: this folder's, the notes, and what answers
const notes = new Map([['/notes/first.txt', { data: Buffer.from('I was here first.\n'), time: Date.now() }]]);
const join = (p, n) => (p === '/' ? '' : p) + '/' + n, up = p => p.slice(0, p.lastIndexOf('/')) || '/';
const isNote = p => p.startsWith('/notes/'), has = (o, k) => Object.prototype.hasOwnProperty.call(o, k);
const disk = p => path.join(ROOT, ...p.split('/'));
const nameOk = n => n && n !== '.' && n !== '..' && !/[\/\\:]/.test(n);
function look(p) {                                             // { dir, size, time }, or null
  if (p === '/notes') return { dir: true, size: 0, time: Date.now() };
  if (isNote(p)) { const n = notes.get(p); return n ? { dir: false, size: n.data.length, time: n.time } : null; }
  if (has(ANSWERS, p)) return { dir: false, size: 0, time: Date.now() };
  try { const s = fs.lstatSync(disk(p)); return s.isDirectory() || s.isFile() ? { dir: s.isDirectory(), size: s.size, time: s.mtimeMs } : null; } catch (e) { return null; }
}
const names = p => p === '/notes' ? [...notes.keys()].map(k => k.slice(7)).sort()
  : [...new Set(fs.readdirSync(disk(p)).concat(p === '/' ? ['notes', ...Object.keys(ANSWERS).map(k => k.slice(1))] : []))].sort();
const ids = new Map(), id = p => { if (!ids.has(p)) ids.set(p, ids.size + 1); return ids.get(p); };
const qid = (p, s) => ({ type: s.dir ? N.QTDIR : 0, vers: 1, path: id(p) });
function stat(p) {
  const s = look(p) || { dir: false, size: 0, time: 0 }, t = Math.floor(s.time / 1000), may = p === '/notes' || isNote(p) || has(ANSWERS, p);
  return { qid: qid(p, s), mode: ((s.dir ? N.DMDIR | 0o111 : 0) | (may ? 0o666 : 0o444)) >>> 0, atime: t, mtime: t, length: s.dir ? 0 : s.size,
    name: p === '/' ? '/' : p.slice(p.lastIndexOf('/') + 1), uid: 'tour', gid: 'tour', muid: '' };
}

// One reader's: a message, and its answer
function server() {
  const fids = new Map(), fail = t => { throw new Error(t); }, f = n => fids.get(n) || fail('unknown fid');
  return m => {
    try {
      switch (m.type) {
        case 'Tversion': fids.clear(); return { type: 'Rversion', msize: Math.min(m.msize, 8216), version: '9P2000' };
        case 'Tauth': return fail('no authentication required');
        case 'Tattach': fids.set(m.fid, { p: '/' }); return { type: 'Rattach', qid: qid('/', { dir: true }) };
        case 'Twalk': {
          let p = f(m.fid).p; const qids = [];
          for (const n of m.names) {
            const q = n === '..' ? up(p) : nameOk(n) ? join(p, n) : null, s = q && look(q);
            if (!s) break;
            p = q; qids.push(qid(p, s));
          }
          if (m.names.length && !qids.length) fail('No such file or directory');
          if (qids.length === m.names.length) fids.set(m.newfid, { p });
          return { type: 'Rwalk', qids };
        }
        case 'Topen': {
          const x = f(m.fid), s = look(x.p) || fail('No such file or directory'), writes = (m.mode & 3) === N.OWRITE || (m.mode & 3) === N.ORDWR || m.mode & N.OTRUNC;
          if (writes && s.dir) fail('Is a directory');
          if (writes && !isNote(x.p) && !has(ANSWERS, x.p)) fail('Permission denied');
          if (m.mode & N.OTRUNC && isNote(x.p)) notes.get(x.p).data = Buffer.alloc(0);
          Object.assign(x, { open: true, mode: m.mode & 3, dir: s.dir, said: Buffer.alloc(0), answer: null });
          return { type: 'Ropen', qid: qid(x.p, s), iounit: 0 };
        }
        case 'Tcreate': {
          const x = f(m.fid), p = join(x.p, m.name);
          if (x.p !== '/notes' || !nameOk(m.name) || m.perm >>> 0 >= N.DMDIR) fail('Permission denied');
          if (look(p)) fail('File exists');
          if (notes.size >= 100) fail('No space left');
          notes.set(p, { data: Buffer.alloc(0), time: Date.now() });
          Object.assign(x, { p, open: true, mode: m.mode & 3, dir: false });
          return { type: 'Rcreate', qid: qid(p, look(p)), iounit: 0 };
        }
        case 'Tread': {
          const x = f(m.fid);
          if (!x.open || x.mode === N.OWRITE) fail('not open for reading');
          if (x.dir) {
            if (!m.offset) x.left = names(x.p).map(n => join(x.p, n)).filter(look).map(p => N.packStat(stat(p)));
            const out = [];
            while (x.left.length && out.length + x.left[0].length <= m.count) out.push(...x.left.shift());
            return { type: 'Rread', data: out };
          }
          if (has(ANSWERS, x.p)) { if (!x.answer) x.answer = Buffer.from(ANSWERS[x.p](x.said.toString())); return { type: 'Rread', data: x.answer.subarray(m.offset, m.offset + m.count) }; }
          const b = isNote(x.p) ? (notes.get(x.p) || fail('No such file or directory')).data : fs.readFileSync(disk(x.p));
          return { type: 'Rread', data: b.subarray(m.offset, m.offset + m.count) };
        }
        case 'Twrite': {
          const x = f(m.fid), d = Buffer.from(m.data);
          if (!x.open || x.mode === N.OREAD) fail('not open for writing');
          if (m.offset + d.length > 65536) fail('No space left');
          const put = old => { const b = Buffer.alloc(Math.max(old.length, m.offset + d.length)); old.copy(b); d.copy(b, m.offset); return b; };
          if (has(ANSWERS, x.p)) { x.said = put(x.answer ? Buffer.alloc(0) : x.said); x.answer = null; }
          else { const n = notes.get(x.p) || fail('No such file or directory'); n.data = put(n.data); n.time = Date.now(); }
          return { type: 'Rwrite', count: d.length };
        }
        case 'Tstat': return { type: 'Rstat', stat: stat(f(m.fid).p) };
        case 'Twstat': {                                       // (Only its length: a file emptied, to be written again)
          const x = f(m.fid);
          if (!isNote(x.p) || m.stat.name && m.stat.name !== x.p.slice(7)) fail('Permission denied');
          if (m.stat.length >= 0) notes.get(x.p).data = notes.get(x.p).data.subarray(0, m.stat.length);
          return { type: 'Rwstat' };
        }
        case 'Tremove': { const x = f(m.fid); fids.delete(m.fid); if (!isNote(x.p)) fail('Permission denied'); notes.delete(x.p); return { type: 'Rremove' }; }
        case 'Tclunk': f(m.fid); fids.delete(m.fid); return { type: 'Rclunk' };
        case 'Tflush': return { type: 'Rflush' };
      }
      return fail('not a request');
    } catch (e) { return { type: 'Rerror', ename: e.code ? 'No such file or directory' : e.message }; }
  };
}

// A connection: feed(bytes) answers each message that's all there by send(bytes, seconds: how long to wait first)
function connection(send, log) {
  const answer = server(), slow = new Set();
  let buf = Buffer.alloc(0);
  return bytes => {
    buf = Buffer.concat([buf, Buffer.from(bytes)]);
    while (buf.length >= 4 && buf.length >= buf.readUInt32LE(0)) {
      const n = buf.readUInt32LE(0);
      if (n < 7 || n > 65536) return false;
      const m = N.unpack(Uint8Array.from(buf.subarray(0, n)));
      buf = buf.subarray(n);
      if (log) log(N.summary(m));
      if (m.type === 'Twalk' && m.names[m.names.length - 1] === 'slow.idml') slow.add(m.newfid);
      const late = m.type === 'Tread' && !m.offset && slow.has(m.fid);
      if (m.type === 'Tclunk') slow.delete(m.fid);
      send(N.pack(Object.assign({ tag: m.tag }, answer(m))), late ? SLOW : 0);
    }
    return true;
  };
}

function gridDial() {
  let now = 0; const due = [];
  const later = (s, fn) => due.push({ at: now + s, fn });
  const dial = (host, port, on) => {
    let open = true;
    const here = host === 'localhost' && port === PORT, feed = connection((b, s) => later(s, () => { if (open) on.data(b); }));
    later(0, () => { if (here) on.open(); else { open = false; on.close('ENOTFOUND'); } });
    return { write: b => { feed(b); }, close: () => { open = false; } };
  };
  dial.tick = t => { now = t; for (let i; (i = due.findIndex(d => d.at <= now)) >= 0;) due.splice(i, 1)[0].fn(); };
  return dial;
}

function main(argv) {
  const port = +(argv.find(a => /^\d+$/.test(a)) || PORT), log = argv.includes('--log') ? t => console.log(t) : null;
  const s = require('net').createServer(c => {
    c.setNoDelay(true);
    c.on('error', () => {});
    const feed = connection((b, t) => t ? setTimeout(() => c.writable && c.write(Buffer.from(b)), t * 1000) : c.write(Buffer.from(b)), log);
    c.on('data', d => { let ok = false; try { ok = feed(d); } catch (e) { if (log) log(e.message); } if (!ok) c.destroy(); });
  });
  s.on('error', e => { console.error(e.code === 'EADDRINUSE' ? `Port ${port} is in use: is another host running?` : e.message); process.exit(1); });
  s.listen(port, 'localhost', () => console.log(`The tour is at grid!localhost${port === PORT ? '' : ':' + port}/   (Ctrl-C ends it)\nAt the Hydra: textsurf localhost${port === PORT ? '' : ':' + port}`));
}
module.exports = { gridDial, form, quiz };
if (require.main === module) main(process.argv.slice(2));
