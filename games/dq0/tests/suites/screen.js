// ****************************************************************************
// screen.js - Dingus Quest Zero's tests: the screens: the Vera X, the prompt, the answer's time.  (tests.js, the index: the suites in
// their order; ../../lib: the helpers they share)
'use strict';
const { typed, clockOf } = require('../../../../hydra-os/tests/lib/common.js');
const fs = require('fs');
const path = require('path');
const { OS, GAMES } = require('../../../where.js');
const { dq0StatusRows, dq0Typed, dq0TypedAsk, dq0Game, DQ0_MAKE, dq0Story, dq0Prose, dq0Scene } = require('../lib/dq0.js');
// (dq0played's lines: the play test's first game, 2026-11-16, review/play's g1.json, as typed, but its three "break the
// door" with the lantern named, the tool the game chose for it till then: a bare "break the door" punches since the things
// branch's nothing battered with a light, 2026-11-17, and the weak scribe's fists put it in shock before the door gives, the
// rest of the game never played)
const PLAYED = ['help', 'look', 'i', 'status', 'x room', 'map', 'l', 'z', 'x case', 'open the case', 'look in the case', 'take all from the case', 'get all', 'look under the bed', 'g', 'again', 'undo', 'examine the skylight', 'look at the stairs', 'climb the stairs', 'go to the door', 'open the door', 'look', 'go through the door', 'look', 'map', 'unlock the door', 'i', 'drop the case', 'pick the lock', 'force the door', 'kick the door', 'break the door with the lantern', 'search', 'search the room', 'look', 'x door', 'look around', 'turn around', 'look', 'break the door with the lantern', 'break the door with the lantern', 'status', 'break the door with the knife', 'look', 'go through the door', 'look', 'map', 'f', 'look', 'f', 'listen', 'smell', 'f', 'look', 'map', 'open the door', 'go through the door', 'look', 'f', 'look', 'go back', 'look', 'turn left', 'sw', 'look', 'sw', 'look', 'map', 'w', 'look', 'open the case', 'look in it', 'put the knife in the case', 'look in the case', 'take the knife from the case', 'close the case', 'take E', 'i', 'take C', 'x pit', 'look in the pit', 'go to the pit', 'look down', 'drop the candle stubs in the pit', 'i', 'look', 'drop the stubs into the pit', 'put the stubs in the pit', 'jump into the pit', 'climb down into the pit', 'enter the pit', 'go through the left door', 'look', 'f', 'look', 'open the door', 'go back', 'look', 'go through the right door', 'look', 'f', 'look', 'open the door', '1', 'take F', 'x it', 'break the door', 'go through the door', 'look', 'map'];

const SNAP = '\u0500';                                        // (Typed at the Vera X's keyboard: a snapshot of the screen)
// (dq0verakeys's lines, typed on without a wait: 71 keys, 14 of them with Shift)
const KEYS_AHEAD = ['Look', 'INVENTORY', 'look North', 'Status', 'look at the Floor', 'Look South', 'inventory'];
// A label's address in the game's main program (its build's labels)
const labelOf = name => {
  const l = fs.readFileSync(path.join(OS, 'obj', 'games', 'dq0', 'dq0.lbl'), 'latin1').split('\n').find(l => l.trim().endsWith(' .' + name));
  return l ? parseInt(l.slice(3, 9), 16) : -1;
};

