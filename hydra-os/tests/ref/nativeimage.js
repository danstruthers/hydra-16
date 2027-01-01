// ****************************************************************************
// nativeimage.js: the compiler of hylang's native functions as it's built (obj/modules/native.bin), run on a 65C02 alone with a kernel
// made up here: quick enough for thousands of programs, each compared with what native.js, its reference, makes of it (suites/native.js)
//
// Usage: node nativeimage.js [-c] [-n] FILE ... | '=TEXT'        -c: with the checks; -n: only looked at, to be ordinary hylang
//        node nativeimage.js --fuzz HOW MANY FROM [-c] [-n] [-i]       nativefuzz.js's programs; -i: a form at a time, as at the prompt
//        node nativeimage.js --damaged HOW MANY FROM [-c]              ... spoilt (nativecases.js)
//        node nativeimage.js --limits
// From Node: { run, same, typed, fuzz, damaged, limits } = require('./nativeimage.js')
'use strict';
const fs = require('fs');
const path = require('path');
const { createCpu } = require('../../../base/sim/lib/cpu65c02.js');
const native = require('./native.js');
const cases = require('./nativecases.js');
const { program } = require('./nativefuzz.js');

const WINDOW = 0xA000, BANK = 0x4000, RAM = 0x8000, RAMBANK = 0x2000, ROM1 = 10;      // (ROM1: what its first bank's number is here)
const HX = { DATA: 12, TO: 14, SIZE: 16, BSS: 18, BSIZE: 20, MAIN: 24 };               // (Where its header has them: base/sdk/asm's hyx2.inc)
const KERNEL = { 0xF8C0: 'open', 0xF8C3: 'create', 0xF8C6: 'close', 0xF8C9: 'read', 0xF8CC: 'write', 0xF8CF: 'seek', 0xF8D2: 'stat', 0xF8DE: 'remove', 0xF89C: 'banks', 0xF89F: 'free', 0xF830: 'exits', 0xF803: 'errstr' };
const E_NOENT = 2, E_NOMEM = 12;
let image = null;
const load = () => image || (image = fs.readFileSync(path.join(__dirname, '..', '..', 'obj', 'modules', 'native.bin')));
// The number in the files it saves (tools/nativeid.js)
function id() {
  const m = /^al ([0-9A-F]+) \.native_id$/m.exec(fs.readFileSync(path.join(__dirname, '..', '..', 'obj', 'modules', 'native', 'native.lbl'), 'latin1').replace(/\r/g, ''));
  return load().readUInt16LE(parseInt(m[1], 16) - WINDOW);
}

