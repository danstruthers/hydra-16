#!/usr/bin/env node
// ****************************************************************************
// hydrapc.js - the PC tool for /pc: a terminal on the Hydra-16's serial port that also serves a folder on this PC to
// it, so the Hydra sees the folder at /pc (docs/design/plans/PC.md), or all its drives (--drives).  What the Hydra
// prints shows here and the keys typed go to it, as with any terminal; the frames /pc's requests and replies travel
// in (lib/pcproto.js) go between those bytes, and don't show.  The folder's files are served as tools/pcfs.js says;
// nothing outside it is reached.  It
// serves either system: the old one (the protocol's version 1) or HydraOS (version 2), as the Hydra's attach says.
// Beside /pc it serves /grid: documents of other hosts, which this PC fetches over TCP (/grid/cern.ch/hello.idml is
// grid!cern.ch/hello.idml: lib/gridfs.js, docs/design/plans/GRID.md), only those the Hydra asks for.
// And the other way round, with --9p: the PC mounts the Hydra's files, a 9P client here (Linux's mount, 9pfuse,
// Plan 9's) talking to the Hydra's exportfs through this tool's bridge (lib/p9bridge.js, docs/design/plans/9P.md),
// its messages in frames of their own on the same line.
//
// Usage: node hydrapc.js PORT [FOLDER|IMAGE|--drives] [options]
//          PORT     the serial port (COM3, /dev/ttyUSB0 ...); node hydrapc.js --list shows them
//          FOLDER   the folder the Hydra sees at /pc
//          IMAGE    or a HydraFS image file (a card's image, or one hydrafs.js mkfs made: bin/sdcard.img, say): the
//                   Hydra sees its files at /pc, and what it writes there goes into the image (tools/pcfs.js).
//                   The image is whole on the PC after each request, so it can be copied whenever the Hydra isn't
//                   writing; don't give it to an emulator as a card (--sd) at the same time.  A file that can't be
//                   written is served read-only
//                   (No FOLDER: no /pc, only /grid, and 9P with --9p).  A folder's name too long for the Hydra (over 31
//                   bytes) is shown by a short name of its own, which opens it (its start, ~, 6 hex digits, its
//                   extension: tools/pcfs.js)
//   --drives        in place of FOLDER: all this PC's drives, each at /pc by its letter (/pc/c, /pc/d ...: the
//                   drives there as each name is looked up; elsewhere than Windows, the whole tree, /).  Nothing is
//                   made at /pc itself, and no drive removed or renamed.  --read-only is wise with it
//   --9p [HOST:]PORT  a TCP port for a 9P client (localhost's; HOST 0.0.0.0: any of this PC's addresses, for WSL 2,
//                   another machine): it mounts the Hydra's files, which exportfs serves (type exportfs & at the
//                   Hydra first).  One client at a time.  Linux: mount -t 9p -o trans=tcp,port=PORT,version=9p2000
//                   127.0.0.1 /mnt/hydra
//   --read-only     the Hydra can't change the folder (or the image): its writes, creates, removes and renames are
//                   refused
//   --no-grid       no /grid: the Hydra can't have this PC fetch from other hosts
//   --baud N        the line's rate (default 9600, the Hydra's at boot)
//   --log           list the requests as they're served (opens, creates, removes, renames, errors) on stderr, and
//                   9P's messages
//   --list          list the serial ports, and stop
//   --no-size       don't tell the Hydra this window's size
//   --win32-input   Windows Terminal's win32-input-mode: each key's record made into an xterm's bytes here
//                   (lib/win32in.js), so Ctrl-Tab and Ctrl-Shift-Tab reach the Hydra (ESC [ 9 ; 5 u, 6), its
//                   windows' keys.  Windows Terminal keeps Ctrl-Tab for its own tabs: take that binding out of its
//                   settings (its actions' nextTab and prevTab keys)
// Keys: Ctrl-A is this tool's prefix: Ctrl-A x quits, Ctrl-A l turns the log on or off, Ctrl-A s says /pc's counts so
// far (requests, attaches, frames from the Hydra that came damaged or stopped part-way, replies asked for again: said
// at the end too) and 9P's (messages, frames sent again, waits, messages the Hydra didn't answer),
// Ctrl-A Ctrl-A sends a Ctrl-A.  A typed $1E (Ctrl-^, /pc's frame mark) goes as $1E $1F, which the Hydra takes as the key.
// As it starts it sends the Hydra a frame's start that the Hydra drops (pc/lib/pcproto.js's RESET), so a frame it
// was still reading when this tool last stopped is dropped too, not taking the first keys; as it stops, what's on its
// way goes out first (a second at most), so it doesn't leave one.
// The window's size: told to the Hydra as xterm answers ESC [ 18 t (ESC [ 8 ; rows ; columns t), as the tool starts
// and whenever the window changes, so the Hydra's windows are its size; and the Hydra's ESC [ 18 t (its console
// asks as it starts, and consctl's terminal size) is answered here, not shown.
//
// Flow control: HydraOS's console sends XOFF when it has more keys than it can keep, and XON when it has read them
// (serctl's x1: XON/XOFF).  They aren't shown: after an XOFF the keys typed or pasted here wait for the XON (the
// /pc replies go on: the Hydra is waiting for those).  A paste goes out a few bytes at a time (CHUNK, then the
// port's drain and a pause: 2,000 keys a second at most, more than the Hydra reads), so few are on their way when the
// XOFF comes.  If no XON comes in HELD_MS the keys go on: an XOFF in a program's own output (a binary file shown)
// mustn't lock the keyboard for good.  Ctrl-C and Ctrl-\ never wait: the Hydra acts on them as they come, and the
// program they stop may be the one that isn't reading.
//
// It needs the serialport package: npm install, in hydra-os/pc (its package.json).  It asserts RTS (and DTR) once the port
// is open: the Hydra's ACIA sends only while its ~CTS is asserted, which is the PC's RTS (DE-9 pin 7), and serialport
// leaves RTS off without hardware flow control.  (It doesn't wait on CTS itself: the Hydra's ACIA can't raise its RTS
// without turning its own transmitter off, so its flow control is XON/XOFF.)
// ****************************************************************************
'use strict';
const P = require('./lib/pcproto.js');
const W32 = require('../../base/sim/lib/win32in.js');
const { createPcFs } = require('./lib/pcfs.js');
const { createGrid } = require('./lib/gridfs.js');
const { createPcServer } = require('./lib/pcserve.js');
const B9 = require('./lib/p9bridge.js');