module.exports = {
  tests: [
    // ---- (The rules' round, 2026-11-03)
    {
      name: 'dq0clock', near: ['screen'], what: "Dingus Quest Zero's status line and the hour (the user's, 2026-11-03, DECISIONS.md's the round after HOUSE.md's check: \"Hide the minutes\"; HOUSE.md's the time of day believed): no minutes gone on the status line, by the screen's rows as the clock goes; dq0 -m, the tests' and debugging's, puts them back",
      init: 't_rc', cycles: 930e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['dq0 -p t -s 3 -c /ram/c.hm -T', 'wait 2 minutes', 'quit', 'dq0 -p t -s 3 -c /ram/c.hm -T -m', 'wait 2 minutes', 'quit', 'echo $status'] })) },
      expect: ['% echo $status'],
      check(m, out) {
        const f = [], at = out.indexOf('-T -m');
        if (at < 0) return ['the second game not begun'];
        const one = dq0StatusRows(out.slice(0, at)), two = dq0StatusRows(out.slice(at));
        if (!/facing /.test(one)) f.push('no status line in the first game');
        if (/\d+ min\b/.test(one)) f.push('the minutes gone on the status line: ' + (one.match(/.*\d+ min\b.*/) || [''])[0]);
        if (!/\b\d+ min\b/.test(two)) f.push('dq0 -m: no minutes on the status line');
        return f;
      },
      sdcard: true
    },
    // ---- The Vera X (the user's, 2026-12-26: "Make sure DQ0 is tested both on V2.0A of the board, and with the Vera + kbd
    // and mouse on both versions of the board"): the game at the screen's console, on whichever board the run's is
    // (screen: true, tests/lib/screen.js; SCREEN=1 plays every other dq0 test there too).  SNAP (typed): the screen as it is
    {
      name: 'dq0vera', near: ['screen'], screen: true, what: 'Dingus Quest Zero on the Vera X, played at its keyboard, its mouse moving: the game in the whole of its window (57 rows below the bar and the header, the status line its first, reversed, the line typed its last), the map in its colours, Backspace, Escape\'s pause and its end, the cursor key up for the last line; the mouse\'s wheel, the window\'s scrollback (the shell\'s lines from before the game: its own, under its status line, aren\'t kept), and Escape back to the game as it was (not paused); clicks and moves no keys; the serial port sent none of it',
      init: 't_rc', cycles: 1200e6,
      start(m) {
        const type = m.smc.type, snaps = this.snaps = [];
        // (The wheel, the fourth snapshot's on to the sixth: the same words painted again, not told again)
        m.smc.type = ch => {
          if (ch !== SNAP) return type(ch);
          snaps.push({ text: m.vera.text(), cells: m.vera.cells() });
          m.unseen = snaps.length === 4 || snaps.length === 5;
        };
      },
      get machine() {
        const P = '\u0100', W = '\u0101', C = P.repeat(20), UP = String.fromCharCode(0x200 + 83), MV = '\u0400';
        return { smc: { moves: [[0, 0, 0, -3], [40, 10, 1], [0, 0, 0]] },
          input: dq0Typed(dq0Game({ lines: ['seq 1 100', 'dq0 -p t -s 3 -c /ram/c.hm -T', 'look', 'look', 'look', 'look', 'look'], end: false })) +
            W + 'mapx\b\r' + C + SNAP + '\x1b' + C + SNAP + '\x1b' + C + SNAP + 'lo' + UP + '\r' + C + SNAP +
            MV + C + SNAP + '\x1b' + C + SNAP + MV + P + MV + P + 'inventory\r' + C + SNAP + 'quit\r' + W + 'echo $status\r' };
      },
      expect: ['% echo $status'],
      check(m) {
        const f = [], s = this.snaps || [];
        if (s.length !== 7 || s.some(p => !p.cells)) return ['the screen snapshots: ' + s.length + ' (7 wanted, each with a text layer)'];
        const row = (p, r) => p.text[r] || '', rev = (p, r) => Array.from(p.cells.attrs.subarray(r * 80, r * 80 + 80)).every(a => a === 0x70);
        const [map, paused, on, again, back, home, inv] = s, q = JSON.stringify;
        if (!/^ Tordan +(?:torch \S+ +)?UP 0 +facing /.test(row(map, 2))) f.push('the status line (row 2): ' + q(row(map, 2)));
        if (!rev(map, 2)) f.push('the status line isn\'t reversed all the way across');
        if (row(map, 58) !== '>') f.push('the line typed (row 58): ' + q(row(map, 58)));
        if (!map.text.some(l => l.startsWith('The map (you face'))) f.push('no map on the screen');
        if (!map.text.some(l => l.startsWith('> map')) || map.text.some(l => l.startsWith('> mapx'))) f.push('Backspace: the line entered isn\'t "> map"');
        if (!/PAUSED/.test(row(paused, 2))) f.push('Escape: the status line doesn\'t say PAUSED: ' + q(row(paused, 2)));
        if (/PAUSED/.test(row(on, 2))) f.push('Escape again: still PAUSED');
        if (again.text.filter(l => l.startsWith('The map (you face')).length < 2) f.push('the cursor key up: the last line ("map") not entered again');
        // (The map in colour, slice 4.2's: the character's @ and a floor it sees now each a colour of their own, neither the words')
        const fg = (r, c) => map.cells.attrs[r * 80 + c] & 15, tr = map.text.findIndex(l => l.startsWith('The map (you face'));
        const ar = map.text.findIndex((l, r) => r > tr && l.slice(0, 64).includes('@')), ac = ar < 0 ? -1 : map.text[ar].indexOf('@');
        const dc = ar < 0 ? -1 : map.text[ar].slice(0, 64).search(/[.]/);
        if (tr < 0 || ar < 0 || dc < 0) f.push('the map\'s @ or a floor beside it not found on the screen');
        else if (fg(ar, ac) === fg(tr, 0) || fg(ar, dc) === fg(tr, 0) || fg(ar, ac) === fg(ar, dc))
          f.push('the map not in its colours: @ ' + fg(ar, ac) + ', a floor seen now ' + fg(ar, dc) + ', the words ' + fg(tr, 0));
        // (The wheel: the scrollback shown, then the game's screen as it was)
        const body = p => p.text.slice(2, 58).join('\n');
        if (!/scrollback/.test(row(back, 1)) || !/leave/.test(row(back, 59))) f.push('the wheel turned up: the window\'s scrollback not shown: ' + q(row(back, 1)));
        if (/scrollback/.test(row(home, 1))) f.push('Escape: the scrollback still shown');
        if (body(home) !== body(again)) f.push('Escape from the scrollback: the game\'s screen not as it was');
        if (!inv.text.some(l => l === '> inventory') || !inv.text.some(l => l.startsWith('You carry'))) f.push('a click and a move, then "inventory": not told');
        if (/facing|You carry/.test(m.serial || '')) f.push('the game\'s words on the serial port');
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0verakeys', near: ['screen'], screen: true, what: 'Dingus Quest Zero\'s keys typed ahead on the Vera X, at the normal pace, as it answers (the user\'s "fix the lost keys", 2026-12-27): seven lines typed on without a wait, capitals among them (a Shift\'s release lost left capitals from then on); each entered as it was typed, in its turn; no key code lost on the SMC, nor waiting there long: kdev looks at it in the foreground\'s turns with the game (kdev\'s input.inc)',
      init: 't_rc', cycles: 900e6,
      start(m) {        // (The longest the SMC held a key code, once the lines typed ahead begin)
        const s = m.smc, addr = s.addr, key = s.key;
        const put = [];                                        // (When each key code it holds came)
        this.wait = 0;
        s.key = (n, down) => { const k = s.keys.length; key(n, down); if (s.keys.length > k) put.push(m.cpu.cyc); };
        s.addr = rw => { const r = addr(rw); while (put.length > s.keys.length) this.wait = Math.max(this.wait, m.cpu.cyc - put.shift()); return r; };
      },
      get machine() {
        return { input: dq0Typed(dq0Game({ lines: ['dq0 -p n -s 3 -c /ram/c.hm -T'], end: false })) +
          '\u0101' + KEYS_AHEAD.map(l => l + '\r').join('') + '\u0101' + '\u0100'.repeat(20) + 'quit\r\u0101echo $status\r' };
      },
      expect: ['% echo $status'],
      check(m, out) {
        const f = [], s = dq0Story(out);
        let at = 0;
        for (const l of KEYS_AHEAD) { const i = s.indexOf('> ' + l + ' ', at); if (i < 0) f.push('"' + l + '" not entered as it was typed, in its turn'); else at = i + 1; }
        // (Half a second: kdev, its keyboard quiet for 2 s, looks each tenth of one, and is then in turn with the game's
        // tasks: 0.25 s seen on a 1.8D.  The SMC holds 15 codes, more than anyone types in that; the fault was 0.7 s and more)
        if (!(this.wait > 0 && this.wait < 0.5e6 * m.clock)) f.push('a key code waited ' + this.wait + ' cycles on the SMC (0.5 s at most: ' + 0.5e6 * m.clock + ')');
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0veraplain', near: ['screen'], screen: true, meaning: true, what: 'Dingus Quest Zero on the Vera X as a player starts it (the user\'s, 2026-10-16: plain dq0 typed at the Vera X\'s keyboard): from a shell of its own over the login shell, so no task is left for its sound (dq0s): plain dq0, its question of the pace, hmchar\'s questions, the game with the character made there; its words\' quiet reckoned from the screen (t_rate 1), not the serial port\'s rate',
      init: 't_rc', cycles: 1800e6,
      start(m) {
        const type = m.smc.type, snaps = this.snaps = [], H = require('../../hubgen.js').load();
        m.smc.type = ch => {
          if (ch !== SNAP) return type(ch);
          const banks = m.sharedBanks(), k = Object.keys(banks).map(Number).sort((a, b) => a - b).find(k => banks[k][0] === 0x44 && banks[k][1] === 0x51);
          const ui = k === undefined ? -1 : banks[k][H.off('hub', 'task')], at = labelOf('_t_rate');
          snaps.push({ text: m.vera.text(), rate: ui < 0 ? -1 : m.taskRam[ui][at] | m.taskRam[ui][at + 1] << 8, tasks: k === undefined ? [] : Array.from(banks[k].subarray(H.off('hub', 'task'), H.off('hub', 'task') + 8)) });
        };
      },
      get machine() {
        const P = '\u0100', W = '\u0101', hm = ['k', '', 'glad', 'sw', 'shield', 'dag', 'climb', '', 'Dorn'];
        return { input: W + 'bind -a /sd/0/games /bin\r' + W + 'rc\r' + W + 'dq0 -s 3 -a\r' + P.repeat(60) + 'n\r' + P.repeat(60) + SNAP +
          hm.map(l => l + '\r' + P.repeat(30)).join('') + P.repeat(150) + SNAP + 'look\r' + P.repeat(40) + SNAP + 'quit\r' + W + 'echo $status\r' };
      },
      expect: ['% echo $status'],
      check(m, out) {
        const f = [], s = this.snaps || [], q = JSON.stringify;
        if (s.length !== 3) return ['the snapshots: ' + s.length + ' (3 wanted)'];
        const [hm, game, last] = s;
        if (!hm.text.some(l => l.startsWith('Keep this character'))) f.push('hmchar\'s first question isn\'t on the screen');
        if (!/^ \S+ +(?:torch \S+ +)?UP 0 +facing /.test(game.text[2] || '')) f.push('the status line (row 2): ' + q(game.text[2]));
        if ((game.text[58] || '') !== '>') f.push('the line typed (row 58): ' + q(game.text[58]));
        if (!/Dorn, [A-Za-z/]+, enters the dungeon\./.test(dq0Prose(out))) f.push('the character hmchar made (Dorn) not the one the game plays');
        if (!last.text.some(l => l === '> look')) f.push('"look" not on the screen');
        if (last.rate !== 1) f.push('a byte\'s time on the screen (t_rate): ' + last.rate + ', not 1');
        if (last.tasks[4]) f.push('a task for its sound (task ' + last.tasks[4] + '): one was free (this test\'s shells no longer take it)');
        if (!last.tasks[2]) f.push('no task for its denizens');
        if (/Keep this character|facing|> look/.test(m.serial || '')) f.push('the game on the serial port');
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0verafull', near: ['screen'], screen: true, what: 'Dingus Quest Zero on the Vera X with too few tasks left (the kernel\'s 16: the card\'s drivers and its console, two shells and a program in the background): said at once, on the screen, and the shell back; none of its tasks left behind (before vera\'s, 2026-12-26: "The dungeon is being made ready ..........", and the shell, nothing said)',
      init: 't_rc', cycles: 700e6,
      get machine() {
        return { input: dq0Typed(dq0Game({ lines: ['rc', 'sleep 9999 &', 'dq0 -p t -s 3 -c /ram/c.hm -T', 'ps', 'echo $status'], end: false })) };
      },
      expect: ['% echo $status'],
      check(m, out) {
        const f = [], s = dq0Prose(out), at = s.indexOf('% dq0 -p t'), a = s.slice(at, s.indexOf('% ps', at)), ps = s.slice(s.indexOf('% ps', at));
        if (!a.includes('Too many programs are running for the game to start. Close a shell or a window, and try again.')) f.push('not said why: ' + JSON.stringify(a.slice(-300)));
        if (/dq0[a-z]/.test(ps)) f.push('tasks of its left: ' + JSON.stringify(ps.match(/dq0[a-z]+/g)));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0veraserial', near: ['screen'], what: 'Dingus Quest Zero played at the serial port with a Vera X, its keyboard and its mouse on the card (its drivers\' tasks and its screen\'s console there, the mouse moving): the game whole on the serial port, none of it on the screen',
      init: 't_rc', cycles: 900e6,
      start(m) {                                // (The mouse moved every 3M cycles, a click now and then)
        const run = m.run, step = 3e6 * clockOf(m);
        let next = step, k = 0;
        m.run = limit => { while (m.cpu.cyc < limit && !m.cpu.halted) { run(Math.min(limit, next)); if (m.cpu.cyc >= next) { next += step; ++k; m.smc.move(k & 1 ? 30 : -30, k & 2 ? 20 : -20, k % 9 === 8 ? 1 : 0); } } };
      },
      get machine() {
        return { vera: true, smc: true, input: dq0TypedAsk(['start cons screen']) + dq0Typed(dq0Game({ lines: ['dq0 -p t -s 3 -c /ram/c.hm -T', 'look', 'inventory', 'quit', 'echo $status'] })) };
      },
      expect: ['% echo $status'],
      check(m, out) {
        const f = [], s = dq0Prose(out), scr = m.vera.text();
        if (!/facing /.test(dq0StatusRows(out))) f.push('no status line on the serial port');
        if (!/> look You can see /.test(s)) f.push('"look" not answered on the serial port');
        if (!/> inventory You carry/.test(s)) f.push('"inventory" not answered on the serial port');
        if (scr.some(l => /facing|You carry|> look/.test(l))) f.push('the game on the screen');
        if (m.smc.mouseLost) f.push('the mouse: ' + m.smc.mouseLost + ' packets lost');
        return f;
      },
      sdcard: true
    },
    // ---- The help (GAME-CRITIQUE.md's 5.6; DECISIONS.md's answers of 2026-11-17: "l" stays left, the help's first steps say so)
    {
      name: 'dq0help', near: ['screen'], what: "Dingus Quest Zero's help (help.c's o_help, games/dq0/help.txt; GAME-CRITIQUE.md's 5.6: three lines past help.c's 400-byte buffer were said as two paragraphs, two cut mid-word, \"the w\" \"ell\"): each of help.txt's lines said as one paragraph, whole, wrapped as the story wraps one (term.c's say: a word on the next line only where it won't fit the 80 columns), the long ones read in parts and said on at a space (games/dq0/make.js's helpParts, the build's check of every line); the first steps saying l is left, not look (the user's, 2026-11-17)",
      init: 't_rc', cycles: 540e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['dq0 -p t -s 3 -c /ram/c.hm -T', 'help', 'quit',
        'echo $status'] })) },
      expect: ['% echo $status'],
      check(m, out) {
        const f = [], parts = DQ0_MAKE().helpParts(fs.readFileSync(path.join(GAMES, 'dq0', 'help.txt'), 'latin1'));
        const o = out.replace(/\r/g, ''), at = o.indexOf('> help\n'), end = at < 0 ? -1 : o.indexOf('\x1b', at);
        if (end < 0) return ['no help said'];
        const said = o.slice(at + 7, end).split('\n'), want = [];
        while (said.length && !said[said.length - 1]) said.pop();
        for (const p of parts) {                // (Each paragraph as say wraps it: a word on the next line only where it won't
          let line = '';                        //   fit, its column, a space and it 80 or more; "@own " the ruleset's word and
          for (const w of p.join('').replace(/@own /g, 'counter, ').split(' ').filter(Boolean)) {    // a comma, HarnMaster's)
            if (line && line.length + 1 + w.length >= 80) {
              want.push(line);
              line = '';
            }
            line += (line ? ' ' : '') + w;
          }
          want.push(line);
        }
        const k = want.findIndex((l, i) => said[i] !== l);
        if (k >= 0 || said.length !== want.length) f.push('the help not said a paragraph a line of help.txt, whole, at line ' + (k < 0 ? want.length : k + 1) + ': ' +
          JSON.stringify(said[k < 0 ? want.length : k]) + ' (wanted ' + JSON.stringify(want[k < 0 ? want.length : k]) + ')');
        if (parts.filter(p => p.length > 1).length < 3) f.push('fewer than three of help.txt\'s lines read in parts: none longer than help.c\'s buffer tried');
        if (!/\(f, b, l, r: as you face; l is left, not look\)/.test(said.join(' '))) f.push('the first steps not saying l is left');
        return f;
      },
      sdcard: true
    },
    // ---- The words the player reads (2026-11-17: GAME-CRITIQUE.md's 5.6 and section 1's visible bugs)
    {
      name: 'dq0pitwords', near: ['screen'], outfit: true, what: "Dingus Quest Zero's refusals and measures in words (2026-11-17, the play test's): a thing let fall down a shaft with none near (the world's wwell2.c, IR_NONE: its words none, so the UI said the things' text as it was left, \"drop the candle stubs in the pit\" an inventory before it, cut short), said why, \"There's no well or shaft here for the torch to fall down.\", the inventory before it not said again, nor at the pit; a weapon's look (the soak's cleric's dagger, light: its item's size its version, WV_*, read as its measure, \"1 feet long\") without a measure",
      init: 't_rc', cycles: 1100e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['dq0 -p t -s 3 -c /ram/c.hm -T', 'i',
        'drop the torch down the shaft', 'i', 'drop the torch into the pit', 'quit', 'hmchar -q -s 1 -o /ram/d.hm', 'dq0 -p t -s 3 -c /ram/d.hm -T', 'examine the dagger', 'quit',
        'echo $status'] })) },
      expect: ['% echo $status'],
      check(m, out) {
        const f = [], s = dq0Prose(out), turn = (a, b) => { const i = s.indexOf('> ' + a), j = s.indexOf('> ' + b, i + 1); return i < 0 ? '' : s.slice(i, j < 0 ? undefined : j); };
        const sh = turn('drop the torch down the shaft', 'i'), pt = turn('drop the torch into the pit', 'quit'), dg = turn('examine the dagger', 'quit');
        if (!sh.includes("There's no well or shaft here for the torch to fall down.")) f.push('no shaft near: not said why: ' + JSON.stringify(sh));
        for (const [w, t] of [['down the shaft', sh], ['into the pit', pt]]) if (/You carry|In all,|\(a\) /.test(t)) f.push(w + ': the inventory before it said again: ' + JSON.stringify(t));
        if (!/Your dagger is (?:in|on) your [a-z]+\. It's made of iron[;.]/.test(dg)) f.push('the dagger looked at: ' + JSON.stringify(dg));
        if (/feet long|foot long/.test(dg)) f.push('a weapon\'s version said as its measure: ' + JSON.stringify(dg));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0played', near: ['screen'], outfit: true, fit: true, reach: true, bearings: true, initiative: true, hours: true, what: "Dingus Quest Zero's play test's first game replayed (2026-11-16, GAME-CRITIQUE.md's: a weak scribe, seed 271828's generated dungeon, its 118 lines as typed, the door broken with the lantern named, as the game broke it then): a thing too far to make out told as one, whatever it is (\"On the floor ahead to your right lies (F) something small.\": a plural kind's candle stubs through a window, \"lie\" till 2026-11-17: seen.c's verb by its words); the candle stubs dropped in the pit, the inventory taken between, its words never said again (\"You reach for your backpack.\" and the inventory before it, cut short, till 2026-11-17)",
      init: 't_rc', cycles: 1600e6,
      machine: { input: dq0Typed(dq0Game({ char: 'hmchar -q -s 77 -u feudal -c scribe -o /ram/c.hm', lines: ['dq0 -p t -s 271828 -c /ram/c.hm',
        ...PLAYED, 'quit', 'echo $status'] })) },
      start(m) {   // (The door's blows rigged, dice2, the play test's game kept on its way: the kick no mark and no hurt (the keyed
        //   dice knocked the scribe senseless, its battering then too weak to break the door), the second battering with the
        //   lantern well struck, the door broken down by it as the game broke it then)
        dq0Scene(m, [{ g: 1, line: 'kick the door', n: 1, rig: [{ kind: 'ATTACK', actor: -1, faces: [99] }] },
          { g: 1, line: 'break the door with the lantern', n: 1, rig: [] }, { g: 1, line: 'break the door with the lantern', n: 2, rig: [{ kind: 'ATTACK', actor: -1, grade: 'well' }] },
          { g: 1, line: 'status', n: 2, rig: [] }]);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const f = [], s = dq0Prose(out), far = s.match(/ (lie|lies) \([A-Z]\) something (small|large)/g) || [];
        if (!far.length) f.push('no thing too far to make out told (the scene moved?)');
        for (const x of far) if (!/ lies /.test(x)) f.push('a thing too far to make out said with a plural verb: ' + JSON.stringify(x));
        const pit = s.slice(s.indexOf('> drop the stubs into the pit'), s.indexOf('> jump into the pit'));
        if (!pit) f.push('the pit not come to (the scene moved?)');
        else if (/You carry|In all,|\(a\) clothes/.test(pit)) f.push('the inventory before it said again at the pit: ' + JSON.stringify(pit.slice(0, 300)));
        return f;
      },
      sdcard: true
    },
  ],
};
