// ****************************************************************************
// events.js - the events' tests, in every language that has them (docs/design/plans/EVENTLIB.md): their rules, by programs
// made at random and held to a model (../evfuzz.js); everything's turn; the files, the limits, the errors; thousands of
// events, and nothing lost; what each costs; the C library's (tests/ram/t_event); the samples.  Their programs are in
// ../events.  (Each language's suite has its own of them too: bevents, fevents, hyevents ...; the kernel's wait is fdwait.)
// (../tests.js takes them in; what an entry has is told there)
'use strict';
const fs = require('fs');
const path = require('path');
const { hylangCard } = require('../lib/common.js');
const evfuzz = require('../evfuzz.js');

const HERE = path.join(__dirname, '..', '..');
const program = n => fs.readFileSync(path.join(__dirname, '..', 'events', n));
const own = (...names) => Object.fromEntries(names.map(n => [n, program(n)]));

// A pause of about n seconds in what's typed, for a program to start in, or a time of its own to come
const pause = n => '\u0100'.repeat(2 * n);

// The random programs, in lang: count of them from seed (EVFUZZ='SEED COUNT': others), what each prints and what it should
const fuzz = (name, lang, ext, count) => ({
  name, what: 'the events held to a model of them (tests/evfuzz.js), in ' + lang + ': ' + count + ' programs made at random, each run by the model too: handlers and any source\'s, signals made in handlers, timers, again and again and cancelled, off, stop, errors and who has them (BASIC\'s: ON, STOP, OFF and GOSUB 0, handlers in handlers); what each handler was given, in what order',
  init: 't_rc', cycles: 4000e6,
  get machine() {
    const [seed, n] = (process.env.EVFUZZ || '1 ' + count).split(' ').map(Number);
    const progs = lang === 'basic' ? evfuzz.basicPrograms(seed, n) : evfuzz.programs(seed, n), files = {};
    this.parts = [];                                         // (40 to a file: a program of BASIC's is all in its memory)
    for (let i = 0; i < progs.length; i += 40) { const p = progs.slice(i, i + 40); files['f' + this.parts.push(evfuzz.expected(p)) + '.' + ext] = Buffer.from(evfuzz[lang](p)); }
    return { sd: hylangCard(name, files), input: '\u0101cd /sd/0\r' + Object.keys(files).map(f => '\u0101' + lang + ' ' + f + '; echo part done $status\r').join('') + '\u0101echo end\r' };
  },
  get expect() { return END; },
  check(m, out) {
    const said = out.split('\npart done').map(t => new Map(t.split('\n').map(l => l.trimEnd()).filter(l => /^p \d+:/.test(l)).map(l => [l.slice(0, l.indexOf(':')), l])));
    const want = this.parts.flatMap((p, k) => p.map((w, i) => [w, (said[k] || new Map()).get('p ' + i)])), bad = want.filter(([w, g]) => w !== g);
    return bad.slice(0, 3).map(([w, g]) => 'wanted  ' + w + '\n    but was ' + g).concat(bad.length > 3 ? [bad.length + ' of ' + want.length + ' differ'] : []);
  }
});

// Files on the card, and lines at rc there
const at = (name, what, files, lines, more) => ({
  name, what, init: 't_rc',
  get machine() { return { sd: hylangCard(name, files), input: '\u0101cd /sd/0\r' + lines.map(([l, keys = '']) => '\u0101' + l + '\r' + keys).join('') }; },
  ...more
});

const KEYS = 'abcdefghijklmnopqrstuvwxyz'.repeat(4);
const ARROWS = '\x1b[A\x1b[B\x1b[A'.repeat(5);

// A check: what's there is like each of these, each after the one before it (the times in it are the machine's)
const like = list => (m, out) => {
  let at = 0;
  for (const r of list) { const g = out.slice(at).match(r); if (!g) return ['not found (in its turn): ' + r]; at += g.index + g[0].length; }
  return [];
};
const END = ['% echo end\nend\n%'];                          // (The last line of those that have such a check)

// evcost's: the benchmarks run (sdcard/bench/events.*), and the most cycles each event may take: about a sixth more than it
// did (2026-12-28, hylang 2026-12-29; sim/measure/evbench.js measures them all), so that a change that slows one is seen
const COST = {
  hylang: { burst: 21200, unasked: 10700, wide: 42700, timed: 52000, waits: 120000 },
  forth: { round: 2900, burst: 1850, wide: 6600, chain: 2000 },
  basic: { round: 4200, burst: 5750, wide: 6050, chain: 3550 }
};
const EXT = { hylang: 'hl', forth: 'fs', basic: 'bas' };

const TEXT = 'Every byte of it comes, in order.\n'.repeat(120);

