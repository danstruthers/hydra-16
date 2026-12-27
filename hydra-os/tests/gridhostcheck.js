#!/usr/bin/env node
// gridhostcheck.js - sim/tools/gridhost.js held to what it says (docs/design/plans/BROWSE.md, step 2), with no emulator and no network: a folder
// of files made for it, its settings read, and a client's messages answered, a hostile client's too.
//
// check(folder) -> what's wrong, a line each (folder: made, and its files left for site(folder)'s settings: the gridhost test's);
// alone: node hydra-os/tests/gridhostcheck.js, in a folder of its own that's removed after
'use strict';
const fs = require('fs'), path = require('path');
const N = require('../sim/lib/ninep.js'), G = require('../sim/tools/gridhost.js');

const FILES = {
  'site/index.idml': '~h1{The club}~link(surf: pictures/.){Pictures}', 'site/pictures': 'hidden by a bind\n', 'site/.dot': 'no\n', 'site/.dots/x': 'no\n', 'site/deep/own.txt': 'own\n',
  'site/docs/a.txt': 'a\n', 'site/docs/B.txt': 'b\n', 'site/docs/a document whose name is long.txt': 'long\n', 'site/docs/secret/key.txt': 'key\n', 'site/docs/secret/open/pub.txt': 'pub\n', 'site/docs/secret/open/not.txt': 'not\n', 'site/docs/draft/': '',
  'photos/flag.bmx': 'BMX', 'photos/.thumbs': 'no\n', 'it\'s # here/h.txt': 'here\n', 'rules.txt': 'rules\n', 'in/x.txt': 'x\n', 'in/keep.txt': 'keep\n', 'in/hid.txt': 'hid\n', 'in/d/priv/p': 'p\n', 'in/d/q': 'q\n',
  'out/secret.txt': 'out\n', 'big.txt': 'x'.repeat(20000) };
const SITE = ['# what this PC shows', '', 'bind site /            # its index.idml is the front page', 'bind photos/  /pictures', "\tbind 'it''s # here'\t/deep/down/here//", 'bind rules.txt /rules.txt', 'bind big.txt /big.txt',
  'bind in /in', 'allow anyone write /in', 'allow anyone read /in/keep.txt', "allow anyone nothing '/in/hid.txt'", 'allow anyone nothing /in/D/priv', 'allow anyone nothing /docs/secret', 'allow anyone read /docs/secret/open',
  'allow anyone nothing /docs/SECRET/open/not.txt', 'allow anyone write /docs/draft', 'allow anyone write /rules.txt', 'allow anyone nothing /nowhere'].join('\r\n');
const WHEN = new Date(2026, 9, 3, 15, 4, 5);

function make(folder) {
  fs.rmSync(folder, { recursive: true, force: true });
  for (const [n, text] of Object.entries(FILES)) {
    const f = path.join(folder, n);
    fs.mkdirSync(n.endsWith('/') ? f : path.dirname(f), { recursive: true });
    if (!n.endsWith('/')) { fs.writeFileSync(f, text); fs.utimesSync(f, WHEN, WHEN); }
  }
  fs.writeFileSync(path.join(folder, 'site/settings.txt'), SITE);
  for (const n of ['site/docs/draft', 'site/docs/secret/open', 'site/docs/secret', 'site/docs', 'site/deep', 'in/d/priv', 'in/d', 'in', 'photos']) fs.utimesSync(path.join(folder, n), WHEN, WHEN);
  // (A link and a junction out: a link needs a right of Windows's that this may not have)
  fs.symlinkSync(path.join(folder, 'out'), path.join(folder, 'site/junction'), 'junction');
  try { fs.symlinkSync(path.join(folder, 'out/secret.txt'), path.join(folder, 'site/link.txt'), 'file'); } catch (e) {}
}
const site = (folder, text = SITE) => G.settings(text, folder, path.join(folder, 'site/settings.txt'));

