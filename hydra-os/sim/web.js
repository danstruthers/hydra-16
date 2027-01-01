#!/usr/bin/env node
// ****************************************************************************
// web.js - the emulator in a browser: one HTML file, bin/hydra-16.html (build.js makes it, and it's in Git: to open
// with no Node.js and nothing else installed), the whole of it (the page, web/page.html and web/page.js; the
// machine, sim/lib, in a Web Worker, web/worker.js; the ROM images, each board's BIOS ROM and bin/prom*.bin, gzipped), that
// runs HydraOS with nothing installed and nothing sent anywhere; and bin/sdcard.img, HydraOS's SD card (the samples, the
// songs), SD card 0 as it starts.  Open the file in a browser (Chrome, Edge, Firefox,
// Safari), or serve it.  The serial console is a terminal in the page; the Vera X's screen, keyboard and mouse, the
// sound, the board, the clock chip, the RAM modules and SD cards (kept in the browser) are the page's Setup.
//
//   A class's page (bin/hydra-16-hybasic.html, hydra-16-hylang.html, hydra-16-hyforth.html) has the class's card (tools/sdcard.js's EDITIONS) in place of it, and keeps
// its setup and cards apart from the other page's in the browser.
//
// Usage: node sim/web.js [--class EDITION] [--out FILE] [--serve [PORT]] [--check]
//   --class EDITION a class's page: hybasic, hylang or hyforth (its card is made first)
//   --out FILE      the page (default bin/hydra-16.html, as build.js makes it)
//   --serve [PORT]  then serve it at http://localhost:PORT (8017), till Ctrl-C
//   --check         then run the page's worker (the bundle, as the page starts it) in Node: boot HydraOS in it, type at
//                   its console, and see the answer, and nothing of its requests to a PC tool; hold web/mkfs.js's new card against ../base/tools/hydrafs.js's; and
//                   web/keys.js against key events as browsers give them (a US layout's, a US-International one's)
// Build first (node build.js): the images are bin/'s.
//   The scripts are bundled as CommonJS modules (each require('./x.js') a path relative to its file, named by its
// path from the repository's root): the board's emulator, base/sim/lib/machine.js and what it needs, and
// base/sim/lib's vt.js, keynum.js and worklet.js, none of which uses Node.js.
'use strict';
const fs = require('fs');
const path = require('path');
const zlib = require('zlib');
const crypto = require('crypto');
const romimages = require('../../base/tools/images.js');
const sdcard = require('../tools/sdcard.js');

const SIM = __dirname, ROOT = path.join(SIM, '..'), REPO = path.join(ROOT, '..');

