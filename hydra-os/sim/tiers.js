// ****************************************************************************
// tiers.js - the tiers of checks (tests/TESTING.md), each a list of steps run one after another, its output as it
// comes and one summary at the end: sim/test.js --tier NAME.
//   report   before an agent reports: the suite's tests what's changed since REF can affect (--changed: the games'
//            alone when only games/ changed)
//   lead     the lead's, once a round after all the merges: the whole suite on each board
// and after them the games' steps, if they're there (tools/addon.js: ../../games/dq0/tests/tiers.js)
// Usage: node sim/test.js --tier report|lead [--changed REF] [-j N] [--seed N] [--list]
//   --changed REF   report's REF (default: the repository's main branch, main, the merge base with it; else HEAD~1:
//                   ../base/sim/select.js's defaultRef)
//   -j N, --seed N  each step's (the suite's, the soaks')
//   --list          the steps, and each suite step's --list (what it would run, and why), without running
'use strict';
const path = require('path');
const cp = require('child_process');
const { leave } = require('../../base/sim/test.js');          // (Its end: all its output out first)

const ROOT = path.join(__dirname, '..');
const node = (...a) => [process.execPath, ...a];
const its = require('../tools/addon.js').addon.tiers || { env: {}, steps: () => [], what: () => '' };   // (The games')

// A tier's steps.  o: { ref, pass: the suite's options passed on (-j, --seed), soak: the soaks' (-j) }
function steps(tier, o) {
  const suite = (what, env, args) => ({ what, env: Object.assign({}, its.env, env), cmd: node('sim/test.js', ...args, ...o.pass), suite: true });
  const theirs = () => its.steps(tier, { ref: o.ref, soak: o.soak, suite, node });
  if (tier === 'report') return [suite('the suite: the tests what\'s changed since ' + o.ref + ' can affect', {}, ['--changed=' + o.ref]), ...theirs()];
  if (tier === 'lead') return [suite('the whole suite on each board' + its.what(tier), {}, ['--board', 'both']), ...theirs()];
  return null;
}

const mins = ms => Math.floor(ms / 60000) + 'm ' + String(Math.round(ms / 1000) % 60).padStart(2, '0') + 's';

// One step: its output passed on as it comes, its last line kept.  OUT: (a promise) { code, last, ms }
function run(s) {
  return new Promise(resolve => {
    const t0 = Date.now(), p = cp.spawn(s.cmd[0], s.cmd.slice(1), { cwd: ROOT, env: Object.assign({}, process.env, s.env || {}), stdio: ['ignore', 'pipe', 'inherit'] });
    let tail = '';
    p.stdout.setEncoding('utf8');
    p.stdout.on('data', d => { process.stdout.write(d); tail = (tail + d).slice(-4000); });
    p.on('close', code => {
      const lines = tail.split(/\r?\n/).filter(l => l.trim());
      resolve({ code, last: lines.length ? lines[lines.length - 1].trim() : '', ms: Date.now() - t0 });
    });
  });
}

const shown = s => Object.entries(s.env || {}).filter(([, v]) => v !== '').map(([k, v]) => k + '=' + v).join(' ') + (s.env && Object.values(s.env).some(v => v !== '') ? ' ' : '') +
  'node ' + s.cmd.slice(1).join(' ');

// sim/test.js --tier NAME [...]: the tier's steps, one after another; the summary.  argv: the options but --tier's
async function main(tier, argv) {
  const o = { ref: null, pass: [], soak: [], list: false };
  for (let i = 0; i < argv.length; i++) {
    if (argv[i] === '--changed') o.ref = argv[++i];
    else if (argv[i].startsWith('--changed=')) o.ref = argv[i].slice(10);
    else if (argv[i] === '-j') { o.pass.push('-j', argv[++i]); o.soak.push('-j', argv[i]); }
    else if (argv[i] === '--seed') o.pass.push('--seed', argv[++i]);
    else if (argv[i] === '--list') o.list = true;
    else { console.error('--tier ' + tier + ': not an option of a tier: ' + argv[i] + ' (node sim/test.js --tier report|lead [--changed REF] [-j N] [--seed N] [--list])'); process.exit(2); }
  }
  if (!o.ref) { const sel = require('../../base/sim/select.js'); o.ref = sel.defaultRef(sel.topOf(ROOT)); }
  const list = steps(tier, o);
  if (!list) { console.error('--tier: report or lead, not ' + tier); process.exit(2); }
  if (o.list) {
    console.log('tier ' + tier + ': ' + list.length + ' steps');
    for (const s of list) {
      console.log('\n== ' + s.what + (s.skip ? '' : ': ' + shown(s)));
      if (s.suite) await run(Object.assign({}, s, { cmd: [...s.cmd, '--list'] }));
    }
    await leave(0);
  }
  const t0 = Date.now(), done = [];
  for (const s of list) {
    if (s.skip) { done.push({ s, skip: true }); continue; }
    console.log('\n== tier ' + tier + ', step ' + (done.length + 1) + ' of ' + list.length + ': ' + s.what + '\n== ' + shown(s));
    done.push(Object.assign({ s }, await run(s)));
  }
  const bad = done.filter(d => !d.skip && d.code !== 0);
  console.log('\n== tier ' + tier + (tier === 'report' ? ' (since ' + o.ref + ')' : '') + ': ' + (bad.length ? bad.length + ' of ' + done.length + ' steps failed' : 'every step passed') + ', ' + mins(Date.now() - t0));
  for (const d of done)
    console.log('  ' + (d.skip ? 'SKIP' : d.code === 0 ? 'PASS' : 'FAIL') + '  ' + d.s.what + (d.skip ? '' : '  (' + mins(d.ms) + '): ' + d.last));
  await leave(bad.length ? 1 : 0);
}

module.exports = { main, steps };