// A client: ask(message) -> its answer; and what's done with several
function client(pub) {
  let got = [], fid = 100;
  const con = G.connection(pub, b => got.push(N.unpack(b)));
  const c = {
    con,
    raw(b) { got = []; const ok = con.data(b); return ok ? got : null; },
    ask(m) { const r = c.raw(N.pack(Object.assign({ tag: 1 }, m))); return r[0]; },
    say(m) { const r = c.ask(m); return r.type === 'Rerror' ? r.ename : r.type; },
    walk(p, fresh) { const names = p.split('/').filter(n => n), newfid = fresh || ++fid, r = c.ask({ type: 'Twalk', fid: 0, newfid, names }); return r.type === 'Rwalk' && r.qids.length === names.length ? newfid : null; },
    // Something done at p with a fid of its own: its answer's type, or its error
    at(p, m) { const f = c.walk(p); if (!f) return 'No such file or directory'; const r = c.say(Object.assign({ fid: f }, m)); if (m.type !== 'Tremove') c.ask({ type: 'Tclunk', fid: f }); return r; },
    read(p) {
      const f = c.walk(p); if (!f) return null;
      const o = c.ask({ type: 'Topen', fid: f, mode: N.OREAD }); if (o.type !== 'Ropen') return o.ename;
      let out = Buffer.alloc(0);
      for (;;) { const r = c.ask({ type: 'Tread', fid: f, offset: out.length, count: 8000 }); if (r.type !== 'Rread') return r.ename; if (!r.data.length) break; out = Buffer.concat([out, r.data]); }
      c.ask({ type: 'Tclunk', fid: f });
      return o.qid.type & N.QTDIR ? N.unpackDir(Uint8Array.from(out)) : out.toString();
    },
    list(p) { const l = c.read(p); return Array.isArray(l) ? l.map(s => s.name + (s.mode >>> 0 & N.DMDIR ? '/' : '')).join(' ') : l; },
    stat(p) { const f = c.walk(p); if (!f) return null; const r = c.ask({ type: 'Tstat', fid: f }); c.ask({ type: 'Tclunk', fid: f }); return r.stat; },
  };
  c.hello = () => [c.say({ type: 'Tversion', tag: N.NOTAG, msize: 8192, version: '9P2000' }), c.say({ type: 'Tattach', fid: 0, afid: N.NOFID, uname: 'root', aname: '' })].join(' ');
  return c;
}