// The command native with args.  opt: files ({ name: { data, time, error } }, changed as it runs), stdin (a Buffer), room (the most a file it
// writes can have; the kernel's error then is 40), nocreate (an error: no file can be made), short (the most one READ gives), banks (the RAM banks
// there are).  OUT: { code, out (a Buffer), err, files, cycles, stack (the lowest the processor's came to) }
function run(args, opt = {}) {
  const img = load(), at = o => img.readUInt16LE(o), M = new Uint8Array(65536).fill(0xA5, 2, RAM), banks = [null, new Uint8Array(RAMBANK)], files = opt.files || {};
  const rom = [0, 1].map(k => Uint8Array.from({ length: BANK }, (_, i) => img[k * BANK + i] || 0));
  const fds = [{ data: opt.stdin || Buffer.alloc(0), p: 0 }, { out: [] }, { out: [] }];
  let stack = 255, code = null;
  const wrong = what => { throw new Error('native: ' + what + ' at $' + cpu.PC.toString(16) + ', ROM bank ' + M[1]); };
  const bank = () => banks[M[0]] || wrong('RAM bank ' + M[0]);
  const rd = a => a < RAM ? M[a] : a < WINDOW ? bank()[a - RAM] : a < 0xE000 ? (rom[M[1] - ROM1] || wrong('ROM bank'))[a - WINDOW] : M[a];
  const wr = (a, v) => { if (a < RAM) M[a] = v; else if (a < WINDOW) bank()[a - RAM] = v; else wrong('a write at $' + a.toString(16)); };
  const cpu = createCpu({ rd, wr, pushed: s => { if (s < stack) stack = s; } });
  M[0] = 1; M[1] = ROM1;
  M.set(img.subarray(at(HX.DATA) - WINDOW, at(HX.DATA) - WINDOW + at(HX.SIZE)), at(HX.TO));
  M.fill(0, at(HX.BSS), at(HX.BSS) + at(HX.BSIZE));
  const list = Buffer.from([...args, ''].join('\0') + '\0', 'latin1'), put = 0x7F00;    // (Its arguments: past its BSS)
  M.set(list, put); M[2] = put & 255; M[3] = put >> 8;
  cpu.PC = at(HX.MAIN); cpu.S = 255;
  const word = a => M[a] | M[a + 1] << 8, string = a => { let s = ''; for (; rd(a); a++) s += String.fromCharCode(rd(a)); return s; };
  const long = (a, v) => { for (let i = 0; i < 4; i++) wr(a + i, v >>> 8 * i & 255); };
  const back = (error, v = 0x5577) => {                      // (From a call of the kernel's: C and .A, or .A and .X a number; the rest anything)
    cpu.P = cpu.P & 0xFE | (error ? 1 : 0); cpu.A = (error || v) & 255; cpu.X = v >> 8 & 255; cpu.Y = 0x55;
    cpu.PC = word(0x101 + cpu.S) + 1; cpu.S += 2;
  };
  const kernel = {
    open(r0) { const f = files[string(r0)]; if (!f || f.error) return back(f ? f.error : E_NOENT); if (cpu.A & 0x10) f.data = Buffer.alloc(0); fds.push({ f, p: 0 }); back(0, fds.length - 1); },
    create(r0) { if (opt.nocreate) return back(opt.nocreate); fds.push({ f: files[string(r0)] = { data: Buffer.alloc(0), time: 0 }, p: 0 }); back(0, fds.length - 1); },
    close() { fds[cpu.A] = null; back(0); },
    read(r0, r1) {
      const d = fds[cpu.A] || wrong('a read of file ' + cpu.A), from = d.f ? d.f.data : d.data, n = Math.min(r1, from.length - d.p, opt.short || r1);
      for (let i = 0; i < n; i++) wr(r0 + i, from[d.p + i]);
      d.p += n; back(0, n);
    },
    write(r0, r1) {
      const d = fds[cpu.A] || wrong('a write of file ' + cpu.A), b = Buffer.from(Array.from({ length: r1 }, (_, i) => rd(r0 + i)));
      if (d.out) { d.out.push(b); return back(0, r1); }
      if (opt.room !== undefined && d.p + r1 > opt.room) return back(40);
      d.f.data = Buffer.concat([d.f.data.subarray(0, d.p), b, d.f.data.subarray(d.p + r1)]); d.p += r1; back(0, r1);
    },
    seek(r0, r1) { const d = fds[cpu.A], v = r0 | r1 << 16; d.p = [0, d.p, d.f.data.length][cpu.X] + v; back(0); },
    stat(r0, r1) { const f = files[string(r0)]; if (!f || f.error) return back(f ? f.error : E_NOENT); long(r1 + 40, f.data.length); long(r1 + 44, f.time || 0); back(0); },
    remove(r0) { delete files[string(r0)]; back(0); },
    banks() { const n = cpu.A; if (banks.length + n > (opt.banks || 48) + 1) return back(E_NOMEM); for (let i = 0; i < n; i++) banks.push(new Uint8Array(RAMBANK).fill(0xA5)); back(0, banks.length - n); },
    free() { for (let i = 0; i < cpu.X; i++) banks[cpu.A + i] = null; back(0); },
    exits() { code = cpu.A; },
    errstr(r0) { Buffer.from('error ' + cpu.A + '\0').forEach((b, i) => wr(r0 + i, b)); back(0); },
  };
  for (let k = 0; code === null; k++) {
    if (cpu.PC < 0x200 || k > 4e8) wrong('lost');
    if (cpu.PC >= 0xE000) kernel[KERNEL[cpu.PC] || wrong('no such call')](word(2), word(4)); else cpu.step();
  }
  return { code, out: Buffer.concat(fds[1].out), err: Buffer.concat(fds[2].out).toString('latin1'), files, cycles: cpu.cyc, stack };
}

// What hylang is given, in parts: the texts put together (where one ends and the next begins doesn't matter), and after each that
// wants them, its bytes
function parts(b) {
  const list = [''];
  for (let p = 0; p < b.length;) {
    const n = b.readUInt16LE(p), t = b.toString('latin1', p + 2, p + 2 + n), m = /\(native\.(?:piece|state)(?: \d+)* (\d+)\)\n$/.exec(t);
    p += 2 + n;
    if (!n) { if (p < b.length) list.push((b.length - p) + ' bytes past the end'); break; }
    list[list.length - 1] += t;
    if (m) { list.push(b.toString('hex', p, p + +m[1]), ''); p += +m[1]; }
  }
  return list;
}
function differ(want, got) {
  const a = parts(want), b = parts(got), i = [...a, ''].findIndex((x, k) => x !== (b[k] === undefined ? '' : b[k]));
  if (i < 0 && a.length === b.length) return '';
  const x = a[i] || '', y = b[i] || '', j = [...x + ' '].findIndex((c, k) => c !== y[k]), s = Math.max(0, j - 40) & ~1;
  return 'part ' + i + ', from ' + s + ': the reference ' + x.slice(s, j + 60) + '   it ' + y.slice(s, j + 60) + (i ? '   after ' + a[i - 1].slice(-60) : '');
}
// The mistake it gives hylang, or null
const refusal = out => { const m = /\(error "((?:[^"\\]|\\.)*)" :inval\)/.exec(out.toString('latin1')); return m && m[1].replace(/\\(.)/g, '$1'); };
function judge(want, why, r) {
  const its = refusal(r.out);
  return { why, r, bad: why ? (its === why ? '' : 'the reference: ' + why + '; it: ' + (its || 'compiled')) : r.code ? 'the reference compiles it; it: ' + (its || r.err) : differ(want, r.out) };
}
const refused = f => { try { return [f(), '']; } catch (e) { if (!(e instanceof native.Refuse)) throw e; return [null, e.message]; } };