// What evtables says, and evtablesg
const TABLES = [
  'turns: {{:a 0} {:b 1} {:a 2} {:b 3} {:a 4}}',
  'inside: {{:in 1} {:b 3} :out {:in 2} :out {:a 4}}',
  'own: {{:go 1} {:go 2} {:too 2} {:go 5} {:too 5} :back {:too 1}}',
  'error inside: {{:caught "inner"} {:data 7} {:next 7}}',
  'stopped: {0 {:second 0} 1 {:second 1} 2 {:second 2}}',
  'the rest: {3 {:second 3}}',
  'stopped inside: {9 {:second 9} 1 {:second 1} 2 {:second 2} :stopped-in}',
  'and then: {3 {:second 3} 4 {:second 4}}',
  'three 0: {1 2 3 1 2 3 NIL NIL}',
  'three 1: {1 2 3 2 3 NIL NIL}',
  'three 2: {1 3 1 3 NIL NIL}',
  'three 3: {1 2 3 2 3 NIL NIL}',
  'three 4: {1 2 3 :default 1 2 3 NIL NIL}',
  'three 5: {1 2 3 3 NIL NIL}',
  'three 6: {1 2 3 "three" 1 2 3 "three"}',
  'changed: {:a :b}',
  'sources: {{:to NIL} 1 1 1 {:to NIL} 2 2 2 {:to NIL} 3 3 3 {:to NIL} 4 4 4 {:to NIL} 5 5 {:to NIL} 6 6 {:to NIL} 7 7 {:to NIL} 8 8 {:to NIL} 9 9 {:to NIL} 10 10 {:to NIL} 11 {:to NIL} 12 12 12 {:to NIL} 13 13 13}',
  'events: {"\\"n\\"" ":n" "7" "7" "7" "7" "\\"m\\""}',
  'none: NIL',
  'timers: {0 1 2 3 :every 4 :mid :new 5 6 :every 8 9 :every}',
  'a while: T {:soon}',
  'a timer\'s error: {{T :time "late" :io}}',
  'nothing: NIL',
  'its own {6 "s"}',
  'scope: {{:a 4} {:own {6 "s"}}}',
  'a copy: NIL',
  'the first: {{:a 1}}',
  'thawed: {{:c 3}}',
  'Error: That isn\'t an events table (new-events)',
  'tables done'
].join('\n') + '\n';
const GC = ['{1 "one"}', '{1 "two"}', '{:z "none"}', '{:b "one" "more"}', '{1 1}', '1', '{1 3}', '3', '{:soon "er"}', ':tick', ':tick', ...Array(5).fill('T T T'), 'gc done'].join('\n') + '\n';