function check(folder) {
  const f = [], is = (what, got, want) => { if (JSON.stringify(got) !== JSON.stringify(want)) f.push(what + ': ' + JSON.stringify(got) + ', not ' + JSON.stringify(want)); };
  const NONE = 'No such file or directory', NO = 'Permission denied', BAD = 'Invalid argument';
  make(folder);
  const file = n => path.join(folder, n), there = n => fs.existsSync(file(n));

  // ---- Settings: what's a mistake, on which line
  const wrong = (text, line, why) => { try { site(folder, text); f.push(JSON.stringify(text) + ': taken'); } catch (e) { is(JSON.stringify(text), [e.line, e.why], [line, why]); } };
  wrong('share site /', 1, 'it starts with bind, allow or listen'); wrong('# one\n\nbind site', 3, "it's bind new old"); wrong('bind site / now', 1, "it's bind new old");
  wrong('bind nosuch /', 1, 'nosuch: not found'); wrong("bind '' /", 1, ': not found'); wrong('bind site pub', 1, 'a path here starts with a /');
  wrong('bind site /a\nbind in /b\nbind photos /a/', 3, 'that path has a line already'); wrong('bind rules.txt /', 1, 'rules.txt: not a folder');
  wrong('bind site /a\nbind rules.txt /b\nbind in /b/c', 3, '/b is a file'); wrong('bind in /b/c\nbind rules.txt /b', 2, '/b is a file');
  wrong('bind site /a/../b', 1, 'no names that start with a dot'); wrong('bind site /nul', 1, "nul: a file can't have that name"); wrong('bind site /a:b', 1, "a:b: a file can't have that name");
  wrong("bind 'site /", 1, "a quote isn't closed"); wrong('bind site /\nallow anyone read', 2, "it's allow anyone read, write or nothing, path"); wrong('allow anyone toString /', 1, "it's allow anyone read, write or nothing, path");
  wrong('allow ann read /private', 1, "it's anyone: there's no way yet to know who's asking"); wrong('allow anyone read /a\nallow anyone write /a', 2, 'that path has a line already');
  wrong('bind site /\nlisten', 2, "it's listen host, or host:port"); wrong('listen a\nlisten b', 2, "there's a listen line already"); wrong('listen localhost:99999', 1, "localhost:99999: it isn't a host, or host:port");
  wrong('bind site /\x01', 1, 'a control character'); wrong('# nothing\n', 0, 'nothing is bound in it');
  const at = text => { const l = site(folder, 'bind site /\n' + text).listen; return l.host + ' ' + l.port; };
  is('no listen', at(''), 'localhost 4743'); is('listen', at('listen 0.0.0.0 # all'), '0.0.0.0 4743'); is('a port', at('listen mars.lan:4800'), 'mars.lan 4800'); is('IPv6', at('listen [::1]:99'), '::1 99');

  const pub = G.publish(site(folder)), c = client(pub);
  is('a message before the version', c.say({ type: 'Tattach', fid: 0, afid: N.NOFID, uname: '', aname: '' }), 'no version yet');
  is('hello', c.hello(), 'Rversion Rattach');

  // ---- What's listed, folders first: no dots, no links, not the settings, nothing hidden
  is('/', c.list('/'), 'deep/ docs/ in/ pictures/ big.txt index.idml rules.txt'); is('/pictures', c.list('/pictures'), 'flag.bmx'); is('/deep', c.list('/deep'), 'down/ own.txt'); is('/deep/down', c.list('/deep/down'), 'here/');
  is('/deep/down/here', c.list('/deep/down/here'), 'h.txt'); is('/docs', c.list('/docs'), 'draft/ secret/ a document whose name is long.txt a.txt B.txt'); is('/docs/secret', c.list('/docs/secret'), 'open/');
  is('/docs/secret/open', c.list('/docs/secret/open'), 'pub.txt'); is('/in', c.list('/in'), 'd/ keep.txt x.txt'); is('/in/d', c.list('/in/d'), 'q');
  is('texts', ['/rules.txt', '/deep/own.txt', '/deep/down/here/h.txt', '/docs/secret/open/pub.txt', '/pictures/../docs/./a.txt', '/../../docs/a.txt'].map(c.read), ['rules\n', 'own\n', 'here\n', 'pub\n', 'a\n', 'a\n']);
  is('a big file', c.read('/big.txt').length, 20000);
  is('its size, its time, no one\'s name', (s => [s.length, s.mtime, s.uid, s.gid, s.muid])(c.stat('/docs/a.txt')), [2, WHEN.getTime() / 1000, 'host', 'host', '']);
  is('the root', c.stat('/').name, '/'); is('one file, one qid', c.stat('/docs/a.txt').qid.path === c.stat('/docs/a.txt').qid.path && c.stat('/docs/a.txt').qid.path !== c.stat('/docs/B.txt').qid.path, true);

  // ---- What isn't there: Windows's other names for what's there, too
  for (const p of ['/.dot', '/.dots', '/.dots/x', '/junction', '/junction/secret.txt', '/link.txt', '/settings.txt', '/out', '/nowhere', '/nosuch', '/docs/secret/key.txt', '/docs/secret/nosuch', '/docs/secret/open/not.txt', '/in/hid.txt', '/in/d/priv', '/in/d/priv/p',
    '/pictures/.thumbs', '/Docs', '/docs/A.TXT', '/docs/Secret', '/docs/SECRET/key.txt', '/docs/a.txt.', '/docs/a.txt ', '/docs/a.txt::$DATA', '/docs/a.txt:x', '/docs/ADOCUM~1.TXT', '/docs/SECRET~1', '/in/HID.TXT', '/nul', '/docs/con', '/aux.txt', '/COM1',
    '/docs/a.txt/x', '/rules.txt/x']) is(p, c.walk(p), null);
  for (const n of ['../out', '..\\out', 'docs/a.txt', 'docs\\a.txt', 'C:', 'C:\\', '\\\\localhost\\c$', '', 'a\0b', '/']) is('a walk to ' + JSON.stringify(n), c.say({ type: 'Twalk', fid: 0, newfid: 5, names: [n] }), NONE);
  is('a walk that stops', c.ask({ type: 'Twalk', fid: 0, newfid: 5, names: ['docs', '../../out'] }).qids.length, 1); is('and its fid not made', c.say({ type: 'Tstat', fid: 5 }), 'unknown fid');
  for (const [aname, want] of [['docs', 'Rattach'], ['/docs/../../../in/x.txt', 'Rattach'], ['docs/secret/key.txt', NONE], ['../out', NONE], ['.dots', NONE], ['C:/Windows', NONE], ['docs\\a.txt', NONE]]) {
    is('an attach at ' + aname, c.say({ type: 'Tattach', fid: 6, afid: N.NOFID, uname: 'dan', aname }), want); c.ask({ type: 'Tclunk', fid: 6 });
  }

  // ---- What's only to be read
  const mode = p => (c.stat(p).mode & 0o777).toString(8), open = m => ({ type: 'Topen', mode: m }), want = (m = {}) => ({ type: 'Twstat', stat: Object.assign(N.dontTouch(), m) }), create = (name, perm = 0o644, m = N.OWRITE) => ({ type: 'Tcreate', name, perm, mode: m });
  const DIR = (N.DMDIR | 0o777) >>> 0;
  is('modes', ['/', '/docs/a.txt', '/in', '/in/x.txt', '/in/keep.txt', '/deep/down', '/rules.txt'].map(mode), ['555', '444', '777', '666', '444', '555', '666']);
  for (const p of ['/index.idml', '/in/keep.txt', '/pictures/flag.bmx']) {
    for (const m of [N.OWRITE, N.ORDWR, N.OREAD | N.OTRUNC, N.OREAD | N.ORCLOSE]) is(p + ' opened, mode ' + m, c.at(p, open(m)), NO);
    is(p + ' removed', c.at(p, { type: 'Tremove' }), NO);
    for (const m of [{ name: 'new' }, { length: 0 }, { mtime: 5 }, { mode: 0o666 }]) is(p + ' changed: ' + JSON.stringify(m), c.at(p, want(m)), NO);
  }
  for (const [d, n] of [['/', 'new'], ['/', 'pictures'], ['/docs', 'new'], ['/docs/secret', 'key.txt'], ['/deep/down', 'new'], ['/in', 'hid.txt'], ['/in', 'HID.txt'], ['/in', 'Keep.txt'], ['/in', '.new'], ['/in/d', 'priv']]) {
    is(n + ' made in ' + d, c.at(d, create(n)), NO); is(n + ', a folder, made in ' + d, c.at(d, create(n, DIR, N.OREAD)), NO);
  }
  for (const n of ['../made', '..\\made', 'a:b', '..', '.', '', 'a\0b', 'a\nb', 'nul', 'com1.txt', 'a.', 'a ', '.\\made', '...', '.a:b']) { is(JSON.stringify(n) + ' made', c.at('/in', create(n)), BAD); is('renamed ' + JSON.stringify(n), c.at('/in/x.txt', want({ name: n })), n ? BAD : 'Rwstat'); }

  // ---- What's to be written: what's bound, or on the way to it or to something hidden, stays where it is
  for (const p of ['/', '/in', '/deep', '/deep/down', '/deep/down/here', '/pictures', '/rules.txt', '/docs/draft', '/in/d', '/docs/secret']) { is(p + ' removed', c.at(p, { type: 'Tremove' }), NO); is(p + ' renamed', c.at(p, want({ name: 'new' })), NO); }
  for (const n of ['hid.txt', 'keep.txt', '.new', 'HID.txt']) is('x.txt renamed ' + n, c.at('/in/x.txt', want({ name: n })), NO);
  const w = c.walk('/in');
  is('made', c.say(Object.assign({ fid: w }, create('made.txt', 0o644, N.ORDWR))), 'Rcreate'); is('written', c.ask({ type: 'Twrite', fid: w, offset: 0, data: Buffer.from('made\n') }).count, 5);
  is('read back', Buffer.from(c.ask({ type: 'Tread', fid: w, offset: 1, count: 100 }).data).toString(), 'ade\n'); is('clunked', c.say({ type: 'Tclunk', fid: w }), 'Rclunk');
  is('on the disk', fs.readFileSync(file('in/made.txt'), 'utf8'), 'made\n'); is('made again', c.at('/in', create('made.txt')), 'File exists'); is('in other letters', c.at('/in', create('x.txt')), 'File exists');
  is('renamed', c.at('/in/made.txt', want({ name: 'made2.txt', length: 2 })), 'Rwstat'); is('and cut', c.read('/in/made2.txt'), 'ma'); is('over another', c.at('/in/made2.txt', want({ name: 'x.txt' })), 'File exists'); is('x.txt as it was', c.read('/in/x.txt'), 'x\n');
  is('its letters\' case', c.at('/in/made2.txt', want({ name: 'MADE2.txt' })), 'Rwstat'); is('the time', [c.at('/in/MADE2.txt', want({ mtime: 1000000000 })), c.stat('/in/MADE2.txt').mtime], ['Rwstat', 1000000000]); is('a mode', c.at('/in/x.txt', want({ mode: 0o444 })), NO);
  is('a folder', c.at('/in', create('dir', DIR, N.OREAD)), 'Rcreate'); is('something in it', c.at('/in/dir', create('gone', 0o644, N.OWRITE)), 'Rcreate'); is('not empty', c.at('/in/dir', { type: 'Tremove' }), 'Directory not empty');
  is('removed', [c.at('/in/dir/gone', { type: 'Tremove' }), c.at('/in/dir', { type: 'Tremove' }), c.at('/in/MADE2.txt', { type: 'Tremove' })], ['Rremove', 'Rremove', 'Rremove']);
  is('one gone as it\'s closed', [c.at('/in', create('tmp', 0o644, N.OWRITE | N.ORCLOSE)), there('in/tmp')], ['Rcreate', false]); is('/in after it', c.list('/in'), 'd/ keep.txt x.txt');
  is('the file bound, written', c.at('/rules.txt', open(N.OWRITE | N.OTRUNC)), 'Ropen'); is('and empty', c.read('/rules.txt'), ''); is('a folder written', c.at('/in', open(N.OWRITE)), 'Is a directory');

  // ---- As it is at that moment; and what a file that isn't there says of where it was
  fs.writeFileSync(file('site/docs/new.txt'), 'new\n'); is('a file since', c.read('/docs/new.txt'), 'new\n'); const o = c.walk('/docs/new.txt'); fs.unlinkSync(file('site/docs/new.txt')); is('gone', c.say({ type: 'Topen', fid: o, mode: N.OREAD }), NONE);
  fs.renameSync(file('photos'), file('photos2')); is('a bind\'s place gone', [c.walk('/pictures'), c.list('/')], [null, 'deep/ docs/ in/ big.txt index.idml rules.txt']); fs.renameSync(file('photos2'), file('photos'));

  // ---- Messages no client of ours sends
  const d = c.walk('/docs'); c.ask({ type: 'Topen', fid: d, mode: N.OREAD });
  is('a folder read from its middle', c.say({ type: 'Tread', fid: d, offset: 7, count: 8000 }), BAD); is('with no room', c.say({ type: 'Tread', fid: d, offset: 0, count: 10 }), BAD); is('a walk from an open fid', c.say({ type: 'Twalk', fid: d, newfid: 7, names: [] }), 'fid already open');
  is('a fid in use', c.say({ type: 'Twalk', fid: 0, newfid: d, names: [] }), 'fid already in use'); is('17 names', c.say({ type: 'Twalk', fid: 0, newfid: 7, names: Array(17).fill('..') }), 'too many names in a walk'); is('Tauth', c.say({ type: 'Tauth', afid: 9, uname: 'ann', aname: '' }), 'authentication not required');
  is('an answer sent as a request', c.say({ type: 'Rclunk' }), 'not a request'); is('Tflush', c.say({ type: 'Tflush', oldtag: 3 }), 'Rflush');
  const cut = N.pack({ type: 'Twalk', tag: 9, fid: 0, newfid: 7, names: ['docs'] }); cut[15] = 40; is('a count past the end', c.raw(cut).map(r => [r.type, r.tag, r.ename]), [['Rerror', 9, BAD]]);
  const x = c.walk('/in/x.txt'); c.ask({ type: 'Topen', fid: x, mode: N.ORDWR }); is('writes and reads past any end', [2 ** 60, -1, 2 ** 40].flatMap(offset => [c.say({ type: 'Twrite', fid: x, offset, data: [1] }), c.say({ type: 'Tread', fid: x, offset, count: 9 })]), [BAD, BAD, BAD, BAD, 'File too large', 'Rread']); is('and the file', fs.readFileSync(file('in/x.txt'), 'utf8'), 'x\n'); is('two at once', c.raw(Buffer.concat([1, 2].map(tag => N.pack({ type: 'Tstat', tag, fid: x })))).map(r => r.tag), [1, 2]);
  let n = 0; while (n < 300 && c.walk('/docs/a.txt')) n++; is('fids without end', n < 256 && n > 200, true);
  is('not 9P', client(pub).raw(Buffer.from('GET / HTTP/1.0\r\n\r\n')), null); is('too big', client(pub).raw(Buffer.from([0, 0, 1, 0, 100])), null);
  const two = client(pub); is('another reader', [two.hello(), two.read('/docs/a.txt')], ['Rversion Rattach', 'a\n']); c.con.end(); two.con.end();

  // ---- Binds with none at the top; a line in one case, the folder in another; two lines that are one folder's in Windows
  const t = client(G.publish(site(folder, 'bind site /x/y/a\nbind rules.txt /x/rules.txt\nbind in /z\nallow anyone write /\nallow anyone nothing /x/y/A/DOCS\nallow anyone nothing /z/D\nallow anyone write /z/d')));
  is('a tree of folders alone', [t.hello(), t.list('/'), t.list('/x'), t.list('/x/y'), t.list('/x/y/a'), t.list('/z')], ['Rversion Rattach', 'x/ z/', 'y/ rules.txt', 'a/', 'deep/ index.idml pictures', 'hid.txt keep.txt x.txt']);
  is('nothing made in them', [t.at('/', create('new')), t.at('/x/y', create('a')), t.at('/x', { type: 'Tremove' }), (t.stat('/x/y').mode & 0o777).toString(8)], [NO, NO, NO, '555']); t.con.end();
  is('out as it was', [fs.readdirSync(folder).sort().join(' '), fs.readdirSync(file('out')).join(' ')], ["big.txt in it's # here out photos rules.txt site", 'secret.txt']);
  return f;
}

module.exports = { check, make, site, SITE };
if (require.main === module) {
  const folder = path.join(__dirname, '..', 'obj', 'gridhost-' + process.pid), f = check(folder);
  fs.rmSync(folder, { recursive: true, force: true });
  console.log(f.length ? f.join('\n') : 'gridhost: all as it says');
  process.exitCode = f.length ? 1 : 0;
}
