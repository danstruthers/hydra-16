// ****************************************************************************
// beside.js - the two Gold Diggers side by side: the same keys played in the HyForth game and in the one in hylang, each on a machine of its own, and
// after every tick what a player would see and hear compared (the test gdhsame, hylang.js; and by hand, with more runs or the other board):
//   node games/golddigger/tests/beside.js [--board 1.8D|2.0A] [--keep DIR] [RUN...]        (RUN: ../hylang/prove.js's: w8:600, win20, log1 ...)
// The keys are a log's, an action a tick, which both games can play from in place of the keyboard (gd-show in gdplay.fs; log in hylang/play.hl).
//   What's seen: the whole picture the Vera X makes, 640 by 480 dots in their colours (so the tiles, their colours, the sprites, the score), as the next
// tick begins, when a tick's drawing is over.  When a frame's late the ticks owed for it are run one after another, and not drawn: those aren't pictures of
// their own, and are passed over if either game has them so.  How many were compared is said, and the tests say how many it must be.
//   What's heard: every register the YM2151 is given.  The effects' (channels 4 to 7): each channel's the same, in order, within three ticks of each other
// (a frame that's late in one of them, as HyForth's is when the last gold's taken, puts off what's heard in it by the ticks it owes).  The music's (0 to 3): the
// same tunes, each begun within a tick, the same note for note, but that one may be a few notes longer before the next tune cuts it off: the music keeps the time
// of the frames, which goes on as a level's drawn, and the two games take a different number of frames for that.
'use strict';
const fs = require('fs'), path = require('path'), crypto = require('crypto');
const hyprove = require('../hylang/prove.js');

const MARK = 0x7FFF;                                       // (A byte the hylang program sets: 165 it's ours, 1 a run begins, 2 it's over)
const logs = runs => Object.fromEntries(runs.map((r, i) => ['run' + i + '.log', Buffer.from(r.log)]));
const typed = lines => lines.map(l => '\u0101' + l + '\r').join('');

// ---- The HyForth game: each run shown (gd-show), the tick's variables' addresses printed first
function forth(runs, card) {
  return {
    sd: card(logs(runs)),
    input: '\u0100'.repeat(14) + '\r' + typed(['forth -l', 'include /sd/0/games/lib/golddigger/gd.fs', 'variable tag 23205 tag !', ': .at ." AT " now u. demo u. tag u. ." ." ;', '.at',
      ...runs.map((r, i) => `${r.safe} safe ! s" /sd/0/run${i}.log" ${r.level} ${r.seed} gd-show .gd`), 'bye', 'echo all sho^wn']),
    at: null, task: -1, done: m => /all shown/.test(m.out),
    // The tick now: -1 if nothing's played
    tick(m) {
      if (!this.at) { const k = /AT (\d+) (\d+) (\d+) \./.exec(m.out); if (!k) return -1; this.at = k.slice(1).map(Number); }
      if (this.task < 0) this.task = m.taskRam.findIndex(r => r && r[this.at[2]] === (23205 & 255) && r[this.at[2] + 1] === 23205 >> 8);
      if (this.task < 0) return -1;
      const ram = m.taskRam[this.task], [now, demo] = this.at;
      return ram[demo] ? ram[now] | ram[now + 1] << 8 : -1;
    },
  };
}
// ---- The one in hylang: its game.hl with, in place of the title's keys, each run's log read and played
function hylang(runs, card) {
  const show = `(fun {replay k level safely seed-low seed-high} {do
(buffer-fill log-now 0) (buffer-put log-pairs 0 (quot (read-log (open (+ "/sd/0/run" k ".log"))) 2)) (buffer-put safe 0 safely)
(new-game level seed-low seed-high)
(poke ${MARK - 3} k) (poke ${MARK} 1) (play-game) (poke ${MARK} 2)})
(fun {read-log s} {do =(n (read-buffer s log)) (close s) n})
(poke ${MARK - 1} 90) (poke ${MARK - 2} 195) (poke ${MARK} 165)
(fun {play-games} {do (need-mine)
${runs.map((r, i) => `(replay ${i} ${r.level} ${r.safe} ${r.seed & 255} ${r.seed >> 8})`).join('\n')}
(finish)})\n`;
  const labels = hyprove.labels();
  return {
    sd: card(logs(runs), { show }), input: '\u0100'.repeat(14) + '\r' + typed(['/sd/0/games/golddigger-hl', 'echo all sho^wn']),
    at: null, task: -1, done: m => /all shown/.test(m.out),
    tick(m) {
      if (this.task < 0) this.task = m.taskRam.findIndex(r => r && r[MARK] === 1 && r[MARK - 1] === 90 && r[MARK - 2] === 195);
      if (this.task < 0 || m.taskRam[this.task][MARK] !== 1) { this.at = null; return -1; }
      this.at = this.at || hyprove.buffers(m, this.task, labels, ['log', 'log-now']);
      const { log, 'log-now': [pair, left] } = this.at;    // (The ticks of the pairs taken, less those left of the last)
      let t = -left;
      for (let i = 0; i < pair; i++) t += log[2 * i];
      return Math.max(t, 0);                               // (The first pair half taken)
    },
  };
}

