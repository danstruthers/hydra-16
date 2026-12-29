// ****************************************************************************
// evfuzz.js - the events, held to a model of them (docs/design/plans/EVENTLIB.md): programs made at random, each run here by the
// rules (EVENTS.md's), and on the Hydra by the language, which must say the same.  programs(seed, count) is count of them: what's
// asked for first, then what's signalled and timed, a run, and after it perhaps more and another; each handler a list of things to do.
// hylang(progs) and forth(progs) write the same ones in each language; basicPrograms and basic are the BASIC's, whose handlers
// run at once, between statements, by rules of their own (STOP keeps, OFF drops).  Every one prints a line,
//   p N: what each handler jotted, in order
// and expected(progs) is what they should be.  The tests are evfuzzhl, evfuzzfs and evfuzzba (suites/events.js); EVFUZZ='SEED COUNT'
// in the environment has them run others, or more.
//   Timers are whole steps of two seconds apart, so that what a slow language does between them changes nothing, and two
// that come at one step come in the order they were made (HyForth waits a tick before each, so that they aren't made in
// one; a program with two made at different steps for the same one isn't used).  What the model doesn't say (a run inside a handler, awaits, notes,
// keys) has tests of its own.
'use strict';

const SOURCES = 4, EVENTS = 4;                                // (Sources 1 to 4, and 0: any; events 0 to 3)
const STEP = 2;                                               // (Seconds)
const MOST = 60;                                              // (Events a run gives at most: a program that goes on longer isn't used)

