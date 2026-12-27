// gridhost.js - the /grid tests' grid (docs/design/plans/GRID.md): hosts of 9P file servers in the emulator, in its own
// time, no network.  gridOf({ 'NAME:PORT': host }) gives dial(host, port, on), as sim/lib/gridfs.js wants one (tcpDial's
// kind), with dial.tick(now), which does what's due; dial.log, the messages' summaries; dial.calls, the dials made.
//
// A host: { tree: { '/path': text | Buffer | {} (a directory) | { ask: fn(text) -> its answer, most: (the bytes
// it takes, and no more: a write past them is short) } }, write: ['/dir', ...] (the
// directories a visitor may change), delay: seconds before each answer, slow: { '/path': seconds before each part of that file },
// lengths: { '/path': what its stat says } (not so), silent: true (it connects, and never
// answers), dead: true (it never connects), refused: true, hangup: 'Tread' (it's gone at the first such message),
// raw: fn(msg) -> bytes to answer with in place of its own (a hostile host's), msize }.  Or { reader: fn() -> answer(msg) }, a server that
// isn't this one's (sim/tools/gridhost.js's publish).  A name not there: no such host.
'use strict';
const N = require('../sim/lib/ninep.js');
const WHEN = () => Math.floor(new Date(2026, 9, 3, 15, 4, 5).getTime() / 1000);

function fileServer(h) {
  const tree = new Map(Object.entries(Object.assign({ '/': {} }, h.tree))), ids = new Map(), fids = new Map();
  const id = p => { if (!ids.has(p)) ids.set(p, ids.size + 1); return ids.get(p); };
  const isDir = v => v !== null && typeof v === 'object' && !Buffer.isBuffer(v) && !v.ask;
  const bytes = v => Buffer.isBuffer(v) ? v : Buffer.from(typeof v === 'string' ? v : '');
  const parent = p => p.slice(0, p.lastIndexOf('/')) || '/', join = (p, n) => (p === '/' ? '' : p) + '/' + n;
  const may = p => (h.write || []).some(w => p === w || p.startsWith(w + '/'));
  const qid = p => ({ type: isDir(tree.get(p)) ? N.QTDIR : 0, vers: 7, path: id(p) });
  const stat = p => { const v = tree.get(p), d = isDir(v); return { qid: qid(p), mode: ((d ? N.DMDIR | 0o111 : 0) | (may(p) || v.ask ? 0o666 : 0o444)) >>> 0,
    atime: WHEN(), mtime: WHEN(), length: (h.lengths || {})[p] || (d || v.ask ? 0 : bytes(v).length), name: p === '/' ? '/' : p.slice(p.lastIndexOf('/') + 1), uid: 'g', gid: 'g', muid: '' }; };
  const kids = p => [...tree.keys()].filter(k => k !== '/' && parent(k) === p);
  const fail = t => { throw new Error(t); };
  const f = n => fids.get(n) || fail('unknown fid');
  const remove = p => { if (!may(parent(p))) fail('Permission denied'); if (kids(p).length) fail('Directory not empty'); tree.delete(p); };
  const slow = m => m.type === 'Tread' && fids.has(m.fid) && (h.slow || {})[fids.get(m.fid).p] || 0;
  return Object.assign(m => {
    try {
      switch (m.type) {
        case 'Tversion': fids.clear(); return { type: 'Rversion', msize: Math.min(m.msize, h.msize || 8216), version: '9P2000' };
        case 'Tattach': fids.set(m.fid, { p: '/' }); return { type: 'Rattach', qid: qid('/') };
        case 'Twalk': {
          let p = f(m.fid).p; const qids = [];
          for (const n of m.names) { const q = join(p, n); if (!tree.has(q)) break; p = q; qids.push(qid(p)); }
          if (m.names.length && !qids.length) fail('No such file or directory');
          if (qids.length === m.names.length) fids.set(m.newfid, { p });
          return { type: 'Rwalk', qids };
        }
        case 'Topen': {
          const x = f(m.fid), v = tree.get(x.p), wr = (m.mode & 3) === 1 || (m.mode & 3) === 2 || m.mode & N.OTRUNC;
          if (isDir(v) && wr) fail('Is a directory');
          if (wr && !v.ask && !may(x.p)) fail('Permission denied');
          if (m.mode & N.OTRUNC && !v.ask) tree.set(x.p, '');
          x.mode = m.mode & 3; x.open = true; x.said = Buffer.alloc(0);
          return { type: 'Ropen', qid: qid(x.p), iounit: 0 };
        }
        case 'Tcreate': {
          const x = f(m.fid), p = join(x.p, m.name);
          if (!may(x.p)) fail('Permission denied');
          if (tree.has(p)) fail('File exists');
          tree.set(p, m.perm >>> 0 >= N.DMDIR ? {} : ''); Object.assign(x, { p, mode: m.mode & 3, open: true });
          return { type: 'Rcreate', qid: qid(p), iounit: 0 };
        }
        case 'Tread': {
          const x = f(m.fid), v = tree.get(x.p);
          if (!x.open || x.mode === 1) fail('not open for reading');
          if (isDir(v)) {
            if (!m.offset) x.left = kids(x.p).map(k => N.packStat(Object.assign(stat(k), h.names ? { name: h.names(stat(k).name) } : {})));
            const out = []; let n = 0;
            while (x.left.length && n + x.left[0].length <= m.count) { n += x.left[0].length; out.push(...x.left.shift()); }
            return { type: 'Rread', data: out };
          }
          if (v.ask && !x.answer) x.answer = Buffer.from(v.ask(x.said.toString()));
          return { type: 'Rread', data: (v.ask ? x.answer : bytes(v)).subarray(m.offset, m.offset + m.count) };
        }
        case 'Twrite': {
          const x = f(m.fid), v = tree.get(x.p);
          let d = Buffer.from(m.data);
          if (!x.open || !x.mode) fail('not open for writing');
          if (v.ask && v.most) d = d.subarray(0, Math.max(0, v.most - m.offset));
          const put = old => { const b = Buffer.alloc(Math.max(old.length, m.offset + d.length)); old.copy(b); d.copy(b, m.offset); return b; };
          if (v.ask) { x.said = put(x.answer ? Buffer.alloc(0) : x.said); x.answer = null; } else tree.set(x.p, put(bytes(v)));
          return { type: 'Rwrite', count: d.length };
        }
        case 'Tstat': return { type: 'Rstat', stat: stat(f(m.fid).p) };
        case 'Twstat': {
          const x = f(m.fid);
          if (!may(parent(x.p))) fail('Permission denied');
          if (m.stat.name) { const to = join(parent(x.p), m.stat.name); if (tree.has(to)) fail('File exists'); tree.set(to, tree.get(x.p)); tree.delete(x.p); x.p = to; }
          if (m.stat.length >= 0) tree.set(x.p, bytes(tree.get(x.p)).subarray(0, m.stat.length));
          return { type: 'Rwstat' };
        }
        case 'Tremove': { const x = f(m.fid); fids.delete(m.fid); remove(x.p); return { type: 'Rremove' }; }
        case 'Tclunk': f(m.fid); fids.delete(m.fid); return { type: 'Rclunk' };
        case 'Tflush': return { type: 'Rflush' };
      }
      fail('not a request');
    } catch (e) { return { type: 'Rerror', ename: e.message }; }
  }, { slow });
}

