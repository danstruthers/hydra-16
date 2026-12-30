// mklog.js - a Gold Digger key log made from a seed (the replay test's: golddigger.js): (count, action) byte pairs, as
// gd-record writes and gd-replay and gd-show read.  Actions: 0 none, 1 left, 2 right, 3 up, 4 down, 5 dig left,
// 6 dig right, 7 give up.  A run of 8 to 60 ticks each (a climb 40 to 120), mostly running and climbing, a dig now and then.
//   makeLog(seed, ticks) -> Buffer
'use strict';

function makeLog(seed, ticks) {
  let s = seed >>> 0;
  const rnd = n => { s = (Math.imul(s, 1103515245) + 12345) >>> 0; return (s >>> 16) % n; };
  const pick = () => { const r = rnd(100); return r < 30 ? 1 : r < 60 ? 2 : r < 75 ? 3 : r < 87 ? 4 : r < 92 ? 0 : r < 96 ? 5 : 6; };
  const out = [];
  for (let t = 0; t < ticks;) {
    const a = pick(), n = Math.min(a === 5 || a === 6 ? 24 : a === 3 || a === 4 ? 40 + rnd(80) : 8 + rnd(53), ticks - t);
    out.push(n, a); t += n;
  }
  return Buffer.from(out);
}

module.exports = { makeLog };
