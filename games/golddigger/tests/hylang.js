// ****************************************************************************
// hylang.js - the tests of Gold Digger in hylang (../hylang, started by golddigger-hl), beside golddigger.js's of its rules alone (gdnative, gdchecked...):
//   gdhsame, gdhsame2   the same keys played in the HyForth game and in this one: after every tick the same picture, the same sounds (beside.js)
//   gdhkeys     both played at the Vera X's keyboard, from the command to the shell again: the title, a level won, lives lost, the game over, a name in the
//               ten best; the screens that stand still the same picture in both, and the ten best's file the same
//   gdhtime     every frame of play on levels 8 and 20 timed on a 1.8D, music and effects with it: none late
//   gdhstart    the start from the SD card's image as built, on a 1.8D: something on the screen at once, and the title's keys in time
//   gdhfiles    its compiled code: made again when a file of the game's has changed, said, and kept; made each time on a card that can't be written
//   gdhsays     what it says when it can't play: no Vera X, no such levels' file, a file with no levels, too little memory; and its start where there's no keyboard
'use strict';
const fs = require('fs');
const beside = require('./beside.js'), hyprove = require('../hylang/prove.js');
const { gdCard, typed, lettering, stats } = require('./golddigger.js');

const HL = '/sd/0/games/golddigger-hl', FORTH = '/sd/0/games/golddigger';
const MOST = { mean: 26000, max: 58000 };                   // (A 1.8D's frame: 59,659)
const HOME = 'games/lib/golddigger/';                     // (The game's folder, on the card)
const AT_ONCE = { init: 'init', cycles: 3e6, expect: ['POST ok'] };   // (A test that's all in its check, on machines of its own)

// ---- gdhsame: runs in both (beside.js), and how many pictures must have been compared
const same = (name, names, least) => ({
  name, what: 'Gold Digger in hylang beside the HyForth game, the same keys in both (' + names.join(', ') + '): after each tick the whole picture the same, every dot\'s colour, and the YM2151 given the same effects and the same tunes', ...AT_ONCE,
  check() {
    const runs = names.flatMap(hyprove.runOf), card = beside.cardOf(name, gdCard);
    const got = beside.compare(runs, beside.watch(beside.forth(runs, card.forth)), beside.watch(beside.hylang(runs, card.hylang)));
    return [...got.flatMap((r, i) => r.bad.map(b => runs[i].name + ': ' + b)), ...got.flatMap((r, i) => r.seen < least ? [runs[i].name + ': only ' + r.seen + ' pictures compared'] : [])];
  },
});