// A game's machine run to its end: { shots: per run, a map of tick -> the picture's hash; heard: per run, [tick, register, value] }.  keep(run, tick, m): a look at some
function watch(game, board, keep = () => {}) {
  const { boot } = require('../../../hydra-os/sim/run.js');
  const m = boot(Object.assign({ seed: 1, log() {}, pcWatches: [], vera: true, smc: true, ymLog: true, sd: game.sd, input: game.input }, board ? { board } : {}));
  const shots = [], heard = [];
  const FRAME = 59659 * (m.board === '2.0A' ? 2 : 1);
  let was = -1, run = -1, wrote = 0, begun = 0, whole = false;
  while (!game.done(m) && !m.cpu.halted && m.cpu.cyc < 12e9) {
    m.run(m.cpu.cyc + 1000);
    let t = game.tick(m);
    if (t >= 0 && was < 0) { run++; shots.push(new Map()); heard.push([]); begun = m.cpu.cyc; whole = false; wrote = m.ym.writes.length; }
    if (t > 0) t = Math.max(t, was);                         // (A log's next pair half taken, by hylang, seems a step back)
    if (t >= 0) { for (; wrote < m.ym.writes.length; wrote++) heard[run].push([t, m.ym.writes[wrote][1], m.ym.writes[wrote][2]]); }
    if (t >= 0 && was >= 0 && t !== was) {
      const own = t === was + 1 && m.cpu.cyc - begun > 0.6 * FRAME;   // (Tick was had a frame to itself ...
      if (own && whole) {                                  //   and so had the one before it)
        const f = m.vera.frame();
        shots[run].set(was, crypto.createHash('md5').update(f.pixels).update(JSON.stringify([...f.rgb])).digest('hex'));
        keep(run, was, m);
      }
      whole = own; begun = m.cpu.cyc;
    }
    was = t;
  }
  return { shots, heard, out: m.out, m };
}

