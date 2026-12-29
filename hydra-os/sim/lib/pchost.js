// pchost.js - the PC tool's part of /pc and of 9P, played in the emulator (sim/run.js --pc-dir and --9p, a test's pc
// and ninep): the frames the Hydra sends on its serial port are taken out of its output and answered, /pc's by the PC
// tool's own file server (pc/lib/pcfs.js; the frames: pc/lib/pcproto.js), 9P's by its bridge (pc/lib/p9bridge.js,
// docs/design/plans/9P.md), as the PC tool (pc/hydrapc.js) does on a real PC; the rest of the output is the
// console's.  Its frames go back on the serial port at the line's rate.
//
// With grid ({ dial, or none: TCP }), /grid too: documents of other hosts (pc/lib/gridfs.js, pcserve.js).
//
// createPcHost({ dir, drives, readOnly, log, damage, now, ninep, grid, clock, plain }) (dir: the folder, or a HydraFS image file, or none:
// no /pc; drives: in its place, the PC's drives at /pc by their letters (true), or a test's ({ letter: folder }); now: an image's stamps, a test's; ninep: the 9P bridge's options ({ log, wait, baud }), or none: no 9P;
// clock: the CPU's MHz, for the bridge's time; plain: as a PC tool that knows no files in pieces, COMPRESS.md) gives { push(byte, cycle) -> the bytes that are the console's,
// flush() -> a frame cut short, as bytes, send (set by the machine: the PC's bytes to the serial port), tick(cycle)
// (the machine's, after each run: the bridge's time looked at), cycle() (the last cycle it saw), report() -> a line,
// listen(spec, opt) (Node.js's: the bridge's TCP port, [HOST:]PORT, p9bridge.js's listenTcp), attaches, requests, bytes (/pc's, both ways), naks,
// fsrv, bridge }.  damage: frames damaged on the line, to try the resends: 'qN', the Nth frame the Hydra sends (a byte of
// its body has bit 6 flipped: the PC tool asks for it again, its NAK, or the bridge sends its 9P message again); 'rN',
// the Nth reply (the Hydra asks again, and the PC tool answers from its last reply, not doing it twice); 'tN', the
// Nth 9P frame the PC sends (the Hydra's N: sent again).
'use strict';
const P = require('../../pc/lib/pcproto.js');
const { createPcFs } = require('../../pc/lib/pcfs.js');
const { createGrid } = require('../../pc/lib/gridfs.js');
const { createPcServer } = require('../../pc/lib/pcserve.js');
const { createBridge, listenTcp, isNine, T_9P, T_9NAK, T_9WAIT } = require('../../pc/lib/p9bridge.js');

// A byte damaged (bit 6 flipped; bit 0 if that makes a byte the console acts on as it comes in, or a frame's mark)
const hurt = b => [0x03, 0x1C, 0x1D, 0x1E, 0x1F].includes(b ^ 0x40) ? b ^ 0x01 : b ^ 0x40;

function createPcHost({ dir, drives, readOnly = false, log, damage = [], now, ninep, grid, clock = 3.579545, plain }) {
  const fsrv = dir || drives ? createPcFs({ root: dir, drives, readOnly, log, now }) : null;
  const time = () => cycle / (clock * 1e6);
  const gsrv = grid ? createGrid({ dial: grid.dial, log: log && (t => log('grid: ' + t)), now: time }) : null;
  const h = { requests: 0, bytes: 0, attaches: 0, naks: 0, send: null, fsrv, bridge: null, grid: gsrv };
  const bad = new Set(damage);
  let sent = 0, replies = 0, nines = 0, at = -1, cycle = 0;  // (Frames from the Hydra, replies, 9P frames sent; a frame's byte count; the time)
  const reply = bytes => {
    if (bad.has('r' + ++replies)) { bytes = Uint8Array.from(bytes); bytes[6] = hurt(bytes[6]); }
    h.bytes += bytes.length;
    h.send(bytes);
  };
  const server = createPcServer({ fsrv, grid: gsrv, now: time, send: (payload, tag) => reply(P.encode(P.T_REPLY, tag, payload)) });
  if (ninep) h.bridge = createBridge(Object.assign({ now: time, log: ninep.log || log,
    sendFrame: bytes => {                                     // (tN: its 6th byte damaged)
      if (bad.has('t' + ++nines)) { bytes = Uint8Array.from(bytes); bytes[6] = hurt(bytes[6]); }
      h.send(bytes);
    } }, ninep, { log: ninep.log || log || (() => {}) }));
  const reader = P.createReader({ types: [P.T_ATTACH, P.T_REQ, T_9P, T_9NAK, T_9WAIT], max: Math.max(P.MAX_PAYLOAD, 255),
    onFrame: f => {
      if (isNine(f.type)) { if (h.bridge) h.bridge.frame(f); return; }
      if (!fsrv && !gsrv) return;                              // (No /pc: the Hydra's request goes unanswered)
      if (f.type === P.T_ATTACH) { h.attaches++; h.attach = Array.from(f.payload); server.attach(f.tag, plain ? f.payload.slice(0, 1) : f.payload); }
      else { h.requests++; h.bytes += f.payload.length + 7; server.request(f.tag, f.payload); }
    },
    onBad: f => {
      if (isNine(f.type)) { if (h.bridge) h.bridge.bad(f); return; }
      if (!fsrv && !gsrv) return;
      h.naks++; reply(P.encode(P.T_NAK, f.tag));
    } });
  h.push = (b, t) => {
    if (t !== undefined) cycle = t;
    if (b === P.MARK) at = bad.has('q' + ++sent) ? 0 : -1;    // (qN: its 6th byte on)
    else if (at >= 0 && ++at === 6) { b = hurt(b); at = -1; }
    return reader.push(b);
  };
  h.tick = t => { cycle = t; if (gsrv) server.tick(); if (h.bridge) h.bridge.tick(); };
  h.cycle = () => cycle;
  h.flush = () => reader.flush();
  h.listen = (spec, opt) => listenTcp(h.bridge, spec, opt);
  h.report = () => (fsrv ? '/pc: ' + h.attaches + ' attach(es), ' + h.requests + ' request(s), ' + h.naks + ' damaged (asked again), ' +
    fsrv.stats.repeats + ' repeated (a reply lost)' : '') + (gsrv ? (fsrv ? '; ' : '') + gsrv.report() : '') + (h.bridge ? (fsrv || gsrv ? '; ' : '') + h.bridge.report() : '');
  return h;
}

module.exports = { createPcHost };