// ---- gdhkeys: a hand at the keyboard.  Its steps, one after another: when (a row of the screen and what it must say, or a question of the machine; or nothing), after so many frames more,
// look (the picture and its words kept by this name), keys (each pressed for 6 frames), down and up (a key held, and let go)
const KEYS = { P: 26, M: 52, H: 36, D: 33, A: 31, N: 51, SPACE: 61, ENTER: 43, BACK: 15, LEFT: 79, UP: 83, RIGHT: 89, ESC: 110 };   // (keynum.js's numbers)
function hand(m, steps, looks) {
  const run = m.run, FRAME = 59659 * (m.board === '2.0A' ? 2 : 1);
  const todo = [];                                         // ([cycle, key, down] ...)
  let i = 0, free = 0;
  m.run = end => {
    while (m.cpu.cyc < end && !m.cpu.halted) {
      run.call(m, Math.min(end, m.cpu.cyc + FRAME / 2));
      while (todo.length && todo[0][0] <= m.cpu.cyc) m.smc.key(KEYS[todo[0][1]], todo.shift()[2]);
      const s = steps[i];
      if (todo.length || !s || m.cpu.cyc < free || !s.waited && s.when && !(typeof s.when === 'function' ? s.when(m) : s.when[1].test(lettering(m, s.when[0])))) continue;
      if (s.after && !s.waited) { s.waited = true; free = m.cpu.cyc + s.after * FRAME; continue; }
      let t = m.cpu.cyc;
      if (s.look) looks[s.look] = { picture: Buffer.from(m.vera.frame().pixels), words: Array.from({ length: 30 }, (_, y) => lettering(m, y)), heard: m.ym.writes.length, at: m.cpu.cyc };
      for (const k of s.keys || []) { todo.push([t, k, true], [t += 6 * FRAME, k, false]); t += 6 * FRAME; }
      if (s.down) todo.push([t, s.down, true]);
      if (s.up) todo.push([t, s.up, false]);
      free = t;
      i++;
    }
  };
}
// Two levels for it: the first with no gloomers, its gold on the way to a ladder by the right wall; the second with one beside the miner
const row = s => s.padEnd(28, '.');
const TWO = 'level 1 Easy\n' + [...Array(15).fill('.'.repeat(27) + 'H'), 'M..$' + '.'.repeat(23) + 'H'].map(row).join('\n') + '\n\nlevel 2 Hard\n' + [...Array(15).fill(''), 'M...G.................$'].map(row).join('\n') + '\n';
const TITLE = [24, /SPACE TO START/], ON = [24, /SPACE TO GO ON/];
const PLAYED = () => [
  { when: TITLE, after: 30, look: 'title', keys: ['H'] }, { when: ON, after: 5, look: 'no scores', keys: ['SPACE'] },
  { when: TITLE, keys: ['RIGHT', 'RIGHT'] }, { after: 5, look: 'level 2', keys: ['LEFT'] }, { after: 5, look: 'level 1 again', keys: ['SPACE'] },
  { when: [2, /GET READY/], look: 'get ready' }, { when: [2, /^$/], keys: ['P'] }, { when: [2, /PAUSED/], after: 30, look: 'paused', keys: ['P'] },
  { when: [2, /^$/], down: 'RIGHT' }, { after: 620, look: 'gold found', up: 'RIGHT' }, { down: 'UP' }, { when: [2, /LEVEL DONE/], after: 10, look: 'level done', up: 'UP' },
  { when: [2, /CAUGHT/], look: 'caught' }, { when: [2, /GAME OVER/], after: 90, look: 'game over', keys: ['SPACE'] },
  { when: [23, /YOUR INITIALS/], after: 5, look: 'place', keys: ['D', 'N', 'BACK', 'A', 'N'] }, { after: 5, look: 'typed', keys: ['ENTER'] },
  { when: ON, after: 5, look: 'ten best', keys: ['SPACE'] }, { when: TITLE, after: 5, look: 'the end', keys: ['ESC'] },
];
const TYPED = game => '\u0100'.repeat(14) + '\r' + typed([game + ' two.txt', 'cat /sd/0/' + HOME + 'two.hi', 'echo do^ne']);

// (Those that stand still: the same picture whenever it's looked at)
const STILL = ['title', 'no scores', 'level 2', 'level 1 again', 'paused', 'place', 'typed', 'ten best', 'the end'];
// The HyForth game played through with the same keys: { looks, out }
function forthPlayed() {
  const { boot } = require('../../../hydra-os/sim/run.js');
  const m = boot({ seed: 1, log() {}, pcWatches: [], vera: true, smc: true, ymLog: true, sd: gdCard('gdhkeysf', { [HOME + 'two.txt']: TWO }), input: TYPED(FORTH) }), looks = {};
  hand(m, PLAYED(), looks);
  while (!/\ndone\r?\n/.test(m.out) && !m.cpu.halted && m.cpu.cyc < 2000e6) m.run(m.cpu.cyc + 2e5);
  return { looks, out: m.out.replace(/\r/g, ''), writes: m.ym.writes };
}

// ---- gdhtime: each frame's work: the game's task's own cycles from one wait for the next frame to the one after
function timedFrames(name, runs) {
  const game = beside.hylang(runs.flatMap(hyprove.runOf), beside.cardOf(name, gdCard).hylang), labels = hyprove.labels(), got = [];
  let m = null, view = null, own = 0, last = -1;
  return {
    got, start(its) { m = its; },
    machine: { board: '1.8D', vera: true, smc: true, sd: game.sd, input: game.input, profile: 0, profileStep(task, page, pc, cyc) {
      if (!m || !beside.playing(m.taskRam[task])) return;
      if (!view || view.task !== task || view.run !== beside.runOf(m.taskRam[task])) { got.push([]); last = -1; view = Object.assign(hyprove.buffers(m, task, labels, ['frame-was', 'mode']), { task, run: beside.runOf(m.taskRam[task]) }); }
      own += cyc;
      const f = view['frame-was'][0];
      if (f === last) return;
      if (last >= 0) got[got.length - 1].push({ own, late: (f - last & 255) > 1, mode: view.mode[0] });
      last = f; own = 0;
    } },
  };
}