const QUIET_MS = 100;                                         // A frame that stops this long isn't one: its bytes show
const QUIET_SETTLE_MS = 20;                                   //   (once the port's waiting bytes have been read: this long after)
const CHUNK = 16, CHUNK_MS = 8;                               // The keys' way out: this many, then a pause (a paste)
const HELD_MS = 10000;                                        // After an XOFF with no XON this long, the keys go on

function usage(msg) {
  if (msg) console.error('hydrapc: ' + msg);
  console.error('Usage: node hydrapc.js PORT [FOLDER|IMAGE|--drives] [--9p [HOST:]PORT] [--read-only] [--no-grid] [--baud N] [--log] [--no-size] [--win32-input]   (node hydrapc.js --list: the ports)');
  console.error('       FOLDER: a folder on this PC; IMAGE: a HydraFS image file (a card\'s image): the Hydra sees either at /pc');
  console.error('       --drives: all this PC\'s drives, each at /pc by its letter (/pc/c, /pc/d ...)');
  console.error('       --9p: a 9P client (Linux\'s mount) on that TCP port mounts the Hydra\'s files (exportfs & at the Hydra)');
  process.exit(1);
}

const opt = { baud: 9600, readOnly: false, grid: true, log: false, list: false, size: true, win32: false, args: [] };
const argv = process.argv.slice(2);
for (let i = 0; i < argv.length; i++) {
  const a = argv[i];
  if (a === '--read-only') opt.readOnly = true;
  else if (a === '--no-grid') opt.grid = false;
  else if (a === '--drives') opt.drives = true;
  else if (a === '--log') opt.log = true;
  else if (a === '--list') opt.list = true;
  else if (a === '--no-size') opt.size = false;
  else if (a === '--win32-input') opt.win32 = true;
  else if (a === '--baud') { opt.baud = +argv[++i]; if (!(opt.baud > 0)) usage('--baud N'); }
  else if (a === '--9p') { opt.ninep = argv[++i]; if (!/^(.*:)?\d+$/.test(opt.ninep || '')) usage('--9p [HOST:]PORT'); }
  else if (a.startsWith('--')) usage('unknown option ' + a);
  else opt.args.push(a);
}

