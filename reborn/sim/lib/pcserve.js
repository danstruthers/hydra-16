// pcserve.js - the PC tool's file servers together, for the Hydra's requests on the serial line: /pc's (tools/pcfs.js,
// which answers at once) and /grid's (gridfs.js, whose hosts may take their time).  The PC tool (tools/hydrapc.js) and
// the emulator's (pchost.js) both use it.  No Node.js in it.
//
// Both are the device #P: /grid is mounted with the spec grid (mount '#P' /grid grid), which every request with a name
// carries (its block's RQ_SPEC); after that the fid says whose it is (/grid's are FID_MIN on).
//
// The line has one request out at a time, and the Hydra asks again after 2 seconds, so a request of /grid's that isn't
// done in HOLD seconds is answered E_AGAIN: the line's free for another program's request, and the Hydra's driver has
// the program ask again (a program that doesn't wait, O_NONBLOCK, is told "not yet").  What was asked goes on
// meanwhile, and the same request asked again (its block, but the fields that say when) gets its answer.  If /pc is in
// use too, or another of /grid's waits, HOLD_BUSY: a slow host doesn't hold them up.  An answer no one has asked for
// in STALE seconds is thrown away (Ctrl-C), and the file it opened closed.
//
// createPcServer({ fsrv, grid, now, send }) (either server null: none; now: seconds; send(payload, tag): a reply to the Hydra)
// gives { attach(tag, payload), request(tag, payload), tick() (now and then: every 50 ms), close() }.
'use strict';
const { REQ_HDR2 } = require('./pcproto.js');
const { FID_MIN } = require('./gridfs.js');

const HOLD = 1, HOLD_BUSY = 0.1, BUSY_FOR = 2, STALE = 5;
const E_AGAIN = 0x04, E_NODEV = 0x2B;
const R_OPEN = 1, R_CREATE = 2, R_REMOVE = 8, RQ_SPEC = 20;
const NAMED = new Set([R_OPEN, R_CREATE, R_REMOVE]);
const SPEC = Array.from('grid\0\0\0\0', c => c.charCodeAt(0));

function createPcServer({ fsrv, grid, now, send }) {
  const jobs = new Map();                                      // A request of /grid's, by what it asks: { key, type, reply, asked }
  let version = 0, cur = null, last = null, pcAt = -1e9;       // (cur: the one the line waits for, { tag, job, until }; last: /grid's last answer)
  const isGrid = p => grid && version === 2 && (NAMED.has(p[0]) ? SPEC.every((c, i) => p[RQ_SPEC + i] === c) : p[1] >= FID_MIN);
  // What a request asks: its type, fid, mode, client, offset, count, buffer and name's length, and its data
  const keyOf = p => [...p.subarray(0, 5), ...p.subarray(6, 12), ...p.subarray(16, 18), ...p.subarray(REQ_HDR2)].join();
  const answer = (tag, reply) => { cur = null; last = { tag, reply }; send(reply, tag); };
  const finish = () => { if (cur && cur.job.reply) { jobs.delete(cur.job.key); answer(cur.tag, cur.job.reply); } };
  const discard = job => { if ((job.type === R_OPEN || job.type === R_CREATE) && !job.reply[0]) grid.drop(job.reply[1]); };
  return {
    attach(tag, payload) {
      version = payload && payload[0] === 2 ? 2 : 1;
      cur = null; last = null;
      for (const j of jobs.values()) { if (j.reply) discard(j); else j.lost = true; }
      jobs.clear();
      if (grid) grid.reset();
      if (fsrv) send(fsrv.attach(payload), tag);
      else if (grid && version === 2) send([0, 0, 0, 0, 2], tag);
    },
    request(tag, p) {
      if (cur && cur.tag === tag) return;                      // (Asked again: it's being done)
      if (last && last.tag === tag) { send(last.reply, tag); return; }
      cur = null;
      if (!isGrid(p)) {
        last = null; pcAt = now();
        if (fsrv) send(fsrv.request(tag, p), tag);
        else if (grid && version === 2) send([E_NODEV, 0, 0, 0, 0], tag);   // (No folder: no /pc)
        return;
      }
      if (fsrv) fsrv.forget();                                 // (Its last tag may come round again before its next)
      const key = keyOf(p);
      let job = jobs.get(key);
      if (!job) {
        job = { key, type: p[0], reply: null, lost: false };
        jobs.set(key, job);
        const j = job;
        grid.serve(p, r => { j.reply = r; if (j.lost) discard(j); else if (cur && cur.job === j) finish(); });
      }
      job.asked = now();
      const busy = now() - pcAt < BUSY_FOR || [...jobs.values()].some(j => j !== job && now() - j.asked < BUSY_FOR);
      cur = { tag, job, until: now() + (busy ? HOLD_BUSY : HOLD) };
      finish();
    },
    tick() {
      if (grid) grid.tick();
      const t = now();
      if (cur && t >= cur.until) answer(cur.tag, [E_AGAIN, 0, 0, 0, 0]);
      for (const j of jobs.values()) if (j.reply && t - j.asked >= STALE && !(cur && cur.job === j)) { jobs.delete(j.key); discard(j); }
    },
    close() { if (fsrv) fsrv.close(); if (grid) grid.close(); },
  };
}

module.exports = { createPcServer };