// Files ([{ name, text }]), compiled by both.  opt: check, plain.  OUT: { bad: how they differ, '' if they don't; why: what was refused; r: run's }
function same(files, opt = {}) {
  const [want, why] = refused(() => new native.Unit({ check: opt.check }).add(files).stream(opt));
  const F = Object.fromEntries(files.map(f => [f.name, { data: Buffer.from(f.text, 'latin1'), time: 1 }]));
  return judge(want, why, run(['-p' + (opt.check ? 'c' : '') + (opt.plain ? 'n' : ''), ...files.map(f => f.name)], { files: F }));
}
// A text typed at the prompt after those before it, state what's known of them (null: none).  OUT: same's, and state: after it
function typed(state, text, opt = {}) {
  let u = null;
  const [want, why] = refused(() => { u = state ? native.Unit.from(state, { check: opt.check }) : new native.Unit({ check: opt.check, inc: true }); u.add([{ name: '', text }]); return u.stream(); });
  const r = run(['-pi' + (opt.check ? 'c' : '')], { stdin: Buffer.concat([state || Buffer.alloc(0), Buffer.from('\0' + text, 'latin1')]) });
  return Object.assign(judge(want, why, r), { state: why ? state : u.state() });
}

// Many of them.  OUT: { same, refused, bad: [what differed ...], cycles, stack }
function tally(list) {
  const t = { same: 0, refused: 0, bad: [], cycles: 0, stack: 255 };
  for (const [name, f] of list) {
    let v;
    try { v = f(); } catch (e) { v = { bad: e.message, why: '', r: { cycles: 0, stack: 255 } }; }
    if (v.bad) t.bad.push(name + ': ' + v.bad); else if (v.why) t.refused++; else t.same++;
    t.cycles += v.r.cycles; t.stack = Math.min(t.stack, v.r.stack);
  }
  return t;
}
const numbers = (n, from) => Array.from({ length: n }, (_, i) => from + i);
function fuzz(n, from, opt = {}) {
  if (!opt.typed) return tally(numbers(n, from).map(k => [k, () => same([{ name: 'a.hl', text: program(k).text }], opt)]));
  return tally(numbers(n, from).flatMap(k => {
    const { text, R } = program(k, true), lines = text.trim().split('\n'), again = lines.filter(l => /^\(native \{/.test(l) && !R(3));   // (Some defined again)
    let state = null;
    return [...lines, ...again].map((l, i) => [k + ' line ' + (i + 1), () => { const v = typed(state, l, opt); state = v.state; return v; }]);
  }));
}
const damaged = (n, from, opt) => tally(numbers(n, from).map(k => [k, () => same([{ name: 'a.hl', text: cases.damaged(k) }], opt)]));
const limits = opt => tally(Object.entries(cases.LIMITS).flatMap(([name, [f, ns]]) => ns.map(n => [name + ' ' + n, () => same([{ name: 'a.hl', text: f(n) }], opt)])));

module.exports = { run, same, typed, fuzz, damaged, limits, tally, refusal, id };

if (require.main === module) {
  const a = process.argv.slice(2), has = f => a.includes(f), opt = { check: has('-c'), plain: has('-n'), typed: has('-i') }, [n, from] = a.filter(x => /^\d+$/.test(x)).map(Number);
  const many = has('--fuzz') ? fuzz(n || 100, from || 1, opt) : has('--damaged') ? damaged(n || 100, from || 1, opt) : has('--limits') ? limits(opt) : null;
  if (many) {
    console.log(many.same + ' the same, ' + many.refused + ' refused the same, ' + many.bad.length + ' not; ' + Math.round(many.cycles / (many.same + many.refused || 1)) + ' cycles each, the stack down to $' + many.stack.toString(16));
    for (const b of many.bad.slice(0, 9)) console.log('  ' + b.slice(0, 600));
    process.exitCode = many.bad.length ? 1 : 0;
  } else {
    const files = a.filter(x => !/^-/.test(x)).map(f => f[0] === '=' ? { name: 'a.hl', text: f.slice(1) } : { name: path.basename(f), text: fs.readFileSync(f, 'latin1') });
    const v = same(files, opt);
    console.log(v.bad || (v.why ? 'refused the same: ' + v.why : 'the same: ' + v.r.out.length + ' bytes for hylang') + '; ' + v.r.cycles + ' cycles');
    process.exitCode = v.bad ? 1 : 0;
  }
}