function random(seed) {                                       // (mulberry32)
  return () => { seed = (seed + 0x6D2B79F5) | 0; let t = Math.imul(seed ^ (seed >>> 15), 1 | seed);
    t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t; return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
}

// ---- hylang's and HyForth's

function program(r) {
  const n = k => Math.floor(r() * k), handlers = [];
  const src = () => n(6) ? 1 + n(SOURCES) : 0, own = () => 1 + n(SOURCES), ev = () => n(EVENTS);
  const count = 3 + n(4);
  for (let h = 0; h < count; h++) {
    const does = [];
    for (let k = n(3); k > 0; k--) {
      const w = n(20);
      if (w < 7) does.push({ do: 'signal', src: own(), ev: ev(), data: n(100) });
      else if (w < 10) does.push({ do: 'on', src: src(), ev: ev(), h: n(count) });
      else if (w < 13) does.push({ do: 'off', src: src(), ev: ev() });
      else if (w < 15) does.push({ do: 'after', wait: 1 + n(3), h: n(count) });
      else if (w < 16) does.push({ do: 'stop' });
      else if (w < 18) does.push({ do: 'cancel', timer: n(3) });
      else if (w < 19 && k === 1) does.push({ do: 'error' });
      else if (w < 20) does.push({ do: 'pass', src: own(), ev: ev() });         // (Its data on)
    }
    handlers.push(does);
  }
  const lines = [];
  for (let k = 2 + n(6); k > 0; k--) lines.push({ do: 'on', src: src(), ev: ev(), h: n(count) });
  if (!n(4)) lines.push({ do: 'onerror', src: src(), h: n(count) });
  for (let k = 1 + n(6); k > 0; k--) lines.push({ do: 'signal', src: own(), ev: ev(), data: n(100) });
  let timers = 0;
  for (let k = n(5); k > 0; k--, timers++) lines.push(n(4) ? { do: 'after', wait: 1 + n(4), h: n(count), keep: timers }
    : { do: 'every', wait: 1 + n(3), times: 1 + n(3), h: n(count), keep: timers });
  for (let k = n(3); k > 0; k--) lines.push(n(2) ? { do: 'off', src: src(), ev: ev() } : { do: 'cancel', timer: n(3) });
  lines.push({ do: 'run' });
  if (n(2)) {
    for (let k = 1 + n(3); k > 0; k--) lines.push({ do: 'signal', src: own(), ev: ev(), data: n(100) });
    lines.push({ do: 'run' });
  }
  return { handlers, lines };
}

// What a program jots, by the rules; null: too long to use (or more than HyForth's tables hold)
function run(p) {
  let on = [], queue = [], timers = [], last = 0, now = 0, stopped = false, given = 0, over = false;
  const kept = {}, jots = [], ERR = 'error';
  const matching = (src, ev) => on.filter(o => o.ev === ev && (o.src === src || o.src === 0));
  const later = (wait, h, every, times) => { const t = { at: now + wait, id: ++last, born: now, h, every, times }; timers.push(t); if (timers.length > 14) over = true; return t.id; };
  function act(a, data) {
    if (a.do === 'on') { on.push({ src: a.src, ev: a.ev, h: a.h, id: ++last }); if (on.length > 22) over = true; }
    else if (a.do === 'onerror') on.push({ src: a.src, ev: ERR, h: a.h, id: ++last });
    else if (a.do === 'off') on = on.filter(o => !(o.ev === a.ev && o.src === a.src));
    else if (a.do === 'signal' || a.do === 'pass') { queue.push({ src: a.src, ev: a.ev, data: a.do === 'pass' ? data : a.data }); if (queue.length > 28) over = true; }
    else if (a.do === 'after') { const id = later(a.wait, a.h); if (a.keep !== undefined) kept[a.keep] = id; }
    else if (a.do === 'every') kept[a.keep] = later(a.wait, a.h, a.wait, a.times);
    else if (a.do === 'cancel') timers = timers.filter(t => t.id !== kept[a.timer]);
    else if (a.do === 'stop') stopped = true;
    else if (a.do === 'error') throw new Error('E');
  }
  function call(h, src, data) {
    if (++given > MOST) { over = true; stopped = true; return; }
    jots.push(h * 1000 + src * 100 + data);
    for (const a of p.handlers[h]) act(a, data);
  }
  // A handler's error: its source's error event, if that's asked for
  function guarded(src, ev, f) {
    try { f(); }
    catch (e) {
      if (e.message !== 'E' || ev === ERR || !matching(src, ERR).length) throw e;
      queue.push({ src, ev: ERR, data: 0 });
    }
  }
  function events() {
    stopped = false;
    while (!stopped) {
      if (queue.length) {
        const e = queue.shift();
        for (const o of matching(e.src, e.ev)) if (on.includes(o))
          guarded(e.src, e.ev, () => e.ev === ERR ? jots.push(900 + o.h) : call(o.h, e.src, e.data));
      } else if (timers.length) {
        const t = timers.reduce((a, b) => b.at < a.at || (b.at === a.at && b.id < a.id) ? b : a);
        if (timers.some(x => x.at === t.at && x.born !== t.born)) over = true;   // (Which is first: a matter of milliseconds)
        now = Math.max(now, t.at);
        timers = timers.filter(x => x !== t);
        if (t.every && --t.times > 0) timers.push(Object.assign(t, { at: t.at + t.every }));
        guarded('timer', 'time', () => call(t.h, 0, 0));
      } else break;
    }
  }
  for (const l of p.lines) {
    if (l.do !== 'run') { act(l, 0); continue; }
    try { events(); } catch (e) { if (e.message !== 'E') throw e; jots.push(-1); }
    timers = [];                                              // (A run's timers go with it: what's made next begins later)
  }
  return over ? null : jots;
}

function programs(seed, count) {
  const r = random(seed), out = [];
  while (out.length < count) { const p = program(r), jots = run(p); if (jots && jots.length) { p.jots = jots; out.push(p); } }
  return out;
}
const expected = progs => progs.map((p, i) => 'p ' + i + ':' + p.jots.map(j => ' ' + j).join(''));

// In hylang.  Timers' functions take nothing: a handler's called with source 0, data 0.  A timer that comes again counts
// itself down, then takes itself away (before its handler, as the model has it)
function hylang(progs) {
  const say = { on: a => `(on ${a.src || 'T'} :e${a.ev} h${a.h})`, onerror: a => `(on ${a.src || 'T'} :error (fn {s d} {jot ${900 + a.h}}))`,
    off: a => `(off ${a.src || 'T'} :e${a.ev})`, signal: a => `(signal ${a.src} :e${a.ev} ${a.data})`, pass: a => `(signal ${a.src} :e${a.ev} d)`,
    after: a => (a.keep === undefined ? '' : `(set! {k${a.keep}} `) + `(after ${a.wait * STEP} (fn {} {h${a.h} 0 0}))` + (a.keep === undefined ? '' : ')'),
    every: a => `(do (set! {c${a.keep}} ${a.times}) (set! {k${a.keep}} (every ${a.wait * STEP} (fn {} {do (set! {c${a.keep}} (- c${a.keep} 1)) ` +
      `(if (zero? c${a.keep}) (cancel k${a.keep})) (h${a.h} 0 0)}))))`,
    cancel: a => `(cancel k${a.timer})`, stop: () => '(stop-events)', error: () => '(error "E" :io)', run: () => '(go)' };
  const out = ['(use "events")', '(def {js} NIL)', '(fun {jot x} {do (set! {js} (cons x js)) NIL})', '(def {k0 k1 k2 k3 k4 c0 c1 c2 c3 c4} NIL NIL NIL NIL NIL 0 0 0 0 0)',
    '(def {h0 h1 h2 h3 h4 h5 h6} NIL NIL NIL NIL NIL NIL NIL)',
    '(fun {go} {do (try (run-events) {jot -1}) (events.set events.own 4 NIL)})'];
  progs.forEach((p, i) => {
    p.handlers.forEach((d, h) => out.push(`(set! {h${h}} (fn {s d} {do (jot (+ ${h * 1000} (* s 100) d)) ${d.map(a => say[a.do](a)).join(' ')} NIL}))`));
    out.push('(set! {js k0 k1 k2} NIL NIL NIL NIL)', ...p.lines.map(l => say[l.do](l)), `(do (write "p ${i}:") (each {j (reverse js)} (write " " j)) (print ""))`, '(clear-events)');
  });
  return out.join('\n') + '\n(print "all done")\n';
}

// In HyForth: the handlers deferred words (hN), a timer's their own (tN)
function forth(progs) {
  const say = { on: a => `['] h${a.h} ${a.src || 'true'} e${a.ev} on-event`, onerror: a => `['] x${a.h} ${a.src || 'true'} ev-error on-event`,
    off: a => `${a.src || 'true'} e${a.ev} off-event`, signal: a => `${a.data} ${a.src} e${a.ev} signal`, pass: a => `dup ${a.src} e${a.ev} signal`,
    after: a => `6 ms ['] t${a.h} ${a.wait * STEP * 1000} after ` + (a.keep === undefined ? 'drop' : `k${a.keep} !`),
    every: a => `${a.times} c${a.keep} ! ['] t${a.h} b${a.keep} ! 6 ms ['] a${a.keep} ${a.wait * STEP * 1000} every k${a.keep} !`,
    cancel: a => `k${a.timer} @ cancel`, stop: () => 'stop-events', error: () => '55 throw', run: () => 'go' };
  const out = ['require events.fl', 'require facility.fl', 'decimal', 'create js 200 cells allot  variable #js', ': jot ( x -- ) #js @ cells js + ! 1 #js +! ;',
    'event: e0 event: e1 event: e2 event: e3'];
  for (let k = 0; k < 5; k++) out.push(`variable k${k} variable c${k} variable b${k} : a${k} -1 c${k} +! c${k} @ 0= if k${k} @ cancel then b${k} @ execute ;`);
  for (let h = 0; h < 7; h++) out.push(`defer h${h} : t${h} 0 0 h${h} ; : x${h} 2drop ${900 + h} jot ;`);
  // (A run's timers go with it, its handlers and what's signalled not: each cancelled by its number)
  out.push('variable lo : go [\'] run-events catch if -1 jot then [\'] noop 1 after lo @ ?do i cancel loop ;'.replace("['] noop", "['] never"));
  out.splice(out.length - 1, 0, ': never ;');
  progs.forEach((p, i) => {
    p.handlers.forEach((d, h) => out.push(`:noname ( s d -- ) 2dup swap 100 * + ${h * 1000} + jot ${d.map(a => say[a.do](a)).join(' ')} 2drop ; is h${h}`));
    out.push(`:noname 0 #js ! 0 k0 ! 0 k1 ! 0 k2 ! ['] never 1 after dup lo ! cancel`, ...p.lines.map(l => '  ' + say[l.do](l)), `  ." p ${i}:" #js @ 0 ?do space js i cells + @ 0 .r loop cr clear-events ; execute`);
  });
  return out.join('\n') + '\n.( all done) cr\n';
}

// ---- The BASIC's: SIGNALs, each event's handler run at once unless it's STOPped or OFF, or another handler runs; one signalled
// in a handler after it, in order

function basicProgram(r) {
  const n = k => Math.floor(r() * k), ev = () => n(5), act = inner => {
    const w = n(inner ? 10 : 12);
    if (w < 5) return { do: 'signal', ev: ev(), data: n(100) };
    if (w < 7) return { do: 'on', ev: ev() };
    if (w < 8) return { do: 'off', ev: ev() };
    if (w < 10) return { do: 'stop', ev: ev() };
    return n(3) ? { do: 'handler', ev: ev(), h: n(5) } : { do: 'none', ev: ev() };
  };
  const handlers = [], lines = [];
  for (let h = 0; h < 5; h++) { const d = []; for (let k = n(3); k > 0; k--) d.push(act(true)); handlers.push(d); }
  for (let e = 0; e < 5; e++) if (n(5)) lines.push({ do: 'handler', ev: e, h: n(5) });
  for (let k = 4 + n(12); k > 0; k--) lines.push(act(false));
  return { handlers, lines };
}
function basicRun(p) {
  const evs = [...Array(5)].map(() => ({ state: 'off', h: null })), jots = [];
  let queue = [], inside = false, given = 0, over = false;
  const drop = e => { queue = queue.filter(q => q.ev !== e); };
  function act(a) {
    const e = evs[a.ev], used = e.h !== null || e.state !== 'off';
    if (a.do === 'handler') { if (!used) e.state = 'on'; e.h = a.h; }          // (A new one's ON from the start)
    else if (a.do === 'none') { if (used) { e.h = null; e.state = 'off'; drop(a.ev); } }
    else if (a.do === 'on') e.state = 'on';
    else if (a.do === 'stop') e.state = 'stop';
    else if (a.do === 'off') { e.state = 'off'; drop(a.ev); }
    else if (e.state !== 'off') { queue.push(a); if (queue.length > 16) over = true; }
    if (inside) return;
    for (;;) {
      const i = queue.findIndex(q => evs[q.ev].state === 'on' && evs[q.ev].h !== null);
      if (i < 0 || over) break;
      const [q] = queue.splice(i, 1), h = evs[q.ev].h;
      if (++given > MOST) { over = true; break; }
      jots.push(h * 1000 + q.ev * 100 + q.data);
      inside = true;
      for (const x of p.handlers[h]) act(x);
      inside = false;
    }
  }
  for (const l of p.lines) act(l);
  return over || evs.some(e => e.h === null && e.state === 'on') ? null : jots;
}
function basicPrograms(seed, count) {
  const r = random(seed), out = [];
  while (out.length < count) { const p = basicProgram(r), jots = basicRun(p); if (jots && jots.length > 2) { p.jots = jots; out.push(p); } }
  return out;
}
// (A label for each program's each handler, since a label can't change what it does; an event's number is in its data)
function basic(progs) {
  const say = i => ({ handler: a => `ON SIGNAL("s${a.ev}") GOSUB p${i}h${a.h}`, none: a => `ON SIGNAL("s${a.ev}") GOSUB 0`, on: a => `SIGNAL("s${a.ev}") ON`,
    off: a => `SIGNAL("s${a.ev}") OFF`, stop: a => `SIGNAL("s${a.ev}") STOP`, signal: a => `SIGNAL "s${a.ev}", "${a.ev * 100 + a.data}"` });
  const main = [], subs = [];
  progs.forEach((p, i) => {
    const w = say(i);
    main.push(`j$ = "p ${i}:"`, ...p.lines.map(l => w[l.do](l)), ...[0, 1, 2, 3, 4].map(e => `ON SIGNAL("s${e}") GOSUB 0`), 'PRINT j$');
    p.handlers.forEach((d, h) => subs.push(`p${i}h${h}: j$ = j$ + STR$(${h * 1000} + VAL(EVENT$))`, ...d.map(a => w[a.do](a)), 'RETURN'));
  });
  return [...main, 'PRINT "all done"', 'END', ...subs].join('\n') + '\n';
}

module.exports = { programs, expected, hylang, forth, basicPrograms, basic };

if (require.main === module) {
  const [lang, seed = 1, count = 3] = process.argv.slice(2);
  const progs = lang === 'basic' ? basicPrograms(+seed, +count) : programs(+seed, +count);
  console.log(module.exports[lang](progs) + '\n' + expected(progs).join('\n'));
}