module.exports = {
  tests: [
    fuzz('evfuzzhl', 'hylang', 'hl', 120),
    fuzz('evfuzzfs', 'forth', 'fs', 120),
    fuzz('evfuzzba', 'basic', 'bas', 200),
    at('evturns', 'everything has its turn: a handler that signals itself again and again, for ever, a timer of a tenth of a second and a key, in each language: the timer comes and the key does, both while there\'s always a signal more (each once kept them out)',
      own('turns.hl', 'turns.fs', 'turns.bas'),
      [['hylang turns.hl', pause(8) + 'k'], ['forth turns.fs', pause(6) + 'k'], ['basic turns.bas', pause(4) + '\x1bOP'], ['echo end']],
      { cycles: 2000e6, expect: ['go\nover T T 1\n', 'go\nover-1 -1 1 \n', 'go\nover-1 -1  1 \n'] }),
    at('evtables', 'hylang\'s events, where native code that changes its lists in place could go wrong: two tables by turns, one\'s run inside the other\'s, the same table\'s in its own, an error in it; stopped, with more to come; handlers taken away and put on while their event\'s given; sources and events of every kind, what\'s equal the same one; timers in their order, one made and some cancelled in others, every\'s turns, one 11 days off; a timer\'s error; a table signalled in from a closed scope, copied, thawed',
      own('tables.hl'), [['hylang tables.hl', pause(20)], ['echo end']], { cycles: 1200e6, expect: [TABLES] }),
    { name: 'evtablesg', what: 'the events\' native code with a collection before every allocation (what hylang -g sets, once the library\'s there: poked): an event\'s handlers, one taken away, its default; what waits thinned while a round\'s given, as a page does it; timers; and that a wait\'s the look\'s, asleep',
      init: 't_rc', cycles: 5000e6, expect: [GC],
      get machine() {
        const gc = /^al ([0-9A-F]{6}) \.gc_stress\s*$/m.exec(fs.readFileSync(path.join(HERE, 'obj', 'modules', 'hylang', 'hylang.lbl'), 'latin1'));
        if (!gc) throw new Error('hylang.lbl: no gc_stress');
        return { sd: hylangCard('evtablesg', { 'gc.hl': '(def {gc-on} ' + parseInt(gc[1], 16) + ')\n' + program('gc.hl') }), input: '\u0101cd /sd/0\r\u0101hylang gc.hl\r' + pause(60) + '\u0101echo end\r' };
      } },
    at('evready', 'HyForth\'s events of files (ev-ready, ev-buf) and sh-open: a command\'s lines as they come, a timer meanwhile; await-event for one, its time over, its data, its end; three commands\' output at once, every byte; two handlers of one file, and taken away; the stack as it was',
      { ...own('ready.fs'), text: TEXT }, [['forth ready.fs'], ['echo end']],
      { cycles: 600e6, expect: ['<one\n><two\n>end\ntimer: -1 0 \n200 ms: 0 0 \nthen: -1 late\nand: -1 0 \nsums: 17490 ' +
        ([...TEXT].reduce((n, c) => n + c.charCodeAt(0), 0) & 65535) + ' 108 0 \nab: both once, then neither\nready: done, 0 \n'] }),
    at('evlater', 'BASIC\'s SIGNAL("name") ON with no handler yet: the signal\'s kept, those after it have their turn, and its handler has it once there is one (it was a jump to nowhere: the program ended there without a word)',
      own('later.bas'), [['basic later.bas; echo status $status']], { cycles: 200e6, expect: ['\na\nb\nh38\nc\nh37\nd\nstatus'] }),
    at('evlimits', 'one more than there\'s room for: HyForth\'s 24 handlers, 31 signals, 16 timers, BASIC\'s 16 signals, 24 events; each refused, and those there as they were; an error in a handler, the run\'s or its ev-error\'s, or ON ERROR\'s; runs in handlers, three deep; the stack as it was',
      own('limits.fs', 'limits.bas'), [['forth limits.fs'], ['basic limits.bas'], ['echo end']],
      { cycles: 600e6, expect: ['handlers: 24 0 24 \nsignals: 31 -1 0 \ntimers: 16 -1 0 \nerror: -99 0 \ncaught -99 3 1 0 \n3 3 3 0 \n',
        'queued 17 refused 7 \ngiven 16  16\nevents, refused 7 \nin a handler 11 \n'] }),
    at('evsoakhl', 'hylang\'s events by the thousand: 4,000 signals, and no RAM bank more in use; forty timers made in no order, ten cancelled, the rest by their time; 300 handlers made and dropped; 104 keys in one burst, none lost, in their order',
      own('soak.hl'), [['hylang soak.hl', pause(120) + KEYS + '.'], ['echo end']],
      { cycles: 3000e6, expect: ['signals: 4000 48000 0\ntimers: 30 T\nhandlers: NIL\ntype\nkeys: 104 ' + KEYS + '\n'] }),
    at('evsoakfs', 'HyForth\'s events by the thousand: 60,000 signals, its 16 timers filled five times, 500 handlers made and dropped, 104 keys in one burst, none lost, in their order; the stack as it was',
      own('soak.fs'), [['forth soak.fs', pause(40) + KEYS + '.'], ['echo end']],
      { cycles: 1500e6, expect: ['signals: 60000 20880 0 \ntimers: 80 0 \nhandlers: 500 0 \ntype\nkeys: 104 ' +
        [...KEYS].reduce((n, c) => (n * 3 + c.charCodeAt(0)) & 65535, 0) + ' 0 \n'] }),
    at('evsoakba', 'BASIC\'s events by the thousand: 21,000 signals, their strings more than the memory holds; a timer that keeps its count while a loop works with strings; fifteen arrow keys in one burst, none lost',
      own('soak.bas'), [['basic soak.bas', pause(100) + ARROWS + '\x1bOP'], ['echo end']],
      { cycles: 1500e6, expect: ['signals: 21000 \ntimer: 40 in 2 seconds, or a little more-1 \ntype\nkeys: 10  5 \n'] }),
    {
      name: 'evcost', what: 'what an event costs in each language (sdcard/bench/events.*): a signal and its handler, one by one and twenty at a time, one nobody asked for, one among many handlers, one that makes the next, a timer; each in no more cycles than its budget',
      init: 't_rc', cycles: 3000e6, sdcard: true,
      machine: { input: Object.keys(COST).map(l => '\u0101' + l + ' /sd/0/bench/events.' + EXT[l] + ' ' + Object.keys(COST[l]).join(' ') + '\r').join('') + '\u0101echo end\r' },
      expect: Object.keys(COST).map(l => 'ev ' + l + ' done\n'),
      check(m, out) {
        const bad = [];
        for (const [l, most] of Object.entries(COST)) for (const [n, max] of Object.entries(most)) {
          const g = out.match(new RegExp('^ev ' + l + ' ' + n + ' +(\\d+) +(\\d+) *$', 'm'));
          const each = g ? Math.round(g[2] / 200 * m.clock * 1e6 / g[1]) : NaN;
          if (!(each <= max)) bad.push(l + '\'s ' + n + ': ' + each + ' cycles an event (budget ' + max + ')');
        }
        return bad;
      }
    },
    {
      name: 'cevents', what: 'the C library\'s events (event.h: tests/ram/t_event), on hy_fd_wait and hy_read_now: signals in order, a full queue, a run\'s end and what\'s left for the next; timers by their time, again and again with no drift, cancelled, too many, too long; pipes, their ends, several at once, a bad fd; everything\'s turn beside a function that signals itself; ev_run\'s own time; keys',
      init: 't_rc', cycles: 600e6, area: ['c'],
      pc: { files: { 't_event.hyx': () => fs.readFileSync(path.join(HERE, 'obj', 'tests', 't_event.hyx')) } },
      machine: { input: '\u0101cp /pc/t_event.hyx /ram/t_event\r\u0101/ram/t_event\r' + pause(20) + 'abcq\u0101echo end\r' },
      expect: ['type abcq\n', 't_event: PASS'],
      check: (m, out) => out.split('\n').filter(l => l.startsWith('not ok'))
    },
    {
      name: 'evsampc', what: 'the events\' samples in C and assembly: stamp, a pipe\'s lines with their times, the space bar\'s line and a word when nothing comes, all at once; q ending it before its input; either, keys and seconds, and as built on the Hydra itself',
      init: 't_rc', cycles: 900e6, sdcard: true,
      machine: { input: '\u0101{echo one; sleep 1; echo two; sleep 4; echo three} | /sd/0/sample/c/stamp 2\r' + pause(2) + ' ' +
        '\u0101{echo a; sleep 5; echo b} | /sd/0/sample/c/stamp; echo ended\r' + pause(3) + 'q' +
        '\u0101/sd/0/sample/either\r' + pause(6) + 'hi' + pause(4) + 'q' +
        '\u0101as /sd/0/sample/as/either.s /ram/either; cmp /ram/either /sd/0/sample/either; echo cmp $status\r\u0101echo end\r' },
      expect: END,
      check: like([/ +0\.\d {2}one\n +1\.\d {2}two\n {2}------\n +\(nothing for 2 seconds\)\n +5\.\d {2}three\n3 lines in 5\.\d seconds\n/, /a\n1 lines in \d\.\d seconds\nended\n/, /\n\.+hi\.+\n/, /cmp\n%/])
    },
    {
      name: 'evsamples', what: 'the events\' samples in hylang, HyForth and BASIC (sdcard/sample/events), each run with keys typed: a stopwatch, commands side by side, a game of quickness written as a story, a long job in pieces, a metronome, a command\'s lines with their times, traffic lights, a snake',
      init: 't_rc', cycles: 4000e6, sdcard: true,
      machine: { input: [
        ['hylang', 'stopwatch.hl', pause(12) + ' ' + pause(4) + 'l' + pause(1) + ' ' + pause(1) + 'q'],
        ['hylang', 'jobs.hl', ''],
        ['hylang', 'react.hl 2', pause(6) + ('x' + pause(1)).repeat(20) + 'q\r'],
        ['hylang', 'primes.hl 2000', pause(4) + 'p'],
        ['forth', 'metro.fs', pause(10) + '+' + pause(5) + '3' + pause(5) + ' ' + pause(1) + 'q'],
        ['forth', 'stamp.fs', ''],
        ['basic', 'lights.bas', pause(4) + '\x1bOP' + pause(12) + '\x1b[21~'],
        ['basic', 'snake.bas', pause(4) + '\x1b[A']
      ].map(([l, f, keys]) => '\u0101' + l + ' /sd/0/sample/events/' + f + '; echo ended\r' + keys).join('') + '\u0101echo end\r' },
      expect: END,
      check: like([/lap 1: \d\.\d\n[\d. ]*= \d\.\d\nended/, /2: quick\n[^]*?3: between\n[^]*?1: slow\n[^]*?3: last\n[^]*?0 left\nall done\nended/,
        /1: wait for it \.\.\.\n[^]*?2: wait for it \.\.\.\n[^]*?(?:none|the best of \d: \d+ ms)\nended/, /the last one: \d+\n[^]*?303 primes up to 2000\nended/,
        /ONE tick tick tick[^]*?110 a minute[^]*?ONE tick tick \n[^]*?\nended/, /0\.\d{3} \| one\.+\n1\.\d{3} \| two\.+\n3\.\d{3} \| three\.*\n[^]*?status 0\n[^]*?ended/,
        /green[^]*?\(wait\)[^]*?yellow\n[^]*?red *\n *walk on\n[^]*?walk off\n[^]*?Crossed: 1 \nended/, /The end\.  Stars: \d+ \nended/])
    },
  ]
};