// The two watched, and compared run by run: { seen: the pictures compared, notes: the registers', bad: what differs, a line each }
const NAMED = ['log', 'log-pairs', 'log-now', 'safe', 'frame-was', 'mode'];     // (The buffers of hylang's that the above uses, and the game's own ordinary hylang doesn't)
const CUT = 12;                                            // (Two steps of a tune's, at most)
const channel = ([, reg, v]) => reg === 8 ? v & 7 : reg === 15 ? 7 : reg & 7;   // (A write's channel: 15, the noise's, is 7's)
const music = e => channel(e) < 4;
// The music's writes cut into tunes: each begins with its four channels' notes off, one after another at once
function tunes(heard) {
  const w = heard.filter(music), r = [];
  w.forEach((e, k) => { if (!r.length || [0, 1, 2, 3].every(c => w[k + c] && w[k + c][1] === 8 && w[k + c][2] === c && w[k + c][0] - e[0] < 2)) r.push([]); r[r.length - 1].push(e); });
  return r;
}
function compare(runs, a, b) {
  return runs.map((r, i) => {
    const bad = [], A = a.shots[i], B = b.shots[i];
    if (!A || !B) return { seen: 0, notes: 0, bad: [(A ? 'hylang' : 'HyForth') + ' didn\'t play it'] };
    const both = [...A.keys()].filter(t => B.has(t)), differ = both.filter(t => A.get(t) !== B.get(t));
    if (differ.length) bad.push(differ.length + ' of ' + both.length + ' pictures differ, the first at tick ' + differ[0]);
    for (let c = 4; c < 8; c++) {
      const fx = w => w.filter(e => channel(e) === c), x = fx(a.heard[i]), y = fx(b.heard[i]), n = Math.max(x.length, y.length);
      for (let k = 0; k < n; k++) if (!x[k] || !y[k] || x[k][1] !== y[k][1] || x[k][2] !== y[k][2] || Math.abs(x[k][0] - y[k][0]) > 3) {
        bad.push('channel ' + c + '\'s write ' + k + ' of ' + x.length + ' and ' + y.length + ': ' + x[k] + ' in HyForth, ' + y[k] + ' in hylang (tick, register, value)');
        break;
      }
    }
    const s = tunes(a.heard[i]), t = tunes(b.heard[i]);
    if (s.length !== t.length) bad.push(s.length + ' tunes in HyForth, ' + t.length + ' in hylang');
    else s.forEach((p, k) => {
      const q = t[k], m = Math.min(p.length, q.length), at = p.findIndex((w, j) => j < m && (w[1] !== q[j][1] || w[2] !== q[j][2]));
      if (at >= 0) bad.push('tune ' + k + '\'s write ' + at + ': ' + p[at] + ' in HyForth, ' + q[at] + ' in hylang');
      if (Math.abs(p.length - q.length) > CUT || Math.abs(p[0][0] - q[0][0]) > 1) bad.push('tune ' + k + ': ' + p.length + ' writes from tick ' + p[0][0] + ' in HyForth, ' + q.length + ' from ' + q[0][0] + ' in hylang');
    });
    return { seen: both.length, notes: a.heard[i].length, tunes: s.length, bad };
  });
}
const cardOf = (name, gdCard) => ({ forth: files => gdCard(name + 'f', files), hylang: (files, { show }) => gdCard(name + 'h', files, 0, { show, named: NAMED }) });

// For who watches the one in hylang an instruction at a time: is this its task's RAM, and a run being played?  And which
const playing = ram => ram[MARK] === 1 && ram[MARK - 1] === 90 && ram[MARK - 2] === 195, runOf = ram => ram[MARK - 3];

module.exports = { music, playing, runOf, forth, hylang, watch, compare, cardOf };

if (require.main === module) {
  const args = process.argv.slice(2), take = k => { const i = args.indexOf(k); return i < 0 ? undefined : args.splice(i, 2)[1]; };
  const board = take('--board'), dir = take('--keep'), runs = (args.length ? args : ['log1']).flatMap(hyprove.runOf);
  const { gdCard } = require('./golddigger.js'), card = cardOf('gdbeside' + process.pid, gdCard);
  const want = process.env.TICKS ? process.env.TICKS.split(',').map(Number) : [];      // (--keep DIR, TICKS=5,9: those ticks' pictures of the first run)
  const keep = who => (run, t, m) => {
    if (!dir || run || !want.includes(t)) return;
    const { encodePng } = require('../../../base/sim/lib/png.js'), f = m.vera.frame();
    fs.writeFileSync(path.join(dir, who + t + '.png'), encodePng({ width: 640, height: 480, pixels: f.pixels, rgb: f.rgb }, require('zlib').deflateSync));
  };
  const a = watch(forth(runs, card.forth), board, keep('forth')), b = watch(hylang(runs, card.hylang), board, keep('hylang'));
  compare(runs, a, b).forEach((r, i) => { console.log(runs[i].name.padEnd(12) + (r.bad.length ? 'DIFFER: ' + r.bad.join('; ') : 'the same') + ' (' + r.seen + ' pictures, ' + r.notes + ' registers, ' + r.tunes + ' tunes)'); if (r.bad.length) process.exitCode = 1; });
  if (a.shots.length !== runs.length || b.shots.length !== runs.length) console.log(a.out.slice(-600) + '\n----\n' + b.out.slice(-600));
}