function gridOf(hosts) {
  let now = 0;
  const due = [], later = (s, fn) => due.push({ at: now + s, fn });
  const servers = new Map();
  const dial = (host, port, on) => {
    const h = hosts[host + ':' + port], name = host + ':' + port;
    let open = true;
    dial.calls.push(name);
    const end = code => { if (open) { open = false; on.close(code); } };
    if (!h) later(0, () => end('ENOTFOUND'));
    else if (h.refused) later(0, () => end('ECONNREFUSED'));
    else if (!h.dead) later(0, () => { if (open) on.open(); });
    const answer = h && (servers.get(h) || (servers.set(h, () => h.reader ? Object.assign(h.reader(), { slow: () => 0 }) : fileServer(h)), servers.get(h)))();
    let buf = Buffer.alloc(0);
    return {
      write(b) {
        buf = Buffer.concat([buf, Buffer.from(b)]);
        while (buf.length >= 4 && buf.length >= buf.readUInt32LE(0)) {
          const n = buf.readUInt32LE(0), m = N.unpack(Uint8Array.from(buf.subarray(0, n)));
          buf = buf.subarray(n);
          dial.log.push(name + ' ' + N.summary(m));
          if (h.silent) continue;
          if (h.hangup === m.type) { later(0, () => end('ECONNRESET')); continue; }
          later(h.delay || answer.slow(m), () => { if (open) on.data((h.raw && h.raw(m)) || N.pack(Object.assign({ tag: m.tag }, answer(m)))); });
        }
      },
      close() { open = false; dial.closed.push(name); },
    };
  };
  dial.calls = []; dial.log = []; dial.closed = [];
  dial.tick = t => { now = t; for (let i; (i = due.findIndex(d => d.at <= now)) >= 0;) due.splice(i, 1)[0].fn(); };
  return dial;
}

module.exports = { gridOf };