// ---- gdhfiles, gdhsays: what's on the terminal
const JUNK = '/sd/0/junk.txt', NONE = '\n' + JUNK + ': no levels to play in it\n', LOADING = 'Gold Digger: loading .', BANKS = '.'.repeat(7);   // (A dot a bank of its code)
const LOADED = LOADING + BANKS + '.' + NONE, LOADED_OWN = LOADING + '.' + NONE;   // (The Hydra's own saved code has no dots in it)
const ANEW = '\nCompiling the game, as its files have changed: a minute or so\nnative: compiling hl/rules.hl ';
const rules = '/sd/0/games/lib/golddigger/hl/rules.hl';
// A machine run till it says done: what it typed
function said(lines, opt) {
  const { boot } = require('../../../hydra-os/sim/run.js');
  const m = boot(Object.assign({ seed: 1, log() {}, pcWatches: [], vera: true, smc: true, input: '\u0100'.repeat(14) + '\r' + typed([...lines, 'echo do^ne']) }, opt));
  return { m, run(till = x => /\ndone\r?\n/.test(x.out), most = 600e6) { while (!till(m) && !m.cpu.halted && m.cpu.cyc < most) m.run(m.cpu.cyc + 2e5); return m.out.replace(/\r/g, ''); } };
}

module.exports = {
  tests: [
    same('gdhsame', ['w8:600', 'm15:136:690'], 450),
    same('gdhsame2', ['w20:500', 'm7:52:900'], 450),
    {
      name: 'gdhkeys', what: 'Gold Digger in hylang played at the Vera X\'s keyboard, from the command to the shell again, on a file of two levels made for it: the ten best with nothing in it, the level to start at, P, the first level won by its ladder, each life lost on the second, the game over, initials typed (one rubbed out) and the table\'s file; the HyForth game beside it, given the same keys: the screens that stand still the same dot for dot, the title\'s tune note for note, the file the same',
      init: 'init', cycles: 1000e6,
      get machine() { return { vera: true, smc: true, ymLog: true, sd: gdCard('gdhkeys', { [HOME + 'two.txt']: TWO }, 0, {}), input: TYPED(HL) }; },
      start(m) { this.looks = {}; hand(m, PLAYED(), this.looks); },
      expect: ['begun at\nDAN 1100 2 1\n', '\ndone\n'],
      check(m, out) {
        const f = [], A = this.looks, { looks: B, out: forth, writes } = forthPlayed(), table = o => (/two\.hi\n([^]*?)\n\S*[>%] echo/.exec(o) || [])[1];
        const says = { 'no scores': [12, 'NO SCORES YET'], 'level 2': [22, 'START AT LEVEL 02'], 'level 1 again': [22, 'START AT LEVEL 01'], paused: [2, 'PAUSED'], 'game over': [23, 'LEVEL 02'], place: [9, '01   ---  001100     02'],
          typed: [9, '01   DAN  001100     02'], 'ten best': [5, 'THE TEN BEST'] };
        for (const s of PLAYED().filter(x => x.look)) {
          if (!A[s.look] || !B[s.look]) { f.push(s.look + ': not seen in ' + (A[s.look] ? 'HyForth' : 'hylang')); continue; }
          if (says[s.look] && !A[s.look].words[says[s.look][0]].includes(says[s.look][1])) f.push(s.look + ': ' + JSON.stringify(A[s.look].words[says[s.look][0]]));
          if (!STILL.includes(s.look)) continue;
          if (!A[s.look].picture.equals(B[s.look].picture)) f.push(s.look + ': not the same picture as HyForth\'s');
        }
        if (table(out) !== table(forth)) f.push('the ten best\'s file: ' + JSON.stringify(table(out)) + ', and HyForth\'s ' + JSON.stringify(table(forth)));
        const upTo = (w, l) => w.slice(0, l['no scores'] ? l.title.heard : 0), tune = w => w.filter(beside.music).map(x => x[1] + ',' + x[2]);
        const x = tune(upTo(m.ym.writes, A)), y = tune(upTo(writes, B)), n = Math.min(x.length, y.length);
        // (The effects' instruments: the same in each register, in whatever order they went in)
        const set = w => { const r = Array(256).fill(-1); for (const [, reg, v] of w) if (!beside.music([0, reg, v]) && reg !== 8) r[reg] = v; return r; }, mine = set(upTo(m.ym.writes, A)), its = set(upTo(writes, B));
        mine.forEach((v, reg) => { if (v !== its[reg]) f.push('the YM2151\'s register ' + reg + ' at the title: ' + v + ', and HyForth\'s ' + its[reg]); });
        if (n < 60) f.push('the title\'s tune: only ' + n + ' registers written');
        const k = x.findIndex((w, i) => i < n && w !== y[i]);
        if (k >= 0) f.push('the sound\'s write ' + k + ' at the title: ' + x[k] + ', and HyForth\'s ' + y[k]);
        return f;
      },
    },
    {
      name: 'gdhtime', what: 'every frame of Gold Digger in hylang timed on a 1.8D, on its two busiest levels (8 and 20) with six gloomers, the music and the effects: the game\'s own cycles a frame, mean and worst, and none late in play',
      init: 'init', cycles: 1500e6,
      get timed() { return this.its || Object.defineProperty(this, 'its', { value: timedFrames('gdhtime', ['w8:900', 'w20:900']), configurable: true }).its; },
      get machine() { delete this.its; return this.timed.machine; },
      start(m) { this.timed.start(m); },
      expect: ['\nall shown\n'],
      check() {
        const f = [], runs = this.timed.got;
        if (runs.length !== 2) return [runs.length + ' runs timed, not 2'];
        runs.forEach((r, i) => {
          const play = r.filter(x => x.mode === 0), st = stats(play.filter(x => !x.late).map(x => x.own)), late = play.filter(x => x.late).length, level = [8, 20][i];
          if (process.env.GD_DUMP) fs.appendFileSync(process.env.GD_DUMP, 'gdhtime level ' + level + ' ' + JSON.stringify(st) + ' late ' + late + '\n');
          if (st.n < 750) f.push('level ' + level + ': only ' + st.n + ' frames timed');
          if (late) f.push('level ' + level + ': ' + late + ' frames late');
          if (st.mean > MOST.mean || st.max > MOST.max) f.push('level ' + level + ': a frame ' + st.mean + ' cycles in the mean and ' + st.max + ' at worst, more than ' + MOST.mean + ' and ' + MOST.max);
        });
        return f;
      },
    },
    {
      name: 'gdhstart', what: 'Gold Digger in hylang started from the SD card\'s image as the build made it, on a 1.8D: words on the screen within 1 s of the command, its compiled code taken as good, the title\'s keys working in time (Space begins a game), and Esc twice gives the shell back',
      init: 'init', cycles: 200e6, sdcard: true,
      machine: { board: '1.8D', vera: true, smc: true, input: '\u0100'.repeat(14) + '\r' + typed([HL, 'echo ba^ck']) },
      start(m) {
        this.looks = {};
        hand(m, [{ when: x => x.out.includes(HL + '\r'), look: 'typed' }, { when: x => /Gold Digger: loading/.test(x.out), look: 'words' }, { when: TITLE, look: 'keys', keys: ['SPACE'] },
          { when: [2, /GET READY/], look: 'game', after: 30, keys: ['ESC'] }, { when: TITLE, keys: ['ESC'] }], this.looks);
      },
      expect: [LOADING + BANKS + '.\n', '\nback\n'],
      check(m, out) {
        const f = [], L = this.looks, s = k => L[k] ? (L[k].at - L.typed.at) / 3.579545e6 : Infinity;
        if (process.env.GD_DUMP) fs.appendFileSync(process.env.GD_DUMP, 'gdhstart ' + ['words', 'keys', 'game'].map(k => k + ' ' + s(k).toFixed(2)).join(', ') + '\n');
        if (/compiling/i.test(out)) f.push('the build\'s compiled code wasn\'t taken');
        for (const [k, most] of [['words', 1], ['keys', 12.3], ['game', 16]]) if (!(s(k) <= most)) f.push(k + ' ' + s(k).toFixed(2) + ' s after the command, more than ' + most);
        return f;
      },
    },
    {
      name: 'gdhfiles', what: 'Gold Digger in hylang\'s compiled code: the build\'s taken, on a card that can\'t be written too; a file of the game\'s changed: that\'s said, and it\'s compiled again, and can\'t be kept on that card; on one that can, it\'s compiled again once, and then taken',
      init: 'init', cycles: 1500e6,
      get machine() {
        const sd = gdCard('gdhfiles', { 'junk.txt': 'a list of things\n' }, 0, {});
        sd[0].fault = op => op === 'w' && this.locked ? 'refuse' : 0;
        return { vera: true, smc: true, sd, input: '\u0100'.repeat(14) + '\r' + typed([HL + ' ' + JUNK, 'echo lo^cked', HL + ' ' + JUNK, 'echo op^en', 'echo >>' + rules, 'echo lo^cked', HL + ' ' + JUNK, 'echo op^en', HL + ' ' + JUNK, HL + ' ' + JUNK, 'echo do^ne']) };
      },
      start(m) {
        const run = m.run;
        this.locked = false;
        m.run = end => { while (m.cpu.cyc < end && !m.cpu.halted) { run.call(m, Math.min(end, m.cpu.cyc + 2000)); this.locked = m.out.lastIndexOf('\nlocked') > m.out.lastIndexOf('\nopen'); } };
      },
      expect: ['\ndone\n'],
      check(m, out) {
        const runs = out.split(HL + ' ' + JUNK + '\n').slice(1), f = runs.length === 5 ? [] : [runs.length + ' starts, not 5'];
        for (const i of [0, 1, 4]) if (!(runs[i] || '').startsWith(i < 4 ? LOADED : LOADED_OWN)) f.push('start ' + (i + 1) + ': ' + (runs[i] || '').slice(0, 300));
        for (const i of [2, 3]) {
          const r = runs[i] || '', unkept = r.includes('hl/game.nat isn\'t saved: ');
          if (!r.startsWith(LOADING + ANEW) || !r.includes(NONE) || unkept !== (i === 2)) f.push('start ' + (i + 1) + ': ' + r.slice(0, 500));
        }
        return f;
      },
    },
    {
      name: 'gdhsays', what: 'Gold Digger in hylang where it can\'t be played: with no Vera X, a levels\' file that isn\'t there, one RAM module, each said and the shell back; where it can: with no keyboard the title comes up, as the HyForth game\'s does, and with two RAM modules a game begins',
      ...AT_ONCE,
      check() {
        const f = [], card = k => gdCard('gdhsays' + k, {}, 0, {}), want = (what, got, s) => { if (!got.includes(s)) f.push(what + ': ' + got.slice(got.indexOf(HL)).slice(0, 300)); };
        want('no Vera X', said([HL], { vera: false, smc: false, sd: card(1) }).run(), '\ngolddigger-hl: it needs a Vera X, and there isn\'t one here (/dev/vid)\n');
        want('no such file', said([HL + ' none.txt'], { sd: card(2) }).run(), '\nnone.txt: no levels to play in it\n');
        want('one RAM module', said([HL], { modules: 1, sd: card(3) }).run(), '\ngolddigger-hl: out of memory\n');
        const title = m => TITLE[1].test(lettering(m, TITLE[0])), bare = said([HL], { smc: false, sd: card(4) });
        bare.run(title, 300e6);
        if (!title(bare.m)) f.push('no keyboard: no title');
        const two = said([HL], { modules: 2, sd: card(5) }), looks = {};
        hand(two.m, [{ when: TITLE, keys: ['SPACE'] }, { when: [2, /GET READY/], after: 60, look: 'game', keys: ['ESC'] }, { when: TITLE, keys: ['ESC'] }], looks);
        two.run();
        if (!looks.game || !/LIVES 05/.test(looks.game.words[23])) f.push('two RAM modules: no game begun');
        return f;
      },
    },
  ],
  timedFrames,
};