let SerialPort;
try { ({ SerialPort } = require('serialport')); }
catch (e) { console.error('hydrapc: the serialport package is missing: run npm install in ' + __dirname); process.exit(1); }

if (opt.list) {
  SerialPort.list().then(ports => {
    if (!ports.length) console.log('No serial ports');
    for (const p of ports) console.log(p.path + (p.manufacturer ? '  ' + p.manufacturer : '') + (p.friendlyName ? '  ' + p.friendlyName : ''));
  });
} else {
  if (opt.args.length !== (opt.drives ? 1 : 2) && !(opt.args.length === 1 && (opt.ninep || opt.grid))) usage();
  run(opt.args[0], opt.args[1]);
}

function run(portName, folder) {
  const stdin = process.stdin, stdout = process.stdout, tty = stdin.isTTY;
  let logOn = opt.log, naks = 0, givenUp = 0;
  const log = t => { if (logOn) process.stderr.write('[pc] ' + t + '\r\n'); };
  const counts = () => { if (!fsrv) return [grid, bridge].filter(x => x).map(x => x.report()).join('; '); const s = fsrv.stats; return '/pc: ' + s.requests + ' request(s), ' + s.attaches + ' attach(es), ' + naks + ' frame(s) from the Hydra damaged (asked again), ' + givenUp + ' stopped part-way (shown as text), ' + s.repeats + ' repl' + (s.repeats === 1 ? 'y' : 'ies') + ' lost (asked for again)' + (grid ? '; ' + grid.report() : '') + (bridge ? '; ' + bridge.report() : ''); };
  const say = t => stdout.write('\r\n[hydrapc] ' + t + '\r\n');
  let fsrv = null, bridge = null;
  if (folder || opt.drives) {
    try { fsrv = createPcFs({ root: folder, drives: opt.drives, readOnly: opt.readOnly, log }); }
    catch (e) { usage(e.message); }
  }
  // /pc and /grid: the replies to the port; /grid's time looked at every 50 ms (a slow host's "not yet")
  const clock = () => Date.now() / 1000;
  const grid = opt.grid ? createGrid({ now: clock, log: t => log('grid: ' + t) }) : null;
  const server = createPcServer({ fsrv, grid, now: clock, send: (payload, tag) => { if (port.isOpen) port.write(Buffer.from(P.encode(P.T_REPLY, tag, payload))); } });
  if (grid) setInterval(() => server.tick(), 50).unref();
  // 9P: the bridge, its frames to the port; its time looked at every 200 ms (its resends)
  if (opt.ninep) {
    bridge = B9.createBridge({ baud: opt.baud, now: () => Date.now() / 1000, log: t => log('9P: ' + t),
      sendFrame: bytes => { if (port.isOpen) port.write(Buffer.from(bytes)); } });
    setInterval(() => bridge.tick(), 200).unref();
    B9.listenTcp(bridge, opt.ninep, { log: say, ready: at => say('9P: a 9P client may connect to ' + at + ' (type exportfs & at the Hydra first)') });
  }

  const port = new SerialPort({ path: portName, baudRate: opt.baud, dataBits: 8, parity: 'none', stopBits: 1 }, err => {
    if (err) { console.error('hydrapc: ' + portName + ': ' + err.message); process.exit(1); }
    port.set({ rts: true, dtr: true }, e => {                  // (The Hydra sends only while its CTS, our RTS, is on)
      if (e) say('RTS and DTR not set (' + e.message + '): the Hydra may not send');
      say('the Hydra on ' + portName + ' at ' + opt.baud + ' baud; ' + (fsrv ? '/pc is ' + fsrv.what + (fsrv.readOnly ? ' (read-only)' : '') : 'no /pc') + (grid ? ', /grid other hosts' : '') +
        '.  Ctrl-A x quits, Ctrl-A l the log, Ctrl-A s the counts.');
      port.write(Buffer.from(P.RESET));                       // (A frame cut short when the tool last stopped: dropped)
      tellSize();
    });
  });

  // The window's size, told (ESC [ 8 ; rows ; columns t); the Hydra's asks (ESC [ 18 t) taken out of what's shown
  const tellSize = () => { if (opt.size && stdout.isTTY && stdout.columns && stdout.rows && port.isOpen) port.write('\x1b[8;' + stdout.rows + ';' + stdout.columns + 't'); };
  stdout.on('resize', tellSize);
  const ASK = [0x1B, 0x5B, 0x31, 0x38, 0x74];
  let askAt = 0;
  const shown = bytes => {
    const out = [];
    for (const b of bytes) {
      if (b === ASK[askAt]) { if (++askAt === ASK.length) { askAt = 0; tellSize(); } continue; }
      if (askAt) { out.push(...ASK.slice(0, askAt)); askAt = b === ASK[0] ? 1 : 0; if (askAt) continue; }
      out.push(b);
    }
    if (out.length) stdout.write(Buffer.from(out));
  };

  // The keys' way to the Hydra: a queue, a chunk at a time, held from the Hydra's XOFF to its XON
  const keyQ = [];
  let sending = false, held = false, heldTimer = null, soon = false;
  // How many of them go next: CHUNK, but no key's sequence (ESC [ A) cut in two: the drain between could take longer than
  // the Hydra waits after an ESC (0.1 s), and it would be the Escape key, then [A as typed
  function chunkEnd() {
    if (keyQ.length <= CHUNK) return keyQ.length;
    const esc = keyQ.lastIndexOf(0x1B, CHUNK - 1);
    if (esc < 0) return CHUNK;
    let end = esc + 1;                                        // (Its end: a letter or ~, past its [ or O and its numbers)
    if (keyQ[end] === 0x5B || keyQ[end] === 0x4F) { end++; while (end < keyQ.length && keyQ[end] >= 0x20 && keyQ[end] < 0x40) end++; }
    end++;
    return end <= CHUNK ? CHUNK : esc || Math.min(end, keyQ.length);
  }
  function pumpKeys() {
    if (sending || held || !keyQ.length || !port.isOpen) return;
    sending = true;
    port.write(Buffer.from(keyQ.splice(0, chunkEnd())));
    port.drain(() => setTimeout(() => { sending = false; pumpKeys(); }, keyQ.length ? CHUNK_MS : 0));
  }
  // (Sent once all that came with them is in the queue: an ESC sent as it came would leave the rest of its key behind)
  const sendKeys = bytes => { keyQ.push(...bytes); if (!soon) { soon = true; setImmediate(() => { soon = false; pumpKeys(); }); } };
  const flow = b => {
    clearTimeout(heldTimer);
    held = b === P.XOFF;
    if (held) heldTimer = setTimeout(() => { held = false; pumpKeys(); }, HELD_MS);
    else pumpKeys();
  };

  // The Hydra's bytes: frames to the file server, its XOFF and XON to the keys' queue, the rest to the screen.  (An
  // attach says whether this Hydra stuffs XON and XOFF in its frames: only then is a bare one inside a frame its flow
  // control's.  An older ROM's frames, and the old system's, have them as data)
  const reader = P.createReader({ types: [P.T_ATTACH, P.T_REQ, B9.T_9P, B9.T_9NAK, B9.T_9WAIT], onFlow: flow, flowTypes: [B9.T_9P, B9.T_9NAK, B9.T_9WAIT],
    onFrame: f => {
      if (B9.isNine(f.type)) { if (bridge) bridge.frame(f); return; }   // (9P's: to the bridge; none without --9p)
      if (!fsrv && !grid) return;                             // (No /pc: the Hydra's request unanswered, its i/o error)
      if (f.type === P.T_ATTACH) reader.flowIn(f.payload.length > 1 && (f.payload[1] & P.STUFFS));
      if (f.type === P.T_ATTACH) server.attach(f.tag, f.payload); else server.request(f.tag, f.payload);
    },
    onBad: f => { if (B9.isNine(f.type)) { if (bridge) bridge.bad(f); return; } if (!fsrv && !grid) return; naks++; log('a frame from the Hydra came damaged (tag ' + f.tag + '): asked for it again'); port.write(Buffer.from(P.encode(P.T_NAK, f.tag))); } });
  // A frame that stops for QUIET_MS isn't one: its bytes are shown.  But a timer that comes due while this program was
  // held up (its output waiting on the window, text being selected in it, the disk) runs before the port's bytes that
  // came meanwhile are read: a whole frame, its second half already here, was thrown on the screen and never answered
  // (the Hydra's "unanswered", and its request again two seconds on).  So when the time's up, the port's waiting
  // bytes are let in first (after this turn's I/O, and a moment), and the frame is given up only if none came
  let quiet = null, dataSeen = 0;
  const hex = bytes => bytes.slice(0, 12).map(b => b.toString(16).padStart(2, '0')).join(' ') + (bytes.length > 12 ? ' ...' : '');
  const giveUp = seen => {
    if (dataSeen !== seen || !reader.inFrame()) return;         // (More came: the data's own timer is running)
    const raw = reader.flush();
    givenUp++;
    log('a frame from the Hydra stopped part-way (' + raw.length + ' bytes: ' + hex(raw) + ', then nothing for ' + QUIET_MS + ' ms): shown as text');
    shown(raw);
  };
  port.on('data', buf => {
    const out = [], seen = ++dataSeen;
    for (const b of buf) for (const c of reader.push(b)) out.push(c);
    shown(out);
    clearTimeout(quiet);
    if (reader.inFrame()) quiet = setTimeout(() => setImmediate(() => { quiet = setTimeout(() => giveUp(seen), QUIET_SETTLE_MS); }), QUIET_MS);
  });
  port.on('close', () => finish('the port closed'));
  port.on('error', e => finish(e.message));

  // The keys: to the Hydra (Ctrl-A: this tool's)
  let prefix = false;
  function onKey(b) {
    if (prefix) {
      prefix = false;
      const k = String.fromCharCode(b).toLowerCase();
      if (b === 1) sendKeys([1]);
      else if (k === 'x' || k === 'q') finish('quit');
      else if (k === 'l') { logOn = !logOn; say('log ' + (logOn ? 'on' : 'off')); }
      else if (k === 's') say(counts());
      else say('Ctrl-A then: x quit, l the log on or off, s the counts (/pc\'s, 9P\'s), Ctrl-A a Ctrl-A');
      return;
    }
    if (b === 1) { prefix = true; return; }
    if (b === 0x03 || b === 0x1C) { port.write(Buffer.from([b])); return; }   // (Ctrl-C, Ctrl-\: at once, ahead of the keys waiting)
    if (!tty && b === 0x0A) b = 0x0D;                           // (Piped text: a line ends in CR, as Enter sends)
    sendKeys(b === P.MARK ? [P.MARK, P.ESC] : [b]);
  }
  if (tty) stdin.setRawMode(true);
  const w32 = opt.win32 && tty && stdout.isTTY ? W32.createWin32Input(bytes => { for (const b of bytes) onKey(b); }) : null;
  let w32wait = null;
  if (w32) stdout.write(W32.ENABLE);
  stdin.on('data', buf => {
    if (w32) {                                                // (A record part-way: the rest soon, or it's bytes)
      for (const b of buf) w32.push(b);
      clearTimeout(w32wait);
      if (w32.pending()) w32wait = setTimeout(() => w32.flush(), 50);
      return;
    }
    for (const b of buf) if (!(!tty && b === 0x0D)) onKey(b);
  });
  stdin.resume();

  let done = false;
  function finish(why) {
    if (done) return;
    done = true;
    say(why);
    if ((fsrv && (fsrv.stats.requests || fsrv.stats.attaches)) || (grid && grid.stats.connections) || naks || givenUp || (bridge && bridge.stats.messages)) say(counts());
    server.close();
    if (w32) stdout.write(W32.DISABLE);
    if (tty) stdin.setRawMode(false);
    if (!port.isOpen) process.exit(0);                     // What's on its way goes first (not a frame cut short)
    let closing = false;
    const close = () => { if (!closing) { closing = true; port.close(() => process.exit(0)); } };
    setTimeout(close, 1000).unref();
    port.drain(close);
  }
}