// The modules entry needs (it and its requires', and theirs ...), as one script that runs entry: each module a
// function of (require, module, exports), by its path under sim/
function bundle(entry) {
  const mods = new Map();
  const add = rel => {
    if (mods.has(rel)) return;
    const src = fs.readFileSync(path.join(REPO, rel), 'utf8').replace(/\r\n/g, '\n');
    mods.set(rel, src);
    for (const m of src.matchAll(/require\('(\.{1,2}\/[^']+)'\)/g)) add(path.posix.normalize(path.posix.join(path.posix.dirname(rel), m[1])));
  };
  add(entry);
  let out = '(function () {\n"use strict";\nconst defs = {};\n';
  for (const [rel, src] of mods) out += 'defs[' + JSON.stringify(rel) + '] = function (require, module, exports) {\n' + src + '\n};\n';
  out += `const cache = {};
function resolve(from, p) {
  const parts = from.split('/'); parts.pop();
  for (const s of p.split('/')) { if (s === '..') parts.pop(); else if (s !== '.') parts.push(s); }
  return parts.join('/');
}
function load(name) {
  if (cache[name]) return cache[name].exports;
  if (!defs[name]) throw new Error('no module ' + name);
  const module = { exports: {} };
  cache[name] = module;
  defs[name](p => load(resolve(name, p)), module, module.exports);
  return module.exports;
}
load(${JSON.stringify(entry)});
})();
`;
  return { code: out, mods: [...mods.keys()] };
}

// The ROM images: the BIOS ROM's (a 1.8D board's, a 2.0A's), then the paged ROM's chips' (as run.js boots them)
function images(edition) {
  const [bios, bios20] = ['1.8D', '2.0A'].map(b => romimages.bios(ROOT, 'rockwell', b)), proms = romimages.chipList(ROOT, 'rockwell');   // (The page's machine's chip)
  const card = path.join(ROOT, 'bin', sdcard.cardFile(edition));   // (HydraOS's SD card: the samples, the songs, the benchmarks)
  return { bios, bios20, prom: Buffer.concat(proms), card: fs.existsSync(card) ? romimages.retry(() => fs.readFileSync(card)) : null };   // (Held a
}                                                               //   moment, by a reader or a scanner: read again)

// What the page says it was built from: its images, by their checksum (sha1sum of bin/bios18_rockwell.bin,
// bios_rockwell.bin, then prom0.bin ... one after another).  Not the commit: the page is in Git, and is the same for the same images
function buildInfo(img) {
  const sha = crypto.createHash('sha1').update(img.bios).update(img.bios20).update(img.prom).digest('hex');
  return 'HydraOS\'s ROM images, their checksum ' + sha.slice(0, 12) + ' (the BIOS ROMs\' for a Rockwell R65C51, bin/bios18_rockwell.bin and bios_rockwell.bin, and the paged ROM\'s).';
}

// A script's text, safe inside a <script> element
const inScript = s => s.replace(/<\/(script)/gi, '<\\/$1').replace(/<!--/g, '<\\!--');
const attr = s => s.replace(/&/g, '&amp;').replace(/"/g, '&quot;').replace(/</g, '&lt;');

function build(out, edition) {
  const img = images(edition), language = edition && sdcard.EDITIONS[edition].language, worker = bundle('hydra-os/sim/web/worker.js'), page = bundle('hydra-os/sim/web/page.js');
  const roms = zlib.gzipSync(Buffer.concat([img.bios, img.bios20, img.prom]), { level: 9 }).toString('base64');
  let html = fs.readFileSync(path.join(SIM, 'web', 'page.html'), 'utf8').replace(/\r\n/g, '\n');
  const put = (mark, text) => { if (!html.includes(mark)) throw new Error('page.html: no ' + mark); html = html.replace(mark, () => text); };
  put('<!--WORKER-->', '<script id="worker-src" type="text/plain">\n' + inScript(worker.code) + '</script>');
  put('<!--ROMS-->', '<script id="roms" type="text/plain" data-bios="' + img.bios.length + '" data-bios20="' + img.bios20.length + '" data-build="' + attr(buildInfo(img)) + '">\n' + roms + '\n</script>' +
    (img.card ? '\n<script id="sdcard" type="text/plain" data-sum="' + crypto.createHash('sha1').update(img.card).digest('hex').slice(0, 12) +
      '">\n' + zlib.gzipSync(img.card, { level: 9 }).toString('base64') + '\n</script>' : ''));   // (Its sum: a card kept from an older page is known)
  if (edition) {                                              // (A class's: page.js keeps its things by data-edition)
    put('<html lang="en">', '<html lang="en" data-edition="' + edition + '" data-card="The ' + language + ' class\'s card">');
    put('<title>Hydra-16 emulator</title>', '<title>Hydra-16 emulator: ' + language + '</title>');
    put('<h1>Hydra-16</h1>', '<h1>Hydra-16 <small>' + language + '</small></h1>');
    put('HyForth is the login shell;', language + ' is the shell, from this page\'s SD card;');
    put('the samples, games, songs and benchmarks (', 'the samples, songs and benchmarks (');
  }
  put('<!--PAGE-->', '<script>\n' + inScript(page.code) + '</script>');
  fs.mkdirSync(path.dirname(out), { recursive: true });
  romimages.retry(() => fs.writeFileSync(out, html));
  return { size: html.length, worker, page };
}

// The worker's bundle in Node, as a page would run it on a board, set up as it starts (page.js's DEFAULTS): boot, then a line
// typed at the serial console and its answer; then one at the Vera X's keyboard, a directory made, seen from the serial console;
// then the mouse, put somewhere on the Vera X's screen: the Hydra's pointer drawn there; and a file of the PC's asked for, which
// there's no PC tool to give: what the Hydra asks it isn't shown at the serial console
function check(out, board, edition) {
  const vm = require('vm');
  const html = fs.readFileSync(out, 'utf8');
  const code = html.match(/<script id="worker-src" type="text\/plain">\n([\s\S]*?)<\/script>/)[1].replace(/<\\\/(script)/gi, '</$1').replace(/<\\!--/g, '<!--');
  const b64 = html.match(/<script id="roms"[^>]*data-bios="(\d+)" data-bios20="(\d+)"[^>]*>\n([^<]*)\n<\/script>/);
  const all = zlib.gunzipSync(Buffer.from(b64[3], 'base64')), n = +b64[1], k = n + +b64[2];
  const kept = edition && html.match(/<script id="sdcard"[^>]*>\n([^<]*)\n<\/script>/), card = kept && zlib.gunzipSync(Buffer.from(kept[1], 'base64'));   // (A class's card: its shell)
  const three = edition ? sdcard.EDITIONS[edition].three : '1 2 + .';
  const { KEYNUM } = require('../../base/sim/lib/keynum.js'), setup = vm.runInNewContext('(' + html.match(/\nconst DEFAULTS = (\{.*?\});/)[1] + ')');
  let text = '', fail = '', frame = null;
  // The first dot drawn in the screen's lower half, where there's no text: the pointer's tip, x and y
  const tip = () => { const i = frame ? frame.findIndex((p, i) => i >= 640 * 240 && p) : -1; return i < 0 ? 'nowhere' : i % 640 + ', ' + Math.floor(i / 640); };
  const self = { postMessage: msg => { if (msg.type === 'out') text += msg.s; if (msg.type === 'halted') fail = 'halted: ' + msg.why; if (msg.type === 'frame' && msg.pixels) frame = msg.pixels; } };
  const ctx = vm.createContext({ self, performance, setTimeout, clearTimeout, console, Math, Date });
  vm.runInContext(code, ctx);
  const ab = b => b.buffer.slice(b.byteOffset, b.byteOffset + b.length);
  self.onmessage({ data: { type: 'boot', bios: ab(board === '2.0A' ? all.subarray(n, k) : all.subarray(0, n)), prom: ab(all.subarray(k)), opt: { board, vera: setup.vera, smc: setup.smc, rtc: setup.rtc, modules: setup.modules }, cards: card ? { sd0: ab(card) } : {} } });
  self.onmessage({ data: { type: 'speed', x: 0 } });
  const t0 = Date.now();
  return new Promise(done => {
    let typed = false, entered = false, looked = 0, pointed = 0, asked = false;
    const keys = ['KeyM', 'KeyK', 'KeyD', 'KeyI', 'KeyR', 'Space', 'Slash', 'KeyS', 'KeyR', 'KeyA', 'KeyM', 'Slash', 'KeyS', 'KeyE', 'KeyE', 'KeyN', 'Enter'];   // (mkdir /sram/seen: each console's shell has a /ram of its own)
    const poll = () => {
      if (!entered && text.includes('press Enter for a shell')) { entered = true; self.onmessage({ data: { type: 'keys', s: '\r' } }); }   // (The serial port's shell: CONSOLES.md)
      if (!typed && /> ?$|% ?$/.test(text.replace(/\x1b\[[0-9;?]*[A-Za-z]/g, '').trimEnd() + ' ')) { typed = true; self.onmessage({ data: { type: 'keys', s: three + '\r' } }); }
      const sum = typed && /\b3 +ok|\b3\s/.test(text.split(three).slice(1).join(''));
      if (sum && keys.length) { const n = KEYNUM[keys.shift()]; for (const down of [true, false]) self.onmessage({ data: { type: 'key', n, down } }); }   // (Let go at once: one held repeats)
      else if (sum && ++looked % 10 === 0) self.onmessage({ data: { type: 'keys', s: 'ls /sram\r' } });
      const seen = sum && /\bseen\//.test(text);
      if (seen && !pointed++) self.onmessage({ data: { type: 'mouse', x: 431, y: 353, b: 0, w: 0 } });
      if (seen) self.onmessage({ data: { type: 'frame' } });
      const there = seen && tip() === '431, 353';
      if (there && !asked) { asked = true; self.onmessage({ data: { type: 'keys', s: 'cat /pc/none\r' } }); }
      const ok = there && asked && /cat \/pc\/none[\s\S]*error[\s\S]*\n/.test(text);
      if (text.includes('\x1e')) fail = 'a frame for the PC tool is shown at the serial console';
      if (pointed > 30) fail = 'the mouse is at 431, 353, and the Hydra\'s pointer ' + tip();
      if (!seen && looked > 60) fail = 'what was typed at the Vera X\'s keyboard isn\'t there';
      if (ok || fail || Date.now() - t0 > 60000) {
        self.onmessage({ data: { type: 'pause', on: true } });
        done({ ok: ok && !fail, text, fail });
      } else setTimeout(poll, 100);
    };
    poll();
  });
}

// web/keys.js's bytes for keys typed, as browsers give them: a US layout's, and a US-International one's dead keys
// (' " ` ~ ^) as Firefox gives them (the key after a dead key, then its text: an input event) and as Chrome does
// (composition events); special keys, Ctrl's, Alt's, AltGr's; text the Hydra's character set lacks.  [] if all's well
function checkKeys() {
  const { KeyInput, latin9 } = require('./web/keys.js');
  const CODE = { "'": 'Quote', '"': 'Quote', '`': 'Backquote', '~': 'Backquote', '^': 'Digit6', ' ': 'Space' };
  const key = (k, o = {}) => Object.assign({ key: k, code: CODE[k] || (/^[a-z]$/i.test(k) ? 'Key' + k.toUpperCase() : k),
    shiftKey: false, ctrlKey: false, altKey: false, metaKey: false, isComposing: false, keyCode: 0,
    getModifierState: m => m === 'AltGraph' && !!o.altGr }, o);
  // Each step: ['us', c] a key typed on a US layout; ['k', e] a keydown; ['in', data] an input event (insertText);
  // ['ic', data] a composition's input event; ['ce', data] a compositionend
  const us = t => [...t].map(c => ['k', key(c, { shiftKey: /[A-Z"~^]/.test(c) })]);
  const ff = (accent, k, text) => [['k', key('Dead', { code: CODE[accent] })], ['k', key(k)], ['in', text]];
  const cr = (accent, k, text) => [['k', key('Dead', { code: CODE[accent] })], ['ic', accent],
    ['k', key(k, { isComposing: true, keyCode: 229 })], ['ce', text], ['ic', text]];
  const cases = [
    ['US: PRINT "Hi" and Enter', [...us('PRINT "Hi"'), ['k', key('Enter')]], 'PRINT "Hi"\r'],
    ['US-Intl, Firefox: PRINT "Hi" ("H, then " and space)', [...us('PRINT '), ...ff('"', 'H', '"H'), ...us('i'), ...ff('"', ' ', '"')], 'PRINT "Hi"'],
    ['US-Intl, Chrome: PRINT "Hi"', [...us('PRINT '), ...cr('"', 'H', '"H'), ...us('i'), ...cr('"', ' ', '"')], 'PRINT "Hi"'],
    ["US-Intl, Firefox: ' and space, ` and space, ~ and space, ^ and space", [...ff("'", ' ', "'"), ...ff('`', ' ', '`'), ...ff('~', ' ', '~'), ...ff('^', ' ', '^')], "'`~^"],
    ["US-Intl, Chrome: ' and space, ` and space, ~ and space, ^ and space", [...cr("'", ' ', "'"), ...cr('`', ' ', '`'), ...cr('~', ' ', '~'), ...cr('^', ' ', '^')], "'`~^"],
    ["US-Intl, Firefox: ' a, ~ n, ^ e, \" u, ` a (composed)", [...ff("'", 'á', 'á'), ...ff('~', 'ñ', 'ñ'), ...ff('^', 'ê', 'ê'), ...ff('"', 'ü', 'ü'), ...ff('`', 'à', 'à')], '\xe1\xf1\xea\xfc\xe0'],
    ["US-Intl, Chrome: ' a, ~ n (composed)", [...cr("'", 'a', 'á'), ...cr('~', 'n', 'ñ')], '\xe1\xf1'],
    ["US-Intl: ' t (no letter: both)", [...ff("'", 't', "'t"), ...cr("'", 't', "'t")], "'t't"],
    ['A dead key, then Enter', [['k', key('Dead', { code: 'Quote' })], ['k', key('Enter')]], '\r'],
    ['A key held for a dead key, no text after it: sent at the next key', [['k', key('Dead', { code: 'Quote' })], ['k', key('a')], ...us('b')], 'ab'],
    ['Special keys', [['k', key('ArrowUp')], ['k', key('F1')], ['k', key('Backspace')], ['k', key('Tab')], ['k', key('Delete')], ['k', key('Escape')]], '\x1b[A\x1bOP\x7f\t\x1b[3~\x1b'],
    ['Ctrl-C, Alt-x, Ctrl-Alt-ArrowLeft', [['k', key('c', { ctrlKey: true })], ['k', key('x', { altKey: true })], ['k', key('ArrowLeft', { ctrlKey: true, altKey: true })]], '\x03\x1bx\x1b[1;7D'],
    ['AltGr (Ctrl and Alt too, on Windows): é and €', [['k', key('é', { ctrlKey: true, altKey: true, altGr: true, code: 'KeyE' })], ['k', key('€', { ctrlKey: true, altKey: true, altGr: true, code: 'Digit5' })]], '\xe9\xa4'],
    ['An IME\'s text (composed)', [['k', key('Process', { keyCode: 229 })], ['ic', 'e'], ['ce', 'é']], '\xe9'],
  ];
  const bad = [];
  for (const [what, steps, want] of cases) {
    let got = '';
    const ki = new KeyInput(t => { got += t; });
    for (const [t, v] of steps) {
      if (t === 'k') ki.keydown(v, false);
      else if (t === 'in') ki.input({ inputType: 'insertText', data: v });
      else if (t === 'ic') ki.input({ inputType: 'insertCompositionText', data: v });
      else if (t === 'ce') ki.compositionend({ data: v });
    }
    if (got !== want) bad.push(what + ': ' + JSON.stringify(got) + ', not ' + JSON.stringify(want));
  }
  const up = new KeyInput(() => {});
  if (up.keydown(key('ArrowUp'), true) !== true) bad.push('ArrowUp: not taken');
  let app = ''; new KeyInput(t => { app += t; }).keydown(key('ArrowUp'), true);
  if (app !== '\x1bOA') bad.push('ArrowUp in the cursor keys\' application mode: ' + JSON.stringify(app));
  for (const [t, want] of [['ẽ', '~e'], ['ǎ', '^a'], ['´', "'"], ['¨', '"'], ['€', '\xa4'], ['Ž', '\xb4'], ['Ç', '\xc7'], ['ő', '"o'], ['日', null]]) {
    if (latin9(t) !== want) bad.push('latin9(' + t + '): ' + JSON.stringify(latin9(t)) + ', not ' + JSON.stringify(want));
  }
  return bad;
}

// web/mkfs.js's card against hydrafs.js's, the same stamp
function checkMkfs() {
  const hfs = require('../../base/tools/hydrafs.js'), { mkfs } = require('./web/mkfs.js'), os = require('os');
  const f = path.join(os.tmpdir(), 'hydra-web-mkfs-' + process.pid + '.img');
  hfs.setNow(123456789);
  hfs.mkfs(f, 4, 'LABEL');
  const a = fs.readFileSync(f), b = Buffer.from(mkfs(4, 'LABEL', 123456789));
  fs.unlinkSync(f);
  return a.equals(b);
}

// The serial console's terminal (web/term.js) on a canvas that notes what's drawn: text's styles.  What's wrong, or ''
function checkTerm() {
  const { Term } = require('./web/term.js'), did = [];
  const cx = new Proxy({ measureText: () => ({ width: 10 }) }, { get: (o, k) => o[k] !== undefined ? o[k] : k === 'fillText' ? (s, x, y) => { if (s !== ' ') did.push([s, x / 10, y]); }
    : k === 'fillRect' ? (x, y, w, h) => { if (h === 1) did.push(['line', x / 10, y]); } : () => {}, set: (o, k, v) => { o[k] = v; return true; } });
  const cv = { style: {}, getContext: () => cx, ownerDocument: { activeElement: null, defaultView: {} } }, t = new Term(cv);
  t.size(80, 24);
  const drawn = (s, blink) => { t.reset(); t.write('\x1b[?25l' + s); t.blink = blink; did.length = 0; t.dirty = true; t.draw(); return did.map(d => d.join(' ')).join(', '); };
  const f = [], is = (name, s, blink, want) => { const got = drawn(s, blink); if (got !== want) f.push(name + ': ' + JSON.stringify(got) + ', not ' + JSON.stringify(want)); };
  is('plain', 'a b', true, 'a 0 10.5, b 2 10.5');
  is('underlined', '\x1b[4ma b', true, 'a 0 10.5, line 0 17, line 1 17, b 2 10.5, line 2 17');
  is('struck out', '\x1b[9ma \x1b[29mb', true, 'a 0 10.5, line 0 10, line 1 10, b 2 10.5');
  is('blinking, on', '\x1b[5;9ma\x1b[mb', true, 'a 0 10.5, line 0 10, b 1 10.5');
  is('blinking, off', '\x1b[5;9ma\x1b[mb', false, 'b 1 10.5');
  is('invisible', '\x1b[8;9ma\x1b[mb', true, 'b 1 10.5');
  return f.join('; ');
}

function serve(out, port) {
  const http = require('http');
  http.createServer((req, res) => {
    res.writeHead(200, { 'Content-Type': 'text/html; charset=utf-8', 'Cache-Control': 'no-store' });
    res.end(fs.readFileSync(out));
  }).listen(port, '127.0.0.1');
  console.log('the emulator: http://localhost:' + port + '  (Ctrl-C stops serving it)');
}

async function main(argv) {
  let out, edition, port = 0, doCheck = false;
  for (let i = 0; i < argv.length; i++) {
    const a = argv[i];
    if (a === '--out') out = path.resolve(argv[++i]);
    else if (a === '--class') edition = argv[++i] || '?';
    else if (a === '--serve') port = /^\d+$/.test(argv[i + 1] || '') ? +argv[++i] : 8017;
    else if (a === '--check') doCheck = true;
    else { console.error('web.js: ' + a + '?  (see the top of sim/web.js)'); process.exit(2); }
  }
  if (edition) sdcard.build(ROOT, undefined, edition);
  out = out || path.join(ROOT, 'bin', sdcard.pageFile(edition));
  const r = build(out, edition);
  console.log(path.relative(process.cwd(), out) + ': ' + (r.size / 1048576).toFixed(1) + ' MB (the worker: ' + r.worker.mods.join(', ') + '; the page: ' + r.page.mods.join(', ') + ')');
  if (doCheck) {
    const mk = checkMkfs();
    console.log('web/mkfs.js: ' + (mk ? 'the same card as hydrafs.js makes' : 'NOT the card hydrafs.js makes'));
    const tm = checkTerm();
    console.log('web/term.js: ' + (tm || 'draws underlined, struck-out and blinking text as such'));
    const kb = checkKeys();
    console.log('web/keys.js: ' + (kb.length ? 'WRONG:\n  ' + kb.join('\n  ') : 'every key as it should be'));
    let ok = mk && !tm && !kb.length;
    for (const board of ['1.8D', '2.0A']) {
      const c = await check(out, board, edition);
      ok = ok && c.ok;
      console.log('the worker, a ' + board + ' board: ' + (c.ok ? 'booted HydraOS, ' + (edition ? sdcard.EDITIONS[edition].three : '1 2 + .') + ' gave 3, the Vera X\'s keyboard types, its pointer is where the mouse is, and what it asks of a PC tool isn\'t shown' : 'FAILED' + (c.fail ? ' (' + c.fail + ')' : '') + '; its console:\n' + c.text));
    }
    if (!ok) process.exit(1);
  }
  if (port) serve(out, port);
}

if (require.main === module) main(process.argv.slice(2));
module.exports = { build, bundle, checkKeys };
